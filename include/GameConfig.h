#pragma once
#include "Advert.h"
#include "RemoteConfig.h"
#include "types.h"

class SerialiseObject;
class Texture;

/** Keys of the values in the web server's settings. */
enum GameConfigKey {
    CONFIG_KEY_GAME = 1,         /**< text in the form of Config/Game.txt */
    CONFIG_KEY_FRONT_END = 2,
    CONFIG_KEY_SACKBOY = 3,
    CONFIG_KEY_NEGATIVITRON = 4,
    CONFIG_KEY_JETPACK = 5,
    CONFIG_KEY_COMMERCE = 7,
    CONFIG_KEY_SEASON = 0x15
};

/** Conditions for a player to get the experiment's settings, as the key of a criterion. */
enum GameConfigCriterion {
    CRITERION_NEW_USER = 0,
    CRITERION_STAT_EQUAL = 1,    /**< the statistic by number, and the value to compare it with */
    CRITERION_STAT_LESS = 2,
    CRITERION_STAT_GREATER = 3,
    CRITERION_PERCENT = 4
};

/** Downloads settings, and the adverts for the loading screen, from the game's web server.
 *  Adverts are not asked for in the released game: RequestAdvert and RequestAdvertCatalog do nothing. */
class GameConfig {
public:
    static RemoteConfig g_config;
    static Advert::Catalog g_advertCatalog;
    static bool g_bRequestPending, g_bRequestAdvertPending, g_bRequestAdvertCatalogPending, g_bProcessingComplete;
    static bool g_bAdvertDownloaded[Advert::Catalog::MAX_ADVERTS];
    static int g_pendingAdvertIndex;
    static Texture* g_pCurrentAdvertTexture;
    static u32 g_pCurrentAdvertSize;
    static char* g_pCurrentAdvertData;
    static const char* kDefaultReportCode;

    static void Init();
    static void Release();
    static RemoteConfig* Get();
    static bool Request();
    static bool RequestAdvert();
    static bool RequestAdvertCatalog();
    static bool HaveAdvertCatalog();
    static bool HaveAdvertImage();
    static bool CheckAdvertDownloaded(int advert);
    static void CheckAdvertDownloadState();
    static void DeleteStaleAdverts(Advert::Catalog* old, Advert::Catalog* current);
    static void CheckAdvertLocale();
    static bool LoadCache();
    static bool SaveCache(char* data, u32 size);
    static void CheckCriteria();
    static bool EvaluatePlayerStat(RemoteConfig::KeyValue* criterion);
    static bool IsNewUser();
    static const char* GetAnalyticsReportCode();
    static void Process();
    static bool ProcessSerialiseObject(SerialiseObject* object, u32 key);
    static bool LoadAdvertFromCache(int advert);
    static bool LoadAdvert();
    static void ReleaseAdvert();
    static Texture* GetAdvertTexture();
    static const char* GetAdvert();
    static int GetAdTextCount();
    static const char* GetAdText(int text);
};
