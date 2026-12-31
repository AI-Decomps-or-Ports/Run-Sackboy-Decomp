#include <stdio.h>

#include "AppMain.h"
#include "Game.h"
#include "PlayerState.h"

void PrintNumber(int number, char* outText);
const char* GetLoc(int stringId, int locale);
namespace Resource { int GetLocale(); }

/** Checks the three missions, and shows a message for those that have just been done. */
void Game::UpdateMission(bool showMessage) {
    PlayerState* state = AppMain::GetPlayerState();
    for (int i = 0; i < 3; i++) {
        MissionSlot& slot = state->missions.slots[i];
        MissionInfo* mission = _GetMission(slot.id, 0);
        for (int part = mission->partCount - 1; part >= 0; part--) {
            int value;
            if (GetPlayerStatDataType((PlayerStatType)mission->stats[part]) == 0)
                value = slot.progress[part].i;
            else
                value = (int)slot.progress[part].f;
            if (mission->IsMet(part, value) || slot.done[part]) {
                if (!slot.done[part]) {
                    slot.done[part] = true;
                    if (showMessage == true && slot.IsDone(mission)) {
                        static char s_text[0x100];
                        char number0[16], number1[16], number2[16];
                        PrintNumber(mission->targets[0], number0);
                        PrintNumber(mission->targets[1], number1);
                        PrintNumber(mission->targets[2], number2);
                        sprintf(s_text, GetLoc(mission->text, Resource::GetLocale()), number0, number1, number2);
                        AddToolTip(s_text, mission->pictures, (AudioFX::ID)45);
                    }
                }
            }
        }
        /* Parts only stay done when all are done. */
        for (int part = 0; part < mission->partCount; part++)
            if (!slot.IsDone(mission))
                slot.done[part] = false;
    }
}
