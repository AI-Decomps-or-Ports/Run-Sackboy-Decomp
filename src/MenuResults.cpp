#include "MenuResults.h"
#include "Player.h"
#include "ToolTipManager.h"
#include <math.h>

int GetDefaultLocale();

namespace Menu {

const float PI_OVER_180 = 3.14159f / 180.0f;

EMIT static Results* CreateResults() { return new Results; }

/** Opens an announcement, unless something is already open above this page. */
static inline void ShowNag(int kind, int textId, int lowerTextId, int buttonCount, bool hasText, int firstTextId, int firstImage, int titleId) {
    if (!AppMain::g_pNagPage->active && !GetPage(1)) {
        AppMain::g_pNagPage->Setup(kind, textId, lowerTextId, buttonCount, hasText, firstTextId, (Hud::Image)firstImage, titleId, (Hud::Image)0, 0);
        PushPage(AppMain::g_pNagPage, 1, true);
    }
}

void Results::RenderFramePostMenu2D(PrimitiveBuffer* buffer) { stash.RenderFramePostMenu2D(buffer); }

void Results::OnBeginEnter() {
    float width = AppMain::GetLogicalWidth();
    float centreY = AppMain::GetLogicalHeight() * 0.5f;
    purchase.stash.SetTransition(0);
    missions.confirm.stash.SetTransition(0);
    if (AppMain::g_pGame)
        AppMain::g_pGame->canHeadStart = false;
    AppMain::g_pGame->world->player->data.usedContinue = false;
    Resource::SetupLocalNotification(Resource::NOTIFICATION_DAILY_PRIZE, 0, -1, false, "", -1);
    if (DailyPlayTime::GetTimeToGo() > 100) {
        int seconds = DailyPlayTime::GetTimeToGo();
        Resource::SetupLocalNotification(Resource::NOTIFICATION_DAILY_PRIZE, seconds, -1, true, GetLoc(0x24f, Resource::GetLocale()), -1);
    }
    missions.SetAllSkipButtonsEnabled(false);
    if (missions.background)
        missions.background->SetScale(0.05f);
    advertTextTime = 0;
    unknownB68 = false;
    leaderboards->postLeaderboardScore(0, AppMain::g_playerState.runStats[24]);
    CheckNagStatsShowOnce();
    if (AppMain::IsGameScreen())
        AppMain::g_pGame->SetPostRaceScreenActive(true);

    /* The panel comes out of Sackboy. */
    AppMain::GetPoppit()->image = 4;
    AppMain::GetPoppit()->SetVisible(true);
    PlaySound(0x51);
    FVec2 from(0, 0);
    AppMain::Project(FVec3(AppMain::g_pGame->world->player->data.position.x, AppMain::g_pGame->world->player->data.position.y, 0), from);
    from.y += 150.0f;
    AppMain::GetPoppit()->Place(from, FVec2(0, 0));
    AppMain::GetPoppit()->MoveTo(FVec2(width - 439.0f + 4.0f, centreY - 110.0f), FVec2(423.0f, 416.0f));
    AppMain::g_pTether->Stabilise(200);

    frames = 0;
    for (int i = 0; i < BUTTONS; i++)
        buttons[i]->SetEnabled(false);
    mode = MODE_BUTTONS;
    missions.SetMissionCompleteState(MissionWidgets::STATE_HIDDEN);
    for (int i = 0; i < 3; i++) {
        badges[i].widget->SetVisible(false);
        badges[i].ticks = i * 30;
    }
    Widget* w = buttons[BUTTON_SHOP];
    u32 colour = Colour(COLOUR_SPECIAL);
    if (AppMain::g_playerState.progress & 1 << 15) {
        w->textColour = COLOUR_WHITE;
        w->colour = colour;
        w->SetEnabled(true);
        buttons[BUTTON_SHOP]->SetFlag(WIDGET_ADDITIVE, false);
    } else {
        w->textColour = 0x50ffffff;
        w->colour = colour & 0x50ffffff;
        w->SetEnabled(false);
        buttons[BUTTON_SHOP]->SetFlag(WIDGET_ADDITIVE, false);
    }

    bool purchasing = false;
    if (missions.skipRequested) {
        stash.SetTransition(0);
        ShowMissions();
        missions.UpdateMissionComplete(0, false, true);
        missions.OnUpdate(0);
        AppMain::g_ToolTipManager.Flush();
        if (purchase.succeeded)
            missions.confirm.kind = 0;
        if (purchase.cancelled || purchase.finished) {
            purchase.cancelled = false;
            purchase.finished = false;
            purchase.succeeded = false;
            missions.skipRequested = false;
        } else if (missions.HandlePurchase() == true) {
            StartPurchase();
            purchasing = true;
        } else {
            missions.confirm.confirmed = false;
            missions.skipRequested = false;
        }
        if (purchase.succeeded)
            purchase.succeeded = false;
        SetButtonsPageWidgetsVisible(false);
    } else if (nagsChecked && nag && nag->missions.skipRequested) {
        stash.SetTransition(0);
        ShowMissions();
        missions.UpdateMissionComplete(0, false, true);
        missions.OnUpdate(0);
        AppMain::g_ToolTipManager.Flush();
        if (purchase.succeeded)
            nag->missions.confirm.kind = 0;
        if (!nagPurchased && nag->missions.HandlePurchase() == true) {
            StartPurchase();
            nagPurchased = true;
            nagsChecked = false;
        } else {
            nag->missions.confirm.confirmed = false;
            nag->missions.skipRequested = false;
        }
        if (purchase.succeeded)
            purchase.succeeded = false;
    } else {
        stash.OnBeginEnter();
        stash.SetTransition(TRANSITION_FROM_TOP);
        if (!nagsChecked) {
            nagPurchased = false;
            nagsChecked = true;
            UpdateNagStats();
            CheckNagStats();
        }
        SendAnalytics();
        SetButtonsPageWidgetsVisible(true);
    }

    AppMain::g_playerState.SaveState();
    buttons[BUTTON_RESTART]->colour = Colour(COLOUR_BLUE);
    buttons[BUTTON_MISSIONS]->colour = Colour(COLOUR_BLUE);
    buttons[BUTTON_STICKERS]->colour = Colour(COLOUR_BLUE);
    buttons[BUTTON_SHOP]->colour = Colour(COLOUR_SPECIAL);
    buttons[BUTTON_PLAY]->colour = Colour(COLOUR_BLUE);
    closeButton.widget->SetVisible(false);
    missions.SetAllSkipButtonsEnabled(false);
    Resource::FacebookSetBragSuccess(false);
    CheckFacebook();
    bragText->SetText(canPublish == true ? 0xce : 0x29d);
    InitAllDynamicText();
    dailyImage->SetPosition(FVec2(stash.bubbleBox->position.x + stash.bubbleBox->size.x + 57.0f, stash.bubbleBox->position.y + stash.bubbleBox->size.y - 44.0f));
    dailyButton->SetPosition(FVec2(stash.bubbleBox->position.x + stash.bubbleBox->size.x + 10.0f, stash.bubbleBox->position.y + stash.bubbleBox->size.y - 90.0f));
    if (!purchasing)
        GetPage(1);
    unknown1c94 = false;
}

/** The pictures of the play button. */
static const int kPlayImages[3] = {0x2c, 0x2d, 0x2e};

static inline void ShowPressed(Widget* button, Widget* pressed, MenuColour colour) {
    if (button->flags & WIDGET_ENABLED) {
        if (pressed == button)
            pressed->colour = Colour(COLOUR_PINK);
        else
            button->colour = Colour(colour);
    }
}

int Results::OnUpdate(float deltaTime) {
    if (DailyPlayTime::GetCanShowDailyPlay() == true && !GetPage(1))
        PushPage(&dailyPrize, 1, true);
    AppMain::g_ToolTipManager.Update(deltaTime);
    stash.Refresh();
    leaderboards->updateLeaderboards();
    if (leaderboards->getLeaderboardUpdating(0) == true) {
        if (updatingAngle < 0)
            updatingAngle = 360.0f;
        else
            updatingAngle -= deltaTime * 500.0f;
        updatingImage->SetVisible(true);
        updatingImage->SetRotation(updatingAngle);
    } else {
        updatingImage->SetVisible(false);
    }

    SetWidgetColour(dailyButton, (pressedWidget == dailyButton ? Colour(COLOUR_PINK) : Colour(COLOUR_BLUE)) & stash.bubbleBox->colour);
    dailyImage->colour = stash.bubbleBox->colour;
    DailyPlayTime::RefreshCurrentDailyPlayTime();
    dailyImage->SetPosition(FVec2(stash.bubbleBox->position.x + stash.bubbleBox->size.x + 57.0f, stash.bubbleBox->position.y + stash.bubbleBox->size.y - 44.0f));
    dailyButton->SetPosition(FVec2(stash.bubbleBox->position.x + stash.bubbleBox->size.x + 10.0f, stash.bubbleBox->position.y + stash.bubbleBox->size.y - 90.0f));
    lbp3Image->SetPosition(FVec2(57.0f, stash.heartImage->position.y + stash.heartImage->size.y + 50.0f));
    lbp3Button->SetPosition(FVec2(10.0f, stash.heartImage->position.y + stash.heartImage->size.y + 10.0f));
    lbp3Image->colour = stash.bubbleBox->colour;
    if (pressedWidget == lbp3Button)
        lbp3Button->colour = Colour(COLOUR_PINK) & stash.bubbleBox->colour;
    else
        lbp3Button->colour = Colour(COLOUR_BLUE) & stash.bubbleBox->colour;

    advertTimer += deltaTime;
    if (advertTimer > 1.0f) {
        advertTimer = 0;
        advertImage->SetVisible(Resource::AdvertIsReady(0));
    }
    if (advertImage->flags & WIDGET_VISIBLE) {
        advertButton->SetVisible(true);
        advertText->SetVisible(true);
        advertImage->SetPosition(FVec2(57.0f, stash.heartImage->position.y + stash.heartImage->size.y + 147.0f));
        advertButton->SetPosition(FVec2(10.0f, stash.heartImage->position.y + stash.heartImage->size.y + 107.0f));
        advertImage->colour = stash.bubbleBox->colour;
        advertText->SetPosition(FVec2(30.0f, stash.heartImage->position.y + stash.heartImage->size.y + 177.0f));
        if (pressedWidget == advertButton)
            advertButton->colour = Colour(COLOUR_PINK) & stash.bubbleBox->colour;
        else
            advertButton->colour = Colour(COLOUR_BLUE) & stash.bubbleBox->colour;
        float scale = advertText->textScale;
        if (advertTextTime >= 2.0f) {
            advertTextTime += 10.0f;
            scale = sinf((advertTextTime - 2.0f) * PI_OVER_180);
            if (scale < 0)
                scale = -scale;
            scale = scale * 0.2f + 1.0f;
            if (advertTextTime > 362.0f)
                advertTextTime = 0;
        }
        advertText->SetTextScale(scale);
        advertTextTime += deltaTime;
    } else {
        advertImage->SetVisible(false);
        advertButton->SetVisible(false);
        advertText->SetVisible(false);
    }
    /* Watching the advert gives a lucky chest. */
    if (Resource::AdvertGetReward(0) == true) {
        AppMain::g_playerState.chests[0]++;
        AppMain::g_playerState.dirty = true;
        AppMain::g_ShopArea = 3;
        AppMain::g_playerState.SaveState();
        AppMain::g_playerState.SaveState();
        AppMain::RequestScreen(AppMain::g_pFrontEnd);
    }

    /* The buttons work once all fingers have left the screen. */
    if (!(buttons[BUTTON_PLAY]->flags & WIDGET_ENABLED)) {
        if (!AppMain::TouchTestRect(FVec2(0, 0), FVec2(AppMain::GetLogicalWidth(), AppMain::GetLogicalHeight()), 0, false)) {
            for (int i = 0; i < BUTTONS; i++)
                buttons[i]->SetEnabled(true);
            if (!(AppMain::g_playerState.progress & 1 << 15))
                buttons[BUTTON_SHOP]->SetEnabled(false);
        }
    }
    frames++;
    if (frames <= 1)
        AppMain::g_pTether->Stabilise(200);
    if (Resource::FacebookGetBragSuccess() == true) {
        bragButton->SetVisible(false);
        bragText->SetVisible(false);
        bragImage->SetVisible(false);
    }

    if (mode == MODE_MISSIONS) {
        missions.stateTime = 0;
        bool tapped = false;
        if (missions.box.phase == PopAnim::DONE) {
            if (closing)
                tapped = true;
            if (!tapped) {
                missions.SetAllSkipButtonsEnabled(true);
                missions.HideSkipBtnOnFinishedMissions();
            }
        } else {
            missions.SetAllSkipButtonsEnabled(false);
        }
        int state = missions.UpdateMissionComplete(deltaTime, tapped, true);
        missions.OnUpdate(deltaTime);
        closeButton.parent = missions.background;
        closeButton.offset = FVec2(295.0f, missions.background->size.y * -0.5f + 5.0f);
        float fade = (missions.background->scale - 0.25f) * 2.0f;
        if (fade > 1.0f)
            fade = 1.0f;
        else if (fade < 0)
            fade = 0;
        u32 alpha = (int)(fade * 255.0f);
        closeButton.Update(alpha);
        closeButton.widget->SetVisible(true);
        shade->colour = alpha * 2 / 3 << 24;
        if (state == -1) {
            shade->SetVisible(false);
            mode = MODE_BUTTONS;
            AppMain::GetPoppit()->image = 4;
            AppMain::GetPoppit()->SetVisible(true);
            PlaySound(0x51);
            SetButtonsPageWidgetsVisible(true);
            missions.SetAllSkipButtonsEnabled(false);
            frames = 0;
        }
        closing = false;
        missions.CenterBackgroundX(true);
    } else {
        Widget* pressed = pressedWidget;
        ShowPressed(buttons[BUTTON_RESTART], pressed, COLOUR_BLUE);
        ShowPressed(buttons[BUTTON_MISSIONS], pressed, COLOUR_BLUE);
        ShowPressed(buttons[BUTTON_STICKERS], pressed, COLOUR_BLUE);
        ShowPressed(buttons[BUTTON_SHOP], pressed, COLOUR_SPECIAL);
        ShowPressed(buttons[BUTTON_PLAY], pressed, COLOUR_BLUE);
        playImageTime += deltaTime;
        playImage.Update();
        if (playImageTime > 0.16f) {
            playImageTime = 0;
            playImage.ticks++;
            playImage.widget->SetImage((Hud::Image)kPlayImages[(u32)playImage.ticks % 3]);
        }

        bool setComplete = AppMain::g_playerState.HasStickerSetToTake();
        badges[1].widget->SetVisible(setComplete);
        bool newSticker = !setComplete && AppMain::g_playerState.newSticker;
        badges[0].widget->SetVisible(newSticker);
        badges[2].widget->SetVisible(AppMain::g_playerState.missionsDone != 0);
        for (int i = 0; i < 3; i++) {
            badges[i].Update();
            badges[i].scale = sinf(badges[i].ticks * PI_OVER_180) * 0.1f + 1.0f;
            badges[i].ticks += 10;
            badges[i].ticks %= 360;
        }
    }

    facebookTimer += deltaTime;
    if (facebookTimer > 0.25f) {
        facebookTimer = 0;
        CheckFacebook();
        UpdateNagStats();
        CheckNagStats();
    }
    if (nag && nag->active) {
        bragButton->SetVisible(false);
        bragText->SetVisible(false);
        bragImage->SetVisible(false);
    } else if (!canPublish) {
        bragButton->SetVisible(true);
        bragText->SetVisible(true);
        bragImage->SetVisible(true);
        bragText->SetText(0x29d);
    } else if (!Resource::FacebookGetBragSuccess()) {
        bragButton->SetVisible(true);
        bragText->SetVisible(true);
        bragImage->SetVisible(true);
        bragText->SetText(0xce);
    } else {
        bragButton->SetVisible(false);
        bragText->SetVisible(false);
        bragImage->SetVisible(false);
    }
    if (bragButton->flags & WIDGET_VISIBLE) {
        float scale = bragButton->scale;
        if (bragTime >= 2.0f) {
            bragTime += 10.0f;
            scale = sinf((bragTime - 2.0f) * PI_OVER_180);
            if (scale < 0)
                scale = -scale;
            scale = (scale * 0.2f + 1.0f) * 0.8f;
            if (bragTime > 362.0f)
                bragTime = 0;
        }
        bragButton->SetScale(scale);
        bragTime += deltaTime;
        u32 alpha = bragButton->colour >> 24;
        if (mode == MODE_MISSIONS) {
            alpha = (int)alpha - 15 < 0 ? 0 : alpha - 15;
        } else {
            alpha += 15;
            if (alpha > 255)
                alpha = 255;
        }
        bragButton->SetEnabled(alpha == 255);
        u32 colour = (alpha << 24) | 0xffffff;
        bragButton->colour = colour;
        bragText->textColour = colour;
        bragImage->colour = colour;
    }
    return 0;
}

void Results::OnRelease(Widget* widget) {
    if (advertButton == widget) {
        Resource::AdvertShowAdvert(0);
    } else if (lbp3Button == widget) {
        ShowNag(NAG_LBP3, 0x255, 0x256, 2, true, 0x251, 0, 0x254);
    }
    if (mode == MODE_BUTTONS) {
        if (buttons[BUTTON_SHOP] == widget) {
            AppMain::GetPoppit()->SetVisible(false);
            PlaySound(2);
            Flush(false, 0);
            Flush(false, 1);
            AppMain::g_playerState.SaveState();
            AppMain::RequestScreen(AppMain::g_pFrontEnd);
            return;
        } else if (buttons[BUTTON_PLAY] == widget) {
            widget->colour = Colour(COLOUR_BLUE);
            if (AppMain::IsGameScreen())
                AppMain::g_pGame->introScreenPage.runAgainMode = true;
            AppMain::GetPoppit()->SetVisible(false);
            PlaySound(2);
            Flush(false, 0);
            Flush(false, 1);
            AppMain::RequestScreen(AppMain::g_pGame);
            return;
        } else if (buttons[BUTTON_STICKERS] == widget) {
            AppMain::GetPoppit()->SetVisible(false);
            Flush(false, 0);
            Flush(false, 1);
            AppMain::RequestScreen(AppMain::g_pStickerBook);
            return;
        } else if (buttons[BUTTON_MISSIONS] == widget) {
            ShowMissions();
            return;
        } else if (buttons[BUTTON_RESTART] == widget) {
            AppMain::GetPoppit()->SetVisible(false);
            PlaySound(2);
            Flush(false, 0);
            Flush(false, 1);
            AppMain::RequestScreen(AppMain::g_pGame);
            return;
        } else if (bragButton == widget) {
            if (Resource::IsInternetAvailable() == true) {
                if (Resource::FacebookHasPublishPermissions() == true) {
                    AppMain::FormatKNumberString(AppMain::g_playerState.runStats[24], scoreString);
                    Resource::FacebookBrag(scoreString);
                } else {
                    Resource::FacebookLogin(true);
                }
            } else {
                Resource::ShowSystemNoInternet();
            }
        }
    } else if (mode == MODE_MISSIONS) {
        if (!missions.OnRelease(widget) && closeButton.widget == widget) {
            stash.SetTransition(TRANSITION_FROM_TOP);
            missions.SetAllSkipButtonsEnabled(false);
            closing = true;
            AppMain::g_playerState.missionsDone = 0;
        }
    }
    if (dailyButton == widget)
        PushPage(&dailyInfo, 1, false);
}

void Results::InitAllDynamicText() {
    SetAllDirty();
    UpdateBounds();
    buttons[BUTTON_SHOP]->FitText(230.0f);
}

void Results::ShowMissions() {
    AppMain::GetPoppit()->SetVisible(false);
    PlaySound(2);
    missions.SetAllSkipButtonsEnabled(true);
    missions.box.scale = 0.05f;
    missions.OnBeginEnter(0);
    missions.SetShowJustMissions();
    missions.OnUpdate(1.0f / 60.0f);
    shade->SetVisible(true);
    shade->colour = 0;
    PlaySound(2);
    SetButtonsPageWidgetsVisible(false);
    mode = MODE_MISSIONS;
    for (int i = 0; i < 3; i++)
        badges[i].widget->SetVisible(false);
    missions.HideSkipBtnOnFinishedMissions();
    stash.SetTransition(0);
}

void Results::SetButtonsPageWidgetsVisible(bool visible) {
    for (int i = 0; i < BUTTONS; i++)
        buttons[i]->SetVisible(visible);
    for (int i = 0; i < 3; i++) {
        buttonImages[i]->SetVisible(visible);
        buttonTexts[i]->SetVisible(visible);
    }
    buttonImages[3]->SetVisible(visible);
    buttonImages[4]->SetVisible(visible);
    buttonShadow->SetVisible(visible);
    playImage.widget->SetVisible(visible);
}

/** The upgrades that are announced: magnet, jetpack, glider, probably. */
static const int kNagUpgrades[3] = {1, 3, 0};

/** Counts the runs since things could have been bought or taken. */
void Results::UpdateNagStats() {
    if (AppMain::g_playerState.HasStickerSetToTake()) {
        AppMain::g_playerState.stats[87]++;
        AppMain::g_playerState.dirty = true;
    }
    canBuyCostume = false;
    canBuyUpgrade = false;
    bool allOwned = true;
    for (u32 costume = 1; costume < 9; costume++) {
        if (!(AppMain::g_playerState.costumeOwned[costume] & 7)) {
            allOwned = false;
            const int* price = AppMain::g_pGame->commerce.costumePrice[costume];
            if (AppMain::g_playerState.bubbles >= (u32)(price[0] + price[1] + price[2])) {
                canBuyCostume = true;
                break;
            }
        }
    }
    for (u32 i = 0; i < 3; i++) {
        int level = AppMain::g_playerState.upgradeLevel[kNagUpgrades[i]];
        if (level != 5 && AppMain::g_playerState.bubbles >= (u32)AppMain::g_pGame->commerce.upgradePrice[level]) {
            canBuyUpgrade = true;
            break;
        }
    }
    if (canBuyCostume || canBuyUpgrade) {
        AppMain::g_playerState.stats[83]++;
        AppMain::g_playerState.dirty = true;
    }
    if (AppMain::g_playerState.costumeWorn[0] != AppMain::g_playerState.stats[82] || allOwned) {
        AppMain::g_playerState.stats[82] = AppMain::g_playerState.costumeWorn[0];
        AppMain::g_playerState.stats[80] = 0;
        AppMain::g_playerState.dirty = true;
    } else {
        AppMain::g_playerState.stats[80]++;
        AppMain::g_playerState.dirty = true;
    }
}

/** Announcements that come once, for something that just happened. */
void Results::CheckNagStats() {
    if (GetPage(1))
        return;
    PlayerState& state = AppMain::g_playerState;
    if ((int)state.progress < 0) {
        /* The highest mission level was finished: another chest instead of a higher multiplier. */
        state.chests[1]++;
        state.progress ^= 1 << 31;
        state.dirty = true;
        reward.reward = RewardPage::REWARD_7;
        reward.amount = 1;
        PushPage(&reward, 1, true);
        PlaySound(0x57);
        state.SaveState();
    } else {
        u32 total3 = (AppMain::g_pGame->commerce.costumePrice[3][0] + AppMain::g_pGame->commerce.costumePrice[3][1] + AppMain::g_pGame->commerce.costumePrice[3][2]);
        u32 total1 = (AppMain::g_pGame->commerce.costumePrice[1][0] + AppMain::g_pGame->commerce.costumePrice[1][1] + AppMain::g_pGame->commerce.costumePrice[1][2]);
        u32 total8 = (AppMain::g_pGame->commerce.costumePrice[8][0] + AppMain::g_pGame->commerce.costumePrice[8][1] + AppMain::g_pGame->commerce.costumePrice[8][2]);
        if (!(state.progress & 1 << 28) && AppMain::g_bPerformanceWarningTripped) {
            ShowNag(NAG_OPTIONS, 0x1e5, -1, 1, true, 0xd4, 0, 0x1e8);
            state.progress |= 1 << 28;
            state.dirty = true;
            state.SaveState();
        } else if (state.playerLevel && !(state.progress & 1 << 19)) {
            state.progress |= 1 << 19;
            state.dirty = true;
            state.SaveState();
            if (!AppMain::g_pNagPage->active && !GetPage(1)) {
                AppMain::g_pNagPage->Setup(31, 0x63, 0x64, 0, false, -1, (Hud::Image)0, 0x116, (Hud::Image)0, 0);
                PlaySound(0xc);
                PushPage(AppMain::g_pNagPage, 1, true);
            }
            HideBrag();
        } else if (!(state.progress & 1 << 26)) {
            ShowNag(NAG_MORE_BUBBLES, 0x23, 0x24, 0, false, -1, 0, 0x22);
            state.progress |= 1 << 26;
            state.dirty = true;
            state.SaveState();
        } else {
            u32 low3 = (u32)(total3 * 0.6f), high3 = (u32)(total3 * 0.9f);
            u32 low1 = (u32)(total1 * 0.6f), high1 = (u32)(total1 * 0.9f);
            u32 low8 = (u32)(total8 * 0.6f), high8 = (u32)(total8 * 0.9f);
            if (state.stats[98] > 0 && !(state.progress & PROGRESS_GROUP_STARTED)) {
                ShowNag(NAG_STICKER_GROUP_STARTED, 0x20, 0x1f, 1, true, 0x3d, 0, 0x5e);
                state.progress |= PROGRESS_GROUP_STARTED;
                state.dirty = true;
                state.SaveState();
            } else if (state.HasAnySpecialStickerSet() && !(state.progress & PROGRESS_GROUP_COMPLETED)) {
                ShowNag(NAG_STICKER_GROUP_COMPLETED, 0x1f4, 0x1f5, 1, true, 0x3d, 0, 0x1f3);
                state.progress |= PROGRESS_GROUP_COMPLETED;
                state.dirty = true;
                AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)5, GameConfig::GetAnalyticsReportCode());
                AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)3, "Shoppit");
                AppMain::g_analytics.SendEvent((AnalyticsTracker)1, "Voucher", "Awarded", "Voucher 0", 1);
                state.SaveState();
            } else if (state.bubbles > low3 && state.bubbles < high3 && !(state.purchases & 1 << 9)) {
                /* Nearly enough bubbles for a costume: tell about the pack for real money. */
                ShowNag(NAG_PACK_FOOTBALLER, 0x291, 0x292, 1, true, 0x28f, 0, 0x290);
                state.purchases |= 1 << 9;
                state.dirty = true;
            } else if (state.bubbles > low1 && state.bubbles < high1 && !(state.purchases & 1 << 15)) {
                ShowNag(NAG_PACK_HORSE_RIDER, 0x294, 0x295, 1, true, 0x28f, 0, 0x293);
                state.purchases |= 1 << 15;
                state.dirty = true;
            } else if (state.bubbles > low8 && state.bubbles < high8 && !(state.purchases & 1 << 16)) {
                ShowNag(NAG_PACK_CROC, 0x294, 0x295, 1, true, 0x28f, 0, 0x293);
                state.purchases |= 1 << 16;
                state.dirty = true;
            } else if (!(state.purchases & 1 << 6) && state.season == 1) {
                state.purchases |= 1 << 6;
                state.dirty = true;
                ShowNag(NAG_WHATS_NEW, 0x2d1, 0x2a8, 0, false, 0x263, 0, 0x2a7);
                state.dirty = true;
                state.SaveState();
            } else if (!canPublish && Resource::FacebookHasConnection() == true && !(state.progress & 1 << 16)) {
                ShowNag(NAG_FACEBOOK_SHARE, 0x56, -1, 1, true, 0xd5, 0, 0x33);
                state.progress |= 1 << 16;
                state.dirty = true;
                state.SaveState();
            } else if (canPublish && !(state.purchases & 1 << 5)) {
                state.purchases |= 1 << 5;
                state.chests[1] += 3;
                state.dirty = true;
                ShowNag(NAG_44, 0x299, 0x29a, 1, true, 0x20e, 0, 0x298);
                state.dirty = true;
                state.SaveState();
            } else if (!(state.purchases & 1 << 11) && leaderboards->getBeatCharacter(0, 0) == true) {
                state.purchases |= 7 << 11;
                state.dirty = true;
                ShowNag(NAG_BEATEN_ODDSOCK, 0x278, 0x279, 1, true, 0x28f, 0, 0x277);
                state.dirty = true;
                state.SaveState();
            } else if (leaderboards->getScoreToBeatCharacter(0, 0) - 15000 < state.bestStats[24].i &&
                       leaderboards->getScoreToBeatCharacter(0, 0) > state.bestStats[24].i && !(state.purchases & 1 << 13)) {
                state.purchases |= 3 << 12;
                state.dirty = true;
                ShowNag(NAG_BEAT_ODDSOCK, 0x275, 0x276, 0, true, -1, 0, 0x274);
                state.dirty = true;
                state.SaveState();
            } else if (!leaderboards->getBeatCharacter(0, 0) && !(state.purchases & 1 << 12) && state.bestStats[24].i > 1000) {
                state.purchases |= 1 << 12;
                state.dirty = true;
                ShowNag(NAG_BEAT_ODDSOCK, 0x275, 0x276, 0, true, -1, 0, 0x274);
                state.dirty = true;
                state.SaveState();
            }
        }
    }
    nag = AppMain::g_pNagPage;
    if (!nagsChecked && nag) {
        nagPurchased = false;
        nagsChecked = true;
    }
}

