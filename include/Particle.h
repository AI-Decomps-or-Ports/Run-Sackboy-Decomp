#pragma once
#include <math.h>
#include <stdlib.h>

#include "Crc.h"
#include "SerialiseObject.h"
#include "Texture.h"
#include "VertexFormat.h"
#include "types.h"

class IndexBuffer;
class Texture;
class VertexBuffer;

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

namespace VeryRandom { u32 Get(); }

namespace Particle {
class Effect;
class Manager;

struct Particle {
    FVec3 position;          /* 0x0 */
    float size;              /* 0xc */
    FVec3 velocity;          /* 0x10 */
    u16 frame;               /* 0x1c: the picture that it starts with */
    u16 is2D;                /* 0x1e */
    float age;               /* 0x20, seconds */
    float rotation;          /* 0x24, degrees */
    float rotationSpeed;     /* 0x28 */
    float lifePart;          /* 0x2c: how much of its life is over, 0 to 1 */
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

    VERTEX_FORMAT_BEGIN
    VERTEX_FIELD(FVec3, position)
    VERTEX_FIELD(FVec2, texcoord)
    VERTEX_FIELD(FVec4, color)
    VERTEX_FORMAT_END
};

struct Vertex2D {
    FVec2 position;
    FVec2 uv;
    FVec4 colour;

    VERTEX_FORMAT_BEGIN
    VERTEX_FIELD(FVec2, position)
    VERTEX_FIELD(FVec2, texcoord)
    VERTEX_FIELD(FVec4, color)
    VERTEX_FORMAT_END
};

/** Corners of each picture of an animation, all in one texture. */
struct SpriteFrames {
    struct Frame { FVec2 uv[4]; };

    int count;               /* 0x0 */
    Frame* frames;           /* 0x4 */

    SpriteFrames() : frames(NULL) {}
    void Init(SubImage* image, int columns, int rows) {
        count = columns * rows;
        frames = new Frame[count];
        float left = image->u0, top = 1.0f - image->v0;
        float width = (image->u1 - left) / columns;
        float height = (1.0f - image->v1 - top) / rows;
        for (int row = 0; row < rows; row++) {
            for (int column = 0; column < columns; column++) {
                float u = left + width * column, v = top + height * row;
                int frame = row * columns + column;
                frames[frame].uv[0] = FVec2(u, v);
                frames[frame].uv[1] = FVec2(u + width, v);
                frames[frame].uv[2] = FVec2(u + width, v + height);
                frames[frame].uv[3] = FVec2(u, v + height);
            }
        }
    }
    ~SpriteFrames() { delete[] frames; }
};

/** The settings of one kind of effect, from its text file in Config/Particles. */
class EffectParams : public SerialiseObject {
public:
    std::string filePath;        /* 0x20 */
    std::string effectName;      /* 0x24 */
    std::string imageName;       /* 0x28: in the texture with all pictures */
    int columns;                 /* 0x2c: pictures of the animation in the image */
    int rows;                    /* 0x30 */
    int additive;                /* 0x34 */
    int randomFrame;             /* 0x38 */
    int randomRotation;          /* 0x3c */
    int loop;                    /* 0x40 */
    int wrapX, wrapY;            /* 0x44: particles that leave the area come back on the other side */
    float fade;                  /* 0x4c: part of the life in which a particle fades */
    float stretch;               /* 0x50: in the direction of motion */
    float gravity;               /* 0x54 */
    float airResistance;         /* 0x58 */
    float framesPerSecond;       /* 0x5c */
    float lifetimeMin, lifetimeMax;              /* 0x60 */
    float sizeMin, sizeMax;                      /* 0x68 */
    float rotationSpeedMin, rotationSpeedMax;    /* 0x70 */
    float speedMin, speedMax;                    /* 0x78 */
    FVec3 velocity;                              /* 0x80 */
    FVec4 colour;                                /* 0x8c */
    float radiusMin, radiusMax;                  /* 0x9c: how far from the middle the particles start */
    std::string emitterShape;    /* 0xa4: "sphere" or "box" */
    int shape;                   /* 0xa8: 1 is a box, otherwise round */
    std::string spawnEffectName; /* 0xac: another effect that a particle starts when it dies */
    int spawnEffect;             /* 0xb0: its number */
    int spawnCount;              /* 0xb4 */
    SpriteFrames spriteFrames;   /* 0xb8 */

