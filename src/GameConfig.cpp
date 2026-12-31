#define MENU_COLOURS_OF_THIS_FILE
#include "MenuColours.h"
#include "GameConfig.h"

#include <string.h>

#include "Analytics.h"
#include "Encrypt.h"
#include "FrontEnd.h"
#include "Game.h"
#include "Player.h"
#include "PlayerState.h"
#include "SerialiseObject.h"
#include "Texture.h"

bool g_bPreInitPakOK = true;
const char* GetLocIsoCode(int locale);
namespace AppMain {
PlayerState* GetPlayerState();
Analytics* GetAnalytics();
Game* GetGame();
FrontEnd* GetFrontEnd();
Player* GetPlayer();
}
namespace Resource {
bool NetFileDownloadBegin(const char* url);
bool NetFileDownloadFailed();
bool NetFileDownloadSucceeded();
void* NetFileDownloadGetData(u32& outSize);
void NetFileDownloadEnd();
bool DocumentFileExists(const char* path);
char* DocumentFileLoad(const char* name, u32* outSize);
bool DocumentFileSave(const char* name, void* data, u32 size);
bool DocumentFileDelete(const char* name);
const char* GetUniqueDeviceID();
int GetLocale();
}
namespace VeryRandom {
u32 Get();
inline u32 Get32() {
    u32 low = Get();
    return (low & 0xffff) | (Get() << 16);
}
}

const char* GameConfig::kDefaultReportCode = "no_code";
bool GameConfig::g_bRequestPending, GameConfig::g_bRequestAdvertPending, GameConfig::g_bRequestAdvertCatalogPending;
bool GameConfig::g_bProcessingComplete;
RemoteConfig GameConfig::g_config;
Advert::Catalog GameConfig::g_advertCatalog;
bool GameConfig::g_bAdvertDownloaded[Advert::Catalog::MAX_ADVERTS];
int GameConfig::g_pendingAdvertIndex;
Texture* GameConfig::g_pCurrentAdvertTexture;
u32 GameConfig::g_pCurrentAdvertSize;
char* GameConfig::g_pCurrentAdvertData;

/** Compares the first characters of two texts; upper and lower case are the same. */
static inline bool IsSameText(const char* a, const char* b, u32 count = 0x7fffffff) {
    u32 lengthA = strlen(a);
    u32 lengthB = strlen(b);
    u32 shorter = lengthA > lengthB ? lengthB : lengthA;
    if (shorter < count) {
        if (lengthA != lengthB)
            return false;
        count = shorter;
    }
    for (u32 i = 0; i < count; i++)
        if ((a[i] | 0x20) != (b[i] | 0x20))
            return false;
    return true;
}

/** Undoes the scrambling of files from the web server. */
static inline void Descramble(u8* data, u32 size, u32 keyValue) {
    const u8* key = (const u8*)&keyValue;
    u8 last = 0xff;
    for (u32 i = size - 1; i != 0; i--) {
        u8 value = data[i];
        data[i] = value ^ last ^ key[(size - i) % 4];
        last = value;
    }
    last = 0xff;
    for (u32 i = 0; i < size; i++) {
        u8 value = data[i];
        data[i] = value ^ last ^ key[i % 4];
        last = value;
    }
}

/** Start of the copy of the settings that is kept on the device; the settings follow. */
struct ConfigCache {
    u32 offset;              /* 0x0, for Encrypt */
    char deviceId[0x80];     /* 0x4 */
};

/** Removes the pictures that are not in the new catalog. */
void GameConfig::DeleteStaleAdverts(Advert::Catalog* old, Advert::Catalog* current) {
    if (old->magic != Advert::Catalog::MAGIC || current->magic != Advert::Catalog::MAGIC)
        return;
    for (u32 i = 0; i < old->advertCount; i++) {
        bool found = false;
        for (u32 k = 0; k < current->advertCount; k++) {
            if (old->adverts[i] == current->adverts[k]) {
                found = true;
                break;
            }
        }
        if (!found) {
            Resource::DocumentFileDelete(old->adverts[i].GetFilename());
            g_bAdvertDownloaded[i] = false;
        }
    }
}

bool GameConfig::CheckAdvertDownloaded(int advert) {
    return Resource::DocumentFileExists(g_advertCatalog.adverts[advert].GetFilename());
}

void GameConfig::CheckAdvertDownloadState() {
    for (u32 i = 0; i < g_advertCatalog.advertCount; i++)
        g_bAdvertDownloaded[i] = CheckAdvertDownloaded(i);
}

