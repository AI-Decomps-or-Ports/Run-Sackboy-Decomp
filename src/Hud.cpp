#include "Hud.h"

#include <math.h>

#include "PrimitiveBuffer.h"
#include "Texture.h"

#define PI 3.14159f

/** Which atlas a picture is in. */
struct HudFileData {
    const char* name;    /* 0x0, probably */
    u32 nameCrc;         /* 0x4 */
    struct Place {
        int atlas;       /* 0x8, or -1 */
        int index;       /* 0xc: in the atlas */
    } place;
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
            int count = atlas->subImageCount;
            for (int i = 0; i < count; i++) {
                u32 nameCrc = atlas->subImages[i].nameCrc;
                for (int image = 0; image < IMAGE_COUNT; image++) {
                    if (g_hudFileData[image].nameCrc == nameCrc) {
                        HudFileData::Place place = {slot, i};
                        g_hudFileData[image].place = place;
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
    int atlas = g_hudFileData[image].place.atlas;
    if (atlas == -1)
        return NULL;
    return g_pHudAtlas[atlas];
}

int Hud::GetTextureImageIndex(Image image) {
    if (g_hudFileData[image].place.atlas == -1)
        return 0;
    return g_hudFileData[image].place.index;
}

int Hud::GetImageWidth(Image image) {
    int atlas = g_hudFileData[image].place.atlas;
    if (atlas == -1)
        return 1;
    return g_pHudAtlas[atlas]->subImages[g_hudFileData[image].place.index].width;
}

int Hud::GetImageHeight(Image image) {
    int atlas = g_hudFileData[image].place.atlas;
    if (atlas == -1)
        return 1;
    return g_pHudAtlas[atlas]->subImages[g_hudFileData[image].place.index].height;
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

/** Draws a slice of a picture, like a clock hand's path. from and to: 0 is up, 1 is once around clockwise. */
void Hud::AddScaledPieChart(Image image, PrimitiveBuffer* buffer, float x, float y, float scaleX, float scaleY,
                            float from, float to, bool centre, u32 colour) {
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
            if (to < from)
                to += 1.0f;
            float middleU = (u0 + u1) * 0.5f;
            float middleV = (v0 + v1) * 0.5f;
            float radiusU = u1 - middleU;
            float radiusV = v1 - middleV;
            float radiusX = scaledWidth * 0.5f;
            float radiusY = scaledHeight * 0.5f;
            float middleX = radiusX + drawX;
            float middleY = radiusY + drawY;
            float lastSine = sinf(from * 2.0f * PI);
            float lastCosine = cosf(from * 2.0f * PI);
            float turn = from + 0.05f;
            while (turn < to) {
                float sine = sinf(turn * 2.0f * PI);
                float cosine = cosf(turn * 2.0f * PI);
                buffer->AddTriangle(FVec2(middleX, middleY),
                                    FVec2(middleX + radiusX * lastSine, middleY - radiusY * lastCosine),
                                    FVec2(middleX + radiusX * sine, middleY - radiusY * cosine), FVec2(middleU, middleV),
                                    FVec2(middleU + radiusU * lastSine, middleV - radiusV * lastCosine),
                                    FVec2(middleU + radiusU * sine, middleV - radiusV * cosine), colour, colour, colour);
                lastSine = sine;
                lastCosine = cosine;
                turn += 0.05f;
            }
            if (turn > to)
                turn = to;
            float sine = sinf(turn * 2.0f * PI);
            float cosine = cosf(turn * 2.0f * PI);
            buffer->AddTriangle(FVec2(middleX, middleY),
                                FVec2(middleX + radiusX * lastSine, middleY - radiusY * lastCosine),
                                FVec2(middleX + radiusX * sine, middleY - radiusY * cosine), FVec2(middleU, middleV),
                                FVec2(middleU + radiusU * lastSine, middleV - radiusV * lastCosine),
                                FVec2(middleU + radiusU * sine, middleV - radiusV * cosine), colour, colour, colour);
        }
    }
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

/** Draws a frame of any size: the corners of the picture keep their size (border), the edges and the middle stretch.
 *  ORIGINAL BEHAVIOR: if there isn't enough room for the corners they get smaller, but still show the whole corner. */
void Hud::AddBorderSprite(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                          float border, u32 colour) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float left = subImage->x;
            float top = subImage->y;
            float imageWidth = subImage->width;
            float imageHeight = subImage->height;
            buffer->SetTexture(texture);
            float borderX = border;
            float borderY = border;
            if (width * 0.5f < borderX)
                borderX = width * 0.5f;
            if (height * 0.5f < borderY)
                borderY = height * 0.5f;
            float x1 = x + borderX;
            float x2 = x1 + (width - (borderX + borderX));
            float x3 = x + width;
            float y1 = y + borderY;
            float y2 = y1 + (height - (borderY + borderY));
            float y3 = y + height;
            float u0 = texelU * left;
            float u1 = texelU * (left + border);
            float u2 = texelU * (left + (imageWidth - border));
            float u3 = texelU * (left + imageWidth);
            float v0 = texelV * top;
            float v1 = texelV * (top + border);
            float v2 = texelV * (top + (imageHeight - border));
            float v3 = texelV * (top + imageHeight);
            buffer->AddQuad(FVec2(x1, y1), FVec2(x2, y1), FVec2(x2, y2), FVec2(x1, y2),
                            FVec2(u1, v1), FVec2(u2, v1), FVec2(u2, v2), FVec2(u1, v2),
                            colour, colour, colour, colour);
            buffer->SetTexture(texture);
            buffer->AddQuad(FVec2(x, y), FVec2(x1, y), FVec2(x1, y1), FVec2(x, y1),
                            FVec2(u0, v0), FVec2(u1, v0), FVec2(u1, v1), FVec2(u0, v1),
                            colour, colour, colour, colour);
            buffer->AddQuad(FVec2(x1, y), FVec2(x2, y), FVec2(x2, y1), FVec2(x1, y1),
                            FVec2(u1, v0), FVec2(u2, v0), FVec2(u2, v1), FVec2(u1, v1),
                            colour, colour, colour, colour);
            buffer->AddQuad(FVec2(x2, y), FVec2(x3, y), FVec2(x3, y1), FVec2(x2, y1),
                            FVec2(u2, v0), FVec2(u3, v0), FVec2(u3, v1), FVec2(u2, v1),
                            colour, colour, colour, colour);
            buffer->AddQuad(FVec2(x, y1), FVec2(x1, y1), FVec2(x1, y2), FVec2(x, y2),
                            FVec2(u0, v1), FVec2(u1, v1), FVec2(u1, v2), FVec2(u0, v2),
                            colour, colour, colour, colour);
            buffer->AddQuad(FVec2(x2, y1), FVec2(x3, y1), FVec2(x3, y2), FVec2(x2, y2),
                            FVec2(u2, v1), FVec2(u3, v1), FVec2(u3, v2), FVec2(u2, v2),
                            colour, colour, colour, colour);
            buffer->AddQuad(FVec2(x, y2), FVec2(x1, y2), FVec2(x1, y3), FVec2(x, y3),
                            FVec2(u0, v2), FVec2(u1, v2), FVec2(u1, v3), FVec2(u0, v3),
                            colour, colour, colour, colour);
            buffer->AddQuad(FVec2(x1, y2), FVec2(x2, y2), FVec2(x2, y3), FVec2(x1, y3),
                            FVec2(u1, v2), FVec2(u2, v2), FVec2(u2, v3), FVec2(u1, v3),
                            colour, colour, colour, colour);
            buffer->AddQuad(FVec2(x2, y2), FVec2(x3, y2), FVec2(x3, y3), FVec2(x2, y3),
                            FVec2(u2, v2), FVec2(u3, v2), FVec2(u3, v3), FVec2(u2, v3),
                            colour, colour, colour, colour);
        }
    }
}

