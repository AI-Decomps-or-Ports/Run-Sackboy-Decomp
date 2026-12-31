#pragma once
#include <string.h>

#include "types.h"

/** Costumes by number, from the notes in the game's settings. */
enum Costume {
    COSTUME_DEFAULT = 0,
    COSTUME_HORSE_RIDER = 1,
    COSTUME_PRINCESS = 2,
    COSTUME_FOOTBALLER = 3,
    COSTUME_YETI = 4,
    COSTUME_SACKICORN = 5,
    COSTUME_KANGAROO = 6,
    COSTUME_MAYAN = 7,
    COSTUME_CROCODILE = 8,
    COSTUME_AVIATOR = 9,
    COSTUME_SANTA = 10,
    COSTUME_OWL = 11,
    COSTUME_WOLF = 12,
    COSTUME_COUNT = 13
};

/** What a costume, or a part of it, does for the player. */
enum CostumeBoost {
    BOOST_NONE = 0,
    BOOST_MULTIPLIER = 1
};

/** What one part of a costume does, for building the table. */
struct CostumePartBoost {
    u8 count;            /* 0x0 */
    u8 kinds[4];         /* 0x1, CostumeBoost */
    u8 amounts[4];       /* 0x5 */

    CostumePartBoost() { memset(this, 0, sizeof(*this)); }
    CostumePartBoost(CostumeBoost kind, int amount) {
        memset(this, 0, sizeof(*this));
        count = 1;
        kinds[0] = kind;
        amounts[0] = amount;
    }
};

struct CostumeBoostInfo {
    struct Boosts {
        u8 kinds[4];     /* 0x0, CostumeBoost */
        u8 amounts[4];   /* 0x4 */
    };

    u8 kinds[4];         /* 0x0, CostumeBoost: of the first part */
    u8 amounts[4];       /* 0x4 */
    Boosts otherParts[2];  /* 0x8 */
    Boosts whole;        /* 0x18: of the three parts together */

    CostumeBoostInfo(CostumePartBoost part1, CostumePartBoost part2, CostumePartBoost part3);

    /** How much a costume adds to the score multiplier. */
    int GetMultiplier() const {
        for (int i = 0; i <= 3; i++)
            if (kinds[i] == BOOST_MULTIPLIER)
                return amounts[i];
        return 0;
    }
};

CostumeBoostInfo* GetCostumeInfo(Costume costume);

/** The costumes in the order in which the player is told about them. */
inline int GetCostumeByUnlockOrder(int index) {
    static int order[COSTUME_COUNT] = {10, 0, 6, 4, 2, 3, 1, 11, 8, 12, 7, 5, 9};
    return order[index];
}

/** Finds a costume's place in that order. */
inline void FindInUnlockOrder(int costume, int& outIndex) {
    for (u32 i = 0; i < COSTUME_COUNT; i++) {
        if (GetCostumeByUnlockOrder(i) == costume) {
            outIndex = i;
            break;
        }
    }
}

/** Text number of a costume's name. */
inline int GetCostumeName(Costume costume) {
    static int name[COSTUME_COUNT] = {253, 254, 255, 256, 257, 258, 259, 260, 261, 540, 612, 634, 671};
    return name[costume];
}
