#pragma once
#include "types.h"

class PrimitiveBuffer;
class Texture;

/** Draws the pictures of the menus and the score display. They are in a few big textures (atlases), found by name. */
namespace Hud {
enum Image { IMAGE_COUNT = 407 };

/** Bits of the flip parameter. */
enum Flip { FLIP_HORIZONTAL = 1, FLIP_VERTICAL = 2 };

bool AddAtlas(Texture* atlas);
bool DeleteAtlas(Texture* atlas);
Texture* GetTexture(Image image);
int GetTextureImageIndex(Image image);
int GetImageWidth(Image image);
int GetImageHeight(Image image);

void AddStretchSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height, u32 colour,
                      float inset);
void AddScaledSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY, bool centre,
                     u32 colour);
void AddStretchSprite(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                      u32 colour, float inset);
void AddScaledSprite(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY,
                     bool centre, u32 colour);
void AddPartialSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height, float partX,
                      float partY, float scaleX, float scaleY, bool centre, u32 colour);
void AddScaledPieChart(Image image, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY, float from,
                       float to, bool centre, u32 colour);
void AddRotatedPartialSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float scale, float angle,
                             float width, float height, float partX, float partY, u32 colour);
void AddRotatedSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float scale, float angle, u32 colour,
                      int flip);
void AddRotatedSprite(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float scale, float angle,
                      u32 colour, int flip);
void AddRotatedSpriteClip(Image image, PrimitiveBuffer* buffer, float x, float y, float scale, float angle, u32 colour,
                          int flip);
void AddRotatedSpriteClip(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float scale, float angle,
                          u32 colour, int flip);
void AddStretchSpriteClip(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                          u32 colour);
void AddScaledSpriteClip(Image image, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY,
                         u32 colour);
void AddStretchSpriteClip(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                          u32 colour);
void AddScaledSpriteClip(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY,
                         u32 colour);
void AddBorderSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height, float border,
                     u32 colour);
void AddBorderSpriteClip(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                         float border, u32 colour);
}
