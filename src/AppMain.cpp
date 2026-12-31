/* AppMain: everything that belongs to the app as a whole, in the order of the original file. That file also contained the
 * menu pages. */
#include "AppMain.h"
#include "Font.h"
#include "FreeTypeFont.h"
#include "GameConfig.h"
#include "GenericMesh.h"
#include "Hud.h"
#include "Matrix44.h"
#include "ParamTable.h"
#include "Particle.h"
#include "Player.h"
#include "Poppit.h"
#include "PostEffects.h"
#include "Prefab.h"
#include "PrimitiveBuffer.h"
#include "Tether.h"
#include "Texture.h"
#include "ToolTipManager.h"

#include <GLES2/gl2.h>
#include <string.h>

int GetCachedLocalesFormatDecMark();
void LoadLocaleStrings(const char* path);
namespace Menu {
class Page;
Page* GetPage(u32 layer);
void ClearState();
void Flush(bool immediately, int layer);
void UpdateLayout();
int UpdatePage(float deltaTime, u32 layer);
void RenderPage(PrimitiveBuffer* buffer, u32 layer);
}
namespace Resource {
void Init();
void SetSearchPath(const char* path);
void UpdateLocale();
void FacebookResetScore();
const char* GetUniqueDeviceID();
bool IsInternetAvailable();
bool IapAvailable();
void ShowSystemNoInternet();
void ShowSystemIapUnavailable();
void ShowSystemIapNoProductData();
void ShowSystemGenericIapError();
int GetScreenWidth();
int GetScreenHeight();
int GetDepthTextureIndex();
void SetPrimaryFramebuffer();
int IapFindProduct(const char* id);
const char* IapGetProductPriceString(int product);
void Close();
float GetTimeElapsed();
Texture* LoadAtlas(const char* path);
Texture* LoadCubeMap(const char* path);
bool TouchGetActive(int touch);
FVec2 TouchGetPosition(int touch);
FVec2 TouchGetDragDelta(int touch);
bool TouchIsRear(int touch);
int GetMaxTouch();
int OneSecondInTicks();
}

