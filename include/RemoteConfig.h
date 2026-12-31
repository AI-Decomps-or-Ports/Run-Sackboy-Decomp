#pragma once
#include <string.h>

#include "types.h"

/** Settings downloaded from the game's web server, with an experiment that only some players are part of. */
class RemoteConfig {
public:
    enum { MAGIC = 0xc02f16 };
    enum ValueType { TYPE_DATA = 3 };

    struct KeyValue {
        u16 key;             /* 0x0 */
        u8 type;             /* 0x2, ValueType; the meaning of other values depends on the user */
        UNKNOWN(0x3, 0x4);
        u32 size;            /* 0x4: bytes at data, or 0 when the value is stored in place */
        char* data;          /* 0x8: set by RemoteConfig_FixPointers. Criteria have the number to compare with here */
        int number;          /* 0xc: the value itself for those without data */
    };

    struct Header {
        u32 magic;               /* 0x4 */
        u32 headerSize;          /* 0x8 */
        char experimentName[16]; /* 0xc */
        float experimentPercent; /* 0x1c: how many of the players take part */
        u32 defaultCount;        /* 0x20 */
        u32 criteriaCount;       /* 0x24 */
        u32 passCount;           /* 0x28 */
        u32 failCount;           /* 0x2c */
    };

    bool valid;              /* 0x0 */
    bool criteriaPassed;     /* 0x1 */
    bool inExperiment;       /* 0x2 */
    Header header;           /* 0x4 */
    KeyValue* defaults;      /* 0x30: settings for everyone */
    KeyValue* criteria;      /* 0x34: conditions a player has to meet */
    KeyValue* passValues;    /* 0x38: settings for those in the experiment who meet them */
    KeyValue* failValues;    /* 0x3c: settings for those in the experiment who don't */
    char* data;              /* 0x40 */
    u32 userId;              /* 0x44: a random number that decides whether the player is in the experiment */

    RemoteConfig() { memset(this, 0, sizeof(RemoteConfig)); }
    ~RemoteConfig();

    void Release() {
        delete[] data;
        memset(this, 0, sizeof(RemoteConfig));
    }

    bool Init(char* packed, u32 size);
    const char* GetAnalyticsReportCode();
    int GetCriteriaCount();
    KeyValue* GetCriteriaByIndex(int index);
    KeyValue* FindDefaultProperty(u32 key);
    KeyValue* FindExperimentPassProperty(u32 key);
    KeyValue* FindExperimentFailProperty(u32 key);
    KeyValue* FindProperty(u32 key);
    bool TestPercentage(int percent, u32 id);
    void SetCriteriaPassed(bool passed, u32 id);
};

int RemoteConfig_FixPointers(const char* strings, RemoteConfig::KeyValue* values, u32 count);
