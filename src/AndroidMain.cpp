#include "Android.h"

#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "Resource.h"

/* The Android side of the game: the calls into the Java class com.playstation.runsackboyrun.JNI and the main loop. */

// Parts of other modules that are used here. Their own headers describe them in full.
class Analytics {
public:
    int GetTrackerID(const char* tracker);
};
class BufferObject {
public:
    static void AllLost();
    static void RestoreAll();
};
class Texture {
public:
    static void AllLost();
    static void RestoreAll();
};
class FreeTypeFont {
public:
    static void InvalidateCache();
};
namespace Shaders { void ReleasePrograms(); }
namespace Menu { void UpdateLayout(); }
namespace AppMain {
Analytics* GetAnalytics();
void ResetDeviceID();
void Initialise();
void InitGraphics();
void UpdateFrame();
void RenderFrame();
void EnterBackgroundState();
void ResumeAudio();
void Release();
}

JNIEnv* gEnv;
android_app* gState;
AAssetManager* gAssetManager;
int g_buildMonth;
int g_buildYear = 2000;
int g_buildDay = 1;
const char* kStringJNIClassName = "com/playstation/runsackboyrun/JNI";
extern const char* g_buildDate;  // the day the library was built: "Mar 24 2015"
bool g_bHaveOpenGLES3;
char g_szRet[512];               // the last string a Java call returned

jclass jc_JNI;
jmethodID jm_RenderText, jm_RenderTextWidth;
jmethodID jm_PlayMusic, jm_StopMusic, jm_PauseMusic, jm_ResumeMusic, jm_RestartMusic, jm_SetMusicVolume;
jmethodID jm_FacebookLogin, jm_FacebookLogout, jm_FacebookLoggingIn, jm_FacebookRequestingPermissions;
jmethodID jm_FacebookHasPublishPermissions, jm_FacebookHasConnection, jm_FacebookRequestPublishPermissions;
jmethodID jm_FacebookSetBragSuccess, jm_FacebookGetBragSuccess, jm_FacebookShare, jm_FacebookBrag;
jmethodID jm_FacebookSendScore, jm_FacebookUpdateLeaderboard, jm_FacebookGotLeaderboard;
jmethodID jm_FacebookGetNumLeaderBoardResults, jm_FacebookGetProfilePictureDataReady;
jmethodID jm_FacebookSetProfilePictureDataNotReady, jm_FacebookGetLeaderboardID, jm_FacebookGetLeaderboardScore;
jmethodID jm_FacebookGetMyLeaderboardPosition, jm_FacebookResetScore, jm_FacebookGetBragStatus;
jmethodID jm_CheckServerTime, jm_GetServerTime, jm_SetupLocalAndroidNotification, jm_ShowSystemMsgAndroid;
jmethodID jm_IsInternetAvailableAndroid, jm_CompanionUtilSignin;
jmethodID jm_advertIsReady, jm_advertShowAdvert, jm_advertGetReward;

// These have no name in the library; they are called after the Java methods.
static jobject jo_ClassLoader;
static jobject jc_NativeActivity, jc_ClassLoader;
static jmethodID jm_iap_GetProductCount, jm_iap_PurchaseAvailable, jm_iap_RequestProductData;
static jmethodID jm_iap_ProductDataAvailable, jm_iap_RequestPurchase, jm_iap_PurchaseSucceeded, jm_iap_PurchaseFailed;
static jmethodID jm_iap_PurchaseCancelled, jm_iap_ResetPurchase, jm_iap_FindProduct, jm_iap_GetProductPriceString;
static jmethodID jm_droid_CheckAndroid43, jm_droid_VoucherRedeem, jm_droid_GetRegion, jm_droid_PSNGetLoginState;
static jmethodID jm_droid_PSNSetLoginState, jm_droid_NetRequestVoucherSucceeded, jm_droid_NetRequestVoucherFailed;
static jmethodID jm_droid_NetRequestGetVoucherData, jm_droid_ResetVoucherRead, jm_droid_NetFileDownloadBegin;
static jmethodID jm_droid_NetFileDownloadSucceeded, jm_droid_NetFileDownloadFailed, jm_droid_NetFileDownloadGetData;
static jmethodID jm_droid_NetFileDownloadEnd, jm_GetDisplayDensity, jm_OpenURL, jm_facebook_GetLeaderboardName;
static jmethodID jm_facebook_GetFacebookProfilePixels, jm_AnalyticsEnable, jm_AnalyticsSendSocial;
static jmethodID jm_AnalyticsSendEvent, jm_AnalyticsSendCustomMetric, jm_AnalyticsSendCustomDimension;

AAssetManager* GetAssetManager() { return gAssetManager; }

/** Hangs the game once the build is 31 days old. For test builds: nothing in the released game calls it. */
void ValidateBuildDate() {
    char month[32];
    sscanf(g_buildDate, "%31s %d %d", month, &g_buildDay, &g_buildYear);
    if (strstr(month, "Jan"))
        g_buildMonth = 0;
    if (strstr(month, "Feb"))
        g_buildMonth = 1;
    if (strstr(month, "Mar"))
        g_buildMonth = 2;
    if (strstr(month, "Apr"))
        g_buildMonth = 3;
    if (strstr(month, "May"))
        g_buildMonth = 4;
    if (strstr(month, "Jun"))
        g_buildMonth = 5;
    if (strstr(month, "Jul"))
        g_buildMonth = 6;
    if (strstr(month, "Aug"))
        g_buildMonth = 7;
    if (strstr(month, "Sep"))
        g_buildMonth = 8;
    if (strstr(month, "Oct"))
        g_buildMonth = 9;
    if (strstr(month, "Nov"))
        g_buildMonth = 10;
    if (strstr(month, "Dec"))
        g_buildMonth = 11;

    time_t now;
    time(&now);
    tm* today = localtime(&now);
    tm built = *today;
    built.tm_hour = 0;
    built.tm_min = 0;
    built.tm_sec = 0;
    built.tm_mon = g_buildMonth;
    built.tm_mday = g_buildDay;
    built.tm_year = g_buildYear - 1900;
    time_t then = mktime(&built);
    int hours = difftime(now, then) / 60.0 / 60.0;
    if (hours >= 31 * 24)
        for (;;) {}
}

