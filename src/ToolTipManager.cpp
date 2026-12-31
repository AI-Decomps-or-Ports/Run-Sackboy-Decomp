#include "ToolTipManager.h"

#include "AppMain.h"
#include "FreeTypeFont.h"
#include "Hud.h"
#include "PrimitiveBuffer.h"
#include "Texture.h"

namespace AudioFX { void Play(ID sound, float volume, float pitch, bool loop, bool highPriority); }
namespace AppMain {
float GetLogicalWidth();
FreeTypeFont* GetTrueTypeFont(FontStyle style);
int GetTrueTypeFontSize(FontStyle style);
}

static const float DEGREES = 3.14159f / 180.0f;
static const float SHOW_SECONDS = 3.0f;
static const float SLIDE_SECONDS = 0.5f;

void ToolTipManager::Update(float deltaTime) {
    if (text && time < SHOW_SECONDS) {
        time += deltaTime;
        if (tips[first].sound != -1) {
            AudioFX::Play((AudioFX::ID)tips[first].sound, 1.0f, 1.0f, false, true);
            tips[first].sound = -1;
        }
        if (time >= SHOW_SECONDS) {
            text = 0;
            time = 0.0f;
            tips[first].text[0] = 0;
            int following = (first + 1) & (MAX_TIPS - 1);
            if (following != next) {
                first = following;
                text = tips[following].text;
            }
        }
    }
}

