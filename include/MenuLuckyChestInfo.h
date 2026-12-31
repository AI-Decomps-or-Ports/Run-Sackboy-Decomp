#pragma once
#include "VeryRandom.h"
#include "AppMainBase.h"
#include "MenuParts.h"

namespace Menu {

/** Explains the two lucky chests: what they cost and what can be in them. */
struct LuckyChestInfoPage : Page {
    enum { STAR_COUNT = 8, PRIZE_COUNT = 6 };

    PopAnim pop;                 /* 0x44 */
    PopAnim shadePop;            /* 0x50 */
    Widget* glowImage;           /* 0x5c */
    Widget* titleText;           /* 0x60 */
    Widget* hintText;            /* 0x64 */
    Widget* starText;            /* 0x68 */
    Widget* movingStar;          /* 0x6c: flies from the text to the right again and again */
    Widget* closeButton;         /* 0x70 */
    Widget* smallChest;          /* 0x74 */
    Widget* smallTitleText;      /* 0x78 */
    Widget* smallPriceText;      /* 0x7c */
    Widget* smallBubbleImage;    /* 0x80 */
    Widget* bigChest;            /* 0x84 */
    Widget* bigTitleText;        /* 0x88 */
    Widget* bigPriceText;        /* 0x8c */
    Widget* bigBubbleImage;      /* 0x90 */
    Widget* bigPanel;            /* 0x94 */
    Widget* smallPanel;          /* 0x98 */
    Widget* smallShadow;         /* 0x9c */
    Widget* bigShadow;           /* 0xa0 */
    Widget* stars[STAR_COUNT];   /* 0xa4: twinkle around the chests */
    float starTimes[STAR_COUNT]; /* 0xc4 */
    float starDelays[STAR_COUNT];  /* 0xe4 */
    Widget* leftEdge;            /* 0x104: the gold frame around the box */
    Widget* rightEdge;
    Widget* topEdge;
    Widget* bottomEdge;
    Widget* corners[4];          /* 0x114 */
    Widget* prizeImages[PRIZE_COUNT];  /* 0x124 */
    Widget* prizeBoxes[PRIZE_COUNT];   /* 0x13c */
    Widget* box;                 /* 0x154 */
    Widget* shade;               /* 0x158: darkens the whole screen */
    bool active;                 /* 0x15c */
    FVec2 boxSize;               /* 0x160 */
    FVec2 unknown168;            /* 0x168 */
    FVec2 unknown170;            /* 0x170 */
    float moveTime;              /* 0x178 */
    float contentY;              /* 0x17c */
    float centreX, centreY;      /* 0x180 */
    float screenWidth, screenHeight;  /* 0x188 */
    float halfWidth, halfHeight; /* 0x190 */