const char* engine_getExternalStorageDirectory() {
    static char path[1024];
    jclass environment = gEnv->FindClass("android/os/Environment");
    jmethodID getDirectory = gEnv->GetStaticMethodID(environment, "getExternalStorageDirectory", "()Ljava/io/File;");
    HandleJNIException();
    jobject file = gEnv->CallStaticObjectMethod(environment, getDirectory);
    HandleJNIException();
    jclass fileClass = gEnv->FindClass("java/io/File");
    jmethodID getPath = gEnv->GetMethodID(fileClass, "getPath", "()Ljava/lang/String;");
    HandleJNIException();
    jstring result = (jstring)gEnv->CallObjectMethod(file, getPath);
    HandleJNIException();
    const char* text = gEnv->GetStringUTFChars(result, 0);
    int length = strlen(text);
    memcpy(path, text, length + 1);
    gEnv->ReleaseStringUTFChars(result, text);
    return path;
}

const char* engine_getPackageName() { return 0; }

/** Logs and clears an exception that a Java call has left behind. */
bool HandleJNIException() {
    if (gEnv->ExceptionOccurred()) {
        gEnv->ExceptionDescribe();
        gEnv->ExceptionClear();
        return true;
    }
    return false;
}

/** Finds the JNI class through the class loader of the activity, and all its methods. */
void engine_InitJavaClasses() {
    HandleJNIException();
    jclass nativeActivity = gEnv->FindClass("android/app/NativeActivity");
    jmethodID getClassLoader = gEnv->GetMethodID(nativeActivity, "getClassLoader", "()Ljava/lang/ClassLoader;");
    jobject loader = gEnv->CallObjectMethod(gState->activity->clazz, getClassLoader);
    jo_ClassLoader = gEnv->NewGlobalRef(loader);
    jclass classLoader = gEnv->FindClass("java/lang/ClassLoader");
    jmethodID loadClass = gEnv->GetMethodID(classLoader, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
    jstring className = gEnv->NewStringUTF(kStringJNIClassName);
    jclass jni = (jclass)gEnv->CallObjectMethod(jo_ClassLoader, loadClass, className);
    jc_NativeActivity = gEnv->NewGlobalRef(nativeActivity);
    jc_ClassLoader = gEnv->NewGlobalRef(classLoader);
    jc_JNI = (jclass)gEnv->NewGlobalRef(jni);
    gEnv->DeleteLocalRef(className);
    jm_iap_GetProductCount = gEnv->GetStaticMethodID(jc_JNI, "iap_GetProductCount", "()I");
    jm_iap_PurchaseAvailable = gEnv->GetStaticMethodID(jc_JNI, "iap_PurchaseAvailable", "()Z");
    jm_iap_RequestProductData = gEnv->GetStaticMethodID(jc_JNI, "iap_RequestProductData", "()Z");
    jm_iap_ProductDataAvailable = gEnv->GetStaticMethodID(jc_JNI, "iap_ProductDataAvailable", "()Z");
    jm_iap_RequestPurchase = gEnv->GetStaticMethodID(jc_JNI, "iap_RequestPurchase", "(I)Z");
    jm_iap_PurchaseSucceeded = gEnv->GetStaticMethodID(jc_JNI, "iap_PurchaseSucceeded", "()Z");
    jm_iap_PurchaseFailed = gEnv->GetStaticMethodID(jc_JNI, "iap_PurchaseFailed", "()Z");
    jm_iap_PurchaseCancelled = gEnv->GetStaticMethodID(jc_JNI, "iap_PurchaseCancelled", "()Z");
    jm_iap_ResetPurchase = gEnv->GetStaticMethodID(jc_JNI, "iap_ResetPurchase", "()V");
    jm_iap_FindProduct = gEnv->GetStaticMethodID(jc_JNI, "iap_FindProduct", "(Ljava/lang/String;)I");
    jm_iap_GetProductPriceString = gEnv->GetStaticMethodID(jc_JNI, "iap_GetProductPriceString",
        "(I)Ljava/lang/String;");
    jm_droid_CheckAndroid43 = gEnv->GetStaticMethodID(jc_JNI, "droid_CheckAndroid43", "()Z");
    jm_droid_VoucherRedeem = gEnv->GetStaticMethodID(jc_JNI, "droid_VoucherRedeem", "(Ljava/lang/String;[BI)V");
    jm_droid_GetRegion = gEnv->GetStaticMethodID(jc_JNI, "droid_GetRegion", "()Ljava/lang/String;");
    jm_droid_PSNGetLoginState = gEnv->GetStaticMethodID(jc_JNI, "droid_PSNGetLoginState", "()I");
    jm_droid_PSNSetLoginState = gEnv->GetStaticMethodID(jc_JNI, "droid_PSNSetLoginState", "(I)V");
    jm_droid_NetRequestVoucherSucceeded = gEnv->GetStaticMethodID(jc_JNI, "droid_NetRequestVoucherSucceeded", "()Z");
    jm_droid_NetRequestVoucherFailed = gEnv->GetStaticMethodID(jc_JNI, "droid_NetRequestVoucherFailed", "()Z");
    jm_droid_NetRequestGetVoucherData = gEnv->GetStaticMethodID(jc_JNI, "droid_NetRequestGetVoucherData",
        "()Ljava/lang/String;");
    jm_droid_ResetVoucherRead = gEnv->GetStaticMethodID(jc_JNI, "droid_ResetVoucherRead", "()V");
    jm_droid_NetFileDownloadBegin = gEnv->GetStaticMethodID(jc_JNI, "droid_NetFileDownloadBegin",
        "(Ljava/lang/String;)Z");
    jm_droid_NetFileDownloadSucceeded = gEnv->GetStaticMethodID(jc_JNI, "droid_NetFileDownloadSucceeded", "()Z");
    jm_droid_NetFileDownloadFailed = gEnv->GetStaticMethodID(jc_JNI, "droid_NetFileDownloadFailed", "()Z");
    jm_droid_NetFileDownloadGetData = gEnv->GetStaticMethodID(jc_JNI, "droid_NetFileDownloadGetData", "()[B");
    jm_droid_NetFileDownloadEnd = gEnv->GetStaticMethodID(jc_JNI, "droid_NetFileDownloadEnd", "()Z");
    jm_GetDisplayDensity = gEnv->GetStaticMethodID(jc_JNI, "GetDisplayDensity", "()F");
    jm_OpenURL = gEnv->GetStaticMethodID(jc_JNI, "OpenURL", "(Ljava/lang/String;)V");
    jm_RenderText = gEnv->GetStaticMethodID(jc_JNI, "RenderText", "(Ljava/lang/String;Ljava/lang/String;FIII)V");
    jm_RenderTextWidth = gEnv->GetStaticMethodID(jc_JNI, "RenderTextWidth", "(Ljava/lang/String;Ljava/lang/String;F)I");
    jm_PlayMusic = gEnv->GetStaticMethodID(jc_JNI, "PlayMusic", "(Ljava/lang/String;Z)Z");
    jm_StopMusic = gEnv->GetStaticMethodID(jc_JNI, "StopMusic", "()V");
    jm_PauseMusic = gEnv->GetStaticMethodID(jc_JNI, "PauseMusic", "()V");
    jm_ResumeMusic = gEnv->GetStaticMethodID(jc_JNI, "ResumeMusic", "()V");
    jm_RestartMusic = gEnv->GetStaticMethodID(jc_JNI, "RestartMusic", "()V");
    jm_SetMusicVolume = gEnv->GetStaticMethodID(jc_JNI, "SetMusicVolume", "(F)V");
    jm_FacebookLogin = gEnv->GetStaticMethodID(jc_JNI, "facebook_Login", "(Z)V");
    jm_FacebookLogout = gEnv->GetStaticMethodID(jc_JNI, "facebook_Logout", "()V");
    jm_FacebookLoggingIn = gEnv->GetStaticMethodID(jc_JNI, "facebook_LoggingIn", "()Z");
    jm_FacebookRequestingPermissions = gEnv->GetStaticMethodID(jc_JNI, "facebook_RequestingPermissions", "()Z");
    jm_FacebookHasPublishPermissions = gEnv->GetStaticMethodID(jc_JNI, "facebook_HasPublishPermissions", "()Z");
    jm_FacebookHasConnection = gEnv->GetStaticMethodID(jc_JNI, "facebook_HasConnection", "()Z");
    jm_FacebookRequestPublishPermissions = gEnv->GetStaticMethodID(jc_JNI, "facebook_RequestPublishPermissions", "()V");
    jm_FacebookSetBragSuccess = gEnv->GetStaticMethodID(jc_JNI, "facebook_SetBragSuccess", "(Z)V");
    jm_FacebookGetBragSuccess = gEnv->GetStaticMethodID(jc_JNI, "facebook_GetBragSuccess", "()Z");
    jm_FacebookShare = gEnv->GetStaticMethodID(jc_JNI, "facebook_Share",
        "(ILjava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
    jm_FacebookBrag = gEnv->GetStaticMethodID(jc_JNI, "facebook_Brag",
        "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
    jm_FacebookSendScore = gEnv->GetStaticMethodID(jc_JNI, "facebook_SendScore", "(J)V");
    jm_FacebookUpdateLeaderboard = gEnv->GetStaticMethodID(jc_JNI, "facebook_UpdateLeaderboard", "()V");
    jm_FacebookGotLeaderboard = gEnv->GetStaticMethodID(jc_JNI, "facebook_GotLeaderboard", "()I");
    jm_FacebookGetNumLeaderBoardResults = gEnv->GetStaticMethodID(jc_JNI, "facebook_GetNumLeaderBoardResults", "()I");
    jm_facebook_GetLeaderboardName = gEnv->GetStaticMethodID(jc_JNI, "facebook_GetLeaderboardName",
        "(I)Ljava/lang/String;");
    jm_FacebookGetLeaderboardID = gEnv->GetStaticMethodID(jc_JNI, "facebook_GetLeaderboardID", "(I)J");
    jm_FacebookGetLeaderboardScore = gEnv->GetStaticMethodID(jc_JNI, "facebook_GetLeaderboardScore", "(I)J");
    jm_FacebookGetMyLeaderboardPosition = gEnv->GetStaticMethodID(jc_JNI, "facebook_GetMyLeaderboardPosition", "()I");
    jm_FacebookGetProfilePictureDataReady = gEnv->GetStaticMethodID(jc_JNI, "facebook_GetProfilePictureDataReady",
        "(I)Z");
    jm_FacebookGetBragStatus = gEnv->GetStaticMethodID(jc_JNI, "facebook_GetBragStatus", "(I)Z");
    jm_FacebookSetProfilePictureDataNotReady = gEnv->GetStaticMethodID(jc_JNI, "facebook_SetProfilePictureDataNotReady",
        "()V");
    jm_facebook_GetFacebookProfilePixels = gEnv->GetStaticMethodID(jc_JNI, "facebook_GetFacebookProfilePixels",
        "(I)[I");
    jm_FacebookResetScore = gEnv->GetStaticMethodID(jc_JNI, "facebook_ResetScore", "()V");
    jm_CheckServerTime = gEnv->GetStaticMethodID(jc_JNI, "CheckServerTime", "()V");
    jm_GetServerTime = gEnv->GetStaticMethodID(jc_JNI, "GetServerTime", "()I");
    jm_SetupLocalAndroidNotification = gEnv->GetStaticMethodID(jc_JNI, "SetupLocalAndroidNotification",
        "(IIIZLjava/lang/String;ILjava/lang/String;)V");
    jm_ShowSystemMsgAndroid = gEnv->GetStaticMethodID(jc_JNI, "ShowSystemMsgAndroid", "(Ljava/lang/String;)V");
    jm_IsInternetAvailableAndroid = gEnv->GetStaticMethodID(jc_JNI, "IsInternetAvailableAndroid", "()Z");
    jm_CompanionUtilSignin = gEnv->GetStaticMethodID(jc_JNI, "CompanionUtilSignin", "()V");
    jm_AnalyticsEnable = gEnv->GetStaticMethodID(jc_JNI, "AnalyticsEnable", "(Z)V");
    jm_AnalyticsSendSocial = gEnv->GetStaticMethodID(jc_JNI, "AnalyticsSendSocial",
        "(ILjava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
    jm_AnalyticsSendEvent = gEnv->GetStaticMethodID(jc_JNI, "AnalyticsSendEvent",
        "(ILjava/lang/String;Ljava/lang/String;Ljava/lang/String;I)V");
    jm_AnalyticsSendCustomMetric = gEnv->GetStaticMethodID(jc_JNI, "AnalyticsSendCustomMetric",
        "(IILjava/lang/String;)V");
    jm_AnalyticsSendCustomDimension = gEnv->GetStaticMethodID(jc_JNI, "AnalyticsSendCustomDimension",
        "(IILjava/lang/String;)V");
    jm_advertIsReady = gEnv->GetStaticMethodID(jc_JNI, "advert_isReady", "(I)Z");
    jm_advertShowAdvert = gEnv->GetStaticMethodID(jc_JNI, "advert_showAdvert", "(I)V");
    jm_advertGetReward = gEnv->GetStaticMethodID(jc_JNI, "advert_getReward", "(I)Z");
    HandleJNIException();
}

int engine_RenderTextWidth(const char* text, const char* font, float size) {
    jstring javaText = gEnv->NewStringUTF(text);
    jstring javaFont = gEnv->NewStringUTF(font);
    HandleJNIException();
    int width = gEnv->CallStaticIntMethod(jc_JNI, jm_RenderTextWidth, javaText, javaFont, size);
    HandleJNIException();
    gEnv->DeleteLocalRef(javaText);
    gEnv->DeleteLocalRef(javaFont);
    return width;
}

void engine_RenderText(const char* text, const char* font, float size, int width, int height, int unknown5) {
    jstring javaText = gEnv->NewStringUTF(text);
    jstring javaFont = gEnv->NewStringUTF(font);
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_RenderText, javaText, javaFont, size, width, height, unknown5);
    HandleJNIException();
    gEnv->DeleteLocalRef(javaText);
    gEnv->DeleteLocalRef(javaFont);
}

// The store.

bool iap_PurchaseAvailable() {
    HandleJNIException();
    bool result = gEnv->CallStaticBooleanMethod(jc_JNI, jm_iap_PurchaseAvailable);
    HandleJNIException();
    return result;
}

bool iap_RequestProductData() {
    HandleJNIException();
    bool result = gEnv->CallStaticBooleanMethod(jc_JNI, jm_iap_RequestProductData);
    HandleJNIException();
    return result;
}

bool iap_ProductDataAvailable() {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_iap_ProductDataAvailable);
}

int iap_GetProductCount() {
    HandleJNIException();
    return gEnv->CallStaticIntMethod(jc_JNI, jm_iap_GetProductCount);
}

bool iap_RequestPurchase(int product) {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_iap_RequestPurchase, product);
}

bool iap_PurchaseSucceeded() {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_iap_PurchaseSucceeded);
}

