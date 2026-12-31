/* AppMain: which screen is shown, pausing, the run and the transitions between screens. */
#include "AppMain.h"
#include "Player.h"

void LoadLocaleStrings(const char* path);
namespace GameConfig { void Init(); }
namespace Menu { class Page; Page* GetPage(u32 layer); void ClearState(); void Flush(bool immediately, int layer); }
namespace Resource {
void Init();
void UpdateLocale();
void FacebookResetScore();
const char* GetUniqueDeviceID();
}

namespace AppMain {

UpdateHandlerId GetUpdateHandler() {
    if (g_pCurrentScreen == g_pGame)
        return HANDLER_GAME;
    if (g_pCurrentScreen == (Screen*)g_pStickerBook)
        return HANDLER_STICKER_BOOK;
    return HANDLER_FRONT_END;
}

/** ORIGINAL BEHAVIOR: in the main menu the volume is set twice, and the second, louder one stays. */
void SetMusicVolume(float volume) {
    g_musicVolume = volume;
    if (GetUpdateHandler() == HANDLER_FRONT_END)
        AudioSetMusicVolume(volume * 0.25f);
    if (GetUpdateHandler() == HANDLER_STICKER_BOOK)
        AudioSetMusicVolume(g_musicVolume * 0.25f);
    else
        AudioSetMusicVolume(g_musicVolume * 0.75f);
}

/** Begins the change to another screen. */
void SetUpdateHandler(UpdateHandlerId handler) {
    if (handler == HANDLER_FRONT_END) {
        g_playerState.SaveState();
        StartTransition();
        g_pPendingScreen = g_pFrontEnd;
        g_bScreenChangeRequested = true;
    } else {
        StartTransition();
        if (handler == HANDLER_GAME) {
            g_pPendingScreen = g_pGame;
            g_bScreenChangeRequested = true;
        } else if (handler == HANDLER_STICKER_BOOK) {
            g_pPendingScreen = (Screen*)g_pStickerBook;
            g_bScreenChangeRequested = true;
        }
    }
}

/** Starts a new save game and goes into the tutorial. */
void Reset() {
    PlayerState::Settings settings = g_playerState.settings;
    Resource::FacebookResetScore();
    World::g_bHardMode = false;
    g_playerState.Reset();
    g_playerState.settings = settings;
    g_playerState.SaveState();
    StartTransition();
    g_pPendingScreen = g_pGame;
    g_bScreenChangeRequested = true;
}

void Initialise() {
    g_initStep = 0;
    g_loadStep = 0;
    g_bLoaded = false;
    g_bInitialised = false;
    g_bResourceReady = false;
    Resource::Init();
    AudioManager::g_audioManager.Init();
    LoadLocaleStrings("Config/LocaleStrings");
    Resource::UpdateLocale();
    g_playerState.LoadState();
    g_analytics.MasterSwitch(g_playerState.analyticsOn);
    GameConfig::Init();
}

void LoadPlayerState() {
    g_playerState.LoadState();
    g_analytics.MasterSwitch(g_playerState.analyticsOn);
}

void ResetGameState() { g_pGame->world->SetTutorialActive(!(g_playerState.progress & PROGRESS_TUTORIAL_DONE)); }

void ResetDeviceID() {
    const char* id = Resource::GetUniqueDeviceID();
    memset(g_playerState.deviceId, 0, sizeof(g_playerState.deviceId));
    memcpy(g_playerState.deviceId, id, strlen(id) + 1);
    g_playerState.dirty = true;
}

Player* GetPlayer() {
    if (!g_pGame || !g_pGame->world)
        return 0;
    return g_pGame->world->player;
}

void CollectShield() { GetPlayer()->CollectShield(); }

void SetPaused(bool pause) {
    if (g_bInitialised && g_bLoaded && g_bHaveEntered && g_pCurrentScreen && g_pCurrentScreen == g_pGame)
        g_pGame->SetPaused(pause, true);
}

/** The app goes to the background: pauses the run, or as soon as that is possible after a Save-Me Heart, probably. */
void EnterBackgroundState() {
    if (GetPlayer() && GetPlayer()->data.unknownE34 > 0.0f)
        g_bAttemptPause = true;
    SetPaused(true);
}

void ResumeAudio() {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->paused)
        return;
    AudioManager::g_audioManager.Resume();
    AudioResumeMusic();
}

bool GetPaused() { return g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->paused; }

const char* GetCurrentThemeString() {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame)
        return (const char*)World::g_prefabQueueData.themes[g_pGame->world->theme].name + (u32)World::g_prefabQueueData.text;
    return 0;
}

bool GetIsTutorialRun() { return g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->isTutorialRun; }
bool GetPostRaceScreensActive() { return g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->postRaceScreenActive; }

void SetIntroScreenActive(bool active) {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame)
        g_pGame->SetIntroScreenActive(active);
}

void SetPostRaceScreenActive(bool active) {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame)
        g_pGame->SetPostRaceScreenActive(active);
}

void SetGameStart(bool start) {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame)
        g_pGame->SetGameStart(start);
}

bool GetGameStart() { return g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->gameStart; }
bool GetGameRunning() { return g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->running; }

/** Ends the run, or the credits. */
void EndRun() {
    if (g_pGame->creditsActive) {
        g_pGame->creditsActive = false;
        StartTransition();
        g_pPendingScreen = g_pGame;
        g_bScreenChangeRequested = true;
    } else if (g_pCurrentScreen && g_pCurrentScreen == g_pGame) {
        g_pGame->EndRun();
    }
}

void SetRunAgainMode(bool again) {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame)
        g_pGame->runAgainMode = again;
}

void BeginThemeMusic() {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame)
        g_pGame->world->BeginThemeMusic();
}

/** ORIGINAL BEHAVIOR: unlike its neighbours this only checks that there is a screen, not that it is the run. */
void UpdateMission(bool unknown) {
    if (g_pCurrentScreen)
        g_pGame->UpdateMission(unknown);
}

void SetEndRun() {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame)
        g_pGame->SetStat(-1, 1);
}

void SetFacebookLeaderboardsNeedUpdating() {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->world)
        g_pGame->world->SetLeaderboardNeedsUpdating();
}

void FacebookLogout() {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->world)
        g_pGame->world->FacebookLogout();
}

bool FacebookHasConnection() {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->world)
        return g_pGame->world->FacebookHasConnection();
    return false;
}

bool FacebookHasPermissions() {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->world)
        return g_pGame->world->FacebookHasPermissions();
    return false;
}

/** Notes that the device's back button was pressed. Returns whether the app may close. */
bool PressBack() {
    g_bBackPressed = true;
    return !Menu::GetPage(1) && g_bBackCanQuit;
}

bool HasBackBeenPressed() {
    if (g_bBackPressed) {
        g_bBackPressed = false;
        return true;
    }
    return false;
}

/** Drops everything on screen and goes back to the main menu. */
void AbortAll() {
    g_bAbortFlag = false;
    Menu::ClearState();
    Menu::Flush(true, 0);
    Menu::Flush(true, 1);
    g_playerState.SaveState();
    StartTransition();
    g_pPendingScreen = g_pFrontEnd;
    g_bScreenChangeRequested = true;
}

}  // namespace AppMain