namespace AppMain {
bool InitialiseStep(int& step);
void EndTransition();
void UpdateTransition();
void RenderTransition(PrimitiveBuffer* buffer);
void Render3D(bool renderScreen);
int GetTransitionTicks();
extern Vectormath::Aos::Matrix4 g_worldviewproj, g_projectviewproj, g_world;
extern PrimitiveBuffer* g_pPrimBufferCopy;
extern Texture *g_pParticleTex, *g_pHudTex0, *g_pRefractTex, *g_pLoadingBackTex, *g_pSplashTex;
extern float g_nearZ, g_farZ;
extern FVec3 g_lightdir, g_extrudedir;
extern Vectormath::Aos::Matrix4 g_shadowBias;
extern u32 g_frameOutCounter;
extern int g_loadTip;

/* The camera: from the level to the camera, and from there to the screen. The last one is what FrustumClip looks at. */
Matrix44 g_view, g_clipviewproj;
Vectormath::Aos::Matrix4 g_viewproj, g_proj, g_projectviewproj;

/* The group of special stickers that the player last found one of, and the one last finished. */
static int s_latestGroupCollected;
static int s_latestGroupCompleted;
static float s_saveIconTime;   /**< seconds left */
static int s_loadingFrame;

static inline float LimitToOne(float x) { return x > 1.0f ? 1.0f : x; }
bool GetPerformanceWarning() { return g_bPerformanceWarning; }
bool GetPerformanceWarningTripped() { return g_bPerformanceWarningTripped; }
void SetParticleScrollX(float scroll) { g_particleScrollX = scroll; }

/** Fills the screen with white; it then fades out. */
void WhiteOut() { g_whiteOut = 1.0f; }

float GetWhiteOut() { return g_whiteOut; }
void SetWhiteOut(float amount) { g_whiteOut = amount; }

void AddWhiteOut(float amount) {
    float whiteOut = g_whiteOut + amount;
    if (whiteOut < 0.0f)
        whiteOut = 0.0f;
    if (whiteOut > 1.0f)
        whiteOut = 1.0f;
    g_whiteOut = whiteOut;
}

/** Whether the game configuration lets the player watch an advert for a Save-Me Heart. */
bool AllowSaveMeHeartAdverts() { return g_pGame->config.saveMeHeartAdverts == 1; }

Game* GetGame() { return g_pGame; }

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

UpdateHandlerId GetUpdateHandler() {
    if (g_pCurrentScreen == g_pGame)
        return HANDLER_GAME;
    if (g_pCurrentScreen == (Screen*)g_pStickerBook)
        return HANDLER_STICKER_BOOK;
    return HANDLER_FRONT_END;
}

float GetMusicVolume() { return g_musicVolume; }
bool GetSFXEnabled() { return g_sfxOn; }
void SetSFXEnabled(bool enabled) { g_sfxOn = enabled; }

/** Starts a new save game and goes into the tutorial. */
void Reset() {
    Resource::HashPlayerID owner = g_playerState.owner;
    Resource::FacebookResetScore();
    World::g_bHardMode = false;
    g_playerState.Reset();
    g_playerState.owner = owner;
    g_playerState.SaveState();
    StartTransition();
    g_pPendingScreen = g_pGame;
    g_bScreenChangeRequested = true;
}

PlayerState* GetPlayerState() { return &g_playerState; }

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

/** Counts real money spent, for the statistics. */
void AddSpentAmount(float amount) {
    float& run = (float&)g_playerState.runStats[STAT_MONEY_SPENT];
    if (run >= 0.0f)
        run += amount;
    float& total = (float&)g_playerState.stats[STAT_MONEY_SPENT];
    if (total >= 0.0f) {
        total += amount;
        g_playerState.dirty = true;
    }
    g_playerState.AddMissionStat(STAT_MONEY_SPENT, amount);
}

void SetUsedHeart(bool used) { g_bUsedHeart = used; }
bool GetUsedHeart() { return g_bUsedHeart; }

/** Hearts in a pack, with the promotion that may be running. */
u32 GetPromoHeartsPackValue(u32 pack) {
    static const u32 packValues[] = {10, 30, 50, 100, 250, 500};
    if (pack >= 6)
        return 0;
    if (g_pGame->commerce.promoHeartsMultiplier <= 1.0f)
        return packValues[pack];
    return packValues[pack] * g_pGame->commerce.promoHeartsMultiplier;
}

CommerceConfig* GetCommerceConfig() { return &g_pGame->commerce; }
void SetEnterShopArea(int area) { g_ShopArea = area; }
int GetEnterShopArea() { return g_ShopArea; }
void SetInitialStickerPropIndex(int index) { m_stickerBoostPropIndex = index; }
void SetVoucherIdx(u32 index) { g_VoucherIdx = index; }
u32 GetVoucherIdx() { return g_VoucherIdx; }

void SetCanHeadStart(bool can) {
    if (g_pGame)
        g_pGame->canHeadStart = can;
}

void SetUsedContinue(bool used) { g_pGame->world->player->data.usedContinue = used; }

Player* GetPlayer() {
    if (!g_pGame || !g_pGame->world)
        return 0;
    return g_pGame->world->player;
}

void SetPickupLastPosX(float x) {
    if (g_pGame)
        g_pGame->world->pickupLastPosX = x;
}

bool PropExistsInQueue(int prop, bool unknown) {
    if (g_pGame)
        return g_pGame->world->PropExistsInQueue(prop, unknown);
    return false;
}

float GetCameraY() {
    if (g_pGame && g_pGame->world)
        return g_pGame->world->cameraHeight;
    return 0.0f;
}

void AddConfetti(FVec3 position) {
    if (g_pGame && g_pGame->world)
        g_pGame->world->AddConfetti(position);
}

/** Chance of a pickup at a place, from 0 to 1. It grows with the length of the run. */
float GetPickupProbBubble(float x) {
    if (!g_pGame || x - g_pGame->world->pickupLastPosX < g_pGame->config.pickupPromoteDistance)
        return 0.0f;
    float level = 0.0f;
    float probability = g_pGame->config.pickupPromoteDefault + g_pGame->config.pickupPromoteScalarPerLevel * level *
                        LimitToOne(g_pGame->runTime / g_pGame->config.pickupPromoteDuration);
    if (probability > 1.0f)
        probability = 1.0f;
    return probability;
}

/** Chance of a prize bubble, from 0 to 1. Those who own the Santa costume get twice as many. */
float GetGoodyProbBubble() {
    if (!g_pGame)
        return 0.0f;
    float level = g_pGame->specialActive[SPECIAL_MORE_PRIZES] ? 1.0f : 0.0f;
    float probability = g_pGame->config.goodyPromoteDefault + g_pGame->config.goodyPromoteScalarPerLevel * level *
                        LimitToOne(g_pGame->runTime / g_pGame->config.goodyPromoteDuration);
    if (g_playerState.purchases & PURCHASE_SANTA_COSTUME)
        probability += probability;
    if (probability > 1.0f)
        probability = 1.0f;
    return probability;
}

bool OwnsSantaCostume() { return (g_playerState.purchases & PURCHASE_SANTA_COSTUME) != 0; }

float GetUpgradeProbBubble() {
    if (!g_pGame)
        return 0.0f;
    return g_pGame->specialActive[SPECIAL_BLUE_BUBBLES] ? 1.0f : 0.0f;
}

float GetPickupTime(int pickup, int level) {
    if (g_pGame)
        return g_pGame->config.pickupTime[pickup][level];
    return 0.0f;
}

void SetCreditsScoreboard(Prop* scoreboard) { g_pGame->world->SetCreditsScoreboard(scoreboard); }

void SetCostumeScreenActive(bool active) {
    if (g_pFrontEnd)
        g_pFrontEnd->costumeScreenActive = active;
}

void SetCustomScreenActive(bool active) {
    if (g_pFrontEnd)
        g_pFrontEnd->customScreenActive = active;
}

void TriggerCostumeNewBody() {
    if (g_pFrontEnd)
        g_pFrontEnd->costumeNewBody = true;
}

void TriggerCostumeNewHead() {
    if (g_pFrontEnd)
        g_pFrontEnd->costumeNewHead = true;
}

void TriggerCostumeNewLegs() {
    if (g_pFrontEnd)
        g_pFrontEnd->costumeNewLegs = true;
}

void TriggerCostumeReset() {
    if (g_pFrontEnd)
        g_pFrontEnd->costumeReset = true;
}

void TriggerPurchaseSucceeded() {
    if (g_pFrontEnd)
        g_pFrontEnd->purchaseSucceeded = true;
}

void TriggerPurchaseNewCostume() {
    if (g_pFrontEnd)
        g_pFrontEnd->purchaseNewCostume = true;
}

void TriggerPurchaseFailed() {
    if (g_pFrontEnd)
        g_pFrontEnd->purchaseFailed = true;
}

void TriggerMoveToBubbles() {
    if (g_pFrontEnd)
        g_pFrontEnd->moveToBubbles = true;
}

void TriggerMoveToHearts() {
    if (g_pFrontEnd)
        g_pFrontEnd->moveToHearts = true;
}

void TriggerUpgradeMagnet() {
    if (g_pFrontEnd)
        g_pFrontEnd->upgradeMagnet = true;
}

void TriggerUpgradeGlider() {
    if (g_pFrontEnd)
        g_pFrontEnd->upgradeGlider = true;
}

void TriggerUpgradeJetpack() {
    if (g_pFrontEnd)
        g_pFrontEnd->upgradeJetpack = true;
}

void TriggerUpgradeOn(Upgradable upgrade, bool unknown) {
    if (g_pFrontEnd)
        g_pFrontEnd->TriggerUpgradeOn(upgrade, unknown);
}

void TriggerUpgradeOff() {
    if (g_pFrontEnd)
        g_pFrontEnd->TriggerUpgradeOff();
}

void TriggerChestOn(Chest chest) {
    if (g_pFrontEnd)
        g_pFrontEnd->TriggerChestOn(chest);
}

void TriggerChestOpen(ChestAwardType award) {
    if (g_pFrontEnd)
        g_pFrontEnd->TriggerChestOpen(award);
}

void TriggerChestOff() {
    if (g_pFrontEnd)
        g_pFrontEnd->TriggerChestOff();
}

void TriggerChestConfetti(ChestAwardType award) {
    if (g_pFrontEnd)
        g_pFrontEnd->TriggerChestConfetti(award);
}

void TriggerPrizeOn(ChestReward reward) {
    if (g_pFrontEnd)
        g_pFrontEnd->TriggerPrizeOn(reward);
}

int GetChestAnimState() {
    if (g_pFrontEnd)
        return g_pFrontEnd->chestState;
    return -1;
}

void SetMissionConfettiActive(bool active) {
    if (g_pGame)
        g_pGame->world->missionConfettiActive = active;
}

/** Gives back what was bought before and is not used up. */
void RestoreProduct(const char* product) {
    if (!strcmp(product, kProductDoubleBubbleString)) {
        g_playerState.progress |= PROGRESS_DOUBLE_BUBBLE;
    } else if (!strcmp(product, kProductFreeBost)) {
        g_playerState.purchases |= PURCHASE_FREE_BOOSTS;
    } else if (!strcmp(product, kProductStickerChance)) {
        g_playerState.purchases |= PURCHASE_MORE_GOODIES;
    } else if (!strcmp(product, kProductAutoShield)) {
        g_playerState.purchases |= PURCHASE_AUTO_SHIELD;
    } else if (!strcmp(product, kProductCostumeSantaClaus)) {
        g_playerState.purchases |= PURCHASE_SANTA_COSTUME;
        for (int part = 0; part < 3; part++)
            g_playerState.AddCostumePart(COSTUME_SANTA, part);
    }
}

/** Gives the player what they have paid for. */
void ExplicitAwardPurchase(const char* product) {
    if (!strcmp(product, kProductBubblePack1String)) {
        g_playerState.AwardBubbles(10000);
    } else if (!strcmp(product, kProductBubblePack2String)) {
        g_playerState.AwardBubbles(30000);
    } else if (!strcmp(product, kProductBubblePack3String)) {
        g_playerState.AwardBubbles(50000);
    } else if (!strcmp(product, kProductBubblePack4String)) {
        g_playerState.AwardBubbles(100000);
    } else if (!strcmp(product, kProductBubblePack5String)) {
        g_playerState.AwardBubbles(250000);
    } else if (!strcmp(product, kProductBubblePack6String)) {
        g_playerState.AwardBubbles(500000);
    } else if (!strcmp(product, kProductHeartPack1String)) {
        g_playerState.AwardHearts(GetPromoHeartsPackValue(0));
    } else if (!strcmp(product, kProductHeartPack2String)) {
        g_playerState.AwardHearts(GetPromoHeartsPackValue(1));
    } else if (!strcmp(product, kProductHeartPack3String)) {
        g_playerState.AwardHearts(GetPromoHeartsPackValue(2));
    } else if (!strcmp(product, kProductHeartPack4String)) {
        g_playerState.AwardHearts(GetPromoHeartsPackValue(3));
    } else if (!strcmp(product, kProductHeartPack5String)) {
        g_playerState.AwardHearts(GetPromoHeartsPackValue(4));
    } else if (!strcmp(product, kProductHeartPack6String)) {
        g_playerState.AwardHearts(GetPromoHeartsPackValue(5));
    } else if (!strcmp(product, kProductBumperpack)) {
        g_playerState.AwardHearts(15);
        g_playerState.AwardBubbles(30000);
        g_playerState.AddStickers(4);
        g_playerState.AwardChests(0, 10);
    } else if (!strcmp(product, kProductMegaPack)) {
        g_playerState.AwardHearts(25);
        g_playerState.AwardBubbles(195000);
        g_playerState.AddStickers(4);
        g_playerState.AwardChests(1, 10);
    } else {
        RestoreProduct(product);
    }
}

void EnableIAPChecking() { m_EnableIAPChecking = true; }
void DisableIAPChecking() { m_EnableIAPChecking = false; }

/** Asks the store for its product list unless it is already there. */
void ImplicitRequestProductData() {
    if (!Resource::IapProductDataAvailable())
        Resource::IapRequestProductData();
}

/** Whether products can be bought now; if not, tells the player why unless quiet. */
bool PerformIapSystemChecks(bool showMessage) {
    if (!Resource::IsInternetAvailable()) {
        if (showMessage == true)
            Resource::ShowSystemNoInternet();
        return false;
    }
    if (!Resource::IapAvailable()) {
        if (showMessage == true)
            Resource::ShowSystemIapUnavailable();
        return false;
    }
    if (!Resource::IapProductDataAvailable()) {
        if (showMessage == true)
            Resource::ShowSystemIapNoProductData();
        return false;
    }
    return true;
}

void ShowIapSystemError() {
    if (!Resource::IsInternetAvailable())
        Resource::ShowSystemNoInternet();
    else if (!Resource::IapAvailable())
        Resource::ShowSystemIapUnavailable();
    else if (!Resource::IapProductDataAvailable())
        Resource::ShowSystemIapNoProductData();
    else
        Resource::ShowSystemGenericIapError();
}

void RemoveAllProducts() {
    g_playerState.progress &= ~PROGRESS_DOUBLE_BUBBLE;
    g_playerState.purchases &= ~PURCHASE_FREE_BOOSTS;
    g_playerState.purchases &= ~PURCHASE_MORE_GOODIES;
    g_playerState.purchases &= ~PURCHASE_AUTO_SHIELD;
    g_playerState.purchases &= ~PURCHASE_SANTA_COSTUME;
    for (int part = 0; part < 3; part++)
        g_playerState.RemoveCostumePart(COSTUME_SANTA, part);
}

bool OwnsDoubleBubble() { return (g_playerState.progress & PROGRESS_DOUBLE_BUBBLE) != 0; }
bool OwnsFreeBoosts() { return (g_playerState.purchases & PURCHASE_FREE_BOOSTS) != 0; }
bool OwnsMoreGoodies() { return (g_playerState.purchases & PURCHASE_MORE_GOODIES) != 0; }
bool OwnsAutoShield() { return (g_playerState.purchases & PURCHASE_AUTO_SHIELD) != 0; }

bool OwnsAllRedeemables() {
    return OwnsDoubleBubble() && OwnsFreeBoosts() && OwnsMoreGoodies() && OwnsAutoShield() && OwnsSantaCostume();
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

void EnableBackQuit(bool enable) { g_bBackCanQuit = enable; }
FrontEnd* GetFrontEnd() { return g_pFrontEnd; }
Menu::Poppit* GetPoppit() { return g_pPoppit; }
Tether* GetTether() { return g_pTether; }
Texture* GetTetherTex() { return g_pTetherTex; }
Menu::NagPage* GetActiveNag() { return g_pNagPage; }

/** Full-screen adverts come after a while, and sooner after a success. New players see none. */
bool CanShowAdvert() {
    if (g_pGame && g_playerState.playerLevel >= g_pGame->config.advertMinPlayerLevel) {
        int seconds = (int)g_timeSinceAdvert;
        if (g_bCanShowAdvert && seconds > g_pGame->config.advertDisplayDelaySuccess)
            return true;
        return seconds > g_pGame->config.advertDisplayDelay;
    }
    return false;
}

void IncrementShopPurchaseForAdvertCheck() {
    const Game::Config& config = g_pGame->config;
    if (++g_advertPurchaseCheck >= config.advertDisplayShopTriggers) {
        g_advertPurchaseCheck = 0;
        g_bCanShowAdvert = true;
    }
}

void SetAdvertEvent(bool canShow) { g_bCanShowAdvert = canShow; }
void ResetAdvertTime() { g_timeSinceAdvert = 0.0f; }
void AddAdvertTime(float seconds) { g_timeSinceAdvert += seconds; }
void SetIsGLES2(bool isGLES2) { g_bIsGLES2 = isGLES2; }
Font* GetFont(FontStyle style) { return g_pFont[style]; }
FreeTypeFont* GetTrueTypeFont(FontStyle style) { return g_pTrueTypeFont[style]; }
int GetTrueTypeFontSize(FontStyle style) { return g_trueTypeFontSize[style]; }
bool GetGodModeEnabled() { return g_bGodMode; }
void SetGodModeEnabled(bool enabled) { g_bGodMode = enabled; }
void AddSpecialStatThroughImage(int image) { g_pGame->AddSpecialStatThroughImage(image); }
int GetSpecialPrice(int special) { return g_pGame->commerce.specialPrice[special]; }
bool GetSpecialActive(int special) { return g_pGame->specialActive[special]; }
void SetSpecialActive(int special, bool active) { g_pGame->SetSpecialActive(special, active); }
void CollectShield() { GetPlayer()->CollectShield(); }

void SetMaxSpeed() {
    g_bMaxSpeed = true;
    g_bHalfSpeed = false;
}

bool GetMaxSpeed() { return g_bMaxSpeed; }

void SetHalfSpeed() {
    g_bMaxSpeed = false;
    g_bHalfSpeed = true;
}

bool GetHalfSpeed() { return g_bHalfSpeed; }
void SetBoostUp() { g_bBoostUp = true; }

bool GetBoostUp() {
    if (g_bBoostUp) {
        g_bBoostUp = false;
        return true;
    }
    return false;
}

bool GetTutorialActive() { return g_pGame->world->tutorialActive & !GetCreditsActive(); }
void SetTutorialActive(bool active) { g_pGame->world->SetTutorialActive(active); }
int GetTutorialTriggerCount() { return g_pGame->world->tutorialTriggerCount; }
void TutorialTrigger() { g_pGame->world->TutorialTrigger(); }
void ResetTutorialTrigger() { g_pGame->world->ResetTutorialTrigger(); }
int GetTutorialStage() { return g_pGame->world->tutorialStage; }
float GetCurrentPrefabPosX() { return g_pGame->world->slots[g_pGame->world->currentSlot].x; }
void SetCreditsActive(bool active) { g_pGame->creditsActive = active; }
bool GetCreditsActive() { return g_pGame->creditsActive; }
void SetTutorialDashAllowed(bool allowed) { g_pGame->world->SetTutorialDashAllowed(allowed); }
bool GetTutorialDashAllowed() { return g_pGame->world->GetTutorialDashAllowed(); }
int GetCurrentPrefabGroupIdx() { return g_pGame->world->slots[g_pGame->world->currentSlot].groupIndex; }
int GetCurrentPrefabIdx() { return g_pGame->world->slots[g_pGame->world->currentSlot].prefabIndex; }
int GetNextPrefabGroupIdx() { return g_pGame->world->slots[(g_pGame->world->currentSlot + 1) % 4].groupIndex; }
int GetNextPrefabIdx() { return g_pGame->world->slots[(g_pGame->world->currentSlot + 1) % 4].prefabIndex; }
void ResetWorldFromOptions() { g_pGame->world->ResetWorldFromOptions(); }

void LoadFeTex() {
    g_pFeTex = Resource::LoadAtlas("Textures/fe0");
    Hud::AddAtlas(g_pFeTex);
    g_pFeTex->SetWrapU(false);
    g_pFeTex->SetWrapV(false);
}

void ReleaseFeTex() {
    Hud::DeleteAtlas(g_pFeTex);
    if (g_pFeTex) {
        delete g_pFeTex;
        g_pFeTex = 0;
    }
    g_pFeTex = 0;
}

void LoadStickerTex() {
    g_pStickerTex = Resource::LoadAtlas("Textures/sticker0");
    Hud::AddAtlas(g_pStickerTex);
    g_pStickerTex->SetWrapU(false);
    g_pStickerTex->SetWrapV(false);
}

void ReleaseStickerTex() {
    Hud::DeleteAtlas(g_pStickerTex);
    if (g_pStickerTex) {
        delete g_pStickerTex;
        g_pStickerTex = 0;
    }
    g_pStickerTex = 0;
}

int GetNumStickersNotUnlocked() {
    int count = 0;
    for (int i = 0; i < 64; i++)
        if (!g_playerState.HasSticker(i))
            count++;
    return count;
}

/** Chooses how large the menus are drawn from the height of the screen: they are made for about 768 lines. */
void InitResolutionScalar() {
    int height = Resource::GetScreenHeight();
    g_resolutionScalar = 1.0f;
    if (height <= 320)
        g_resolutionScalar = 2.0f;
    else if (height <= 500)
        g_resolutionScalar = 1.5f;
    else if (height <= 600)
        g_resolutionScalar = 1.25f;
    else if (height > 800 && height <= 1200)
        g_resolutionScalar = 0.75f;
    else if (height > 1200)
        g_resolutionScalar = 0.5f;
    g_resolutionScalarRecip = 1.0f / g_resolutionScalar;
}

float GetResolutionScalar() { return g_resolutionScalar; }
float GetResolutionScalarRecip() { return g_resolutionScalarRecip; }
float GetLogicalWidth() { return g_resolutionScalar * Resource::GetScreenWidth(); }
float GetLogicalHeight() { return g_resolutionScalar * Resource::GetScreenHeight(); }

FVec2 GetLogicalScreenSize() {
    int width = Resource::GetScreenWidth();
    int height = Resource::GetScreenHeight();
    return FVec2(width * g_resolutionScalar, height * g_resolutionScalar);
}

void ResetDeviceID() {
    const char* id = Resource::GetUniqueDeviceID();
    memset(g_playerState.deviceId, 0, sizeof(g_playerState.deviceId));
    memcpy(g_playerState.deviceId, id, strlen(id) + 1);
    g_playerState.dirty = true;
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

ParamTable* GetParamTable() { return &g_paramTable; }
PrimitiveBuffer* GetPrimitiveBuffer() { return g_pPrimBuffer; }
Particle::Manager* GetParticleSystem() { return g_pParticle; }
void SavePlayerState() { g_playerState.SaveState(); }

void LoadPlayerState() {
    g_playerState.LoadState();
    g_analytics.MasterSwitch(g_playerState.analyticsOn);
}

void ResetGameState() { g_pGame->world->SetTutorialActive(!(g_playerState.progress & PROGRESS_TUTORIAL_DONE)); }
Analytics* GetAnalytics() { return &g_analytics; }
ToolTipManager* GetToolTipManager() { return &g_ToolTipManager; }

/** Each continue in a run costs one heart more than the last. */
int GetHeartsNeededToContinue() { return g_pGame->continuesUsed + 1; }

/** Whether the player has enough Save-Me Hearts: one for the first continue of a run, two for the second... */
bool CanContinue() { return g_playerState.hearts >= (u32)(g_pGame->continuesUsed + 1); }

void SetCameraFocus(const FVec3& focus) { g_focusPos = focus; }
void SetCameraPos(const FVec3& pos) { g_cameraPos = pos; }
void SetCameraUp(const FVec3& up) { g_cameraUp = up; }
void SetCameraFov(float fovY) { g_fovY = fovY; }
void SetCameraWobble(float wobble) { g_cameraWobble = wobble; }
float GetCameraFov() { return g_fovY; }
const Matrix44& GetView() { return g_view; }
const Matrix44& GetProj() { return (const Matrix44&)g_proj; }
const Matrix44& GetViewProj() { return *(const Matrix44*)&g_viewproj; }
const FVec3& GetEyePos() { return g_eyePos; }
const FVec3& GetEyeDir() { return g_eyeDir; }
const FrustumClip& GetFrustumClip() { return g_frustumClip; }
void SetDiffuseColour(const FVec3& colour) { g_lightcol = colour; }
void SetAmbientColour(const FVec3& colour) { g_ambientcol = colour; }
const FVec3& GetDiffuseColour() { return g_lightcol; }
const FVec3& GetAmbientColour() { return g_ambientcol; }

void RefreshCostume() {
    if (g_pFrontEnd)
        g_pFrontEnd->RefreshCostume();
}

void SetShadowSize(float halfWidth, float halfHeight) {
    g_shadowHalfX = halfWidth;
    g_shadowHalfY = halfHeight;
}

const Matrix44& GetLightViewProj() { return *(const Matrix44*)&g_lightViewProj; }
const Matrix44& GetShadowViewProj() { return *(const Matrix44*)&g_shadowViewProj; }

void SetCubeMap(const char* path) {
    delete g_pCubeMapTex;
    g_pCubeMapTex = Resource::LoadCubeMap(path);
    g_paramTable.Set(ParamTable::kCubeMap, g_pCubeMapTex);
}

int GetNumDigits(int number) {
    int digits = 1;
    while (number >= 10) {
        number /= 10;
        digits++;
    }
    return digits;
}

/** The smallest pack that covers the bubbles needed, or null if none does. outPack gets its number, or -1. */
const char* GetBubbleProduct(u32 bubbles, int& outPack) {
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
int CalcSkipCost() {
    if (!g_pGame)
        return 1000;
    u32 cost = g_pGame->commerce.skipCostInitial + g_playerState.skipCount * g_pGame->commerce.skipCostStep;
    if (cost > (u32)g_pGame->commerce.skipCostMax)
        cost = g_pGame->commerce.skipCostMax;
    return cost;
}

/** Does nothing in the released Android build. */
void InitCopyBuffer() {}

bool DeviceSupportShadows() {
    bool highEnd = Resource::GetDeviceVariant() == 3;
    return Resource::SupportOpenGLES3() | highEnd;
}

/** Whether pickups and menu models may be drawn into a texture first. Newer devices only, probably. */
bool GetEnableOffscreenRender() {
    int device = Resource::GetDevice();
    if (device < 11)
        return false;
    switch (device) {
        case 13:
        case 14:
        case 18:
            return false;
    }
    return true;
}

/** The app goes to the background: pauses the run, or as soon as that is possible after a Save-Me Heart, probably. */
void EnterBackgroundState() {
    if (GetPlayer() && GetPlayer()->data.spawnTime > 0.0f)
        g_bAttemptPause = true;
    SetPaused(true);
}

void SetPaused(bool pause) {
    if (g_bInitialised && g_bLoaded && g_bHaveEntered && g_pCurrentScreen && g_pCurrentScreen == g_pGame)
        g_pGame->SetPaused(pause, true);
}

void PauseAudio() {
    AudioManager::g_audioManager.Pause();
    AudioPauseMusic();
}

void ResumeAudio() {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->paused)
        return;
    AudioManager::g_audioManager.Resume();
    AudioResumeMusic();
}

bool GetPaused() { return g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->paused; }
void StopAudio() { AudioManager::g_audioManager.Stop(); }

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
        g_pGame->introScreenPage.runAgainMode = again;
}

void BeginThemeMusic() {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame)
        g_pGame->world->BeginThemeMusic();
}

/** Always null in the released Android build. */
const char* GetThemeString(int theme) { return 0; }

/** ORIGINAL BEHAVIOR: unlike its neighbours this only checks that there is a screen, not that it is the run. */
void UpdateMission(bool unknown) {
    if (g_pCurrentScreen)
        g_pGame->UpdateMission(unknown);
}

void AddToolTip(const char* text, int icon, AudioFX::ID sound) { g_pGame->AddToolTip(text, icon, sound); }

void SetEndRun() {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame)
        g_pGame->SetStat(-1, 1);
}

