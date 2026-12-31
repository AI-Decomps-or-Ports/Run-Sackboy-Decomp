#pragma once
#include "types.h"

class Texture;
class VertexBuffer;

/** The stickers that float up behind the first screen of a run. */
class IntroStickers {
public:
    enum { STICKER_COUNT = 16, VERTEX_COUNT = STICKER_COUNT * 6, BUFFER_COUNT = 3 };

    struct Vertex {
        FVec3 position;            /* 0x0 */
        UBNVec4 colour;            /* 0xc */
        FVec2 uv;                  /* 0x10 */

        void Set(const FVec3& newPosition, u32 newColour, float u, float v) {
            position = newPosition;
            colour.Set(newColour);
            uv.x = u;
            uv.y = v;
        }
    };

    FVec3 positions[STICKER_COUNT];    /* 0x0 */
    float angles[STICKER_COUNT];       /* 0xc0, in radians */
    u32 binding;                   /* 0x100: the shader's attribute numbers */
    VertexBuffer* buffers[BUFFER_COUNT];  /* 0x104: used in turn */
    int currentBuffer;             /* 0x110 */
    Texture* texture;              /* 0x114: four by four stickers */
    float fade;                    /* 0x118: 1 visible, 0 gone */

    IntroStickers();
    ~IntroStickers();
    void Update(float deltaTime, bool fadeOut);
    void Render();
};