bool iap_PurchaseFailed() {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_iap_PurchaseFailed);
}

bool iap_PurchaseCancelled() {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_iap_PurchaseCancelled);
}

void iap_ResetPurchase() {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_iap_ResetPurchase);
}

int iap_FindProduct(const char* id) {
    jstring javaId = gEnv->NewStringUTF(id);
    HandleJNIException();
    int product = gEnv->CallStaticIntMethod(jc_JNI, jm_iap_FindProduct, javaId);
    HandleJNIException();
    gEnv->DeleteLocalRef(javaId);
    return product;
}

/** The price as the store shows it, or a game string (0x86) while there is none. */
const char* iap_GetProductPriceString(int product) {
    HandleJNIException();
    jstring result = (jstring)gEnv->CallStaticObjectMethod(jc_JNI, jm_iap_GetProductPriceString, product);
    HandleJNIException();
    const char* text = gEnv->GetStringUTFChars(result, 0);
    if (strlen(text) >= 2)
        strcpy(g_szRet, text);
    else
        strcpy(g_szRet, GetLoc(0x86, Resource::GetLocale()));
    gEnv->ReleaseStringUTFChars(result, text);
    gEnv->DeleteLocalRef(result);
    return g_szRet;
}

bool droid_CheckAndroid43() {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_droid_CheckAndroid43);
}

