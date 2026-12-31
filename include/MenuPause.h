#pragma once
#include "MenuCountdown.h"
#include "MenuMissionWidgets.h"
#include "MenuPurchase.h"

namespace Menu {

/** The pause menu: go on, quit and the three missions. Boosts and skipped missions that cost too many bubbles bring up the
    store from here. */
struct Pause : Page {
    /** What still has to be asked or bought when the page comes back. */
    enum PurchaseStep { PURCHASE_NONE, PURCHASE_ASK, PURCHASE_ASKED, PURCHASE_BUYING };

    StashWidgets stash;          /* 0x44 */
    Widget* resumeButton;        /* 0x94 */
    Widget* resumeImage;         /* 0x98 */
    Widget* resumeText;          /* 0x9c */
    Widget* quitButton;          /* 0xa0 */
    Widget* quitImage;           /* 0xa4 */
    Widget* quitText;            /* 0xa8 */
    MissionWidgets missions;     /* 0xac */
    Countdown countdown;         /* 0xbec */
    Purchase purchase;           /* 0xc50 */
    ConfirmPurchase confirm;     /* 0xdac */
    int purchaseStep;            /* 0xf34, PurchaseStep */
    int purchaseNameId;          /* 0xf38: string */
    int purchaseCost;            /* 0xf3c, in bubbles */
    char purchaseName[0x40];     /* 0xf40 */
    bool layoutChanged;          /* 0xf80 */

    Pause();
    virtual void OnBeginEnter();
    virtual void OnFinishEnter();
    virtual int OnUpdate(float deltaTime);
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer);
    virtual void OnRelease(Widget* widget);
    virtual void InitAllDynamicText();
};

inline Pause::Pause() {
    float centreX = AppMain::GetLogicalWidth() * 0.5f;
    float centreY = AppMain::GetLogicalHeight() * 0.5f;
    float screenWidth = AppMain::GetLogicalWidth();
    float screenHeight = AppMain::GetLogicalHeight();
    float margin = centreY > 315.0f ? (centreY - 295.0f) * 0.5f : 10.0f;
    stash.Init(this, 10.0f, 0, TRANSITION_FROM_TOP);

    Widget* w = AddImage((Hud::Image)0xc9, FVec2(centreX, 60.0f), 0x9f, TRANSITION_FADE);
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetFont(7);

    float missionsY = screenHeight - 295.0f - margin;
    float floorY = missionsY - margin;
    float y = (floorY - 37.5f - 60.0f) * 0.5f + 97.5f;
    w = AddImage((Hud::Image)0x8f, FVec2(centreX - 100.0f, y + 5.0f), -1, TRANSITION_FROM_TOP);
    w->align = ALIGN_CENTRE;
    quitImage = w;
    w = AddText(quitImage->position + FVec2(0, 65.0f), 1.0f, 0xa4, TRANSITION_FROM_TOP);
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetFont(0x14);
    w->SetRotation(-10.0f);
    quitText = w;
    w = AddBox(quitImage->GetPosition(), FVec2(118.0f, 118.0f), "", TRANSITION_FROM_TOP);
    w->align = ALIGN_CENTRE;
    w->sound = 1;
    w->SetBorder((Hud::Image)0x77, 42.0f);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->colour = Colour(COLOUR_BLUE);
    quitButton = w;

    float x = centreX + 100.0f;
    y = quitImage->position.y;
    w = AddImage((Hud::Image)0x90, FVec2(x + 7.0f, y + 6.0f), -1, TRANSITION_FROM_TOP);
    w->align = ALIGN_CENTRE;
    resumeImage = w;
    w = AddText(FVec2(x, y) + FVec2(0, 65.0f), 1.0f, 0xa1, TRANSITION_FROM_TOP);
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetFont(0x14);
    w->SetRotation(-10.0f);
    resumeText = w;
    w = AddBox(resumeImage->GetPosition(), FVec2(118.0f, 118.0f), "", TRANSITION_FROM_TOP);
    w->align = ALIGN_CENTRE;
    w->sound = 1;
    w->SetBorder((Hud::Image)0x77, 42.0f);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->SetFlag(WIDGET_BACK_BUTTON);
    w->colour = Colour(COLOUR_BLUE);
    resumeButton = w;

    float tileWidth = Hud::GetImageWidth((Hud::Image)0x19);
    for (int i = 0; i * tileWidth < screenWidth; i++) {
        w = AddImage((Hud::Image)0x19, FVec2(i * tileWidth, floorY), -1, TRANSITION_FADE);
        w->align = 0;
        w->transition = TRANSITION_FROM_BOTTOM;
    }
    missions.Init(this, centreX - 320.0f, missionsY, true, TRANSITION_FROM_BOTTOM, 0);
    w = AddBox(FVec2(-50.0f, -50.0f), FVec2(screenWidth + 50.0f, screenHeight + 50.0f), 0, TRANSITION_FADE);
    w->colour = COLOUR_BLACK;
    purchaseStep = PURCHASE_NONE;
    strcpy(name, "pause");
}

/** Shows the missions for a few seconds, at the start of a run and when one of them is done. */
struct MissionOverlay : Page {
    MissionWidgets missions;     /* 0x44 */
    float timeLeft;              /* 0xb84 */

    MissionOverlay();
    virtual void OnBeginEnter();
    virtual int OnUpdate(float deltaTime);
    virtual void OnRelease(Widget* widget);
};

inline MissionOverlay::MissionOverlay() {
    float centreX = AppMain::GetLogicalWidth() * 0.5f;
    float centreY = AppMain::GetLogicalHeight() * 0.5f;
    missions.Init(this, centreX - 320.0f, centreY * 0.5f - 150.0f, false, TRANSITION_WHOLE_SCREEN | TRANSITION_FROM_TOP, 0);
    timeLeft = 0;
    strcpy(name, "");
}

}
