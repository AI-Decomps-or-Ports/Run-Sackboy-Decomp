#include "Mission.h"
#include "PlayerState.h"

/** Clears the progress of unfinished missions that have to be done in a single run. */
void MissionState::ResetInOneGame() {
    for (int i = 0; i < 3; i++) {
        MissionInfo* mission = _GetMission(slots[i].id, 0);
        if (!mission->inOneGame)
            continue;
        for (int part = 0; part < mission->partCount; part++) {
            if (!slots[i].done[part]) {
                for (int k = 0; k < 3; k++) {
                    slots[i].done[k] = false;
                    slots[i].progress[k].i = 0;
                }
                break;
            }
        }
    }
}
