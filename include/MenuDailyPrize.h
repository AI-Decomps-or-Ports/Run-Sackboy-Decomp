#pragma once
#include "AppMainInline.h"
#include "MenuParts.h"
#include "MenuRewardPage.h"

namespace Menu {

/** The reward for coming back every day: five prizes, one for each day in a row. Day 4 gives a lucky chest and day 5 the big
 *  one. */
struct DailyPrizePage : Page {
    PopAnim pop;                 /* 0x44 */
    PopAnim unusedPop;           /* 0x50 */
    Widget* titleText;           /* 0x5c */
    Widget* lineText;            /* 0x60 */
    Widget* takeButtons[5];      /* 0x64 */
    struct {
        Widget* image;
        Widget* tickImage;       /* over the prizes of earlier days */
    } prizes[4];                 /* 0x78 */
    Widget* chestImage;          /* 0x98: the prize of day 5 */
    Widget* chestFrontImage;     /* 0x9c */
    Widget* chestRightImage;     /* 0xa0 */
    Widget* chestLeftImage;      /* 0xa4 */
    Widget* chestExtraImage;     /* 0xa8: comes up behind the big chest on day 5 */
    AttachedWidget glows[5];     /* 0xac: a picture of two frames behind the prize of today */
    Widget* shadeImage;          /* 0x124: darkens the page behind the box */
    Widget* box;                 /* 0x128 */
    Widget* screenBox;           /* 0x12c: darkens the whole screen */
    Widget* leftEdge;            /* 0x130: the gold frame around the box */
    Widget* rightEdge;
    Widget* topEdge;
    Widget* bottomEdge;
    Widget* corners[4];          /* 0x140 */
    struct {
        Widget* prizeText;       /* "today" or the day it comes */
        Widget* dayText;
    } texts[5];                  /* 0x150 */
    Widget* upperLine;           /* 0x178 */
    Widget* lowerLine;           /* 0x17c */
    bool active;                 /* 0x180 */
    FVec2 boxSize;               /* 0x184 */
    FVec2 boxPosition;           /* 0x18c */
    float centreX, centreY;      /* 0x194 */
    float screenWidth, screenHeight;
    float halfWidth, halfHeight; /* 0x1a4 */
    char dayStrings[3][16];      /* 0x1ac */
    char prizeStrings[5][16];    /* 0x1dc */
    float glowTime;              /* 0x22c */
    float shakeTime;             /* 0x230: the big chest rocks while it is below 6 */
    float extraScale;            /* 0x234 */
    bool unknown238;             /* 0x238 */
    int day;                     /* 0x23c: 1 to 5 */
    RewardPage reward;           /* 0x240 */

    DailyPrizePage();
    virtual void OnBeginEnter();
    virtual void OnBeginExit();
    virtual void OnFinishExit();
    virtual int OnUpdate(float deltaTime);
    virtual void OnRelease(Widget* widget);
};

/** Tells when the next daily prize is ready. */
struct DailyPrizePageInfo : Page {
    PopAnim pop;                 /* 0x44 */
    PopAnim unusedPop;           /* 0x50 */
    Widget* titleText;           /* 0x5c */
    Widget* lineText1;           /* 0x60 */
    Widget* lineText2;           /* 0x64 */
    Widget* timeText;            /* 0x68: hours, minutes and seconds to go */
    Widget* clockImage;          /* 0x6c */
    Widget* netNeededText;       /* 0x70: the time comes from the internet */
    Widget* wrongTimeText;       /* 0x74 */
    Widget* closeButton;         /* 0x78 */
    Widget* chestImage;          /* 0x7c */
    Widget* chestFrontImage;     /* 0x80 */
    Widget* chestRightImage;     /* 0x84 */
    Widget* chestLeftImage;      /* 0x88 */
    AttachedWidget glow;         /* 0x8c */
    Widget* shadeImage;          /* 0xa4: darkens the page behind the box */
    Widget* box;                 /* 0xa8 */
    Widget* screenBox;           /* 0xac: darkens the whole screen */
    Widget* leftEdge;            /* 0xb0: the gold frame around the box */
    Widget* rightEdge;
    Widget* topEdge;
    Widget* bottomEdge;
    Widget* corners[4];          /* 0xc0 */
    bool active;                 /* 0xd0 */
    FVec2 boxSize;               /* 0xd4 */
    FVec2 boxPosition;           /* 0xdc */
    float centreX, centreY;      /* 0xe4 */
    float screenWidth, screenHeight;
    float halfWidth, halfHeight; /* 0xf4 */
    float timer;                 /* 0xfc */
    float unknown100;            /* 0x100 */
    float unknown104;            /* 0x104 */
    bool unknown108;             /* 0x108 */
    UNKNOWN(0x109, 0x110);
    RewardPage reward;           /* 0x110: not used */

