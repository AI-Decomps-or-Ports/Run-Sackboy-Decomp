#pragma once
#include <string>

#include "BufferObject.h"
#include "FrustumClip.h"
#include "Pak.h"
#include "Shaders.h"
#include "Texture.h"
#include "types.h"

namespace AsyncFile {
bool IsReady(int request);
char* GetData(int request);
u32 GetSize(int request);
void Release(int request);
void Cancel(int request);
}

/** One part of a model: its vertices, its triangles and the shaders that draw it. */
class GenericMesh {
public:
    enum { PROGRAM_COUNT = 37 };

    VertexBuffer* vertices;          /* 0x0: all frames of the animation, one after another */
    IndexBuffer* indices;            /* 0x4 */
    char* unknown8;                  /* 0x8 */
    int vertexCount;                 /* 0xc: in one frame */
    int indexCount;                  /* 0x10 */
    int frameCount;                  /* 0x14 */
    void* unknown18[4];              /* 0x18, not owned */
    /** The attribute numbers of each shader, for the first frame and for those blended with it. */
    u32 bindings[4][PROGRAM_COUNT];  /* 0x28 */
    /** The shaders to use for one frame, two frames, four frames and with shadows. */
    Shaders::ProgramName program;            /* 0x278 */
    Shaders::ProgramName programBlend;       /* 0x27c */
    Shaders::ProgramName programBlend2Way;   /* 0x280 */
    Shaders::ProgramName programShadow;      /* 0x284 */
    std::string name;                /* 0x288 */
    UNKNOWN(0x28c, 0x290);
    int blendMode;                   /* 0x290: 0 is solid, 1 is transparent, otherwise it adds light */
    UNKNOWN(0x294, 0x298);
    u8 layer;                        /* 0x298: which bit of a layer mask draws it */
    FVec3 centre;                    /* 0x29c */
    FVec3 halfSize;                  /* 0x2a8 */
    float radius;                    /* 0x2b4 */
    FVec4 unknown2b8;                /* 0x2b8 */
    FVec4 unknown2c8;                /* 0x2c8 */
    UNKNOWN(0x2d8, 0x2dc);
    Texture* texture;                /* 0x2dc */

    static int m_metricsIndexCount;
    static int m_metricsMeshCount;

    GenericMesh()
        : vertices(NULL), indices(NULL), unknown8(NULL), vertexCount(0), indexCount(0),
          program((Shaders::ProgramName)0), blendMode(0), layer(0), texture(NULL) {}

    ~GenericMesh() {
        for (int i = 0; i < 4; i++)
            unknown18[i] = NULL;
        delete vertices;
        delete texture;
        delete indices;
        delete[] unknown8;
    }

    bool NameContains(const char* text);
    void Enable(Shaders::ProgramName program, int frame, int nextFrame, int frame2, int nextFrame2);
    int InitBinaryMesh(Pak::File* file, bool unknown1, bool unknown2, bool unknown3);
};

/** A model from a file: some meshes and their textures. */
class GenericModel {
public:
    bool pending;                    /* 0x0: its file is still being loaded */
    int filePosition;                /* 0x4: where to go on reading; -1 when there is no data yet */
    u16 nextMesh;                    /* 0x8 */
    u16 meshStep;                    /* 0xa */
    int request;                     /* 0xc: number of the AsyncFile request */
    GenericModel* previousPending;   /* 0x10: list of the models that are still loading */
    GenericModel* nextPending;       /* 0x14 */
    u32 meshCount;                   /* 0x18 */
    int unknown1c;                   /* 0x1c */
    int textureCount;                /* 0x20 */
    bool noTextures;                 /* 0x24 */
    bool unknown25;                  /* 0x25 */
    bool unknown26;                  /* 0x26 */
    int unknown28;                   /* 0x28 */
    int unknown2c;                   /* 0x2c */
    int unknown30;                   /* 0x30 */
    GenericMesh* meshes;             /* 0x34 */
    Texture** textures;              /* 0x38 */
    FVec3 unknown3c, unknown48;      /* 0x3c: the same as the bounds */
    FVec3 boundsMin, boundsMax;      /* 0x54 */

    static GenericModel* g_pFirstPending;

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