static inline void SetCounter(int counter, int value) {
    AppMain::g_playerState.stats[counter] = value;
    AppMain::g_playerState.dirty = true;
}

/** How often something has to happen until it is announced again: 10, then 25, then 50 times. */
static inline void RaiseLimit(int counter) {
    if (AppMain::g_playerState.stats[counter] == 10)
        SetCounter(counter, 25);
    else if (AppMain::g_playerState.stats[counter] == 25)
        SetCounter(counter, 50);
    else
        SetCounter(counter, 10);
}

/** Announcements that come back after a number of runs. */
void Results::CheckNagStatsShowOnce() {
    if (GetPage(1))
        return;
    PlayerState& state = AppMain::g_playerState;
    if (state.stats[69] == 20) {
        ShowNag(28, 0x5c, -1, 0, false, -1, 0, 0x5b);
        HideBrag();
    } else if (state.stats[43] == 1 && state.runStats[43] == 1 && Resource::IsInternetAvailable() == true && !state.OwnsDoubleBubble()) {
        if (Resource::IapFindProduct(AppMain::kProductDoubleBubbleString) != -1) {
            ShowNag(NAG_DOUBLE_BUBBLE, 0x45, -1, 1, true, 0x166, 0xa3, 0x44);
            HideBrag();
        }
    } else if (state.stats[83] >= state.stats[84]) {
        RaiseLimit(84);
        SetCounter(83, 0);
        ShowNag(NAG_5, 0x2a, -1, 1, true, 0xa5, 0, 0x29);
        HideBrag();
        if (canBuyCostume)
            AppMain::g_pNagPage->openCostumes = true;
        else if (canBuyUpgrade)
            AppMain::g_pNagPage->openUpgrades = true;
    } else if (state.stats[73] >= state.stats[74]) {
        RaiseLimit(74);
        SetCounter(73, 0);
        ShowNag(NAG_MISSION_1, 0x37, -1, 0, false, -1, 0, 0x36);
        HideBrag();
    } else if (state.stats[75] >= state.stats[76]) {
        RaiseLimit(76);
        SetCounter(75, 0);
        ShowNag(NAG_MISSION_2, 0x37, -1, 0, false, -1, 0, 0x36);
        HideBrag();
    } else if (state.stats[77] >= state.stats[78]) {
        RaiseLimit(78);
        SetCounter(77, 0);
        ShowNag(NAG_MISSION_3, 0x37, -1, 0, false, -1, 0, 0x36);
        HideBrag();
    } else if (state.stats[85] >= state.stats[86]) {
        if (state.stats[86] == 20)
            SetCounter(86, 50);
        else if (state.stats[86] == 50)
            SetCounter(86, 100);
        else
            SetCounter(86, 20);
        SetCounter(85, 0);
        ShowNag(NAG_UPGRADES, 0x3b, -1, 1, true, 0xa5, 0x76, 0xb9);
        HideBrag();
    } else if (state.stats[79] >= 25 && Resource::IsInternetAvailable() == true && !state.OwnsDoubleBubble()) {
        if (Resource::IapFindProduct(AppMain::kProductDoubleBubbleString) != -1) {
            SetCounter(79, 0);
            ShowNag(NAG_DOUBLE_BUBBLE, 0x45, -1, 1, true, 0x166, 0xa3, 0x44);
            HideBrag();
        }
    } else if (state.stats[87] >= 4) {
        SetCounter(87, 0);
        if (!AppMain::g_pNagPage->active && !GetPage(1)) {
            AppMain::g_pNagPage->Setup(NAG_STICKERS, 0x3e, -1, 1, true, 0x3d, (Hud::Image)0x66, 0x3c, (Hud::Image)0, 0);
            PlaySound(0xc);
            PushPage(AppMain::g_pNagPage, 1, true);
        }
        HideBrag();
    } else if (state.stats[51] > 0 && !(state.purchases & 1 << 7) && !state.freebieCollected) {
        ShowNag(NAG_FREE_BOOSTS, 0x28e, -1, 1, true, 0x28f, 0, 0x28d);
        state.purchases |= 1 << 7;
        HideBrag();
    } else if (state.stats[47] > 0 && !(state.purchases & 1 << 8)) {
        ShowNag(NAG_AUTO_SHIELD, 0x28b, 0x28c, 1, true, 0xa5, 0, 0x28a);
        state.purchases |= 1 << 8;
        state.dirty = true;
        HideBrag();
    } else if ((state.stats[69] & 3) == 0 && !canPublish && state.stats[69] >= 2) {
        ShowNag(NAG_FACEBOOK_REWARDS, 0x271, 0x272, 1, true, 0xd5, 0, 0x270);
        HideBrag();
    }
    nag = AppMain::g_pNagPage;
    if (!nagsChecked && nag) {
        nagPurchased = false;
        nagsChecked = true;
        state.SaveState();
    }
}