    LuckyChestInfoPage();
    virtual void OnBeginEnter();
    virtual void OnBeginExit();
    virtual void OnFinishExit();
    virtual int OnUpdate(float deltaTime);
    virtual void OnRelease(Widget* widget);
};

inline LuckyChestInfoPage::LuckyChestInfoPage() {
    boxSize = FVec2(920.0f, 600.0f);
    centreX = AppMain::GetLogicalWidth() * 0.5f;
    centreY = AppMain::GetLogicalHeight() * 0.5f;
    screenWidth = AppMain::GetLogicalWidth();
    screenHeight = AppMain::GetLogicalHeight();
    halfWidth = boxSize.x * 0.5f;
    halfHeight = boxSize.y * 0.5f;
    active = false;
    contentY = centreY;
    Widget* w = AddText(FVec2(centreX, centreY - 250.0f), 1.0f, 0x212, TRANSITION_FADE);
    w->SetFont(6);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = 0xffff76ff;
    w->SetVisible(false);
    titleText = w;
    w = AddText(FVec2(centreX, contentY + 160.0f), 1.0f, 0x221, TRANSITION_FADE);
    w->SetFont(7);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = 0xffff76ff;
    w->SetVisible(false);
    hintText = w;
    w = AddImage((Hud::Image)0x178, FVec2(centreX + 100.0f, contentY + 110.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    movingStar = w;
    w = AddText(FVec2(centreX + 210.0f, contentY + 110.0f), 1.0f, 0x222, TRANSITION_FADE);
    w->SetFont(8);
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetVisible(false);
    w->textColour = 0xff64fffe;
    starText = w;
    w = AddImage((Hud::Image)0x178, FVec2(centreX - 335.0f, contentY - 145.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    stars[0] = w;
    w = AddImage((Hud::Image)0x178, FVec2(centreX - 65.0f, contentY - 135.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    stars[1] = w;
    w = AddImage((Hud::Image)0x178, FVec2(centreX - 150.0f, contentY + 10.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    stars[2] = w;
    w = AddImage((Hud::Image)0x178, FVec2(centreX - 350.0f, contentY + 50.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    stars[3] = w;
    w = AddImage((Hud::Image)0x178, FVec2(centreX + 90.0f, contentY - 160.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    stars[4] = w;
    w = AddImage((Hud::Image)0x178, FVec2(centreX + 345.0f, contentY - 170.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    stars[5] = w;
    w = AddImage((Hud::Image)0x178, FVec2(centreX + 225.0f, contentY - 25.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    stars[6] = w;
    w = AddImage((Hud::Image)0x178, FVec2(centreX + 125.0f, contentY + 25.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    stars[7] = w;
    for (int i = 0; i < STAR_COUNT; i++) {
        starTimes[i] = 0;
        starDelays[i] = VeryRandom::GetRange(0, 3.0f);
    }
    w = AddText(FVec2(centreX - 320.0f, contentY - 200.0f), 1.0f, 0x213, TRANSITION_FADE);
    w->SetFont(13);
    w->SetVisible(false);
    w->SetRotation(4.0f);
    w->textColour = 0xff64fffe;
    smallTitleText = w;
    w = AddText(FVec2(centreX - 335.0f, contentY - 165.0f), 1.0f, "75,000", TRANSITION_FADE);
    w->SetFont(13);
    w->SetVisible(false);
    w->SetRotation(4.0f);
    smallPriceText = w;
    w = AddImage((Hud::Image)39, FVec2(centreX - 75.0f, contentY - 120.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    smallBubbleImage = w;
    w = AddText(FVec2(centreX + 80.0f, contentY - 185.0f), 1.0f, 0x213, TRANSITION_FADE);
    w->SetFont(13);
    w->SetVisible(false);
    w->SetRotation(-7.0f);
    w->textColour = 0xff64fffe;
    bigTitleText = w;
    w = AddText(FVec2(centreX + 65.0f, contentY - 150.0f), 1.0f, "150,000", TRANSITION_FADE);
    w->SetFont(13);
    w->SetVisible(false);
    w->SetRotation(-7.0f);
    bigPriceText = w;
    w = AddImage((Hud::Image)39, FVec2(centreX + 335.0f, contentY - 150.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    bigBubbleImage = w;
    w = AddImage((Hud::Image)0x180, FVec2(centreX - 160.0f, contentY + 5.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    smallChest = w;
    w = AddImage((Hud::Image)0x181, FVec2(centreX + 235.0f, contentY - 15.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    bigChest = w;
    w = AddImage((Hud::Image)0x182, FVec2(centreX - 215.0f, contentY + 10.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    smallShadow = w;
    w = AddImage((Hud::Image)0x182, FVec2(centreX + 210.0f, contentY - 5.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->SetRotation(-10.0f);
    bigShadow = w;
    w = AddButton((Hud::Image)52, FVec2(centreX + halfWidth - 10.0f, centreY - halfHeight + 10.0f), -1, TRANSITION_FADE,
                  (Hud::Image)0);
    w->SetImage((Hud::Image)51, 1);
    w->SetVisible(false);
    w->SetFlag(WIDGET_BACK_BUTTON);
    w->align = ALIGN_RIGHT;
    closeButton = w;
    const Hud::Image images[PRIZE_COUNT] = {(Hud::Image)0x74, (Hud::Image)0x66, (Hud::Image)0x67,
                                            (Hud::Image)0x195, (Hud::Image)0xfd, (Hud::Image)0x73};
    for (int i = 0; i < PRIZE_COUNT; i++) {
        w = AddImage(images[i], FVec2(i * 125.0f + (centreX - 315.5f), contentY + 225.0f), -1, TRANSITION_FADE);
        w->SetVisible(false);
        prizeImages[i] = w;
        w = AddBox(FVec2(i * 125.0f + (centreX - 315.5f), contentY + 225.0f), FVec2(85.0f, 85.0f), 0, TRANSITION_FADE);
        w->SetBorder((Hud::Image)5);
        w->align = ALIGN_CENTRE;
        w->colour = 0xff502f1c;
        w->SetVisible(false);
        prizeBoxes[i] = w;
    }
    w = AddImage((Hud::Image)19, FVec2(centreX, centreY), -1, TRANSITION_FADE);
    w->colour = 0x3cffffff;
    glowImage = w;
    w = AddImage((Hud::Image)35, FVec2(centreX - (halfWidth - 10.0f), centreY - 2.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->SetRotation(90.0f);
    leftEdge = w;
    w = AddImage((Hud::Image)35, FVec2(centreX + (halfWidth - 10.0f), centreY - 2.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->SetRotation(90.0f);
    rightEdge = w;
    w = AddImage((Hud::Image)36, FVec2(centreX, centreY - (halfHeight - 10.0f)), -1, TRANSITION_FADE);
    w->SetVisible(false);
    topEdge = w;
    w = AddImage((Hud::Image)36, FVec2(centreX, centreY + (halfHeight - 10.0f)), -1, TRANSITION_FADE);
    w->SetVisible(false);
    bottomEdge = w;
    w = AddImage((Hud::Image)208, FVec2(centreX - halfWidth + 20.0f, centreY - halfHeight + 20.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    corners[0] = w;
    w = AddImage((Hud::Image)208, FVec2(centreX + halfWidth - 20.0f, centreY - halfHeight + 20.0f), -1, TRANSITION_FADE);
    w->SetRotation(90.0f);
    w->SetVisible(false);
    corners[1] = w;
    w = AddImage((Hud::Image)208, FVec2(centreX - halfWidth + 20.0f, centreY + halfHeight - 20.0f), -1, TRANSITION_FADE);
    w->SetRotation(270.0f);
    w->SetVisible(false);
    corners[2] = w;
    w = AddImage((Hud::Image)208, FVec2(centreX + halfWidth - 20.0f, centreY + halfHeight - 20.0f), -1, TRANSITION_FADE);
    w->SetRotation(180.0f);
    w->SetVisible(false);
    corners[3] = w;
    w = AddBox(FVec2(centreX + 210.0f, contentY - 40.0f), FVec2(410.0f, 345.0f), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)5);
    w->align = ALIGN_CENTRE;
    w->colour = 0xff502f1c;
    w->SetVisible(false);
    bigPanel = w;
    w = AddBox(FVec2(centreX - 220.0f, contentY - 40.0f), FVec2(410.0f, 345.0f), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)5);
    w->align = ALIGN_CENTRE;
    w->colour = 0xff502f1c;
    w->SetVisible(false);
    smallPanel = w;
    w = AddBox(FVec2(centreX, centreY), boxSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)12);
    w->align = ALIGN_CENTRE;
    w->colour = COLOUR_WHITE;
    w->SetVisible(false);
    box = w;
    w = AddBox(FVec2(centreX, centreY), FVec2(screenWidth + 100.0f, screenHeight + 100.0f), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)12);
    w->align = ALIGN_CENTRE;
    w->SetVisible(false);
    w->colour = 0;
    shade = w;
    moveTime = 3.0f;
}

}
