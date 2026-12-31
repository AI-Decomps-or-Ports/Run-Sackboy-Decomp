/* The two boosts that the player can buy in the first seconds of a run. In the original this is a part of AppMain.cpp. */
#include "Game.h"

#include <string.h>

#include "AppMain.h"
#include "Hud.h"

namespace VeryRandom { u32 Get(); }

/** Picks two boosts at random: the head start to Avalonia only on the left, the one to the Canyons only on the right, and never
 *  more prizes (4). */
void Game::StartSpecials::Init() {
    unknown7c = -90.0f;
    if (AppMain::g_playerState.purchases & PURCHASE_FREE_BOOSTS)
        AppMain::g_playerState.freebieCollected = true;
    unknown80 = AppMain::g_playerState.freebieCollected;
    unknown81 = true;
    pressedTime = 0.0f;
    pressedPosition = FVec2(-1000.0f, -1000.0f);
    pressedScale = 0.0f;
    timer = 0;
    slotState[0] = 0;
    slotState[1] = 0;
    for (;;) {
        bool same = slotState[0] == slotState[1];
        bool bothHeadStarts = (slotState[0] == 0 && slotState[1] == 1) | (slotState[0] == 1 && slotState[1] == 0);
        bool jammerTooEarly = !(AppMain::g_playerState.progress & 0x1000) && (slotState[0] == 5 || slotState[1] == 5);
        bool prizes = slotState[0] == 4 || slotState[1] == 4;
        bool shieldOwned = (AppMain::g_playerState.purchases & PURCHASE_AUTO_SHIELD) && (slotState[0] == 6 || slotState[1] == 6);
        bool headStartBlocked = (slotState[0] == 0 || slotState[1] == 1) &&
                              !(AppMain::g_playerState.purchases & PURCHASE_INITIAL_STICKER) &&
                              (AppMain::g_playerState.purchases & PURCHASE_MORE_GOODIES);
        bool wrong = slotState[1] == 0 || (headStartBlocked | (slotState[0] == 1));
        if (!(same || bothHeadStarts || jammerTooEarly || prizes || shieldOwned || wrong))
            break;
        slotState[0] = VeryRandom::Get() % 7;
        slotState[1] = VeryRandom::Get() % 7;
    }
    /* Offers the missile jammer in the first three runs in which that is allowed. */
    if ((AppMain::g_playerState.progress & 0x1000) && slotState[0] != 5 && slotState[1] != 5) {
        int offers = AppMain::g_playerState.stats[STAT_JAMMER_OFFERS];
        if (offers < 3) {
            AppMain::g_playerState.stats[STAT_JAMMER_OFFERS] = offers + 1;
            AppMain::g_playerState.dirty = true;
            slotState[VeryRandom::Get() & 1] = 5;
        }
    }
    for (int i = 0; i < 2; i++) {
        Slot& slot = slots[i];
        slot.image = 0x92;
        slot.textId = -1;
        slot.unknown1c = 0;
        strcpy(slot.text, "? ? ?");
        slot.scale = 0.3f;
        switch (slotState[i]) {
            case 0:
                slot.image = 0x93;
                slot.textId = 0xf1;
                slot.special = SPECIAL_HEAD_START;
                break;
            case 1:
                slot.image = 0x94;
                slot.textId = 0xf3;
                slot.special = SPECIAL_MEGA_HEAD_START;
                break;
            case 2:
                slot.image = 0x92;
                slot.textId = 0xef;
                slot.special = SPECIAL_MULTIPLIER;
                break;
            case 3:
                slot.image = 0x95;
                slot.textId = 0xf4;
                slot.special = SPECIAL_BLUE_BUBBLES;
                slot.scale = 0.4f;
                break;
            case 4:
                slot.image = 0x96;
                slot.textId = 0xf5;
                slot.special = SPECIAL_MORE_PRIZES;
                break;
            case 5:
                slot.image = 0x97;
                slot.textId = 0xf6;
                slot.special = SPECIAL_MISSILE_JAMMER;
                slot.scale = 0.4f;
                break;
            case 6:
                slot.image = 0x98;
                slot.textId = 0xf7;
                slot.special = SPECIAL_SHIELD;
                break;
        }
    }
}
