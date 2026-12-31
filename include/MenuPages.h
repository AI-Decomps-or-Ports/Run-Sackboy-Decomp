#pragma once
#include "PlayerState.h"
#include "types.h"

/* The menu pages that Game, FrontEnd and StickerBook contain, by size only. Their real layout belongs to the Menu code. */
namespace Menu {
class Page;
struct Widget;
#define MENU_PAGE(Name, size) class Name { public: Name(); char unknown_0[size]; }
#ifdef MENU_REAL_MAIN
/* MenuMain.h needs FrontEnd.h and defines the real page after it. */
MENU_PAGE(MainStorage, 0x35f4);
#else
MENU_PAGE(Main, 0x35f4);
typedef Main MainStorage;
#endif
#ifdef MENU_REAL_STICKER_BOOK
/* The same for MenuStickerBook.h. */
MENU_PAGE(StickerBookStorage, 0xeb0);
#else
MENU_PAGE(StickerBook, 0xeb0);
#endif
/* These stand for Menu::MissionOverlay, Pause, PauseCredits, IntroScreen, Continue and InGameTutorial, whose headers need
 * Game.h. The constructors are those of the pages. */
MENU_PAGE(PauseCreditsStorage, 0xc0);
#undef MENU_PAGE
class MissionOverlayStorage {
public:
    MissionOverlayStorage();
    char unknown_0[0x1c];
    float transitionTime;        /* 0x1c */
    bool entering;               /* 0x20 */
    bool exiting;                /* 0x21 */
    UNKNOWN(0x22, 0x44);
    char missions[0xb40];        /* 0x44, MissionWidgets */
    float timeLeft;              /* 0xb84 */
};
/** Has the pages for buying something, with the pictures of what is bought. */
class PauseStorage {
public:
    PauseStorage();
    char unknown_0[0xcec];
    Widget* purchaseImage;       /* 0xcec: purchase.spinnerImage */
    UNKNOWN(0xcf0, 0xd08);
    int purchaseBubbles;         /* 0xd08: purchase.bubbles, oldHearts and hearts */
    int purchaseOldHearts;       /* 0xd0c */
    int purchaseHearts;          /* 0xd10 */
    UNKNOWN(0xd14, 0xd18);
    int purchaseSpecialImage;    /* 0xd18: purchase.specialImage and special */
    int purchaseSpecial;         /* 0xd1c */
    UNKNOWN(0xd20, 0xec4);
    Widget* previewImage;        /* 0xec4: confirm.previewImage */
    UNKNOWN(0xec8, 0xf34);
    int purchaseStep;            /* 0xf34, Pause::PurchaseStep */
    int purchaseNameId;          /* 0xf38 */
    int purchaseCost;            /* 0xf3c */
    UNKNOWN(0xf40, 0xf84);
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
