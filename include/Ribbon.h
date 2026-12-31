#pragma once
#include "types.h"

class Texture;
class VertexBuffer;

/** A glowing trail: a strip between two moving edges, with the newest section at the end. */
class Ribbon {
public:
    struct Vertex {
        FVec3 position;          /* 0x0 */
        FVec2 uv;                /* 0xc */
        UBNVec4 colour;          /* 0x14 */
    };

    int alphaStep;               /* 0x0: how much more visible each section is than the one before */
    int sectionCount;            /* 0x4 */
    int currentBuffer;           /* 0x8 */
    Texture* texture;            /* 0xc */
    VertexBuffer* buffers[3];    /* 0x10: used in turn */
    Vertex* vertices;            /* 0x1c: two for each section */
    u32 binding;                 /* 0x20 */
    bool isFirstSection;         /* 0x24 */
    FVec3* velocities;           /* 0x28, for each vertex */

    Ribbon(int sections, Texture* ribbonTexture);
    ~Ribbon();
    void AddSection(const FVec3& left, const FVec3& right, const FVec3& leftVelocity, const FVec3& rightVelocity,
                    u32 colour);
    void Translate(const FVec3& offset);
    void Render();
};
