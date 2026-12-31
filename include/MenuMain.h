#pragma once
#include "MenuParts.h"

/** What the camera of the main menu looks at. */
enum FESceneFocus { SCENE_FOCUS_MAIN };
void FrontendSetSceneFocus(FESceneFocus focus);

namespace Menu {

#ifdef MENU_REAL_SHOPPIT
/* MenuShoppit.h needs the front end, which contains this page, and defines the real shop after it. */
class ShoppitStorage { public: ShoppitStorage(); char unknown_0[0x3548]; };
#else
/** The shop. Its real layout is not known here. */
struct Shoppit : Page {
    UNKNOWN(0x44, 0x3548);

    Shoppit();
    virtual void OnBeginEnter();
    virtual int OnUpdate(float deltaTime);
    virtual void OnRelease(Widget* widget);
};
typedef Shoppit ShoppitStorage;
#endif

/** The main menu inside the pod. */
struct Main : Page {
    ShoppitStorage shoppit;      /* 0x44 */
    Widget* resetButton;         /* 0x358c: starts a new save game; hidden in the released game, probably */
    Widget* playButton;          /* 0x3590 */
    UNKNOWN(0x3594, 0x3598);
    Widget* shopButton;          /* 0x3598 */
    UNKNOWN(0x359c, 0x35a0);
    StashWidgets stash;          /* 0x35a0 */
    bool locked;                 /* 0x35f0, probably */

    Main();
    virtual void OnBeginEnter();
    virtual int OnUpdate(float deltaTime);
    virtual void OnRelease(Widget* widget);
};

inline Main::Main() {
    float centreX = AppMain::GetLogicalWidth() * 0.5f;
    float right = AppMain::GetLogicalWidth();
    float bottom = AppMain::GetLogicalHeight();
    stash.Init(this, 10.0f, 0, TRANSITION_FROM_TOP);

    Widget* w = AddButton((Hud::Image)0x77, FVec2(centreX - 75.0f, 50.0f), "Reset", TRANSITION_FROM_TOP, IMAGE_NONE);
    w->colour = COLOUR_BLUE;
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetAnchor(1 << 2);
    w->sound = 2;
    resetButton = w;
    w = AddButton((Hud::Image)0x77, FVec2(right - 110.0f, bottom - 330.0f), 0xa5, TRANSITION_FROM_RIGHT, IMAGE_NONE);
    w->colour = COLOUR_BLUE;
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetAnchor(ANCHOR_RIGHT);
    w->sound = 1;
    w->SetFlag(0x80000);
    shopButton = w;
    w = AddButton((Hud::Image)0x77, FVec2(right - 110.0f, bottom - 110.0f), 9, TRANSITION_FROM_RIGHT, IMAGE_NONE);
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetAnchor(ANCHOR_RIGHT | ANCHOR_BOTTOM);
    w->sound = 1;
    playButton = w;
    locked = false;
    strcpy(name, "home");
}

}
