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

/** One part of a model: its vertices, its triangles and the shaders that draw it. */
class GenericMesh {
public:
    enum { PROGRAM_COUNT = 37 };

    VertexBuffer* vertexBuffer;      /* 0x0: all frames of the animation, one after another */
    IndexBuffer* indexBuffer;        /* 0x4 */
    char* unknown8;                  /* 0x8 */
    int vertexCount;                 /* 0xc: in one frame */
    int indexCount;                  /* 0x10 */
    UNKNOWN(0x14, 0x18);
    int unknown18[4];                /* 0x18 */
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
        : vertexBuffer(NULL), indexBuffer(NULL), unknown8(NULL), vertexCount(0), indexCount(0),
          program((Shaders::ProgramName)0), blendMode(0), layer(0), texture(NULL) {}

    ~GenericMesh() {
        memset(unknown18, 0, sizeof(unknown18));
        delete vertexBuffer;
        delete texture;
        delete indexBuffer;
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
    GenericModel* prev;              /* 0x10: list of the models with pending files */
    GenericModel* next;              /* 0x14 */
    int meshCount;                   /* 0x18 */
    int unknown1c;                   /* 0x1c */
    int textureCount;                /* 0x20 */
    bool noTextures;                 /* 0x24 */
    bool unknown25;                  /* 0x25 */
    bool unknown26;                  /* 0x26 */
    FVec3 unknown28;                 /* 0x28 */
    GenericMesh* meshes;             /* 0x34 */
    Texture** textures;              /* 0x38 */
    FVec3 boundsMin, boundsMax;      /* 0x3c */
    FVec3 unknown54, unknown60;      /* 0x54: a copy of the bounds */

    static GenericModel* g_pFirstPending;

    GenericModel(const char* path, bool setUnknown26, bool noTextures, bool setUnknown25, AsyncFile::Priority priority) {
        request = -1;
        pending = priority != AsyncFile::PRIORITY_0;
        filePosition = -1;
        nextMesh = 0;
        meshStep = 0;
        meshes = NULL;
        textures = NULL;
        meshCount = 0;
        prev = NULL;
        next = NULL;
        this->noTextures = noTextures;
        unknown26 = setUnknown26;
        unknown25 = setUnknown25;
        if (priority != AsyncFile::PRIORITY_0) {
            request = Resource::RequestFile(path, NULL, priority);
            next = g_pFirstPending;
            g_pFirstPending = this;
            if (next)
                next->prev = this;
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

    /** Takes the model out of the list of those with pending files. */
    void RemoveFromPending() {
        pending = false;
        if (g_pFirstPending == this)
            g_pFirstPending = next;
        if (prev)
            prev->next = next;
        if (next)
            next->prev = prev;
        prev = NULL;
        next = NULL;
    }
};
