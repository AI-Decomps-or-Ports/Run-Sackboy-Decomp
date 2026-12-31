#include "Game.h"

#include <GLES2/gl2.h>
#include <stdio.h>

#include "AppMain.h"
#include "IntroStickers.h"
#include "GameConfig.h"
#include "Hud.h"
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
namespace AppMain {
void PauseAudio();
void SetInitialStickerOn();
Analytics* GetAnalytics();
float GetLogicalHeight();
void AddWhiteOut(float amount);
float GetWhiteOut();
void AddAdvertTime(float seconds);
bool WasTouching();
bool HasBackBeenPressed();
bool TouchTestRect(const FVec2& position, const FVec2& size, FVec2* outPosition, bool allowHeld);
bool GetUsedHeart();
void SetUsedHeart(bool used);
void SetAdvertEvent(bool canShow);
void SetParticleScrollX(float scroll);
}
namespace Resource {
bool FacebookHasPublishPermissions();
int GetLocale();
u64 GetTime();
float GetTimeInSeconds(u64 time);
void ResetTouches();
}
namespace AsyncFile { int GetPendingCount(); }
void AudioStopMusic();
void AudioSetMusicVolume(float volume);

enum { SOUND_120 = 0x78 };

void Game::BeginLoad() {
    Reset();
    AppMain::SetRender2d(true);
}