void SetCostumeBragStatus(int costume) {
    g_playerState.costumeBragged[costume] = true;
    g_playerState.dirty = true;
    g_playerState.SaveState();
}

void SetLatestSpecialStickerGroupCollected(int group) { s_latestGroupCollected = group; }
int GetLatestSpecialStickerGroupCollected() { return s_latestGroupCollected; }
void SetLatestSpecialStickerGroupCompleted(int group) { s_latestGroupCompleted = group; }
int GetLatestSpecialStickerGroupCompleted() { return s_latestGroupCompleted; }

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

void SetCurrentNagShopProduct(const char* product) { g_nagProduct = product; }
const char* GetCurrentNagShopProduct() { return g_nagProduct; }
void SetShadowPass(bool shadowPass) { g_bShadowPass = shadowPass; }
bool GetShadowPass() { return g_bShadowPass; }
bool GetReversed() { return g_bReversed; }
void SetReversed(bool reversed) { g_bReversed = reversed; }

void SetCullFace() {
    if (g_bReversed)
        glCullFace(GL_FRONT);
    else
        glCullFace(GL_BACK);
}

Texture* GetFrameBufferTex() { return g_pFrameBuffer; }
Texture* GetShadowBufferTex() { return g_pShadowBuffer; }
Texture* GetCopyBufferTex() { return g_pCopyBuffer; }

