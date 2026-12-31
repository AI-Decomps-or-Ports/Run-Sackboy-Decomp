#include "Resource.h"

#include <GLES2/gl2.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

namespace Resource {

void SetSaveDir(const char* path) {
    memset(g_saveDataPath, 0, sizeof(g_saveDataPath));
    strcpy(g_saveDataPath, path);
}

void SetSaveID(const char* id) {
    memset(g_saveDataID, 0, sizeof(g_saveDataID));
    strcpy(g_saveDataID, id);
}

void SetUniqueDeviceID(const char* id) {
    memset(g_deviceID, 0, sizeof(g_deviceID));
    strcpy(g_deviceID, id);
}

int GetFontRegion() { return g_fontRegion; }
void InitGameRegion() { g_gameRegion = 0; }
int GetGameRegion() { return g_gameRegion; }
int GetLocale() { return g_currentLocale; }

/** File extension of models and textures in the data files. */
const char* GetModelExt() { return "adrenomodel"; }
const char* GetTextureExt() { return "atc"; }

int GetDeviceVariant() { return g_deviceVariant; }

/** Always 6 in the Android build. */
int GetDevice() { return 6; }

/** Always 3 in the Android build. */
int GetOrient() { return 3; }

int GetScreenWidth() { return g_width; }
int GetScreenHeight() { return g_height; }
bool SupportPostEffects() { return true; }
bool SupportOpenGLES3() { return g_bHaveOpenGLES3; }

void SetSystemFramebuffer() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, g_width, g_height);
}

void SetPrimaryFramebuffer() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, g_width, g_height);
}

u32 GetDepthTextureIndex() { return 0; }
bool BeginRender2D() { return true; }

void SetSearchPath(const char* path) {
    if (!path)
        path = "";
    memcpy(g_searchPath, path, strlen(path) + 1);
}

Pak::Archive** GetArchive(int& outCount) {
    outCount = g_archiveCount;
    return g_pArchive;
}

float OneFrameInSeconds() { return 1.0f / 60.0f; }
int OneSecondInTicks() { return 60; }

/** Nanoseconds, from a clock that only runs forward. */
u64 GetTime() {
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (long long)now.tv_sec * 1000000000 + now.tv_nsec;
}

float GetTimeInSeconds(u64 time) { return (float)((double)time / 1000000000.0); }

void Close() { ClosePak(); }

bool TouchIsRear(int touch) { return false; }
bool TouchGetActive(int touch) { return g_touchID[touch] != 0; }
bool TouchGetTap(int touch) { return g_bTouchTap[touch]; }
bool TouchGetDrag(int touch) { return g_bTouchDrag[touch]; }
bool TouchGetHold(int touch) { return g_bTouchHold[touch]; }
FVec2 TouchGetStartPosition(int touch) { return g_touchStartPosition[touch]; }
FVec2 TouchGetPosition(int touch) { return g_touchPosition[touch]; }
FVec2 TouchGetEndPosition(int touch) { return g_touchEndPosition[touch]; }
FVec2 TouchGetDragDelta(int touch) { return g_touchDragDelta[touch]; }
int GetMaxTouch() { return 5; }
FVec3 AccelerometerGetPosition() { return g_accelerometerPosition; }

void ResetTouchDragDelta(u32 touch) {
    g_touchDragDelta[touch].x = 0.0f;
    g_touchDragDelta[touch].y = 0.0f;
}

void OnUpdateAccelerometer(float x, float y, float z) {
    g_accelerometerPosition.x = x;
    g_accelerometerPosition.y = y;
    g_accelerometerPosition.z = z;
}

bool DocumentFileExists(const char* path) {
    FILE* file = fopen(path, "rb");
    if (!file)
        return false;
    fclose(file);
    return true;
}

// Features of other platforms. They do nothing in the Android build.
void PerformInitialLogins() {}
void OpenAppStoreReview() {}
void PostAchievement(u32 achievement, float percent, const char* name) {}
void PlayVideo() {}
bool IsVideoFinished() { return true; }

void OpenURL(const char* url) { droid_OpenURL(url); }
float ScreenGetDisplayDensity() { return GetDisplayDensity(); }
int StringHeight(int fontSize) { return fontSize + 4; }
void InitRender3d() { g_render3d = true; }