/** One piece of the loading; true when everything is there. The first steps do nothing. */
bool Game::LoadStep(int step) {
    switch (step) {
        case 4: {
            AppMain::GetParticleSystem()->Reset();
            AppMain::GetParticleSystem()->SetAreaMin(FVec2(-10.0f, -0.25f));
            AppMain::GetParticleSystem()->SetAreaMax(FVec2(10.0f, 30.0f));
            GameConfig::CheckAdvertLocale();
            /* Asks the web server now and then. Only the settings are really asked for in the released game. */
            u64 now = Resource::GetTime();
            if (Resource::GetTimeInSeconds(now - configRequestTime) > 3600.0f) {
                configRequestTime = now;
                GameConfig::Request();
                return false;
            } else if (Resource::GetTimeInSeconds(now - catalogRequestTime) > 1740.0f) {
                catalogRequestTime = now;
                GameConfig::RequestAdvertCatalog();
                return false;
            } else if (Resource::GetTimeInSeconds(now - advertRequestTime) > 60.0f) {
                advertRequestTime = now;
                GameConfig::RequestAdvert();
            }
            break;
        }
        case 5:
            AppMain::ReleaseFeTex();
            AudioStopMusic();
            config.SerialiseIn("Config/Game.txt");
            GameConfig::ProcessSerialiseObject(&config, 1);
            PostSerialiseSyncConfigVars();
            break;
        case 6:
            commerce.SerialiseIn("Config/Commerce.txt");
            GameConfig::ProcessSerialiseObject(&commerce, 7);
            break;
        case 7:
            AppMain::CheckSeason();
            break;
        case 8:
            AudioFX::Load((AudioFX::ID)SOUND_120);
            break;
        case 9:
            world = new World(this);
            break;
        case 10:
            introStickers = new IntroStickers();
            break;
        case 11:
            AudioSetMusicVolume(AppMain::GetMusicVolume() * 0.75f);
            break;
    }
    if (step >= 12) {
        world->CheckParallaxTextures();
        if (AsyncFile::GetPendingCount() == 0) {
            timeError = 0.0f;
            return true;
        }
    }
    return false;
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

void Game::Enter() {
    AppMain::SetCameraUp(FVec3(0.0f, 1.0f, 0.0f));
    AppMain::SetCameraPos(FVec3(0.0f, 7.5f, 5.0f));
    AppMain::SetCameraFocus(FVec3(0.0f, 6.5f, -5.0f));
    camera.focus = config.cameraFocus;
    camera.position = config.cameraPos;
    camera.fovY = config.cameraFovY;
    Menu::SetPage(0, 0);
    timeError = 0.0f;
    continuePage.unknown2b81 = true;
    introScreenActive = true;
    Menu::PushPage((Menu::Page*)&introScreenPage, 0, false);
    PlayerState* state = AppMain::GetPlayerState();
    canHeadStart = !(world->tutorialActive & !AppMain::GetCreditsActive());
    unknown35 = false;
    unknown39 = false;
    unknown38 = false;
    AppMain::GetTether()->SetPhysics(-0.00001f, 0.3f, 0.1f, 0.91f);
    isTutorialRun = !(state->progress & PROGRESS_TUTORIAL_DONE);
    startSpecials.Init();
    missionOverlay.timeLeft = 6.0f;
    unknown4b0 = 0;
    startSpecials.selected = -1;
    specialPressTime = 0;
    AppMain::GetToolTipManager()->Flush();
    shieldBubblesNeeded = state->progress & 0x2000010 ? commerce.shieldPriceNormal : commerce.shieldPriceEasyPrefab;
    tutorialPage.lastState = 0;
    Menu::InGameTutorial* tutorial = (Menu::InGameTutorial*)&tutorialPage;
    tutorial->ResetTutorialValues();
    tutorial->tickNum[0] = config.tutorialTickNum;
    tutorial->tickNum[1] = config.tutorialTapJumpTickNum;
    tutorial->tickNum[2] = config.tutorialHoldJumpTickNum;
    tutorial->tickNum[3] = config.tutorialSpikesTickNum;
    tutorial->tickNum[4] = config.tutorialTrundleTickNum;
    tutorial->tickNum[5] = config.tutorialDashTickNum;
    if (state->season == 1)
        AppMain::AddSnow(100, 0.0f, 2.5f);
}

void Game::Reset() {
    PlayerState* state = AppMain::GetPlayerState();
    continuePage.bestScore.i = state->bestStats[STAT_SCORE].i;
    unknown27 = true;
    runTime = 0.0f;
    frameCount = 0;
    runBubbles = 0;
    shieldBubbles = 0;
    score = 0;
    bonusScore = 0;
    continuesUsed = 0;
    for (int i = 0; i < SPECIAL_COUNT; i++)
        SetSpecial(i, false);
    missionDisplayActive = false;
    unknown2c = false;
    deltaTime = 1.0f / 60.0f;
    AppMain::SetWhiteOut(0.0f);
    unknown3dc = 1.0f;
    unknown3e0 = true;
    unknown3e4 = 0.9f;
    unknown3e8 = true;
    unknown3e9 = true;
    unknown3d4 = 0;
    unknown3d8 = 0;
    state->ResetRunStats();
    state->missions.ResetInOneGame();
int costume = -1; if (state->costumeWorn[0] == state->costumeWorn[1] && state->costumeWorn[0] == state->costumeWorn[2]) costume = state->costumeWorn[0];    SetStat(STAT_WHOLE_COSTUME, costume);
    SetStat(STAT_BEAT_BEST_SCORE, 0);
    SetStat(-1, 0);
    SetStat(-4, 0);
    SetStat(-5, 0);
    SetStat(-10, 0);
    SetStat(-11, state->stats[STAT_BUBBLES_SPENT]);
    int parts = 0;
    int costumes = 0;
    for (int i = 1; i < COSTUME_COUNT; i++) {
for (int part=0;part<3;part++) if (state->costumeOwned[i] & 1 << part) parts++; if ((state->costumeOwned[i] & 7) == 7) costumes++;    }
    SetStat(STAT_COSTUME_PARTS, parts);
    SetStat(STAT_COSTUMES, costumes);
    state->CheckStickerCounts();
}

/** The boost that was pressed grows and flies up. */
void Game::RenderPostSpecialsSelection2D(PrimitiveBuffer* buffer) {
    if (startSpecials.timer <= 0)
        return;
    u32 colour = ~0u;
    if ((startSpecials.timer & 0xff) == 0) {
        Hud::AddScaledSprite((Hud::Image)42, buffer, startSpecials.pressedPosition.x, startSpecials.pressedPosition.y,
                             1.0f, 1.0f, true, ~0u);
    } else {
        startSpecials.pressedTime += 1.0f / 60.0f;
        if (startSpecials.pressedTime > 0.25f) {
            startSpecials.timer -= 8;
            if (startSpecials.timer < 0)
                startSpecials.timer = 0;
            startSpecials.pressedScale *= 1.025f;
        } else {
            startSpecials.pressedScale *= 1.0125f;
        }
        startSpecials.pressedPosition.y += startSpecials.pressedScale * -4.0f;
        colour = startSpecials.timer << 24 | 0xffffff;
    }
    Hud::AddScaledSprite((Hud::Image)startSpecials.slots[startSpecials.selected].image, buffer,
                         startSpecials.pressedPosition.x, startSpecials.pressedPosition.y, startSpecials.pressedScale,
                         startSpecials.pressedScale, true, colour);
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
        if (Menu::GetPage(0) != (Menu::Page*)&pausePage && Menu::GetPage(0) != (Menu::Page*)&continuePage &&
            Menu::GetPage(0) != (Menu::Page*)&tutorialPage && world->player->data.deathTicks <= 0)
            Menu::PushPage((Menu::Page*)&tutorialPage, 0, true);
        return;
    }
    Menu::Page* tutorial = (Menu::Page*)&tutorialPage;
    int tutorialMenuState = tutorialPage.state;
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
    if (Menu::GetPage(0) == (Menu::Page*)&missionOverlay || missionDisplayActive)
        return;
    missionDisplayActive = true;
    if (missionOverlay.timeLeft == 0.0f)
        missionOverlay.timeLeft = 6.0f;
    if (!(missionOverlay.timeLeft > 0.35f) || isTutorialRun) {
        missionOverlay.timeLeft = 0.0f;
        return;
    }
    Menu::PushPage((Menu::Page*)&missionOverlay, 0, missionOverlay.timeLeft != 6.0f);
}

