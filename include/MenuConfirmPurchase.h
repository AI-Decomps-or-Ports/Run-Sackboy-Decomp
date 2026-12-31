#pragma once
#include "AppMainInline.h"
#include "MenuDisplayOffer.h"
#include "MenuParts.h"

namespace AppMain {
void FormatKNumberString(int number, char* out);
const char* GetCantAffordNeedBubblesString(u32 missing, const char*& outProductId, int& outBubbles);
}

namespace Menu {

/** Asks "buy this?" before bubbles are spent, and shows a new costume part flying to Sackboy. */
struct ConfirmPurchase : Page {
    /** What is bought. Values that none of the pages name are left out. */
    enum Action { ACTION_COSTUME = 0, ACTION_UPGRADE = 4, ACTION_6 = 6, ACTION_HEARTS = 7 };
    /** Steps of the animation after buying a costume. */
    enum AnimState { ANIM_NONE, ANIM_SPIN, ANIM_FLY, ANIM_DONE };

    DisplayOffer<3u> offer;      /* 0x44 */
    AwardAnimHighlight highlight; /* 0x7c, not used */
    StashWidgets stash;          /* 0xac */
    Widget* image1;              /* 0xfc */
    Widget* image2;              /* 0x100 */
    Widget* descriptionText;     /* 0x104 */
    Widget* titleText;           /* 0x108 */
    Widget* yesButton;           /* 0x10c */
    Widget* noButton;            /* 0x110 */
    Widget* questionText;        /* 0x114 */
    Widget* previewImage;        /* 0x118 */
    Widget* multiplierText;      /* 0x11c */
    Widget* multiplierImage;     /* 0x120 */
    Widget* costBox;             /* 0x124 */
    Widget* costText;            /* 0x128 */
    Widget* costImage;           /* 0x12c */
    Widget* doneText;            /* 0x130 */
    FVec2 previewOffset;         /* 0x134 */
    int oldHearts, newHearts;    /* 0x13c */
    int kind;                    /* 0x144: 1 on the golden panel */
    int action;                  /* 0x148, Action */
    int upgrade;                 /* 0x14c: 0 glider, 1 magnet, 3 jetpack */
    int cost;                    /* 0x150 */
    bool confirmed;              /* 0x154 */
    bool refused;                /* 0x155 */
    int animState;               /* 0x158, AnimState */
    float animTime;              /* 0x15c */
    FVec2 animStart;             /* 0x160 */
    float centreX;               /* 0x168 */
    char costString[20];         /* 0x16c */
    bool costumeLoaded;          /* 0x180 */
    bool unknown181, unknown182, unknown183, unknown184;   /* 0x181 */

    ConfirmPurchase();
    virtual void OnBeginEnter();
    virtual void OnFinishExit();
    virtual int OnUpdate(float deltaTime);
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer);
    virtual void OnRelease(Widget* widget);
    /** Shows the price, in bubbles. */
    void SetCost(int bubbles) {
        cost = bubbles;
        AppMain::FormatKNumberString(bubbles, costString);
        costImage->SetVisible(true);
        costText->SetText(costString);
    }
    /** Shows a price that is a text, from the store. */
    void SetCostString(const char* price) {
        cost = 0;
        snprintf(costString, sizeof costString, "%d", 0);
        costImage->SetVisible(false);
        costText->SetText(costString);
        snprintf(costString, sizeof costString, "%s", price);
        costText->SetText(costString);
    }
    void InitCostumeAnim(bool hideButtons);
    void TriggerUpgradePurchase();
    void InitLayout();
    void PrepareOwlLayout(bool canAfford);
    void PrepareTokenLayout(bool canAfford);
};

