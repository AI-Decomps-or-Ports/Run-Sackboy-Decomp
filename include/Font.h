#pragma once
#include "types.h"

class Texture;

/** A letter in the texture of a Font. */
struct Glyph {
    FVec2 size;          /* 0x0 */
    FVec2 uv0;           /* 0x8 */
    FVec2 uv1;           /* 0x10 */
    FVec2 offset;        /* 0x18 */
    float advance;       /* 0x20 */
};

/** Parts of a BMFont file. */
enum BlockType {
    BLOCK_INFO = 1,
    BLOCK_COMMON,
    BLOCK_PAGES,
    BLOCK_CHARS
};

/** A font whose letters are all in one texture, made with the tool BMFont. */
class Font {
public:
    bool valid;              /* 0x0 */
    float recipWidth, recipHeight;  /* 0x4: 1 / size of the texture */
    float lineHeight;        /* 0xc */
    Glyph glyphs[256];       /* 0x10 */
    Texture* texture;        /* 0x2410 */

    Font(const void* data, u32 size, Texture* fontTexture);
    ~Font();
};
