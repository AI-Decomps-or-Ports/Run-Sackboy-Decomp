#pragma once
#include <GLES2/gl2.h>
#include <string>

#include "AsyncFile.h"
#include "BufferObject.h"
#include "FrustumClip.h"
#include "Pak.h"
#include "Resource.h"
#include "Shaders.h"
#include "Texture.h"
#include "Vectormath.h"
#include "types.h"

namespace Resource { Pak::File* OpenFile(const char* path); }

/** What the file says about the vertices of a mesh: P position, N normal, L light (a colour), T place in the texture,
 *  C compressed to bytes. */
enum GenericVertexFormat { FORMAT_PN = 0, FORMAT_PNT = 2, FORMAT_PLT = 3, FORMAT_PLTC = 4, FORMAT_PNTC = 5 };

/** Three numbers in a file. */
struct FileVec3 {
    float x, y, z;
    operator FVec3() const { return FVec3(x, y, z); }
};

/** The box around a mesh, as it is in the file. Compressed vertices count from it. */
struct FileMeshBounds {
    FileVec3 centre;     /* 0x0 */
    FileVec3 halfSize;   /* 0xc */
    float radius;        /* 0x18 */
};

struct MeshBox {
    FVec3 centre;        /* 0x0 */
    FVec3 halfSize;      /* 0xc */
};

struct MeshBounds {
    MeshBox box;         /* 0x0 */
    float radius;        /* 0x18 */
};

/** One part of a model: its vertices, its triangles and the shaders that draw it. */
class GenericMesh {
public:
    enum { PROGRAM_COUNT = 37 };

    VertexBuffer* vertices;          /* 0x0: all frames of the animation, one after another */
    IndexBuffer* indices;            /* 0x4 */
    MeshBounds* frameBounds;         /* 0x8: for every frame, if the file has them */
    int vertexCount;                 /* 0xc: in one frame */
    int indexCount;                  /* 0x10 */
    int frameCount;                  /* 0x14 */
    int textureIndices[4];           /* 0x18: into GenericModel::textures; 255 is none. The third is a bump map. */
    /** The attribute numbers of each shader, for the first frame and for those blended with it. */
    u32 bindings[4][PROGRAM_COUNT];  /* 0x28 */
    /** The shaders to use for one frame, two frames, four frames and with shadows. */
    Shaders::ProgramName program;            /* 0x278 */
    Shaders::ProgramName programBlend;       /* 0x27c */
    Shaders::ProgramName programBlend2Way;   /* 0x280 */
    Shaders::ProgramName programShadow;      /* 0x284 */
    std::string name;                /* 0x288 */
    int vertexFormat;                /* 0x28c: a GenericVertexFormat */
    int blendMode;                   /* 0x290: 0 is solid, 1 is transparent, otherwise it adds light */
    u32 flags;                       /* 0x294: from the file. 0x2 makes it a group of its own, 0x100: has frameBounds */
    u8 layer;                        /* 0x298: which bit of a layer mask draws it */
    MeshBox box;                     /* 0x29c */
    float radius;                    /* 0x2b4: of a ball around the centre */
    FVec4 diffuse;                   /* 0x2b8 */
    FVec4 specular;                  /* 0x2c8 */
    float specularPower;             /* 0x2d8 */
    Texture* texture;                /* 0x2dc: the table that CreateSpecularLUT makes */

    static int m_metricsIndexCount;
    static int m_metricsMeshCount;

    GenericMesh()
        : vertices(NULL), indices(NULL), frameBounds(NULL), vertexCount(0), indexCount(0),
          program((Shaders::ProgramName)0), blendMode(0), layer(0), texture(NULL) {}

    ~GenericMesh() {
        for (int i = 0; i < 4; i++)
            textureIndices[i] = 0;
        delete vertices;
        delete texture;
        delete indices;
        delete[] frameBounds;
    }

    bool NameContains(const char* text);
    void Enable(Shaders::ProgramName program, int frame, int nextFrame, int frame2, int nextFrame2);
    int InitBinaryMesh(Pak::File* file, bool plainTexture, bool bumpMapped, bool alwaysReflect);
    template <class V> void InitMeshBindings();
    template <class V1, class V2, class V3> void InitMeshBindingsBlend2Way();
};