int Game::GetCurrentMultiplier() { return multiplier; }

double Game::CalculateScore() {
    PlayerState* state = AppMain::GetPlayerState();
    double result = state->runStats[STAT_BUBBLES_COLLECTED] * 2.5f;
    float scale = multiplier;
    result += state->RunStatFloat(STAT_DISTANCE);
    result += (float)bonusScore;
    return scale * result;
}

bool Game::HasShownMissionDisplay() { return missionDisplayActive && Menu::GetPage(0) != (Menu::Page*)&missionOverlay; }

void Game::SetPaused(bool pause, bool showMenu) {
    if (pause == true && !paused) {
        if (introScreenActive) {
            unknown27 = true;
            return;
        }
        if (postRaceScreenActive)
            return;
        if (world->player->data.unknownE0a || world->player->data.deathTicks > 0 || world->player->data.spawnTime > 0.0f ||
            world->player->data.negativitronState == 1)
            return;
        AppMain::PauseAudio();
        AudioFX::Play((AudioFX::ID)0, 1.0f, 1.0f, false, false);
        if (Menu::GetPage(0) == (Menu::Page*)&missionOverlay && missionOverlay.timeLeft > 0.35f)
            missionDisplayActive = false;
        if (Menu::GetPage(0) == (Menu::Page*)&tutorialPage) {
            Menu::Flush(false, 0);
            Menu::Flush(false, 1);
        }
        if (showMenu == true) {
            if (creditsActive) {
                if (Menu::GetPage(0) == (Menu::Page*)&pauseCreditsPage)
                    return;
                Menu::PushPage((Menu::Page*)&pauseCreditsPage, 0, false);
            } else {
                Menu::PushPage((Menu::Page*)&pausePage, 0, false);
            }
        }
    }
    startSpecials.opensShop = false;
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
    continuePage.unknown2b81 = false;
    world->player->DumpShield();
    world->player->DumpAllPickups();
    Game* game = AppMain::GetGame();
    game->specialActive[SPECIAL_SHIELD] = false;
    game->SetCurrentMultiplier();
    world->player->DeadlyTouch((DeathType)5);
    if (isTutorialRun) {
        AppMain::GetGame()->tutorialPage.lastState = 0;
        ((Menu::InGameTutorial*)&tutorialPage)->ResetTutorialValues();
    }
    missionDisplayActive = true;
}

Menu::InGameTutorial* Game::GetTutorialMenu() { return (Menu::InGameTutorial*)&tutorialPage; }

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

/** Takes a boost for this run into use, or ends it. */
void Game::SetSpecialActive(int special, bool active) {
    if (active == true) {
        AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)5, GameConfig::GetAnalyticsReportCode());
        AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)3, "Game");
        switch (special) {
            case SPECIAL_MULTIPLIER:
                AppMain::GetAnalytics()->SendEvent((AnalyticsTracker)1, "Shoppit", "Boosts", "+10 Multiplier", 1);
                break;
            case SPECIAL_SHIELD:
                if (!(AppMain::GetPlayerState()->purchases & PURCHASE_AUTO_SHIELD))
                    AppMain::GetAnalytics()->SendEvent((AnalyticsTracker)1, "Shoppit", "Boosts", "Auto Shield", 1);
                break;
            case SPECIAL_HEAD_START:
                AppMain::GetAnalytics()->SendEvent((AnalyticsTracker)1, "Shoppit", "Boosts", "Head Start (Avalonia)", 1);
                unknown38 = true;
                break;
            case SPECIAL_MEGA_HEAD_START:
                AppMain::GetAnalytics()->SendEvent((AnalyticsTracker)1, "Shoppit", "Boosts", "Mega Head Start (Canyons)", 1);
                unknown38 = true;
                break;
            case SPECIAL_BLUE_BUBBLES:
                AppMain::GetAnalytics()->SendEvent((AnalyticsTracker)1, "Shoppit", "Boosts", "Blue Bubbles", 1);
                world->UpgradeAllBubbles();
                break;
            case SPECIAL_MORE_PRIZES: {
                int stickers = AppMain::GetPlayerState()->stats[STAT_STICKERS];
                int stickers98 = AppMain::GetPlayerState()->stats[98];
                if (!(AppMain::GetPlayerState()->purchases & PURCHASE_INITIAL_STICKER) && stickers - stickers98 < 64) {
                    AppMain::GetPlayerState()->purchases |= PURCHASE_INITIAL_STICKER;
                    AppMain::SetInitialStickerOn();
                }
                break;
            }
            case SPECIAL_MISSILE_JAMMER:
                AppMain::GetAnalytics()->SendEvent((AnalyticsTracker)1, "Shoppit", "Boosts", "Missile Jammer", 1);
                AppMain::GetPlayerState()->stats[STAT_JAMMER_OFFERS] = 3;
                AppMain::GetPlayerState()->dirty = true;
                break;
        }
        SetShieldPressableThroughSpecial(special);
    }
    SetSpecial(special, active);
}