void Hud::AddBorderSpriteClip(Image image, PrimitiveBuffer* buffer, float x, float y, float width, float height,
                              float border, u32 colour) {
    Texture* texture = GetTexture(image);
    if (texture) {
        const SubImage* subImage = texture->GetSubImage(GetTextureImageIndex(image));
        if (subImage) {
            float texelU = subImage->recipTextureWidth;
            float texelV = subImage->recipTextureHeight;
            float left = subImage->x;
            float top = subImage->y;
            float imageWidth = subImage->width;
            float imageHeight = subImage->height;
            buffer->SetTexture(texture);
            float borderX = border;
            float borderY = border;
            if (width * 0.5f < borderX)
                borderX = width * 0.5f;
            if (height * 0.5f < borderY)
                borderY = height * 0.5f;
            float x1 = x + borderX;
            float x2 = x1 + (width - (borderX + borderX));
            float x3 = x + width;
            float y1 = y + borderY;
            float y2 = y1 + (height - (borderY + borderY));
            float y3 = y + height;
            float u0 = texelU * left;
            float u1 = texelU * (left + border);
            float u2 = texelU * (left + (imageWidth - border));
            float u3 = texelU * (left + imageWidth);
            float v0 = texelV * top;
            float v1 = texelV * (top + border);
            float v2 = texelV * (top + (imageHeight - border));
            float v3 = texelV * (top + imageHeight);
            buffer->AddQuadClipFast(FVec2(x1, y1), FVec2(x2, y2), FVec2(u1, v1), FVec2(u2, v2),
                                    colour, colour, colour, colour);
            buffer->SetTexture(texture);
            buffer->AddQuadClipFast(FVec2(x, y), FVec2(x1, y1), FVec2(u0, v0), FVec2(u1, v1),
                                    colour, colour, colour, colour);
            buffer->AddQuadClipFast(FVec2(x1, y), FVec2(x2, y1), FVec2(u1, v0), FVec2(u2, v1),
                                    colour, colour, colour, colour);
            buffer->AddQuadClipFast(FVec2(x2, y), FVec2(x3, y1), FVec2(u2, v0), FVec2(u3, v1),
                                    colour, colour, colour, colour);
            buffer->AddQuadClipFast(FVec2(x, y1), FVec2(x1, y2), FVec2(u0, v1), FVec2(u1, v2),
                                    colour, colour, colour, colour);
            buffer->AddQuadClipFast(FVec2(x2, y1), FVec2(x3, y2), FVec2(u2, v1), FVec2(u3, v2),
                                    colour, colour, colour, colour);
            buffer->AddQuadClipFast(FVec2(x, y2), FVec2(x1, y3), FVec2(u0, v2), FVec2(u1, v3),
                                    colour, colour, colour, colour);
            buffer->AddQuadClipFast(FVec2(x1, y2), FVec2(x2, y3), FVec2(u1, v2), FVec2(u2, v3),
                                    colour, colour, colour, colour);
            buffer->AddQuadClipFast(FVec2(x2, y2), FVec2(x3, y3), FVec2(u2, v2), FVec2(u3, v3),
                                    colour, colour, colour, colour);
        }
    }
}
