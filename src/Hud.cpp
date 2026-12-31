#include "Hud.h"

#include <math.h>

#include "PrimitiveBuffer.h"
#include "Texture.h"

/** Which atlas a picture is in. */
struct HudFileData {
    const char* name;    /* 0x0, probably */
    u32 nameCrc;         /* 0x4 */
    int atlas;           /* 0x8, or -1 */
    int index;           /* 0xc: in the atlas */
};

/* Filled at start-up with the name of every picture; that part is not rebuilt yet. */
extern HudFileData g_hudFileData[Hud::IMAGE_COUNT];
Texture* g_pHudAtlas[16];

int FindAtlas(Texture* atlas) {
    for (int i = 0; i < 16; i++) {
        if (g_pHudAtlas[i] == atlas)
            return i;
    }
    return -1;
}

bool Hud::AddAtlas(Texture* atlas) {
    if (FindAtlas(atlas) >= 0)
        return true;
    for (int slot = 0; slot < 16; slot++) {
        if (g_pHudAtlas[slot] == NULL) {
            g_pHudAtlas[slot] = atlas;
            for (int i = 0; i < atlas->subImageCount; i++) {
                u32 nameCrc = atlas->subImages[i].nameCrc;
                for (int image = 0; image < IMAGE_COUNT; image++) {
                    if (g_hudFileData[image].nameCrc == nameCrc) {
                        g_hudFileData[image].atlas = slot;
                        g_hudFileData[image].index = i;
                    }
                }
            }
            return true;
        }
    }
    return false;
}

/** ORIGINAL BEHAVIOR: the pictures of the atlas keep its number, so from then on they draw nothing, or a wrong picture. */
bool Hud::DeleteAtlas(Texture* atlas) {
    int slot = FindAtlas(atlas);
    if (slot == -1)
        return false;
    g_pHudAtlas[slot] = NULL;
    return true;
}

Texture* Hud::GetTexture(Image image) {
    int atlas = g_hudFileData[image].atlas;
    if (atlas == -1)
        return NULL;
    return g_pHudAtlas[atlas];
}

int Hud::GetTextureImageIndex(Image image) {
    if (g_hudFileData[image].atlas == -1)
        return 0;
    return g_hudFileData[image].index;
}

int Hud::GetImageWidth(Image image) {
    int atlas = g_hudFileData[image].atlas;
    if (atlas == -1)
        return 1;
    return g_pHudAtlas[atlas]->subImages[g_hudFileData[image].index].width;
}

int Hud::GetImageHeight(Image image) {
    int atlas = g_hudFileData[image].atlas;
    if (atlas == -1)
        return 1;
    return g_pHudAtlas[atlas]->subImages[g_hudFileData[image].index].height;
}

/** Draws a picture in the given size. inset: how many of its own pixels to leave out at each edge. */
void Hud::AddStretchSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                           u32 colour, float inset) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float left = subImage->x + inset;
            float top = subImage->y + inset;
            float right = left + (subImage->width - (inset + inset));
            float bottom = top + (subImage->height - (inset + inset));
            float u0 = texelU * left;
            float v0 = texelV * top;
            float u1 = texelU * right;
            float v1 = texelV * bottom;
            buffer->SetTexture(texture);
            buffer->AddQuad(FVec2(x, y), FVec2(x + width, y), FVec2(x + width, y + height), FVec2(x, y + height),
                            FVec2(u0, v0),
                            FVec2(u1, v0), FVec2(u1, v1), FVec2(u0, v1), colour, colour, colour, colour);
        }
    }
}

/** centre: the position is that of the middle. Otherwise it is where the top left corner would be without scaling, and
 *  the picture shrinks or grows around its middle. */
void Hud::AddScaledSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY,
                          bool centre, u32 colour) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float left = subImage->x;
            float top = subImage->y;
            float width = subImage->width;
            float height = subImage->height;
            float u0 = texelU * left;
            float v0 = texelV * top;
            float u1 = texelU * (left + width);
            float v1 = texelV * (top + height);
            float scaledWidth = width * scaleX;
            float scaledHeight = height * scaleY;
            float drawX, drawY;
            if (centre == true) {
                drawX = x - scaleX * 0.5f * width;
                drawY = y - scaleY * 0.5f * height;
            } else {
                drawX = x + (1.0f - scaleX) * 0.5f * width;
                drawY = y + (1.0f - scaleY) * 0.5f * height;
            }
            buffer->SetTexture(texture);
            buffer->AddQuad(FVec2(drawX, drawY), FVec2(drawX + scaledWidth, drawY),
                            FVec2(drawX + scaledWidth, drawY + scaledHeight), FVec2(drawX, drawY + scaledHeight),
                            FVec2(u0, v0),
                            FVec2(u1, v0), FVec2(u1, v1), FVec2(u0, v1), colour, colour, colour, colour);
        }
    }
}