/** Counts that a boost was used, by the number of its picture. */
void Game::AddSpecialStatThroughImage(int image) {
    switch (image) {
        case 147: AppMain::GetGame()->AddStat(41, 1); break;
        case 148: AppMain::GetGame()->AddStat(42, 1); break;
        case 149: AppMain::GetGame()->AddStat(43, 1); break;
        case 150: AppMain::GetGame()->AddStat(44, 1); break;
        case 151: AppMain::GetGame()->AddStat(45, 1); break;
        case 152: AppMain::GetGame()->AddStat(47, 1); break;
    }
    AppMain::GetGame()->AddStat(48, 1);
}

/** Counts the time played, also apart for running, vehicles and the costume pickups. */
void Game::AddTime(float time) {
    if (world->player->data.unknownE0a || creditsActive)
        return;
    AddStat(0, time);
    Player* player = world->player;
    if (player->data.unknownE0e) {
        AddStat(3, time);
        AddStat(4, time);
    }
    if (player->data.pickupCount > 0.0f) {
        AddStat(5, time);
        AddStat(6, time);
        /* ORIGINAL BEHAVIOR: the statistics of the pickups overlap; DumpPickup shows that each has two of its own. */
        for (int i = 0; i < 4; i++)
            if (player->data.pickupTime[i] > 0.0f) {
                AddStat(7 + i, time);
                AddStat(8 + i, time);
            }
    }
    AddStat(1, time);
    AddStat(2, time);
    PlayerState* state = AppMain::GetPlayerState();
    if (state->TotalStatFloat(1) >= 3600.0f && !(state->flags & FLAG_PLAYED_AN_HOUR)) {
        state->flags |= FLAG_PLAYED_AN_HOUR;
        state->dirty = true;
        state->SaveState();
    }
}

/** The part of Menu::Continue that is set from here. */
struct ContinuePage {
    UNKNOWN(0x0, 0xeec);
    int score;               /* 0xeec */
    UNKNOWN(0xef0, 0x1c1d);
    bool unknown1c1d;        /* 0x1c1d */

    void SetScore(int newScore) {
        unknown1c1d = false;
        score = newScore;
    }
};

/** The boosts that begin with a flight to a later part of the level. */
inline bool Game::HasHeadStart() { return specialActive[SPECIAL_HEAD_START] | specialActive[SPECIAL_MEGA_HEAD_START]; }

