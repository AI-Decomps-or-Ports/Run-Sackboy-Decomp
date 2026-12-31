#include "GenericMesh.h"

#include <math.h>
#include <string.h>

#include "GenericVertex.h"

namespace Resource {
int GetDevice();
}

FVec3 g_specTint(0.1f, 0.1f, 0.3f);
float g_specBoost = 1.0f;
bool g_bEnableShadowMaps;
int GenericMesh::m_metricsIndexCount, GenericMesh::m_metricsMeshCount;
GenericModel* GenericModel::g_pFirstPending;

/** Loads the files that have arrived; at most one model each time. */
void GenericModel::UpdateAsync() {
    GenericModel* following = g_pFirstPending;
    while (GenericModel* model = following) {
        following = model->nextPending;
        if (AsyncFile::IsReady(model->request)) {
            Pak::File file(AsyncFile::GetData(model->request), AsyncFile::GetSize(model->request));
            if (model->filePosition == -1)
                model->filePosition = 0;
            model->Init(&file);
            if (!model->pending) {
                AsyncFile::Release(model->request);
                model->RemoveFromPending();
            }
            break;
        }
    }
}

bool GenericMesh::NameContains(const char* text) {
    int length = strlen(text);
    int nameLength = name.length();
    bool found = false;
    if (nameLength >= length) {
        for (int start = 0; start <= nameLength - length; start++) {
            found = true;
            for (int i = start; i < start + length; i++) {
                if (name[i] != text[i - start]) {
                    found = false;
                    break;
                }
            }
            if (found)
                break;
        }
    }
    return found;
}

void SetSpecularLutValues(const FVec3& tint, float boost) {
    g_specTint = tint;
    g_specBoost = boost;
}

void EnableShadowMap(bool enable) { g_bEnableShadowMaps = enable; }

bool GetEnableShadowMap() { return g_bEnableShadowMaps; }

static inline float Smaller(float a, float b) { return a > b ? b : a; }

/** Turns 0..255 into a byte; larger numbers become 255. */
static inline u8 ToByte(float value) {
    u8 byte = (u8)value;
    if (value > 255.0f)
        byte = 255;
    return byte;
}

/** Makes the texture that shaders use to look up how much a surface shines. */
Texture* CreateSpecularLUT(const FVec4& colour, float power) {
    Texture* texture = new Texture(64, 1, false, 0, 0, -1, false);
    u32 pixels[64];
    for (int i = 0; i < 64; i++) {
        float shine = i / 63.0f * 2.0f;
        float square = shine * shine;
        float r = g_specTint.x * square, g = g_specTint.y * square, b = g_specTint.z * square;
        float boost = powf(shine, power) * g_specBoost;
        r = Smaller(r * 255.0f, 255.0f) + colour.x * boost * 255.0f;
        g = Smaller(g * 255.0f, 255.0f) + colour.y * boost * 255.0f;
        b = Smaller(b * 255.0f, 255.0f) + colour.z * boost * 255.0f;
        u8* pixel = (u8*)&pixels[i];
        pixel[0] = ToByte(r);
        pixel[1] = ToByte(g);
        pixel[2] = ToByte(b);
        pixel[3] = 255;
    }
    texture->SetData(pixels);
    texture->SetWrapU(false);
    texture->SetWrapV(false);
    return texture;
}

void GenericMesh::Enable(Shaders::ProgramName program, int frame, int nextFrame, int frame2, int nextFrame2) {
    int frameSize = vertices->stride * vertexCount;
    vertices->Enable(0, bindings[0][program], frameSize * frame);
    if (nextFrame >= 0) {
        vertices->Enable(1, bindings[1][program], frameSize * nextFrame);
        if (frame2 >= 0) {
            vertices->Enable(2, bindings[2][program], frameSize * frame2);
            if (nextFrame2 >= 0)
                vertices->Enable(3, bindings[3][program], frameSize * nextFrame2);
        }
    }
    indices->Enable();
}

/** Tells the shaders where the fields of the vertices are. */
template <class V> inline void GenericMesh::InitMeshBindings() {
    for (int i = 0; i < PROGRAM_COUNT; i++) {
        Shaders::ProgramInfo* info = Shaders::GetProgram((Shaders::ProgramName)i);
        if (info && info->program)
            bindings[0][i] = GetVertexBinding<V>(info->program);
    }
}

