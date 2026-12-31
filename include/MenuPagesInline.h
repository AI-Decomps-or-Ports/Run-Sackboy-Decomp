#pragma once
/* Small functions of the pages that Game contains. They look into Game, so they come after it. AppMainInline.h includes this. */
namespace Menu {

EMIT inline void UpdateMissionOfGame() {
    if (AppMain::g_pCurrentScreen)
        AppMain::g_pGame->UpdateMission(false);
}
EMIT inline void AddToolTipToGame(const char* text, int stars) { AppMain::g_pGame->AddToolTip(text, stars, (AudioFX::ID)0x2d); }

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