/** Drops the adverts if the language has changed. */
void GameConfig::CheckAdvertLocale() {
    if (g_advertCatalog.magic != Advert::Catalog::MAGIC)
        return;
    if (!IsSameText(GetLocIsoCode(Resource::GetLocale()), g_advertCatalog.locale)) {
        Advert::Catalog none;
        memset(&none, 0, sizeof(none));
        none.magic = Advert::Catalog::MAGIC;
        none.size = sizeof(none);
        DeleteStaleAdverts(&g_advertCatalog, &none);
    }
}

bool GameConfig::HaveAdvertCatalog() { return g_advertCatalog.magic == Advert::Catalog::MAGIC; }

/** Does nothing in the released game. */
bool GameConfig::RequestAdvertCatalog() { return false; }

void GameConfig::Init() {
    memset(g_bAdvertDownloaded, 0, sizeof(g_bAdvertDownloaded));
    g_advertCatalog.magic = 0;
    g_pCurrentAdvertTexture = 0;
    g_pCurrentAdvertSize = 0;
    g_pCurrentAdvertData = 0;
    LoadCache();
    Request();
    u32 size = 0;
    char* data = Resource::DocumentFileLoad("ad.cat", &size);
    if (data) {
        if (*(u32*)data == Advert::Catalog::MAGIC)
            memcpy(&g_advertCatalog, data, sizeof(g_advertCatalog));
        CheckAdvertDownloadState();
        delete[] data;
    }
    CheckAdvertLocale();
}

/** Starts from the settings of the last download. ORIGINAL BEHAVIOR: a file from another device is not freed. */
bool GameConfig::LoadCache() {
    Release();
    u32 size = 0;
    char* data = Resource::DocumentFileLoad("rsbr.rcx", &size);
    if (!data)
        return false;
    ConfigCache* cache = (ConfigCache*)data;
    Encrypt::Process((u8*)cache->deviceId, size - 4, cache->offset, true);
    if (strcmp(Resource::GetUniqueDeviceID(), cache->deviceId))
        return false;
    if (g_config.Init(data + sizeof(ConfigCache), size - sizeof(ConfigCache)) == true) {
        CheckCriteria();
        Process();
    } else {
        Release();
    }
    delete[] data;
    return true;
}

/** Downloads the settings. */
bool GameConfig::Request() {
    if (g_bRequestPending | g_bRequestAdvertPending | g_bRequestAdvertCatalogPending)
        Resource::NetFileDownloadEnd();
    g_bRequestPending = true;
    g_bRequestAdvertPending = false;
    g_bRequestAdvertCatalogPending = false;
    if (!Resource::NetFileDownloadBegin("https://s3-eu-west-1.amazonaws.com/rsbr/Configuration/rsbr.rcc")) {
        g_bRequestPending = false;
        return false;
    }
    return true;
}

/** Does nothing in the released game. */
bool GameConfig::RequestAdvert() { return false; }

void GameConfig::Release() {
    if (g_config.valid)
        g_config.Release();
}

bool GameConfig::EvaluatePlayerStat(RemoteConfig::KeyValue* criterion) {
    PlayerState* state = AppMain::GetPlayerState();
    u32 stat = criterion->number;
    if (stat >= STAT_COUNT)
        return false;
    int value = (int)criterion->data;
    float valueFloat = value;
    int format = GetPlayerStatDataType((PlayerStatType)stat);
    switch (criterion->key) {
        case CRITERION_STAT_EQUAL: {
            int* actual = &state->stats[stat];
            switch (format) {
                case 0: return *actual == value;
                case 1: return *(float*)actual == valueFloat;
            }
            break;
        }
        case CRITERION_STAT_LESS: {
            int* actual = &state->stats[stat];
            switch (format) {
                case 0: return *actual < value;
                case 1: return *(float*)actual < valueFloat;
            }
            break;
        }
        case CRITERION_STAT_GREATER: {
            int* actual = &state->stats[stat];
            switch (format) {
                case 0: return *actual > value;
                case 1: return *(float*)actual > valueFloat;
            }
            break;
        }
    }
    return false;
}

bool GameConfig::IsNewUser() { return !(AppMain::GetPlayerState()->progress & PROGRESS_TUTORIAL_DONE); }

