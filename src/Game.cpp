#include "Game.h"

#include <GLES2/gl2.h>
#include <stdio.h>

#include "AppMain.h"
#include "Player.h"
#include "ToolTipManager.h"

extern bool g_bFlyCam;
extern FVec3 g_flyCamPos, g_flyCamDir;

void PrintNumber(int number, char* outText);
const char* GetLoc(int stringId, int locale);
namespace Menu {
class Page;
Page* GetPage(u32 layer);
void Flush(bool immediately, int layer);
void SetPage(Page* page, int layer);
void PushPage(Page* page, int layer, bool immediately);
void PopPage(int layer, bool immediately);
}
namespace AudioFX { void Load(ID sound); void Release(ID sound); }
namespace AppMain { void PauseAudio(); void SetInitialStickerOn(); }
namespace Resource { bool FacebookHasPublishPermissions(); int GetLocale(); }
namespace GameConfig { const char* GetAnalyticsReportCode(); }
class IntroStickers { public: ~IntroStickers(); void Render(); };

enum { SOUND_120 = 0x78 };

void Game::BeginLoad() {
    Reset();
    AppMain::SetRender2d(true);
}

/** Copies the costume boosts from the settings.
 *  ORIGINAL BEHAVIOR: the settings number the costumes in another order. */
void Game::PostSerialiseSyncConfigVars() {
    GetCostumeInfo(COSTUME_DEFAULT)->amounts[0] = config.costumeBoost[0];
    GetCostumeInfo(COSTUME_KANGAROO)->amounts[0] = config.costumeBoost[1];
    GetCostumeInfo(COSTUME_YETI)->amounts[0] = config.costumeBoost[2];
    GetCostumeInfo(COSTUME_PRINCESS)->amounts[0] = config.costumeBoost[3];
    GetCostumeInfo(COSTUME_FOOTBALLER)->amounts[0] = config.costumeBoost[4];
    GetCostumeInfo(COSTUME_HORSE_RIDER)->amounts[0] = config.costumeBoost[5];
    GetCostumeInfo(COSTUME_CROCODILE)->amounts[0] = config.costumeBoost[6];
    GetCostumeInfo(COSTUME_MAYAN)->amounts[0] = config.costumeBoost[7];
    GetCostumeInfo(COSTUME_SACKICORN)->amounts[0] = config.costumeBoost[8];
    GetCostumeInfo(COSTUME_AVIATOR)->amounts[0] = config.costumeBoost[9];
    GetCostumeInfo(COSTUME_SANTA)->amounts[0] = config.costumeBoost[10];
    GetCostumeInfo(COSTUME_OWL)->amounts[0] = config.costumeBoost[11];
    GetCostumeInfo(COSTUME_WOLF)->amounts[0] = config.costumeBoost[12];
}

void Game::SetIntroScreenActive(bool active) { introScreenActive = active; }
void Game::FlushToolTips() { AppMain::GetToolTipManager()->Flush(); }

void Game::Exit() {
    Menu::SetPage(0, 0);
    AudioFX::Release((AudioFX::ID)SOUND_120);
    if (introStickers) {
        delete introStickers;
        introStickers = 0;
    }
    if (world) {
        delete world;
        world = 0;
    }
    if (g_bFlyCam)
        g_bFlyCam = false;
}

void Game::AddToolTip(const char* text, int icon, AudioFX::ID sound) { AppMain::GetToolTipManager()->AddTip(text, icon, sound); }

/** Shows the three missions when the run begins, or the next message of the tutorial. */
void Game::ShowMissionOverlay() {
    PlayerState* state = AppMain::GetPlayerState();
    if (creditsActive)
        return;
    if ((world->tutorialActive & !AppMain::GetCreditsActive()) || !(state->progress & PROGRESS_TUTORIAL_DONE)) {
        if (Menu::GetPage(0) != (Menu::Page*)pausePage && Menu::GetPage(0) != (Menu::Page*)continuePage &&
            Menu::GetPage(0) != (Menu::Page*)tutorialPage && world->player->data.deathTicks <= 0)
            Menu::PushPage((Menu::Page*)tutorialPage, 0, true);
        return;
    }
    Menu::Page* tutorial = (Menu::Page*)tutorialPage;
    int tutorialMenuState = this->tutorialMenuState;
    if (tutorialMenuState == 0 || tutorialMenuState == 5) {
        if (Menu::GetPage(0) != tutorial)
            Menu::PushPage(tutorial, 0, true);
    }
    if (Menu::GetPage(0) == tutorial) {
        if (tutorialMenuState == 6) {
            Menu::PopPage(0, true);
            missionDisplayActive = true;
        }
        return;
    }
    if (Menu::GetPage(0) == (Menu::Page*)missionOverlay || missionDisplayActive)
        return;
    missionDisplayActive = true;
    if (missionOverlayTime == 0.0f)
        missionOverlayTime = 6.0f;
    if (!(missionOverlayTime > 0.35f) || isTutorialRun) {
        missionOverlayTime = 0.0f;
        return;
    }
    Menu::PushPage((Menu::Page*)missionOverlay, 0, missionOverlayTime != 6.0f);
}

