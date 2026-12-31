#include "AppMainInline.h"
#include "MenuParts.h"
#include <math.h>

namespace Menu {

const float DEGREES_TO_RADIANS = 3.14159f / 180.0f;

void StashWidgets::Init(Page* page, float x, float y, u32 transition) {
    Widget* w = page->AddText(FVec2(x + 80.0f, y + 104.0f), 1.0f, "0000000000", TRANSITION_FADE);
    w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
    w->SetFont(0x18);
    w->textColour = COLOUR_WHITE;
    heartText = w;
    w = page->AddText(FVec2(x + 80.0f, y + 50.0f), 1.0f, "0000000000", TRANSITION_FADE);
    w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
    w->SetFont(0x18);
    w->textColour = COLOUR_WHITE;
    multiplierText = w;
    w = page->AddText(FVec2(x + 246.0f, y + 62.0f), 1.0f, "0000000000", TRANSITION_FADE);
    w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
    w->SetFont(0x19);
    w->textColour = COLOUR_WHITE;
    bubbleText = w;

    w = page->AddImage((Hud::Image)0x6e, FVec2(x + 2.0f, y + 22.0f), -1, TRANSITION_FADE);
    w->align = 0;
    heartImage = w;
    w = page->AddBox(FVec2(x, y + 18.0f), FVec2(100.0f, 120.0f), 0, TRANSITION_FADE);
    w->align = 0;
    w->SetBorder((Hud::Image)4);
    heartBox = w;
    w = page->AddImage((Hud::Image)0x27, FVec2(x + 166.0f, y + 62.0f), -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    bubbleImage = w;
    w = page->AddBox(FVec2(x + 130.0f, y + 18.0f), FVec2(80.0f, 88.0f), 0, TRANSITION_FADE);
    w->align = 0;
    w->SetBorder((Hud::Image)4);
    bubbleBox = w;

    heartText->transition = transition;
    multiplierText->transition = transition;
    bubbleText->transition = transition;
    heartImage->transition = transition;
    bubbleImage->transition = transition;
    heartBox->transition = transition;
    bubbleBox->transition = transition;
    extraMultiplier = 0;
}

/** Draws the glow of the bubble picture. */
EMIT inline void StashWidgets::RenderFramePostMenu2D(PrimitiveBuffer* buffer) {
    static float fBubbleGlow = 0;
    if (bubbleText->flags & WIDGET_VISIBLE) {
        float glow = Abs(sinf(fBubbleGlow * 360.0f * DEGREES_TO_RADIANS)) * 0.15f;
        if (highlight.RenderFramePostMenu2D(buffer, glow) == true) {
            buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA_ADD);
            Hud::AddScaledSprite(bubbleImage->images[0], buffer, bubbleImage->position.x, bubbleImage->position.y, 1.0f, 1.0f,
                                 true, (int)(glow * 255.0f) << 24 | 0xffffff);
            fBubbleGlow += 1.0f / 240.0f;
            if (fBubbleGlow > 1.0f)
                fBubbleGlow -= 1.0f;
        } else if (glow == 0) {
            fBubbleGlow = 0;
        }
    }
}

/** Draws the highlight on top of the picture. Returns whether the bubble picture may glow as well. */
bool AwardAnimHighlight::RenderFramePostMenu2D(PrimitiveBuffer* buffer, float& glow) {
    bool canGlow = true;
    if (timeLeft > 0) {
        buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA_ADD);
        float light = Abs(sinf(timeLeft * 360.0f * DEGREES_TO_RADIANS));
        if (type == HIGHLIGHT_WHOLE) {
            canGlow = false;
            light = light * 0.5f + glow;
            if (light > 0.5f) {
                light = 0.5f;
                glow = 0;
            }
        }
        Hud::AddPartialSprite((Hud::Image)image, buffer, position.x, position.y + offsetY, partSize.x, partSize.y, 0, partY, 1.0f,
                              1.0f, flag2c, (int)(light * 255.0f) << 24 | 0xffffff);
        timeLeft -= 1.0f / 60.0f;
        if (timeLeft <= 0)
            active = false;
    }
    return canGlow;
}

/** Writes the player's bubbles, hearts and multiplier again and moves everything to fit. */
void StashWidgets::Refresh() {
    char* bubbleString = GetBubbleString();
    PrintNumber(AppMain::g_playerState.bubbles, bubbleString);
    char* heartString = GetHeartString();
    sprintf(heartString, "%u", AppMain::g_playerState.hearts);
    int multiplier = AppMain::g_playerState.multiplier + AppMain::g_playerState.multiplierBonus + extraMultiplier;
    multiplier += AppMain::GetCostumeMultiplier();
    char* multiplierString = GetMultiplerString();
    sprintf(multiplierString, "+%u", multiplier);

    bubbleText->SetText(GetBubbleString());
    heartText->SetText(GetHeartString());
    multiplierText->SetText(multiplierString);

    float left = heartImage->position.x;
    float textWidth = heartText->textSize.x;
    if (textWidth < multiplierText->textSize.x)
        textWidth = multiplierText->textSize.x;
    float right = textWidth + (left + Hud::GetImageWidth((Hud::Image)0x6e));
    multiplierText->SetX(right);
    heartText->SetX(right);
    float width = textWidth + Hud::GetImageWidth((Hud::Image)0x6e) + 13.0f;
    heartBox->SetWidth(width);
    float bubbleWidth = bubbleText->textSize.x;
    float bubbleLeft = heartBox->position.x + heartBox->size.x + 10.0f;
    right = bubbleWidth + (Hud::GetImageWidth((Hud::Image)0x27) + bubbleLeft);
    bubbleText->SetX(right);
    bubbleImage->SetX(bubbleLeft + 36.0f);
    bubbleBox->SetX(bubbleLeft);
    width = bubbleWidth + Hud::GetImageWidth((Hud::Image)0x27) + 8.0f;
    bubbleBox->SetWidth(width);
}

/** Lights up a picture, with a sound that depends on what was won. */
void AwardAnimHighlight::Start(AwardAnimHighlightType newType, Widget* widget) {
    if (active)
        return;
    position = widget->position;
    image = widget->images[0];
    active = true;
    timeLeft = 1.0f;
    type = newType;
    partY = 0;
    offsetY = 0;
    unknown1c = 0;
    partSize.x = Hud::GetImageWidth((Hud::Image)image);
    flag2c = false;
    switch (type) {
    case HIGHLIGHT_0:
        partY = 0;
        partSize.y = 54.0f;
        PlaySound(4);
        break;
    case HIGHLIGHT_BUBBLES:
        partSize.y = 54.0f;
        offsetY = 54.0f;
        partY = 54.0f;
        PlaySound(7);
        break;
    case HIGHLIGHT_WHOLE:
        partSize.y = Hud::GetImageHeight((Hud::Image)image);
        flag2c = true;
        PlaySound(6);
        break;
    }
}

void StashWidgets::SetVisible(bool visible) {
    bubbleImage->SetVisible(visible);
    heartImage->SetVisible(visible);
    bubbleBox->SetVisible(visible);
    heartBox->SetVisible(visible);
    bubbleText->SetVisible(visible);
    heartText->SetVisible(visible);
    multiplierText->SetVisible(visible);
}

}
