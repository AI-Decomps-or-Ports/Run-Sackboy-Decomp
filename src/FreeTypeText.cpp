#include <stdio.h>
#include <string.h>
#include <vector>

#include "FreeType.h"
#include "FreeTypeFont.h"
#include "Crc.h"
#include "Resource.h"
#include "Texture.h"
#include "Utf8.h"

/** A font file that is open. */
struct FTFontCache {
    const char* name;
    FT_Face face;
    int unknown8;        /* never set */
};

/** Where a character goes. The entry of a line's end holds where the line began and how wide it is. */
struct FTStringMetrics {
    union {
        u16 x;
        u16 lineStart;
    };
    union {
        u16 y;
        u16 lineWidth;
    };
    u32 glyph;
};

struct FTStringBounds {
    int left, top, right, bottom;
};

enum { CACHE_SIZE = 64 };

/** A text that is drawn already. */
struct FTStringCache {
    bool used;           /* 0x0: since the last UpdateCache */
    u32 crc;             /* 0x4: of the text */
    int face;            /* 0x8 */
    int size;            /* 0xc */
    Texture* texture;    /* 0x10 */
    FreeTypeFont::Metrics metrics;  /* 0x14 */

    FTStringCache() : used(false), crc(0), face(-1), size(0), texture(0) {}
};

namespace Resource { int GetFontRegion(); }

FTStringCache g_ftStringCache[CACHE_SIZE];
int g_ftStringCurrent;
FT_Library g_ftLibrary;
std::vector<FTFontCache> g_ftFonts;
u32 g_ftStringUTF32[513];
u32 g_ftStringLength;
FTStringBounds g_ftStringBounds;
FTStringMetrics g_ftStringMetrics[513];

bool FreeTypeFontInit() {
    if (!g_ftLibrary && FT_Init_FreeType(&g_ftLibrary)) {
        g_ftLibrary = 0;
        return false;
    }
    return true;
}

/** Opens a font file, or finds it if it is open already. Returns its number, or -1. */
int AddFace(const char* name) {
    for (u32 i = 0; i < g_ftFonts.size(); i++)
        if (strcmp(name, g_ftFonts[i].name) == 0)
            return i;

    FTFontCache font;
    font.name = name;
    u32 size = 0;
    char path[256];
    sprintf(path, "Fonts/%s", name);
    char* data;
    if (Resource::FileExists(path, "ttf") == true)
        data = Resource::LoadFile(path, "ttf", size);
    else if (Resource::FileExists(path, "otf") == true)
        data = Resource::LoadFile(path, "otf", size);
    else
        return -1;
    if (!data)
        return -1;
    if (FT_New_Memory_Face(g_ftLibrary, (const u8*)data, size, 0, &font.face))
        return -1;
    g_ftFonts.push_back(font);
    return g_ftFonts.size() - 1;
}

/** Whether `length` bytes are a well-formed character. */
bool isLegalUTF8(const u8* source, int length) {
    u8 a;
    const u8* end = source + length;
    switch (length) {
        default:
            return false;
        case 4:
            if ((a = *--end) < 0x80 || a > 0xbf)
                return false;
        case 3:
            if ((a = *--end) < 0x80 || a > 0xbf)
                return false;
        case 2:
            if ((a = *--end) < 0x80 || a > 0xbf)
                return false;
            switch (*source) {
                case 0xe0:
                    if (a < 0xa0)
                        return false;
                    break;
                case 0xed:
                    if (a > 0x9f)
                        return false;
                    break;
                case 0xf0:
                    if (a < 0x90)
                        return false;
                    break;
                case 0xf4:
                    if (a > 0x8f)
                        return false;
                    break;
            }
        case 1:
            if (*source >= 0x80 && *source < 0xc2)
                return false;
    }
    return *source <= 0xf4;
}

/** Arabic or Hebrew: everything from U+0600 on that is written from right to left. */
static inline bool IsArabic(u32 character) {
    if (character < 0x600)
        return false;
    return character < 0x700 || (character >= 0x750 && character < 0x780) ||
           (character >= 0x8a0 && character < 0x900) || (character >= 0xfb50 && character < 0xfe00) ||
           (character >= 0xfe70 && character < 0xff00) || (character >= 0x10e60 && character < 0x10e80) ||
           (character >= 0x1ee00 && character < 0x1ef00);
}