    /** ORIGINAL BEHAVIOR: framesPerSecond has no default value, so every file has to set it. */
    EffectParams(const char* name, Texture* texture)
        : effectName(name), imageName("spark"), columns(1), rows(1), additive(0), randomFrame(0), randomRotation(0),
          loop(1), wrapX(0), wrapY(0), fade(1.0f), stretch(0.0f), gravity(0.0f), airResistance(1.0f), lifetimeMin(1.0f),
          lifetimeMax(2.0f), sizeMin(0.5f), sizeMax(0.5f), rotationSpeedMin(0.0f), rotationSpeedMax(0.0f), speedMin(0.0f),
          speedMax(1.0f), velocity(0.0f, 0.0f, 0.0f), colour(1.0f, 1.0f, 1.0f, 1.0f), radiusMin(0.0f), radiusMax(0.0f),
          emitterShape("sphere"), spawnEffectName(""), spawnEffect(0), spawnCount(0) {
        const char* const SEPARATOR =
            "////////////////////////////////////////////////////////////"
            "/////////////////////////////////////////////////////////";
        AddHeading(SEPARATOR);
        AddHeading("Particle effect");
        AddHeading(SEPARATOR);
        AddHeading("");
        Add(&effectName, "effectName", "Unique name for this effect");
        Add(&imageName, "imageName", "Name of image within texture atlas");
        Add(&columns, "sheetWidth", "Number of frames on one row of image");
        Add(&rows, "sheetHeight", "Number of rows of frames in image");
        Add(&framesPerSecond, "framesPerSecond", "Number of frames per second in animation");
        Add(&additive, "additive", "Additive? (1=yes, 0=no)");
        Add(&randomFrame, "randomFrame", "Randomise start frame? (1=yes, 0=no)");
        Add(&randomRotation, "randomRotation", "Randomise start rotation (1=yes, 0=no)");
        Add(&fade, "fade", "Fade duration (1.0 = fade over whole life, 0.0 = no fade)");
        Add(&loop, "loop", "Loop animation? (1=yes, 0=no)");
        Add(&wrapX, "wrapx", "X Position wrap? (1=yes, 0=no)");
        Add(&wrapY, "wrapy", "Y Position wrap? (1=yes, 0=no)");
        Add(&stretch, "stretch",
            "Stretch in direction of motion? (0=no, >0.0=factor to stretch, 1.0 means use last frame pos)");
        Add(&gravity, "gravity", "Gravity acceleration");
        Add(&airResistance, "airResist",
            "Factor controlling air resistance: 1.0 means no effect, < 1.0 slows over time");
        Add(&lifetimeMin, "minLife", "Minimum life time for generated particles");
        Add(&lifetimeMax, "maxLife", "Maximum life time for generated particles");
        Add(&sizeMin, "minSize", "Minimum size for a particle");
        Add(&sizeMax, "maxSize", "Maximum size for a particle");
        Add(&rotationSpeedMin, "randomRotateVelocityMin", "degrees per second minimum rotation vel");
        Add(&rotationSpeedMax, "randomRotateVelocityMax", "degrees per second maximum rotation vel");
        Add(&speedMin, "randomVelocityMin",
            "Scale for min random addition to initial velocity: 1.0 means from -1.0 to 1.0");
        Add(&speedMax, "randomVelocityMax",
            "Scale for max random addition to initial velocity: 1.0 means from -1.0 to 1.0");
        Add(&velocity, "initialVelocity", "Initial velocity");
        Add(&radiusMin, "initialOffsetMin", "Initial minimum offset to apply from emitter source");
        Add(&radiusMax, "initialOffsetMax", "Initial maximum offset to apply from emitter source");
        Add(&emitterShape, "emitterShape", "shape of emitter (sphere, box)");
        Add(&colour, "rgba", "RGBA for generated particles");
        Add(&spawnEffectName, "spawnEffectName", "Name of effect to spawn when a particle dies");
        Add(&spawnCount, "spawnCount", "Number of particles to spawn when a particle dies");

        filePath = "Config/Particles/" + effectName + ".txt";
        SerialiseIn(filePath.c_str());
        if (emitterShape == "sphere")
            shape = 0;
        if (emitterShape == "box")
            shape = 1;
        spriteFrames.Init(FindImage(texture, StringCrc32(imageName.c_str())), columns, rows);
    }

