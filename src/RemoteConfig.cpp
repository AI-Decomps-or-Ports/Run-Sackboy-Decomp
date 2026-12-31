#include "RemoteConfig.h"

#include <stdio.h>
#include <string.h>

#include "Pak.h"

static char s_analyticsReportCode[32];

/** Points each value that has data at its place in the file. Returns how many bytes they take together. */
int RemoteConfig_FixPointers(const char* strings, RemoteConfig::KeyValue* values, u32 count) {
    char* p = (char*)strings;
    for (u32 i = 0; i < count; i++) {
        if (values[i].size) {
            char** place = &values[i].data;
            *place = p;
            p += values[i].size;
        }
    }
    return p - strings;
}

const char* RemoteConfig::GetAnalyticsReportCode() { return valid ? s_analyticsReportCode : 0; }
int RemoteConfig::GetCriteriaCount() { return header.criteriaCount; }
RemoteConfig::KeyValue* RemoteConfig::GetCriteriaByIndex(int index) { return &criteria[index]; }

RemoteConfig::KeyValue* RemoteConfig::FindDefaultProperty(u32 key) {
    for (u32 i = 0; i < header.defaultCount; i++)
        if (defaults[i].key == key)
            return &defaults[i];
    return 0;
}

RemoteConfig::KeyValue* RemoteConfig::FindExperimentPassProperty(u32 key) {
    for (u32 i = 0; i < header.passCount; i++)
        if (passValues[i].key == key)
            return &passValues[i];
    return 0;
}

RemoteConfig::KeyValue* RemoteConfig::FindExperimentFailProperty(u32 key) {
    for (u32 i = 0; i < header.failCount; i++)
        if (failValues[i].key == key)
            return &failValues[i];
    return 0;
}

/** The value for this player: the experiment's if there is one, otherwise the one for everyone. */
RemoteConfig::KeyValue* RemoteConfig::FindProperty(u32 key) {
    KeyValue* value = 0;
    if (!valid)
        return 0;
    if (inExperiment) {
        if (criteriaPassed)
            value = FindExperimentPassProperty(key);
        else
            value = FindExperimentFailProperty(key);
    }
    if (!value)
        value = FindDefaultProperty(key);
    return value;
}

/** Whether a user falls into the first percent of the players that take part in the experiment. */
bool RemoteConfig::TestPercentage(int percent, u32 id) {
    double limit = header.experimentPercent * (percent / 100.0);
    return id * 100.0 * (1.0 / 0xffffffff) < limit;
}

void RemoteConfig::SetCriteriaPassed(bool passed, u32 id) {
    inExperiment = false;
    criteriaPassed = passed;
    userId = id;
    if (id * 100.0 * (1.0 / 0xffffffff) < header.experimentPercent)
        inExperiment = true;
    sprintf(s_analyticsReportCode, "%s_%s", header.experimentName, passed ? "pass" : "fail");
}

/** Reads a downloaded file: the magic number, the unpacked size and zlib data. */
bool RemoteConfig::Init(char* packed, u32 size) {
    valid = false;
    if (*(u32*)packed != MAGIC)
        return false;
    data = Pak::Inflate(packed + 8, size - 8, *(u32*)(packed + 4), false);
    if (!data)
        return false;
    char* p = data;
    memset(&header, 0, sizeof(header));
    if (((Header*)data)->headerSize == sizeof(Header)) {
        memcpy(&header, data, sizeof(Header));
        p += ((Header*)data)->headerSize;
        valid = header.magic == MAGIC;
    }
    if (!valid) {
        delete[] data;
        memset(&header, 0, sizeof(header));
        data = 0;
        return false;
    }
    u32 offset = 0;
    defaults = (KeyValue*)(p + offset);
    offset += header.defaultCount * sizeof(KeyValue);
    criteria = (KeyValue*)(p + offset);
    offset += header.criteriaCount * sizeof(KeyValue);
    passValues = (KeyValue*)(p + offset);
    offset += header.passCount * sizeof(KeyValue);
    failValues = (KeyValue*)(p + offset);
    offset += header.failCount * sizeof(KeyValue);
    offset += RemoteConfig_FixPointers(p + offset, defaults, header.defaultCount);
    offset += RemoteConfig_FixPointers(p + offset, criteria, header.criteriaCount);
    offset += RemoteConfig_FixPointers(p + offset, passValues, header.passCount);
    offset += RemoteConfig_FixPointers(p + offset, failValues, header.failCount);
    return true;
}

RemoteConfig::~RemoteConfig() { Release(); }