/** A model from a file: some meshes and their textures. */
class GenericModel {
public:
    bool pending;                    /* 0x0: its file is still being loaded */
    int filePosition;                /* 0x4: where to go on reading; -1 when there is no data yet */
    short nextMesh;                  /* 0x8: where to go on */
    short meshStep;                  /* 0xa */
    int request;                     /* 0xc: number of the AsyncFile request */
    GenericModel* previousPending;   /* 0x10: list of the models that are still loading */
    GenericModel* nextPending;       /* 0x14 */
    int meshCount;                   /* 0x18 */
    int unknown1c;                   /* 0x1c */
    int textureCount;                /* 0x20 */
    bool bumpMapped;                 /* 0x24: otherwise bump maps are left out */
    bool alwaysReflect;              /* 0x25: also on slow devices */
    bool plainTexture;               /* 0x26: use the plain texture shader */
    FVec3 unknown28;                 /* 0x28 */
    GenericMesh* meshes;             /* 0x34 */
    Texture** textures;              /* 0x38 */
    FVec3 unknown3c, unknown48;      /* 0x3c: the same as the bounds */
    FVec3 boundsMin, boundsMax;      /* 0x54 */

    static GenericModel* g_pFirstPending;

    GenericModel(const char* path, bool plainTexture, bool bumpMapped, bool alwaysReflect, AsyncFile::Priority priority) {
        request = -1;
        pending = priority != AsyncFile::PRIORITY_0;
        filePosition = -1;
        nextMesh = 0;
        meshStep = 0;
        meshes = NULL;
        textures = NULL;
        meshCount = 0;
        previousPending = NULL;
        nextPending = NULL;
        this->bumpMapped = bumpMapped;
        this->plainTexture = plainTexture;
        this->alwaysReflect = alwaysReflect;
        if (priority != AsyncFile::PRIORITY_0) {
            request = Resource::RequestFile(path, NULL, priority);
            nextPending = g_pFirstPending;
            g_pFirstPending = this;
            if (nextPending)
                nextPending->previousPending = this;
        } else {
            Init(path);
        }
    }
    ~GenericModel() {
        if (pending)
            AsyncFile::Cancel(request);
        RemoveFromPending();
        delete[] meshes;
        if (textures) {
            for (int i = 0; i < textureCount; i++)
                delete textures[i];
            delete[] textures;
        }
    }

    bool Init(const char* path);
    bool Init(Pak::File* file);
    static void UpdateAsync();

    /** Chooses the layer of every mesh that has a text in its name. */
    void SetLayer(const char* text, int layer) {
        for (int i = 0; i < meshCount; i++) {
            GenericMesh& mesh = meshes[i];
            if (mesh.NameContains(text) == true)
                mesh.layer = layer;
        }
    }

    /** How all its pictures go on beyond their edges. */
    void SetTextureWrap(bool wrap) {
        for (int i = 0; i < textureCount; i++) {
            if (textures[i]) {
                textures[i]->SetWrapU(wrap);
                textures[i]->SetWrapV(wrap);
            }
        }
    }

    /** Takes the model out of the list of those that are still loading. */
    void RemoveFromPending() {
        pending = false;
        if (g_pFirstPending == this)
            g_pFirstPending = nextPending;
        if (previousPending)
            previousPending->nextPending = nextPending;
        if (nextPending)
            nextPending->previousPending = previousPending;
        previousPending = NULL;
        nextPending = NULL;
    }

    /** Hands the textures and colours of a mesh to the shaders. */
    void SetParameters(ParamTable* parameters, const GenericMesh& mesh) {
        int picture = mesh.textureIndices[0];
        int bumpMap = mesh.textureIndices[2];
        if (picture != 255)
            parameters->Set(ParamTable::kTex, textures[picture]);
        if (bumpMap != 255)
            parameters->Set(ParamTable::kSpecVec, textures[bumpMap]);
        if (mesh.texture)
            parameters->Set(ParamTable::kSpecLut, mesh.texture);
        parameters->Set(ParamTable::kDiffuse, &mesh.diffuse);
    }

    /** Draws all meshes as they are in one frame. */
    void Render(Shaders::ProgramName program, const FrustumClip* clip, int frame, u32 meshMask) {
        if (pending)
            return;
        for (int i = 0; i < meshCount; i++) {
            ParamTable* parameters = Shaders::GetProgram(Shaders::GENERIC_VERTEX_CONSTANT)->paramTable;
            SetParameters(parameters, meshes[i]);
            RenderMesh(i, program, clip, (const Matrix44*)parameters->parameters[ParamTable::kWorld].value, frame, -1, -1, -1,
                       meshMask);
        }
    }