void Hud::AddStretchSprite(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                           u32 colour, float inset) {
    float insetU = 1.0f / texture->GetWidth() * inset;
    float insetV = 1.0f / texture->GetHeight() * inset;
    buffer->SetTexture(texture);
    buffer->AddQuad(FVec2(x, y), FVec2(x + width, y), FVec2(x + width, y + height), FVec2(x, y + height),
                    FVec2(insetU, insetV),
                    FVec2(1.0f - insetU, insetV), FVec2(1.0f - insetU, 1.0f - insetV), FVec2(insetU, 1.0f - insetV),
                    colour, colour, colour, colour);
}

void Hud::AddScaledSprite(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY,
                          bool centre, u32 colour) {
    float width = texture->GetWidth();
    float height = texture->GetHeight();
    float scaledWidth = width * scaleX;
    float scaledHeight = height * scaleY;
    float drawX, drawY;
    if (centre == true) {
        drawX = x - scaleX * 0.5f * width;
        drawY = y - scaleY * 0.5f * height;
    } else {
        drawX = x + (1.0f - scaleX) * 0.5f * width;
        drawY = y + (1.0f - scaleY) * 0.5f * height;
    }
    buffer->SetTexture(texture);
    buffer->AddQuad(FVec2(drawX, drawY), FVec2(drawX + scaledWidth, drawY),
                    FVec2(drawX + scaledWidth, drawY + scaledHeight), FVec2(drawX, drawY + scaledHeight),
                    FVec2(0.0f, 0.0f),
                    FVec2(1.0f, 0.0f), FVec2(1.0f, 1.0f), FVec2(0.0f, 1.0f), colour, colour, colour, colour);
}

/** Like AddScaledSprite, for a part of the picture. */
void Hud::AddPartialSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                           float partX, float partY, float scaleX, float scaleY, bool centre, u32 colour) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float left = subImage->x + partX;
            float top = subImage->y + partY;
            float u0 = texelU * left;
            float v0 = texelV * top;
            float u1 = texelU * (left + width);
            float v1 = texelV * (top + height);
            float scaledWidth = width * scaleX;
            float scaledHeight = height * scaleY;
            float drawX, drawY;
            if (centre == true) {
                drawX = x - scaleX * 0.5f * width;
                drawY = y - scaleY * 0.5f * height;
            } else {
                drawX = x + (1.0f - scaleX) * 0.5f * width;
                drawY = y + (1.0f - scaleY) * 0.5f * height;
            }
            buffer->SetTexture(texture);
            buffer->AddQuad(FVec2(drawX, drawY), FVec2(drawX + scaledWidth, drawY),
                            FVec2(drawX + scaledWidth, drawY + scaledHeight), FVec2(drawX, drawY + scaledHeight),
                            FVec2(u0, v0),
                            FVec2(u1, v0), FVec2(u1, v1), FVec2(u0, v1), colour, colour, colour, colour);
        }
    }
}

/** ORIGINAL BEHAVIOR: unlike with the other functions, the size is not taken into account in the position. */
void Hud::AddRotatedPartialSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float scale, float angle,
                                  float width, float height, float partX, float partY, u32 colour) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float imageX = subImage->x + partX;
            float imageY = subImage->y + partY;
            float sine = sinf(-angle);
            float cosine = cosf(angle);
            buffer->SetTexture(texture);
            float scaledWidth = scale * width;
            float scaledHeight = scale * height;
            float right = scaledWidth * 0.5f;
            float bottom = scaledHeight * 0.5f;
            float centreX = x - width * 0.5f + right;
            float centreY = y - height * 0.5f + bottom;
            float left = -right;
            float top = -bottom;
            FVec2 p0(centreX + (left * cosine + top * sine), centreY + (right * sine + top * cosine));
            FVec2 p1(centreX + (right * cosine + top * sine), centreY + (left * sine + top * cosine));
            FVec2 p2(centreX + (right * cosine + bottom * sine), centreY + (left * sine + bottom * cosine));
            FVec2 p3(centreX + (left * cosine + bottom * sine), centreY + (right * sine + bottom * cosine));
            float u0 = texelU * imageX;
            float v0 = texelV * imageY;
            float u1 = texelU * (imageX + width);
            float v1 = texelV * (imageY + height);
            buffer->AddQuad(p0, p1, p2, p3, FVec2(u0, v0), FVec2(u1, v0), FVec2(u1, v1),
                            FVec2(u0, v1), colour, colour, colour, colour);
        }
    }
}

