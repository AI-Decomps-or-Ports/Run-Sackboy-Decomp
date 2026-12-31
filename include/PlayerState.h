#pragma once
#include <string.h>

#include "CostumeInfo.h"
#include "Mission.h"
#include "types.h"
#include "HashPlayerID.h"

/** A statistic: some are whole numbers, others are not. GetPlayerStatDataType tells which. */
union StatValue {
    float f;
    int i;
};

/** One of the three missions on the current mission level. */
struct MissionSlot {
    u32 id;
    bool done[3];    /**< per part, for missions that have to be done in several worlds or runs */
    bool celebrated; /**< the menu has shown that it is done */
    StatValue progress[3];

    bool IsDone(const MissionInfo* mission) const {
        for (int part = 0; part < mission->partCount; part++)
            if (!done[part])
                return false;
        return true;
    }
};

struct MissionState {
    MissionSlot slots[3];
    void ResetInOneGame();
};

/** Bits of PlayerState::purchases, named after the AppMain::Owns... functions that test them. */
enum PurchaseFlag {
    PURCHASE_MORE_GOODIES = 1 << 0,
    PURCHASE_INITIAL_STICKER = 1 << 1,  /**< not a purchase; see AppMain::SetInitialStickerOn */
    PURCHASE_FREE_BOOSTS = 1 << 2,
    PURCHASE_AUTO_SHIELD = 1 << 3,
    PURCHASE_STICKER_AWARD_SEEN = 1 << 4,  /**< not bought: the sticker book has explained the first prize */
    PURCHASE_SANTA_COSTUME = 1 << 10,
    PURCHASE_OWL_COSTUME = 1 << 11,     /**< probably */
    PURCHASE_NEGATIVITRON_SEEN = 1 << 14  /**< not a purchase: the player knows how to shake him off */
};

/** Bits of PlayerState::progress. */
enum ProgressFlag {
    PROGRESS_MUSIC_OFF = 1 << 0,
    PROGRESS_DOUBLE_BUBBLE = 1 << 1,   /**< bought */
    PROGRESS_TUTORIAL_DONE = 1 << 2,
    PROGRESS_STICKERS_SEEN = 1 << 3,     /**< the sticker book has explained itself */
    PROGRESS_REACHED_THEMES = 1 << 4,  /**< has come to another theme twice: from now on the runs use the ordinary list of prefabs */
    PROGRESS_SOUND_OFF = 1 << 13,
    PROGRESS_ANALYTICS_OFF = 1 << 14,
    PROGRESS_COSTUMES_SEEN = 1 << 8,     /**< the shop has explained the costumes */
    PROGRESS_UPGRADES_SEEN = 1 << 9,     /**< the shop has explained the upgrades */
    PROGRESS_GROUP_STARTED = 1 << 29,    /**< set while there is nothing to say about a new group of special stickers, probably */
    PROGRESS_GROUP_COMPLETED = 1 << 30,
    PROGRESS_USED_SHIELD = 1 << 25   /**< a filled shield was used once; the next ones cost more */
};

/** Bits of PlayerState::flags. */
enum PlayerFlag {
    FLAG_PLAYED_AN_HOUR = 1 << 2,
    FLAG_COLLECTED_10000_BUBBLES = 1 << 3,
    FLAG_COLLECTED_1000000_BUBBLES = 1 << 4,
    FLAG_TEN_COSTUMES = 1 << 5,         /**< probably: ten costumes bought */
    FLAG_STICKER_AWARD_SHOWN = 1 << 6,  /**< the sticker book has shown the prize of a set */
    FLAG_RAN_100000 = 1 << 7,
    FLAG_POPPED_1000_ENEMIES = 1 << 8,  /**< probably */
    FLAG_POPPED_WITH_SHIELD = 1 << 9,   /**< probably: an enemy with the shield on */
    FLAG_UPGRADE_COMPLETE = 1 << 10,    /**< an upgrade is at its highest level */
    FLAG_USED_10_HEARTS = 1 << 11,
    FLAG_ESCAPED_25_TIMES = 1 << 12     /**< from the Negativitron */
};