int Game::GetCurrentMultiplier() { return multiplier; }

double Game::CalculateScore() {
    PlayerState* state = AppMain::GetPlayerState();
    double score = (double)state->RunStatFloat(STAT_DISTANCE) + state->runStats[STAT_BUBBLES_COLLECTED] * 2.5f;
    score += (float)bonusScore;
    return (float)multiplier * score;
}

bool Game::HasShownMissionDisplay() { return missionDisplayActive && Menu::GetPage(0) != (Menu::Page*)missionOverlay; }

void Game::SetPaused(bool pause, bool showMenu) {
    if (pause == true && !paused) {
        if (introScreenActive) {
            unknown27 = true;
            return;
        }
        if (postRaceScreenActive)
            return;
        if (world->player->data.unknownE0a || world->player->data.deathTicks > 0 || world->player->data.unknownE34 > 0.0f ||
            world->player->data.negativitronState == 1)
            return;
        AppMain::PauseAudio();
        AudioFX::Play((AudioFX::ID)0, 1.0f, 1.0f, false, false);
        if (Menu::GetPage(0) == (Menu::Page*)missionOverlay && missionOverlayTime > 0.35f)
            missionDisplayActive = false;
        if (Menu::GetPage(0) == (Menu::Page*)tutorialPage) {
            Menu::Flush(false, 0);
            Menu::Flush(false, 1);
        }
        if (showMenu == true) {
            if (creditsActive) {
                if (Menu::GetPage(0) == (Menu::Page*)pauseCreditsPage)
                    return;
                Menu::PushPage((Menu::Page*)pauseCreditsPage, 0, false);
            } else {
                Menu::PushPage((Menu::Page*)pausePage, 0, false);
            }
        }
    }
    startSpecials.unknown84 = false;
    paused = pause;
}

/** The first and the second boost that can be tapped are a shield. */
void Game::SetShieldPressableThroughSpecial(int special) {
    if ((special & ~1) == 2)
        shieldBubbles = shieldBubblesNeeded;
}

/** Statistics are not counted on the start screen, in the tutorial and in the credits. */
inline bool Game::IsCounting() {
    if (introScreenActive)
        return false;
    if (world->tutorialActive & !AppMain::GetCreditsActive())
        return false;
    return !creditsActive;
}

void Game::AddStat(int stat, int amount) {
    if (IsCounting())
        AppMain::GetPlayerState()->AddStat(stat, amount);
}

void Game::RenderFramePostMenu2D(PrimitiveBuffer* buffer) {}

void Game::RenderFrame3D() {
    if (g_bFlyCam) {
        AppMain::SetCameraFocus(g_flyCamPos + g_flyCamDir);
        AppMain::SetCameraPos(g_flyCamPos);
        AppMain::SetCameraFov(60.0f);
    } else {
        camera.Update();
    }
    world->Render(deltaTime);
}

void Game::RenderFrameShadowBuffer() { world->RenderShadowBuffer(); }

void Game::RenderFramePostCopy3D() {
    glDepthFunc(GL_LEQUAL);
    world->RenderAfterCopy(deltaTime);
    if (AppMain::GetPlayerState()->season != 1)
        introStickers->Render();
}

void Game::EndRun() {
    unknown8985 = false;
    world->player->DumpShield();
    world->player->DumpAllPickups();
    Game* game = AppMain::GetGame();
    game->specialActive[SPECIAL_SHIELD] = false;
    game->SetCurrentMultiplier();
    world->player->DeadlyTouch((DeathType)5);
    if (isTutorialRun) {
        AppMain::GetGame()->tutorialState = 0;
        ((Menu::InGameTutorial*)tutorialPage)->ResetTutorialValues();
    }
    missionDisplayActive = true;
}

Menu::InGameTutorial* Game::GetTutorialMenu() { return (Menu::InGameTutorial*)tutorialPage; }

