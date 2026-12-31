#pragma once
#include "SerialiseObject.h"
#include "types.h"

class IndexBuffer;
class Texture;
class VertexBuffer;
struct SubImage;

/** Lists whose items carry their own next and prev pointers. */
template <class T> inline void ListAdd(T*& first, T* item) {
    item->prev = NULL;
    item->next = first;
    first = item;
    if (item->next)
        item->next->prev = item;
}

template <class T> inline void ListRemove(T*& first, T* item) {
    if (first == item)
        first = item->next;
    if (item->prev)
        item->prev->next = item->next;
    if (item->next)
        item->next->prev = item->prev;
    item->next = NULL;
    item->prev = NULL;
}

namespace Particle {
class Manager;

struct Particle {
    FVec3 position;          /* 0x0 */
    float size;              /* 0xc */
    FVec3 velocity;          /* 0x10 */
    u16 frame;               /* 0x1c: the picture that it starts with */
    u16 is2D;                /* 0x1e */
    float age;               /* 0x20, 0 to 1 probably */
    float rotation;          /* 0x24, degrees */
    float rotationSpeed;     /* 0x28 */
    float unknown2c;         /* 0x2c */
    float recipLifetime;     /* 0x30 */
    FVec4 startColour;       /* 0x34 */
    FVec4 colour;            /* 0x44 */
    Particle* next;          /* 0x54 */
    Particle* prev;          /* 0x58 */

    Particle() {}
};

struct Vertex3D {
    FVec3 position;
    FVec2 uv;
    FVec4 colour;
};

struct Vertex2D {
    FVec2 position;
    FVec2 uv;
    FVec4 colour;
};

/** Corners of each picture of an animation, all in one texture. */
struct SpriteFrames {
    struct Frame { FVec2 uv[4]; };

    int count;               /* 0x0 */
    Frame* frames;           /* 0x4 */

    void Init(SubImage* image, int columns, int rows);
    ~SpriteFrames() { delete[] frames; }
};

/** The settings of one kind of effect, from its text file. */
class EffectParams : public SerialiseObject {
public:
    std::string textureName;     /* 0x20, probably */
    std::string unknown24;       /* 0x24 */
    std::string effectName;      /* 0x28 */
    int columns;                 /* 0x2c: pictures of the animation in the texture */
    int rows;                    /* 0x30 */
    int additive;                /* 0x34 */
    int randomFrame;             /* 0x38 */
    int randomRotation;          /* 0x3c */
    UNKNOWN(0x40, 0x60);
    float lifetimeMin, lifetimeMax;              /* 0x60 */
    float sizeMin, sizeMax;                      /* 0x68 */
    float rotationSpeedMin, rotationSpeedMax;    /* 0x70 */
    float speedMin, speedMax;                    /* 0x78 */
    FVec3 velocity;                              /* 0x80 */
    FVec4 colour;                                /* 0x8c */
    float radiusMin, radiusMax;                  /* 0x9c: how far from the middle the particles start */
    std::string unknownA4;       /* 0xa4 */
    int shape;                   /* 0xa8: 1 is a box, otherwise round */
    std::string dependencyName;  /* 0xac: another effect that this one starts */
    int dependency;              /* 0xb0: its number */
    int hasDependency;           /* 0xb4 */
    SpriteFrames spriteFrames;   /* 0xb8 */

    EffectParams(const char* path, Texture* texture);
};

class Effect {
public:
    Particle* first;             /* 0x0 */
    EffectParams params;         /* 0x4 */
    Manager* manager;            /* 0xc4 */
    Effect* next;                /* 0xc8 */

    Effect(Manager* owner, const char* path, Texture* texture)
        : first(NULL), params(path, texture), manager(owner), next(NULL) {}

    void Update(float deltaTime, const FVec3& right, const FVec3& up, const FVec3& forward, float scrollX);
    void Reset();
    bool Add(const FVec3& position, const FVec3& velocity, int count);
    bool Add2D(const FVec2& position, const FVec2& velocity, int count);
    void GenerateBoxVectors2D(FVec3& outSpeed, FVec3& outOffset, float speedMin, float speedMax, float radiusMin,
                              float radiusMax);
    void GenerateBoxVectors(FVec3& outSpeed, FVec3& outOffset, float speedMin, float speedMax, float radiusMin,
                            float radiusMax);
};

class Manager {
public:
    int effectCount;             /* 0x0 */
    Effect* effects[64];         /* 0x4 */
    Effect* firstAdditive;       /* 0x104: the effects, in two lists */
    Effect* firstAlpha;          /* 0x108 */
    Texture* texture;            /* 0x10c */
    int additiveCount;           /* 0x110: particles to draw in this picture */
    int alphaCount;              /* 0x114 */
    int additiveCount2D;         /* 0x118 */
    int alphaCount2D;            /* 0x11c */
    Particle* particles;         /* 0x120 */
    Particle* firstFree;         /* 0x124 */
    int currentBuffer;           /* 0x128 */
    int vertexCount;             /* 0x12c */
    int vertexCount2D;           /* 0x130 */
    Vertex3D* vertices;          /* 0x134 */
    Vertex2D* vertices2D;        /* 0x138 */
    u32 binding;                 /* 0x13c */
    u32 binding2D;               /* 0x140 */
    IndexBuffer* indexBuffer;    /* 0x144 */
    VertexBuffer* vertexBuffers[3];      /* 0x148: used in turn */
    VertexBuffer* vertexBuffers2D[3];    /* 0x154 */
    /* Where falling particles such as the snow are, across the screen and along the road. */
    FVec2 areaMin;               /* 0x160 */
    FVec2 areaMax;               /* 0x168 */
    FVec2 areaSize;              /* 0x170 */

    void SetAreaMin(const FVec2& position) {
        areaMin = position;
        areaSize.x = areaMax.x - areaMin.x;
        areaSize.y = areaMax.y - areaMin.y;
    }
    void SetAreaMax(const FVec2& position) {
        areaMax = position;
        areaSize.x = areaMax.x - areaMin.x;
        areaSize.y = areaMax.y - areaMin.y;
    }

    Manager(int maxParticles, int maxParticles2D)
        : effectCount(0), firstAdditive(NULL), firstAlpha(NULL), texture(NULL), additiveCount(0), alphaCount(0),
          additiveCount2D(0), alphaCount2D(0), particles(NULL), firstFree(NULL), currentBuffer(0), vertexCount(0),
          vertexCount2D(0), areaMin(-10.0f, 0.0f), areaMax(10.0f, 30.0f) {
        areaSize.x = areaMax.x - areaMin.x;
        areaSize.y = areaMax.y - areaMin.y;
        Init(maxParticles, maxParticles2D);
    }
    void Init(int maxParticles, int maxParticles2D);
    ~Manager();
    u32 CreateEffect(const char* path);
    void UpdateDependencies();
    bool Add(u32 effect, const FVec3& position, const FVec3& velocity, int count);
    bool Add(u32 effect, const FVec3& position, int count);
    bool Add2D(u32 effect, const FVec2& position, const FVec2& velocity, int count);
    bool Add2D(u32 effect, const FVec2& position, int count);
    void Update(float deltaTime, const Matrix44& view, float scrollX);
    void Reset();
    void Render();
    void Advance();
    void Render2D();

    /** Takes a particle from those that are not in use; null if there is none left. */
    Particle* Allocate() {
        Particle* particle = firstFree;
        if (particle)
            ListRemove(firstFree, particle);
        return particle;
    }
};
}