/** Works out whether the player is in the experiment. Those who are also send usage reports; the others don't. */
void GameConfig::CheckCriteria() {
    RemoteConfig* config = Get();
    if (!config)
        return;
    u32 userId = AppMain::GetPlayerState()->randomId;
    int count = config->GetCriteriaCount();
    bool passed = true;
    for (int i = 0; i < count && passed; i++) {
        RemoteConfig::KeyValue* criterion = config->GetCriteriaByIndex(i);
        switch (criterion->key) {
            case CRITERION_NEW_USER: {
                bool wanted = criterion->number;
                passed = IsNewUser() == wanted;
                break;
            }
            case CRITERION_STAT_EQUAL:
                passed = EvaluatePlayerStat(criterion);
                break;
            case CRITERION_STAT_LESS:
                passed = EvaluatePlayerStat(criterion);
                break;
            case CRITERION_STAT_GREATER:
                passed = EvaluatePlayerStat(criterion);
                break;
            case CRITERION_PERCENT:
                passed = config->TestPercentage(criterion->number, userId);
                break;
            default:
                passed = false;
                break;
        }
    }
    config->SetCriteriaPassed(passed, userId);
    AppMain::GetPlayerState()->analyticsOn = config->inExperiment;
    AppMain::GetAnalytics()->MasterSwitch(config->inExperiment);
    static bool s_analyticsStarted;
    if (config->inExperiment && !s_analyticsStarted) {
        AppMain::GetAnalytics()->InitialiseTracker((AnalyticsTracker)0, "UA-43334249-5");
        AppMain::GetAnalytics()->InitialiseTracker((AnalyticsTracker)1, "UA-43334249-6");
        AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)0x14, GetAnalyticsReportCode());
        AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)5, GetAnalyticsReportCode());
        if (g_bPreInitPakOK) {
            AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)0xf, "Good");
            AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)8, "Good");
        } else {
            AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)0xf, "Bad");
            AppMain::GetAnalytics()->SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)8, "Bad");
        }
        AppMain::GetAnalytics()->StartSession();
        if (!g_bPreInitPakOK)
            AppMain::GetAnalytics()->Enable(false);
        s_analyticsStarted = true;
    }
}

/** The settings, once they are there. This is also where downloads are finished. */
RemoteConfig* GameConfig::Get() {
    if (g_bRequestPending) {
        if (Resource::NetFileDownloadFailed() == true) {
            g_bRequestPending = false;
            Resource::NetFileDownloadEnd();
        } else if (Resource::NetFileDownloadSucceeded() == true) {
            Release();
            g_bRequestPending = false;
            u32 size = 0;
            char* data = (char*)Resource::NetFileDownloadGetData(size);
            if (data) {
                Descramble((u8*)data, size, 0xcabba9e5);
                if (g_config.Init(data, size) == true) {
                    CheckCriteria();
                    Process();
                    SaveCache(data, size);
                } else {
                    Release();
                }
            } else {
                Release();
            }
            Resource::NetFileDownloadEnd();
        }
    } else if (g_bRequestAdvertCatalogPending) {
        if (Resource::NetFileDownloadFailed() == true) {
            g_bRequestAdvertCatalogPending = false;
            Resource::NetFileDownloadEnd();
        } else {
            bool bad = false;
            if (Resource::NetFileDownloadSucceeded() == true) {
                g_bRequestAdvertCatalogPending = false;
                u32 size = 0;
                Advert::Catalog* catalog = (Advert::Catalog*)Resource::NetFileDownloadGetData(size);
                if (catalog) {
                    DeleteStaleAdverts(&g_advertCatalog, catalog);
                    bad = true;
                    if (catalog->magic == Advert::Catalog::MAGIC) {
                        memcpy(&g_advertCatalog, catalog, sizeof(g_advertCatalog));
                        Resource::DocumentFileSave("ad.cat", &g_advertCatalog, size);
                        bad = false;
                    }
                }
                Resource::NetFileDownloadEnd();
            }
            if (g_advertCatalog.magic == Advert::Catalog::MAGIC && !bad)
                CheckAdvertLocale();
        }
    } else if (g_bRequestAdvertPending) {
        if (Resource::NetFileDownloadFailed() == true) {
            g_bRequestAdvertPending = false;
            Resource::NetFileDownloadEnd();
        } else if (Resource::NetFileDownloadSucceeded() == true) {
            g_bRequestAdvertPending = false;
            u32 size = 0;
            Advert::Data* data = (Advert::Data*)Resource::NetFileDownloadGetData(size);
            if (data && data->magic == Advert::Data::MAGIC) {
                Resource::DocumentFileSave(g_advertCatalog.adverts[g_pendingAdvertIndex].GetFilename(), data, size);
                g_bAdvertDownloaded[g_pendingAdvertIndex] = true;
            }
            Resource::NetFileDownloadEnd();
        }
    }
    if (!g_config.valid)
        return 0;
    if (AppMain::GetGame() && AppMain::GetFrontEnd() && !g_bProcessingComplete)
        Process();
    return &g_config;
}

const char* GameConfig::GetAnalyticsReportCode() {
    if (Get())
        return Get()->GetAnalyticsReportCode();
    return kDefaultReportCode;
}

/** Reads one of the game's groups of settings from the download, if it is there. */
bool GameConfig::ProcessSerialiseObject(SerialiseObject* object, u32 key) {
    if (Get()) {
        RemoteConfig::KeyValue* value = Get()->FindProperty(key);
        if (value && value->type == RemoteConfig::TYPE_DATA)
            return object->SerialiseIn(value->data, value->size);
    }
    return false;
}

