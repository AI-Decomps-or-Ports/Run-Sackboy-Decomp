#pragma once
#include "types.h"

/** How a mission's condition compares the statistic with the number wanted. */
enum MissionCompare { COMPARE_EQUAL, COMPARE_NOT_EQUAL, COMPARE_GREATER, COMPARE_LESS, COMPARE_LESS_EQUAL, COMPARE_GREATER_EQUAL };

/** A row of the mission table. */
struct MissionInfo {
    u16 textId;         /* 0x0: description, with places for the three targets */
    u8 stars;           /* 0x2: earned by doing it, 1 to 3 */
    u8 partCount;       /* 0x3 */
    u8 conditional;     /* 0x4: 1 when the first part only counts while the second one is met */
    bool inOneGame;     /* 0x5, has to be done in a single run */
    short stats[3];     /* 0x6: statistic that each part counts, a PlayerStatType */
    u8 compare[3];      /* 0xc, MissionCompare */
    UNKNOWN(0xf, 0x10);
    int targets[3];     /* 0x10 */

    MissionInfo(u16 textId, u8 stars, bool inOneGame, int stat, MissionCompare compare0, int target)
        : textId(textId), stars(stars), conditional(false), inOneGame(inOneGame) {
        partCount = 1;
        stats[0] = stat;
        compare[0] = compare0;
        targets[0] = target;
    }
    MissionInfo(u16 textId, u8 stars, bool inOneGame, int stat, MissionCompare compare0, int target, bool conditional,
                int stat1, MissionCompare compare1, int target1)
        : textId(textId), stars(stars), partCount(2), conditional(conditional), inOneGame(inOneGame) {
        stats[0] = stat;
        compare[0] = compare0;
        targets[0] = target;
        stats[1] = stat1;
        compare[1] = compare1;
        targets[1] = target1;
    }

    /** Whether a value reaches the target of a part. */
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