/** Statistics that missions count. Most are kept twice: for the whole save game and for the current run. */
enum PlayerStat {
    STAT_SCORE = 24,
    STAT_BUBBLES_COLLECTED = 25,
    STAT_BUBBLES_SPENT = 26,
    STAT_BUBBLES_BY_MAGNET = 27,
    STAT_HEARTS_USED = 40,       /**< probably */
    STAT_STICKERS = 50,
    STAT_DISTANCE = 57,          /**< a float */
    STAT_JAMMER_OFFERS = 96,     /**< how often the missile jammer was offered as a boost, probably */
    STAT_MONEY_SPENT = 97,       /**< a float */
    STAT_DAILY_PLAY_DAY = 99,
    STAT_DAILY_PLAY_START = 100,
    STAT_COUNT = 102,
    STAT_BEAT_BEST_SCORE = -3,
    STAT_WHOLE_COSTUME = -2,     /**< the costume worn, or -1 for a mix */
    STAT_COSTUME_PARTS = -6,     /**< parts owned, without the default costume */
    STAT_COSTUMES = -7,          /**< whole costumes owned */
    STAT_ALL_STICKERS = -8,
    STAT_ALL_STICKER_SETS = -9,
    STAT_SPECIAL_STICKERS = -12,
    STAT_SPECIAL_STICKER_SETS = -13,
    STATE_STAT_COUNT = 13        /**< numbered -1, -2, ...: these describe the moment, for example the costume worn */
};

/** Everything that is remembered about the player. The first SAVED_SIZE bytes are the save game. */
struct PlayerState {
    enum { VERSION = 45, SAVED_SIZE = 0xed4 };

