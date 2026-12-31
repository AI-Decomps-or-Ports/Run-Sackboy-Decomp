#pragma once
#include "types.h"

/** How a mission's condition compares the statistic with the number wanted. */
enum MissionCompare { COMPARE_EQUAL, COMPARE_NOT_EQUAL, COMPARE_GREATER, COMPARE_LESS, COMPARE_LESS_EQUAL, COMPARE_GREATER_EQUAL };

/** A row of the mission table. */
struct MissionInfo {
    u16 text;           /* 0x0: number of the text that describes it */
    u8 pictures;        /* 0x2: small pictures beside the message, see ToolTipManager */
    u8 partCount;       /* 0x3 */
    u8 conditional;     /* 0x4: 1 when the first part only counts while the second one is met */
    bool inOneGame;     /* 0x5, has to be done in a single run */
    short stats[3];     /* 0x6: statistic that each part counts, a PlayerStatType */
    u8 compare[3];      /* 0xc, MissionCompare */
    UNKNOWN(0xf, 0x10);
    int targets[3];     /* 0x10 */

    bool IsMet(int part, int value) const {
        switch (compare[part]) {
            case COMPARE_EQUAL: return value == targets[part];
            case COMPARE_NOT_EQUAL: return value != targets[part];
            case COMPARE_GREATER: return value > targets[part];
            case COMPARE_LESS: return value < targets[part];
            case COMPARE_LESS_EQUAL: return value <= targets[part];
            case COMPARE_GREATER_EQUAL: return value >= targets[part];
        }
        return false;
    }
};

MissionInfo* _GetMission(u32 id, u32* outValue);

/** Statistics by number; those below 0 describe the moment instead of being counted. */
enum PlayerStatType { STAT_0 };

/** 1 for statistics that are kept as a float, 0 for whole numbers. */
inline int GetPlayerStatDataType(PlayerStatType stat) {
    static int sFormat[103] = {
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0};
    if (stat < 0)
        return 0;
    return sFormat[stat];
}
