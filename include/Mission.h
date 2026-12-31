#pragma once
#include "types.h"

/** A row of the mission table. */
struct MissionInfo {
    UNKNOWN(0x0, 0x3);
    u8 partCount;       /* 0x3 */
    UNKNOWN(0x4, 0x5);
    bool inOneGame;     /* 0x5, has to be done in a single run */
};

MissionInfo* _GetMission(u32 id, u32* outValue);