// PlayStation: vouchers for the other LittleBigPlanet games, and the sign-in through the companion app.

void droid_VoucherRedeem(const char* url, const char* certificate, u32 certificateSize) {
    jstring javaUrl = gEnv->NewStringUTF(url);
    jbyteArray javaCertificate = gEnv->NewByteArray(certificateSize);
    gEnv->SetByteArrayRegion(javaCertificate, 0, certificateSize, (const jbyte*)certificate);
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_droid_VoucherRedeem, javaUrl, javaCertificate, certificateSize);
    HandleJNIException();
    gEnv->DeleteLocalRef(javaUrl);
    gEnv->DeleteLocalRef(javaCertificate);
}

const char* droid_GetRegion() {
    HandleJNIException();
    jstring result = (jstring)gEnv->CallStaticObjectMethod(jc_JNI, jm_droid_GetRegion);
    const char* text = gEnv->GetStringUTFChars(result, 0);
    strcpy(g_szRet, text);
    gEnv->ReleaseStringUTFChars(result, text);
    gEnv->DeleteLocalRef(result);
    HandleJNIException();
    return g_szRet;
}

u32 droid_PSNGetLoginState() {
    HandleJNIException();
    return gEnv->CallStaticIntMethod(jc_JNI, jm_droid_PSNGetLoginState);
}

