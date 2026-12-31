#pragma once
#include "AppMain.h"
#include "Analytics.h"
#include "GameConfig.h"
#include "Screen.h"
#include "Vectormath.h"

class Texture;
class AudioSource;
namespace Menu { struct Poppit; }

/** The original compiled the menu pages together with AppMain.cpp, so small AppMain functions are inlined in them. These
    are the same functions, for the page files. */

namespace AppMain {
extern bool g_bInitialised, g_bLoaded, g_bHaveEntered, g_bScreenChangeRequested;
extern Screen *g_pCurrentScreen, *g_pPendingScreen;

void StartTransition();

inline float GetLogicalWidth() { return g_resolutionScalar * Resource::GetScreenWidth(); }
inline float GetLogicalHeight() { return g_resolutionScalar * Resource::GetScreenHeight(); }

extern int g_advertPurchaseCheck;
extern Vectormath::Aos::Matrix4 g_projectviewproj;
extern Texture* g_pLoadingTex;

/** Draws the spinning loading picture. */
inline void RenderLoadingTexture(FVec2 position, float size) {
    if (g_pLoadingTex) {
        int frame = Menu::g_menuColours.loadingFrame;
        g_pPrimBuffer->SetTexture(g_pLoadingTex);
        float u = ((frame >> 1) & 3) * 0.25f;
        float v = ((frame >> 4) & 7) * 0.125f;
        g_pPrimBuffer->AddQuadClipFast(FVec2(position.x - size, position.y - size), FVec2(position.x + size, position.y + size),
                                       FVec2(u, v), FVec2(u + 0.25f, v + 0.125f), 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff);
        Menu::g_menuColours.loadingFrame++;
    }
}
/** Whether the device is good enough for the glow and the refraction: these need the picture drawn to a texture first. */
inline bool GetEnableOffscreenRender() {
    int device = Resource::GetDevice();
    if (device < 11)
        return false;
    switch (device) {
        case 13:
        case 14:
        case 18:
            return false;
        default:
            return true;
    }
}

inline Menu::Poppit* GetPoppit() { return (Menu::Poppit*)g_pPoppit; }

inline Player* GetPlayer() { return g_pGame && g_pGame->world ? g_pGame->world->player : 0; }

/** Seconds that a costume pickup lasts. */
inline float GetPickupTime(int pickup, int level) {
    if (g_pGame)
        return g_pGame->config.pickupTime[pickup][level];
    return 0;
}

/** The smallest pack with at least this many bubbles; 0 and -1 if there is none. */
static inline const char* GetBubbleProduct(u32 bubbles, int& outPack) {
    static const u32 packValues[] = {10000, 30000, 50000, 100000, 250000, 500000};
    outPack = -1;
    u32 pack = 0;
    while (packValues[pack] < bubbles) {
        pack++;
        if (pack > 5)
            return 0;
    }
    outPack = pack;
    switch (pack) {
        case 0: return kProductBubblePack1String;
        case 1: return kProductBubblePack2String;
        case 2: return kProductBubblePack3String;
        case 3: return kProductBubblePack4String;
        case 4: return kProductBubblePack5String;
        case 5: return kProductBubblePack6String;
    }
    return 0;
}

/** Bubbles to skip a mission; each skip makes the next one dearer. */
inline int CalcSkipCost() {
    if (!g_pGame)
        return 1000;
    u32 cost = g_pGame->commerce.skipCostInitial + g_pGame->commerce.skipCostStep * g_playerState.skipCount;
    if (cost > (u32)g_pGame->commerce.skipCostMax)
        cost = g_pGame->commerce.skipCostMax;
    return cost;
}

/** Takes bubbles away, but never more than the player has. */
inline void SpendBubbles(u32 amount) {
    if (g_playerState.bubbles < amount)
        amount = g_playerState.bubbles;
    g_playerState.bubbles -= amount;
    g_playerState.bubblesSpent += amount;
    if (g_playerState.runStats[STAT_BUBBLES_SPENT] >= 0)
        g_playerState.runStats[STAT_BUBBLES_SPENT] += amount;
    if (g_playerState.stats[STAT_BUBBLES_SPENT] >= 0) {
        g_playerState.stats[STAT_BUBBLES_SPENT] += amount;
        g_playerState.dirty = true;
    }
    g_playerState.AddMissionStat(STAT_BUBBLES_SPENT, amount);
    g_playerState.dirty = true;
}

/** ORIGINAL BEHAVIOR: bought bubbles do not count for missions, unlike collected ones (PlayerState::AddBubbles). */
inline void AddBoughtBubbles(u32 amount) {
    g_playerState.bubbles += amount;
    g_playerState.bubblesCollected += amount;
    if (g_playerState.stats[STAT_BUBBLES_COLLECTED] >= 0)
        g_playerState.stats[STAT_BUBBLES_COLLECTED] += amount;
    if (g_playerState.bubblesCollected >= 1000000) {
        if (!(g_playerState.flags & FLAG_COLLECTED_1000000_BUBBLES)) {
            g_playerState.flags |= FLAG_COLLECTED_1000000_BUBBLES;
            g_playerState.dirty = true;
            g_playerState.SaveState();
        }
    }
    if (g_playerState.bubblesCollected >= 10000) {
        if (!(g_playerState.flags & FLAG_COLLECTED_10000_BUBBLES)) {
            g_playerState.flags |= FLAG_COLLECTED_10000_BUBBLES;
            g_playerState.dirty = true;
            g_playerState.SaveState();
        }
    }
}

void ExplicitAwardPurchase(const char* productId);
void RestoreProduct(const char* productId);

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

inline UpdateHandlerId GetUpdateHandler() {
    if (g_pCurrentScreen == g_pGame)
        return HANDLER_GAME;
    if (g_pCurrentScreen == (Screen*)g_pStickerBook)
        return HANDLER_STICKER_BOOK;
    return HANDLER_FRONT_END;
}
/** ORIGINAL BEHAVIOR: in the main menu the volume is set twice, and the second, louder one stays. */
inline void SetMusicVolume(float volume) {
    g_musicVolume = volume;
    if (GetUpdateHandler() == HANDLER_FRONT_END)
        AudioSetMusicVolume(volume * 0.25f);
    if (GetUpdateHandler() == HANDLER_STICKER_BOOK)
        AudioSetMusicVolume(g_musicVolume * 0.25f);
    else
        AudioSetMusicVolume(g_musicVolume * 0.75f);
}
inline void FacebookLogout() {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->world)
        g_pGame->world->FacebookLogout();
}

