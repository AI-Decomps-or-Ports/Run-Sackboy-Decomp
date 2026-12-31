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

Font::Font(const void* file, u32 size, Texture* fontTexture) {
    memset(this, 0, sizeof(*this));
    texture = fontTexture;
    valid = false;
    const char* data = (const char*)file;
    bool isFont = false;
    if (data[0] == 'B' && data[1] == 'M' && data[2] == 'F') {
        u32 offset = 4;
        while (offset < size) {
            BlockType type;
            u32 blockSize = GetBMFontBlockInfo(data, offset, type);
            if (blockSize > size - offset)
                blockSize = size - offset;
            if (type == BLOCK_COMMON) {
                const BMFontCommon* common = (const BMFontCommon*)(data + offset);
                float width = common->scaleW, height = common->scaleH, textHeight = common->lineHeight;
                recipWidth = 1.0f / width;
                recipHeight = 1.0f / height;
                lineHeight = textHeight;
            } else if (type == BLOCK_CHARS) {
                const BMFontChar* chars = (const BMFontChar*)(data + offset);
                u32 count = blockSize / sizeof(BMFontChar);
                for (u32 i = 0; i < count; i++) {
                    const BMFontChar& letter = chars[i];
                    if (letter.id < 256) {
                        float x = letter.x, y = letter.y, width = letter.width, height = letter.height;
                        float xOffset = letter.xOffset, yOffset = letter.yOffset, xAdvance = letter.xAdvance;
                        Glyph& glyph = glyphs[letter.id];
                        glyph.size = FVec2(width, height);
                        glyph.uv0 = FVec2(x * recipWidth, y * recipHeight);
                        glyph.uv1 = FVec2(glyph.uv0.x + width * recipWidth, glyph.uv0.y + height * recipHeight);
                        glyph.offset = FVec2(xOffset, yOffset);
                        glyph.advance = xAdvance;
                    }
                }
            }
            offset += blockSize;
        }
        isFont = true;
    }
    valid = isFont;
}

Font::~Font() { delete texture; }
