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
enum { PURCHASE_DOUBLE_BUBBLE = 1 << 1 };

/** Bits of PlayerState::flags. */
enum PlayerFlag {
    FLAG_COLLECTED_10000_BUBBLES = 1 << 3,
    FLAG_COLLECTED_1000000_BUBBLES = 1 << 4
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
    UNKNOWN(0x2c, 0x3c);
    u32 boostPurchases;          /* 0x3c, PURCHASE_DOUBLE_BUBBLE; other bits unknown */
    u32 flags;                   /* 0x40, PlayerFlag bits */
    UNKNOWN(0x44, 0xbc);
    int statBC;                  /* 0xbc: the score that the base Leaderboard class shows for the player; probably unused */
    int counterC0;               /* 0xc0, only counts while it is 0 or more; meaning unknown */
    UNKNOWN(0xc4, 0x288);
    int unknown288;              /* 0x288: the player's score on the Facebook leaderboard, probably the best one */
    UNKNOWN(0x28c, 0xf38);
    int counterF38;              /* 0xf38, only counts while it is 0 or more; meaning unknown */
    UNKNOWN(0xf3c, 0x10a0);
    bool dirty;                  /* 0x10a0, something changed and has to be saved */

    void AddBubbles(u32 amount);
    void AddMissionStat(int stat, u32 amount);
    void SaveState();
};