void SetDefaultLights() {
    if (g_pGame) {
        float ambient = g_pGame->config.ambient;
        g_ambientcol = FVec3(ambient, ambient, ambient);
        float diffuse = g_pGame->config.diffuse;
        g_lightcol = FVec3(diffuse, diffuse, diffuse);
    }
    g_paramTable.Set(ParamTable::kLightCol, &g_lightcol);
    g_paramTable.Set(ParamTable::kAmbientCol, &g_ambientcol);
    g_paramTable.Set(ParamTable::kReflectAlpha, &g_reflectAlpha);
}

/** For surfaces that bend the picture behind them: that picture, and how far it moves. */
void SetReflectParams() {
    ParamTable* parameters = Shaders::GetProgram(Shaders::PREFAB_VERTEX_SIMPLE)->paramTable;
    static FVec4 s_recipScreen;
    Texture* texture;
    float width, height, aspect, amount;
    if (GetEnableOffscreenRender()) {
        texture = g_pFrameBuffer;
        width = texture->width;
        height = texture->height;
        aspect = width / height;
        amount = 0.01f;
    } else {
        texture = g_pRefractTex;
        width = GetLogicalWidth();
        height = GetLogicalHeight();
        aspect = width / height;
        amount = 0.1f;
    }
    s_recipScreen = FVec4(1.0f / width, 1.0f / height, aspect * amount, amount);
    parameters->Set(ParamTable::kRecipScreen, &s_recipScreen);
    parameters->Set(ParamTable::kTex1, texture);
}

float GetFrameDeltaTime() { return g_frameDeltaTime; }
void SetRender2d(bool render2d) { g_bRender2d = render2d; }

void ResizeBuffers(int width, int height) {
    if (g_pCopyBuffer) {
        delete g_pCopyBuffer;
        g_pCopyBuffer = new Texture(width, height, true, 0, 0, Resource::GetDepthTextureIndex(), false);
    }
    Menu::UpdateLayout();
}

/** The turning picture on the loading screen: 32 images in a texture, two frames each. */
void RenderLoadingTexture(FVec2 position, float size) {
    if (g_pLoadingTex) {
        int frame = s_loadingFrame;
        g_pPrimBuffer->SetTexture(g_pLoadingTex);
        float u = ((frame >> 1) & 3) * 0.25f;
        float v = ((frame >> 4) & 7) * 0.125f;
        g_pPrimBuffer->AddQuadClipFast(FVec2(position.x - size, position.y - size), FVec2(position.x + size, position.y + size),
                                       FVec2(u, v), FVec2(u + 0.25f, v + 0.125f), 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff);
        s_loadingFrame++;
    }
}

/** Does nothing in the released Android build. */
void RenderSaveIcon() {}

/** ORIGINAL BEHAVIOR: the time is counted, but RenderSaveIcon does nothing, so the icon is never seen. */
void EnableSaveIcon() { s_saveIconTime = 2.0f; }

void UpdateSaveIcon() {
    if (s_saveIconTime > 0.0f)
        s_saveIconTime -= 1.0f / 60.0f;
}

/** The movement of the finger that moved most. */
FVec2 TouchGetDragDelta(bool allowRear) {
    FVec2 result(0.0f, 0.0f);
    float longest = 0.0f;
    for (int i = 0; i < Resource::GetMaxTouch(); i++) {
        if (Resource::TouchGetActive(i) == true && (Resource::TouchIsRear(i) != true || allowRear == true)) {
            FVec2 delta = PhysicalToLogical(Resource::TouchGetDragDelta(i));
            float length = delta.x * delta.x + delta.y * delta.y;
            if (length > longest) {
                longest = length;
                result = delta;
            }
        }
    }
    return result;
}

FVec2 LogicalToPhysical(const FVec2& position) { return position * g_resolutionScalarRecip; }
FVec2 PhysicalToLogical(const FVec2& position) { return position * g_resolutionScalar; }
bool IsTouching() { return g_bIsTouching; }
bool WasTouching() { return g_bWasTouching; }

