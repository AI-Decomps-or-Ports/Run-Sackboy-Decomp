#include "PlayerState.h"

/** Adds bubbles to every counter that tracks them and saves when a collecting milestone is passed. */
void PlayerState::AddBubbles(u32 amount) {
    bubbles += amount;
    bubblesCollected += amount;
    bubblesCounter28 += amount;
    if (counterF38 >= 0)
        counterF38 += amount;
    if (counterC0 >= 0) {
        counterC0 += amount;
        dirty = true;
    }
    AddMissionStat(25, amount);
    if (bubblesCollected >= 1000000) {
        if (!(flags & FLAG_COLLECTED_1000000_BUBBLES)) {
            flags |= FLAG_COLLECTED_1000000_BUBBLES;
            dirty = true;
            SaveState();
        }
    }
    if (bubblesCollected >= 10000) {
        if (!(flags & FLAG_COLLECTED_10000_BUBBLES)) {
            flags |= FLAG_COLLECTED_10000_BUBBLES;
            dirty = true;
            SaveState();
        }
    }
}
