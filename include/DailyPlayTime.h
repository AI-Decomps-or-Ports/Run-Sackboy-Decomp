#pragma once
#include "types.h"

/** The reward for coming back every day. Compares the clock of the device with one from the internet. */
class DailyPlayTime {
public:
    static void CheckDailyPlay();
    static int GetTimeToGo();
    static bool GetCanShowDailyPlay();
    static int GetDailyPlayDay();
    static void RefreshCurrentDailyPlayTime();
    static bool CheckRealTime();
    static bool ShowNetNeededText();
    static bool ShowWrongTimeText();
    static const char* GetCurrentTimeAsHHMMSS();
    static bool GetTimeAtZero();
    static void SetShownDailyPlay();
};