void ToolTipManager::Render(PrimitiveBuffer* buffer) {
    float centreX = AppMain::GetLogicalWidth() * 0.5f;
    if (!text || !(time < SHOW_SECONDS) || AppMain::GetPaused())
        return;
    float y;
    if (time < SLIDE_SECONDS)
        y = -60.0f + (-128.0f + time * 128.0f / SLIDE_SECONDS);
    else if (SHOW_SECONDS - time < SLIDE_SECONDS)
        y = -60.0f + (-128.0f + (SHOW_SECONDS - time) * 128.0f / SLIDE_SECONDS);
    else
        y = -60.0f;

    FreeTypeFont* font = AppMain::GetTrueTypeFont(AppMain::FONT_STYLE_0);
    int fontSize = AppMain::GetTrueTypeFontSize(AppMain::FONT_STYLE_0);
    FVec2 extent;
    PrimitiveBuffer::PrintExtent(&extent, font, fontSize, text);

    /* The box, made as wide as a whole number of stitches. */
    buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
    int stitches = (int)((extent.x + 130.0f - 44.0f) / 13.0f) + 1;
    float width = stitches * 13.0f + 44.0f;
    float left = centreX - width * 0.5f;
    float right = centreX + width * 0.5f;
    Hud::AddBorderSprite((Hud::Image)357, buffer, left - 3.0f, y - 1.0f, width + 6.0f, 131.0f, 16.0f, 0x32ffffff);
    float bottom = y + 128.0f;
    Hud::AddRotatedSprite((Hud::Image)208, buffer, left, bottom - 25.0f, 1.0f, 270.0f * DEGREES, ~0u, 0);
    Hud::AddRotatedSprite((Hud::Image)208, buffer, right - 22.0f, bottom - 25.0f, 1.0f, 180.0f * DEGREES, ~0u, 0);

    /* The stitches along the bottom, as many at once as the picture has. */
    Texture* texture = Hud::GetTexture((Hud::Image)209);
    const SubImage* image = texture->GetSubImage(Hud::GetTextureImageIndex((Hud::Image)209));
    int stitchesInPicture = (int)(Hud::GetImageWidth((Hud::Image)209) / 13.0f);
    float recipWidth = image->recipTextureWidth;
    float recipHeight = image->recipTextureHeight;
    float recipWidth = image->recipTextureWidth;
    float recipHeight = image->recipTextureHeight;
    float imageX = image->x;
    float imageY = image->y;
    float stitchY = bottom - 5.0f;
    float u0 = recipWidth * imageX;
    float v0 = recipHeight * imageY;
    float stitchBottom = stitchY + 5.0f;
    float v1 = recipHeight * (imageY + 5.0f);
    buffer->SetTexture(texture);
    float x = left + 25.0f;
    while (stitches > 0) {
        int count = stitches >= stitchesInPicture ? stitchesInPicture : stitches;
        float partWidth = count * 13.0f;
        float u1 = recipWidth * (imageX + partWidth);
        buffer->AddQuad(FVec2(x, stitchY), FVec2(x + partWidth, stitchY), FVec2(x + partWidth, stitchBottom),
                        FVec2(x, stitchBottom), FVec2(u0, v0), FVec2(u1, v0), FVec2(u1, v1), FVec2(u0, v1), ~0u, ~0u,
                        ~0u, ~0u);
        x += partWidth;
        stitches -= count;
    }

    float middle = y + 64.0f - 5.0f;
    Hud::AddScaledSprite((Hud::Image)210, buffer, left + 1.0f, middle, 1.0f, 1.0f, true, ~0u);
    Hud::AddScaledSprite((Hud::Image)210, buffer, right - 1.0f, middle, 1.0f, 1.0f, true, ~0u);

    if (tips[first].pictures > 0) {
        FVec2 centre(right - 48.0f, middle + 32.0f);
        int pictureWidth = Hud::GetImageWidth((Hud::Image)199);
        Hud::AddScaledSprite((Hud::Image)107, buffer, centre.x, centre.y, 1.0f, 1.0f, true, ~0u);
        float spacing = pictureWidth - 4.0f;
        if (tips[first].pictures == 1) {
            Hud::AddScaledSprite((Hud::Image)200, buffer, centre.x, centre.y, 0.5f, 0.5f, true, ~0u);
        } else if (tips[first].pictures == 2) {
            Hud::AddScaledSprite((Hud::Image)200, buffer, centre.x - spacing * 0.5f, centre.y, 0.5f, 0.5f, true, ~0u);
            Hud::AddScaledSprite((Hud::Image)200, buffer, centre.x + spacing * 0.5f, centre.y, 0.5f, 0.5f, true, ~0u);
        } else if (tips[first].pictures == 3) {
            float lower = centre.y + (spacing * 0.5f - 1.0f);
            Hud::AddScaledSprite((Hud::Image)200, buffer, centre.x - spacing * 0.5f, lower, 0.5f, 0.5f, true, ~0u);
            Hud::AddScaledSprite((Hud::Image)200, buffer, centre.x + spacing * 0.5f, lower, 0.5f, 0.5f, true, ~0u);
            Hud::AddScaledSprite((Hud::Image)200, buffer, centre.x, lower - (spacing - 1.0f), 0.5f, 0.5f, true, ~0u);
        }
        if (tips[first].twoLines)
            buffer->Print(font, FVec2(left + 35.0f, bottom - 68.0f), fontSize, 1.0f, ~0u, 0u, text);
        else
            buffer->Print(font, FVec2(left + 35.0f, bottom - 50.0f), fontSize, 1.0f, ~0u, 0u, text);
    } else {
        buffer->Print(font, FVec2(centreX, bottom - 50.0f), fontSize, 1.0f, ~0u, (u32)TEXT_ALIGN_CENTRE, text);
    }
}

void ToolTipManager::AddTip(const char* newText, int pictures, AudioFX::ID sound) {
    tips[next] = Tip(newText, pictures, sound);
    if (!text) {
        first = next;
        text = tips[next].text;
    }
    next = (next + 1) & (MAX_TIPS - 1);
}

void ToolTipManager::Flush() {
    first = 0;
    next = 0;
    text = 0;
    time = 0.0f;
    for (int i = 0; i < MAX_TIPS; i++)
        tips[i] = Tip(0, -1, -1);
}
