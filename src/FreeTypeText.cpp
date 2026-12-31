#include <stdio.h>
#include <string.h>
#include <vector>

#include "FreeType.h"
#include "FreeTypeFont.h"
#include "Resource.h"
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

extern FT_Library g_ftLibrary;
extern std::vector<FTFontCache> g_ftFonts;
extern u32 g_ftStringUTF32[513];
extern u32 g_ftStringLength;
extern FTStringBounds g_ftStringBounds;
extern FTStringMetrics g_ftStringMetrics[513];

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
