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

/** Bits of PlayerState::boostPurchases. */
enum {
    PURCHASE_DOUBLE_BUBBLE = 1 << 1,
    PROGRESS_SPECIAL_SET_STARTED = 1 << 29,    /* cleared by the first special sticker of a set, probably so that the game tells about it */
    PROGRESS_SPECIAL_SET_COMPLETED = 1 << 30   /* the same for the last one */
};

/** Bits of PlayerState::flags. */
enum PlayerFlag {
    FLAG_COLLECTED_10000_BUBBLES = 1 << 3,
    FLAG_COLLECTED_1000000_BUBBLES = 1 << 4,
    FLAG_POPPED_1000_ENEMIES = 1 << 8,  /* probably */
    FLAG_POPPED_WITH_SHIELD = 1 << 9    /* probably: an enemy with the shield on */
};

/** Everything that is saved about the player. */
struct PlayerState {
    UNKNOWN(0x0, 0x4);
    u32 purchases;               /* 0x4, PurchaseFlag bits */
    UNKNOWN(0x8, 0x1c);
    u32 bubbles;                 /* 0x1c, probably the balance: AddBubbles raises it with the two counters below */
    UNKNOWN(0x20, 0x24);
    u32 bubblesCollected;        /* 0x24, probably the lifetime total: the 10,000 and 1,000,000 checks use it */
    u32 bubblesCounter28;        /* 0x28, a third counter raised with them; meaning unknown */
    UNKNOWN(0x2c, 0x38);
    int unknown38;               /* 0x38: a CostumePickup or -1, probably the one that the player is about to get */
    u32 boostPurchases;          /* 0x3c, PURCHASE_DOUBLE_BUBBLE; other bits unknown */
    u32 flags;                   /* 0x40, PlayerFlag bits */
    UNKNOWN(0x44, 0x58);
    int unknown58;               /* 0x58, goes up when a run reaches another theme */
    int stats[99];               /* 0x5c, by stat number; one below 0 does not count. Real length unknown */
    UNKNOWN(0x1e8, 0x434);
    int hearts;                  /* 0x434: Save-Me Hearts */
    UNKNOWN(0x438, 0x440);
    u8 costumeWorn[3];           /* 0x440, by CostumePart */
    UNKNOWN(0x443, 0x484);
    bool costumeBragged[1];      /* 0x484, by costume; length unknown */
    UNKNOWN(0x485, 0x4c4);
    u32 stickers[18];            /* 0x4c4: a bit for each */
    u32 specialStickers[1];      /* 0x50c: the same; real length unknown */
    UNKNOWN(0x510, 0x554);
    bool newSticker;             /* 0x554, probably */
    bool freebieCollected;       /* 0x555, probably */
    UNKNOWN(0x556, 0xdc0);
    u8 pickupLevel[4];           /* 0xdc0, by CostumePickup: how far it is upgraded; chooses the model and how long it lasts */
    u8 shieldLevel;              /* 0xdc4 */
    UNKNOWN(0xdc5, 0xed4);
    int runStats[99];            /* 0xed4, probably the same stats for one run only. Real length unknown */
    UNKNOWN(0x1060, 0x10a0);
    bool dirty;                  /* 0x10a0, something changed and has to be saved */

    void AddBubbles(u32 amount);
    void AddMissionStat(int stat, u32 amount);
    void AddMissionStat(int stat, int amount);
    void SaveState();
    void CheckStickerCounts();

    bool HasStickerSet(int set) const {
        int word = set >> 3;
        return ((stickers[word] >> ((set - (word << 3)) * 4)) & 0xf) == 0xf;
    }
    u32 GetSpecialStickerSet(int set) const {
        int word = set >> 3;
        return (specialStickers[word] >> ((set - (word << 3)) * 4)) & 0xf;
    }
    bool HasSpecialStickerSet(int set) const { return GetSpecialStickerSet(set) == 0xf; }
    void ClearProgress(u32 flag) {
        if (boostPurchases & flag) {
            boostPurchases -= flag;
            dirty = true;
        }
    }

    /** Counts something in all three places: the run, the total and the missions. */
    void AddStat(int stat, int amount) {
        if (runStats[stat] >= 0)
            runStats[stat] += amount;
        if (stats[stat] >= 0) {
            stats[stat] += amount;
            dirty = true;
        }
        AddMissionStat(stat, amount);
    }
};
