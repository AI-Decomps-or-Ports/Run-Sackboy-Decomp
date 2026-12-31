#include "DailyPlayTime.h"

#include <time.h>

#include "PlayerState.h"

namespace AppMain { PlayerState* GetPlayerState(); }
namespace Resource {
bool IsInternetAvailable();
void CheckNetworkTime();
u32 GetNetworkTime();
}

enum {
    SECONDS_PER_DAY = 86400,
    CLOCK_TOLERANCE = 150,       /**< seconds the device's clock may be off */
    NETWORK_CHECK_INTERVAL = 60
};

static bool s_canShow;       /**< a new day has begun and its reward has not been shown yet */
static bool s_netNeeded;
static u8 s_wrongTime;
static int s_timeToGo;       /**< seconds until the next reward */
static int s_day;            /**< how many days in a row */
static int s_lastCheck;      /**< when the network time was last asked for */
static int s_networkTime;
static char s_timeText[9];

static inline void RestartDailyPlay(PlayerState* state, time_t now) {
    s_canShow = false;
    s_day = 0;
    state->dailyPlayDay = 0;
    state->dailyPlayStart = now;
    state->dirty = true;
    state->SaveState();
}

/** Moves on to the next day if it has begun, or starts again if a day was missed. */
void DailyPlayTime::CheckDailyPlay() {
    time_t now;
    time(&now);
    PlayerState* state = AppMain::GetPlayerState();
    int start = state->dailyPlayStart;
    s_timeToGo = 0;
    int elapsed = now - start;
    if (elapsed > 0) {
        s_day = state->dailyPlayDay;
        if (elapsed > (s_day + 1) * SECONDS_PER_DAY) {
            if (elapsed < (s_day + 2) * SECONDS_PER_DAY) {
                s_day++;
                s_canShow = true;
            } else {
                RestartDailyPlay(state, now);
            }
        }
    } else {
        RestartDailyPlay(state, now);
    }
}

int DailyPlayTime::GetTimeToGo() { return s_timeToGo; }
bool DailyPlayTime::GetCanShowDailyPlay() { return s_canShow; }
int DailyPlayTime::GetDailyPlayDay() { return s_day; }

void DailyPlayTime::RefreshCurrentDailyPlayTime() {
    time_t now;
    time(&now);
    PlayerState* state = AppMain::GetPlayerState();
    int start = state->dailyPlayStart;
    int elapsed = now - start;
    s_timeToGo = (s_day + 1) * SECONDS_PER_DAY - elapsed;
    if (s_timeToGo > SECONDS_PER_DAY) {
        s_timeToGo = SECONDS_PER_DAY;
        RestartDailyPlay(state, now);
    }
    if (now > start) {
        if (s_timeToGo < 0) {
            s_timeToGo = 0;
            if (Resource::IsInternetAvailable() == true) {
                if (Resource::GetNetworkTime()) {
                    s_netNeeded = false;
                    if (CheckRealTime()) {
                        s_lastCheck = now;
                        CheckDailyPlay();
                        s_netNeeded = false;
                    } else if (s_lastCheck < now - NETWORK_CHECK_INTERVAL) {
                        s_lastCheck = now;
                        Resource::CheckNetworkTime();
                    }
                } else {
                    Resource::CheckNetworkTime();
                    s_lastCheck = now;
                    s_netNeeded = false;
                }
            } else {
                s_netNeeded = true;
            }
        } else {
            s_netNeeded = false;
        }
    } else {
        s_netNeeded = false;
    }
}

/** Whether the device's clock agrees with the one from the internet. */
bool DailyPlayTime::CheckRealTime() {
    time_t now;
    time(&now);
    if (s_lastCheck > now)
        s_lastCheck = 0;
    s_networkTime = Resource::GetNetworkTime();
    if (s_networkTime - now > -CLOCK_TOLERANCE && s_networkTime - now < CLOCK_TOLERANCE) {
        s_wrongTime = false;
        return true;
    }
    s_wrongTime = (s_networkTime > 0) & (s_timeToGo < CLOCK_TOLERANCE);
    return false;
}

bool DailyPlayTime::ShowNetNeededText() { return s_netNeeded; }
bool DailyPlayTime::ShowWrongTimeText() {
    return s_wrongTime == 1 && !s_netNeeded;
}

const char* DailyPlayTime::GetCurrentTimeAsHHMMSS() {
    RefreshCurrentDailyPlayTime();
    CheckRealTime();
    int hours = s_timeToGo / 3600;
    int minutes = s_timeToGo / 60 % 60;
    int seconds = s_timeToGo % 60;
    s_timeText[0] = '0' + hours / 10;
    s_timeText[1] = '0' + hours % 10;
    s_timeText[2] = ':';
    s_timeText[3] = '0' + minutes / 10;
    s_timeText[4] = '0' + minutes % 10;
    s_timeText[5] = ':';
    s_timeText[6] = '0' + seconds / 10;
    s_timeText[7] = '0' + seconds % 10;
    s_timeText[8] = 0;
    return s_timeText;
}

bool DailyPlayTime::GetTimeAtZero() { return s_timeToGo <= 0; }

void DailyPlayTime::SetShownDailyPlay() {
    PlayerState* state = AppMain::GetPlayerState();
    state->dailyPlayDay = s_day;
    state->dirty = true;
    s_canShow = false;
    RefreshCurrentDailyPlayTime();
}
