#pragma once
#include "AsyncFile.h"
#include "Analytics.h"
#include "types.h"

typedef unsigned long long u64;

class Texture;

/** A friend's Facebook picture on the leaderboard. */
struct LeaderboardIcon {
    u32 friendId;       /* 0x0, as from facebook_GetLeaderboardID */
    Texture* texture;   /* 0x4 */
    bool pixelsReady;   /* 0x8: Java has the picture, but it is not in the texture yet */
    bool loaded;        /* 0x9 */
};

/** One line of a text that is being drawn. */
struct LineInfo {
    char text[256];
    int width;          /* 0x100 */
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

class AudioEffect;

namespace Resource {
extern char g_saveDataPath[256], g_saveDataID[256], g_deviceID[256], g_searchPath[512];
extern int g_fontRegion, g_gameRegion, g_currentLocale, g_deviceVariant, g_width, g_height;
extern u32 g_archiveCount;
extern u32 g_touchID[5], g_touchFramesSinceBegan[5];
extern bool g_bTouchTap[5], g_bTouchDrag[5], g_bTouchHold[5], g_bTouchMoved[5], g_render3d;
extern FVec2 g_touchStartPosition[5], g_touchPosition[5], g_touchEndPosition[5], g_touchDragDelta[5];
extern FVec3 g_accelerometerPosition;
extern const char* g_szLastProduct;
extern LeaderboardIcon m_pLeaderboardFBIcons[50];
extern bool g_bSupportShadows;
extern double g_lastTime;
extern char* g_pCompanionAppCertData;  /* sent to the PlayStation server with a voucher request */
extern u32 g_uCompanionAppCertDataSize;
extern LineInfo g_tempLineInfo[10];
extern int g_formatLineCount, g_formatLineHeight, g_formatBoundWidth, g_formatBoundHeight;

bool Init();
bool ClosePak();
/** What a notification of the phone is about. */
enum NotificationMessageType { NOTIFICATION_0, NOTIFICATION_STICKERS, NOTIFICATION_COSTUMES, NOTIFICATION_DAILY_PRIZE = 4 };
/** Lets the phone show a message after some time, or takes the message back. */
void SetupLocalNotification(NotificationMessageType type, int seconds, int value, bool on, const char* format, int value2);
AudioEffect* LoadAudioEffect(const char* name);
bool FileExists(const char* name, const char* extension);
int RequestFile(const char* name, const char* extension, AsyncFile::Priority priority);
char* LoadFile(const char* name, const char* extension);
char* LoadFile(const char* name, const char* extension, u32& outSize);
int GetLocale();
void SetSystemFramebuffer();
u32 GetDepthTextureIndex();
void DetectGpuCapabilities();
void UpdateLocale();
void InvalidateFacebookTexures();
bool FacebookShare(int type, const char* title, const char* text, const char* picture);
void OnTouchBegan(u32 touch, float x, float y, bool rear);
void OnTouchMoved(u32 touch, float x, float y);
void OnTouchEnded(u32 touch, float x, float y);
void ResetTouches();
u64 GetTime();
}
