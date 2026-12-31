#pragma once
#include "AppMain.h"
#include "Analytics.h"

class Texture;
namespace Menu { struct Poppit; }
namespace GameConfig { const char* GetAnalyticsReportCode(); }

/** The original compiled the menu pages together with AppMain.cpp, so small AppMain functions are inlined in them. These
    are the same functions, for the page files. */



void AudioResumeMusic();

namespace Resource {
int GetScreenWidth();
int GetScreenHeight();
int GetLocale();
bool FacebookHasPublishPermissions();
void FacebookResetScore();
int IapFindProduct(const char* id);
bool IapRequestPurchase(int product);
bool IapPurchaseSucceeded();
bool IapPurchaseFailed();
bool IapPurchaseCancelled();
void IapResetPurchase();
const char* IapGetLastProduct();
}
const char* GetLoc(int stringId, int locale);
int FindLocale(const char* code, bool unknown1, bool unknown2);

namespace AudioFX { void Play(ID sound, float volume, float pitch, bool loop, bool unknown); }

namespace AppMain {
extern bool g_bInitialised, g_bLoaded, g_bHaveEntered, g_bScreenChangeRequested;
extern Screen *g_pCurrentScreen, *g_pPendingScreen;

void StartTransition();

inline float GetLogicalWidth() { return g_resolutionScalar * Resource::GetScreenWidth(); }
inline float GetLogicalHeight() { return g_resolutionScalar * Resource::GetScreenHeight(); }

extern int g_advertPurchaseCheck;
extern Texture* g_pLoadingTex;

inline Menu::Poppit* GetPoppit() { return (Menu::Poppit*)g_pPoppit; }

inline Player* GetPlayer() { return g_pGame && g_pGame->world ? g_pGame->world->player : 0; }

/* Tell the main menu what Sackboy has to show. */
inline void TriggerCostumeNewBody() {
    if (g_pFrontEnd)
        g_pFrontEnd->costumeNewBody = true;
}
inline void TriggerPurchaseNewCostume() {
    if (g_pFrontEnd)
        g_pFrontEnd->purchaseNewCostume = true;
}
inline void TriggerPurchaseSucceeded() {
    if (g_pFrontEnd)
        g_pFrontEnd->purchaseSucceeded = true;
}
inline void TriggerPurchaseFailed() {
    if (g_pFrontEnd)
        g_pFrontEnd->purchaseFailed = true;
}
inline void TriggerUpgradeMagnet() {
    if (g_pFrontEnd)
        g_pFrontEnd->upgradeMagnet = true;
}
inline void TriggerUpgradeGlider() {
    if (g_pFrontEnd)
        g_pFrontEnd->upgradeGlider = true;
}
inline void TriggerUpgradeJetpack() {
    if (g_pFrontEnd)
        g_pFrontEnd->upgradeJetpack = true;
}
inline void SetCustomScreenActive(bool active) {
    if (g_pFrontEnd)
        g_pFrontEnd->customScreenActive = active;
}

/** Every few purchases in the shop, an advert may be shown. */
inline void IncrementShopPurchaseForAdvertCheck() {
    Game* game = g_pGame;
    if (++g_advertPurchaseCheck >= game->config.advertDisplayShopTriggers) {
        g_advertPurchaseCheck = 0;
        g_bCanShowAdvert = true;
    }
}

inline bool IsGameScreen() { return g_pCurrentScreen && g_pCurrentScreen == g_pGame; }
inline bool GetPaused() { return IsGameScreen() && g_pGame->paused; }

inline void SetPaused(bool paused) {
    if (g_bInitialised && g_bLoaded && g_bHaveEntered && g_pCurrentScreen) {
        if (g_pCurrentScreen == g_pGame)
            g_pGame->SetPaused(paused, true);
    }
}

inline void ResumeAudio() {
    if (!GetPaused()) {
        AudioManager::g_audioManager.Resume();
        AudioResumeMusic();
    }
}
inline void StopAudio() { AudioManager::g_audioManager.Stop(); }


/** Ends the run; the credits are left by starting the game screen again. */
inline void EndRun() {
    if (g_pGame->creditsActive) {
        g_pGame->creditsActive = false;
        StartTransition();
        g_pPendingScreen = g_pGame;
        g_bScreenChangeRequested = true;
    } else if (IsGameScreen()) {
        g_pGame->EndRun();
    }
}
}
