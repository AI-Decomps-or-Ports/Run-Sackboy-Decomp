#pragma once
#include "types.h"

typedef unsigned long long u64;
enum AnalyticsMetrics { ANALYTICS_METRIC_0 };
enum AnalyticsDimensions { ANALYTICS_DIMENSION_0 };

namespace Pak { class Archive; }

/** A friend's Facebook picture on the leaderboard. */
struct LeaderboardIcon {
    UNKNOWN(0x0, 0x4);
    void* texture;      /* 0x4, probably; null until the picture is there */
    UNKNOWN(0x8, 0xc);
};

/** The Android side of each service, in Java behind the JNI layer. */
void droid_OpenURL(const char* url);
float GetDisplayDensity();
bool iap_PurchaseAvailable();
bool iap_RequestProductData();
bool iap_ProductDataAvailable();
int iap_GetProductCount();
int iap_FindProduct(const char* id);
const char* iap_GetProductPriceString(int product);
bool iap_RequestPurchase(int product);
bool iap_PurchaseSucceeded();
bool iap_PurchaseFailed();
bool iap_PurchaseCancelled();
void iap_ResetPurchase();
const char* droid_GetRegion();
bool droid_NetRequestVoucherFailed();
bool droid_NetRequestVoucherSucceeded();
const char* droid_NetRequestGetVoucherData(u32& outSize);
void droid_NetRequestVoucherReset();
bool droid_NetFileDownloadBegin(const char* url);
bool droid_NetFileDownloadFailed();
bool droid_NetFileDownloadSucceeded();
void* droid_NetFileDownloadGetData(u32& outSize);
bool droid_NetFileDownloadEnd();
void facebook_ResetScore();
bool facebook_HasConnection();
bool facebook_HasPublishPermissions();
void facebook_RequestPublishPermissions();
void facebook_SetBragSuccess(bool success);
bool facebook_GetBragSuccess();
void facebook_SendScore(u32 score);
void facebook_Login(bool showDialog);
bool facebook_RequestingPermissions();
bool facebook_LoggingIn();
void facebook_UpdateLeaderboard();
int facebook_GotLeaderboard();
int facebook_GetNumLeaderBoardResults();
void facebook_GetLeaderboardName(char* outName, int index);
u32 facebook_GetLeaderboardID(int index);
u32 facebook_GetLeaderboardScore(int index);
int facebook_GetMyLeaderboardPosition();
void* facebook_GetFacebookProfilePixels(int index);
bool facebook_GetProfilePictureDataReady(int index);
bool facebook_GetBragStatus(int costume);
void CheckServerTime();
u32 GetServerTime();
void analytics_Enable(bool enable);
void analytics_SendSocial(const char* screen, const char* network, const char* action, const char* target);
void analytics_SendEvent(const char* screen, const char* category, const char* action, const char* label, int value);
void analytics_SendCustomMetric(const char* screen, AnalyticsMetrics metric, const char* value);
void analytics_SendCustomDimension(const char* screen, AnalyticsDimensions dimension, const char* value);
bool advert_IsReady(int zone);
void advert_ShowAdvert(int zone);
bool advert_GetReward(int zone);
void ShowSystemMsgAndroid(const char* message);
const char* GetLoc(int stringId, int locale);
void CompanionUtilSignin();
u32 droid_PSNGetLoginState();
void droid_PSNSetLoginState(u32 state);
bool IsInternetAvailableAndroid();

extern bool g_bHaveOpenGLES3;

namespace Resource {
extern char g_saveDataPath[256], g_saveDataID[256], g_deviceID[256], g_searchPath[];
extern int g_fontRegion, g_gameRegion, g_currentLocale, g_deviceVariant, g_width, g_height;
extern Pak::Archive* g_pArchive[];
extern int g_archiveCount;
extern int g_touchID[];
extern bool g_bTouchTap[], g_bTouchDrag[], g_bTouchHold[], g_render3d;
extern FVec2 g_touchStartPosition[], g_touchPosition[], g_touchEndPosition[], g_touchDragDelta[];
extern FVec3 g_accelerometerPosition;
extern const char* g_szLastProduct;
extern LeaderboardIcon m_pLeaderboardFBIcons[];

void ClosePak();
int GetLocale();
void SetSystemFramebuffer();
void DetectGpuCapabilities();
void UpdateLocale();
void InvalidateFacebookTexures();
void OnTouchBegan(u32 touch, float x, float y, bool rear);
void OnTouchMoved(u32 touch, float x, float y);
void OnTouchEnded(u32 touch, float x, float y);
void ResetTouches();
}