/** Whether a finger is inside a rectangle. */
bool TouchTestRect(const FVec2& position, const FVec2& size, FVec2* outPosition, bool allowRear) {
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
                    *outPosition = PhysicalToLogical(touch);
                return true;
            }
        }
    }
    return false;
}

/** Position of the first finger on the screen. */
bool TouchGetPosition(FVec2* outPosition) {
    for (int i = 0; i < 5; i++) {
        if (Resource::TouchGetActive(i) == true) {
            FVec2 position = Resource::TouchGetPosition(i);
            if (outPosition)
                *outPosition = PhysicalToLogical(position);
            return true;
        }
    }
    return false;
}

u32 GetTicks() { return g_ticks; }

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

void SetAbortFlag() { g_bAbortFlag = true; }


/** For the boost "more prizes": shows the hidden sticker at the start of the level, with all its parts. */
void SetInitialStickerOn() {
    if (!g_pGame)
        return;
    Prefab* prefab = g_pGame->world->GetCurrentSlot().prefab;
    Prop* prop = &prefab->props[m_stickerBoostPropIndex];
    if (prop) {
        prop->visible = true;
        prop->active = true;
        for (int child = prop->firstChild; child >= 0; child = prefab->props[child].nextSibling)
            prefab->props[child].visible = true;
    }
}

/** Uses the pictures for Christmas or Valentine if the web server says so. True if that is new. */
bool CheckSeason() {
    bool changed = false;
    int season = g_playerState.season;
    if (GameConfig::Get()) {
        RemoteConfig::KeyValue* value = GameConfig::Get()->FindProperty(0x15);
        if (value) {
            season = value->number > 0 ? value->number : 0;
            if (season > 3)
                season = 0;
        }
        if (season != g_playerState.season) {
            g_playerState.season = season;
            g_playerState.dirty = true;
            changed = true;
        }
    }
    switch (season) {
        case 0: Resource::SetSearchPath(0); break;
        case 1: Resource::SetSearchPath("Season/Xmas/"); break;
        case 2: Resource::SetSearchPath("Season/Valentine/"); break;
    }
    return changed;
}

/** Lets snow fall between two distances. */
void AddSnow(int count, float zMin, float zMax) {
    if (count == 0)
        return;
    if (Resource::GetDevice() <= 9) {
        count >>= 1;
        if (count < 1)
            count = 1;
    }
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->paused)
        return;
    Particle::Manager* particles = g_pParticle;
    for (int i = 0; i < count; i++) {
        FVec3 position(VeryRandom::GetRange(particles->areaMin.x, particles->areaMax.x),
                       VeryRandom::GetRange(particles->areaMin.y, particles->areaMax.y), VeryRandom::GetRange(zMin, zMax));
        g_pParticle->Add(27, position, FVec3(0.0f, 0.0f, 0.0f), 1);
    }
}

/** After trying to buy a boost at the start of the run. */
void SetPurchasedSpecialResult(bool succeeded) {
    Game* game = g_pGame;
    if (!game)
        return;
    Game::StartSpecials& specials = game->startSpecials;
    if (succeeded == true) {
        specials.timer = specials.slotState[specials.selected] < 2 ? 255 : 256;
        game->SetShieldPressableThroughSpecial(specials.slots[specials.selected].special);
        game->missionDisplayActive = true;
    } else {
        specials.Restart();
        game->missionDisplayActive = false;
    }
}

/** Leaves the current screen and begins to load the requested one. */
void BeginUpdateHandler() {
    g_bScreenChangeRequested = false;
    if (g_pCurrentScreen) {
        g_whiteOut = 0.0f;
        g_pCurrentScreen->Exit();
    }
    if (g_pPendingScreen == g_pGame)
        g_pCurrentScreen = g_pPendingScreen;
    if (g_pPendingScreen == g_pFrontEnd)
        g_pCurrentScreen = g_pPendingScreen;
    if (g_pPendingScreen == (Screen*)g_pStickerBook)
        g_pCurrentScreen = g_pPendingScreen;
    g_bHaveEntered = false;
    g_bLoaded = false;
    g_loadStep = 0;
    if (g_pCurrentScreen)
        g_pCurrentScreen->BeginLoad();
}

/** Where a point of the level is on the screen. False if that is behind the camera. */
bool Project(const FVec3& point, FVec2& outPosition) {
    Vectormath::Aos::Vector4 result = Vectormath::Aos::TransformPoint(g_projectviewproj, point);
    if (!(result.GetZ() > 0.0f && result.GetW() > 0.0f))
        return false;
    outPosition.x = (result.GetX() / result.GetW() * 0.5f + 0.5f) * GetLogicalWidth();
    outPosition.y = (result.GetY() / result.GetW() * -0.5f + 0.5f) * GetLogicalHeight();
    return true;
}

/** The point of the level behind a place on the screen; screenPosition.z is the depth from 0 to 1. */
bool Unproject(const FVec3& screenPosition, FVec3& outPoint) {
    Vectormath::Aos::Matrix4 inverse(Vectormath::Aos::inverse(g_worldviewproj));
    float width = GetLogicalWidth();
    float height = GetLogicalHeight();
    Vectormath::Aos::Vector4 result = Vectormath::Aos::TransformPoint(
        inverse, FVec3(screenPosition.x / width * 2.0f - 1.0f, -(screenPosition.y / height * 2.0f - 1.0f), screenPosition.z * 2.0f - 1.0f));
    float scale = 1.0f / result.GetW();
    outPoint.x = scale * result.GetX();
    outPoint.y = scale * result.GetY();
    outPoint.z = scale * result.GetZ();
    return true;
}

/** Sets where the next model is, for all shaders: its matrix, and the light and the eye as they are for the model. */
void SetModelMatrix(const Matrix44& matrix, float scale) {
    using namespace Vectormath::Aos;
    static Matrix4 s_world;
    static Matrix4 s_scaledWorld;
    static Matrix4 s_inverseWorld;
    static Matrix4 s_shadow;
    static Vector4 s_lightDir(0.0f, 0.0f, 0.0f, 0.0f);
    static Vector4 s_extrudeDir(0.0f, 0.0f, 0.0f, 0.0f);
    static Vector4 s_eyePos(0.0f, 0.0f, 0.0f, 0.0f);
    static Vector4 s_eyeDir(0.0f, 0.0f, 0.0f, 0.0f);
    s_world = Matrix4(matrix);
    s_inverseWorld = OrthoInverse(s_world);
    if (scale != 1.0f)
        s_scaledWorld = Matrix4::Scale(scale) * s_world;
    else
        s_scaledWorld = s_world;
    if (g_bShadowPass) {
        g_worldviewproj = s_scaledWorld * g_lightViewProj;
    } else {
        g_worldviewproj = s_scaledWorld * g_viewproj;
        s_shadow = s_scaledWorld * g_shadowViewProj;
    }
    s_lightDir = TransformDirection(s_inverseWorld, g_lightdir);
    s_extrudeDir = s_lightDir * -10.0f;
    s_eyePos = TransformPoint(s_inverseWorld, g_eyePos) * (1.0f / scale);
    /* ORIGINAL BEHAVIOR: turns and moves the direction as if it were a point. */
    s_eyeDir = TransformPoint(s_inverseWorld, g_eyeDir);
    g_paramTable.Set(ParamTable::kWorld, &s_world);
    g_paramTable.Set(ParamTable::kWorldViewProj, &g_worldviewproj);
    g_paramTable.Set(ParamTable::kShadowViewProj, &s_shadow);
    g_paramTable.Set(ParamTable::kShadowMap, g_pShadowBuffer);
    g_paramTable.Set(ParamTable::kEyePos, &s_eyePos);
    g_paramTable.Set(ParamTable::kEyeDir, &s_eyeDir);
    g_paramTable.Set(ParamTable::kLightDir, &s_lightDir);
    g_paramTable.Set(ParamTable::kExtrudeDir, &s_extrudeDir);
}

/** The same with a camera of its own. ORIGINAL BEHAVIOR: here the shaders get the matrix with the scale, and no direction of
 *  the eye. */
void SetModelMatrix(const Matrix44& matrix, const Matrix44& view, const Matrix44& projection, float scale) {
    using namespace Vectormath::Aos;
    static Matrix4 s_world;
    static Matrix4 s_inverseWorld;
    static Matrix4 s_shadow;
    static Matrix4 s_viewProj;
    static Vector4 s_lightDir(0.0f, 0.0f, 0.0f, 0.0f);
    static Vector4 s_extrudeDir(0.0f, 0.0f, 0.0f, 0.0f);
    static Vector4 s_eyePos(0.0f, 0.0f, 0.0f, 0.0f);
    s_viewProj = Matrix4(view * projection);
    s_world = Matrix4(matrix);
    s_inverseWorld = OrthoInverse(s_world);
    if (scale != 1.0f)
        s_world = Matrix4::Scale(scale) * s_world;
    if (g_bShadowPass) {
        g_worldviewproj = s_world * g_lightViewProj;
    } else {
        g_worldviewproj = s_world * s_viewProj;
        s_shadow = s_world * g_shadowViewProj;
    }
    s_lightDir = TransformDirection(s_inverseWorld, g_lightdir);
    s_extrudeDir = s_lightDir * -10.0f;
    s_eyePos = TransformPoint(s_inverseWorld, g_eyePos) * (1.0f / scale);
    g_paramTable.Set(ParamTable::kWorld, &s_world);
    g_paramTable.Set(ParamTable::kViewProj, &s_viewProj);
    g_paramTable.Set(ParamTable::kWorldViewProj, &g_worldviewproj);
    g_paramTable.Set(ParamTable::kShadowViewProj, &s_shadow);
    g_paramTable.Set(ParamTable::kShadowMap, g_pShadowBuffer);
    g_paramTable.Set(ParamTable::kEyePos, &s_eyePos);
    g_paramTable.Set(ParamTable::kLightDir, &s_lightDir);
    g_paramTable.Set(ParamTable::kExtrudeDir, &s_extrudeDir);
}

