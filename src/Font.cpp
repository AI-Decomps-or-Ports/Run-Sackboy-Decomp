#include "Font.h"

#include <string.h>

#include "Texture.h"

/** Reads the head of the next part of a BMFont file. Returns the size of the part. */
u32 GetBMFontBlockInfo(const char* data, u32& offset, BlockType& type) {
    const u8* head = (const u8*)data + offset;
    type = (BlockType)head[0];
    u32 size = head[1] | head[2] << 8 | head[3] << 16 | head[4] << 24;
    offset += 5;
    return size;
}

/** One letter in a BMFont file. */
struct __attribute__((packed)) BMFontChar {
    u32 id;
    u16 x, y;
    u16 width, height;
    short xOffset, yOffset;
    short xAdvance;
    u8 page;
    u8 channel;
};

/** The start of the "common" part of a BMFont file. */
struct __attribute__((packed)) BMFontCommon {
    u16 lineHeight;
    u16 base;
    u16 scaleW, scaleH;
};

Font::Font(const void* data, u32 size, Texture* fontTexture) {
    memset(this, 0, sizeof(*this));
    texture = fontTexture;
    valid = false;
    const char* bytes = (const char*)data;
    if (bytes[0] != 'B' || bytes[1] != 'M' || bytes[2] != 'F')
        return;
    u32 offset = 4;
    while (offset < size) {
        BlockType type;
        u32 blockSize = GetBMFontBlockInfo(bytes, offset, type);
        if (blockSize > size - offset)
            blockSize = size - offset;
        if (type == BLOCK_CHARS) {
            const BMFontChar* chars = (const BMFontChar*)(bytes + offset);
            u32 count = blockSize / sizeof(BMFontChar);
            for (u32 i = 0; i < count; i++) {
                const BMFontChar& letter = chars[i];
                if (letter.id < 256) {
                    Glyph& glyph = glyphs[letter.id];
                    glyph.size.x = letter.width;
                    glyph.size.y = letter.height;
                    glyph.uv0.x = letter.x * recipTextureSize.x;
                    glyph.uv0.y = letter.y * recipTextureSize.y;
                    glyph.uv1.x = glyph.uv0.x + glyph.size.x * recipTextureSize.x;
                    glyph.uv1.y = glyph.uv0.y + glyph.size.y * recipTextureSize.y;
                    glyph.offset.x = letter.xOffset;
                    glyph.offset.y = letter.yOffset;
                    glyph.advance = letter.xAdvance;
                }
            }
        } else if (type == BLOCK_COMMON) {
            const BMFontCommon* common = (const BMFontCommon*)(bytes + offset);
            recipTextureSize.x = 1.0f / common->scaleW;
            recipTextureSize.y = 1.0f / common->scaleH;
            lineHeight = common->lineHeight;
        }
        offset += blockSize;
    }
    valid = true;
}

Font::~Font() { delete texture; }
