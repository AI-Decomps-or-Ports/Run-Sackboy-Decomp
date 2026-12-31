#pragma once
#include <string>

#include "AsyncFile.h"
#include "BufferObject.h"
#include "FrustumClip.h"
#include "Pak.h"
#include "Resource.h"
#include "Shaders.h"
#include "Texture.h"
#include "types.h"

/** What the file says about the vertices of a mesh: P position, N normal, L light (a colour), T place in the texture,
 *  C compressed to bytes. */
enum GenericVertexFormat { FORMAT_PN = 0, FORMAT_PNT = 2, FORMAT_PLT = 3, FORMAT_PLTC = 4, FORMAT_PNTC = 5 };

/** The box around a mesh. Compressed vertices count from it. */
struct MeshBounds {
    float centre[3];     /* 0x0 */
    float halfSize[3];   /* 0xc */
    float radius;        /* 0x18, probably */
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
    FVec3 centre;                    /* 0x29c */
    FVec3 halfSize;                  /* 0x2a8 */
    float radius;                    /* 0x2b4 */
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