/** A small model that shows where a point is. */
void DrawDebugLocator(const FVec3& position) {
    SetModelMatrix(Matrix44::Translation(position), 0.05f);
    if (g_pLocator)
        g_pLocator->RenderAll(PROGRAM_OF_MESH);
}
/** Writes a number with the separators of the language, for example 12.345. */
void FormatKNumberString(int number, char* outText) {
    int digits = 1;
    for (int rest = number; rest >= 10; rest /= 10)
        digits++;
    if (digits > 16)
        return;
    char plain[16];
    sprintf(plain, "%d", number);
    int format = GetCachedLocalesFormatDecMark();
    char separator = ',';
    if (format == 1)
        separator = '.';
    else if (format == 2 || format == 4)
        separator = ' ';
    /* Builds the text from its end. */
    char reversed[20];
    int length = 0;
    int group = 0;
    for (int i = digits - 1; i >= 0; i--) {
        reversed[length++] = plain[i];
        group++;
        if (group >= 3 && i > 0 && ((format == 4 && digits > 4) || format != 4 || group > 3)) {
            reversed[length++] = separator;
            group = 0;
        }
    }
    reversed[length] = 0;
    int written = 0;
    while (length > 0)
        outText[written++] = reversed[--length];
    outText[written] = 0;
}

/** Asks whether the player wants to buy the smallest pack of bubbles that is enough. */
const char* GetCantAffordNeedBubblesString(u32 needed, const char*& outProduct, int& outBubbles) {
    static char s_text[0x100];
    static const u32 packValues[] = {10000, 30000, 50000, 100000, 250000, 500000};
    char neededText[16];
    FormatKNumberString(needed, neededText);
    int pack = -1;
    for (int i = 0; i < 6; i++)
        if (packValues[i] >= needed) {
            pack = i;
            break;
        }
    const char* product = 0;
    switch (pack) {
        case 0: product = kProductBubblePack1String; break;
        case 1: product = kProductBubblePack2String; break;
        case 2: product = kProductBubblePack3String; break;
        case 3: product = kProductBubblePack4String; break;
        case 4: product = kProductBubblePack5String; break;
        case 5: product = kProductBubblePack6String; break;
    }
    outProduct = product;
    int index = Resource::IapFindProduct(product);
    if (index >= 0) {
        const char* price = Resource::IapGetProductPriceString(index);
        outBubbles = pack >= 0 ? packValues[pack] : 0;
        char packText[16];
        FormatKNumberString(outBubbles, packText);
        if (needed == 1)
            sprintf(s_text, GetLoc(127, Resource::GetLocale()), packText, price);
        else
            sprintf(s_text, GetLoc(126, Resource::GetLocale()), neededText, packText, price);
    } else {
        if (needed == 1)
            strcpy(s_text, GetLoc(129, Resource::GetLocale()));
        else
            sprintf(s_text, GetLoc(128, Resource::GetLocale()), neededText);
    }
    return s_text;
}

/** The messages that the device shows some days after the last run. */
void SetupNotifications() {
    u32 stars = g_playerState.levelStars;
    if (stars >= 4) {
        Resource::SetupLocalNotification(Resource::NOTIFICATION_0, 172800, 5 - stars, true, GetLoc(111, Resource::GetLocale()), -1);
        Resource::SetupLocalNotification((Resource::NotificationMessageType)2, 0, -1, false, "", -1);
    } else {
        int costumes = 0;
        for (int i = 1; i < COSTUME_COUNT; i++)
            if ((g_playerState.costumeOwned[i] & 7) == 7)
                costumes++;
        costumes++;
        if (costumes < 13) {
            if (costumes == 2)
                Resource::SetupLocalNotification((Resource::NotificationMessageType)2, 172800, 1, true, GetLoc(113, Resource::GetLocale()), 12);
            else
                Resource::SetupLocalNotification((Resource::NotificationMessageType)2, 172800, costumes - 1, true,
                                                 GetLoc(costumes == 1 ? 115 : 114, Resource::GetLocale()), 12);
        }
        Resource::SetupLocalNotification(Resource::NOTIFICATION_0, 0, -1, false, "", -1);
    }
    int stickers = g_playerState.stats[STAT_STICKERS];
    if (stickers >= 2) {
        if (stickers < 80)
            Resource::SetupLocalNotification(Resource::NOTIFICATION_STICKERS, 345600, stickers, true, GetLoc(112, Resource::GetLocale()), 80);
        else
            Resource::SetupLocalNotification(Resource::NOTIFICATION_STICKERS, 345600, -1, false, "", -1);
    }
    Resource::SetupLocalNotification((Resource::NotificationMessageType)3, 432000, g_playerState.playerLevel + 2, true, GetLoc(116, Resource::GetLocale()), -1);
}

#define DELETE(pointer) \
    if (pointer) {      \
        delete pointer; \
        pointer = 0;    \
    }

/** Ends everything, when the app is closed. */
void Release() {
    if (g_pCurrentScreen)
        g_pCurrentScreen->Exit();
    Shaders::ReleasePrograms();
    AudioManager::g_audioManager.Release();
    DELETE(g_pPrimBuffer)
    DELETE(g_pPrimBufferCopy)
    for (int i = 0; i < 29; i++)
        DELETE(g_pFont[i])
    DELETE(g_pParticle)
    DELETE(g_pParticleTex)
    Hud::DeleteAtlas(g_pHudTex0);
    DELETE(g_pHudTex0)
    DELETE(g_pFeTex)
    DELETE(g_pRefractTex)
    DELETE(g_pLoadingTex)
    DELETE(g_pLoadingBackTex)
    DELETE(g_pFrontEnd)
    DELETE(g_pTether)
    DELETE(g_pTetherTex)
    DELETE(g_pPoppit)
    Analytics* analytics = &g_analytics;
    Resource::Close();
    analytics->EndSession();
}

/** Sets the sun: the light on the models, and the camera that draws the shadows around the focus. */
void SetLightDirection(const FVec3& direction, const FVec3& focus) {
    g_lightdir = direction / Length(direction);
    FVec3 extrude = direction * -10.0f;
    g_extrudedir = extrude / Length(extrude);
    float halfX = g_shadowHalfX;
    float halfY = g_shadowHalfY;
    Matrix44 view;
    view.LookAt(focus + g_lightdir * 15.0f, focus, FVec3(0.0f, 1.0f, 0.0f));
    Matrix44 projection =
        Vectormath::Aos::Orthographic(-halfX, halfX, -halfY, halfY, 0.1f, 30.0f).ToMatrix44();
    g_lightViewProj = Vectormath::Aos::Matrix4(view * projection);
    g_shadowViewProj = g_lightViewProj * g_shadowBias;
}