/** Gives every part of the game its downloaded settings, over those from its files. */
void GameConfig::Process() {
    Game* game = AppMain::GetGame();
    FrontEnd* frontEnd = AppMain::GetFrontEnd();
    if (game && frontEnd) {
        for (SerialiseObject* object = SerialiseObject::g_pList; object; object = object->next)
            object->SerialiseIn(object->path.c_str());
        g_bProcessingComplete = true;
        Player* player = AppMain::GetPlayer();
        if (g_config.FindProperty(CONFIG_KEY_GAME))
            ProcessSerialiseObject(&game->config, CONFIG_KEY_GAME);
        if (g_config.FindProperty(CONFIG_KEY_COMMERCE))
            ProcessSerialiseObject(&game->commerce, CONFIG_KEY_COMMERCE);
        if (g_config.FindProperty(CONFIG_KEY_SACKBOY) && player)
            ProcessSerialiseObject(&player->sackboy, CONFIG_KEY_SACKBOY);
        if (g_config.FindProperty(CONFIG_KEY_NEGATIVITRON) && player)
            ProcessSerialiseObject(&player->negativitron, CONFIG_KEY_NEGATIVITRON);
        if (g_config.FindProperty(CONFIG_KEY_JETPACK) && player)
            ProcessSerialiseObject(&player->jetpack, CONFIG_KEY_JETPACK);
        if (g_config.FindProperty(CONFIG_KEY_FRONT_END))
            ProcessSerialiseObject(&frontEnd->config, CONFIG_KEY_FRONT_END);
    } else {
        g_bProcessingComplete = false;
    }
}

/** Keeps the settings for the next start, scrambled and only for this device. */
bool GameConfig::SaveCache(char* data, u32 size) {
    if (!data)
        return false;
    u32 cacheSize = size + sizeof(ConfigCache);
    char* buffer = new char[cacheSize];
    ConfigCache* cache = (ConfigCache*)buffer;
    const char* id = Resource::GetUniqueDeviceID();
    memset(cache->deviceId, 0, sizeof(cache->deviceId));
    memcpy(cache->deviceId, id, strlen(id) + 1);
    memcpy(buffer + sizeof(ConfigCache), data, size);
    cache->offset = VeryRandom::Get32();
    Encrypt::Process((u8*)cache->deviceId, cacheSize - 4, cache->offset, false);
    bool saved = Resource::DocumentFileSave("rsbr.rcx", buffer, cacheSize);
    delete[] buffer;
    return saved;
}

bool GameConfig::HaveAdvertImage() {
    for (u32 i = 0; i < g_advertCatalog.advertCount; i++)
        if (g_bAdvertDownloaded[i])
            return true;
    return false;
}

bool GameConfig::LoadAdvertFromCache(int advert) {
    if (g_bAdvertDownloaded[advert]) {
        const char* name = g_advertCatalog.adverts[advert].GetFilename();
        delete[] g_pCurrentAdvertData;
        g_pCurrentAdvertData = Resource::DocumentFileLoad(name, &g_pCurrentAdvertSize);
        if (g_pCurrentAdvertData)
            return true;
    }
    return false;
}

/** Picks an advert at random and makes a texture of its picture. */
bool GameConfig::LoadAdvert() {
    ReleaseAdvert();
    if (g_advertCatalog.advertCount == 0)
        return false;
    u32 advert = VeryRandom::Get() % g_advertCatalog.advertCount;
    for (u32 i = 0; i < g_advertCatalog.advertCount; i++) {
        if (LoadAdvertFromCache(advert)) {
            Advert::Data* data = (Advert::Data*)g_pCurrentAdvertData;
            u8* picture = (u8*)data + data->pictureOffset;
            JPG jpg(picture, data->pictureSize, picture + data->pictureSize, data->alphaSize);
            delete g_pCurrentAdvertTexture;
            g_pCurrentAdvertTexture = new Texture(&jpg);
            return true;
        }
        advert = (advert + 1) % g_advertCatalog.advertCount;
    }
    return false;
}

void GameConfig::ReleaseAdvert() {
    delete g_pCurrentAdvertTexture;
    delete[] g_pCurrentAdvertData;
    g_pCurrentAdvertTexture = 0;
    g_pCurrentAdvertData = 0;
    g_pCurrentAdvertSize = 0;
}

Texture* GameConfig::GetAdvertTexture() { return g_pCurrentAdvertTexture; }
const char* GameConfig::GetAdvert() { return g_pCurrentAdvertData; }
int GameConfig::GetAdTextCount() { return g_advertCatalog.textCount; }
const char* GameConfig::GetAdText(int text) { return g_advertCatalog.texts[text]; }