    static SubImage* FindImage(Texture* texture, u32 nameCrc) {
        for (u32 i = 0; i < (u32)texture->subImageCount; i++)
            if (texture->subImages[i].nameCrc == nameCrc)
                return &texture->subImages[i];
        return NULL;
    }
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

inline float Random(float min, float max) {
    return min + (max - min) * ((VeryRandom::Get() & 0x7fff) * (1.0f / 32767.0f));
}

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

    /** Starts some particles. Returns false when no more are free. */
    bool Add(const FVec3& position, const FVec3& velocity, int count) {
        int frameCount = params.columns * params.rows;
        if (params.randomFrame == 0)
            frameCount = 1;
        for (int i = 0; i < count; i++) {
            Particle* particle = manager->Allocate();
            if (!particle)
                return false;
            float lifetime = Random(params.lifetimeMin, params.lifetimeMax);
            FVec3 speed;
            FVec3 start = position;
            float speedMax = params.speedMax, speedMin = params.speedMin;
            float radiusMax = params.radiusMax, radiusMin = params.radiusMin;
            if (params.shape == 1) {
                GenerateBoxVectors(speed, start, speedMin, speedMax, radiusMin, radiusMax);
                start.x += position.x;
                start.y += position.y;
                start.z += position.z;
            } else {
                FVec3 direction(Random(-1.0f, 1.0f), Random(-1.0f, 1.0f), 0.0f);
                float length = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
                direction.x /= length;
                direction.y /= length;
                direction.z /= length;
                float distanceSpeed = Random(speedMin, speedMax);
                float radius = Random(radiusMin, radiusMax);
                speed.x = direction.x * distanceSpeed;
                speed.y = direction.y * distanceSpeed;
                speed.z = direction.z * distanceSpeed;
                start.x = direction.x * radius;
                start.y = direction.y * radius;
                start.z = direction.z * radius;
                start = FVec3(position.x + start.x, position.y + start.y, position.z + start.z);
            }
            float rotation = 0.0f;
            if (params.randomRotation)
                rotation = Random(0.0f, 360.0f);
            float rotationSpeed = 0.0f;
            if (params.rotationSpeedMin != 0.0f || params.rotationSpeedMax != 0.0f)
                rotationSpeed = Random(params.rotationSpeedMin, params.rotationSpeedMax);
            particle->is2D = 0;
            particle->position = start;
            particle->size = Random(params.sizeMin, params.sizeMax);
            particle->velocity.x = params.velocity.x + speed.x + velocity.x;
            particle->velocity.y = params.velocity.y + speed.y + velocity.y;
            particle->velocity.z = params.velocity.z + speed.z + velocity.z;
            particle->age = 0.0f;
            particle->rotation = rotation;
            particle->rotationSpeed = rotationSpeed;
            particle->lifePart = 0.0f;
            particle->recipLifetime = 1.0f / lifetime;
            particle->startColour = params.colour;
            particle->colour = params.colour;
            particle->frame = rand() % frameCount;
            ListAdd(first, particle);
        }
        return true;
    }

