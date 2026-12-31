#pragma once
#include "AppMain.h"
#include "Resource.h"

/** The original compiled the menu pages together with AppMain.cpp, so small AppMain functions are inlined in them. These
    are the same functions, for the page files. */

class Screen;

void AudioResumeMusic();

namespace Resource {
int GetScreenWidth();
int GetScreenHeight();
int GetLocale();
}

namespace AudioFX { void Play(ID sound, float volume, float pitch, bool loop, bool unknown); }

namespace AppMain {
extern bool g_bInitialised, g_bLoaded, g_bHaveEntered, g_bScreenChangeRequested;
extern Screen *g_pCurrentScreen, *g_pPendingScreen;

void StartTransition();

inline float GetLogicalWidth() { return g_resolutionScalar * Resource::GetScreenWidth(); }
inline float GetLogicalHeight() { return g_resolutionScalar * Resource::GetScreenHeight(); }

inline bool IsGameScreen() { return g_pCurrentScreen && g_pCurrentScreen == (Screen*)g_pGame; }
inline bool GetPaused() { return IsGameScreen() && g_pGame->paused; }

inline void SetPaused(bool paused) {
    if (g_bInitialised && g_bLoaded && g_bHaveEntered && g_pCurrentScreen) {
        if (g_pCurrentScreen == (Screen*)g_pGame)
            g_pGame->SetPaused(paused, true);
    }
}

inline void ResumeAudio() {
    if (!GetPaused()) {
        AudioManager::g_audioManager.Resume();
        AudioResumeMusic();
    }
}
inline void StopAudio() { AudioManager::g_audioManager.Stop(); }


/** Ends the run; the credits are left by starting the game screen again. */
inline void EndRun() {
    if (g_pGame->creditsActive) {
        g_pGame->creditsActive = false;
        StartTransition();
        g_pPendingScreen = (Screen*)g_pGame;
        g_bScreenChangeRequested = true;
    } else if (IsGameScreen()) {
        g_pGame->EndRun();
    }
}
}
