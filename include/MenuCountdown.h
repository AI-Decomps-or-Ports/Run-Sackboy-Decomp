#pragma once
#include "AppMainInline.h"
#include "MenuParts.h"

namespace Menu {

/** Counts 3, 2, 1 before the game goes on after a pause. */
struct Countdown : Page {
    int count;                   /* 0x44 */
    float timeLeft;              /* 0x48, for this number; each takes 0.7 seconds */
    bool justEntered;            /* 0x4c */
    Widget* numberText;          /* 0x50 */
    Widget* pie;                 /* 0x54 */
    Widget* pieBack;             /* 0x58 */
    char number[8];              /* 0x5c */

    Countdown();
    virtual void OnBeginEnter();
    virtual int OnUpdate(float deltaTime);
    virtual void OnRelease(Widget* widget);
};

inline Countdown::Countdown() {
    const float SIZE = 150.0f;
    float centreX = AppMain::GetLogicalWidth() * 0.5f;
    float centreY = AppMain::GetLogicalHeight() * 0.5f;
    justEntered = true;

    Widget* w = AddText(FVec2(centreX, centreY), 1.0f, -1, TRANSITION_FADE);
    w->SetFont(0xc);
    w->transition = TRANSITION_FROM_TOP | TRANSITION_WHOLE_SCREEN;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetRotation(-10.0f);
    numberText = w;

    w = AddImage((Hud::Image)0x29, FVec2(centreX, centreY), -1, TRANSITION_FADE);
    w->transition = TRANSITION_FROM_TOP | TRANSITION_WHOLE_SCREEN;
    w->colour = 0xfffda633;
    w->SetFlag(WIDGET_PIE_CHART);
    w->SetFlag(WIDGET_IMAGE, false);
    w->SetScale(1.05f);
    pie = w;

    w = AddImage((Hud::Image)0x29, FVec2(centreX, centreY), -1, TRANSITION_FADE);
    w->transition = TRANSITION_FROM_TOP | TRANSITION_WHOLE_SCREEN;
    w->colour = 0xff693d25;
    w->SetFlag(WIDGET_PIE_CHART);
    w->SetFlag(WIDGET_IMAGE, false);
    w->SetScale(1.1f);
    pieBack = w;
    pieBack->SetRotation(0);

    float left = centreX - SIZE * 0.5f;
    float top = centreY - SIZE * 0.5f;
    w = AddImage((Hud::Image)0x13, FVec2(left + SIZE * 0.5f, top + SIZE * 0.5f), -1, TRANSITION_FROM_TOP | TRANSITION_WHOLE_SCREEN);
    w->SetFlag(WIDGET_FIXED_SIZE);
    w->align = ALIGN_CENTRE;
    w->SetSize(FVec2(SIZE, SIZE));
    w->colour = 0x80ffffff;

    w = AddBox(FVec2(left, top), FVec2(SIZE, SIZE), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)4);
    w->transition = TRANSITION_FROM_TOP | TRANSITION_WHOLE_SCREEN;
    strcpy(name, "countdown");
}

}