void droid_PSNSetLoginState(u32 state) {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_droid_PSNSetLoginState, state);
    HandleJNIException();
}

bool droid_NetRequestVoucherSucceeded() {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_droid_NetRequestVoucherSucceeded);
}

bool droid_NetRequestVoucherFailed() {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_droid_NetRequestVoucherFailed);
}

const char* droid_NetRequestGetVoucherData(u32& outSize) {
    HandleJNIException();
    jstring result = (jstring)gEnv->CallStaticObjectMethod(jc_JNI, jm_droid_NetRequestGetVoucherData);
    HandleJNIException();
    if (result) {
        const char* text = gEnv->GetStringUTFChars(result, 0);
        strcpy(g_szRet, text);
        gEnv->ReleaseStringUTFChars(result, text);
        gEnv->DeleteLocalRef(result);
        outSize = strlen(g_szRet);
        return g_szRet;
    }
    gEnv->DeleteLocalRef(result);
    outSize = 0;
    return 0;
}

void droid_NetRequestVoucherReset() {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_droid_ResetVoucherRead);
    HandleJNIException();
}

// Downloads.

bool droid_NetFileDownloadBegin(const char* url) {
    jstring javaUrl = gEnv->NewStringUTF(url);
    HandleJNIException();
    bool result = gEnv->CallStaticBooleanMethod(jc_JNI, jm_droid_NetFileDownloadBegin, javaUrl);
    HandleJNIException();
    gEnv->DeleteLocalRef(javaUrl);
    return result;
}

bool droid_NetFileDownloadSucceeded() {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_droid_NetFileDownloadSucceeded);
}

bool droid_NetFileDownloadFailed() {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_droid_NetFileDownloadFailed);
}

/** ORIGINAL BEHAVIOR: the bytes of the Java array are never released. */
void* droid_NetFileDownloadGetData(u32& outSize) {
    HandleJNIException();
    jbyteArray data = (jbyteArray)gEnv->CallStaticObjectMethod(jc_JNI, jm_droid_NetFileDownloadGetData);
    outSize = gEnv->GetArrayLength(data);
    HandleJNIException();
    if (outSize) {
        jboolean isCopy;
        return gEnv->GetByteArrayElements(data, &isCopy);
    }
    gEnv->DeleteLocalRef(data);
    return 0;
}

bool droid_NetFileDownloadEnd() {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_droid_NetFileDownloadEnd);
}

bool engine_PlayMusic(const char* path, bool loop) {
    jstring javaPath = gEnv->NewStringUTF(path);
    HandleJNIException();
    bool result = gEnv->CallStaticBooleanMethod(jc_JNI, jm_PlayMusic, javaPath, loop);
    HandleJNIException();
    gEnv->DeleteLocalRef(javaPath);
    return result;
}

float GetDisplayDensity() {
    HandleJNIException();
    return gEnv->CallStaticFloatMethod(jc_JNI, jm_GetDisplayDensity);
}

void droid_OpenURL(const char* url) {
    jstring javaUrl = gEnv->NewStringUTF(url);
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_OpenURL, javaUrl);
    HandleJNIException();
    gEnv->DeleteLocalRef(javaUrl);
}

void engine_StopMusic() {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_StopMusic);
    HandleJNIException();
}

void engine_PauseMusic() {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_PauseMusic);
    HandleJNIException();
}

void engine_ResumeMusic() {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_ResumeMusic);
    HandleJNIException();
}

void engine_RestartMusic() {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_RestartMusic);
    HandleJNIException();
}

void engine_SetMusicVolume(float volume) {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_SetMusicVolume, volume);
    HandleJNIException();
}

/** Passes on where every finger is. The one with the index `lifted` has left the screen; -1 for none. */
void updateTouchPositions(AInputEvent* event, int lifted) {
    int count = AMotionEvent_getPointerCount(event);
    for (int i = 0; i < count; i++) {
        int id = AMotionEvent_getPointerId(event, i);
        float x = AMotionEvent_getX(event, i);
        float y = AMotionEvent_getY(event, i);
        if (lifted >= 0 && lifted == i)
            Resource::OnTouchEnded(id + 1, x, y);
        else
            Resource::OnTouchMoved(id + 1, x, y);
    }
}

// Google Analytics. Java gets the number of the tracker instead of its name.

/** ORIGINAL BEHAVIOR: Java gets the opposite; probably it sets the "opt out" switch there. */
void analytics_Enable(bool enable) {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_AnalyticsEnable, !enable);
}

void analytics_SendSocial(const char* tracker, const char* network, const char* action, const char* target) {
    int trackerId = AppMain::GetAnalytics()->GetTrackerID(tracker);
    jstring javaNetwork = gEnv->NewStringUTF(network);
    jstring javaAction = gEnv->NewStringUTF(action);
    jstring javaTarget = gEnv->NewStringUTF(target);
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_AnalyticsSendSocial, trackerId, javaNetwork, javaAction, javaTarget);
    HandleJNIException();
    gEnv->DeleteLocalRef(javaNetwork);
    gEnv->DeleteLocalRef(javaAction);
    gEnv->DeleteLocalRef(javaTarget);
}

void analytics_SendEvent(const char* tracker, const char* category, const char* action, const char* label, int value) {
    int trackerId = AppMain::GetAnalytics()->GetTrackerID(tracker);
    jstring javaCategory = gEnv->NewStringUTF(category);
    jstring javaAction = gEnv->NewStringUTF(action);
    jstring javaLabel = gEnv->NewStringUTF(label);
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_AnalyticsSendEvent, trackerId, javaCategory, javaAction, javaLabel, value);
    HandleJNIException();
    gEnv->DeleteLocalRef(javaCategory);
    gEnv->DeleteLocalRef(javaAction);
    gEnv->DeleteLocalRef(javaLabel);
}

