/* The two boosts that the player can buy in the first seconds of a run. */
#include "Game.h"

#include <string.h>

#include "AppMain.h"
#include "Hud.h"
#include "Menu.h"
#include "PrimitiveBuffer.h"

#include <math.h>

namespace VeryRandom { u32 Get(); }
class AudioSource;
namespace AppMain { bool IsTouching(); }
namespace AudioFX { AudioSource* Play(ID sound, float volume, float pitch, bool loop, bool unknown); }
namespace Menu {
void PushPage(Page* page, int layer, bool immediately);
void PopPage(int layer, bool immediately);
}
const char* GetLoc(int stringId, int locale);
int FindLocale(const char* code, bool unknown1, bool unknown2);
void PrintNumber(int number, char* outText);

/** Picks two boosts at random: the head start to Avalonia only on the left, the one to the Canyons only on the right, and never
 *  more prizes (4). */
void Game::StartSpecials::Init() {
    freeTextAngle = -90.0f;
    if (AppMain::g_playerState.purchases & PURCHASE_FREE_BOOSTS)
        AppMain::g_playerState.freebieCollected = true;
    isFree = AppMain::g_playerState.freebieCollected;
    needsLayout = true;
    pressedTime = 0.0f;
    pressedPosition = FVec2(-1000.0f, -1000.0f);
    pressedScale = 0.0f;
    timer = 0;
    slotState[0] = 0;
    slotState[1] = 0;
    for (;;) {
        bool same = slotState[0] == slotState[1];
        bool bothHeadStarts = (slotState[0] == 0 && slotState[1] == 1) | (slotState[0] == 1 && slotState[1] == 0);
        bool jammerTooEarly = !(AppMain::g_playerState.progress & 0x1000) && (slotState[0] == 5 || slotState[1] == 5);
        bool prizes = slotState[0] == 4 || slotState[1] == 4;
        bool shieldOwned = (AppMain::g_playerState.purchases & PURCHASE_AUTO_SHIELD) && (slotState[0] == 6 || slotState[1] == 6);
        bool headStartBlocked = (slotState[0] == 0 || slotState[1] == 1) &&
                              !(AppMain::g_playerState.purchases & PURCHASE_INITIAL_STICKER) &&
                              (AppMain::g_playerState.purchases & PURCHASE_MORE_GOODIES);
        bool wrong = slotState[1] == 0 || (headStartBlocked | (slotState[0] == 1));
        if (!(same || bothHeadStarts || jammerTooEarly || prizes || shieldOwned || wrong))
            break;
        slotState[0] = VeryRandom::Get() % 7;
        slotState[1] = VeryRandom::Get() % 7;
    }
    /* Offers the missile jammer in the first three runs in which that is allowed. */
    if ((AppMain::g_playerState.progress & 0x1000) && slotState[0] != 5 && slotState[1] != 5) {
        int offers = AppMain::g_playerState.stats[STAT_JAMMER_OFFERS];
        if (offers < 3) {
            AppMain::g_playerState.stats[STAT_JAMMER_OFFERS] = offers + 1;
            AppMain::g_playerState.dirty = true;
            slotState[VeryRandom::Get() & 1] = 5;
        }
    }
    for (int i = 0; i < 2; i++) {
        Slot& slot = slots[i];
        slot.image = 0x92;
        slot.textId = -1;
        slot.touchTicks = 0;
        strcpy(slot.text, "? ? ?");
        slot.scale = 0.3f;
        switch (slotState[i]) {
            case 0:
                slot.image = 0x93;
                slot.textId = 0xf1;
                slot.special = SPECIAL_HEAD_START;
                break;
            case 1:
                slot.image = 0x94;
                slot.textId = 0xf3;
                slot.special = SPECIAL_MEGA_HEAD_START;
                break;
            case 2:
                slot.image = 0x92;
                slot.textId = 0xef;
                slot.special = SPECIAL_MULTIPLIER;
                break;
            case 3:
                slot.image = 0x95;
                slot.textId = 0xf4;
                slot.special = SPECIAL_BLUE_BUBBLES;
                slot.scale = 0.4f;
                break;
            case 4:
                slot.image = 0x96;
                slot.textId = 0xf5;
                slot.special = SPECIAL_MORE_PRIZES;
                break;
            case 5:
                slot.image = 0x97;
                slot.textId = 0xf6;
                slot.special = SPECIAL_MISSILE_JAMMER;
                slot.scale = 0.4f;
                break;
            case 6:
                slot.image = 0x98;
                slot.textId = 0xf7;
                slot.special = SPECIAL_SHIELD;
                break;
        }
    }
}

