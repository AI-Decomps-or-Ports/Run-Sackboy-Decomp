#pragma once
#include "PlayerState.h"
#include "types.h"

/* The menu pages that Game, FrontEnd and StickerBook contain, by size only. Their real layout belongs to the Menu code. */
namespace Menu {
class Page;
#define MENU_PAGE(Name, size) class Name { public: Name(); char unknown_0[size]; }
#ifdef MENU_REAL_MAIN
/* MenuMain.h needs FrontEnd.h and defines the real page after it. */
MENU_PAGE(MainStorage, 0x35f4);
#else
MENU_PAGE(Main, 0x35f4);
typedef Main MainStorage;
#endif
MENU_PAGE(StickerBook, 0xeb0);
/* These stand for Menu::MissionOverlay, Pause, PauseCredits, IntroScreen, Continue and InGameTutorial, whose headers need
 * Game.h. The constructors are those of the pages. */
MENU_PAGE(PauseStorage, 0xf84);
MENU_PAGE(PauseCreditsStorage, 0xc0);
#undef MENU_PAGE
class MissionOverlayStorage {
public:
    MissionOverlayStorage();
    char unknown_0[0x44];
    char missions[0xb40];        /* 0x44, MissionWidgets */
    float timeLeft;              /* 0xb84 */
};
class IntroScreenStorage {
public:
    IntroScreenStorage();
    char unknown_0[0x21dc];
    bool runAgainMode;           /* 0x21dc */
    UNKNOWN(0x21dd, 0x3d84);
};
class ContinueStorage {
public:
    ContinueStorage();
    char unknown_0[0x2b7c];
    StatValue bestScore;         /* 0x2b7c: from the runs before this one */
    UNKNOWN(0x2b80, 0x2b81);
    bool unknown2b81;            /* 0x2b81: from Game::Enter to Game::EndRun */
    UNKNOWN(0x2b82, 0x3140);
};
class TutorialStorage {
public:
    TutorialStorage();
    char unknown_0[0x218];
    int state;                   /* 0x218, InGameTutorialState */
    int lastState;               /* 0x21c */
    UNKNOWN(0x220, 0x298);
};
}