/** Reports the run to Google Analytics. */
void Results::SendAnalytics() {
    PlayerState& state = AppMain::g_playerState;
    Analytics& analytics = AppMain::g_analytics;
    const AnalyticsTracker TRACKER = (AnalyticsTracker)0;
    char text[128];
    sprintf(text, "%d", 1);
    if (state.runStats[41] + state.runStats[42] > 0)
        analytics.SendCustomDimension(TRACKER, (AnalyticsDimensions)1, "Yes");
    else
        analytics.SendCustomDimension(TRACKER, (AnalyticsDimensions)1, "No");
    sprintf(text, "%d", state.runStats[58]);
    analytics.SendCustomDimension(TRACKER, (AnalyticsDimensions)2, text);
    analytics.SendCustomDimension(TRACKER, (AnalyticsDimensions)3, AppMain::GetCurrentThemeString());
    if (AppMain::GetIsTutorialRun()) {
        /* Seconds that each part of the tutorial took. */
        analytics.SendCustomDimension(TRACKER, (AnalyticsDimensions)4, "Yes");
        analytics.SendCustomMetric(TRACKER, (AnalyticsMetrics)2, (int)state.TotalStatFloat(18));
        analytics.SendCustomMetric(TRACKER, (AnalyticsMetrics)3, (int)state.TotalStatFloat(19));
        analytics.SendCustomMetric(TRACKER, (AnalyticsMetrics)5, (int)state.TotalStatFloat(20));
        analytics.SendCustomMetric(TRACKER, (AnalyticsMetrics)6, (int)state.TotalStatFloat(21));
        analytics.SendCustomMetric(TRACKER, (AnalyticsMetrics)4, (int)state.TotalStatFloat(22));
    } else {
        analytics.SendCustomDimension(TRACKER, (AnalyticsDimensions)4, "No");
        analytics.SendCustomMetric(TRACKER, (AnalyticsMetrics)2, 0);
        analytics.SendCustomMetric(TRACKER, (AnalyticsMetrics)3, 0);
        analytics.SendCustomMetric(TRACKER, (AnalyticsMetrics)4, 0);
        analytics.SendCustomMetric(TRACKER, (AnalyticsMetrics)5, 0);
        analytics.SendCustomMetric(TRACKER, (AnalyticsMetrics)6, 0);
    }
    analytics.SendCustomDimension(TRACKER, (AnalyticsDimensions)9, GetLoc(GetCostumeName((Costume)state.costumeWorn[0]), GetDefaultLocale()));
    analytics.SendCustomMetric(TRACKER, (AnalyticsMetrics)1, (int)state.RunStatFloat(0));
    if (Resource::FacebookHasPublishPermissions() == true)
        analytics.SendCustomDimension(TRACKER, (AnalyticsDimensions)10, "Yes");
    else
        analytics.SendCustomDimension(TRACKER, (AnalyticsDimensions)10, "No");
    sprintf(text, "%d", state.runStats[70]);
    analytics.SendCustomDimension(TRACKER, (AnalyticsDimensions)12, text);
    sprintf(text, "%d", state.stats[0]);
    analytics.SendCustomDimension(TRACKER, (AnalyticsDimensions)13, text);
    if (state.progress & 1 << 24)
        analytics.SendCustomDimension(TRACKER, (AnalyticsDimensions)14, "Spender");
    else
        analytics.SendCustomDimension(TRACKER, (AnalyticsDimensions)14, "Non-spender");
    sprintf(text, "%u", state.playerLevel + 1);
    analytics.SendCustomDimension(TRACKER, (AnalyticsDimensions)16, text);
    analytics.SendCustomDimension(TRACKER, (AnalyticsDimensions)20, GameConfig::GetAnalyticsReportCode());
    sprintf(text, "%d", state.multiplier + state.multiplierBonus + AppMain::GetCostumeMultiplier());
    analytics.SendCustomDimension(TRACKER, (AnalyticsDimensions)11, text);
    analytics.SendEvent(TRACKER, "Round", "Completed", "Score", state.runStats[24]);
}

}