void analytics_SendCustomMetric(const char* tracker, AnalyticsMetrics metric, const char* value) {
    int trackerId = AppMain::GetAnalytics()->GetTrackerID(tracker);
    jstring javaValue = gEnv->NewStringUTF(value);
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_AnalyticsSendCustomMetric, trackerId, metric, javaValue);
    HandleJNIException();
    gEnv->DeleteLocalRef(javaValue);
}

void analytics_SendCustomDimension(const char* tracker, AnalyticsDimensions dimension, const char* value) {
    int trackerId = AppMain::GetAnalytics()->GetTrackerID(tracker);
    jstring javaValue = gEnv->NewStringUTF(value);
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_AnalyticsSendCustomDimension, trackerId, dimension, javaValue);
    HandleJNIException();
    gEnv->DeleteLocalRef(javaValue);
}

// Video adverts.

bool advert_IsReady(int zone) {
    HandleJNIException();
    bool result = gEnv->CallStaticBooleanMethod(jc_JNI, jm_advertIsReady, zone);
    HandleJNIException();
    return result;
}

void advert_ShowAdvert(int zone) {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_advertShowAdvert, zone);
    HandleJNIException();
}

bool advert_GetReward(int zone) {
    HandleJNIException();
    bool result = gEnv->CallStaticBooleanMethod(jc_JNI, jm_advertGetReward, zone);
    HandleJNIException();
    return result;
}

// Facebook.

void facebook_Login(bool showDialog) {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_FacebookLogin, showDialog);
}

void facebook_Logout() {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_FacebookLogout);
}

bool facebook_RequestingPermissions() {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_FacebookRequestingPermissions);
}

bool facebook_LoggingIn() {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_FacebookLoggingIn);
}

void facebook_RequestPublishPermissions() {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_FacebookRequestPublishPermissions);
}

void facebook_SetBragSuccess(bool success) {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_FacebookSetBragSuccess, success);
}

bool facebook_GetBragSuccess() {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_FacebookGetBragSuccess);
}

bool facebook_HasConnection() {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_FacebookHasConnection);
}

bool facebook_HasPublishPermissions() {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_FacebookHasPublishPermissions);
}

void facebook_Share(int type, const char* text1, const char* text2, const char* text3, const char* text4,
                    const char* text5) {
    HandleJNIException();
    jstring javaText1 = gEnv->NewStringUTF(text1);
    jstring javaText2 = gEnv->NewStringUTF(text2);
    jstring javaText4 = gEnv->NewStringUTF(text4);
    jstring javaText5 = gEnv->NewStringUTF(text5);
    jstring javaText3 = gEnv->NewStringUTF(text3);
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_FacebookShare, type, javaText1, javaText2, javaText3, javaText4, javaText5);
    gEnv->DeleteLocalRef(javaText1);
    gEnv->DeleteLocalRef(javaText2);
    gEnv->DeleteLocalRef(javaText3);
    gEnv->DeleteLocalRef(javaText4);
    gEnv->DeleteLocalRef(javaText5);
}

void facebook_Brag(const char* message, const char* text2, const char* text3) {
    HandleJNIException();
    jstring javaMessage = gEnv->NewStringUTF(message);
    jstring javaText2 = gEnv->NewStringUTF(text2);
    jstring javaText3 = gEnv->NewStringUTF(text3);
    gEnv->CallStaticVoidMethod(jc_JNI, jm_FacebookBrag, javaMessage, javaText2, javaText3);
    gEnv->DeleteLocalRef(javaMessage);
    gEnv->DeleteLocalRef(javaText2);
    gEnv->DeleteLocalRef(javaText3);
}

void facebook_SendScore(u32 score) {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_FacebookSendScore, (jlong)score);
}

void facebook_UpdateLeaderboard() {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_FacebookUpdateLeaderboard);
}

int facebook_GotLeaderboard() {
    HandleJNIException();
    return gEnv->CallStaticIntMethod(jc_JNI, jm_FacebookGotLeaderboard);
}

int facebook_GetNumLeaderBoardResults() {
    HandleJNIException();
    return gEnv->CallStaticIntMethod(jc_JNI, jm_FacebookGetNumLeaderBoardResults);
}

void facebook_GetLeaderboardName(char* outName, int index) {
    HandleJNIException();
    jstring result = (jstring)gEnv->CallStaticObjectMethod(jc_JNI, jm_facebook_GetLeaderboardName, index);
    const char* text = gEnv->GetStringUTFChars(result, 0);
    strcpy(outName, text);
    gEnv->ReleaseStringUTFChars(result, text);
    gEnv->DeleteLocalRef(result);
}

/** ORIGINAL BEHAVIOR: the Java method returns a long; only the lower half of the Facebook id is used. */
u32 facebook_GetLeaderboardID(int index) {
    HandleJNIException();
    return gEnv->CallStaticIntMethod(jc_JNI, jm_FacebookGetLeaderboardID, index);
}

/** ORIGINAL BEHAVIOR: the Java method returns a long; only its lower half is used. */
u32 facebook_GetLeaderboardScore(int index) {
    HandleJNIException();
    return gEnv->CallStaticIntMethod(jc_JNI, jm_FacebookGetLeaderboardScore, index);
}

int facebook_GetMyLeaderboardPosition() {
    HandleJNIException();
    return gEnv->CallStaticIntMethod(jc_JNI, jm_FacebookGetMyLeaderboardPosition);
}

/** ORIGINAL BEHAVIOR: the pixels of the Java array are never released. */
void* facebook_GetFacebookProfilePixels(int index) {
    HandleJNIException();
    jintArray pixels = (jintArray)gEnv->CallStaticObjectMethod(jc_JNI, jm_facebook_GetFacebookProfilePixels, index);
    jboolean isCopy;
    return gEnv->GetIntArrayElements(pixels, &isCopy);
}

bool facebook_GetProfilePictureDataReady(int index) {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_FacebookGetProfilePictureDataReady, index);
}