void Game::SetStat(int stat, int value) { AppMain::GetPlayerState()->SetStat(stat, value); }

/** Keeps the best value of every statistic in a single run. */
void Game::UpdateStatsInOneGame() {
    if (!IsCounting())
        return;
    PlayerState* state = AppMain::GetPlayerState();
    for (int i = 0; i < STAT_COUNT; i++) {
        switch (GetPlayerStatDataType((PlayerStatType)i)) {
            case 0:
                if (state->bestStats[i].i < state->runStats[i])
                    state->bestStats[i].i = state->runStats[i];
                state->dirty = true;
                break;
            case 1:
                if (state->bestStats[i].f < (float&)state->runStats[i])
                    state->bestStats[i].f = (float&)state->runStats[i];
                state->dirty = true;
                break;
        }
    }
}

void Game::SetPostRaceScreenActive(bool active) { postRaceScreenActive = active; }
void Game::SetGameStart(bool start) { gameStart = start; }

/** Works out the score multiplier: missions, the boost for this run, Facebook, and every costume that is owned. */
void Game::SetCurrentMultiplier() {
    PlayerState* state = AppMain::GetPlayerState();
    multiplier = state->multiplier + state->multiplierBonus;
    if (specialActive[SPECIAL_MULTIPLIER])
        multiplier += 10;
    if (Resource::FacebookHasPublishPermissions() == true)
        multiplier += 5;
    int boost = 0;
    for (int i = 0; i < COSTUME_COUNT; i++)
        if (state->costumeOwned[i] & 1)
            boost += GetCostumeInfo((Costume)i)->GetMultiplier();
    multiplier += boost;
}

void Game::AddBubbles(u32 count) {
    if (world->player->data.unknownE0a)
        return;
    if (AppMain::GetTutorialActive())
        return;
    count <<= AppMain::GetPlayerState()->OwnsDoubleBubble();
    if (world->player->data.pickupTime[1] > 0.0f)
        AddStat(STAT_BUBBLES_BY_MAGNET, count);
    AppMain::GetPlayerState()->AddBubbles(count);
    runBubbles += count;
}

void Game::AddStat(int stat, u32 amount) {
    if (IsCounting())
        AppMain::GetPlayerState()->AddStat(stat, amount);
}

void Game::RemoveBubbles(u32 count) {
    if (world->player->data.unknownE0a)
        return;
    count <<= AppMain::GetPlayerState()->OwnsDoubleBubble();
    AppMain::GetPlayerState()->SpendBubbles(count);
    runBubbles -= count;
}

void Game::AddShieldBubbles(u32 count) {
    if (shieldBubbles < shieldBubblesNeeded)
        shieldBubbles += count;
    if (shieldBubbles > shieldBubblesNeeded)
        shieldBubbles = shieldBubblesNeeded;
}

void Game::AddStat(int stat, float amount) {
    if (IsCounting())
        AppMain::GetPlayerState()->AddStat(stat, amount);
}

void Game::AddDistance(float distance) {
    if (world->player->data.unknownE0a || creditsActive)
        return;
    AddStat(STAT_DISTANCE, distance);
    PlayerState* state = AppMain::GetPlayerState();
    if (state->TotalStatFloat(STAT_DISTANCE) >= 100000.0f && !(state->flags & FLAG_RAN_100000)) {
        state->flags |= FLAG_RAN_100000;
        state->dirty = true;
        state->SaveState();
    }
}

/** Begins again to count the time and distance with a pickup that was lost. */
void Game::DumpPickup(CostumePickup pickup, bool all) {
    if (all == true)
        AppMain::GetPlayerState()->SetStat(6, 0);
    switch (pickup) {
        case 0: AppMain::GetPlayerState()->SetStat(8, 0); break;
        case 1: AppMain::GetPlayerState()->SetStat(10, 0); break;
        case 2: AppMain::GetPlayerState()->SetStat(12, 0); break;
        case 3: AppMain::GetPlayerState()->SetStat(14, 0); break;
        case 4: AppMain::GetPlayerState()->SetStat(16, 0); break;
    }
}

void Game::StartCameraPickupPause() {
    world->pickupPauseTime = config.cameraPickupPauseTime;
    world->pickupPauseBlend = 0.0f;
}

bool Game::IsCameraPickupPauseActive() { return world->pickupPauseTime > 0.0f; }
void Game::SetStat(int stat, float value) { AppMain::GetPlayerState()->SetStat(stat, value); }