    /** Gives the shaders the textures and the colour of a mesh. */
    void SetMeshParams(int index, ParamTable* table) {
        GenericMesh* mesh = &meshes[index];
        int colour = mesh->textureIndices[0];
        int bump = mesh->textureIndices[2];
        if (colour != 255)
            table->Set(ParamTable::kTex, textures[colour]);
        if (bump != 255)
            table->Set(ParamTable::kSpecVec, textures[bump]);
        if (mesh->texture)
            table->Set(ParamTable::kSpecLut, mesh->texture);
        table->Set(ParamTable::kDiffuse, &mesh->diffuse);
    }
    void RenderMeshWithParams(int mesh, Shaders::ProgramName program, const FrustumClip* clip, int frame, int nextFrame,
                              int frame2, int nextFrame2, u32 meshMask) {
        ParamTable* table = Shaders::GetProgram(Shaders::GENERIC_VERTEX_CONSTANT)->paramTable;
        SetMeshParams(mesh, table);
        RenderMesh(mesh, program, clip, (const Matrix44*)table->parameters[ParamTable::kWorld].value, frame, nextFrame, frame2,
                   nextFrame2, meshMask);
    }

    /* A model is drawn in several goes: first what is solid, then what is transparent, what adds light, and at last what
       bends the picture behind it. */
    inline void RenderSolid(Shaders::ProgramName program, const FrustumClip* clip = NULL, int frame = 0, int nextFrame = -1,
        int frame2 = -1, int nextFrame2 = -1, u32 meshMask = 0xffffffff) {
        if (pending)
            return;
        for (int i = 0; i < meshCount; i++)
            if (!(meshes[i].flags & 2) && meshes[i].blendMode != 1 && meshes[i].blendMode != 2)
                RenderMeshWithParams(i, program, clip, frame, nextFrame, frame2, nextFrame2, meshMask);
    }
    inline void RenderTransparent(Shaders::ProgramName program, const FrustumClip* clip = NULL, int frame = 0, int nextFrame = -1,
        int frame2 = -1, int nextFrame2 = -1, u32 meshMask = 0xffffffff) {
        if (pending)
            return;
        for (int i = 0; i < meshCount; i++)
            if (!(meshes[i].flags & 2) && meshes[i].blendMode == 1)
                RenderMeshWithParams(i, program, clip, frame, nextFrame, frame2, nextFrame2, meshMask);
    }
    inline void RenderAdditive(Shaders::ProgramName program, const FrustumClip* clip = NULL, int frame = 0, int nextFrame = -1,
        int frame2 = -1, int nextFrame2 = -1, u32 meshMask = 0xffffffff) {
        if (pending)
            return;
        for (int i = 0; i < meshCount; i++)
            if (!(meshes[i].flags & 2) && meshes[i].blendMode == 2)
                RenderMeshWithParams(i, program, clip, frame, nextFrame, frame2, nextFrame2, meshMask);
    }
    inline void RenderBlended(Shaders::ProgramName program, const FrustumClip* clip = NULL, int frame = 0, int nextFrame = -1,
        int frame2 = -1, int nextFrame2 = -1, u32 meshMask = 0xffffffff) {
        if (pending)
            return;
        for (int i = 0; i < meshCount; i++)
            if (!(meshes[i].flags & 2) && (meshes[i].blendMode == 1 || meshes[i].blendMode == 2))
                RenderMeshWithParams(i, program, clip, frame, nextFrame, frame2, nextFrame2, meshMask);
    }
    /** All of it at once. */
    inline void RenderAll(Shaders::ProgramName program, const FrustumClip* clip = NULL, int frame = 0, int nextFrame = -1,
        int frame2 = -1, int nextFrame2 = -1, u32 meshMask = 0xffffffff) {
        if (pending)
            return;
        for (int i = 0; i < meshCount; i++)
            RenderMeshWithParams(i, program, clip, frame, nextFrame, frame2, nextFrame2, meshMask);
    }
    inline void RenderRefracting(Shaders::ProgramName program, const FrustumClip* clip = NULL, int frame = 0, int nextFrame = -1,
        int frame2 = -1, int nextFrame2 = -1, u32 meshMask = 0xffffffff) {
        if (pending)
            return;
        for (int i = 0; i < meshCount; i++)
            if (meshes[i].flags & 2)
                RenderMeshWithParams(i, program, clip, frame, nextFrame, frame2, nextFrame2, meshMask);
    }