void facebook_SetProfilePictureDataNotReady() {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_FacebookSetProfilePictureDataNotReady);
}

bool facebook_GetBragStatus(int costume) {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_FacebookGetBragStatus, costume);
}

void facebook_ResetScore() {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_FacebookResetScore);
}

void CheckServerTime() {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_CheckServerTime);
}

u32 GetServerTime() {
    HandleJNIException();
    return gEnv->CallStaticIntMethod(jc_JNI, jm_GetServerTime);
}

/** The two values are filled into the text; a negative one is left out. */
void SetupLocalAndroidNotification(int type, int argument2, int value1, bool argument4, const char* format, int value2,
                                   const char* title) {
    HandleJNIException();
    char* text = new char[strlen(format) + 33];
    if (value1 >= 0 && value2 >= 0)
        sprintf(text, format, value1, value2);
    else if (value1 >= 0)
        sprintf(text, format, value1);
    else if (value2 >= 0)
        sprintf(text, format, value2);
    else
        sprintf(text, format, "");
    jstring javaText = gEnv->NewStringUTF(text);
    jstring javaTitle = gEnv->NewStringUTF(title);
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_SetupLocalAndroidNotification, type, argument2, value1, argument4, javaText,
                               value2, javaTitle);
    delete text;  // ORIGINAL BEHAVIOR: not delete[]
    gEnv->DeleteLocalRef(javaText);
    gEnv->DeleteLocalRef(javaTitle);
}

void ShowSystemMsgAndroid(const char* message) {
    HandleJNIException();
    jstring javaMessage = gEnv->NewStringUTF(message);
    gEnv->CallStaticVoidMethod(jc_JNI, jm_ShowSystemMsgAndroid, javaMessage);
    gEnv->DeleteLocalRef(javaMessage);
    HandleJNIException();
}

bool IsInternetAvailableAndroid() {
    HandleJNIException();
    return gEnv->CallStaticBooleanMethod(jc_JNI, jm_IsInternetAvailableAndroid);
}

void CompanionUtilSignin() {
    HandleJNIException();
    gEnv->CallStaticVoidMethod(jc_JNI, jm_CompanionUtilSignin);
}

// The main loop. It follows Google's public native-activity sample.

struct SavedState {
    float angle;
    int x, y;
};

/** The display and what else the main loop needs. */
struct Engine {
    android_app* app;                    /* 0x0 */
    ASensorManager* sensorManager;       /* 0x4, never set */
    const ASensor* accelerometerSensor;  /* 0x8, never set */
    ASensorEventQueue* sensorEventQueue; /* 0xc, never set */
    int animating;                       /* 0x10 */
    int graphicsLost;                    /* 0x14: everything on the graphics card has to be made again */
    EGLDisplay display;                  /* 0x18 */
    EGLSurface surface;                  /* 0x1c */
    EGLContext context;                  /* 0x20 */
    int width, height;                   /* 0x24 */
    SavedState state;                    /* 0x2c */
};

