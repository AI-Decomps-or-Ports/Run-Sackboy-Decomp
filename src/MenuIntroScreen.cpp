#include "MenuIntroScreen.h"
#include "AppMainInline.h"
#include "DailyPlayTime.h"
#include "Player.h"
#include "PrimitiveBuffer.h"
#include "Tether.h"
#include <stdio.h>
#include <time.h>

void AudioBeginMusic(const char* path, bool loop);

namespace Resource {
void FacebookRequestPublishPermissions();
}

namespace Menu {

EMIT static IntroScreen* CreateIntroScreen() { return new IntroScreen; }

/** Places everything on the panel on the right. */
void IntroScreen::SetupProgressBox() {
    typedef PlayerProgress::Row Row;
    float centreY = AppMain::GetLogicalHeight() * 0.5f;
    float width = AppMain::GetLogicalWidth();
    FVec2 pos(width - 372.0f, centreY - 170.0f);
    FVec2 backSize(302.0f, 40.0f);
    FVec2 starBackSize(41.0f, 40.0f);
    Widget* w = AddText(FVec2(width - 197.0f, centreY - 167.5f), 1.0f, 0xae, TRANSITION_FADE);
    w->SetFont(10);
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetScale(0.8f);
    progress.titleText = w;
    w = AddImage((Hud::Image)0x192, FVec2(pos.x + 0.0f + 341.7f, pos.y + 1.0f + 0.0f), -1, TRANSITION_FADE);
    w->SetScale(0.35f);
    w->SetVisible(false);
    progress.updatingImage = w;
    pos.y += 21.0f;
    w = AddImage((Hud::Image)0x1a, pos, -1, TRANSITION_FADE);
    w->SetPosition(FVec2(pos.x + 175.1f, pos.y + 0.0f));
    progress.topLine = w;
    pos.y += 11.0f;
    progress.loggingIn = false;
    w = AddBox(pos, FVec2(348.0f, 170.0f), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x5);
    w->colour = 0xff693d25;
    progress.listBox = w;
    for (int i = 0; i < PlayerProgress::MAX_ENTRIES; i++) {
        progress.nameScroll[i] = 0;
        progress.scoreScroll[i] = 0;
        progress.nameReturns[i] = true;
        progress.scoreReturns[i] = false;
    }
    pos.y += 55.0f;
    pos.y += 130.0f;
    FVec2 touchSize = backSize;
    touchSize.x = starBackSize.x + 308.0f;

    Row* row = &progress.facebook;
    w = AddImage((Hud::Image)0x191, FVec2(pos.x + 20.0f + 0.0f, pos.y + 16.0f + 1.0f), -1, TRANSITION_FADE);
    w->SetScale(0.6f);
    row->image = w;
    w = AddText(FVec2(pos.x + 42.5f + 4.0f, pos.y + 0.0f + 17.0f), 1.0f, 0x287, TRANSITION_FADE);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_CENTRE_Y);
    row->text = w;
    row->countText = AddText(FVec2(pos.x + (256.7f + 27.2f), pos.y + 0.0f), 1.0f, "", TRANSITION_FADE);
    w = AddImage((Hud::Image)0x38, FVec2(pos.x + 256.7f + 20.0f + 0.0f, pos.y + 0.0f + 16.0f + 1.0f), -1, TRANSITION_FADE);
    w->SetScale(progress.imageScale);
    row->bonusImage = w;
    w = AddImage((Hud::Image)0x1d, FVec2(pos.x + 330.0f, pos.y + 15.0f), -1, TRANSITION_FADE);
    row->starImages[0] = w;
    w = AddImage((Hud::Image)0x1e, FVec2(pos.x + 330.0f, pos.y + 15.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    row->starImages[1] = w;
    w = AddImage((Hud::Image)0x1f, FVec2(pos.x + 330.0f, pos.y + 15.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    row->starImages[2] = w;
    row->totalText = AddText(FVec2(pos.x + (256.7f + 27.2f), pos.y + 0.0f), 1.0f, "", TRANSITION_FADE);
    w = AddBox(FVec2(pos.x - 2.0f, pos.y - 3.0f), touchSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x5);
    w->colour = 0;
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->borderSize = 10.0f;
    row->touchBox = w;
    w = AddBox(FVec2(pos.x - 2.0f, pos.y - 3.0f), backSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x5);
    w->colour = Colour(COLOUR_ROW);
    w->borderSize = 10.0f;
    row->back = w;
    w = AddBox(FVec2(pos.x + 308.0f, pos.y - 3.0f), starBackSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x5);
    w->colour = Colour(COLOUR_ROW_STAR);
    w->borderSize = 10.0f;
    row->starBack = w;
    pos.y += 49.0f;
    w = AddImage((Hud::Image)0x1a, pos, -1, TRANSITION_FADE);
    w->SetPosition(FVec2(pos.x + 175.1f, pos.y + 0.0f));
    progress.bottomLine = w;

    pos.y += 15.0f;
    row = &progress.rows[PlayerProgress::ROW_COSTUMES];
    w = AddImage((Hud::Image)0x171, FVec2(pos.x + 20.0f + 0.0f, pos.y + 16.0f - 3.0f), -1, TRANSITION_FADE);
    w->SetScale(progress.imageScale);
    row->image = w;
    w = AddText(FVec2(pos.x + 42.5f + 4.0f, pos.y + 0.0f + 17.0f), 1.0f, 0xb2, TRANSITION_FADE);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_CENTRE_Y);
    row->text = w;
    w = AddText(FVec2(0, 0), 1.0f, "0", TRANSITION_FADE);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
    w->SetScale(0.9f);
    row->countText = w;
    w = AddImage((Hud::Image)0x1, FVec2(pos.x + 256.7f + 20.0f, pos.y + 0.0f + 16.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    row->bonusImage = w;
    sprintf(progress.totalStrings[PlayerProgress::ROW_COSTUMES], "/%u", 10);
    w = AddImage((Hud::Image)0x1d, FVec2(pos.x + 330.0f, pos.y + 15.0f), -1, TRANSITION_FADE);
    row->starImages[0] = w;
    w = AddImage((Hud::Image)0x1e, FVec2(pos.x + 330.0f, pos.y + 15.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    row->starImages[1] = w;
    w = AddImage((Hud::Image)0x1f, FVec2(pos.x + 330.0f, pos.y + 15.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    row->starImages[2] = w;
    w = AddText(FVec2(pos.x + 289.0f, pos.y + 0.0f), 1.0f, progress.totalStrings[PlayerProgress::ROW_COSTUMES], TRANSITION_FADE);
    w->SetText(progress.totalStrings[PlayerProgress::ROW_COSTUMES]);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
    w->SetScale(0.9f);
    row->totalText = w;
    w = AddBox(FVec2(pos.x - 2.0f, pos.y - 3.0f), touchSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x5);
    w->colour = 0;
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->borderSize = 10.0f;
    row->touchBox = w;
    w = AddBox(FVec2(pos.x - 2.0f, pos.y - 3.0f), backSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x5);
    w->colour = Colour(COLOUR_ROW);
    w->borderSize = 10.0f;
    row->back = w;
    w = AddBox(FVec2(pos.x + 308.0f, pos.y - 3.0f), starBackSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x5);
    w->colour = Colour(COLOUR_ROW_STAR);
    w->borderSize = 10.0f;
    row->starBack = w;

    pos.y += 50.0f;
    row = &progress.rows[PlayerProgress::ROW_STICKERS];
    w = AddImage((Hud::Image)0x66, FVec2(pos.x + 20.0f, pos.y + 16.0f), -1, TRANSITION_FADE);
    w->SetScale(0.4f);
    row->image = w;
    w = AddText(FVec2(pos.x + 42.5f + 4.0f, pos.y + 0.0f + 17.0f), 1.0f, 0xa6, TRANSITION_FADE);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_CENTRE_Y);
    row->text = w;
    w = AddText(FVec2(0, 0), 1.0f, "0", TRANSITION_FADE);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
    w->SetScale(0.9f);
    row->countText = w;
    w = AddImage((Hud::Image)0x1, FVec2(pos.x + 256.7f + 20.0f, pos.y + 0.0f + 16.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    row->bonusImage = w;
    sprintf(progress.totalStrings[PlayerProgress::ROW_STICKERS], "/%i", 80);
    w = AddText(FVec2(pos.x + 289.0f, pos.y + 0.0f), 1.0f, progress.totalStrings[PlayerProgress::ROW_STICKERS], TRANSITION_FADE);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
    w->SetScale(0.9f);
    row->totalText = w;
    w = AddImage((Hud::Image)0x1d, FVec2(pos.x + 330.0f, pos.y + 15.0f), -1, TRANSITION_FADE);
    row->starImages[0] = w;
    w = AddImage((Hud::Image)0x1e, FVec2(pos.x + 330.0f, pos.y + 15.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    row->starImages[1] = w;
    w = AddImage((Hud::Image)0x1f, FVec2(pos.x + 330.0f, pos.y + 15.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    row->starImages[2] = w;
    w = AddBox(FVec2(pos.x - 2.0f, pos.y - 3.0f), touchSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x5);
    w->colour = 0;
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->borderSize = 10.0f;
    row->touchBox = w;
    w = AddBox(FVec2(pos.x - 2.0f, pos.y - 3.0f), backSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x5);
    w->colour = Colour(COLOUR_ROW);
    w->borderSize = 10.0f;
    row->back = w;
    w = AddBox(FVec2(pos.x + 308.0f, pos.y - 3.0f), starBackSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x5);
    w->colour = Colour(COLOUR_ROW_STAR);
    w->borderSize = 10.0f;
    row->starBack = w;

    pos.y += 50.0f;
    row = &progress.rows[PlayerProgress::ROW_UPGRADES];
    w = AddImage((Hud::Image)0x76, FVec2(pos.x + 20.0f, pos.y + 16.0f), -1, TRANSITION_FADE);
    w->SetScale(progress.imageScale);
    row->image = w;
    w = AddText(FVec2(pos.x + 42.5f + 4.0f, pos.y + 0.0f + 17.0f), 1.0f, 0xb9, TRANSITION_FADE);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_CENTRE_Y);
    row->text = w;
    w = AddText(FVec2(0, 0), 1.0f, "0", TRANSITION_FADE);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
    w->SetScale(0.9f);
    row->countText = w;
    w = AddImage((Hud::Image)0x1, FVec2(pos.x + 256.7f + 20.0f, pos.y + 0.0f + 16.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    row->bonusImage = w;
    sprintf(progress.totalStrings[PlayerProgress::ROW_UPGRADES], "/%i", 15);
    w = AddText(FVec2(pos.x + 289.0f, pos.y + 0.0f), 1.0f, progress.totalStrings[PlayerProgress::ROW_UPGRADES], TRANSITION_FADE);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
    w->SetScale(0.9f);
    row->totalText = w;
    w = AddImage((Hud::Image)0x1d, FVec2(pos.x + 330.0f, pos.y + 15.0f), -1, TRANSITION_FADE);
    row->starImages[0] = w;
    w = AddImage((Hud::Image)0x1e, FVec2(pos.x + 330.0f, pos.y + 15.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    row->starImages[1] = w;
    w = AddImage((Hud::Image)0x1f, FVec2(pos.x + 330.0f, pos.y + 15.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    row->starImages[2] = w;
    w = AddBox(FVec2(pos.x - 2.0f, pos.y - 3.0f), touchSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x5);
    w->colour = 0;
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->borderSize = 10.0f;
    row->touchBox = w;
    w = AddBox(FVec2(pos.x - 2.0f, pos.y - 3.0f), backSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x5);
    w->colour = Colour(COLOUR_ROW);
    w->borderSize = 10.0f;
    row->back = w;
    w = AddBox(FVec2(pos.x + 308.0f, pos.y - 3.0f), starBackSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x5);
    w->colour = Colour(COLOUR_ROW_STAR);
    w->borderSize = 10.0f;
    row->starBack = w;

    pos.y += 50.0f;
    row = &progress.rows[PlayerProgress::ROW_LEVEL];
    w = AddImage((Hud::Image)0xc8, FVec2(pos.x + 20.0f, pos.y + 16.0f), -1, TRANSITION_FADE);
    w->SetScale(progress.starScale);
    row->image = w;
    w = AddText(FVec2(pos.x + 42.5f + 4.0f, pos.y + 0.0f + 17.0f), 1.0f, 0x13e, TRANSITION_FADE);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_CENTRE_Y);
    row->text = w;
    w = AddText(FVec2(0, 0), 1.0f, "1", TRANSITION_FADE);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
    w->SetScale(0.9f);
    row->countText = w;
    w = AddImage((Hud::Image)0x1, FVec2(pos.x + 256.7f + 20.0f, pos.y + 0.0f + 16.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    row->bonusImage = w;
    sprintf(progress.totalStrings[PlayerProgress::ROW_LEVEL], "/%i", 40);
    w = AddImage((Hud::Image)0x1d, FVec2(pos.x + 330.0f, pos.y + 15.0f), -1, TRANSITION_FADE);
    row->starImages[0] = w;
    w = AddImage((Hud::Image)0x1e, FVec2(pos.x + 330.0f, pos.y + 15.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    row->starImages[1] = w;
    w = AddImage((Hud::Image)0x1f, FVec2(pos.x + 330.0f, pos.y + 15.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    row->starImages[2] = w;
    w = AddText(FVec2(pos.x + 289.0f, pos.y + 0.0f), 1.0f, progress.totalStrings[PlayerProgress::ROW_LEVEL], TRANSITION_FADE);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
    w->SetScale(0.9f);
    row->totalText = w;
    w = AddBox(FVec2(pos.x - 2.0f, pos.y - 3.0f), touchSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x5);
    w->colour = 0;
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->borderSize = 10.0f;
    row->touchBox = w;
    w = AddBox(FVec2(pos.x - 2.0f, pos.y - 3.0f), backSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x5);
    w->colour = Colour(COLOUR_ROW);
    w->borderSize = 10.0f;
    row->back = w;
    w = AddBox(FVec2(pos.x + 308.0f, pos.y - 3.0f), starBackSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x5);
    w->colour = Colour(COLOUR_ROW_STAR);
    w->borderSize = 10.0f;
    row->starBack = w;

    w = AddBox(FVec2(width - 383.0f, centreY - 185.0f), FVec2(371.0f, 493.0f), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0xc);
    progress.background = w;

    /* "3" ends where "/10" begins. */
    for (int i = 0; i < PlayerProgress::ROWS; i++) {
        Row& row = progress.rows[i];
        row.countText->SetPosition(FVec2(row.totalText->position.x + (8.0f - row.totalText->textSize.x * 1.1f), row.totalText->position.y + 17.0f));
    }
    for (int i = 0; i < PlayerProgress::ROWS; i++)
        progress.rows[i].totalText->SetY(progress.rows[i].countText->position.y);
}

void IntroScreen::OnBeginEnter() {
    AppMain::g_bBackCanQuit = true;
    float height = AppMain::GetLogicalHeight();
    float width = AppMain::GetLogicalWidth();
    float centreX = width * 0.5f;
    progress.dragging = false;
    missionsOnly = true;
    missions.SetVisible(false);
    missions.SetAllSkipButtonsEnabled(false);
    missions.SetMissionCompleteState(MissionWidgets::STATE_HIDDEN);
    progress.leaderboards->postLeaderboardScore(0, AppMain::g_playerState.bestStats[STAT_SCORE].i);
    advertButton->SetVisible(false);
    advertText->SetVisible(false);
    advertImage->SetVisible(false);
    advertTextTime = 0;
    DailyPlayTime::RefreshCurrentDailyPlayTime();
    Resource::SetupLocalNotification(Resource::NOTIFICATION_DAILY_PRIZE, 0, -1, false, "", -1);
    if (DailyPlayTime::GetTimeToGo() > 100) {
        int seconds = DailyPlayTime::GetTimeToGo();
        Resource::SetupLocalNotification(Resource::NOTIFICATION_DAILY_PRIZE, seconds, -1, true, GetLoc(0x24f, Resource::GetLocale()), -1);
    }
    SetCounter(93, AppMain::g_playerState.stats[93] + 1);
    AppMain::g_playerState.SaveState();
    stash.OnBeginEnter();
    hasLevel = AppMain::g_playerState.playerLevel != 0;
    menuKnown = (AppMain::g_playerState.progress & 1 << 15) != 0;
    stash.SetVisible(menuKnown && !AppMain::g_pGame->creditsActive);
    AppMain::SetPostRaceScreenActive(false);
    if (HasProgress()) {
        float x = centreX + centreX / -2.5f;
        startText->SetPosition(FVec2(x, height + 60.0f));
        UpdateProgressStats();
    } else {
        startText->SetPosition(FVec2(centreX, height + 60.0f));
        progress.SetVisible(false);
    }
    logo->SetVisible(!runAgainMode);
    if (runAgainMode) {
        runAgainMode = false;
        Flush(false, 0);
        Flush(false, 1);
        AppMain::SetIntroScreenActive(false);
        AppMain::SetGameStart(true);
        return;
    }

    if (AppMain::g_playerState.season == 1)
        AudioBeginMusic("homexmas", true);
    else
        AudioBeginMusic("home", true);
    logo->SetRotation(sinf(logoTime * 3.0f) + 0.0f);
    state = STATE_BUTTONS;
    SetState(STATE_START);
    touched = true;
    panelTouched = false;
    wasTouched = true;
    if (HasProgress())
        logoX = centreX + centreX / -3.0f;
    else
        logoX = centreX;
    logoScale = 0.9f;
    CheckFacebook(Resource::FacebookHasConnection());
    progress.UpdateFacebookRow(progress.canPublish == true);
    progress.facebookTimer = 0;
    if (missions.skipRequested) {
        SetState(STATE_MISSIONS);
        if (purchase.succeeded)
            missions.confirm.kind = 0;
        if (purchase.cancelled || purchase.finished) {
            purchase.finished = false;
            purchase.cancelled = false;
            purchase.succeeded = false;
            missions.skipRequested = false;
        } else if (missions.HandlePurchase() == true) {
            StartPurchase();
        } else {
            missions.confirm.confirmed = false;
            missions.skipRequested = false;
        }
        if (purchase.succeeded)
            purchase.succeeded = false;
    }
    logo->SetX(logoX);
    logo->SetScale(logoScale);
    dailyImage->SetVisible(menuKnown && !AppMain::g_pGame->creditsActive);
    dailyButton->SetVisible(menuKnown && !AppMain::g_pGame->creditsActive);
    lbp3Image->SetVisible(menuKnown && !AppMain::g_pGame->creditsActive);
    lbp3Button->SetVisible(menuKnown && !AppMain::g_pGame->creditsActive);
    InitAllDynamicText();
}

void IntroScreen::OnBeginExit() { AppMain::g_bBackCanQuit = false; }

/** The pictures of the arrow on the play button. */
static const int kPlayArrowImages[3] = {0x2c, 0x2d, 0x2e};

int IntroScreen::OnUpdate(float deltaTime) {
    if (!GetPage(1)) {
        if ((AppMain::g_playerState.whatsNewVersion & 0x0fffffff) == 2) {
            if (progress.canPublish && !(AppMain::g_playerState.purchases & 1 << 5)) {
                /* The reward for allowing the game to write on Facebook. */
                AppMain::g_playerState.purchases |= 1 << 5;
                AppMain::g_playerState.chests[1] += 3;
                AppMain::g_playerState.dirty = true;
                ShowNag(NAG_44, 0x299, 0x29a, 1, true, 0x20e, 0, 0x298);
                AppMain::g_playerState.dirty = true;
                AppMain::g_playerState.SaveState();
            } else if (menuKnown && !(AppMain::g_playerState.purchases & 1 << 11) && progress.leaderboards->getBeatCharacter(0, 0) == 1) {
                AppMain::g_playerState.purchases |= 1 << 11;
                ShowNag(NAG_BEATEN_ODDSOCK, 0x278, 0x279, 1, true, 0x28f, 0, 0x277);
                AppMain::g_playerState.dirty = true;
                AppMain::g_playerState.SaveState();
            }
        } else {
            AppMain::g_playerState.whatsNewVersion = 2;
            ShowNag(NAG_WHATS_NEW, 0x2d1, 0x2a8, 0, false, 0x263, 0, 0x2a7);
            AppMain::g_playerState.dirty = true;
            AppMain::g_playerState.SaveState();
        }
    }
    progress.leaderboards->updateLeaderboards();
    logo->SetX(logo->position.x + (logoX - logo->position.x) * 0.1f);
    logo->SetScale(logo->scale + (logoScale - logo->scale) * 0.1f);
    logoTime += deltaTime;
    if (logoTime > 6.0f * 3.14159f)
        logoTime -= 6.0f * 3.14159f;
    logo->SetRotation(sinf(logoTime * 3.0f) + 0.0f);
    stash.Refresh();
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    float startY = startText->position.y;
    Widget* pressed = pressedWidget;
    if (progress.openMissions) {
        progress.openMissions = false;
        missionsOnly = true;
        SetState(STATE_MISSIONS);
    }
    if (progress.loggingIn && progress.hasFacebook) {
        progress.loggingIn = false;
        if (progress.canPublish) {
            progress.askedToPublish = false;
        } else {
            if (!(AppMain::g_playerState.progress & 1 << 16)) {
                progress.unknownFa = false;
                ShowNag(NAG_FACEBOOK_SHARE, 0x56, -1, 1, true, 0xd5, 0, 0x33);
                AppMain::g_playerState.progress |= 1 << 16;
                AppMain::g_playerState.dirty = true;
            }
            progress.askedToPublish = true;
        }
    }
    if (progress.leaderboards->getLeaderboardUpdating(0) == true && progress.visible) {
        if (progress.updatingAngle < 0)
            progress.updatingAngle = 360.0f;
        else
            progress.updatingAngle += deltaTime * -500.0f;
        progress.updatingImage->SetVisible(true);
        progress.updatingImage->SetRotation(progress.updatingAngle);
    } else {
        progress.updatingImage->SetVisible(false);
    }

    AppMain::g_bBackCanQuit = false;
    if (state == STATE_START) {
        bool start = false;
        AppMain::g_bBackCanQuit = true;
        if (pressed == menuButton) {
            wasTouched = true;
            pressed->colour = Colour(COLOUR_PINK);
        } else {
            menuButton->colour = Colour(COLOUR_BLUE);
            if (!pressed && touched && !wasTouched)
                start = true;
        }
        if (wasTouched && !touched)
            wasTouched = false;
        if (start == true) {
            Flush(false, 0);
            Flush(false, 1);
            PlaySound(2);
            AppMain::SetIntroScreenActive(false);
            AppMain::SetGameStart(true);
            return 0;
        }
    } else if (state == STATE_BUTTONS) {
        playArrowTime += deltaTime;
        if (playArrowTime > 0.16f) {
            playArrowTime = 0;
            playArrow.ticks++;
            playArrow.widget->SetImage((Hud::Image)kPlayArrowImages[(u32)playArrow.ticks % 3]);
        }
        if (pressed)
            wasTouched = true;
        else if (wasTouched && !touched)
            wasTouched = false;
        if (settleFrames < 5)
            AppMain::g_pTether->Stabilise(4 - settleFrames++);
        if (shown < 1.0f) {
            touched = false;
        } else if (touched && !pressed && !panelTouched && !wasTouched) {
            SetState(STATE_START);
            wasTouched = true;
        }
    } else if (state == STATE_MISSIONS) {
        missions.stateTime = 0;
        bool tapped = false;
        if (missions.box.phase == PopAnim::DONE) {
            missions.SetAllSkipButtonsEnabled(true);
            tapped = backPressed;
            missions.HideSkipBtnOnFinishedMissions();
        } else {
            missions.SetAllSkipButtonsEnabled(false);
        }
        int result = missions.UpdateMissionComplete(deltaTime, tapped, true);
        missions.OnUpdate(deltaTime);
        buttons[BUTTON_BACK].parent = missions.background;
        buttons[BUTTON_BACK].offset.x = 310.0f;
        buttons[BUTTON_BACK].offset.y = missions.background->size.y * -0.5f + 5.0f;
        float fade = (missions.background->scale - 0.25f) * 2.0f;
        if (fade > 1.0f)
            fade = 1.0f;
        else if (fade < 0)
            fade = 0;
        buttons[BUTTON_BACK].Update((int)(fade * 255.0f));
        touched = false;
        buttons[BUTTON_BACK].widget->SetVisible(true);
        if (result == -1) {
            missions.SetAllSkipButtonsEnabled(false);
            AppMain::g_playerState.missionsDone = 0;
            if (missionsOnly) {
                missionsOnly = false;
                SetState(STATE_START);
            } else {
                SetState(STATE_BUTTONS);
            }
        }
        missions.CenterBackgroundX(false);
    }
    startText->SetY(startY + (startTextY - startY) * 0.1f);

    bool touch;
    if (HasProgress()) {
        touch = AppMain::TouchTestRect(FVec2(0, 0), FVec2(width - 390.0f, height), 0, false) && !progress.dragging;
    } else {
        touch = AppMain::TouchTestRect(FVec2(0, 0), FVec2(width, height), 0, false) && !progress.dragging &&
                !AppMain::TouchTestRect(FVec2(menuButton->position.x - menuButton->size.x * 0.5f - 5.0f, 0),
                                        FVec2(746.0f, menuButton->position.y + menuButton->size.y * 0.5f + 5.0f), 0, false);
    }
    touched = touch;
    panelTouched = shown >= 1.0f && AppMain::TouchTestRect(panelPosition, panelSize, 0, false);
    backPressed = false;
    if (AppMain::g_pNagPage->active)
        touched = false;

    /* The menu grows out of Sackboy, together with the panel behind it. */
    shown = AppMain::GetPoppit()->moveTime / 0.2f;
    anchor->SetScale(shown);
    anchor->SetPosition(FVec2(hiddenPosition.x + (panelPosition.x - hiddenPosition.x) * shown + panelSize.x * 0.5f * shown,
                              hiddenPosition.y + (panelPosition.y - hiddenPosition.y) * shown + panelSize.y * 0.5f * shown));
    int alpha = (int)(shown * 255.0f);
    u32 colour = (alpha << 24) | 0xffffff;
    for (u32 i = 0; i < BUTTONS; i++) {
        buttons[i].Update(alpha);
        if (i == BUTTON_BACK)
            break;
        if (pressed == buttons[i].widget)
            pressed->colour &= Colour(COLOUR_PINK);
        else if (i == BUTTON_SHOP)
            buttons[i].widget->colour = colour & Colour(COLOUR_SPECIAL);
        else
            buttons[i].widget->colour = colour & Colour(COLOUR_BLUE);
    }

    /* The buttons on the left hang below the hearts, and fade with the bubbles. */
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
        advertImage->SetVisible(Resource::AdvertIsReady(0) == true && menuKnown);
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
        /* The text pulses every two seconds. */
        float scale;
        if (advertTextTime >= 2.0f) {
            advertTextTime += 10.0f;
            scale = Abs(sinf((advertTextTime - 2.0f) * (3.14159f / 180.0f))) * 0.2f + 1.0f;
            if (advertTextTime > 362.0f)
                advertTextTime = 0;
        } else {
            scale = advertText->textScale;
        }
        advertText->SetTextScale(scale);
        advertTextTime += deltaTime;
    } else {
        advertButton->SetVisible(false);
        advertText->SetVisible(false);
    }
    if (Resource::AdvertGetReward(0) == true) {
        /* A free lucky chest, which is opened in the shop. */
        AppMain::g_playerState.chests[0]++;
        AppMain::g_playerState.dirty = true;
        AppMain::g_ShopArea = 3;
        AppMain::g_playerState.SaveState();
        AppMain::g_playerState.SaveState();
        AppMain::RequestScreen(AppMain::g_pFrontEnd);
    }
    DailyPlayTime::RefreshCurrentDailyPlayTime();
    dailyImage->SetPosition(FVec2(stash.bubbleBox->position.x + stash.bubbleBox->size.x + 57.0f,
                                  stash.bubbleBox->position.y + stash.bubbleBox->size.y - 44.0f));
    dailyButton->SetPosition(FVec2(stash.bubbleBox->position.x + stash.bubbleBox->size.x + 10.0f,
                                   stash.bubbleBox->position.y + stash.bubbleBox->size.y - 90.0f));
    dailyImage->colour = stash.bubbleBox->colour;
    if (DailyPlayTime::GetCanShowDailyPlay() == true && !GetPage(1))
        PushPage(&dailyPrize, 1, true);
    if (pressedWidget == dailyButton)
        dailyButton->colour = Colour(COLOUR_PINK) & stash.bubbleBox->colour;
    else
        dailyButton->colour = Colour(COLOUR_BLUE) & stash.bubbleBox->colour;

    for (int i = 0; i < 3; i++) {
        images[i].Update(alpha);
        texts[i].Update(alpha);
    }
    shopImage.Update(alpha);
    playImage.Update(alpha);
    shadows[0].Update(alpha);
    shadows[1].Update(alpha);
    playArrow.Update(alpha);
    for (int i = 0; i < 3; i++) {
        badges[i].Update();
        badges[i].scale = sinf(badges[i].ticks * (3.14159f / 180.0f)) * 0.1f + 1.0f;
        badges[i].ticks += 10;
        badges[i].ticks %= 360;
    }
    if (HasProgress())
        progress.UpdatePressedWidget(pressed);
    return 0;
}

void IntroScreen::OnRender(PrimitiveBuffer* buffer) {
    float fade;
    if (entering)
        fade = transitionTime * 5.0f;
    else if (exiting)
        fade = 1.0f - transitionTime * 5.0f;
    else
        fade = 1.0f;
    buffer->SetBlendMode(PrimitiveBuffer::BLEND_GLINT);
    Hud::AddScaledSprite((Hud::Image)0xc1, buffer, startText->position.x, startText->position.y, 30.0f, 4.0f, true,
                         ((int)(fade * 255.0f) << 24) | 0xffffff);
    buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
}

/** A star that is filled from below. The original repeated this for each star, or forced it into the caller: it is too big for
    the compiler to do that on its own. */
__attribute__((always_inline)) static inline void DrawStar(PrimitiveBuffer* buffer, float x, float y, float part, float topV, u32 colour) {
    FVec2 offset(0, (1.0f - part) * 17.5f);
    float top = y + part * -17.5f + offset.y;
    float bottom = y + part * 17.5f + offset.y;
    float left = x - 28.0f + offset.x;
    float right = x + 28.0f + offset.x;
    buffer->AddQuad(FVec2(left, top), FVec2(right, top), FVec2(right, bottom), FVec2(left, bottom), FVec2(0, topV), FVec2(1.0f, topV),
                    FVec2(1.0f, 0), FVec2(0, 0), colour, colour, colour, colour);
}

void IntroScreen::RenderFramePostMenu2D(PrimitiveBuffer* buffer) {
    if (!progress.visible) {
        stash.RenderFramePostMenu2D(buffer);
        return;
    }
    float fade;
    if (entering)
        fade = transitionTime * 5.0f;
    else if (exiting)
        fade = 1.0f - transitionTime * 5.0f;
    else
        fade = 1.0f;
    int alpha = (int)(fade * 255.0f);
    u32 white = (alpha << 24) | 0xffffff;
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    float centreY = height * 0.5f;
    float deltaTime = AppMain::g_frameDeltaTime;
    float listX = width - 345.0f;
    float listY = centreY - 135.0f;

    if (!(progress.canPublish && progress.unknown1f60 && progress.hasFacebook)) {
        progress.facebookTimer += deltaTime;
        if (progress.facebookTimer > 0.25f) {
            progress.facebookTimer = 0;
            CheckFacebook(AppMain::FacebookHasConnection());
        }
        if (progress.askedToPublish)
            CheckFacebook(AppMain::FacebookHasConnection());
        if (progress.canPublish) {
            progress.askedToPublish = false;
            progress.UpdateFacebookRow(true);
        } else {
            progress.UpdateFacebookRow(false);
        }
    }

    progress.waveTime += 0.1f;
    float pulse = sinf(progress.waveTime) * 0.25f;
    FVec2 listMin(width - 366.0f, centreY - 130.0f);
    FVec2 listMax(width - 28.0f, centreY + 25.0f);
    buffer->SetClip(listMin, listMax);
    float nameLeft = width - 326.0f;
    float nameRight = width - 165.0f;
    float nameWidth = nameRight - nameLeft;
    int count = progress.leaderboards->getLeaderboardNumEntries(0);
    pulse = Abs(pulse) + 0.8f;
    const float ROW_HEIGHT = 50.0f;
    float end = (count - 4) * -ROW_HEIGHT - 32.0f;
    if (progress.dragging) {
        progress.dragging = AppMain::TouchTestRect(FVec2(0, 0), FVec2(width, height), 0, false);
        progress.scroll.y += AppMain::TouchGetDragDelta(false).y;
        progress.idleTime = 0;
    } else {
        progress.dragging = AppMain::TouchTestRect(FVec2(width - 308.0f, centreY - 145.0f), FVec2(290.0f, 225.0f), 0, false);
        progress.idleTime += deltaTime;
        if (progress.idleTime > 6.0f) {
            if (progress.scrollsBack)
                progress.scroll.y += deltaTime * 10.0f;
            else
                progress.scroll.y -= deltaTime * 10.0f;
        } else if (progress.scroll.y > 25.0f) {
            progress.scroll.y -= deltaTime * 50.0f;
        } else if (progress.scroll.y < end + 25.0f) {
            progress.scroll.y += deltaTime * 50.0f;
        }
    }
    if (progress.scroll.y > 50.0f) {
        progress.scroll.y = 50.0f;
        progress.scrollsBack = false;
    } else if (progress.scroll.y < end) {
        progress.scroll.y = end;
        progress.scrollsBack = true;
    }
    if (progress.scroll.y > -5.0f) {
        progress.moreAbove -= 0.1f;
        if (progress.moreAbove < 0)
            progress.moreAbove = 0;
    } else {
        progress.moreAbove += 0.1f;
        if (progress.moreAbove > 1.0f)
            progress.moreAbove = 1.0f;
    }
    if (progress.scroll.y < end + 30.0f) {
        progress.moreBelow -= 0.1f;
        if (progress.moreBelow < 0)
            progress.moreBelow = 0;
    } else {
        progress.moreBelow += 0.1f;
        if (progress.moreBelow > 1.0f)
            progress.moreBelow = 1.0f;
    }
    Hud::AddRotatedSprite((Hud::Image)0xbd, buffer, width - 207.0f, listY - 10.0f, pulse, 180.0f * (3.14159f / 180.0f), ((int)(progress.moreAbove * 255.0f) << 24) | 0xffffff, 0);
    Hud::AddRotatedSprite((Hud::Image)0xbd, buffer, width - 207.0f, listY + 162.0f, pulse, 0, ((int)(progress.moreBelow * 255.0f) << 24) | 0xffffff, 0);

    for (int i = 0; i < count; i++) {
        float y = listY + i * ROW_HEIGHT + progress.scroll.y;
        if (y < centreY - 160.0f || y > centreY + 110.0f)
            continue;
        float x = listX + i * 0.0f + progress.scroll.x;
        AppMain::FormatKNumberString(progress.leaderboards->getLeaderboardScore(0, i), progress.scoreString);
        u32 colour = i == progress.leaderboards->getMyLeaderboardPositon(0) ? (alpha << 24) | 0xb7e200 : white;
        FVec2 extent;
        PrimitiveBuffer::PrintExtent(&extent, progress.listFont, AppMain::g_trueTypeFontSize[21], progress.leaderboards->getLeaderboardName(0, i));
        float nameOffset = 0;
        if (extent.x > nameWidth) {
            if (progress.nameReturns[i]) {
                progress.nameScroll[i] -= deltaTime * 5.0f;
                if (progress.nameScroll[i] < 0) {
                    progress.nameScroll[i] = 0;
                    progress.nameReturns[i] = false;
                }
            } else {
                float farthest = extent.x - nameWidth * 0.9f;
                progress.nameScroll[i] += deltaTime * 5.0f;
                if (progress.nameScroll[i] > farthest) {
                    progress.nameScroll[i] = farthest;
                    progress.nameReturns[i] = true;
                }
            }
            nameOffset = progress.nameScroll[i];
        }
        u32 length = strlen(progress.scoreString);
        float scoreOffset = 0;
        if (length > 13) {
            if (progress.scoreReturns[i]) {
                progress.scoreScroll[i] -= deltaTime * 5.0f;
                if (progress.scoreScroll[i] < 0) {
                    progress.scoreScroll[i] = 0;
                    progress.scoreReturns[i] = false;
                }
            } else {
                float farthest = (length - 13) * 10.0f + 30.0f;
                progress.scoreScroll[i] += deltaTime * 5.0f;
                if (progress.scoreScroll[i] > farthest) {
                    progress.scoreScroll[i] = farthest;
                    progress.scoreReturns[i] = true;
                }
            }
            scoreOffset = progress.scoreScroll[i];
        }
        buffer->SetClip(FVec2(nameLeft, listMin.y), FVec2(nameRight, listMax.y));
        buffer->PrintClip(progress.listFont, FVec2(x + 24.0f - nameOffset, y + 0.0f), AppMain::g_trueTypeFontSize[21], 1.0f, colour, ALIGN_CENTRE_Y,
                          "%s", progress.leaderboards->getLeaderboardName(0, i));
        buffer->SetClip(FVec2(width - 155.0f, listMin.y), listMax);
        buffer->PrintClip(progress.listFont, FVec2(x + 314.0f + scoreOffset, y + 0.0f), AppMain::g_trueTypeFontSize[21], 1.0f, colour,
                          ALIGN_RIGHT | ALIGN_CENTRE_Y, "%s", progress.scoreString);
        buffer->SetClip(listMin, listMax);
        if (progress.leaderboards->getLeaderboardAvatar(0, i)) {
            buffer->SetTexture(progress.leaderboards->getLeaderboardAvatar(0, i));
            buffer->AddQuadClipFast(FVec2(x - 15.0f, y - 15.0f), FVec2(x + 15.0f, y + 15.0f), FVec2(0, 1.0f), FVec2(1.0f, 0), white, white, white, white);
            Hud::AddScaledSpriteClip((Hud::Image)0x47, buffer, x - 32.0f, y - 32.0f, 0.65f, 0.65f, white);
        } else if (progress.leaderboards->getLeaderboardEntryType(0, i) == 0 && (int)progress.leaderboards->getLeaderboardAvatarID(0, i) > 0 &&
                   (int)progress.leaderboards->getLeaderboardAvatarID(0, i) < Hud::IMAGE_COUNT) {
            Hud::AddScaledSpriteClip((Hud::Image)progress.leaderboards->getLeaderboardAvatarID(0, i), buffer, x - 30.0f, y - 30.0f, 0.54f, 0.54f, white);
            Hud::AddScaledSpriteClip((Hud::Image)0x47, buffer, x - 32.0f, y - 32.0f, 0.65f, 0.65f, white);
        } else {
            Hud::AddScaledSpriteClip((Hud::Image)0x49, buffer, x - 32.0f, y - 32.0f, 0.65f, 0.65f, white);
        }
    }

    progress.blinkTime += deltaTime;
    buffer->SetTexture(progress.starTexture);
    float starX = width - 42.0f;
    float starY = centreY + 61.5f;
    if (progress.canPublish) {
        DrawStar(buffer, starX, starY, 1.0f, 1.0f, white);
        progress.facebook.starImages[1]->SetVisible(progress.blink);
        progress.facebook.starImages[2]->SetVisible(!progress.blink);
    } else {
        DrawStar(buffer, starX, starY, 0.0f, 1.0f, white);
    }
    starY += 64.0f;
    DrawStar(buffer, starX, starY, progress.parts[PlayerProgress::ROW_COSTUMES], progress.parts[PlayerProgress::ROW_COSTUMES], white);
    if (progress.parts[PlayerProgress::ROW_COSTUMES] >= 1.0f) {
        progress.rows[PlayerProgress::ROW_COSTUMES].starImages[1]->SetVisible(progress.blink);
        progress.rows[PlayerProgress::ROW_COSTUMES].starImages[2]->SetVisible(!progress.blink);
    }
    starY += 50.0f;
    DrawStar(buffer, starX, starY, progress.parts[PlayerProgress::ROW_STICKERS], progress.parts[PlayerProgress::ROW_STICKERS], white);
    if (progress.parts[PlayerProgress::ROW_STICKERS] >= 1.0f) {
        progress.rows[PlayerProgress::ROW_STICKERS].starImages[1]->SetVisible(progress.blink);
        progress.rows[PlayerProgress::ROW_STICKERS].starImages[2]->SetVisible(!progress.blink);
    }
    starY += 50.0f;
    DrawStar(buffer, starX, starY, progress.parts[PlayerProgress::ROW_UPGRADES], progress.parts[PlayerProgress::ROW_UPGRADES], white);
    if (progress.parts[PlayerProgress::ROW_UPGRADES] >= 1.0f) {
        progress.rows[PlayerProgress::ROW_UPGRADES].starImages[1]->SetVisible(progress.blink);
        progress.rows[PlayerProgress::ROW_UPGRADES].starImages[2]->SetVisible(!progress.blink);
    }
    starY += 50.0f;
    DrawStar(buffer, starX, starY, progress.parts[PlayerProgress::ROW_LEVEL], progress.parts[PlayerProgress::ROW_LEVEL], white);
    if (progress.parts[PlayerProgress::ROW_LEVEL] >= 1.0f) {
        progress.rows[PlayerProgress::ROW_LEVEL].starImages[1]->SetVisible(progress.blink);
        progress.rows[PlayerProgress::ROW_LEVEL].starImages[2]->SetVisible(!progress.blink);
    }
    if (progress.blinkTime > 0.2f) {
        progress.blinkTime = 0;
        progress.blink = !progress.blink;
    }
    stash.RenderFramePostMenu2D(buffer);
}

void IntroScreen::OnRelease(Widget* widget) {
    if (menuButton == widget) {
        SetState(STATE_BUTTONS);
        return;
    }
    if (dailyButton == widget) {
        AppMain::g_bBackCanQuit = false;
        PushPage(&dailyInfo, 1, false);
    } else if (lbp3Button == widget) {
        ShowNag(NAG_LBP3, 0x255, 0x256, 2, true, 0x251, 0, 0x254);
    } else if (advertButton == widget) {
        Resource::AdvertShowAdvert(0);
    }
    if (progress.facebook.touchBox == widget) {
        if (Resource::IsInternetAvailable() == true) {
            if (progress.hasFacebook) {
                Resource::FacebookRequestPublishPermissions();
            } else {
                progress.loggingIn = true;
                Resource::FacebookLogin(!(AppMain::g_playerState.progress & 1 << 16));
            }
        } else {
            time_t now;
            ::time(&now);
            if ((u32)now > noInternetTime + 3) {
                noInternetTime = now;
                Resource::ShowSystemNoInternet();
            }
        }
    }
    if (state == STATE_BUTTONS) {
        if (buttons[BUTTON_OPTIONS].widget == widget) {
            AppMain::GetPoppit()->SetVisible(false);
            PushPage(&options, 0, false);
            return;
        }
        if (buttons[BUTTON_SHOP].widget == widget) {
            AppMain::GetPoppit()->SetVisible(false);
            Flush(false, 0);
            Flush(false, 1);
            AppMain::g_playerState.SaveState();
            AppMain::RequestScreen(AppMain::g_pFrontEnd);
            return;
        }
        if (buttons[BUTTON_STICKERS].widget == widget) {
            AppMain::GetPoppit()->SetVisible(false);
            Flush(false, 0);
            Flush(false, 1);
            AppMain::RequestScreen(AppMain::g_pStickerBook);
            return;
        }
        if (buttons[BUTTON_MISSIONS].widget == widget) {
            SetState(STATE_MISSIONS);
            return;
        }
        if (buttons[BUTTON_PLAY].widget == widget) {
            Flush(false, 0);
            Flush(false, 1);
            PlaySound(2);
            AppMain::SetIntroScreenActive(false);
            AppMain::SetGameStart(true);
            return;
        }
    } else if (state == STATE_MISSIONS) {
        missions.OnRelease(widget);
    }
    if (buttons[BUTTON_BACK].widget == widget) {
        stash.SetTransition(TRANSITION_FROM_TOP);
        backPressed = true;
        if (state == STATE_BUTTONS)
            SetState(STATE_START);
    } else if (progress.rows[PlayerProgress::ROW_COSTUMES].touchBox == widget) {
        AppMain::g_ShopArea = 1;
        AppMain::g_playerState.SaveState();
        AppMain::RequestScreen(AppMain::g_pFrontEnd);
    } else if (progress.rows[PlayerProgress::ROW_STICKERS].touchBox == widget) {
        AppMain::RequestScreen(AppMain::g_pStickerBook);
    } else if (progress.rows[PlayerProgress::ROW_UPGRADES].touchBox == widget) {
        AppMain::g_ShopArea = 2;
        AppMain::g_playerState.SaveState();
        AppMain::RequestScreen(AppMain::g_pFrontEnd);
    } else if (progress.rows[PlayerProgress::ROW_LEVEL].touchBox == widget) {
        progress.openMissions = true;
    }
}

void IntroScreen::InitAllDynamicText() {
    SetAllDirty();
    UpdateBounds();
    buttons[BUTTON_SHOP].widget->FitText(230.0f);
}

void IntroScreen::SetState(IntroState newState) {
    if (state == newState)
        return;
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    float centreX = width * 0.5f;
    state = newState;
    settleFrames = 0;
    backPressed = false;
    for (int i = 0; i < 3; i++)
        badges[i].widget->SetVisible(false);
    float hiddenTextY = height + 60.0f;
    if (state == STATE_START) {
        SetButtonsPageWidgetsVisible(false);
        bool known = menuKnown;
        menuButton->SetVisible(known);
        progress.SetVisible(hasLevel & known);
        if (hasLevel & known)
            UpdateProgressStats();
        if (AppMain::GetPoppit()->shown > 0.0f) {
            AppMain::GetPoppit()->SetVisible(false);
            PlaySound(2);
        }
        float textY = height - 50.0f;
        if (hasLevel & known)
            centreX += centreX / -3.0f;
        logoX = centreX;
        logoScale = 0.9f;
        missions.SetMissionCompleteState(MissionWidgets::STATE_HIDDEN);
        startText->SetText(0x3);
        startTextY = textY;
    } else if (state == STATE_BUTTONS) {
        SetButtonsPageWidgetsVisible(true);
        menuButton->SetVisible(false);
        anchor->SetPosition(hiddenPosition);
        Poppit* poppit = AppMain::GetPoppit();
        poppit->hiddenPosition = hiddenPosition;
        poppit->hiddenSize = FVec2(0, 0);
        poppit->moveTime = 0;
        poppit->targetPosition = panelPosition;
        poppit->targetSize = panelSize;
        poppit->movePosition = poppit->targetPosition - poppit->position;
        poppit->moveSize = poppit->targetSize - poppit->size;
        poppit->image = 4;
        poppit->SetVisible(true);
        AppMain::g_pTether->Stabilise(200);
        logoX = centreX - 154.0f;
        startTextY = hiddenTextY;
        logoScale = 0.7f;
        AttachedWidget& back = buttons[BUTTON_BACK];
        back.parent = anchor;
        back.widget->SetPosition(FVec2(0, 0));
        back.widget->SetScale(0.9f);
        back.widget->textColour = COLOUR_WHITE;
        back.widget->colour = COLOUR_WHITE;
        back.offset = backOffset;
        back.widget->SetVisible(true);
        PlaySound(0x51);
        bool setComplete = AppMain::g_playerState.HasStickerSetToTake();
        badges[1].widget->SetVisible(setComplete);
        bool newSticker = !setComplete && AppMain::g_playerState.newSticker;
        badges[0].widget->SetVisible(newSticker);
        badges[1].ticks = 0;
        badges[0].ticks = 0;
        badges[2].widget->SetVisible(AppMain::g_playerState.missionsDone != 0);
        badges[2].ticks = 30;
        progress.SetVisible(false);
    } else if (state == STATE_MISSIONS) {
        SetButtonsPageWidgetsVisible(false);
        menuButton->SetVisible(false);
        AppMain::GetPoppit()->SetVisible(false);
        logoX = -Hud::GetImageWidth((Hud::Image)0x25);
        startTextY = hiddenTextY;
        missions.SetShowJustMissions();
        missions.OnUpdate(1.0f / 60.0f);
        PlaySound(2);
        progress.SetVisible(false);
        stash.SetTransition(0);
    }
    touched = false;
    OnUpdate(0);
}

void IntroScreen::SetButtonsPageWidgetsVisible(bool visible) {
    for (int i = 0; i < BUTTONS; i++)
        buttons[i].widget->SetVisible(visible);
    for (int i = 0; i < 3; i++) {
        images[i].widget->SetVisible(visible);
        texts[i].widget->SetVisible(visible);
    }
    shopImage.widget->SetVisible(visible);
    playImage.widget->SetVisible(visible);
    shadows[0].widget->SetVisible(visible);
    shadows[1].widget->SetVisible(visible);
    playArrow.widget->SetVisible(visible);
}

EMIT inline void IntroScreen::PlayerProgress::SetVisible(bool newVisible) {
    titleText->SetVisible(newVisible);
    topLine->SetVisible(newVisible);
    listBox->SetVisible(newVisible);
    bottomLine->SetVisible(newVisible);
    updatingImage->SetVisible(newVisible);
    facebook.touchBox->SetVisible(newVisible);
    for (int i = 0; i < ROWS; i++)
        rows[i].touchBox->SetVisible(newVisible);
    for (int i = 0; i < 8; i++) {
        (&facebook.image)[i]->SetVisible(newVisible);
        for (int row = 0; row < ROWS; row++)
            (&rows[row].image)[i]->SetVisible(newVisible);
    }
    if (!newVisible) {
        for (int i = 1; i < 3; i++) {
            facebook.starImages[i]->SetVisible(newVisible);
            for (int row = 0; row < ROWS; row++)
                rows[row].starImages[i]->SetVisible(newVisible);
        }
    }
    background->SetVisible(newVisible);
    visible = newVisible;
}

/** Announces a finished row. */
static inline void ShowBonusNag(int kind, int textId, int lowerTextId, u32 flag) {
    if (!AppMain::g_pNagPage->active && !GetPage(1)) {
        AppMain::g_pNagPage->Setup(kind, textId, lowerTextId, 0, false, -1, (Hud::Image)0, 0x65, (Hud::Image)0, 0);
        PlaySound(12);
        PushPage(AppMain::g_pNagPage, 1, true);
        AppMain::g_playerState.progress |= flag;
        AppMain::g_playerState.dirty = true;
    }
}

/** Counts what the player has. Each finished row raises the score multiplier by 5, and is announced once. */
void IntroScreen::UpdateProgressStats() {
    AppMain::g_playerState.multiplierBonus = 0;
    if (!GetPage(1) && menuKnown && progress.canPublish && !(AppMain::g_playerState.purchases & 1 << 5)) {
        if (ShowNag(NAG_44, 0x299, 0x29a, 1, true, 0x20e, 0, 0x298)) {
            AppMain::g_playerState.purchases |= 1 << 5;
            AppMain::g_playerState.chests[1] += 3;
            AppMain::g_playerState.dirty = true;
            AppMain::g_playerState.SaveState();
        }
    }
    progress.UpdateFacebookRow(progress.canPublish);

    typedef PlayerProgress::Row Row;
    u32 costumes = 0;
    for (int i = 1; i < COSTUME_COUNT; i++) {
        if ((AppMain::g_playerState.costumeOwned[i] & 7) == 7)
            costumes++;
    }
    const u32 COSTUMES = 10;
    if (costumes)
        progress.parts[PlayerProgress::ROW_COSTUMES] = costumes / 10.0f;
    Row* row = &progress.rows[PlayerProgress::ROW_COSTUMES];
    if (costumes >= COSTUMES) {
        AppMain::g_playerState.multiplierBonus = 5;
        row->countText->SetVisible(false);
        row->totalText->SetVisible(false);
        row->bonusImage->SetVisible(true);
        if (!(AppMain::g_playerState.progress & 1 << 20))
            ShowBonusNag(32, 0x66, 0x67, 1 << 20);
    } else {
        row->countText->SetVisible(true);
        row->totalText->SetVisible(true);
        row->bonusImage->SetVisible(false);
        sprintf(progress.countStrings[PlayerProgress::ROW_COSTUMES], "%u", costumes);
        row->countText->SetText(progress.countStrings[PlayerProgress::ROW_COSTUMES]);
        sprintf(progress.totalStrings[PlayerProgress::ROW_COSTUMES], "/%u", COSTUMES);
        row->totalText->SetText(progress.totalStrings[PlayerProgress::ROW_COSTUMES]);
    }

    const int STICKERS = 80;
    row = &progress.rows[PlayerProgress::ROW_STICKERS];
    int stickers = AppMain::g_playerState.TotalStat(STAT_ALL_STICKERS);
    sprintf(progress.countStrings[PlayerProgress::ROW_STICKERS], "%i", stickers);
    row->countText->SetText(progress.countStrings[PlayerProgress::ROW_STICKERS]);
    if (AppMain::g_playerState.TotalStat(STAT_ALL_STICKERS) >= STICKERS) {
        AppMain::g_playerState.multiplierBonus += 5;
        if (!(AppMain::g_playerState.progress & 1 << 22))
            ShowBonusNag(34, 0x6a, 0x6b, 1 << 22);
        row->countText->SetVisible(false);
        row->totalText->SetVisible(false);
        row->bonusImage->SetVisible(true);
    } else {
        row->countText->SetVisible(true);
        row->totalText->SetVisible(true);
        row->bonusImage->SetVisible(false);
    }
    progress.parts[PlayerProgress::ROW_STICKERS] = AppMain::g_playerState.TotalStat(STAT_ALL_STICKERS) / 80.0f;

    const u32 UPGRADES = 15;
    row = &progress.rows[PlayerProgress::ROW_UPGRADES];
    u32 upgrades = AppMain::g_playerState.upgradeLevel[0] + (AppMain::g_playerState.upgradeLevel[3] + AppMain::g_playerState.upgradeLevel[1]);
    progress.parts[PlayerProgress::ROW_UPGRADES] = upgrades / 15.0f;
    sprintf(progress.countStrings[PlayerProgress::ROW_UPGRADES], "%u", upgrades);
    row->countText->SetText(progress.countStrings[PlayerProgress::ROW_UPGRADES]);
    if (upgrades >= UPGRADES) {
        AppMain::g_playerState.multiplierBonus += 5;
        if (!(AppMain::g_playerState.progress & 1 << 21))
            ShowBonusNag(33, 0x68, 0x69, 1 << 21);
        row->countText->SetVisible(false);
        row->totalText->SetVisible(false);
        row->bonusImage->SetVisible(true);
    } else {
        row->countText->SetVisible(true);
        row->totalText->SetVisible(true);
        row->bonusImage->SetVisible(false);
    }

    const u32 LEVELS = 40;
    row = &progress.rows[PlayerProgress::ROW_LEVEL];
    sprintf(progress.countStrings[PlayerProgress::ROW_LEVEL], "%u", AppMain::g_playerState.playerLevel + 1);
    row->countText->SetText(progress.countStrings[PlayerProgress::ROW_LEVEL]);
    u32 level = AppMain::g_playerState.playerLevel + 1;
    progress.parts[PlayerProgress::ROW_LEVEL] = level / 40.0f;
    if (level >= LEVELS) {
        AppMain::g_playerState.multiplierBonus += 5;
        if (!(AppMain::g_playerState.progress & 1 << 23))
            ShowBonusNag(35, 0x6c, 0x6d, 1 << 23);
        row->countText->SetVisible(false);
        row->totalText->SetVisible(false);
        row->bonusImage->SetVisible(true);
    } else {
        row->countText->SetVisible(true);
        row->totalText->SetVisible(true);
        row->bonusImage->SetVisible(false);
    }
    progress.idleTime = 0;
    progress.scrollsBack = false;
    AppMain::g_playerState.SaveState();
}

EMIT inline void IntroScreen::PlayerProgress::UpdatePressedWidget(const Widget* pressed) {
    if (!visible)
        return;
    facebook.back->colour = Colour(COLOUR_ROW);
    facebook.starBack->colour = Colour(COLOUR_ROW_STAR);
    for (int i = 0; i < ROWS; i++) {
        rows[i].back->colour = Colour(COLOUR_ROW);
        rows[i].starBack->colour = Colour(COLOUR_ROW_STAR);
    }
    if (facebook.touchBox == pressed) {
        facebook.back->colour = Colour(COLOUR_ROW_PRESSED);
        facebook.starBack->colour = Colour(COLOUR_ROW_PRESSED);
    }
    if (rows[ROW_COSTUMES].touchBox == pressed) {
        rows[ROW_COSTUMES].back->colour = Colour(COLOUR_ROW_PRESSED);
        rows[ROW_COSTUMES].starBack->colour = Colour(COLOUR_ROW_PRESSED);
    } else if (rows[ROW_STICKERS].touchBox == pressed) {
        rows[ROW_STICKERS].back->colour = Colour(COLOUR_ROW_PRESSED);
        rows[ROW_STICKERS].starBack->colour = Colour(COLOUR_ROW_PRESSED);
    } else if (rows[ROW_UPGRADES].touchBox == pressed) {
        rows[ROW_UPGRADES].back->colour = Colour(COLOUR_ROW_PRESSED);
        rows[ROW_UPGRADES].starBack->colour = Colour(COLOUR_ROW_PRESSED);
    } else if (rows[ROW_LEVEL].touchBox == pressed) {
        rows[ROW_LEVEL].back->colour = Colour(COLOUR_ROW_PRESSED);
        rows[ROW_LEVEL].starBack->colour = Colour(COLOUR_ROW_PRESSED);
    }
}

}
