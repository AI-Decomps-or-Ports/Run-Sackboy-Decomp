#pragma once
#include "types.h"

class Texture;

/** Draws whole texts into textures with the FreeType library; one font file for each region. */
class FreeTypeFont {
public:
    enum Justify { JUSTIFY_LEFT, JUSTIFY_CENTRE, JUSTIFY_RIGHT };

    struct Metrics {
        int width;           /* 0x0 */
        int height;          /* 0x4 */
        float offsetY;       /* 0x8, always 0 */
    };

    struct Face {
        int index;           /* 0x0, into g_ftFonts */
        float scale;         /* 0x4 */
    };

    Face faces[7];           /* 0x0, by font region */

    FreeTypeFont(const char* path0, const char* path1, const char* path2, const char* path3, const char* path4,
                 const char* path5, const char* path6, float scale0, float scale1, float scale2, float scale3,
                 float scale4, float scale5, float scale6);
    ~FreeTypeFont();
    Texture* Render(const char* text, int size, Metrics& outMetrics, Justify justify);
    Texture* RenderWithCache(const char* text, int size, Metrics& outMetrics, Justify justify);
    void GetMetrics(const char* text, int size, Metrics& outMetrics, Justify justify, u32 length);
    static void UpdateCache();
    static void InvalidateCache();
};