static inline void Reverse(u32* text, int start, int end) {
    int count = (end - start) >> 1;
    for (int i = 0; i < count; i++) {
        u32 other = text[end - 1 - i];
        text[end - 1 - i] = text[start + i];
        text[start + i] = other;
    }
}

/** Reverses a part of a text without the spaces at its end. */
static inline void ReverseTrimmed(u32* text, int start, int end) {
    while (end > 1 && (text[end - 1] == '\t' || text[end - 1] == ' '))
        end--;
    Reverse(text, start, end);
}

/** Turns every line around, but keeps the parts that are not Arabic in their order.
 *  ORIGINAL BEHAVIOR: this is done to all lines, but a line without Arabic comes out as it was. */
void ReorderArabic(u32* text) {
    int otherStart = -1;
    int lineStart = -1;
    int i = 0;
    u32 character;
    do {
        character = text[i];
        if (character == 0 || character == '\n' || character == '\r') {
            if (otherStart != -1)
                ReverseTrimmed(text, otherStart, i);
            otherStart = -1;
            if (lineStart != -1)
                Reverse(text, lineStart, i);
            lineStart = -1;
        } else if (character > ' ') {
            if (lineStart == -1)
                lineStart = i;
            bool arabic = IsArabic(character);
            if (otherStart == -1) {
                if (!arabic)
                    otherStart = i;
            } else if (arabic) {
                ReverseTrimmed(text, otherStart, i);
                otherStart = -1;
            }
        }
        i++;
    } while (character);
}

/** Works out where every character of a text goes. */
bool EvaluateStringMetrics(int font, int size, const char* text, u32 maxLength, FreeTypeFont::Justify justify) {
    FT_Face face = g_ftFonts[font].face;
    FT_Set_Pixel_Sizes(face, size, size);
    if (!text || !*text) {
        g_ftStringUTF32[0] = 0;
        g_ftStringLength = 0;
        g_ftStringBounds.left = 0;
        g_ftStringBounds.top = 0;
        g_ftStringBounds.right = 0;
        g_ftStringBounds.bottom = 0;
        return true;
    }

    FT_GlyphSlotRec* slot = face->glyph;
    UTF8toUTF32((const u8*)text, g_ftStringUTF32, &g_ftStringLength, false, maxLength);
    ReorderArabic(g_ftStringUTF32);
    bool hasKerning = (face->faceFlags & FT_FACE_FLAG_KERNING) != 0;
    FT_Glyph glyph = 0;
    int x = 0, y = 0;
    u32 previous = 0;
    u32 loaded = 0xffffffff;
    int count = 0;
    int lineStart = 0;
    int lineLeft = 32000, lineRight = -32000;
    g_ftStringBounds.left = 32000;
    g_ftStringBounds.top = 32000;
    g_ftStringBounds.right = -32000;
    g_ftStringBounds.bottom = -32000;
    u32 length = g_ftStringLength > maxLength ? maxLength : g_ftStringLength;
    for (u32 i = 0; i < length; i++) {
        u32 character = g_ftStringUTF32[i];
        if (character == '\r') {
            count++;
            continue;
        }
        if (character == '\n') {
            g_ftStringMetrics[count].lineStart = lineStart;
            g_ftStringMetrics[count].lineWidth = lineRight - lineLeft;
            count++;
            lineStart = i + 1;
            y -= face->size->height >> 6;
            x = 0;
            lineLeft = 32000;
            lineRight = -32000;
            previous = 0;
            continue;
        }
        u32 index = FT_Get_Char_Index(face, character);
        if (hasKerning && previous && index) {
            FT_Vector kerning;
            FT_Get_Kerning(face, previous, index, 0, &kerning);
            x += kerning.x >> 6;
        }
        g_ftStringMetrics[count].x = x;
        g_ftStringMetrics[count].y = y;
        g_ftStringMetrics[count].glyph = index;
        if (index != loaded) {
            if (glyph) {
                FT_Done_Glyph(glyph);
                glyph = 0;
            }
            if (FT_Load_Glyph(face, index, 0))
                continue;
            if (FT_Get_Glyph(face->glyph, &glyph))
                continue;
            loaded = index;
        }
        FT_BBox box;
        FT_Glyph_Get_CBox(glyph, FT_GLYPH_BBOX_PIXELS, &box);
        box.xMin += x;
        box.xMax += x;
        box.yMin += y;
        box.yMax += y;
        long bottom = box.yMin;
        box.yMin = -box.yMax;
        box.yMax = -bottom;
        if (box.xMin < g_ftStringBounds.left)
            g_ftStringBounds.left = box.xMin;
        if (box.yMin < g_ftStringBounds.top)
            g_ftStringBounds.top = box.yMin;
        if (box.xMax > g_ftStringBounds.right)
            g_ftStringBounds.right = box.xMax;
        if (box.yMax > g_ftStringBounds.bottom)
            g_ftStringBounds.bottom = box.yMax;
        if (box.xMax > lineRight)
            lineRight = box.xMax;
        if (box.xMin < lineLeft)
            lineLeft = box.xMin;
        x += slot->advance.x >> 6;
        previous = index;
        count++;
    }
    if (glyph) {
        FT_Done_Glyph(glyph);
        glyph = 0;
    }
    g_ftStringMetrics[count].lineStart = lineStart;
    g_ftStringMetrics[count].lineWidth = lineRight - lineLeft;

    if (justify == FreeTypeFont::JUSTIFY_CENTRE || justify == FreeTypeFont::JUSTIFY_RIGHT) {
        int width = g_ftStringBounds.right - g_ftStringBounds.left;
        for (u32 i = 0; i < g_ftStringLength + 1; i++) {
            if (g_ftStringUTF32[i] == 0 || g_ftStringUTF32[i] == '\n') {
                u32 space = width - g_ftStringMetrics[i].lineWidth;
                if (justify == FreeTypeFont::JUSTIFY_CENTRE)
                    space >>= 1;
                for (u32 j = g_ftStringMetrics[i].lineStart; j < i; j++)
                    g_ftStringMetrics[j].x += space;
            }
        }
    }
    return true;
}

