#pragma once
#include "types.h"

class FreeTypeFont;

/** The parts of the drawing classes that the menus use. */
class Texture {
public:
    UNKNOWN(0x0, 0x1c);
    u16 width, height;           /* 0x1c */
};

class PrimitiveBuffer {
public:
    enum BlendMode { BLEND_MODE_0, BLEND_ALPHA = 2, BLEND_LIGHT = 5, BLEND_ADDITIVE = 6 };

    static void PrintExtent(FVec2* outExtent, FreeTypeFont* font, int fontSize, const char* text);
    void SetBlendMode(BlendMode mode);
};

namespace Hud {
/** Index of a picture in the atlases. The original names are not in the library, so the values are written as numbers. */
enum Image { IMAGE_NONE = 0 };

int GetImageWidth(Image image);
int GetImageHeight(Image image);
void AddScaledSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY, bool centred, u32 colour);
void AddPartialSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height, float partX, float partY,
                      float scaleX, float scaleY, bool centred, u32 colour);
}
