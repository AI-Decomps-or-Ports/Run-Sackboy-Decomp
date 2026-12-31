#include "MenuContinue.h"
#include "Engine.h"
#include "MenuShop.h"
#include "Tether.h"
#include <math.h>

namespace Resource {
bool IsShowingSystemError();
}

namespace Menu {

EMIT static Continue* CreateContinue() { return new Continue; }

/** Hints about things that the player doesn't use. */
EMIT inline void Continue::CheckNagStatus() {
    if (!(AppMain::g_playerState.progress & 1 << 11)) {
        AppMain::g_playerState.progress |= 1 << 11;
        AppMain::g_playerState.stats[82] = 0;
        AppMain::g_playerState.stats[74] = 10;
        AppMain::g_playerState.stats[76] = 10;
        AppMain::g_playerState.stats[78] = 10;
        AppMain::g_playerState.stats[81] = 5;
        AppMain::g_playerState.stats[84] = 3;
        AppMain::g_playerState.stats[86] = 20;
        AppMain::g_playerState.stats[92] = 10;
        AppMain::g_playerState.dirty = true;
    }
    if (!(AppMain::g_playerState.progress & 1 << 12) && AppMain::g_playerState.stats[95] > 0) {
        if (ShowNag(NAG_MISSILE_JAMMER, -1, 0x55, 0, false, -1, 0, 0x54)) {
            AppMain::g_playerState.progress |= 1 << 12;
            AppMain::g_playerState.dirty = true;
        }
    } else if (AppMain::g_playerState.stats[88] >= 4) {
        if (ShowNag(NAG_SHIELD, -1, 0x2c, 0, false, -1, 0, 0x2b))
            SetCounter(88, 0);
    } else if (AppMain::g_playerState.stats[91] >= AppMain::g_playerState.stats[92]) {
        if (ShowNag(NAG_SAVE_ME, -1, 0x30, 0, false, -1, 0, 0x2f))
            SetCounter(91, 0);
        RaiseLimit(92);
    } else if (AppMain::g_playerState.stats[89] >= 5) {
        if (ShowNag(NAG_ENEMIES, 0x40, -1, 0, false, -1, 0, 0x3f))
            SetCounter(89, 0);
    } else if (AppMain::g_playerState.stats[90] >= 5) {
        if (ShowNag(NAG_JUMP_HIGH, -1, 0x32, 0, false, -1, 0, 0x31))
            SetCounter(90, 0);
    }
}

void Continue::OnBeginEnter() {
    continueButton->colour = Colour(COLOUR_BLUE);
    iconTime = 0;
    if (!purchasing && !confirming && canContinue) {
        if (AppMain::g_playerState.runStats[61] > 0)
            SetCounter(88, 0);
        SetCounter(91, AppMain::g_playerState.hearts ? AppMain::g_playerState.stats[91] + 1 : 0);
        SetCounter(90, AppMain::g_playerState.runStats[29] ? 0 : AppMain::g_playerState.stats[90] + 1);
        CheckNagStatus();
    }
    AppMain::g_playerState.SaveState();
    heartbeat = 0;
    avatarEnters = true;
    avatarLeaves = false;
    avatarPosition = FVec2(avatarTargetX, -50.0f);
    /* Someone who never had a heart isn't asked. */
    if (!canContinue || !(AppMain::g_playerState.stats[49] > 0 || AppMain::g_playerState.hearts || AppMain::g_playerState.stats[STAT_HEARTS_USED] > 0)) {
        canContinue = true;
        PushPage(&missionComplete, 0, true);
        return;
    }
    int continuesUsed = AppMain::g_pGame->continuesUsed;
    u32 needed = continuesUsed + 1;
    snprintf(heartCountString, sizeof heartCountString, " x%u ", needed);
    heartCountText->SetText(heartCountString);
    if (AppMain::g_playerState.hearts < needed) {
        tooFewHearts = true;
        continueIcon.widget->SetVisible(true);
        buyButton->SetVisible(true);
        heartImage->SetImage((Hud::Image)0x75);
        continueButton->SetVisible(false);
        panel->SetBorder((Hud::Image)0xe);
        timeChart->colour = BUY_COLOUR;
    } else {
        tooFewHearts = false;
        continueIcon.widget->SetVisible(true);
        buyButton->SetVisible(false);
        heartImage->SetImage((Hud::Image)0x74);
        continueButton->SetVisible(true);
        panel->SetBorder((Hud::Image)0x4);
        timeChart->colour = 0xfffda633;
    }

    /* The first time, and if an advert is there, the page also offers a free heart. */
    if (AppMain::g_pGame->config.saveMeHeartAdverts == 1 && Resource::AdvertIsReady(1) == true && continuesUsed == 0) {
        heartImage->SetPosition(FVec2(centreX - 180.0f, heartY));
        buyButton->SetPosition(FVec2(centreX - 150.0f, heartY + 100.0f));
        continueButton->SetPosition(FVec2(centreX - 150.0f, heartY + 100.0f));
        continueIcon.widget->SetPosition(FVec2(centreX - 150.0f, heartY + 100.0f));
        heartGlow->SetPosition(FVec2(centreX - 150.0f, heartY));
        panel->SetPosition(FVec2(panelX - 150.0f, panelY));
        heartCountText->SetPosition(FVec2(centreX - 90.0f, heartY));
        advertImage->SetVisible(true);
        advertButton->SetVisible(true);
        advertIcon.widget->SetVisible(true);
        advertGlow->SetVisible(true);
        advertPanel->SetVisible(true);
        orBack->SetVisible(true);
        orText->SetVisible(true);
        advertImage->SetPosition(FVec2(centreX + 150.0f, heartY));
        advertButton->colour = Colour(COLOUR_BLUE);
        advertButton->SetPosition(FVec2(centreX + 50.0f + 100.0f, heartY + 100.0f));
        advertIcon.widget->SetPosition(FVec2(centreX + 150.0f, heartY + 100.0f));
        advertGlow->SetPosition(FVec2(centreX + 150.0f, heartY));
        advertPanel->SetPosition(FVec2(panelX + 150.0f, panelY));
        closeButton->SetPosition(FVec2(panelX + 425.0f, panelY + 10.0f));
        closeImage->SetPosition(FVec2(panelX + 425.0f, panelY + 10.0f));
        timeChart->SetPosition(FVec2(panelX + 425.0f, panelY + 10.0f));
        timeChartBack->SetPosition(FVec2(panelX + 425.0f, panelY + 10.0f));
    } else {
        heartImage->SetPosition(FVec2(centreX - 40.0f, heartY));
        buyButton->SetPosition(FVec2(centreX, heartY + 100.0f));
        continueButton->SetPosition(FVec2(centreX, heartY + 100.0f));
        continueIcon.widget->SetPosition(FVec2(centreX, heartY + 100.0f));
        heartGlow->SetPosition(FVec2(centreX, heartY));
        panel->SetPosition(FVec2(panelX, panelY));
        heartCountText->SetPosition(FVec2(centreX + 60.0f, heartY));
        closeButton->SetPosition(FVec2(centreX + panelWidth * 0.5f - 10.0f, panelY + 10.0f));
        closeImage->SetPosition(FVec2(centreX + panelWidth * 0.5f - 10.0f, panelY + 10.0f));
        timeChart->SetPosition(FVec2(centreX + panelWidth * 0.5f - 10.0f, panelY + 10.0f));
        timeChartBack->SetPosition(FVec2(centreX + panelWidth * 0.5f - 10.0f, panelY + 10.0f));
        advertImage->SetVisible(false);
        advertButton->SetVisible(false);
        advertIcon.widget->SetVisible(false);
        advertGlow->SetVisible(false);
        advertPanel->SetVisible(false);
        orBack->SetVisible(false);
        orText->SetVisible(false);
    }

    timeChart->SetRotation(0);
    timeLeft = TIME;
    heartbeatPlayed = false;
    snprintf(timeString, sizeof timeString, " %d's ", TIME);
    int score = AppMain::g_playerState.runStats[STAT_SCORE];
    int best = AppMain::g_playerState.bestStats[STAT_SCORE].i;
    AppMain::FormatKNumberString(score, ownScoreString);
    ownScoreText->SetText(ownScoreString);
    friendCount = leaderboards->getLeaderboardNumEntries(0);
    if (Resource::FacebookHasPublishPermissions() == true && friendCount > 0) {
        friendIndex = 0;
        for (int i = 0; i < friendCount; i++) {
            friendIndex = i;
            if (best > (int)leaderboards->getLeaderboardScore(0, i))
                break;
        }
        if (friendIndex > 0) {
            AppMain::FormatKNumberString(leaderboards->getLeaderboardScore(0, friendIndex - 1), otherScoreString);
            otherScoreText->SetText(otherScoreString);
            otherText->SetText(22);
            ownColour = Colour(COLOUR_SCORE_BEHIND);
        } else {
            AppMain::FormatKNumberString(leaderboards->getLeaderboardScore(0, friendIndex), otherScoreString);
            otherScoreText->SetText(otherScoreString);
            otherText->SetText(23);
            ownColour = Colour(COLOUR_SCORE_AHEAD);
        }
    } else {
        AppMain::FormatKNumberString(bestScore, otherScoreString);
        otherScoreText->SetText(otherScoreString);
        if (bestScore > score) {
            otherText->SetText(22);
            ownColour = Colour(COLOUR_SCORE_BEHIND);
        } else {
            otherText->SetText(23);
            ownColour = Colour(COLOUR_SCORE_AHEAD);
        }
    }

    if (purchasing) {
        purchasing = false;
        if (AppMain::g_playerState.hearts < needed) {
            PushPage(&missionComplete, 0, true);
            avatarLeaves = true;
        } else {
            if (purchase.succeeded) {
                Flush(true, 0);
                Flush(true, 1);
            } else {
                Flush(false, 0);
                Flush(false, 1);
            }
            AppMain::g_bUsedHeart = true;
            avatarLeaves = true;
        }
    }
    if (confirming) {
        confirming = false;
        if (confirm.confirmed && !confirm.refused) {
            if (Resource::IapRequestPurchase(Resource::IapFindProduct(productId)) == true) {
                purchasing = true;
                u32 oldHearts = packHearts;
                u32 hearts = promoHearts;
                purchase.oldHearts = oldHearts;
                purchase.hearts = hearts;
                purchase.bubbles = 0;
                purchase.spinnerImage->SetImage(confirm.previewImage->images[0]);
                purchase.specialImage = 0xffff;
                purchase.special = -1;
                AppMain::g_pTether->SetRgba(FVec4(0, 0, 0, 0));
                purchase.productId = productId;
                PushPage(&purchase, 0, true);
            } else {
                if (AppMain::GetPoppit()->shown > 0.0f)
                    AppMain::GetPoppit()->SetVisible(false);
                ShopBubbles::ShowStoreError();
            }
        } else {
            PushPage(&missionComplete, 0, true);
        }
    }
    stash.OnBeginEnter();
}

void Continue::OnFinishExit() {
    if (heartbeat) {
        heartbeat->Stop();
        heartbeat = 0;
    }
}

/** The pictures on the button for going on. */
static const int kContinueImages[3] = {0x2f, 0x30, 0x31};

int Continue::OnUpdate(float newDeltaTime) {
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    deltaTime = newDeltaTime;
    if (Resource::AdvertGetReward(1) == true) {
        if (heartbeat)
            heartbeat->Stop();
        AppMain::g_playerState.stats[91] = 0;
        GoOn(false);
        AppMain::g_playerState.hearts++;
        AppMain::g_playerState.dirty = true;
    }
    if (!Resource::IsShowingSystemError())
        timeLeft -= newDeltaTime;
    if (!heartbeatPlayed && timeLeft < 4.0f) {
        heartbeatPlayed = true;
        heartbeat = AudioFX::Play((AudioFX::ID)0x2a, 1.0f, 1.0f, false, false);
    }
    iconTime += newDeltaTime;
    float iconScale = continueIcon.scale * continueIcon.parent->scale;
    continueIcon.widget->SetScale(iconScale);
    continueIcon.widget->SetPosition(FVec2(continueIcon.parent->position.x + continueIcon.parent->scale * continueIcon.offset.x,
                                           continueIcon.parent->position.y + continueIcon.parent->scale * continueIcon.offset.y));
    if (iconTime > 0.16f) {
        iconTime = 0;
        continueIcon.ticks++;
        continueIcon.widget->SetImage((Hud::Image)kContinueImages[(u32)continueIcon.ticks % 3]);
    }

    /* A finger beside the button makes the time run four times as fast. */
    if (AppMain::TouchTestRect(FVec2(0, 0), FVec2(width, height), 0, false)) {
        float buttonWidth = Hud::GetImageWidth((Hud::Image)0x166);
        float buttonHeight = Hud::GetImageHeight((Hud::Image)0x35);
        FVec2 corner = continueButton->position;
        corner.x -= buttonWidth * 0.5f;
        corner.y -= buttonHeight * 0.5f;
        if (!AppMain::TouchTestRect(corner, FVec2(buttonWidth, buttonHeight), 0, false))
            timeLeft -= newDeltaTime * 3.0f;
    }
    float ownScale = sinf(timeLeft) * 0.1f + 1.0f;
    ownScoreText->SetScale(ownScale);
    if (timeLeft <= 0.0f) {
        PushPage(&missionComplete, 0, false);
        avatarLeaves = true;
    }
    timeChart->SetRotation(1.0f - timeLeft / 6.0f);
    int seconds = (int)timeLeft + 1;
    snprintf(timeString, sizeof timeString, " %d's ", (float)seconds > 6.0f ? 6 : seconds);
    SetWidgetColour(continueButton, pressedWidget == continueButton ? Colour(COLOUR_PINK) : Colour(COLOUR_BLUE));
    SetWidgetColour(buyButton, pressedWidget == buyButton ? Colour(COLOUR_PINK) : BUY_COLOUR);
    SetWidgetColour(advertButton, pressedWidget == advertButton ? Colour(COLOUR_PINK) : Colour(COLOUR_BLUE));
    return 0;
}

void Continue::OnRender(PrimitiveBuffer* buffer) {
    float away = 0;
    if (entering)
        away = 1.0f - transitionTime * 5.0f;
    if (exiting) {
        away = transitionTime * 5.0f * 1.2f;
        if (away > 1.0f)
            return;
    }
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
    Hud::AddBorderSprite((Hud::Image)4, buffer, -1.0f, -1.0f, width + 2.0f, height + 2.0f, 5.0f, 0x96000000);
    away *= height;

    /* A round frame for each score, made of four quarters. */
    float halfWidth = Hud::GetImageWidth((Hud::Image)0x45) * 0.9f * 0.5f;
    float halfHeight = Hud::GetImageHeight((Hud::Image)0x45) * 0.9f * 0.5f;
    Hud::AddScaledSprite((Hud::Image)0x44, buffer, otherPosition.x, otherPosition.y - away, 0.9f, 0.9f, true, Colour(COLOUR_SCORE_AHEAD));
    Hud::AddScaledSprite((Hud::Image)0x45, buffer, otherPosition.x - halfWidth, otherPosition.y - away - halfHeight, 0.9f, 0.9f, true, 0xffffffff);
    Hud::AddScaledSprite((Hud::Image)0x45, buffer, otherPosition.x - halfWidth, otherPosition.y - away + halfHeight, 0.9f, -0.9f, true, 0xffffffff);
    Hud::AddScaledSprite((Hud::Image)0x45, buffer, otherPosition.x + halfWidth, otherPosition.y - away + halfHeight, -0.9f, -0.9f, true, 0xffffffff);
    Hud::AddScaledSprite((Hud::Image)0x45, buffer, otherPosition.x + halfWidth, otherPosition.y - away - halfHeight, -0.9f, 0.9f, true, 0xffffffff);

    halfWidth = Hud::GetImageWidth((Hud::Image)0x45) * 0.8f * 0.5f;
    halfHeight = Hud::GetImageHeight((Hud::Image)0x45) * 0.8f * 0.5f;
    Hud::AddScaledSprite((Hud::Image)0x44, buffer, ownPosition.x, ownPosition.y - away, 0.8f, 0.8f, true, ownColour);
    Hud::AddScaledSprite((Hud::Image)0x45, buffer, ownPosition.x - halfWidth, ownPosition.y - away - halfHeight, 0.8f, 0.8f, true, 0xffffffff);
    Hud::AddScaledSprite((Hud::Image)0x45, buffer, ownPosition.x - halfWidth, ownPosition.y - away + halfHeight, 0.8f, -0.8f, true, 0xffffffff);
    Hud::AddScaledSprite((Hud::Image)0x45, buffer, ownPosition.x + halfWidth, ownPosition.y - away + halfHeight, -0.8f, -0.8f, true, 0xffffffff);
    Hud::AddScaledSprite((Hud::Image)0x45, buffer, ownPosition.x + halfWidth, ownPosition.y - away - halfHeight, -0.8f, 0.8f, true, 0xffffffff);
}

void Continue::RenderFramePostMenu2D(PrimitiveBuffer* buffer) {
    if (Resource::FacebookHasPublishPermissions() == true && friendCount > 0) {
        int entry = friendIndex < 1 ? friendIndex : friendIndex - 1;
        Texture* avatar = leaderboards->getLeaderboardAvatar(0, entry);
        if (avatar) {
            const float HALF = 29.0f;
            const float SKEW = 4.0f;
            buffer->SetTexture(avatar);
            float left = avatarPosition.x - HALF;
            float top = avatarPosition.y - HALF;
            float right = avatarPosition.x + HALF;
            float bottom = avatarPosition.y + HALF;
            buffer->AddQuad(FVec2(left, top - SKEW), FVec2(right + SKEW, top), FVec2(right, bottom), FVec2(left - SKEW, bottom), FVec2(0, 1.0f),
                            FVec2(1.0f, 1.0f), FVec2(1.0f, 0), FVec2(0, 0), 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff);
            Hud::AddScaledSprite((Hud::Image)0x46, AppMain::g_pPrimBuffer, avatarPosition.x, avatarPosition.y, 1.0f, 1.0f, true, 0xffffffff);
        } else if (leaderboards->getLeaderboardEntryType(0, entry) == 0 && (int)leaderboards->getLeaderboardAvatarID(0, entry) > 0 &&
                   (int)leaderboards->getLeaderboardAvatarID(0, entry) < Hud::IMAGE_COUNT) {
            Hud::AddScaledSpriteClip((Hud::Image)leaderboards->getLeaderboardAvatarID(0, entry), buffer, avatarPosition.x, avatarPosition.y,
                                     1.0f, 1.0f, 0xffffffff);
            Hud::AddScaledSpriteClip((Hud::Image)0x47, buffer, avatarPosition.x, avatarPosition.y, 1.0f, 1.0f, 0xffffffff);
        } else {
            Hud::AddScaledSprite((Hud::Image)0x48, AppMain::g_pPrimBuffer, avatarPosition.x, avatarPosition.y, 1.0f, 1.0f, true, 0xffffffff);
        }
    } else {
        Hud::AddScaledSprite((Hud::Image)0x48, AppMain::g_pPrimBuffer, avatarPosition.x, avatarPosition.y, 1.0f, 1.0f, true, 0xffffffff);
    }

    if (avatarEnters) {
        if (avatarPosition.y < avatarTargetY)
            avatarPosition.y += deltaTime * 4000.0f;
        if (avatarPosition.y > avatarTargetY) {
            avatarEnters = false;
            avatarPosition.y = avatarTargetY;
        }
    } else if (avatarLeaves) {
        if (avatarPosition.y > -50.0f)
            avatarPosition.y += deltaTime * -4500.0f;
        if (avatarPosition.y < -50.0f) {
            avatarLeaves = false;
            avatarPosition.y = -50.0f;
        }
    }
    stash.RenderFramePostMenu2D(buffer);
}

void Continue::OnRelease(Widget* widget) {
    if (advertButton == widget)
        Resource::AdvertShowAdvert(1);
    if (buyButton == widget && GetHeartsNeeded() > AppMain::g_playerState.hearts) {
        u32 missing = GetHeartsNeeded() - AppMain::g_playerState.hearts;
        /* The smallest pack that has enough hearts.
           ORIGINAL BEHAVIOR: if even the biggest one is too small, the page promises as many as are needed. */
        productId = AppMain::kProductHeartPack1String;
        if (missing <= GetPromoHearts(10)) {
            productId = AppMain::kProductHeartPack1String;
            packHearts = 10;
            promoHearts = GetPromoHearts(10);
        } else if (missing <= GetPromoHearts(30)) {
            productId = AppMain::kProductHeartPack2String;
            packHearts = 30;
            promoHearts = GetPromoHearts(30);
        } else if (missing <= GetPromoHearts(50)) {
            productId = AppMain::kProductHeartPack3String;
            packHearts = 50;
            promoHearts = GetPromoHearts(50);
        } else if (missing <= GetPromoHearts(100)) {
            productId = AppMain::kProductHeartPack4String;
            packHearts = 100;
            promoHearts = GetPromoHearts(100);
        } else if (missing <= GetPromoHearts(250)) {
            productId = AppMain::kProductHeartPack5String;
            packHearts = 250;
            promoHearts = GetPromoHearts(250);
        } else if (missing <= GetPromoHearts(500)) {
            productId = AppMain::kProductHeartPack6String;
            packHearts = 500;
            promoHearts = GetPromoHearts(500);
        } else {
            productId = AppMain::kProductHeartPack6String;
            packHearts = 500;
            promoHearts = missing;
        }
        confirm.kind = 0;
        confirm.action = ConfirmPurchase::ACTION_HEARTS;
        confirm.oldHearts = packHearts;
        confirm.newHearts = promoHearts;
        char number[16];
        PrintNumber(missing, number);
        char price[64];
        Page* page = &confirm;
        int product = Resource::IapFindProduct(productId);
        int locale = Resource::GetLocale();
        int turkish = FindLocale("tr", true, false);
        if (Resource::IsInternetAvailable() == true && product != -1) {
            snprintf(price, sizeof price, "%s", Resource::IapGetProductPriceString(product));
            const char* format = GetLoc(missing == 1 ? 130 : 132, Resource::GetLocale());
            if (locale == turkish)
                snprintf(question, sizeof question, format, number, price, promoHearts);
            else
                snprintf(question, sizeof question, format, number, promoHearts, price);
        } else {
            snprintf(price, sizeof price, "%s", GetLoc(134, Resource::GetLocale()));
            snprintf(question, sizeof question, GetLoc(missing == 1 ? 131 : 133, Resource::GetLocale()), number);
        }
        confirm.SetCostString(price);
        confirm.previewImage->SetImage((Hud::Image)0xaa);
        confirm.questionText->SetText(question);
        confirm.titleText->SetText(0x134);
        confirm.unknown184 = true;
        AppMain::g_pTether->SetRgba(FVec4(0, 0, 0, 0));
        PushPage(page, 0, false);
        confirming = true;
    }
    if (continueButton == widget) {
        if (heartbeat)
            heartbeat->Stop();
        if (GetHeartsNeeded() <= AppMain::g_playerState.hearts) {
            SetCounter(91, 0);
            GoOn(false);
        }
    }
    if (closeButton == widget)
        timeLeft = 0;
}

}