// Online play. The Android build has none: these are all empty.
bool NetActivityValid() { return true; }
int NetGetActivity() { return 0; }
bool NetStartFindActivity() { return false; }
bool NetIsInviteActive() { return false; }
void NetSetInviteActive(bool active) {}
void NetHandleInvite() {}
bool NetLeaderboardIsOpen() { return false; }
void NetLeaderboardBeginDisplay() {}
void NetLeaderboardSubmitWorldRank(u64 rank) {}
void NetLeaderboardSubmitOnlineRank(u64 rank) {}
void NetLeaderboardSubmitLapTime(int, int, int) {}
bool NetIsAuthenticated() { return true; }
bool NetSessionActive() { return false; }
bool NetConnectedAsHost() { return false; }
bool NetIsConnected() { return false; }
bool NetCreateSession(bool, bool) { return false; }
bool NetOpenLobby() { return false; }
bool NetCloseLobby() { return false; }
int NetGetHostCount() { return 0; }
bool NetJoinGame(int host) { return false; }
bool NetEndSession() { return false; }
bool NetSendData(void* data, u32 size) { return false; }
void NetSetReceiveCallback(void (*callback)(u8* data, u32 size)) {}
const char* NetGetHostName(int host) { return 0; }
bool NetUpdatePeerList() { return false; }
int NetGetCurrentPlayerCount() { return 0; }
int NetGetPeerCount() { return 0; }
const char* NetGetPeerName(int peer) { return 0; }
const char* NetGetMyPeerName() { return 0; }

// The store.
bool IapAvailable() { return iap_PurchaseAvailable(); }
void IapRequestProductData() { iap_RequestProductData(); }
bool IapProductDataAvailable() { return iap_ProductDataAvailable(); }
int IapGetProductCount() { return iap_GetProductCount(); }

int IapFindProduct(const char* id) {
    g_szLastProduct = id;
    return iap_FindProduct(id);
}

const char* IapGetProductPriceString(int product) { return iap_GetProductPriceString(product); }

/** ORIGINAL BEHAVIOR: nothing can be bought until InitRender3d has run. */
bool IapRequestPurchase(int product) {
    if (g_render3d)
        return iap_RequestPurchase(product);
    return false;
}

bool IapPurchaseSucceeded() { return iap_PurchaseSucceeded(); }
bool IapPurchaseFailed() { return iap_PurchaseFailed(); }
bool IapPurchaseCancelled() { return iap_PurchaseCancelled(); }
void IapResetPurchase() { iap_ResetPurchase(); }
void IapRestoreCompletedTransactions() {}
int IapGetRestorePurchaseState() { return 0; }
const char* IapGetLastProduct() { return g_szLastProduct; }

const char* GetUniqueUserID() { return "ANDROIDUSER"; }
const char* GetUniqueDeviceID() { return g_deviceID; }

// PlayStation voucher codes for the other LittleBigPlanet games.
const char* PSNGetRegion() { return droid_GetRegion(); }
bool NetRequestVoucherFailed() { return droid_NetRequestVoucherFailed(); }
bool NetRequestVoucherSucceeded() { return droid_NetRequestVoucherSucceeded(); }
const char* NetRequestGetVoucherData(u32& outSize) { return droid_NetRequestGetVoucherData(outSize); }
void NetRequestVoucherEnd() { droid_NetRequestVoucherReset(); }

// Downloads of the remote configuration and the advert pictures.
bool NetFileDownloadBegin(const char* url) { return droid_NetFileDownloadBegin(url); }
bool NetFileDownloadFailed() { return droid_NetFileDownloadFailed(); }
bool NetFileDownloadSucceeded() { return droid_NetFileDownloadSucceeded(); }
bool NetFileDownloadPending() { return false; }
void* NetFileDownloadGetData(u32& outSize) { return droid_NetFileDownloadGetData(outSize); }
void NetFileDownloadEnd() { droid_NetFileDownloadEnd(); }

// Typing text. Not available in the Android build.
void TextInputStringDialog(const char* title, const char* message, const char* text) {}
bool TextInputStringDialogActive() { return false; }
void SetTextInputStringDialogActive(bool active) {}
bool TextBeginInput() { return true; }
bool TextEndInput() { return true; }
const char* TextGetInputString() { return ""; }
void SetTextInputString(const char* text) {}