    void RenderMesh(int mesh, Shaders::ProgramName program, const FrustumClip* clip, const Matrix44* world, int frame,
                    int nextFrame, int frame2, int nextFrame2, u32 meshMask);
    void RenderModelBlend(Shaders::ProgramName program, u32 flags, const FrustumClip* clip, int fromFrame, int toFrame,
                          float blend, u32 meshMask);
    void RenderModelBlend2Way(Shaders::ProgramName program, u32 flags, const FrustumClip* clip, int fromFrame, int toFrame,
                              float blend, int fromFrame2, int toFrame2, float blend2, float blendBetween, u32 meshMask);
};

/** Stands for "each mesh is drawn with its own shader". */
const Shaders::ProgramName PROGRAM_OF_MESH = (Shaders::ProgramName)38;

bool GetEnableShadowMap();
void EnableShadowMap(bool enable);
void SetSpecularLutValues(const FVec3& tint, float boost);
Texture* CreateSpecularLUT(const FVec4& colour, float power);

inline float Larger(float a, float b) { return a > b ? a : b; }

/** The start of a model file. */
struct ModelFileHeader {
    UNKNOWN(0x0, 0xc);
    int textureCount;    /* 0xc */
    u32 meshCount;       /* 0x10 */
    UNKNOWN(0x14, 0x1c);
    FileVec3 unknown1c;  /* 0x1c */
    UNKNOWN(0x28, 0x38);

    ModelFileHeader() { memset(this, 0, sizeof(*this)); }
};

/** A picture in a model file. */
struct ModelTextureInfo {
    char name[0x40];     /* 0x0 */
    u32 size;            /* 0x40 */
    u32 offset;          /* 0x44: in the file */
    bool isBumpMap;      /* 0x48 */
    u8 unknown49[3];
};

inline bool GenericModel::Init(const char* path) {
    Pak::File* file = Resource::OpenFile(path);
    if (!file)
        return false;
    file->Seek(0, true);
    u32 size = file->Tell();
    file->Seek(0, false);
    char* data = new char[size];
    file->Read(data, size);
    Pak::File memory(data, size);
    bool succeeded = Init(&memory);
    delete[] data;
    delete file;
    return succeeded;
}

/** Loads the model. While it is pending, each call does only one step: a mesh, or in the end all textures. */
EMIT inline bool GenericModel::Init(Pak::File* file) {
    if (pending && filePosition == -1)
        return false;
    ModelFileHeader header;
    file->Read(&header, sizeof(header));
    if (filePosition > 0) {
        file->Seek(filePosition, false);
    } else {
        meshCount = header.meshCount;
        textureCount = header.textureCount;
        unknown1c = 0;
        unknown28.x = header.unknown1c.x;
        unknown28.y = header.unknown1c.y;
        unknown28.z = header.unknown1c.z;
        meshes = new GenericMesh[meshCount];
        textures = new Texture*[textureCount];
        memset(textures, 0, textureCount * sizeof(Texture*));
        nextMesh = 0;
        meshStep = 0;
    }
    for (int i = nextMesh; i < meshCount; i++) {
        filePosition = file->Tell();
        meshStep = meshes[i].InitBinaryMesh(file, plainTexture, bumpMapped, alwaysReflect);
        if (meshStep == -1) {
            meshStep = 0;
            nextMesh++;
        } else if (pending) {
            return true;
        }
        const MeshBox& box = meshes[i].box;
        FVec3 low = box.centre - box.halfSize;
        FVec3 high = box.centre + box.halfSize;
        if (i == 0) {
            unknown3c = low;
            unknown48 = high;
        } else {
            unknown3c = FVec3(Min(unknown3c.x, low.x), Min(unknown3c.y, low.y), Min(unknown3c.z, low.z));
            unknown48 = FVec3(Larger(unknown48.x, high.x), Larger(unknown48.y, high.y), Larger(unknown48.z, high.z));
        }
    }
    boundsMin = FVec3(unknown3c.x, unknown3c.y, unknown3c.z);
    boundsMax = FVec3(unknown48.x, unknown48.y, unknown48.z);
    for (int i = 0; i < textureCount; i++) {
        ModelTextureInfo info;
        file->Read(&info, sizeof(info));
        u32 position = file->Tell();
        if (bumpMapped || info.isBumpMap != true) {
            char* data = new char[info.size];
            file->Seek(info.offset, false);
            file->Read(data, info.size);
            textures[i] = new Texture(data, info.size, false, NULL, 0, info.name, false);
            if (textures[i]) {
                textures[i]->SetWrapU(true);
                textures[i]->SetWrapV(true);
            }
            delete[] data;
            file->Seek(position, false);
        } else {
            textures[i] = NULL;
        }
    }
    pending = false;
    return true;
}