/** Makes the window ready for OpenGL ES, version 3 if there is one. */
static int engine_init_display(Engine* engine) {
    EGLint attributes[] = {
        EGL_RENDERABLE_TYPE, 0x10,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_BLUE_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_RED_SIZE, 8,
        EGL_DEPTH_SIZE, 16,
        EGL_NONE
    };
    EGLint width, height, format, configCount;
    EGLConfig config = 0;
    EGLSurface surface;
    EGLContext context;

    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    eglInitialize(display, 0, 0);
    if (!droid_CheckAndroid43() || !eglChooseConfig(display, attributes, &config, 1, &configCount) || !configCount) {
        attributes[1] = EGL_OPENGL_ES2_BIT;
        eglChooseConfig(display, attributes, &config, 1, &configCount);
    }
    eglGetConfigAttrib(display, config, EGL_NATIVE_VISUAL_ID, &format);
    ANativeWindow_setBuffersGeometry(engine->app->window, 0, 0, format);
    surface = eglCreateWindowSurface(display, config, engine->app->window, 0);

    if (droid_CheckAndroid43()) {
        EGLint version[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
        context = eglCreateContext(display, config, 0, version);
        if (context) {
            if (eglMakeCurrent(display, surface, surface, context) == EGL_FALSE)
                return -1;
            if (strstr((const char*)glGetString(GL_VERSION), "OpenGL ES 2.0")) {
                eglDestroyContext(display, context);
                version[1] = 2;
                context = eglCreateContext(display, config, 0, version);
                g_bHaveOpenGLES3 = false;
            } else {
                g_bHaveOpenGLES3 = true;
            }
        } else {
            version[1] = 2;
            context = eglCreateContext(display, config, 0, version);
            g_bHaveOpenGLES3 = false;
        }
    } else {
        EGLint version[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
        context = eglCreateContext(display, config, 0, version);
        g_bHaveOpenGLES3 = false;
    }

    if (eglMakeCurrent(display, surface, surface, context) == EGL_FALSE)
        return -1;
    eglQuerySurface(display, surface, EGL_WIDTH, &width);
    eglQuerySurface(display, surface, EGL_HEIGHT, &height);
    engine->display = display;
    engine->surface = surface;
    engine->context = context;
    engine->width = width;
    engine->height = height;
    engine->state.angle = 0;
    Resource::g_width = width;
    Resource::g_height = height;
    Resource::DetectGpuCapabilities();
    glEnable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    return 0;
}

static void engine_draw_frame(Engine* engine) {
    if (engine->display == 0 || engine->context == 0)
        return;
    glGetError();
    glUseProgram(0);
    eglSwapBuffers(engine->display, engine->surface);
}

static void engine_term_display(Engine* engine) {
    if (engine->display != EGL_NO_DISPLAY) {
        eglMakeCurrent(engine->display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (engine->context != EGL_NO_CONTEXT)
            eglDestroyContext(engine->display, engine->context);
        if (engine->surface != EGL_NO_SURFACE)
            eglDestroySurface(engine->display, engine->surface);
        eglTerminate(engine->display);
    }
    engine->animating = 1;
    engine->display = EGL_NO_DISPLAY;
    engine->context = EGL_NO_CONTEXT;
    engine->surface = EGL_NO_SURFACE;
}

static void engine_lose_graphics(Engine* engine) {
    if (!engine->graphicsLost) {
        BufferObject::AllLost();
        Texture::AllLost();
        Shaders::ReleasePrograms();
        engine->graphicsLost = 1;
    }
}

static void engine_restore_graphics(Engine* engine) {
    engine->animating = 1;
    AppMain::InitGraphics();
    FreeTypeFont::InvalidateCache();
    BufferObject::RestoreAll();
    Texture::RestoreAll();
    Resource::UpdateLocale();
    Menu::UpdateLayout();
    Resource::InvalidateFacebookTexures();
    engine->graphicsLost = 0;
}

static int32_t engine_handle_input(android_app* app, AInputEvent* event) {
    Engine* engine = (Engine*)app->userData;
    if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_MOTION) {
        engine->state.x = AMotionEvent_getX(event, 0);
        engine->state.y = AMotionEvent_getY(event, 0);
        int action = AMotionEvent_getAction(event);
        switch (action & AMOTION_EVENT_ACTION_MASK) {
            case AMOTION_EVENT_ACTION_DOWN:
            case AMOTION_EVENT_ACTION_POINTER_DOWN: {
                int count = AMotionEvent_getPointerCount(event);
                for (int i = 0; i < count; i++) {
                    int id = AMotionEvent_getPointerId(event, i);
                    float x = AMotionEvent_getX(event, i);
                    float y = AMotionEvent_getY(event, i);
                    Resource::OnTouchBegan(id + 1, x, y, false);
                }
                return 1;
            }
            case AMOTION_EVENT_ACTION_UP:
            case AMOTION_EVENT_ACTION_CANCEL:
            case AMOTION_EVENT_ACTION_POINTER_UP:
                if (action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_CANCEL)
                    Resource::ResetTouches();
                else
                    updateTouchPositions(event, (action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >>
                                                    AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT);
                return 0;
            case AMOTION_EVENT_ACTION_MOVE:
                updateTouchPositions(event, -1);
                return 1;
        }
    }
    return 0;
}

static void engine_handle_cmd(android_app* app, int32_t cmd) {
    Engine* engine = (Engine*)app->userData;
    switch (cmd) {
        case APP_CMD_SAVE_STATE:
            engine->app->savedState = malloc(sizeof(SavedState));
            *(SavedState*)engine->app->savedState = engine->state;
            engine->app->savedStateSize = sizeof(SavedState);
            break;
        case APP_CMD_INIT_WINDOW:
            if (engine->app->window != 0 && engine_init_display(engine) == 0)
                engine_draw_frame(engine);
            break;
        case APP_CMD_TERM_WINDOW:
            engine_term_display(engine);
            engine_lose_graphics(engine);
            break;
        case APP_CMD_WINDOW_RESIZED:
            engine_term_display(engine);
            engine_lose_graphics(engine);
            if (!engine->context && engine->app->window != 0 && engine_init_display(engine) == 0)
                engine_draw_frame(engine);
            engine_restore_graphics(engine);
            break;
        case APP_CMD_GAINED_FOCUS:
            if (engine->accelerometerSensor != 0) {
                ASensorEventQueue_enableSensor(engine->sensorEventQueue, engine->accelerometerSensor);
                ASensorEventQueue_setEventRate(engine->sensorEventQueue, engine->accelerometerSensor, (1000L / 60) * 1000);
            }
            if (!engine->context && engine->app->window != 0 && engine_init_display(engine) == 0)
                engine_draw_frame(engine);
            if (engine->context && engine->graphicsLost)
                engine_restore_graphics(engine);
            AppMain::ResumeAudio();
            break;
        case APP_CMD_LOST_FOCUS:
            AppMain::EnterBackgroundState();
            if (engine->accelerometerSensor != 0)
                ASensorEventQueue_disableSensor(engine->sensorEventQueue, engine->accelerometerSensor);
            engine->animating = 0;
            engine_draw_frame(engine);
            engine_lose_graphics(engine);
            break;
    }
}

void android_main(android_app* state) {
    gState = state;
    state->activity->vm->AttachCurrentThread(&gEnv, 0);
    gAssetManager = state->activity->assetManager;
    engine_InitJavaClasses();
    app_dummy();

    Engine engine;
    memset(&engine, 0, sizeof(engine));
    state->userData = &engine;
    state->onAppCmd = engine_handle_cmd;
    state->onInputEvent = engine_handle_input;
    engine.app = state;
    engine.accelerometerSensor = 0;
    if (state->savedState != 0)
        engine.state = *(SavedState*)state->savedState;

    AppMain::ResetDeviceID();
    AppMain::Initialise();
    engine.animating = 1;
    engine.graphicsLost = 0;

    while (1) {
        int ident;
        int events;
        android_poll_source* source;
        while ((ident = ALooper_pollAll(engine.animating ? 0 : -1, 0, &events, (void**)&source)) >= 0) {
            if (source != 0)
                source->process(state, source);
            if (ident == LOOPER_ID_USER && engine.accelerometerSensor != 0) {
                ASensorEvent event;
                while (ASensorEventQueue_getEvents(engine.sensorEventQueue, &event, 1) > 0) {}
            }
            if (state->destroyRequested != 0) {
                engine_term_display(&engine);
                AppMain::Release();
                state->activity->vm->DetachCurrentThread();
                return;
            }
        }
        if (engine.app->window && engine.animating) {
            if (engine.display && !engine.graphicsLost && engine.app->activityState != APP_CMD_PAUSE) {
                AppMain::UpdateFrame();
                Resource::SetSystemFramebuffer();
                AppMain::RenderFrame();
                engine_draw_frame(&engine);
            }
        }
    }
}