FreeTypeFont::FreeTypeFont(const char* path0, const char* path1, const char* path2, const char* path3, const char* path4,
                           const char* path5, const char* path6, float scale0, float scale1, float scale2, float scale3,
                           float scale4, float scale5, float scale6) {
    if (!FreeTypeFontInit())
        return;
    faces[0].index = AddFace(path0);
    faces[0].scale = scale0;
    if (!path1)
        path1 = path0;
    faces[1].index = AddFace(path1);
    faces[1].scale = scale1;
    if (!path2)
        path2 = path0;
    faces[2].index = AddFace(path2);
    faces[2].scale = scale2;
    if (!path3)
        path3 = path0;
    faces[3].index = AddFace(path3);
    faces[3].scale = scale3;
    if (!path4)
        path4 = path0;
    faces[4].index = AddFace(path4);
    faces[4].scale = scale4;
    if (!path5)
        path5 = path0;
    faces[5].index = AddFace(path5);
    faces[5].scale = scale5;
    if (!path6)
        path6 = path0;
    faces[6].index = AddFace(path6);
    faces[6].scale = scale6;
}

FreeTypeFont::~FreeTypeFont() {}

/** Draws a text into a new texture. Returns null if there is nothing to draw. */
Texture* FreeTypeFont::Render(const char* text, int size, Metrics& outMetrics, Justify justify) {
    const Face& font = faces[Resource::GetFontRegion()];
    int pixelSize = (int)(size * font.scale);
    FT_Face face = g_ftFonts[font.index].face;
    FT_Set_Pixel_Sizes(face, pixelSize, pixelSize);
    FT_GlyphSlotRec* slot = face->glyph;
    EvaluateStringMetrics(font.index, pixelSize, text, 0xffffffff, justify);
    int width = g_ftStringBounds.right - g_ftStringBounds.left + 2;
    int height = g_ftStringBounds.bottom - g_ftStringBounds.top + 2;
    if (width < 1 || height < 1)
        return NULL;
    u32* pixels = new u32[width * height];
    u32* fill = pixels;
    for (int i = 0; i < width * height; i++)
        *fill++ = 0xffffff;
    for (u32 i = 0; i < g_ftStringLength; i++) {
        if (g_ftStringUTF32[i] <= ' ')
            continue;
        FT_Load_Glyph(face, g_ftStringMetrics[i].glyph, 0);
        FT_Glyph glyph;
        if (!FT_Get_Glyph(face->glyph, &glyph) && !FT_Render_Glyph(face->glyph, 0)) {
            int rows = slot->rows, columns = slot->width;
            const FTStringMetrics& place = g_ftStringMetrics[i];
            int x = slot->bitmapLeft + (short)place.x + 1 - g_ftStringBounds.left;
            int y = -(slot->bitmapTop + (short)place.y) - g_ftStringBounds.top + 1;
            for (int row = 0; row < rows; row++) {
                const u8* in = &slot->buffer[row * columns];
                for (int column = 0; column < columns; column++) {
                    u32& pixel = pixels[(y + row) * width + x + column];
                    pixel = pixel | *in++ << 24 | 0xffffff;
                }
            }
        }
        /* ORIGINAL BEHAVIOR: also when FT_Get_Glyph failed and there is no glyph. */
        FT_Done_Glyph(glyph);
    }
    Texture* texture = new Texture(width, height, false, 0, 0, -1, true);
    texture->SetWrapU(false);
    texture->SetWrapV(false);
    texture->SetData(pixels);
    delete[] pixels;
    outMetrics.width = g_ftStringBounds.right - g_ftStringBounds.left;
    outMetrics.height = g_ftStringBounds.bottom - g_ftStringBounds.top;
    outMetrics.offsetY = 0.0f;
    return texture;
}