template <class V1, class V2, class V3> void GenericMesh::InitMeshBindingsBlend2Way() {
    for (int i = 0; i < PROGRAM_COUNT; i++) {
        Shaders::ProgramInfo* info = Shaders::GetProgram((Shaders::ProgramName)i);
        if (info && info->program) {
            bindings[1][i] = GetVertexBinding<V1>(info->program);
            bindings[2][i] = GetVertexBinding<V2>(info->program);
            bindings[3][i] = GetVertexBinding<V3>(info->program);
        }
    }
}

/** The start of a mesh in a model file. */
struct MeshFileHeader {
    char name[0x40];         /* 0x0 */
    int vertexFormat;        /* 0x40 */
    FileVec3 diffuse;        /* 0x44 */
    FileVec3 specular;       /* 0x50 */
    float specularPower;     /* 0x5c */
    FileMeshBounds bounds;   /* 0x60 */
    u32 textureIndices;      /* 0x7c: a byte each */
    int vertexCount;         /* 0x80 */
    int frameCount;          /* 0x84 */
    int indexCount;          /* 0x88 */
    u32 verticesOffset;      /* 0x8c: where the data is in the file */
    UNKNOWN(0x90, 0x94);
    u32 boundsOffset;        /* 0x94 */
    u32 boundsSize;          /* 0x98 */
    u32 indicesOffset;       /* 0x9c */
    u32 indicesSize;         /* 0xa0 */
    UNKNOWN(0xa4, 0xa8);
    u32 flags;               /* 0xa8 */
};