/** Everything that draws needs: the shaders, the buffers and the projection. */
void InitGraphics() {
    if (!g_bResourceReady)
        return;
    Shaders::CreatePrograms(g_paramTable);
    DELETE(g_pPrimBuffer)
    DELETE(g_pPrimBufferCopy)
    g_pPrimBuffer = new PrimitiveBuffer(0x100000, 3);
    g_pPrimBufferCopy = new PrimitiveBuffer(0x10000, 3);
    g_world = Vectormath::Aos::Matrix4::Identity();
    int screenWidth = Resource::GetScreenWidth();
    int screenHeight = Resource::GetScreenHeight();
    float width = screenWidth * g_resolutionScalar;
    float height = g_resolutionScalar * screenHeight;
    g_pPrimBuffer->SetCoordinateSpace(width, height, true, false);
    g_pPrimBufferCopy->SetCoordinateSpace(1.0f, 1.0f, true, false);
    g_pPrimBuffer->SetCoordinateSpaceUV(1.0f, -1.0f, 0.0f, 1.0f);
    g_pPrimBufferCopy->SetCoordinateSpaceUV(1.0f, -1.0f, 0.0f, 1.0f);
    g_proj = Vectormath::Aos::Perspective(g_fovY * (3.14159f / 180.0f), width / height, g_nearZ, g_farZ);
    if (g_bReversed)
        g_proj.rows[0] = -g_proj.rows[0];
    g_shadowHalfX = 15.0f;
    g_shadowHalfY = 10.0f;
    SetLightDirection(FVec3(0.25f, 1.0f, 0.5f), FVec3(0.0f, 0.0f, 0.0f));
    PostEffects::Init();
    if (DeviceSupportShadows()) {
        if (!g_pShadowBuffer)
            g_pShadowBuffer = new Texture(0x300, 0x300, true, -1, 0, 0, false);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    g_pFrameBuffer = 0;
}

inline void CopyRows(Matrix44& to, const Matrix44& from) {
    for (int i = 0; i < 4; i++)
        to.Row(i) = from.Row(i);
}

/** Everything with depth: the camera, the shadows, the screen's models, the dark edge, the string and the particles. */
void Render3D(bool renderScreen) {
    float aspect = GetLogicalWidth() / GetLogicalHeight();
    g_proj = Vectormath::Aos::Perspective(g_fovY * (3.14159f / 180.0f), aspect, g_nearZ, g_farZ);
    if (g_bReversed)
        g_proj.rows[0] = -g_proj.rows[0];
    /* The camera could be tilted here, but the angle is always 0. */
    Matrix44 roll = Matrix44::RotationZ(0.0f);
    g_cameraWobble *= -0.8f;
    g_eyePos = g_cameraPos + FVec3(0.0f, g_cameraWobble, 0.0f);
    FVec3 direction = g_eyePos - g_focusPos;
    g_eyeDir = direction / Length(direction);
    Matrix44 view;
    view.LookAt(g_eyePos, g_focusPos, g_cameraUp);
    CopyRows(g_view, view);
    (Matrix44&)g_viewproj = g_view * (roll * (const Matrix44&)g_proj);
    Matrix44 clip = g_view * (roll * (const Matrix44&)g_proj);
    CopyRows(g_clipviewproj, clip);
    CopyRows((Matrix44&)g_projectviewproj, clip);
    g_reflectAlpha = 1.0f;
    g_frustumClip.Init(g_clipviewproj);
    if (g_pGame) {
        float ambient = g_pGame->config.ambient;
        g_ambientcol = FVec3(ambient, ambient, ambient);
        float diffuse = g_pGame->config.diffuse;
        g_lightcol = FVec3(diffuse, diffuse, diffuse);
    }
    float blend = 0.0f;
    g_paramTable.Set(ParamTable::kViewProj, &g_viewproj);
    g_paramTable.Set(ParamTable::kLightCol, &g_lightcol);
    g_paramTable.Set(ParamTable::kAmbientCol, &g_ambientcol);
    g_paramTable.Set(ParamTable::kCubeMap, g_pCubeMapTex);
    /* ORIGINAL BEHAVIOR: the table keeps this address after the function has ended. */
    g_paramTable.Set(ParamTable::kBlend, &blend);
    g_paramTable.Set(ParamTable::kReflectAlpha, &g_reflectAlpha);

    /* Shadows need a fast device, and are left out at the lowest quality. */
    if (DeviceSupportShadows() && g_playerState.quality <= 1) {
        glDisable(GL_CULL_FACE);
        g_pShadowBuffer->BeginFramebuffer(true);
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glDepthFunc(GL_LEQUAL);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        SetShadowPass(true);
        g_pCurrentScreen->RenderFrameShadowBuffer();
        SetShadowPass(false);
        glCullFace(g_bReversed ? GL_FRONT : GL_BACK);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        g_pShadowBuffer->EndFramebuffer();
    }

    Resource::SetPrimaryFramebuffer();
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glStencilMask(0xff);
    glDepthFunc(GL_LEQUAL);
    glClearColor(1.0f / 255.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    u8 quality = g_playerState.quality;
    if (renderScreen == true) {
        if (DeviceSupportShadows() && quality <= 1)
            EnableShadowMap(true);
        g_pCurrentScreen->RenderFrame3D();
        if (DeviceSupportShadows())
            EnableShadowMap(false);
    }

    if (quality == 0) {
        /* At the best quality the edge of the screen gets darker: between a circle that touches the middle of each side
           and one that is larger. Each step does a tenth of all four sides. */
        g_pPrimBuffer->SetTexture(0);
        g_pPrimBuffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
        float halfWidth = GetLogicalWidth() * 0.5f;
        float halfHeight = GetLogicalHeight() * 0.5f;
        float part = 0.0f;
        for (int i = 0; i < 10; i++) {
            float from = (part - 0.5f) * 2.0f;
            part += 0.1f;
            float to = (part - 0.5f) * 2.0f;
            float inner0 = 1.0f / sqrtf(from * from + 1.0f);
            float inner1 = 1.0f / sqrtf(to * to + 1.0f);
            float outer0 = inner0 * 1.7f;
            float outer1 = inner1 * 1.7f;
            g_pPrimBuffer->AddQuad(FVec2(halfWidth + halfWidth * (from * outer0), halfHeight + halfHeight * outer0),
                                   FVec2(halfWidth + halfWidth * (to * outer1), halfHeight + halfHeight * outer1),
                                   FVec2(halfWidth + halfWidth * (to * inner1), halfHeight + halfHeight * inner1),
                                   FVec2(halfWidth + halfWidth * (from * inner0), halfHeight + halfHeight * inner0),
                                   0xff000000, 0xff000000, 0, 0);
            g_pPrimBuffer->AddQuad(FVec2(halfWidth + halfWidth * (from * outer0), halfHeight - halfHeight * outer0),
                                   FVec2(halfWidth + halfWidth * (to * outer1), halfHeight - halfHeight * outer1),
                                   FVec2(halfWidth + halfWidth * (to * inner1), halfHeight - halfHeight * inner1),
                                   FVec2(halfWidth + halfWidth * (from * inner0), halfHeight - halfHeight * inner0),
                                   0xff000000, 0xff000000, 0, 0);
            g_pPrimBuffer->AddQuad(FVec2(halfWidth - halfWidth * outer0, halfHeight - halfHeight * (from * outer0)),
                                   FVec2(halfWidth - halfWidth * outer1, halfHeight - halfHeight * (to * outer1)),
                                   FVec2(halfWidth - halfWidth * inner1, halfHeight - halfHeight * (to * inner1)),
                                   FVec2(halfWidth - halfWidth * inner0, halfHeight - halfHeight * (from * inner0)),
                                   0xff000000, 0xff000000, 0, 0);
            g_pPrimBuffer->AddQuad(FVec2(halfWidth + halfWidth * outer0, halfHeight - halfHeight * (from * outer0)),
                                   FVec2(halfWidth + halfWidth * outer1, halfHeight - halfHeight * (to * outer1)),
                                   FVec2(halfWidth + halfWidth * inner1, halfHeight - halfHeight * (to * inner1)),
                                   FVec2(halfWidth + halfWidth * inner0, halfHeight - halfHeight * (from * inner0)),
                                   0xff000000, 0xff000000, 0, 0);
        }
    }
    if (renderScreen == true)
        g_pCurrentScreen->RenderFramePostCopy3D();

    if (g_pTether) {
        SetModelMatrix(Matrix44::Identity(), 1.0f);
        g_pTether->Update(1.0f / 60.0f);
        if (g_pPoppit->shown > 0.0f)
            g_pTether->Render(g_pTetherTex);
    }
    glDepthMask(GL_FALSE);
    glEnable(GL_DEPTH_TEST);
    SetModelMatrix(Matrix44::Identity(), 1.0f);
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->paused)
        g_pParticle->Update(0.0f, g_view, 0.0f);
    else
        g_pParticle->Update(g_frameDeltaTime, g_view, g_particleScrollX);
    g_pParticle->Render();
}

/** What lies over the level: the glow, the white flash, the panel of the shop and the screen's own pictures. */
void Render2D(bool renderScreen) {
    if (!g_pPrimBuffer)
        return;
    float width = GetLogicalWidth();
    float height = GetLogicalHeight();
    g_pPrimBuffer->SetCoordinateSpace(width, height, true, false);
    g_pPrimBuffer->SetCoordinateSpaceUV(1.0f, -1.0f, 0.0f, 1.0f);
    if (GetEnableOffscreenRender())
        PostEffects::RenderBloom(g_pCopyBuffer, false);
    if (g_whiteOut > 0.0f && g_pPrimBuffer) {
        float width = GetLogicalWidth();
        float height = GetLogicalHeight();
        float whiteOut = g_whiteOut;
        g_pPrimBuffer->SetTexture(0);
        g_pPrimBuffer->SetBlendMode(PrimitiveBuffer::BLEND_ADD);
        u32 light = (u32)(whiteOut * 255.0f);
        if (light > 255)
            light = 255;
        u32 colour = light | light << 8 | light << 16 | 0xff000000;
        g_pPrimBuffer->AddQuad(FVec2(0.0f, 0.0f), FVec2(width, 0.0f), FVec2(width, height), FVec2(0.0f, height), colour,
                               colour, colour, colour);
    }
    Menu::Poppit* poppit = GetPoppit();
    if (poppit) {
        poppit->Update(1.0f / 60.0f);
        poppit->Render(g_pPrimBuffer);
    }
    if (renderScreen == true)
        g_pCurrentScreen->RenderFrame2D(g_pPrimBuffer);
}

template <class T> static inline void SafeDelete(T*& pointer) {
    if (pointer) {
        delete pointer;
        pointer = 0;
    }
}

/** Draws everything, and takes care of the start of the app and the loading of the next screen. */
void RenderFrame() {
    float width = GetLogicalWidth();
    float height = GetLogicalHeight();
    g_ticks++;
    if (!g_bInitialised || g_ticks <= 1) {
        g_bInitialised = InitialiseStep(g_initStep);
        if (g_bInitialised == true && g_ticks != 0) {
            /* The app starts with a run, not with the main menu. */
            StartTransition();
            g_pPendingScreen = g_pGame;
            BeginUpdateHandler();
            StartTransition();
        }
    } else {
        bool changing = true;
        if (g_bLoaded) {
            bool entering = IsEnteringTransition();
            changing = IsInTransition();
            if (entering)
                changing = true;
        }
        if (changing == true && !Menu::GetPage(0)) {
            if (!IsEnteringTransition())
                g_bLoaded = g_pCurrentScreen->LoadStep(g_loadStep++);
            if (g_bLoaded && !IsEnteringTransition()) {
                if (IsInTransition() == true) {
                    /* The loading screen stays for at least a second. */
                    if ((u32)GetTransitionTicks() > Resource::OneSecondInTicks()) {
                        EndTransition();
                        if (!g_bHaveEntered) {
                            g_pCurrentScreen->Enter();
                            g_bHaveEntered = true;
                        }
                    }
                } else if (!g_bHaveEntered) {
                    g_pCurrentScreen->Enter();
                    g_bHaveEntered = true;
                }
            }
        }
    }
    bool loading = false;
    if (g_bLoaded && g_bHaveEntered) {
        Render3D(true);
        glDepthMask(GL_FALSE);
        glDisable(GL_DEPTH_TEST);
        Render2D(true);
        g_loadTip = VeryRandom::Get() % 10;
    } else {
        glDisable(GL_BLEND);
        glDisable(GL_CULL_FACE);
        float light = g_bInitialised ? 1.0f : 0.0f;
        glClearColor(light, light, light, 1.0f);
        glStencilMask(0xff);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        glDepthMask(GL_FALSE);
        glDisable(GL_DEPTH_TEST);
        Render2D(false);
        bool noPage = Menu::GetPage(0) == 0;
        bool haveTexture = g_pLoadingTex != 0;
        loading = noPage & haveTexture;
    }
    Menu::RenderPage(g_pPrimBuffer, 0);
    Menu::RenderPage(g_pPrimBuffer, 1);
    if (g_pCurrentScreen)
        g_pCurrentScreen->RenderFramePostMenu2D(g_pPrimBuffer);
    g_ToolTipManager.Render(g_pPrimBuffer);
    if (g_pPoppit && !Menu::GetPage(0))
        g_pPoppit->SetVisible(false);
    RenderTransition(g_pPrimBuffer);
    UpdateTransition();
    if (g_bHaveEntered)
        SafeDelete(g_pSplashTex);
    if (loading == true) {
        FVec2 centre(width * 0.5f, height * 0.5f);
        if (g_pSplashTex) {
            /* The logos of the publisher and of the game, on black. */
            g_pPrimBuffer->SetTexture(0);
            g_pPrimBuffer->SetBlendMode(PrimitiveBuffer::BLEND_NONE);
            g_pPrimBuffer->AddQuad(FVec2(0.0f, 0.0f), FVec2(width, 0.0f), FVec2(width, height), FVec2(0.0f, height), 0, 0, 0, 0);
            u32 textureWidth = g_pSplashTex->width;
            u32 textureHeight = g_pSplashTex->height;
            FVec2 half(textureWidth * 0.5f, textureHeight * 0.5f);
            g_pPrimBuffer->SetTexture(g_pSplashTex);
            g_pPrimBuffer->AddQuad(FVec2(centre.x - half.x, centre.y - half.y), FVec2(centre.x + half.x, centre.y - half.y),
                                   FVec2(centre.x + half.x, centre.y + half.y), FVec2(centre.x - half.x, centre.y + half.y),
                                   FVec2(0.0f, 0.0f), FVec2(1.0f, 0.0f), FVec2(1.0f, 1.0f), FVec2(0.0f, 1.0f), 0xffffffff,
                                   0xffffffff, 0xffffffff, 0xffffffff);
        } else {
            if (g_bBackPressed)
                g_bBackPressed = false;
            g_pPrimBuffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
            g_pPrimBuffer->SetTexture(g_pLoadingBackTex);
            g_pPrimBuffer->AddQuad(FVec2(centre.x - 65.0f, centre.y - 65.0f), FVec2(centre.x + 65.0f, centre.y - 65.0f),
                                   FVec2(centre.x + 65.0f, centre.y + 65.0f), FVec2(centre.x - 65.0f, centre.y + 65.0f),
                                   FVec2(0.0f, 0.0f), FVec2(1.0f, 0.0f), FVec2(1.0f, 1.0f), FVec2(0.0f, 1.0f), 0xffffffff,
                                   0xffffffff, 0xffffffff, 0xffffffff);
            g_pPrimBuffer->SetClip(0.0f, 0.0f, width, height);
            RenderLoadingTexture(centre, 32.0f);
            /* ORIGINAL BEHAVIOR: looks whether font 16 is there, but writes with font 15. */
            if (g_pTrueTypeFont[16] && g_loadStep >= 5) {
                const char* tip = GetLoc(g_loadTip + 472, Resource::GetLocale());
                g_pPrimBuffer->Print(g_pTrueTypeFont[15], FVec2(centre.x + 0.0f, centre.y + 100.0f), g_trueTypeFontSize[15], 1.0f,
                                     0xff000000, 5, tip);
            }
        }
    }
    glDepthMask(GL_FALSE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    if (g_pPrimBuffer)
        g_pPrimBuffer->Render(false, g_bRender2d);
    if (g_pParticle) {
        g_pParticle->Render2D();
        g_pParticle->Advance();
    }
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glDepthFunc(GL_LEQUAL);
    glStencilMask(0xff);
    if (g_bReversed)
        glCullFace(GL_FRONT);
    else
        glCullFace(GL_BACK);
    FreeTypeFont::UpdateCache();
}

/** One frame: the touches, the current screen, the player's account, and the change to another screen. */
void UpdateFrame() {
    if (g_bAbortFlag) {
        g_bAbortFlag = false;
        Menu::ClearState();
        Menu::Flush(true, 0);
        Menu::Flush(true, 1);
        SetUpdateHandler(HANDLER_FRONT_END);
    }
    g_bWasTouching = g_bIsTouching;
    g_bIsTouching = TouchTestRect(FVec2(0.0f, 0.0f), FVec2(GetLogicalWidth(), GetLogicalHeight()), 0, false);
    g_frameDeltaTime = Resource::GetTimeElapsed();
    if (g_bLoaded && g_bHaveEntered) {
        /* Ten slow frames in a row (below 55 a second) turn the performance warning on. */
        if (g_frameDeltaTime > 1.0f / 55.0f) {
            g_frameOutCounter++;
            if (g_frameOutCounter >= 10) {
                g_bPerformanceWarningTripped = true;
                g_bPerformanceWarning = true;
            }
        } else {
            g_frameOutCounter = 0;
            g_bPerformanceWarning = false;
        }
        g_pCurrentScreen->UpdateFrame(g_frameDeltaTime);
        if (g_bAttemptPause && !(g_pGame->world->player->data.spawnTime > 0.0f)) {
            SetPaused(true);
            g_bAttemptPause = false;
        }
        if (!g_playerState.owner.IsSet()) {
            if (Resource::GetHashPlayerID().IsSet()) {
                /* The first player to sign in gets the save game that was made without an account. */
                if (!g_playerState.LoadState()) {
                    g_playerState.owner = Resource::GetHashPlayerID();
                    g_playerState.dirty = true;
                    g_playerState.SaveState();
                    PlayerState empty;
                    empty.Reset();
                    empty.SaveState();
                }
            }
        } else {
            Resource::HashPlayerID player = Resource::GetHashPlayerID();
            if (g_playerState.owner != player) {
                /* Another player signed in: their own save game, and back to the menu. */
                g_playerState.SaveState();
                g_playerState.LoadState();
                Menu::ClearState();
                Menu::Flush(true, 0);
                Menu::Flush(true, 1);
                SetUpdateHandler(HANDLER_FRONT_END);
                g_bAttemptPause = false;
            }
        }
        bool covered = IsInTransition();
        if (g_bScreenChangeRequested && covered == true)
            BeginUpdateHandler();
    }
    if (!Menu::UpdatePage(1.0f / 60.0f, 1))
        Menu::UpdatePage(1.0f / 60.0f, 0);
    GenericModel::UpdateAsync();
    Texture::UpdateAsync();
    Prefab::UpdateAsync();
    GameConfig::Get();
    /* Asks the store for its products every ten seconds until they are there. */
    if (m_EnableIAPChecking) {
        static u32 s_framesSinceRequest = 600;
        if (++s_framesSinceRequest > 600) {
            ImplicitRequestProductData();
            s_framesSinceRequest = 0;
        }
    }
    m_EnableIAPChecking = true;
}

}  // namespace AppMain
