#pragma once
#include "AppMainInline.h"
#include "MenuDisplayOffer.h"
#include "MenuParts.h"

namespace Menu {

/** Comes up while the store handles a purchase with real money and hands out what was bought. */
struct Purchase : Page {
    StashWidgets stash;          /* 0x44 */
    Widget* okButton;            /* 0x94 */
    Widget* messageText;         /* 0x98 */
    Widget* spinnerImage;        /* 0x9c: also shows the picture of what is bought */
    Widget* messageBackImage;    /* 0xa0 */
    Widget* buttonBackImage;     /* 0xa4 */
    Widget* titleText;           /* 0xa8 */
    Widget* titleImages[2];      /* 0xac */
    Widget* titleText2;          /* 0xb4 */
    int bubbles;                 /* 0xb8: bubbles in the pack; -1 for a power-up; counts down while they are handed out */
    int oldHearts;               /* 0xbc: hearts in the pack without the sale */
    int hearts;                  /* 0xc0: hearts in the pack */
    bool succeeded;              /* 0xc4 */
    bool finished;               /* 0xc5: failed or cancelled */
    bool cancelled;              /* 0xc6 */
    int specialImage;            /* 0xc8, probably; 0xffff on pages with their own background, -1 for none */
    int special;                 /* 0xcc: the boost that is bought, -1 for none */
    float spinnerAngle;          /* 0xd0 */
    char message[0x40];          /* 0xd4 */
    int messageStringId;         /* 0x114 */
    int dotsTicks;               /* 0x118: for the moving dots behind the message */
    float centreX;               /* 0x11c */
    const char* productId;       /* 0x120 */
    DisplayOffer<3u> offer;      /* 0x124 */

    Purchase();
    virtual void OnBeginEnter();
    virtual void OnFinishExit();
    virtual int OnUpdate(float deltaTime);
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer);
    virtual void OnRelease(Widget* widget);
    void SetBubbleHeartsStrImg(int stringId, int stringId2, Hud::Image image, Hud::Image image2);
};

inline Purchase::Purchase() {
    float centreY = AppMain::GetLogicalHeight() * 0.5f;
    float x = AppMain::GetLogicalWidth() - 216.0f;
    messageStringId = 0x1c9;
    stash.Init(this, 10.0f, 0, TRANSITION_FROM_TOP);

    Widget* w = AddBox(FVec2(0, 0), FVec2(217.0f, 70.0f), "", TRANSITION_FADE);
    w->SetText(6);
    w->SetBorder((Hud::Image)0x165);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->SetAnchor(ANCHOR_RIGHT);
    w->align = ALIGN_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->textPlacement = TEXT_CENTRE;
    w->SetFlag(WIDGET_BACK_BUTTON);
    w->SetFont(0xc);
    okButton = w;
    okButton->sound = 1;

    w = AddText(FVec2(0, 0), 1.0f, messageStringId, TRANSITION_FADE);
    w->SetFont(1);
    messageText = w;
    messageText->textPlacement = TEXT_CENTRE;
    messageBackImage = AddImage((Hud::Image)0x71, FVec2(x, centreY + 60.0f), -1, TRANSITION_FADE);
    buttonBackImage = AddImage((Hud::Image)0x71, FVec2(x, centreY + 60.0f), -1, TRANSITION_FADE);

    w = AddText(FVec2(0, 0), 1.0f, -1, TRANSITION_FADE);
    w->SetFont(0x10);
    w->align = ALIGN_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->textPlacement = TEXT_CENTRE;
    w->SetVisible(false);
    titleText = w;
    w = AddImage((Hud::Image)0x71, FVec2(0, 0), -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE_Y;
    w->SetVisible(false);
    titleImages[0] = w;
    w = AddImage((Hud::Image)0x71, FVec2(0, 0), -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE_Y;
    w->SetVisible(false);
    titleImages[1] = w;
    w = AddText(FVec2(0, 0), 1.0f, -1, TRANSITION_FADE);
    w->SetFont(0x10);
    w->align = ALIGN_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->textPlacement = TEXT_CENTRE;
    w->SetVisible(false);
    titleText2 = w;
    w = AddImage((Hud::Image)0xa3, FVec2(x, centreY + 60.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    spinnerImage = w;
    messageText->SetVisible(false);

    bubbles = 0;
    oldHearts = 0;
    hearts = 0;
    succeeded = false;
    finished = false;
    cancelled = false;
    specialImage = -1;
    special = -1;
    offer.Init(this, FVec2(x, centreY));
    offer.MoveToTop(this);
    strcpy(name, "purchase");
}

}