    u32 version;                 /* 0x0 */
    u32 purchases;               /* 0x4, PurchaseFlag bits */
    u8 season;                   /* 0x8: 0 none, 1 Christmas (it snows), 2 Valentine */
    UNKNOWN(0x9, 0xc);
    Resource::HashPlayerID owner;  /* 0xc: whose save game this is; survives starting a new game */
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
    UNKNOWN(0x44, 0x50);
    u8 quality;                  /* 0x50: set on the options page. 0 is the best, 1 has no dark edge, 2 also no shadows */
    u8 wolfTokens;               /* 0x51: for the wolf costume, found in lucky chests */
    UNKNOWN(0x52, 0x54);
    u32 whatsNewVersion;         /* 0x54: the last "what's new" that was shown; the highest four bits are something else */
    u32 themesReached;           /* 0x58: how often a run came to another theme */
    int stats[99];               /* 0x5c, PlayerStat; negative ones are not counted */
    int dailyPlayDay;            /* 0x1e8 */
    int dailyPlayStart;          /* 0x1ec, in seconds since 1970 */
    int stat101;                 /* 0x1f0 */
    int stateStats[STATE_STAT_COUNT];  /* 0x1f4 */
    StatValue bestStats[STAT_COUNT];   /* 0x228: the most in a single run */
    UNKNOWN(0x3c0, 0x3f4);
    int chests[2];               /* 0x3f4: lucky chests waiting to be opened; real length unknown */
    UNKNOWN(0x3fc, 0x434);
    u32 hearts;                  /* 0x434: Save-Me Hearts */
    int skipCount;               /* 0x438: missions skipped for bubbles, probably */
    int nessieTokens;            /* 0x43c: for the owl costume, probably; found in lucky chests */
    u8 costumeWorn[3];          /* 0x440 */
    UNKNOWN(0x443, 0x444);
    u8 costumeOwned[COSTUME_COUNT];      /* 0x444: a bit for each part */
    UNKNOWN(0x451, 0x484);
    bool costumeBragged[COSTUME_COUNT];  /* 0x484: shared on Facebook */
    UNKNOWN(0x491, 0x4c4);
    u32 stickers[8];             /* 0x4c4: a bit for each; 64 are used, in sets of four */
    u32 stickersSeen[8];         /* 0x4e4: the sticker book has shown them as new */
    u32 setsAwarded[2];          /* 0x504: a bit for each set whose prize was taken */
    u32 specialStickers[8];      /* 0x50c: 16 of them, in sets of four */
    u32 specialStickersSeen[8];  /* 0x52c */
    u32 specialSetsSeen[2];      /* 0x54c: the sticker book has scrolled to the finished set */
    bool newSticker;             /* 0x554, probably: the sticker book shows that there is something new */
    bool freebieCollected;       /* 0x555, probably */
    bool analyticsOn;            /* 0x556 */
    UNKNOWN(0x557, 0x578);
    MissionState missions;       /* 0x578 */
    int playerLevel;             /* 0x5b4 */
    int levelStars;              /* 0x5b8: stars earned on this level, 0 to 5 */
    u8 missionsDone;             /* 0x5bc: a bit for each of the three missions, as the menu last saw them */
    UNKNOWN(0x5bd, 0x5c0);
    char vouchers[64][0x20];     /* 0x5c0: codes for the PlayStation Store, XXXX-XXXX-XXXX; real number unknown */
    u8 upgradeLevel[7];          /* 0xdc0: by CostumePickup, then the shield, the jump and the dash; real length unknown */
    UNKNOWN(0xdc7, 0xe10);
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
    bool HasSpecialSticker(int sticker) const {
        int word = sticker >> 5;
        return (specialStickers[word] & (1 << (sticker - (word << 5)))) != 0;
    }
    /** Four stickers make a set. */
    bool HasStickerSet(int set) const {
        int word = set >> 3;
        return ((stickers[word] >> ((set - (word << 3)) * 4)) & 0xf) == 0xf;
    }
    /** Whether there is a whole set whose prize was not taken from the sticker book yet. The bits for that follow the stickers. */
    bool HasStickerSetToTake() const {
        for (u32 set = 0; set < 16; set++) {
            u32 count = 0;
            for (u32 i = 0; i < 4; i++) {
                if (!HasSticker(set * 4 + i))
                    break;
                count++;
            }
            if (count == 4 && !(stickers[16 + (set >> 5)] & (1 << (set - ((set >> 5) << 5)))))
                return true;
        }
        return false;
    }
    bool HasAnySpecialStickerSet() const {
        for (u32 set = 0; set <= 3; set++) {
            u32 count = 0;
            for (u32 i = 0; i < 4; i++) {
                if (!HasSpecialSticker(set * 4 + i))
                    break;
                count++;
            }
            if (count == 4)
                return true;
        }
        return false;
    }
    u32 GetSpecialStickerSet(int set) const {
        int word = set >> 3;
        return (specialStickers[word] >> ((set - (word << 3)) * 4)) & 0xf;
    }
    bool HasSpecialStickerSet(int set) const { return GetSpecialStickerSet(set) == 0xf; }
    bool IsSetAwarded(u32 set) const {
        u32 word = set >> 5;
        return (setsAwarded[word] & (1 << (set - (word << 5)))) != 0;
    }
    void SetSetAwarded(u32 set) {
        u32 word = set >> 5;
        setsAwarded[word] |= 1 << (set - (word << 5));
        dirty = true;
    }
    bool IsSpecialSetSeen(u32 set) const {
        u32 word = set >> 5;
        return (specialSetsSeen[word] & (1 << (set - (word << 5)))) != 0;
    }
    void SetSpecialSetSeen(u32 set) {
        u32 word = set >> 5;
        specialSetsSeen[word] |= 1 << (set - (word << 5));
        dirty = true;
    }
    bool IsStickerSeen(int sticker) const {
        int word = sticker >> 5;
        return (stickersSeen[word] & (1 << (sticker - (word << 5)))) != 0;
    }
    void SetStickerSeen(int sticker) {
        int word = sticker >> 5;
        stickersSeen[word] |= 1 << (sticker - (word << 5));
        dirty = true;
    }
    bool IsSpecialStickerSeen(int sticker) const {
        int word = sticker >> 5;
        return (specialStickersSeen[word] & (1 << (sticker - (word << 5)))) != 0;
    }
    void SetSpecialStickerSeen(int sticker) {
        int word = sticker >> 5;
        specialStickersSeen[word] |= 1 << (sticker - (word << 5));
        dirty = true;
    }
    void ClearProgress(u32 flag) {
        if (progress & flag) {
            progress -= flag;
            dirty = true;
        }
    }

    int& RunStat(int stat) { return stat >= 0 ? runStats[stat] : runStateStats[~stat]; }
    int& TotalStat(int stat) { return stat >= 0 ? stats[stat] : stateStats[~stat]; }
    float& RunStatFloat(int stat) { return (float&)RunStat(stat); }
    float& TotalStatFloat(int stat) { return (float&)TotalStat(stat); }

    /** Counts something for the run, for the save game and for the missions. Statistics below 0 are switched off. */
    void AddStat(int stat, int amount) {
        if (RunStat(stat) >= 0)
            RunStat(stat) += amount;
        if (TotalStat(stat) >= 0) {
            TotalStat(stat) += amount;
            dirty = true;
        }
        AddMissionStat(stat, amount);
    }
    void AddStat(int stat, u32 amount) {
        if (RunStat(stat) >= 0)
            RunStat(stat) += amount;
        if (TotalStat(stat) >= 0) {
            TotalStat(stat) += amount;
            dirty = true;
        }
        AddMissionStat(stat, amount);
    }
    void AddStat(int stat, float amount) {
        if (RunStatFloat(stat) >= 0.0f)
            RunStatFloat(stat) += amount;
        if (TotalStatFloat(stat) >= 0.0f) {
            TotalStatFloat(stat) += amount;
            dirty = true;
        }
        AddMissionStat(stat, amount);
    }
    void SetStat(int stat, int value) {
        RunStat(stat) = value;
        TotalStat(stat) = value;
        dirty = true;
        SetMissionStat(stat, value);
    }
    void SetStat(int stat, float value) {
        RunStatFloat(stat) = value;
        TotalStatFloat(stat) = value;
        dirty = true;
        SetMissionStat(stat, value);
    }

