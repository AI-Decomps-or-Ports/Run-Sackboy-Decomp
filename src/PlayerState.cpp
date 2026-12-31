#include "PlayerState.h"

namespace VeryRandom { u32 Get(); }
namespace Resource { const char* GetUniqueDeviceID(); }

/** Whether the second part of a mission is met, which is only a condition for counting the first. */
static inline bool IsConditionMet(const MissionInfo* mission, const MissionSlot& slot) {
    int value;
    if (GetPlayerStatDataType((PlayerStatType)mission->stats[1]))
        value = (int)slot.progress[1].f;
    else
        value = slot.progress[1].i;
    bool met = false;
    switch (mission->compare[1]) {
        case COMPARE_EQUAL:
            if (mission->targets[1] == value)
                met = true;
            break;
        case COMPARE_NOT_EQUAL:
            if (mission->targets[1] != value)
                met = true;
            break;
        case COMPARE_GREATER:
            if (mission->targets[1] < value)
                met = true;
            break;
        case COMPARE_LESS:
            if (mission->targets[1] > value)
                met = true;
            break;
        case COMPARE_LESS_EQUAL:
            if (mission->targets[1] >= value)
                met = true;
            break;
        case COMPARE_GREATER_EQUAL:
            if (mission->targets[1] <= value)
                met = true;
            break;
    }
    return met;
}

/** Adds bubbles to every counter that tracks them and saves when a collecting milestone is passed. */
void PlayerState::AddBubbles(u32 amount) {
    bubbles += amount;
    bubblesCollected += amount;
    bubblesCounter28 += amount;
    AddStat(STAT_BUBBLES_COLLECTED, amount);
    CheckBubbleMilestones();
}

void PlayerState::AddMissionStat(int stat, float amount) {
    for (int i = 0; i < 3; i++) {
        MissionInfo* mission = _GetMission(missions.slots[i].id, 0);
        for (int part = 0; part < mission->partCount; part++) {
            if (mission->stats[part] == stat && missions.slots[i].progress[part].f >= 0.0f) {
                if (mission->conditional != 1 || IsConditionMet(mission, missions.slots[i])) {
                    missions.slots[i].progress[part].f += amount;
                    dirty = true;
                }
            }
        }
    }
}

/** ORIGINAL BEHAVIOR: compares the progress as a float although it is a whole number. */
void PlayerState::AddMissionStat(int stat, int amount) {
    for (int i = 0; i < 3; i++) {
        MissionInfo* mission = _GetMission(missions.slots[i].id, 0);
        for (int part = 0; part < mission->partCount; part++) {
            if (mission->stats[part] == stat && missions.slots[i].progress[part].i >= 0.0f) {
                if (mission->conditional != 1 || IsConditionMet(mission, missions.slots[i])) {
                    missions.slots[i].progress[part].i += amount;
                    dirty = true;
                }
            }
        }
    }
}

void PlayerState::AddMissionStat(int stat, u32 amount) {
    for (int i = 0; i < 3; i++) {
        MissionInfo* mission = _GetMission(missions.slots[i].id, 0);
        for (int part = 0; part < mission->partCount; part++) {
            if (mission->stats[part] == stat && missions.slots[i].progress[part].i >= 0.0f) {
                if (mission->conditional != 1 || IsConditionMet(mission, missions.slots[i])) {
                    missions.slots[i].progress[part].i += amount;
                    dirty = true;
                }
            }
        }
    }
}

void PlayerState::SetMissionStat(int stat, int value) {
    for (int i = 0; i < 3; i++) {
        MissionInfo* mission = _GetMission(missions.slots[i].id, 0);
        for (int part = 0; part < mission->partCount; part++) {
            if (mission->stats[part] == stat) {
                missions.slots[i].progress[part].i = value;
                dirty = true;
            }
        }
    }
}

void PlayerState::SetMissionStat(int stat, float value) {
    for (int i = 0; i < 3; i++) {
        MissionInfo* mission = _GetMission(missions.slots[i].id, 0);
        for (int part = 0; part < mission->partCount; part++) {
            if (mission->stats[part] == stat) {
                missions.slots[i].progress[part].f = value;
                dirty = true;
            }
        }
    }
}

/** Replaces every finished mission by the next one. */
void PlayerState::AdvanceCompletedMissions() {
    u32 last = missions.slots[0].id;
    if (missions.slots[1].id > last)
        last = missions.slots[1].id;
    if (missions.slots[2].id > last)
        last = missions.slots[2].id;
    u32 next = last + 1;
    bool changed = false;
    for (int i = 0; i < 3; i++) {
        if (IsMissionDone(i)) {
            SetMission(i, next++);
            dirty = true;
            changed = true;
        }
    }
    if (changed)
        SaveState();
}

/** Counts the stickers and the complete sets, for the missions. */
void PlayerState::CheckStickerCounts() {
    int specials = 0;
    for (int i = 0; i < 16; i++)
        if (HasSpecialSticker(i))
            specials++;
    int specialSets = 0;
    for (int i = 0; i < 4; i++)
        if (HasSpecialStickerSet(i))
            specialSets++;
    SetStat(STAT_SPECIAL_STICKERS, specials);
    SetStat(STAT_SPECIAL_STICKER_SETS, specialSets);
    int count = 0;
    for (int i = 0; i < 80; i++)
        if (HasSticker(i))
            count++;
    int sets = 0;
    for (int i = 0; i < 20; i++)
        if (HasStickerSet(i))
            sets++;
    SetStat(STAT_ALL_STICKERS, count + specials);
    SetStat(STAT_ALL_STICKER_SETS, sets + specialSets);
}

/** Gives stickers that the player doesn't have yet, at random.
 *  ORIGINAL BEHAVIOR: the count goes up before it is compared, so the first missing sticker is twice as likely. */
void PlayerState::AddStickers(int count) {
    for (int n = 0; n < count; n++) {
        int missing = 0;
        for (int i = 0; i < 64; i++)
            if (!HasSticker(i))
                missing++;
        if (missing <= 0)
            return;
        int pick = VeryRandom::Get() % missing;
        int seen = 0;
        for (u32 i = 0; i < 64; i++) {
            if (!HasSticker(i)) {
                seen++;
                if (seen >= pick) {
                    CollectSticker(i);
                    break;
                }
            }
        }
    }
}

/** A new save game. */
void PlayerState::Reset() {
    memset(this, 0, sizeof(PlayerState));
    randomId = VeryRandom::Get();
    version = VERSION;
    bubbles = 0;
    unknown38 = -1;
    for (int i = 0; i < 3; i++)
        SetMission(i, i);
    hearts = 0;
    multiplier = 1;
    unknown30 = 1;
    SetDeviceId(Resource::GetUniqueDeviceID());
}