/** Turns the picture around its middle. The angle is in radians. */
void Hud::AddRotatedSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float scale, float angle,
                           u32 colour, int flip) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float imageX = subImage->x;
            float imageY = subImage->y;
            float width = subImage->width;
            float height = subImage->height;
            float sine = sinf(-angle);
            float cosine = cosf(angle);
            buffer->SetTexture(texture);
            float scaledWidth = width * scale;
            float scaledHeight = height * scale;
            float right = scaledWidth * 0.5f;
            float bottom = scaledHeight * 0.5f;
            float centreX = x + (1.0f - scale) * 0.5f * width + right;
            float centreY = y + (1.0f - scale) * 0.5f * height + bottom;
            float left = -right;
            float top = -bottom;
            FVec2 p0(centreX + (left * cosine + top * sine), centreY + (right * sine + top * cosine));
            FVec2 p1(centreX + (right * cosine + top * sine), centreY + (left * sine + top * cosine));
            FVec2 p2(centreX + (right * cosine + bottom * sine), centreY + (bottom * cosine + left * sine));
            FVec2 p3(centreX + (bottom * sine + left * cosine), centreY + (right * sine + bottom * cosine));
            float u0 = texelU * imageX;
            float v0 = texelV * imageY;
            float u1 = texelU * (imageX + width);
            float v1 = texelV * (imageY + height);
            float leftU = (flip & FLIP_HORIZONTAL) == 0 ? u0 : u1;
            float topV = (flip & FLIP_VERTICAL) == 0 ? v0 : v1;
            float rightU = (flip & FLIP_HORIZONTAL) == 0 ? u1 : u0;
            float bottomV = (flip & FLIP_VERTICAL) == 0 ? v1 : v0;
            buffer->AddQuad(p0, p1, p2, p3, FVec2(leftU, topV), FVec2(rightU, topV), FVec2(rightU, bottomV),
                            FVec2(leftU, bottomV), colour, colour, colour, colour);
        }
    }
}

void Hud::AddRotatedSprite(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float scale, float angle,
                           u32 colour, int flip) {
    float width = texture->GetWidth();
    float height = texture->GetHeight();
    float sine = sinf(-angle);
    float cosine = cosf(angle);
    buffer->SetTexture(texture);
    float scaledWidth = width * scale;
    float scaledHeight = height * scale;
    float right = scaledWidth * 0.5f;
    float bottom = scaledHeight * 0.5f;
    float centreX = x + (1.0f - scale) * 0.5f * width + right;
    float centreY = y + (1.0f - scale) * 0.5f * height + bottom;
    float left = -right;
    float top = -bottom;
    FVec2 p0(centreX + (left * cosine + top * sine), centreY + (right * sine + top * cosine));
    FVec2 p1(centreX + (right * cosine + top * sine), centreY + (left * sine + top * cosine));
    FVec2 p2(centreX + (right * cosine + bottom * sine), centreY + (bottom * cosine + left * sine));
    FVec2 p3(centreX + (bottom * sine + left * cosine), centreY + (right * sine + bottom * cosine));
    float leftU = (flip & FLIP_HORIZONTAL) == 0 ? 0.0f : 1.0f;
    float topV = (flip & FLIP_VERTICAL) == 0 ? 0.0f : 1.0f;
    float rightU = (flip & FLIP_HORIZONTAL) == 0 ? 1.0f : 0.0f;
    float bottomV = (flip & FLIP_VERTICAL) == 0 ? 1.0f : 0.0f;
    buffer->AddQuad(p0, p1, p2, p3, FVec2(leftU, topV), FVec2(rightU, topV), FVec2(rightU, bottomV),
                    FVec2(leftU, bottomV), colour, colour, colour, colour);
}

void Hud::AddRotatedSpriteClip(Image image, PrimitiveBuffer* buffer, float x, float y, float scale, float angle,
                               u32 colour, int flip) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float imageX = subImage->x;
            float imageY = subImage->y;
            float width = subImage->width;
            float height = subImage->height;
            float sine = sinf(-angle);
            float cosine = cosf(angle);
            buffer->SetTexture(texture);
            float scaledWidth = width * scale;
            float scaledHeight = height * scale;
            float right = scaledWidth * 0.5f;
            float bottom = scaledHeight * 0.5f;
            float centreX = x + (1.0f - scale) * 0.5f * width + right;
            float centreY = y + (1.0f - scale) * 0.5f * height + bottom;
            float left = -right;
            float top = -bottom;
            FVec2 p0(centreX + (left * cosine + top * sine), centreY + (right * sine + top * cosine));
            FVec2 p1(centreX + (right * cosine + top * sine), centreY + (left * sine + top * cosine));
            FVec2 p2(centreX + (right * cosine + bottom * sine), centreY + (bottom * cosine + left * sine));
            FVec2 p3(centreX + (bottom * sine + left * cosine), centreY + (right * sine + bottom * cosine));
            float u0 = texelU * imageX;
            float v0 = texelV * imageY;
            float u1 = texelU * (imageX + width);
            float v1 = texelV * (imageY + height);
            float leftU = (flip & FLIP_HORIZONTAL) == 0 ? u0 : u1;
            float topV = (flip & FLIP_VERTICAL) == 0 ? v0 : v1;
            float rightU = (flip & FLIP_HORIZONTAL) == 0 ? u1 : u0;
            float bottomV = (flip & FLIP_VERTICAL) == 0 ? v1 : v0;
            buffer->AddQuadClip(p0, p1, p2, p3, FVec2(leftU, topV), FVec2(rightU, topV), FVec2(rightU, bottomV),
                                FVec2(leftU, bottomV), colour);
        }
    }
}