/** Reads a mesh from a model file. The name of a mesh also says how to draw it. */
int GenericMesh::InitBinaryMesh(Pak::File* file, bool plainTexture, bool bumpMapped, bool alwaysReflect) {
    MeshFileHeader header;
    file->Read(&header, sizeof(header));
    u32 end = file->Tell();
    int format = header.vertexFormat;
    indexCount = header.indexCount;
    vertexCount = header.vertexCount;
    frameCount = header.frameCount;
    textureIndices[0] = header.textureIndices & 255;
    textureIndices[1] = header.textureIndices >> 8 & 255;
    textureIndices[2] = header.textureIndices >> 16 & 255;
    textureIndices[3] = header.textureIndices >> 24;
    diffuse = FVec4(header.diffuse.x, header.diffuse.y, header.diffuse.z, 1.0f);
    specular = FVec4(header.specular.x, header.specular.y, header.specular.z, 1.0f);
    specularPower = header.specularPower;
    name = header.name;
    radius = header.bounds.radius;
    box = *(const MeshBox*)&header.bounds;
    flags = header.flags;

    file->Seek(header.indicesOffset, false);
    indices = new IndexBuffer(header.indicesSize, false, NULL);
    void* copy = indices->Lock();
    file->Read(copy, header.indicesSize);
    indices->Unlock();

    int vertexSize = 24;
    if (format == FORMAT_PNT)
        vertexSize = 32;
    if (format == FORMAT_PLT)
        vertexSize = 24;
    if (format == FORMAT_PLTC)
        vertexSize = 8;
    if (format == FORMAT_PNTC)
        vertexSize = 8;
    frameBounds = NULL;
    if (header.flags & 0x100) {
        file->Seek(header.boundsOffset, false);
        /* ORIGINAL BEHAVIOR: boundsSize is in bytes, so this is 28 times as much memory as needed. */
        frameBounds = (MeshBounds*)new FileMeshBounds[header.boundsSize];
        file->Read(frameBounds, header.boundsSize);
    }
    vertices = new VertexBuffer(frameCount * vertexSize * vertexCount, false, NULL);
    file->Seek(header.verticesOffset, false);
    copy = vertices->Lock();
    file->Read(copy, frameCount * vertexSize * vertexCount);
    vertices->Unlock();
    file->Seek(end, false);

    blendMode = 0;
    program = Shaders::GENERIC_VERTEX_CONSTANT;
    programBlend = Shaders::GENERIC_VERTEX_CONSTANT;
    programBlend2Way = Shaders::GENERIC_VERTEX_CONSTANT;
    programShadow = Shaders::GENERIC_VERTEX_CONSTANT;
    if (NameContains("_alphablend"))
        blendMode = 1;
    if (NameContains("_alphaadd"))
        blendMode = 2;
    if (textureIndices[2] == 255) {
        if (NameContains("_ref") && NameContains("_tex")) {
            if (!alwaysReflect) {
                program = Resource::GetDevice() < 10 ? Shaders::GENERIC_VERTEX_TEX : Shaders::GENERIC_VERTEX_TEX_REFLECT;
                if (blendMode == 0)
                    blendMode = 2;
            } else {
                program = Shaders::GENERIC_VERTEX_TEX_REFLECT;
            }
        } else if (NameContains("_tex")) {
            if (!plainTexture) {
                program = Shaders::GENERIC_VERTEX_TEX_SIMPLE;
                programBlend = Shaders::GENERIC_VERTEX_TEX_SIMPLE_BLEND_SHAPE;
                programBlend2Way = Shaders::PROGRAM_11;
                programShadow = Shaders::SHADOW_VERTEX_TEX_SIMPLE;
            } else {
                program = Shaders::GENERIC_VERTEX_TEX;
                programShadow = Shaders::SHADOW_VERTEX_TEX_SIMPLE;
            }
        }
    } else {
        program = bumpMapped ? Shaders::GENERIC_VERTEX_TEX_SIMPLE_SPEC_BUMP : Shaders::GENERIC_VERTEX_TEX_SIMPLE;
        programBlend = Shaders::GENERIC_VERTEX_TEX_SIMPLE_BLEND_SHAPE;
        programBlend2Way = Shaders::PROGRAM_11;
        programShadow = Shaders::SHADOW_VERTEX_TEX_SIMPLE;
        texture = CreateSpecularLUT(specular, specularPower);
    }

    vertexFormat = header.vertexFormat;
    if (vertexFormat == FORMAT_PLTC) {
        bool hasBounds = frameBounds != NULL;
        program = Shaders::GENERIC_VERTEX_TEX_SIMPLE_C;
        programShadow = Shaders::SHADOW_VERTEX_TEX_SIMPLE_C;
        if (hasBounds) {
            programBlend = Shaders::GENERIC_VERTEX_TEX_SIMPLE_BLEND_SHAPE_CB;
            programBlend2Way = Shaders::GENERIC_VERTEX_TEX_2WAY_BLEND_SHAPE_CB;
        } else {
            programBlend = Shaders::GENERIC_VERTEX_TEX_SIMPLE_BLEND_SHAPE_C;
            programBlend2Way = Shaders::GENERIC_VERTEX_TEX_2WAY_BLEND_SHAPE_C;
        }
    } else if (vertexFormat == FORMAT_PNTC) {
        if (frameBounds) {
            programBlend = Shaders::GENERIC_VERTEX_TEX_SIMPLE_BLEND_SHAPE_REFLECT_CB;
            programBlend2Way = Shaders::GENERIC_VERTEX_TEX_2WAY_BLEND_SHAPE_REFLECT_CB;
        } else {
            programBlend = Shaders::GENERIC_VERTEX_TEX_SIMPLE_BLEND_SHAPE_REFLECT_C;
            programBlend2Way = Shaders::GENERIC_VERTEX_TEX_2WAY_BLEND_SHAPE_REFLECT_C;
        }
    }

    VertexBuffer* buffer = vertices;
    if (vertexFormat == FORMAT_PN) {
        SetVertexFormat<GenericVertexPN>(buffer);
        InitMeshBindings<GenericVertexPN>();
    }
    if (vertexFormat == FORMAT_PNT) {
        SetVertexFormat<GenericVertexPNT>(buffer);
        InitMeshBindings<GenericVertexPNT>();
    }
    if (vertexFormat == FORMAT_PLT) {
        SetVertexFormat<GenericVertexPLT>(buffer);
        InitMeshBindings<GenericVertexPLT>();
        InitMeshBindingsBlend2Way<GenericVertexBlendPLT, GenericVertex2PLT, GenericVertexBlend2PLT>();
    }
    if (vertexFormat == FORMAT_PLTC) {
        SetVertexFormat<GenericVertexPLTC>(buffer);
        InitMeshBindings<GenericVertexPLTC>();
        InitMeshBindingsBlend2Way<GenericVertexBlendPLTC, GenericVertex2PLTC, GenericVertexBlend2PLTC>();
    }
    if (vertexFormat == FORMAT_PNTC) {
        SetVertexFormat<GenericVertexPNTC>(buffer);
        InitMeshBindings<GenericVertexPNTC>();
        InitMeshBindingsBlend2Way<GenericVertexBlendPNTC, GenericVertex2PNTC, GenericVertexBlend2PNTC>();
    }
    return -1;
}