/** Draws one mesh, unless it is out of sight. The frames after the first are -1 when they are not used. */
EMIT inline void GenericModel::RenderMesh(int mesh, Shaders::ProgramName program, const FrustumClip* clip,
                                          const Matrix44* world, int frame, int nextFrame, int frame2, int nextFrame2,
                                          u32 meshMask) {
    if (pending)
        return;
    GenericMesh& part = meshes[mesh];
    if (!(meshMask & 1 << part.layer))
        return;
    if (clip) {
        Vectormath::Aos::Vector4 centre(part.box.centre.x, part.box.centre.y, part.box.centre.z, 1.0f);
        if (world)
            centre = TransformPoint(Vectormath::Aos::Matrix4(*world), part.box.centre);
        for (int i = 0; i < 5; i++) {
            const FVec4& plane = clip->planes[i];
            if (centre.GetX() * plane.x + centre.GetY() * plane.y + centre.GetZ() * plane.z + plane.w < -part.radius)
                return;
        }
    }
    if (program == PROGRAM_OF_MESH) {
        if (nextFrame2 >= 0)
            program = part.programBlend2Way;
        else if (nextFrame >= 0)
            program = part.programBlend;
        else if (GetEnableShadowMap())
            program = part.programShadow;
        else
            program = part.program;
    }
    if (part.blendMode) {
        glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_ADD);
        if (part.blendMode == 1) {
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        } else {
            if (program == part.programShadow)
                program = part.program;
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        }
    } else {
        glDisable(GL_BLEND);
    }
    Shaders::GetProgram(program)->program->Enable();
    Shaders::SetProgramConstants(Shaders::GetProgram(program));
    part.Enable(program, frame, nextFrame, frame2, nextFrame2);
    glDrawElements(GL_TRIANGLES, part.indexCount, GL_UNSIGNED_SHORT, NULL);
    GenericMesh::m_metricsIndexCount += part.indexCount;
    GenericMesh::m_metricsMeshCount++;
}

/** Whether a mesh belongs to those that flags asks for: 1 solid, 2 adding light, 4 transparent, 8 the special group. */
inline u32 IsInGroups(const GenericMesh& mesh, u32 flags) {
    u32 wanted;
    if (mesh.flags & 2)
        wanted = flags & 8;
    else if (mesh.blendMode == 1)
        wanted = flags & 4;
    else if (mesh.blendMode == 2)
        wanted = flags & 2;
    else
        wanted = flags & 1;
    return wanted;
}

/** Draws the model between two frames of its animation. See IsInGroups for flags. */
EMIT inline void GenericModel::RenderModelBlend(Shaders::ProgramName program, u32 flags, const FrustumClip* clip,
                                                int fromFrame, int toFrame, float blend, u32 meshMask) {
    if (pending)
        return;
    for (int i = 0; i < meshCount; i++) {
        const GenericMesh& mesh = meshes[i];
        if (!IsInGroups(mesh, flags))
            continue;
        ParamTable* parameters = Shaders::GetProgram((Shaders::ProgramName)0)->paramTable;
        int texture = mesh.textureIndices[0], bumpMap = mesh.textureIndices[2];
        if (texture != 255)
            parameters->Set(ParamTable::kTex, textures[texture]);
        if (bumpMap != 255)
            parameters->Set(ParamTable::kSpecVec, textures[bumpMap]);
        if (mesh.texture)
            parameters->Set(ParamTable::kSpecLut, meshes[i].texture);
        parameters->Set(ParamTable::kBlend, &blend);
        parameters->Set(ParamTable::kDiffuse, &mesh.diffuse);
        if (mesh.frameBounds) {
            const MeshBox& from = mesh.frameBounds[fromFrame].box;
            const MeshBox& to = mesh.frameBounds[toFrame].box;
            FVec3 fromBias = from.centre - from.halfSize;
            FVec3 toBias = to.centre - to.halfSize;
            FVec3 fromScale = from.centre + from.halfSize - fromBias;
            FVec3 toScale = to.centre + to.halfSize - toBias;
            parameters->Set(ParamTable::kBias3D1, &toBias);
            parameters->Set(ParamTable::kScale3D1, &toScale);
            parameters->Set(ParamTable::kBias3D, &fromBias);
            parameters->Set(ParamTable::kScale3D, &fromScale);
            RenderMesh(i, program, clip, (const Matrix44*)parameters->parameters[ParamTable::kWorld].value, fromFrame,
                       toFrame, -1, -1, meshMask);
        } else {
            FVec3 bias = mesh.box.centre - mesh.box.halfSize;
            FVec3 scale = mesh.box.centre + mesh.box.halfSize - bias;
            parameters->Set(ParamTable::kBias3D, &bias);
            parameters->Set(ParamTable::kScale3D, &scale);
            RenderMesh(i, program, clip, (const Matrix44*)parameters->parameters[ParamTable::kWorld].value, fromFrame,
                       toFrame, -1, -1, meshMask);
        }
    }
}