// Facebook.
void FacebookResetScore() { facebook_ResetScore(); }
bool FacebookHasConnection() { return facebook_HasConnection(); }
bool FacebookHasPublishPermissions() { return facebook_HasPublishPermissions(); }
void FacebookRequestPublishPermissions() { facebook_RequestPublishPermissions(); }
void FacebookSetBragSuccess(bool success) { facebook_SetBragSuccess(success); }
bool FacebookGetBragSuccess() { return facebook_GetBragSuccess(); }
void FacebookPostGraphObjectValue(int object, const char* value) {}
void FacebookSendScore(u32 score) { facebook_SendScore(score); }
void FacebookLogin(bool showDialog) { facebook_Login(showDialog); }
bool FacebookRequestingPermissions() { return facebook_RequestingPermissions(); }
bool FacebookLoggingIn() { return facebook_LoggingIn(); }
void FacebookUpdateLeaderboard() { facebook_UpdateLeaderboard(); }
int FacebookGotLeaderboard() { return facebook_GotLeaderboard(); }
int FacebookGetNumLeaderBoardResults() { return facebook_GetNumLeaderBoardResults(); }
void FacebookGetLeaderboardName(char* outName, int index) { facebook_GetLeaderboardName(outName, index); }
u32 FacebookGetLeaderboardID(int index) { return facebook_GetLeaderboardID(index); }
u32 FacebookGetLeaderboardScore(int index) { return facebook_GetLeaderboardScore(index); }
int FacebookGetMyLeaderboardPosition() { return facebook_GetMyLeaderboardPosition(); }
void* FacebookGetProfilePicturePixels(int index) { return facebook_GetFacebookProfilePixels(index); }
bool FacebookGetDataReady(int index) { return facebook_GetProfilePictureDataReady(index); }
bool FacebookGetCostumeBragStatus(int costume) { return facebook_GetBragStatus(costume); }
bool HasAvatar(int index) { return m_pLeaderboardFBIcons[index].texture != 0; }

void CheckNetworkTime() { CheckServerTime(); }
u32 GetNetworkTime() { return GetServerTime(); }
const char* GetLocalNotification() { return 0; }

// Google Analytics.
void AnalyticsInitialiseTracker(const char* id) {}
void AnalyticsEnable(bool enable) { analytics_Enable(enable); }

void AnalyticsSendSocial(const char* screen, const char* network, const char* action, const char* target) {
    analytics_SendSocial(screen, network, action, target);
}

void AnalyticsSendEvent(const char* screen, const char* category, const char* action, const char* label, int value) {
    analytics_SendEvent(screen, category, action, label, value);
}

void AnalyticsSendCustomMetric(const char* screen, AnalyticsMetrics metric, const char* value) {
    analytics_SendCustomMetric(screen, metric, value);
}

void AnalyticsSendCustomDimension(const char* screen, AnalyticsDimensions dimension, const char* value) {
    analytics_SendCustomDimension(screen, dimension, value);
}

// Video adverts.
bool AdvertIsReady(int zone) { return advert_IsReady(zone); }
void AdvertShowAdvert(int zone) { advert_ShowAdvert(zone); }
bool AdvertGetReward(int zone) { return advert_GetReward(zone); }

// System messages. The numbers are string ids; their constants are not named yet.
void ShowSystemSimpleDlg(const char* title, const char* message, const char* button) { ShowSystemMsgAndroid(message); }
void ShowSystemNoInternet() { ShowSystemMsgAndroid(GetLoc(0xd6, g_currentLocale)); }
void ShowSystemIapUnavailable() { ShowSystemMsgAndroid(GetLoc(0xd8, g_currentLocale)); }
void ShowSystemIapNoProductData() { ShowSystemMsgAndroid(GetLoc(0x226, g_currentLocale)); }
void ShowSystemGenericIapError() { ShowSystemMsgAndroid(GetLoc(0xda, g_currentLocale)); }
bool IsShowingSystemError() { return false; }

void PSNSignin() { CompanionUtilSignin(); }
u32 PSNGetLoginState() { return droid_PSNGetLoginState(); }
void PSNSetLoginState(u32 state) { droid_PSNSetLoginState(state); }
bool IsInternetAvailable() { return IsInternetAvailableAndroid(); }

}  // namespace Resource