/** Like Render, but texts that were drawn before are kept. The cache owns the texture. */
Texture* FreeTypeFont::RenderWithCache(const char* text, int size, Metrics& outMetrics, Justify justify) {
    int region = Resource::GetFontRegion();
    u32 crc = StringCrcRaw32(text);
    for (u32 i = 0; i < CACHE_SIZE; i++) {
        FTStringCache& entry = g_ftStringCache[i];
        if (entry.texture && entry.crc == crc && entry.size == size && entry.face == faces[region].index) {
            entry.used = true;
            outMetrics = entry.metrics;
            return entry.texture;
        }
    }
    int index = -1;
    for (u32 i = 0; i < CACHE_SIZE; i++) {
        if (!g_ftStringCache[i].texture) {
            index = i;
            break;
        }
    }
    if (index == -1)
        index = g_ftStringCurrent;
    delete g_ftStringCache[index].texture;
    Texture* texture = Render(text, size, outMetrics, justify);
    FTStringCache& entry = g_ftStringCache[index];
    entry.used = true;
    entry.crc = crc;
    entry.face = faces[region].index;
    entry.size = size;
    entry.texture = texture;
    entry.metrics = outMetrics;
    g_ftStringCurrent = (index + 1) & (CACHE_SIZE - 1);
    return texture;
}

/** How big a text would be, without drawing it. */
void FreeTypeFont::GetMetrics(const char* text, int size, Metrics& outMetrics, Justify justify, u32 length) {
    int region = Resource::GetFontRegion();
    u32 crc = StringCrcRaw32(text);
    for (u32 i = 0; i < CACHE_SIZE; i++) {
        FTStringCache& entry = g_ftStringCache[i];
        if (entry.texture && entry.crc == crc && entry.size == size && entry.face == faces[region].index) {
            entry.used = true;
            outMetrics = entry.metrics;
            return;
        }
    }
    EvaluateStringMetrics(faces[region].index, (int)(size * faces[region].scale), text, length, justify);
    outMetrics.width = g_ftStringBounds.right - g_ftStringBounds.left;
    outMetrics.height = g_ftStringBounds.bottom - g_ftStringBounds.top;
    outMetrics.offsetY = 0.0f;
}

/** Forgets the texts that nobody has asked for since the last call. */
void FreeTypeFont::UpdateCache() {
    for (int i = 0; i < CACHE_SIZE; i++) {
        if (!g_ftStringCache[i].used && g_ftStringCache[i].texture) {
            delete g_ftStringCache[i].texture;
            g_ftStringCache[i].texture = NULL;
        }
        g_ftStringCache[i].used = false;
    }
}

void FreeTypeFont::InvalidateCache() {
    for (int i = 0; i < CACHE_SIZE; i++)
        delete g_ftStringCache[i].texture;
    memset(g_ftStringCache, 0, sizeof(g_ftStringCache));
}
