#pragma once
#include "types.h"

/** One of the three missions on the current mission level. */
struct MissionSlot {
    u32 id;
    bool done[3];    /**< per part, for missions that have to be done in several worlds or runs */
    int progress[3];
};

struct MissionState {
    MissionSlot slots[3];
    void ResetInOneGame();
};

/** Bits of PlayerState::purchases, named after the AppMain::Owns... functions that test them. */
enum PurchaseFlag {
    PURCHASE_MORE_GOODIES = 1 << 0,
    PURCHASE_FREE_BOOSTS = 1 << 2,
    PURCHASE_AUTO_SHIELD = 1 << 3,
    PURCHASE_SANTA_COSTUME = 1 << 10
};

/** Bits of PlayerState::progress. */
enum ProgressFlag {
    PROGRESS_DOUBLE_BUBBLE = 1 << 1,   /**< bought */
    PROGRESS_TUTORIAL_DONE = 1 << 2
};

/** Bits of PlayerState::flags. */
enum PlayerFlag {
    FLAG_COLLECTED_10000_BUBBLES = 1 << 3,
    FLAG_COLLECTED_1000000_BUBBLES = 1 << 4
};

/** Statistics that missions count. Most are kept twice: for the whole save game and for the current run. */
enum PlayerStat {
    STAT_BUBBLES_COLLECTED = 25,
    STAT_BUBBLES_SPENT = 26,
    STAT_MONEY_SPENT = 97,       /**< a float */
    STAT_DAILY_PLAY_DAY = 99,
    STAT_DAILY_PLAY_START = 100,
    STAT_COUNT = 102,
    STATE_STAT_COUNT = 13        /**< numbered -1, -2, ...: these describe the moment, for example the costume worn */
};

enum { COSTUME_COUNT = 13 };

/** Costumes by number, from the notes in the game's settings. */
enum {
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
    COSTUME_WOLF = 12
};

/** Everything that is remembered about the player. The first SAVED_SIZE bytes are the save game. */
struct PlayerState {
    enum { VERSION = 45, SAVED_SIZE = 0xed4 };

    u32 version;                 /* 0x0 */
    u32 purchases;               /* 0x4, PurchaseFlag bits */
    u8 season;                   /* 0x8: 0 none, 1 Christmas (it snows), 2 Valentine */
    UNKNOWN(0x9, 0xc);
    struct Settings { char bytes[0x10]; } settings;  /* 0xc: survives starting a new game */
    u32 bubbles;                 /* 0x1c: the balance */
    u32 bubblesSpent;            /* 0x20 */
    u32 bubblesCollected;        /* 0x24: the lifetime total */
    u32 bubblesCounter28;        /* 0x28, a third counter raised with them; meaning unknown */
    int multiplier;              /* 0x2c: raised by completing missions */
    int unknown30;               /* 0x30, starts at 1 */
    int multiplierBonus;         /* 0x34 */
    int unknown38;               /* 0x38, starts at -1 */
    u32 progress;                /* 0x3c, ProgressFlag bits */
    u32 flags;                   /* 0x40, PlayerFlag bits */
    UNKNOWN(0x44, 0x5c);
    int stats[99];               /* 0x5c, PlayerStat; negative ones are not counted */
    int dailyPlayDay;            /* 0x1e8 */
    int dailyPlayStart;          /* 0x1ec, in seconds since 1970 */
    int stat101;                 /* 0x1f0 */
    int stateStats[STATE_STAT_COUNT];  /* 0x1f4 */
    UNKNOWN(0x228, 0x288);
    int unknown288;              /* 0x288 */
    UNKNOWN(0x28c, 0x434);
    u32 hearts;                  /* 0x434: Save-Me Hearts */
    int skipCount;               /* 0x438: missions skipped for bubbles, probably */
    UNKNOWN(0x43c, 0x440);
    u8 costumeWorn[3];          /* 0x440 */
    UNKNOWN(0x443, 0x444);
    u8 costumeOwned[COSTUME_COUNT];      /* 0x444: a bit for each part */
    UNKNOWN(0x451, 0x484);
    bool costumeBragged[COSTUME_COUNT];  /* 0x484: shared on Facebook */
    UNKNOWN(0x491, 0x4c4);
    u32 stickers[18];            /* 0x4c4, bits */
    u32 specialStickers[1];      /* 0x50c, bits */
    UNKNOWN(0x510, 0x556);
    bool analyticsOn;            /* 0x556 */
    UNKNOWN(0x557, 0x578);
    MissionState missions;       /* 0x578 */
    int playerLevel;             /* 0x5b4 */
    UNKNOWN(0x5b8, 0xe10);
    u32 randomId;                /* 0xe10 */
    char deviceId[0x80];         /* 0xe14: a save game only loads on the device it was made on */
    UNKNOWN(0xe94, 0xed4);
    int runStats[STAT_COUNT];    /* 0xed4: the same statistics for this run */
    int runStateStats[STATE_STAT_COUNT];  /* 0x106c */
    bool dirty;                  /* 0x10a0: something changed and has to be saved */

    bool HasSticker(int sticker) const {
        int word = sticker >> 5;
        return (stickers[word] & (1 << (sticker - (word << 5)))) != 0;
    }

    void AddCostumePart(int costume, int part) {
        costumeOwned[costume] |= 1 << part;
        dirty = true;
    }
    void RemoveCostumePart(int costume, int part) {
        costumeOwned[costume] |= 1 << part;
        costumeOwned[costume] -= 1 << part;
        dirty = true;
    }

    void Reset();
    bool LoadState();
    bool SaveState();
    void AddBubbles(u32 amount);
    void AddStickers(int count);
    void AddMissionStat(int stat, int amount);
    void AddMissionStat(int stat, u32 amount);
    void AddMissionStat(int stat, float amount);
    void SetMissionStat(int stat, int value);
    void SetMissionStat(int stat, float value);
    void AdvanceCompletedMissions();
    void CheckStickerCounts();
};