/** The two boxes with the boosts, what they cost and the bubbles that the player has. Also handles the touches on them. */
void Game::RenderSpecialsSelection2D(PrimitiveBuffer* buffer) {
    static float s_boxWidth;             /* of the box with the player's bubbles */
    static float s_numberScale = 1.0f;
    PlayerState* state = AppMain::GetPlayerState();
    float screenWidth = AppMain::GetLogicalWidth();
    float screenHeight = AppMain::GetLogicalHeight();
    FVec2 centre(screenWidth * 0.5f, screenHeight * 0.5f);
    FVec2 size(190.0f, 220.0f);
    float gap = s_boxWidth + 60.0f;
    float alpha = 1.0f;
    if (missionOverlay.entering)
        alpha = missionOverlay.transitionTime * 5.0f;
    else if (missionOverlay.exiting)
        alpha = missionOverlay.transitionTime * -5.0f + 1.0f;
    float border = Hud::GetImageWidth((Hud::Image)4) * 0.5f;
    if (startSpecials.timer == 0) {
        startSpecials.pressedScale += 0.13f;
        if (startSpecials.pressedScale > 2.0f * 3.14159f)
            startSpecials.pressedScale -= 2.0f * 3.14159f;
    }
    u32 white = 0xffffff | (int)(alpha * 255.0f) << 24;
    float left = centre.x - (gap * 0.5f + size.x);
    float top = centre.y + 50.0f;
    top += top * (1.0f - alpha);
    bool touched = false;
    /* ORIGINAL BEHAVIOR: only a box that isn't touched starts again with white; a touched second box begins with the colour of
     * the first. */
    u32 colour = white;
    for (u32 i = 0; i < 2; i++) {
        StartSpecials::Slot& slot = startSpecials.slots[i];
        u32 priceColour = 0xffd000e2;
        slot.position = FVec2(left + i * (gap + size.x), top);
        if (!startSpecials.opensShop && !unknown39 && alpha == 1.0f &&
            AppMain::TouchTestRect(slot.position, size, 0, false) == true) {
            slot.touchTicks++;
            colour -= 0x555555;
            touched = true;
            if (slot.touchTicks != 0) {
                if (slot.touchTicks <= 0xfffe) {
                    AudioFX::Play((AudioFX::ID)1, 1.0f, 1.0f, false, false);
                    int special = slot.special;
                    startSpecials.selected = i;
                    if (state->bubbles < (u32)commerce.specialPrice[special] && !state->freebieCollected) {
                        /* Too few bubbles: stops the game and offers to buy some. */
                        if (!paused) {
                            AudioManager::g_audioManager.Pause();
                            AudioPauseMusic();
                            AudioFX::Play((AudioFX::ID)0, 1.0f, 1.0f, false, false);
                            pausePage.purchase.bubbles = 10000;
                            pausePage.purchase.oldHearts = 0;
                            pausePage.purchase.hearts = 0;
                            pausePage.purchase.spinnerImage->SetImage((Hud::Image)slot.image);
                            pausePage.confirm.previewImage->SetImage((Hud::Image)slot.image);
                            pausePage.purchase.specialImage = 0xffff;
                            pausePage.purchase.special = special;
                            pausePage.purchaseNameId = slot.textId;
                            pausePage.purchaseCost = commerce.specialPrice[special];
                            SetPaused(true, false);
                            pausePage.purchaseStep = 1;
                            startSpecials.opensShop = true;
                        }
                    } else {
                        AddSpecialStatThroughImage(slot.image);
                        if (special != -1 && !specialActive[special]) {
                            SetSpecialActive(special, true);
                            if (!state->freebieCollected)
                                AppMain::GetPlayerState()->SpendBubbles(commerce.specialPrice[special]);
                            state->freebieCollected = false;
                            unknown39 = true;
                        }
                    }
                }
                slot.touchTicks = 0xffff;
                priceColour = 0xffff76ff;
            }
        } else {
            slot.touchTicks = 0;
            colour = white;
        }

        /* The picture swings up and down until one of the boosts is pressed. */
        float swing = sinf(i * 3.14159f + startSpecials.pressedScale);
        FVec2 picture(slot.position.x + size.x * 0.5f, slot.position.y + size.y * 0.25f - 18.0f + swing * -13.0f);
        float scale = swing * 0.09f + 0.91f;
        if (startSpecials.selected == -1) {
            Hud::AddBorderSprite((Hud::Image)4, buffer, slot.position.x, slot.position.y, size.x, size.y, border, colour);
        } else {
            float grow = specialPressTime * 2.0f * 0.05f + 1.0f;
            if (startSpecials.selected == (int)i) {
                float width = size.x * grow;
                float height = size.y * grow;
                Hud::AddBorderSprite((Hud::Image)4, buffer, slot.position.x + (size.x - width) * 0.5f,
                                     slot.position.y + (size.y - height) * 0.5f, width, height, border, colour);
                /* The picture flies up, the others than the head starts to their place in the corner. */
                float part = specialPressTime * 2.5f;
                if (part > 1.0f)
                    part = 1.0f;
                u32 state = startSpecials.slotState[startSpecials.selected];
                if (state >= 2) {
                    FVec2 target(screenWidth - (startSpecials.slotState[i] == 6 ? 171.0f : 166.0f), 53.0f);
                    picture.x += part * (target.x - picture.x);
                    picture.y += part * (target.y - picture.y);
                }
                scale -= part * (1.0f - slot.scale);
                specialPressTime += 1.0f / 60.0f;
                if (!paused)
                    missionOverlay.timeLeft = 0.1f;
                priceColour = 0xffff76ff;
                if (specialPressTime > 0.5f && alpha == 1.0f) {
                    if (startSpecials.opensShop)
                        Menu::PushPage(&pausePage, 0, false);
                    else
                        Menu::PopPage(0, false);
                    startSpecials.timer = startSpecials.slotState[startSpecials.selected] < 2 ? 255 : 256;
                    startSpecials.pressedPosition = picture;
                    if (state >= 2)
                        startSpecials.pressedScale = slot.scale;
                    else
                        startSpecials.pressedScale = part * 0.125f + scale;
                }
            } else {
                float width = size.x * grow;
                float height = size.y * grow;
                float fade = 1.0f - specialPressTime * 2.0f;
                colour &= 0xffffff;
                if (!(fade < 0.0f))
                    colour |= (int)(fade * 255.0f) << 24;
                Hud::AddBorderSprite((Hud::Image)4, buffer, slot.position.x + (size.x - width) * 0.5f,
                                     slot.position.y + (size.y - height) * 0.5f, width, height, border, colour);
                scale = 1.0f;
            }
        }
        Hud::AddStretchSprite((Hud::Image)19, buffer, slot.position.x, slot.position.y, size.x, size.y, colour & ~0x55000000, 0.0f);

        FVec2 price(slot.position.x + size.x * 0.5f, slot.position.y + (size.y - 32.0f));
        priceColour = (priceColour & 0xffffff) | (colour >> 24) << 24;
        if (startSpecials.isFree) {
            const char* text = GetLoc(14, Resource::GetLocale());
            FVec2 extent(0.0f, 0.0f);
            PrimitiveBuffer::PrintExtent(&extent, AppMain::GetTrueTypeFont((AppMain::FontStyle)1), 40, text);
            float halfWidth = extent.x * 0.5f + 18.0f;
            Hud::AddBorderSprite((Hud::Image)0x165, buffer, slot.position.x + size.x * 0.5f - halfWidth,
                                 slot.position.y + size.y - 54.0f, halfWidth * 2.0f, 44.0f, 24.0f, priceColour);
            buffer->Print(AppMain::GetTrueTypeFont((AppMain::FontStyle)1), price, AppMain::GetTrueTypeFontSize((AppMain::FontStyle)2),
                          1.0f, colour, 5, text);
            Hud::AddScaledSprite((Hud::Image)253, buffer, halfWidth + price.x + 5.0f, price.y, 0.25f, 0.25f, true, colour);
        } else {
            Hud::AddBorderSprite((Hud::Image)0x165, buffer, slot.position.x + size.x * 0.5f - 66.0f,
                                 slot.position.y + size.y - 54.0f, 132.0f, 44.0f, 24.0f, priceColour);
            buffer->Print(AppMain::GetTrueTypeFont((AppMain::FontStyle)1), price, AppMain::GetTrueTypeFontSize((AppMain::FontStyle)2),
                          1.0f, colour, 5, "%d", commerce.specialPrice[slot.special]);
            Hud::AddScaledSprite((Hud::Image)39, buffer, price.x + 55.0f, price.y, 0.5f, 0.5f, true, colour);
        }
        /* This name is too long in Finnish. */
        float nameScale = 1.0f;
        if (slot.textId == 0xf6 && Resource::GetLocale() == FindLocale("fi", true, false))
            nameScale = 0.875f;
        FreeTypeFont* nameFont = AppMain::GetTrueTypeFont((AppMain::FontStyle)20);
        FVec2 name(slot.position.x + size.x * 0.5f, slot.position.y + (size.y * 0.5f + 20.0f));
        int nameSize = AppMain::GetTrueTypeFontSize((AppMain::FontStyle)21);
        buffer->PrintRotate(nameFont, name, nameSize, nameScale, -7.0f, colour, 5, "%s", GetLoc(slot.textId, Resource::GetLocale()));
        if (startSpecials.timer == 0)
            Hud::AddScaledSprite((Hud::Image)slot.image, buffer, picture.x, picture.y, scale, scale, true, colour);
    }

    /* A touch beside the boxes closes them. */
    if (!paused && AppMain::IsTouching() == true && !unknown38 && !(unknown39 | touched)) {
        unknown39 = true;
        Menu::PopPage(0, false);
    }
    float bottom = top + (size.y - 50.0f);
    if (startSpecials.isFree) {
        Hud::AddScaledSprite((Hud::Image)253, buffer, centre.x, bottom + 20.0f, 1.0f, 1.0f, true, 0xffffffff);
        s_boxWidth = Hud::GetImageWidth((Hud::Image)253) + 20.0f;
        const char* text = GetLoc(313, Resource::GetLocale());
        FreeTypeFont* font = AppMain::GetTrueTypeFont((AppMain::FontStyle)15);
        buffer->PrintCircle(font, FVec2(centre.x, bottom + 35.0f), AppMain::GetTrueTypeFontSize((AppMain::FontStyle)15), 1.0f,
                            startSpecials.freeTextAngle, 90.0f, false, 0xffffffff, text);
        startSpecials.freeTextAngle -= 0.33333f;
    } else {
        char number[16];
        PrintNumber(state->bubbles, number);
        FreeTypeFont* font = AppMain::GetTrueTypeFont((AppMain::FontStyle)5);
        FVec2 extent(0.0f, 0.0f);
        PrimitiveBuffer::PrintExtent(&extent, font, AppMain::GetTrueTypeFontSize((AppMain::FontStyle)5), number);
        float imageWidth = Hud::GetImageWidth((Hud::Image)39);
        if (startSpecials.needsLayout) {
            s_boxWidth = imageWidth + extent.x + 10.0f;
            startSpecials.needsLayout = false;
            if ((int)strlen(GetLoc(278, Resource::GetLocale())) >= 7) {
                s_numberScale = 0.9f;
                int fontSize = AppMain::GetTrueTypeFontSize((AppMain::FontStyle)5);
                PrimitiveBuffer::PrintExtent(&extent, font, fontSize, GetLoc(278, Resource::GetLocale()));
                extent.x *= s_numberScale;
                if (s_boxWidth < extent.x)
                    s_boxWidth = extent.x;
            }
        }
        FVec2 box(centre.x - s_boxWidth * 0.5f, bottom + 6.0f);
        Hud::AddBorderSprite((Hud::Image)4, buffer, box.x, box.y - 44.0f, s_boxWidth, 88.0f, border, 0xffffffff);
        Hud::AddScaledSprite((Hud::Image)39, buffer, imageWidth * 0.5f + box.x, box.y, 1.0f, 1.0f, true, 0xffffffff);
        buffer->Print(font, FVec2(imageWidth + box.x, box.y), AppMain::GetTrueTypeFontSize((AppMain::FontStyle)5), s_numberScale,
                      white, 4, "%s", number);
    }
    Hud::AddRotatedSprite((Hud::Image)122, buffer, centre.x - 112.0f, bottom - 120.0f, 1.0f, -45.0f, 0xffffffff, 0);
    Hud::AddRotatedSprite((Hud::Image)122, buffer, centre.x + 50.0f, bottom - 105.0f, 1.0f, 45.0f, 0xffffffff, Hud::FLIP_HORIZONTAL);
    FreeTypeFont* titleFont = AppMain::GetTrueTypeFont((AppMain::FontStyle)15);
    buffer->PrintRotate(titleFont, FVec2(centre.x, bottom - 150.0f), 40, 1.0f, 7.0f, white, 5, GetLoc(278, Resource::GetLocale()));
}