/** The pause button, the shield button, the run itself, the score and the missions. */
void Game::UpdateFrame(float time) {
    Player* player = AppMain::GetPlayer();
    PlayerState* state = AppMain::GetPlayerState();
    float height = AppMain::GetLogicalHeight();
    if (introScreenActive) {
        running = false;
        AppMain::GetToolTipManager()->Update(time);
    } else if (paused || player->data.unknownE0a) {
        running = false;
        if (player->data.deathTicks > 0 || player->data.unknownE0a)
            AppMain::AddWhiteOut(time * -2.0f);
        if (Menu::GetPage(0) == (Menu::Page*)(continuePage.unknown_0 + 0x44))
            AppMain::GetToolTipManager()->Update(time);
    } else {
        AppMain::AddAdvertTime(time);
        running = true;
        if (HasShownMissionDisplay())
            AppMain::GetToolTipManager()->Update(time);
        if (player->data.runTime < 3.0f && HasHeadStart() && !unknown35) {
            AppMain::AddWhiteOut(time * 0.4f);
            if (AppMain::GetWhiteOut() >= 1.0f)
                unknown35 = true;
        } else {
            AppMain::AddWhiteOut(time * -2.0f);
        }
        /* The pause button is in the top left corner, and bigger on screens with small pixels. */
        float buttonSize = (displayDensity - 1.0f) * 25.6f + 128.0f;
        float smallest = Hud::GetImageWidth((Hud::Image)2) * 1.1f;
        if (buttonSize < smallest)
            buttonSize = smallest;
        if ((!AppMain::WasTouching() &&
             AppMain::TouchTestRect(FVec2(buttonSize * -0.5f + 64.0f, buttonSize * -0.5f + 64.0f), FVec2(buttonSize, buttonSize), 0, false)) ||
            AppMain::HasBackBeenPressed() == true) {
            if (!unknown27 && !startSpecials.opensShop)
                SetPaused(true, true);
        } else {
            unknown27 = false;
            if (player->data.runTime < 3.0f && !(world->tutorialActive & !AppMain::GetCreditsActive()) &&
                player->data.shieldTime == 0.0f && !player->data.unknownE0a && player->data.deathTicks <= 0) {
                /* The shield button is in the bottom left corner. */
                bool touched = AppMain::TouchTestRect(FVec2(0.0f, height - 160.0f), FVec2(160.0f, 160.0f), 0, false);
                if (touched == true && !startSpecials.opensShop) {
                    if (!(HasHeadStart() && !unknown35)) {
                        Resource::ResetTouches();
                        if (shieldBubbles >= shieldBubblesNeeded) {
                            if (shieldBubblesNeeded == commerce.shieldPriceEasyPrefab) {
                                state->progress |= PROGRESS_USED_SHIELD;
                                state->dirty = true;
                                shieldBubblesNeeded = commerce.shieldPriceNormal;
                            } else {
                                shieldBubblesNeeded = (u32)(shieldBubblesNeeded * 1.5f);
                            }
                            player->CollectShield();
                            shieldBubbles = 0;
                        }
                    }
                } else if (startSpecials.opensShop) {
                    if (Menu::GetPage(0) == (Menu::Page*)&pausePage)
                        startSpecials.opensShop = false;
                }
            }
        }
    }
    if ((g_bFlyCam && !paused) || (!paused && IsCameraPickupPauseActive())) {
        if (IsCameraPickupPauseActive()) {
            world->UpdateCameraPickupPause(1.0f / 60.0f);
            player->AdvanceAnimation(time);
            AppMain::SetParticleScrollX(0.0f);
        }
    } else if (!paused) {
        deltaTime = time;
        timeError += time;
        timeError -= 1.0f / 60.0f;
        if (!introScreenActive)
            runTime += 1.0f / 60.0f;
        frameCount++;
        float moved = world->Update(1.0f / 60.0f);
        introStickers->Update(1.0f / 60.0f, gameStart);
        float scroll = 0.0f - moved;
        if (unknown2c) {
            if (AppMain::GetUsedHeart() == true) {
                AppMain::SetUsedHeart(false);
                unknown2c = false;
                world->UseContinue(false);
                continuesUsed++;
                player->CollectShieldAfterUsingHeart();
                if ((u32)state->stats[STAT_HEARTS_USED] >= 10 && !(state->flags & FLAG_USED_10_HEARTS)) {
                    state->flags |= FLAG_USED_10_HEARTS;
                    state->dirty = true;
                    state->SaveState();
                }
            }
        } else {
            int oldScore = score;
            score = (int)CalculateScore();
            if (score - oldScore > 0)
                AddStat(STAT_SCORE, score - oldScore);
            if ((u32)score > (u32)state->bestStats[STAT_SCORE].i) {
                SetStat(STAT_BEAT_BEST_SCORE, 1);
                AppMain::SetAdvertEvent(true);
            }
            if (player->data.unknownE0a) {
                if (paused)
                    return;
                if ((world->tutorialActive & !AppMain::GetCreditsActive()) && player->data.deathType != 5) {
                    unknown2c = false;
                    world->ResetTutorial();
                    world->UseContinue(false);
                } else {
                    *(bool*)&continuePage.unknown_0[0x1c1d] = false;
                    *(int*)&continuePage.unknown_0[0xeec] = score;
                    AppMain::GetToolTipManager()->Flush();
                    Menu::PushPage((Menu::Page*)&continuePage, 0, false);
                    unknown2c = true;
                }
                return;
            }
        }
        AppMain::SetParticleScrollX(scroll);
    }
    if (player->data.unknownE0a || (world->tutorialActive & !AppMain::GetCreditsActive()))
        return;
    UpdateStatsInOneGame();
    UpdateMission(true);
}
