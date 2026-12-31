#pragma once
#include "types.h"

class PrimitiveBuffer;
class Texture;

/** Draws the pictures of the menus and the score display. They are in a few big textures (atlases), found by name. */
namespace Hud {
enum Image { IMAGE_COUNT = 407 };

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
void AddStretchSpriteClip(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                          u32 colour);
void AddScaledSpriteClip(Image image, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY,
                         u32 colour);
void AddStretchSpriteClip(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                          u32 colour);
void AddScaledSpriteClip(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY,
                         u32 colour);
}