inline ConfirmPurchase::ConfirmPurchase() {
    oldHearts = 0;
    newHearts = 0;
    float centreY = AppMain::GetLogicalHeight() * 0.5f;
    float x = AppMain::GetLogicalWidth() + -30.0f + -200.0f;
    stash.Init(this, 10.0f, 0, TRANSITION_FROM_TOP);
    centreX = x;

    Widget* w = AddText(FVec2(centreX, centreY - 190.0f), 1.0f, "Item", TRANSITION_FADE);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_CENTRE_X);
    titleText = w;
    image1 = AddImage((Hud::Image)0x71, FVec2(centreX, centreY - 150.0f), -1, TRANSITION_FADE);
    image2 = AddImage((Hud::Image)0x71, FVec2(centreX, centreY + 85.0f), -1, TRANSITION_FADE);

    w = AddButton((Hud::Image)0x36, FVec2(centreX - 100.0f, centreY + 165.0f), -1, TRANSITION_FADE, IMAGE_NONE);
    w->SetImage((Hud::Image)0x37, 1);
    w->sound = 1;
    yesButton = w;
    w = AddButton((Hud::Image)0x32, FVec2(centreX + 100.0f, centreY + 165.0f), -1, TRANSITION_FADE, IMAGE_NONE);
    w->SetImage((Hud::Image)0x33, 1);
    w->SetFlag(WIDGET_BACK_BUTTON);
    w->sound = 2;
    noButton = w;
    w = AddText(FVec2(centreX, centreY + 125.0f), 1.0f, 0x78, TRANSITION_FADE);
    w->SetFont(0);
    w->SetTextAlign(ALIGN_CENTRE);
    questionText = w;

    const u32 GROW = TRANSITION_FADE | TRANSITION_FROM_RIGHT | TRANSITION_GROW;
    previewImage = AddImage((Hud::Image)0xa3, FVec2(centreX, centreY - 10.0f), -1, GROW);
    w = AddText(FVec2(centreX, centreY - 10.0f), 1.0f, -1, GROW);
    w->SetFont(6);
    w->textPlacement = TEXT_CENTRE;
    w->align = ALIGN_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    multiplierText = w;
    multiplierImage = AddImage(IMAGE_NONE, FVec2(centreX, centreY - 10.0f), -1, GROW);

    w = AddImage((Hud::Image)0x41, FVec2(centreX + 40.0f, centreY - 113.0f), -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    w->SetAnchor(ANCHOR_RELATIVE_X);
    costImage = w;
    w = AddText(FVec2(centreX, centreY - 110.0f), 1.0f, -1, TRANSITION_FADE);
    w->SetAnchor(ANCHOR_RELATIVE_X);
    w->SetFont(0xa);
    w->textPlacement = TEXT_CENTRE;
    w->textOffset.x = -4.0f;
    w->textColour = COLOUR_WHITE;
    w->SetTextAlign(ALIGN_CENTRE);
    costText = w;
    w = AddBox(FVec2(centreX + 40.0f, centreY - 113.0f), FVec2(150.0f, 40.0f), "", TRANSITION_FADE);
    w->SetBorder((Hud::Image)7);
    w->SetAnchor(ANCHOR_RELATIVE_X);
    w->align = ALIGN_CENTRE;
    w->borderSize = 20.0f;
    costBox = w;

    w = AddText(FVec2(centreX, centreY + 30.0f), 1.0f, -1, TRANSITION_FADE);
    w->SetFont(0x15);
    w->SetTextAlign(ALIGN_CENTRE_X);
    w->textColour = COLOUR_WHITE;
    descriptionText = w;
    w = AddText(FVec2(centreX, centreY + 160.0f), 1.0f, 0x11c, TRANSITION_FADE);
    w->SetFont(6);
    w->SetTextAlign(ALIGN_CENTRE);
    w->align = ALIGN_CENTRE;
    w->textPlacement = TEXT_CENTRE;
    w->textColour = COLOUR_WHITE;
    doneText = w;

    MoveToTop(multiplierImage);
    confirmed = false;
    refused = false;
    kind = 0;
    action = ACTION_COSTUME;
    unknown181 = false;
    unknown182 = false;
    unknown183 = false;
    unknown184 = false;
    offer.Init(this, FVec2(centreX, centreY));
    offer.MoveToTop(this);
    strcpy(name, "confirmpurchase");
}

}