FVec2 TouchGetDragDelta(bool allowRear);
/** Whether a finger is inside a rectangle. */
inline bool TouchTestRect(const FVec2& position, const FVec2& size, FVec2* outPosition, bool allowRear) {
    FVec2 low = position;
    FVec2 high = position + size;
    low.x *= g_resolutionScalarRecip;
    low.y *= g_resolutionScalarRecip;
    high.x *= g_resolutionScalarRecip;
    high.y *= g_resolutionScalarRecip;
    for (int i = 0; i < 5; i++) {
        if (Resource::TouchGetActive(i) == true && (Resource::TouchIsRear(i) != true || allowRear == true)) {
            FVec2 touch = Resource::TouchGetPosition(i);
            if (touch.x >= low.x && touch.y >= low.y && touch.x < high.x && touch.y < high.y) {
                if (outPosition)
                    *outPosition = touch * g_resolutionScalar;
                return true;
            }
        }
    }
    return false;
}

inline const char* GetCurrentThemeString() {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame)
        return World::g_prefabQueueData.Text(World::g_prefabQueueData.themes[g_pGame->world->theme].name);
    return 0;
}
inline bool GetIsTutorialRun() { return g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->isTutorialRun; }

/** Every few purchases in the shop, an advert may be shown. */
inline void IncrementShopPurchaseForAdvertCheck() {
    Game* game = g_pGame;
    if (++g_advertPurchaseCheck >= game->config.advertDisplayShopTriggers) {
        g_advertPurchaseCheck = 0;
        g_bCanShowAdvert = true;
    }
}

/** Where a point of the level is on the screen. False if that is behind the camera. */
inline bool Project(const FVec3& point, FVec2& outPosition) {
    Vectormath::Aos::Vector4 result = Vectormath::Aos::TransformPoint(g_projectviewproj, point);
    if (!(result.GetZ() > 0.0f && result.GetW() > 0.0f))
        return false;
    outPosition.x = (result.GetX() / result.GetW() * 0.5f + 0.5f) * GetLogicalWidth();
    outPosition.y = (result.GetY() / result.GetW() * -0.5f + 0.5f) * GetLogicalHeight();
    return true;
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

/** Leaves for another screen; takes the pointer itself because it is read late. */
template <class T> inline void RequestScreen(T* const& screen) {
    StartTransition();
    g_pPendingScreen = (Screen*)screen;
    g_bScreenChangeRequested = true;
}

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

inline bool FacebookHasConnection() {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->world)
        return g_pGame->world->FacebookHasConnection();
    return false;
}
inline void SetPostRaceScreenActive(bool active) {
    if (IsGameScreen())
        g_pGame->SetPostRaceScreenActive(active);
}
inline void SetIntroScreenActive(bool active) {
    if (IsGameScreen())
        g_pGame->SetIntroScreenActive(active);
}
inline void SetGameStart(bool start) {
    if (IsGameScreen())
        g_pGame->SetGameStart(start);
}
}

#include "MenuPagesInline.h"