    DailyPrizePageInfo();
    virtual void OnBeginEnter();
    virtual void OnBeginExit();
    virtual void OnFinishExit();
    virtual int OnUpdate(float deltaTime);
    virtual void OnRelease(Widget* widget);
};

inline DailyPrizePage::DailyPrizePage() {
    boxSize = FVec2(920.0f, 600.0f);
    centreX = AppMain::GetLogicalWidth() * 0.5f;
    centreY = AppMain::GetLogicalHeight() * 0.5f;
    screenWidth = AppMain::GetLogicalWidth();
    screenHeight = AppMain::GetLogicalHeight();
    halfWidth = boxSize.x * 0.5f;
    halfHeight = boxSize.y * 0.5f;
    boxPosition = FVec2(centreX, centreY);
    float rowY = centreY - boxSize.y * 0.5f + 250.0f;
    active = false;
    unknown238 = false;
    Widget* w = AddText(FVec2(centreX, centreY - 250.0f), 1.0f, 0x204, TRANSITION_FADE);
    w->SetFont(6);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = 0xffff76ff;
    w->SetVisible(false);
    titleText = w;
    w = AddText(FVec2(centreX, centreY - 210.0f), 1.0f, 0x205, TRANSITION_FADE);
    w->SetFont(17);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = 0xff64fffe;
    w->SetVisible(false);
    lineText = w;
    FVec2 buttonSize(135.0f, 135.0f);
    shakeTime = 6.0f;
    extraScale = 0;
    w = AddImage((Hud::Image)213, FVec2(centreX - 206.0f, rowY - 55.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    w->textColour = 0x7dffffff;
    prizes[0].tickImage = w;
    w = AddImage((Hud::Image)0x175, FVec2(centreX - 275.0f, rowY - 10.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    prizes[0].image = w;
    w = AddImage((Hud::Image)213, FVec2(centreX - 15.0f, rowY - 55.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    w->textColour = 0x7dffffff;
    prizes[1].tickImage = w;
    w = AddImage((Hud::Image)164, FVec2(centreX - 75.0f, rowY - 30.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    prizes[1].image = w;
    w = AddImage((Hud::Image)213, FVec2(centreX + 185.0f, rowY - 55.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    w->textColour = 0x7dffffff;
    prizes[2].tickImage = w;
    w = AddImage((Hud::Image)165, FVec2(centreX + 125.0f, rowY - 20.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    prizes[2].image = w;
    w = AddImage((Hud::Image)213, FVec2(centreX + 390.0f, rowY - 55.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    w->textColour = 0x7dffffff;
    prizes[3].tickImage = w;
    w = AddImage((Hud::Image)0x176, FVec2(centreX + 325.0f, rowY - 5.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    prizes[3].image = w;
    w = AddImage((Hud::Image)0x178, FVec2(centreX + 87.0f, rowY + 160.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    chestExtraImage = w;
    w = AddImage((Hud::Image)0x177, FVec2(centreX - 3.0f, rowY + 220.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    chestImage = w;
    w = AddImage((Hud::Image)0x17b, FVec2(chestImage->position.x + 310.0f, chestImage->position.y - 20.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    chestRightImage = w;
    w = AddImage((Hud::Image)0x17a, FVec2(chestImage->position.x - 220.0f, chestImage->position.y - 15.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    chestLeftImage = w;
    w = AddImage((Hud::Image)0x179, FVec2(chestImage->position.x + 0.0f, chestImage->position.y + 10.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    chestFrontImage = w;
    w = AddImage((Hud::Image)0x17e, FVec2(prizes[0].image->position.x + 2.0f, prizes[0].image->position.y + 0.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    glows[0].widget = w;
    w = AddImage((Hud::Image)0x17e, FVec2(prizes[1].image->position.x - 2.0f, prizes[1].image->position.y + 23.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    glows[1].widget = w;
    w = AddImage((Hud::Image)0x17e, FVec2(prizes[2].image->position.x - 2.0f, prizes[2].image->position.y + 13.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    glows[2].widget = w;
    w = AddImage((Hud::Image)0x17e, FVec2(prizes[3].image->position.x + 2.0f, prizes[3].image->position.y - 1.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    glows[3].widget = w;
    w = AddImage((Hud::Image)0x17e, FVec2(chestImage->position.x + 0.0f, chestImage->position.y + 8.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    glows[4].widget = w;
    w = AddBox(FVec2(prizes[0].image->position.x - 65.0f, prizes[0].image->position.y - 70.0f), buttonSize, 0,
               TRANSITION_FADE);
    w->SetBorder((Hud::Image)119);
    w->colour = 0x0;
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->SetVisible(false);
    w->borderSize = 42.0f;
    takeButtons[0] = w;
    w = AddBox(FVec2(prizes[1].image->position.x - 70.0f, prizes[1].image->position.y - 45.0f), buttonSize, 0,
               TRANSITION_FADE);
    w->SetBorder((Hud::Image)119);
    w->colour = 0x0;
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->SetVisible(false);
    w->borderSize = 42.0f;
    takeButtons[1] = w;
    w = AddBox(FVec2(prizes[2].image->position.x - 70.0f, prizes[2].image->position.y - 55.0f), buttonSize, 0,
               TRANSITION_FADE);
    w->SetBorder((Hud::Image)119);
    w->colour = 0x0;
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->SetVisible(false);
    w->borderSize = 42.0f;
    takeButtons[2] = w;
    w = AddBox(FVec2(prizes[3].image->position.x - 65.0f, prizes[3].image->position.y - 70.0f), buttonSize, 0,
               TRANSITION_FADE);
    w->SetBorder((Hud::Image)119);
    w->colour = 0x0;
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->SetVisible(false);
    w->borderSize = 42.0f;
    takeButtons[3] = w;
    w = AddBox(FVec2(chestImage->position.x + 0.0f, chestImage->position.y + 9.0f), buttonSize + FVec2(725.0f, 58.0f), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)119);
    w->colour = 0x0;
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    w->borderSize = 42.0f;
    takeButtons[4] = w;
    snprintf(prizeStrings[0], 16, GetLoc(0x206, Resource::GetLocale()), "1");
    w = AddText(FVec2(prizes[0].image->position.x + 0.0f, prizes[0].image->position.y - 110.0f), 1.0f, prizeStrings[0],
                TRANSITION_FADE);
    w->SetFont(20);
    w->SetVisible(false);
    w->flags |= WIDGET_DIRTY;
    w->SetTextAlign(ALIGN_CENTRE);
    texts[0].prizeText = w;
    snprintf(dayStrings[0], 16, GetLoc(0x208, Resource::GetLocale()), "100");
    w = AddText(FVec2(prizes[0].image->position.x + 0.0f, prizes[0].image->position.y - 90.0f), 1.0f, dayStrings[0],
                TRANSITION_FADE);
    w->SetFont(17);
    w->SetVisible(false);
    w->textColour = 0xff64fffe;
    w->flags |= WIDGET_DIRTY;
    w->SetTextAlign(ALIGN_CENTRE);
    texts[0].dayText = w;
    snprintf(prizeStrings[1], 16, GetLoc(0x206, Resource::GetLocale()), "2");
    w = AddText(FVec2(prizes[1].image->position.x + 0.0f, prizes[1].image->position.y - 90.0f), 1.0f, prizeStrings[1],
                TRANSITION_FADE);
    w->SetFont(20);
    w->SetVisible(false);
    w->flags |= WIDGET_DIRTY;
    w->SetTextAlign(ALIGN_CENTRE);
    texts[1].prizeText = w;
    snprintf(dayStrings[1], 16, GetLoc(0x208, Resource::GetLocale()), "200");
    w = AddText(FVec2(prizes[1].image->position.x + 0.0f, prizes[1].image->position.y - 70.0f), 1.0f, dayStrings[1],
                TRANSITION_FADE);
    w->SetFont(17);
    w->SetVisible(false);
    w->textColour = 0xff64fffe;
    w->flags |= WIDGET_DIRTY;
    w->SetTextAlign(ALIGN_CENTRE);
    texts[1].dayText = w;
    snprintf(prizeStrings[2], 16, GetLoc(0x206, Resource::GetLocale()), "3");
    w = AddText(FVec2(prizes[2].image->position.x + 0.0f, prizes[2].image->position.y - 100.0f), 1.0f, prizeStrings[2],
                TRANSITION_FADE);
    w->SetFont(20);
    w->SetVisible(false);
    w->flags |= WIDGET_DIRTY;
    w->SetTextAlign(ALIGN_CENTRE);
    texts[2].prizeText = w;
    snprintf(dayStrings[2], 16, GetLoc(0x208, Resource::GetLocale()), "300");
    w = AddText(FVec2(prizes[2].image->position.x + 0.0f, prizes[2].image->position.y - 80.0f), 1.0f, dayStrings[2],
                TRANSITION_FADE);
    w->SetFont(17);
    w->SetVisible(false);
    w->textColour = 0xff64fffe;
    w->flags |= WIDGET_DIRTY;
    w->SetTextAlign(ALIGN_CENTRE);
    texts[2].dayText = w;
    snprintf(prizeStrings[3], 16, GetLoc(0x206, Resource::GetLocale()), "4");
    w = AddText(FVec2(prizes[3].image->position.x + 0.0f, prizes[3].image->position.y - 115.0f), 1.0f, prizeStrings[3],
                TRANSITION_FADE);
    w->SetFont(20);
    w->SetVisible(false);
    w->flags |= WIDGET_DIRTY;
    w->SetTextAlign(ALIGN_CENTRE);
    texts[3].prizeText = w;
    w = AddText(FVec2(prizes[3].image->position.x + 0.0f, prizes[3].image->position.y - 95.0f), 1.0f, 0x209, TRANSITION_FADE);
    w->SetFont(17);
    w->SetVisible(false);
    w->textColour = 0xff64fffe;
    w->flags |= WIDGET_DIRTY;
    w->SetTextAlign(ALIGN_CENTRE);
    texts[3].dayText = w;
    snprintf(prizeStrings[4], 16, GetLoc(0x206, Resource::GetLocale()), "5");
    w = AddText(FVec2(chestImage->position.x + 0.0f, chestImage->position.y - 130.0f), 1.0f, prizeStrings[4], TRANSITION_FADE);
    w->SetFont(20);
    w->SetVisible(false);
    w->flags |= WIDGET_DIRTY;
    w->SetTextAlign(ALIGN_CENTRE);
    texts[4].prizeText = w;
    w = AddText(FVec2(chestImage->position.x + 0.0f, chestImage->position.y - 110.0f), 1.0f, 0x20a, TRANSITION_FADE);
    w->SetFont(17);
    w->SetVisible(false);
    w->textColour = 0xff64fffe;
    w->flags |= WIDGET_DIRTY;
    w->SetTextAlign(ALIGN_CENTRE);
    texts[4].dayText = w;
    w = AddImage((Hud::Image)0x174, FVec2(centreX, rowY - 111.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    upperLine = w;
    w = AddImage((Hud::Image)0x174, FVec2(centreX, rowY + 99.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    lowerLine = w;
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
    w = AddImage((Hud::Image)19, FVec2(centreX, centreY), -1, TRANSITION_FADE);
    w->colour = 0x3cffffff;
    shadeImage = w;
    w = AddBox(boxPosition, boxSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)12);
    w->align = ALIGN_CENTRE;
    w->colour = COLOUR_WHITE;
    w->SetVisible(false);
    box = w;
    w = AddBox(boxPosition, FVec2(screenWidth + 100.0f, screenHeight + 100.0f), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)12);
    w->align = ALIGN_CENTRE;
    w->SetVisible(true);
    w->colour = 0xaa000000;
    w->transition = 0;
    screenBox = w;
}

inline DailyPrizePageInfo::DailyPrizePageInfo() {
    boxSize = FVec2(920.0f, 600.0f);
    centreX = AppMain::GetLogicalWidth() * 0.5f;
    centreY = AppMain::GetLogicalHeight() * 0.5f;
    screenWidth = AppMain::GetLogicalWidth();
    screenHeight = AppMain::GetLogicalHeight();
    halfWidth = boxSize.x * 0.5f;
    halfHeight = boxSize.y * 0.5f;
    boxPosition = FVec2(centreX, centreY);
    float rowY = centreY - boxSize.y * 0.5f + 250.0f;
    active = false;
    unknown108 = false;
    Widget* w = AddText(FVec2(centreX, centreY - 220.0f), 1.0f, 0x204, TRANSITION_FADE);
    w->SetFont(5);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = 0xffff76ff;
    w->SetVisible(false);
    titleText = w;
    w = AddText(FVec2(centreX, centreY - 135.0f), 1.0f, 0x205, TRANSITION_FADE);
    w->SetFont(15);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = 0xff64fffe;
    w->SetVisible(false);
    lineText1 = w;
    w = AddText(FVec2(centreX, centreY - 100.0f), 1.0f, 0x238, TRANSITION_FADE);
    w->SetFont(15);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = 0xff64fffe;
    w->SetVisible(false);
    lineText2 = w;
            unknown100 = 6.0f;
    unknown104 = 0;
    w = AddText(FVec2(centreX + 40.0f, centreY - 10.0f), 1.0f, "", TRANSITION_FADE);
    w->SetFont(26);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = COLOUR_WHITE;
    w->SetVisible(false);
    timeText = w;
    w = AddImage((Hud::Image)0x185, FVec2(centreX - 70.0f, centreY - 10.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    clockImage = w;
    w = AddText(FVec2(centreX + 240.0f, centreY + 20.0f), 1.0f, 215, TRANSITION_FADE);
    w->SetFont(18);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = 0xff64fffe;
    w->SetVisible(false);
    w->SetRotation(-10.0f);
    netNeededText = w;
    w = AddText(FVec2(centreX + 240.0f, centreY + 20.0f), 1.0f, 0x2ad, TRANSITION_FADE);
    w->SetFont(18);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = 0xff64fffe;
    w->SetVisible(false);
    w->SetRotation(-10.0f);
    wrongTimeText = w;
    w = AddButton((Hud::Image)52, FVec2(centreX + halfWidth - 25.0f, centreY - halfHeight + 25.0f), -1, TRANSITION_FADE,
                  (Hud::Image)0);
    w->SetImage((Hud::Image)51, 1);
    w->SetVisible(false);
    w->SetFlag(WIDGET_BACK_BUTTON);
    w->align = ALIGN_RIGHT;
    closeButton = w;
    w = AddImage((Hud::Image)0x177, FVec2(centreX - 3.0f, rowY + 220.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    chestImage = w;
    w = AddImage((Hud::Image)0x17b, FVec2(chestImage->position.x + 310.0f, chestImage->position.y - 20.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    chestRightImage = w;
    w = AddImage((Hud::Image)0x17a, FVec2(chestImage->position.x - 220.0f, chestImage->position.y - 15.0f), -1,
                 TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    chestLeftImage = w;
    w = AddImage((Hud::Image)0x179, FVec2(chestImage->position.x + 0.0f, chestImage->position.y + 10.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    chestFrontImage = w;
    w = AddImage((Hud::Image)0x17e, FVec2(chestImage->position.x + 0.0f, chestImage->position.y + 8.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    glow.widget = w;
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
    w = AddImage((Hud::Image)19, FVec2(centreX, centreY), -1, TRANSITION_FADE);
    w->colour = 0x3cffffff;
    shadeImage = w;
    w = AddBox(boxPosition, boxSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)12);
    w->align = ALIGN_CENTRE;
    w->colour = COLOUR_WHITE;
    w->SetVisible(false);
    box = w;
    w = AddBox(boxPosition, FVec2(screenWidth + 100.0f, screenHeight + 100.0f), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)12);
    w->align = ALIGN_CENTRE;
    w->SetVisible(true);
    w->colour = 0xaa000000;
    w->transition = 0;
    screenBox = w;
}

}