    bool Add2D(const FVec2& position, const FVec2& velocity, int count) {
        int frameCount = params.columns * params.rows;
        if (params.randomFrame == 0)
            frameCount = 1;
        for (int i = 0; i < count; i++) {
            Particle* particle = manager->Allocate();
            if (!particle)
                return false;
            float lifetime = Random(params.lifetimeMin, params.lifetimeMax);
            FVec3 speed;
            FVec3 start(position.x, position.y, 0.0f);
            float speedMax = params.speedMax, speedMin = params.speedMin;
            float radiusMax = params.radiusMax, radiusMin = params.radiusMin;
            if (params.shape == 1) {
                GenerateBoxVectors2D(speed, start, speedMin, speedMax, radiusMin, radiusMax);
                start += FVec3(position.x, position.y, 0.0f);
            } else {
                FVec3 direction(Random(-1.0f, 1.0f), Random(-1.0f, 1.0f), 0.0f);
                float length = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
                direction.x /= length;
                direction.y /= length;
                direction.z /= length;
                float distanceSpeed = Random(speedMin, speedMax);
                float radius = Random(radiusMin, radiusMax);
                speed.x = direction.x * distanceSpeed;
                speed.y = direction.y * distanceSpeed;
                speed.z = direction.z * distanceSpeed;
                start.x = direction.x * radius;
                start.y = direction.y * radius;
                start.z = direction.z * radius;
                start += FVec3(position.x, position.y, 0.0f);
            }
            float rotation = 0.0f;
            if (params.randomRotation)
                rotation = Random(0.0f, 360.0f);
            float rotationSpeed = 0.0f;
            if (params.rotationSpeedMin != 0.0f || params.rotationSpeedMax != 0.0f)
                rotationSpeed = Random(params.rotationSpeedMin, params.rotationSpeedMax);
            particle->is2D = 1;
            particle->position.x = start.x;
            particle->position.y = start.y;
            particle->position.z = 0.0f;
            particle->size = Random(params.sizeMin, params.sizeMax);
            particle->velocity.x = params.velocity.x + speed.x + velocity.x;
            particle->velocity.y = params.velocity.y + speed.y + velocity.y;
            particle->velocity.z = params.velocity.z + speed.z + 0.0f;
            particle->age = 0.0f;
            particle->rotation = rotation;
            particle->rotationSpeed = rotationSpeed;
            particle->lifePart = 0.0f;
            particle->recipLifetime = 1.0f / lifetime;
            particle->startColour = params.colour;
            particle->colour = params.colour;
            particle->frame = rand() % frameCount;
            ListAdd(first, particle);
        }
        return true;
    }

    void GenerateBoxVectors2D(FVec3& outSpeed, FVec3& outOffset, float speedMin, float speedMax, float radiusMin,
                                      float radiusMax) {
        float x = Random(0.0f, 1.0f);
        float y = Random(0.0f, 1.0f);
        outSpeed.x = (speedMax - speedMin) * x + speedMin;
        outSpeed.y = (speedMax - speedMin) * y + speedMin;
        outSpeed.z = 0.0f;
        outOffset.x = (radiusMax - radiusMin) * x + radiusMin;
        outOffset.y = (radiusMax - radiusMin) * y + radiusMin;
        outOffset.z = 0.0f;
        if (VeryRandom::Get() & 1) {
            outSpeed.x = -outSpeed.x;
            outOffset.x = -outOffset.x;
        }
        if (VeryRandom::Get() & 1) {
            outSpeed.y = -outSpeed.y;
            outOffset.y = -outOffset.y;
        }
    }

    void GenerateBoxVectors(FVec3& outSpeed, FVec3& outOffset, float speedMin, float speedMax, float radiusMin,
                                    float radiusMax) {
        float x = Random(0.0f, 1.0f);
        float y = Random(0.0f, 1.0f);
        float z = Random(0.0f, 1.0f);
        outSpeed.x = (speedMax - speedMin) * x + speedMin;
        outSpeed.y = (speedMax - speedMin) * y + speedMin;
        outSpeed.z = (speedMax - speedMin) * z + speedMin;
        outOffset.x = (radiusMax - radiusMin) * x + radiusMin;
        outOffset.y = (radiusMax - radiusMin) * y + radiusMin;
        outOffset.z = (radiusMax - radiusMin) * z + radiusMin;
        if (VeryRandom::Get() & 1) {
            outSpeed.x = -outSpeed.x;
            outOffset.x = -outOffset.x;
        }
        if (VeryRandom::Get() & 1) {
            outSpeed.y = -outSpeed.y;
            outOffset.y = -outOffset.y;
        }
        if (VeryRandom::Get() & 1) {
            outSpeed.z = -outSpeed.z;
            outOffset.z = -outOffset.z;
        }
    }
};
}
