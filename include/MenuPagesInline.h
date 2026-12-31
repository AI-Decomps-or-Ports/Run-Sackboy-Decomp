#pragma once
/* Small functions of the pages that Game contains. They look into Game, so they come after it. AppMainInline.h includes this. */
namespace Menu {

EMIT inline void MissionWidgets::SetMissionCompleteState(u32 newState) {
    state = newState;
    stateTime = 0;
    switch (state) {
        case STATE_LEAVE:
        case STATE_7:
            box.phase = PopAnim::SHRINK;
            PlaySound(0x52);
            break;
        case STATE_HIDDEN:
            background->SetVisible(false);
            titleText.widget->SetVisible(false);
            for (u32 i = 0; i < MISSIONS; i++)
                challenges[i].SetVisible(false, i);
            pie.widget->SetVisible(false);
            pieBack.widget->SetVisible(false);
            completeText.widget->SetVisible(false);
            percentText.widget->SetVisible(false);
            titleLine.widget->SetVisible(false);
            box.scale = 0;
            box.phase = PopAnim::DONE;
            break;
        case STATE_APPEAR: {
            background->SetHeight(136.0f);
            background->SetVisible(true);
            titleText.widget->SetVisible(true);
            challenges[0].SetVisible(true, 0);
            for (int i = 0; i < MISSIONS; i++)
                challenges[i].tick.widget->SetVisible(false);
            challenges[0].line.widget->SetVisible(false);
            MissionInfo* mission = _GetMission(missionId, 0);
            char number1[16], number2[16], number3[16];
            PrintNumber(mission->targets[0], number1);
            PrintNumber(mission->targets[1], number2);
            PrintNumber(mission->targets[2], number3);
            snprintf(challenges[0].string, sizeof challenges[0].string, GetLoc(mission->textId, Resource::GetLocale()), number1, number2, number3);
            challenges[0].text.widget->SetText(challenges[0].string);
            sprintf(challenges[0].progressString, "%d%%", 100);
            challenges[0].progress.widget->SetText(challenges[0].progressString);
            StartGrowing();
            titleLine.widget->SetVisible(true);
            pie.widget->SetVisible(false);
            pieBack.widget->SetVisible(false);
            percentText.widget->SetVisible(false);
            completeText.widget->SetVisible(false);
            u32 gone = mission->stars - missionStars;
            for (u32 j = 0; j < MAX_STARS; j++) {
                bool earned = mission->stars > j;
                challenges[0].stars[j].widget->SetVisible(earned & (gone < j + 1));
                challenges[0].starBacks[j].widget->SetVisible(earned);
            }
            PlaySound(0x51);
            break;
        }
        case STATE_PIE:
            pie.widget->SetRotation(1.0f);
            pie.widget->SetVisible(true);
            pieBack.widget->SetVisible(true);
            percentText.widget->SetVisible(true);
            completeText.widget->SetVisible(true);
            pie.scale = 0;
            pieBack.scale = 0;
            sprintf(percentString, "%d%%", 0);
            percentText.widget->SetText(percentString);
            PlaySound(0x53);
            break;
        case STATE_STARS:
            starPhase = 0;
            starProgress = 0;
            starTime = 0;
            break;
        case STATE_NEXT:
            starIndex = 0;
            box.phase = PopAnim::SHRINK;
            PlaySound(0x52);
            break;
        case STATE_NEW_MISSIONS: {
            AppMain::g_playerState.AdvanceCompletedMissions();
            AppMain::g_playerState.SetStat(-11, AppMain::g_playerState.TotalStat(-11));
            AppMain::g_playerState.CheckCostumeCounts();
            AppMain::g_playerState.CheckStickerCounts();
            if (AppMain::g_pCurrentScreen)
                AppMain::g_pGame->UpdateMission(false);
            OnBeginEnter(0);
            for (int i = 0; i < MISSIONS; i++) {
                MissionInfo* mission = _GetMission(AppMain::g_playerState.missions.slots[i].id, 0);
                if (AreAllPartsDone(mission, AppMain::g_playerState.missions.slots[i])) {
                    static char strMissionComplete[0x80];
                    char number1[16], number2[16], number3[16];
                    PrintNumber(mission->targets[0], number1);
                    PrintNumber(mission->targets[1], number2);
                    PrintNumber(mission->targets[2], number3);
                    snprintf(strMissionComplete, sizeof strMissionComplete, GetLoc(mission->textId, Resource::GetLocale()), number1, number2, number3);
                    AppMain::g_pGame->AddToolTip(strMissionComplete, mission->stars, (AudioFX::ID)0x2d);
                }
            }
            titleText.widget->SetVisible(true);
            titleLine.widget->SetVisible(true);
            for (int i = 0; i < MISSIONS; i++) {
                challenges[i].tick.widget->SetVisible(false);
                UpdateDoneStamp(i);
                challenges[i].doneStamp.ticks = i * 30;
            }
            StartGrowing();
            FVec2 centre(AppMain::GetLogicalWidth() * 0.5f, AppMain::GetLogicalHeight() * 0.5f - 30.0f);
            background->SetPosition(centre);
            PlaySound(0x51);
            break;
        }
    }
}

inline void MissionComplete::SetConfetti(bool active) {
    if (AppMain::g_pGame)
        AppMain::g_pGame->world->missionConfettiActive = active;
}

inline u32 Continue::GetHeartsNeeded() { return AppMain::g_pGame->continuesUsed + 1; }

inline void InGameTutorial::MarkDone() {
    AppMain::g_pGame->world->SetTutorialActive(false);
    if (!(AppMain::g_playerState.progress & PROGRESS_TUTORIAL_DONE)) {
        AppMain::g_playerState.progress |= PROGRESS_TUTORIAL_DONE | 1 << 15;
        AppMain::g_playerState.dirty = true;
        AppMain::g_playerState.SaveState();
    }
}

}