/** Draws the model between two pairs of frames, for the change from one animation to another. */
EMIT inline void GenericModel::RenderModelBlend2Way(Shaders::ProgramName program, u32 flags, const FrustumClip* clip,
                                                    int fromFrame, int toFrame, float blend, int fromFrame2,
                                                    int toFrame2, float blend2, float blendBetween, u32 meshMask) {
    if (pending)
        return;
    for (int i = 0; i < meshCount; i++) {
        const GenericMesh& mesh = meshes[i];
        if (!IsInGroups(mesh, flags))
            continue;
        ParamTable* parameters = Shaders::GetProgram((Shaders::ProgramName)0)->paramTable;
        int texture = mesh.textureIndices[0], bumpMap = mesh.textureIndices[2];
        if (texture != 255)
            parameters->Set(ParamTable::kTex, textures[texture]);
        if (bumpMap != 255)
            parameters->Set(ParamTable::kSpecVec, textures[bumpMap]);
        if (mesh.texture)
            parameters->Set(ParamTable::kSpecLut, meshes[i].texture);
        parameters->Set(ParamTable::kBlend, &blend);
        parameters->Set(ParamTable::kBlend2, &blend2);
        parameters->Set(ParamTable::kBlend3, &blendBetween);
        parameters->Set(ParamTable::kDiffuse, &mesh.diffuse);
        if (mesh.frameBounds) {
            const MeshBox& from = mesh.frameBounds[fromFrame].box;
            const MeshBox& to = mesh.frameBounds[toFrame].box;
            const MeshBox& from2 = mesh.frameBounds[fromFrame2].box;
            const MeshBox& to2 = mesh.frameBounds[toFrame2].box;
            FVec3 fromBias = from.centre - from.halfSize;
            FVec3 toBias = to.centre - to.halfSize;
            FVec3 fromBias2 = from2.centre - from2.halfSize;
            FVec3 toBias2 = to2.centre - to2.halfSize;
            FVec3 fromScale = from.centre + from.halfSize - fromBias;
            FVec3 toScale = to.centre + to.halfSize - toBias;
            FVec3 fromScale2 = from2.centre + from2.halfSize - fromBias2;
            FVec3 toScale2 = to2.centre + to2.halfSize - toBias2;
            parameters->Set(ParamTable::kBias3D, &fromBias);
            parameters->Set(ParamTable::kBias3D1, &toBias);
            parameters->Set(ParamTable::kBias3D2, &fromBias2);
            parameters->Set(ParamTable::kBias3D3, &toBias2);
            parameters->Set(ParamTable::kScale3D1, &toScale);
            parameters->Set(ParamTable::kScale3D2, &fromScale2);
            parameters->Set(ParamTable::kScale3D3, &toScale2);
            parameters->Set(ParamTable::kScale3D, &fromScale);
            RenderMesh(i, program, clip, (const Matrix44*)parameters->parameters[ParamTable::kWorld].value, fromFrame,
                       toFrame, fromFrame2, toFrame2, meshMask);
        } else {
            FVec3 bias = mesh.box.centre - mesh.box.halfSize;
            FVec3 scale = mesh.box.centre + mesh.box.halfSize - bias;
            parameters->Set(ParamTable::kBias3D, &bias);
            parameters->Set(ParamTable::kScale3D, &scale);
            RenderMesh(i, program, clip, (const Matrix44*)parameters->parameters[ParamTable::kWorld].value, fromFrame,
                       toFrame, fromFrame2, toFrame2, meshMask);
        }
    }
}