void Hud::AddRotatedSpriteClip(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float scale, float angle,
                               u32 colour, int flip) {
    float width = texture->GetWidth();
    float height = texture->GetHeight();
    float sine = sinf(-angle);
    float cosine = cosf(angle);
    buffer->SetTexture(texture);
    float scaledWidth = width * scale;
    float scaledHeight = height * scale;
    float right = scaledWidth * 0.5f;
    float bottom = scaledHeight * 0.5f;
    float centreX = x + (1.0f - scale) * 0.5f * width + right;
    float centreY = y + (1.0f - scale) * 0.5f * height + bottom;
    float left = -right;
    float top = -bottom;
    FVec2 p0(centreX + (left * cosine + top * sine), centreY + (right * sine + top * cosine));
    FVec2 p1(centreX + (right * cosine + top * sine), centreY + (left * sine + top * cosine));
    FVec2 p2(centreX + (right * cosine + bottom * sine), centreY + (bottom * cosine + left * sine));
    FVec2 p3(centreX + (bottom * sine + left * cosine), centreY + (right * sine + bottom * cosine));
    float leftU = (flip & FLIP_HORIZONTAL) == 0 ? 0.0f : 1.0f;
    float topV = (flip & FLIP_VERTICAL) == 0 ? 0.0f : 1.0f;
    float rightU = (flip & FLIP_HORIZONTAL) == 0 ? 1.0f : 0.0f;
    float bottomV = (flip & FLIP_VERTICAL) == 0 ? 1.0f : 0.0f;
    buffer->AddQuadClip(p0, p1, p2, p3, FVec2(leftU, topV), FVec2(rightU, topV), FVec2(rightU, bottomV),
                        FVec2(leftU, bottomV), colour);
}

void Hud::AddStretchSpriteClip(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                               u32 colour) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float left = subImage->x;
            float top = subImage->y;
            float u0 = texelU * left;
            float v0 = texelV * top;
            float u1 = texelU * (left + subImage->width);
            float v1 = texelV * (top + subImage->height);
            buffer->SetTexture(texture);
            buffer->AddQuadClipFast(FVec2(x, y), FVec2(x + width, y + height), FVec2(u0, v0), FVec2(u1, v1), colour,
                                    colour, colour, colour);
        }
    }
}

void Hud::AddScaledSpriteClip(Image image, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY,
                              u32 colour) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float left = subImage->x;
            float top = subImage->y;
            float width = subImage->width;
            float height = subImage->height;
            float u0 = texelU * left;
            float v0 = texelV * top;
            float u1 = texelU * (left + width);
            float v1 = texelV * (top + height);
            float scaledWidth = width * scaleX;
            float scaledHeight = height * scaleY;
            x += (1.0f - scaleX) * 0.5f * width;
            y += (1.0f - scaleY) * 0.5f * height;
            buffer->SetTexture(texture);
            buffer->AddQuadClipFast(FVec2(x, y), FVec2(x + scaledWidth, y + scaledHeight), FVec2(u0, v0),
                                    FVec2(u1, v1), colour, colour, colour, colour);
        }
    }
}

void Hud::AddStretchSpriteClip(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                               u32 colour) {
    buffer->SetTexture(texture);
    buffer->AddQuadClipFast(FVec2(x, y), FVec2(x + width, y + height), FVec2(0.0f, 0.0f), FVec2(1.0f, 1.0f), colour,
                            colour, colour, colour);
}

void Hud::AddScaledSpriteClip(Texture* texture, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY,
                              u32 colour) {
    float width = texture->GetWidth();
    float height = texture->GetHeight();
    float scaledWidth = width * scaleX;
    float scaledHeight = height * scaleY;
    x += (1.0f - scaleX) * 0.5f * width;
    y += (1.0f - scaleY) * 0.5f * height;
    buffer->SetTexture(texture);
    buffer->AddQuadClipFast(FVec2(x, y), FVec2(x + scaledWidth, y + scaledHeight), FVec2(0.0f, 0.0f),
                            FVec2(1.0f, 1.0f), colour, colour, colour, colour);
}