    void ResetRunStats() { memset(runStats, 0, sizeof(runStats) + sizeof(runStateStats)); }

    /** The costume that all three parts worn belong to, or -1. */
    int GetWholeCostume() const {
        if (costumeWorn[0] == costumeWorn[1] && costumeWorn[0] == costumeWorn[2])
            return costumeWorn[0];
        return -1;
    }

    /** Saves when a milestone for collecting is passed. */
    void CheckBubbleMilestones() {
        if (bubblesCollected >= 1000000 && !(flags & FLAG_COLLECTED_1000000_BUBBLES)) {
            flags |= FLAG_COLLECTED_1000000_BUBBLES;
            dirty = true;
            SaveState();
        }
        if (bubblesCollected >= 10000 && !(flags & FLAG_COLLECTED_10000_BUBBLES)) {
            flags |= FLAG_COLLECTED_10000_BUBBLES;
            dirty = true;
            SaveState();
        }
    }

    /** Bubbles that were bought: they count as collected, but not for the missions. */
    void AwardBubbles(u32 amount) {
        bubbles += amount;
        bubblesCollected += amount;
        if (stats[STAT_BUBBLES_COLLECTED] >= 0)
            stats[STAT_BUBBLES_COLLECTED] += amount;
        CheckBubbleMilestones();
    }
    void AwardHearts(u32 amount) {
        hearts += amount;
        dirty = true;
    }
    void AwardChests(int kind, int amount) {
        chests[kind] += amount;
        dirty = true;
    }

    bool OwnsDoubleBubble() const { return (progress & PROGRESS_DOUBLE_BUBBLE) != 0; }
    void SpendBubbles(u32 amount) {
        if (amount > bubbles)
            amount = bubbles;
        bubbles -= amount;
        bubblesSpent += amount;
        AddStat(STAT_BUBBLES_SPENT, amount);
        dirty = true;
    }

    /** Puts a mission into one of the three places and clears its progress. */
    void SetMission(int slot, u32 id) {
        missions.slots[slot].id = id;
        MissionInfo* mission = _GetMission(id, 0);
        for (int part = 0; part < mission->partCount; part++) {
            missions.slots[slot].done[part] = false;
            missions.slots[slot].progress[part].i = 0;
            dirty = true;
        }
    }
    bool IsMissionDone(int slot) {
        MissionInfo* mission = _GetMission(missions.slots[slot].id, 0);
        for (int part = 0; part < mission->partCount; part++)
            if (!missions.slots[slot].done[part])
                return false;
        return true;
    }

    /** Counts the bought costume parts and whole costumes; the one from the start does not count. */
    void CheckCostumeCounts() {
        int costumes = 0, parts = 0;
        for (int i = 1; i < COSTUME_COUNT; i++) {
            for (int part = 0; part < 3; part++)
                if (costumeOwned[i] & (1 << part))
                    parts++;
            if ((costumeOwned[i] & 7) == 7)
                costumes++;
        }
        SetStat(-6, parts);
        SetStat(-7, costumes);
    }

    void SetDeviceId(const char* id) {
        memset(deviceId, 0, sizeof(deviceId));
        memcpy(deviceId, id, strlen(id) + 1);
        dirty = true;
    }
    void CollectSticker(int sticker) {
        int word = sticker >> 5;
        stickers[word] |= 1 << (sticker - (word << 5));
        newSticker = true;
        dirty = true;
        AddStat(STAT_STICKERS, 1);
        CheckStickerCounts();
    }

    void CollectSpecialSticker(int sticker) {
        int word = sticker >> 5;
        specialStickers[word] |= 1 << (sticker - (word << 5));
        newSticker = true;
        dirty = true;
        AddStat(STAT_STICKERS, 1);
        CheckStickerCounts();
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

    PlayerState() {
        for (int i = 0; i < 4; i++)
            owner.words[i] = 0;
        Reset();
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
