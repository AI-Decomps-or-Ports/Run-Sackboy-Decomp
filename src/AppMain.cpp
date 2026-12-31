#include "AppMain.h"

namespace AppMain {

bool GetPerformanceWarning() { return g_bPerformanceWarning; }
bool GetPerformanceWarningTripped() { return g_bPerformanceWarningTripped; }
void SetParticleScrollX(float scroll) { g_particleScrollX = scroll; }

/** Fills the screen with white; it then fades out. */
void WhiteOut() { g_whiteOut = 1.0f; }
float GetWhiteOut() { return g_whiteOut; }
void SetWhiteOut(float amount) { g_whiteOut = amount; }

/** Whether the game configuration lets the player watch an advert for a Save-Me Heart. */
bool AllowSaveMeHeartAdverts() { return g_pGame->config.saveMeHeartAdverts == 1; }
Game* GetGame() { return g_pGame; }
float GetMusicVolume() { return g_musicVolume; }
bool GetSFXEnabled() { return g_sfxOn; }
void SetSFXEnabled(bool enabled) { g_sfxOn = enabled; }
PlayerState* GetPlayerState() { return &g_playerState; }
void SetUsedHeart(bool used) { g_bUsedHeart = used; }
bool GetUsedHeart() { return g_bUsedHeart; }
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

bool OwnsSantaCostume() { return (g_playerState.purchases & PURCHASE_SANTA_COSTUME) != 0; }
void SetCreditsScoreboard(Prop* scoreboard) { g_pGame->world->SetCreditsScoreboard(scoreboard); }

void SetCostumeScreenActive(bool active) {
    if (g_pFrontEnd)
        g_pFrontEnd->costumeScreenActive = active;
}

void SetCustomScreenActive(bool active) {
    if (g_pFrontEnd)
        g_pFrontEnd->customScreenActive = active;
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

void RefreshCostume() {
    if (g_pFrontEnd)
        g_pFrontEnd->RefreshCostume();
}

void SetMissionConfettiActive(bool active) {
    if (g_pGame)
        g_pGame->world->missionConfettiActive = active;
}

void EnableIAPChecking() { m_EnableIAPChecking = true; }
void DisableIAPChecking() { m_EnableIAPChecking = false; }

/** Asks the store for its product list unless it is already there. */
void ImplicitRequestProductData() {
    if (!Resource::IapProductDataAvailable())
        Resource::IapRequestProductData();
}

bool OwnsDoubleBubble() { return (g_playerState.progress & PROGRESS_DOUBLE_BUBBLE) != 0; }
bool OwnsFreeBoosts() { return (g_playerState.purchases & PURCHASE_FREE_BOOSTS) != 0; }
bool OwnsMoreGoodies() { return (g_playerState.purchases & PURCHASE_MORE_GOODIES) != 0; }
bool OwnsAutoShield() { return (g_playerState.purchases & PURCHASE_AUTO_SHIELD) != 0; }

bool OwnsAllRedeemables() {
    return OwnsDoubleBubble() && OwnsFreeBoosts() && OwnsMoreGoodies() && OwnsAutoShield() && OwnsSantaCostume();
}

void EnableBackQuit(bool enable) { g_bBackCanQuit = enable; }
FrontEnd* GetFrontEnd() { return g_pFrontEnd; }
StickerBook* GetPoppit() { return g_pPoppit; }
Tether* GetTether() { return g_pTether; }
Texture* GetTetherTex() { return g_pTetherTex; }
Menu::NagPage* GetActiveNag() { return g_pNagPage; }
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
bool GetMaxSpeed() { return g_bMaxSpeed; }
bool GetHalfSpeed() { return g_bHalfSpeed; }
void SetBoostUp() { g_bBoostUp = true; }

void SetTutorialActive(bool active) { g_pGame->world->SetTutorialActive(active); }
int GetTutorialTriggerCount() { return g_pGame->world->tutorialTriggerCount; }
void TutorialTrigger() { g_pGame->world->TutorialTrigger(); }
void ResetTutorialTrigger() { g_pGame->world->ResetTutorialTrigger(); }
int GetTutorialStage() { return g_pGame->world->tutorialStage; }
void SetCreditsActive(bool active) { g_pGame->creditsActive = active; }
bool GetTutorialActive() { return g_pGame->world->tutorialActive & !GetCreditsActive(); }
bool GetCreditsActive() { return g_pGame->creditsActive; }
void SetTutorialDashAllowed(bool allowed) { g_pGame->world->SetTutorialDashAllowed(allowed); }
bool GetTutorialDashAllowed() { return g_pGame->world->GetTutorialDashAllowed(); }
void ResetWorldFromOptions() { g_pGame->world->ResetWorldFromOptions(); }

float GetResolutionScalar() { return g_resolutionScalar; }
float GetResolutionScalarRecip() { return g_resolutionScalarRecip; }
ParamTable* GetParamTable() { return &g_paramTable; }
PrimitiveBuffer* GetPrimitiveBuffer() { return g_pPrimBuffer; }
Particle::Manager* GetParticleSystem() { return g_pParticle; }
void SavePlayerState() { g_playerState.SaveState(); }
Analytics* GetAnalytics() { return &g_analytics; }
ToolTipManager* GetToolTipManager() { return &g_ToolTipManager; }

/** Each continue in a run costs one heart more than the last. */
int GetHeartsNeededToContinue() { return g_pGame->continuesUsed + 1; }

void SetCameraFocus(const FVec3& focus) { g_focusPos = focus; }
void SetCameraPos(const FVec3& pos) { g_cameraPos = pos; }
void SetCameraUp(const FVec3& up) { g_cameraUp = up; }
void SetCameraFov(float fovY) { g_fovY = fovY; }
void SetCameraWobble(float wobble) { g_cameraWobble = wobble; }
float GetCameraFov() { return g_fovY; }
const Matrix44& GetView() { return g_view; }
const Matrix44& GetProj() { return g_proj; }
const Matrix44& GetViewProj() { return g_viewproj; }
const FVec3& GetEyePos() { return g_eyePos; }
const FVec3& GetEyeDir() { return g_eyeDir; }
const FrustumClip& GetFrustumClip() { return g_frustumClip; }
void SetDiffuseColour(const FVec3& colour) { g_lightcol = colour; }
void SetAmbientColour(const FVec3& colour) { g_ambientcol = colour; }
const FVec3& GetDiffuseColour() { return g_lightcol; }
const FVec3& GetAmbientColour() { return g_ambientcol; }
const Matrix44& GetLightViewProj() { return g_lightViewProj; }
const Matrix44& GetShadowViewProj() { return g_shadowViewProj; }

/** Does nothing in the released Android build. */
void InitCopyBuffer() {}

bool DeviceSupportShadows() {
    bool highEnd = Resource::GetDeviceVariant() == 3;
    return Resource::SupportOpenGLES3() | highEnd;
}

void PauseAudio() {
    AudioManager::g_audioManager.Pause();
    AudioPauseMusic();
}

void StopAudio() { AudioManager::g_audioManager.Stop(); }

/** Always null in the released Android build. */
const char* GetThemeString(int theme) { return 0; }

void AddToolTip(const char* text, int icon, AudioFX::ID sound) { g_pGame->AddToolTip(text, icon, sound); }

void SetCurrentNagShopProduct(const char* product) { g_nagProduct = product; }
const char* GetCurrentNagShopProduct() { return g_nagProduct; }
void SetShadowPass(bool shadowPass) { g_bShadowPass = shadowPass; }
bool GetShadowPass() { return g_bShadowPass; }
bool GetReversed() { return g_bReversed; }
void SetReversed(bool reversed) { g_bReversed = reversed; }
Texture* GetFrameBufferTex() { return g_pFrameBuffer; }
Texture* GetShadowBufferTex() { return g_pShadowBuffer; }
Texture* GetCopyBufferTex() { return g_pCopyBuffer; }
float GetFrameDeltaTime() { return g_frameDeltaTime; }
void SetRender2d(bool render2d) { g_bRender2d = render2d; }

/** Does nothing in the released Android build. */
void RenderSaveIcon() {}

bool IsTouching() { return g_bIsTouching; }
bool WasTouching() { return g_bWasTouching; }
u32 GetTicks() { return g_ticks; }
void SetAbortFlag() { g_bAbortFlag = true; }
bool IsEnteringTransition() { return g_bEnterTransition; }
bool IsInTransition() { return g_bInTransition; }
float GetTransitionTicks() { return g_transitionTicks; }

}  // namespace AppMain
