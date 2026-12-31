#pragma once
#include "AppMainInline.h"
#include "MenuParts.h"

namespace Menu {

/** Shows what was in a lucky chest or given as a present: a dialog, or a small banner that comes in at the top. */
struct RewardPage : Page {
    enum Reward {
        REWARD_BUBBLES = 0,
        REWARD_HEARTS = 1,
        REWARD_FREE_BOOST = 2,       /**< probably */
        REWARD_STICKERS = 3,
        REWARD_SPECIAL_STICKER = 4,
        REWARD_NESSIE_TOKENS = 5,
        REWARD_WOLF_TOKENS = 6,
        REWARD_7 = 7
    };
    enum { FRAME_PARTS = 8 };

    PopAnim anim;                /* 0x44 */
    PopAnim anim2;               /* 0x50, not used */
    Widget* titleText;           /* 0x5c */
    Widget* detailText;          /* 0x60 */
    float detailScale;           /* 0x64: makes long texts fit */
    Widget* rewardImage;         /* 0x68 */
    Widget* okButton;            /* 0x6c */
    Widget* glowImage;           /* 0x70 */
    Widget* panel;               /* 0x74 */
    Widget* shade;               /* 0x78: darkens what is behind */
    bool active;                 /* 0x7c */
    FVec2 panelSize;             /* 0x80 */
    FVec2 panelCentre;           /* 0x88 */
    float centreX, centreY;      /* 0x90, of the screen */
    float screenWidth, screenHeight;  /* 0x98 */
    float halfWidth, halfHeight; /* 0xa0, of the panel */
    Widget* leftEdge;            /* 0xa8 */
    Widget* rightEdge;           /* 0xac */
    Widget* topEdge;             /* 0xb0 */
    Widget* bottomEdge;          /* 0xb4 */
    Widget* topLeftCorner;       /* 0xb8 */
    Widget* topRightCorner;      /* 0xbc */
    Widget* bottomLeftCorner;    /* 0xc0 */
    Widget* bottomRightCorner;   /* 0xc4 */
    int reward;                  /* 0xc8, Reward */
    char detailString[0x100];    /* 0xcc */
    char titleString[0x80];      /* 0x1cc */
    int banner;                  /* 0x24c: not 0 for the small one */
    int amount;                  /* 0x250 */
    int shownAmount;             /* 0x254: counts up to it */
    char amountString[0x10];     /* 0x258 */
    float countProgress;         /* 0x268 */
    FVec2 bannerSize;            /* 0x26c */
    FVec2 bannerPosition;        /* 0x274 */
    Widget* bannerPanel;         /* 0x27c */
    AttachedWidget bannerText;   /* 0x280 */
    AttachedWidget bannerFrame[FRAME_PARTS];  /* 0x298: left, right, bottom, top and the corners */
    AttachedWidget unknown358;   /* 0x358, not used */
    float bannerTime;            /* 0x370 */
    float bannerY;               /* 0x374 */
    bool countedUp;              /* 0x378 */
    bool countChanged;           /* 0x379 */
    int soundTicks;              /* 0x37c: since the last sound of counting */

    RewardPage();
    virtual void OnBeginEnter();
    virtual void OnBeginExit();
    virtual void OnFinishExit();
    virtual int OnUpdate(float deltaTime);
    virtual void OnRelease(Widget* widget);
};

inline RewardPage::RewardPage() {
    panelSize = FVec2(600.0f, 402.0f);
    centreX = AppMain::GetLogicalWidth() * 0.5f;
    centreY = AppMain::GetLogicalHeight() * 0.5f;
    screenWidth = AppMain::GetLogicalWidth();
    screenHeight = AppMain::GetLogicalHeight();
    halfWidth = panelSize.x * 0.5f;
    halfHeight = panelSize.y * 0.5f;
    panelCentre = FVec2(centreX, centreY);
    active = false;
    reward = REWARD_BUBBLES;
    amount = 0;
    countProgress = 0;

    float y = centreY - halfHeight + 150.0f;
    Widget* w = AddText(FVec2(centreX, y - 100.0f), 1.0f, 0x220, TRANSITION_FADE);
    w->SetFont(6);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = 0xffff76ff;
    w->SetVisible(false);
    titleText = w;
    w = AddText(FVec2(centreX, y + 110.0f), 1.0f, -1, TRANSITION_FADE);
    w->SetFont(0xc);
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetVisible(false);
    detailText = w;
    FVec2 buttonSize(135.0f, 50.0f);
    w = AddImage((Hud::Image)0x175, FVec2(centreX, y), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    w->SetSize(FVec2(300.0f, 300.0f));
    rewardImage = w;
    w = AddBox(FVec2(centreX, y + 190.0f), buttonSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)5);
    w->colour = 0;
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->SetVisible(false);
    w->borderSize = 16.0f;
    w->align = ALIGN_CENTRE;
    okButton = w;
    w->SetText(6);
    w->SetFont(0xc);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textOffset.y = -25.0f;

    w = AddImage((Hud::Image)0x183, FVec2(centreX - (halfWidth - 10.0f), centreY + 1.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->SetRotation(90.0f);
    leftEdge = w;
    w = AddImage((Hud::Image)0x183, FVec2(centreX + (halfWidth - 10.0f), centreY + 1.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->SetRotation(90.0f);
    rightEdge = w;
    w = AddImage((Hud::Image)0x184, FVec2(centreX, centreY - (halfHeight - 10.0f)), -1, TRANSITION_FADE);
    w->SetVisible(false);
    topEdge = w;
    w = AddImage((Hud::Image)0x184, FVec2(centreX, centreY + (halfHeight - 10.0f)), -1, TRANSITION_FADE);
    w->SetVisible(false);
    bottomEdge = w;
    w = AddImage((Hud::Image)0xd0, FVec2(centreX - halfWidth + 20.0f, centreY - halfHeight + 20.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    topLeftCorner = w;
    w = AddImage((Hud::Image)0xd0, FVec2(centreX + halfWidth - 20.0f, centreY - halfHeight + 20.0f), -1, TRANSITION_FADE);
    w->SetRotation(90.0f);
    w->SetVisible(false);
    topRightCorner = w;
    w = AddImage((Hud::Image)0xd0, FVec2(centreX - halfWidth + 20.0f, centreY + halfHeight - 20.0f), -1, TRANSITION_FADE);
    w->SetRotation(270.0f);
    w->SetVisible(false);
    bottomLeftCorner = w;
    w = AddImage((Hud::Image)0xd0, FVec2(centreX + halfWidth - 20.0f, centreY + halfHeight - 20.0f), -1, TRANSITION_FADE);
    w->SetRotation(180.0f);
    w->SetVisible(false);
    bottomRightCorner = w;

    w = AddImage((Hud::Image)0x13, FVec2(centreX, centreY), -1, TRANSITION_FADE);
    w->colour = 0x3cffffff;
    glowImage = w;
    w = AddBox(panelCentre, panelSize, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0xc);
    w->align = ALIGN_CENTRE;
    w->colour = COLOUR_WHITE;
    w->SetVisible(false);
    panel = w;
    w = AddBox(panelCentre, FVec2(screenWidth + 100.0f, screenHeight + 100.0f), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0xc);
    w->align = ALIGN_CENTRE;
    w->SetVisible(true);
    w->colour = 0xaa000000;
    w->transition = 0;
    shade = w;

    bannerPosition = FVec2(centreX, -100.0f);
    bannerSize = FVec2(520.0f, 140.0f);
    w = AddImage((Hud::Image)0xd2, FVec2(0, 0), -1, TRANSITION_FADE);
    w->SetVisible(false);
    bannerFrame[0].widget = w;
    w = AddImage((Hud::Image)0xd2, FVec2(0, 0), -1, TRANSITION_FADE);
    w->SetVisible(false);
    bannerFrame[1].widget = w;
    w = AddImage((Hud::Image)0xd1, FVec2(0, 0), -1, TRANSITION_FADE);
    w->SetVisible(false);
    bannerFrame[2].widget = w;
    w = AddImage((Hud::Image)0xd1, FVec2(0, 0), -1, TRANSITION_FADE);
    w->SetVisible(false);
    bannerFrame[3].widget = w;
    w = AddImage((Hud::Image)0xd0, FVec2(0, 0), -1, TRANSITION_FADE);
    w->SetVisible(false);
    bannerFrame[4].widget = w;
    w = AddImage((Hud::Image)0xd0, FVec2(0, 0), -1, TRANSITION_FADE);
    w->SetRotation(90.0f);
    w->SetVisible(false);
    bannerFrame[5].widget = w;
    w = AddImage((Hud::Image)0xd0, FVec2(0, 0), -1, TRANSITION_FADE);
    w->SetRotation(270.0f);
    w->SetVisible(false);
    bannerFrame[6].widget = w;
    w = AddImage((Hud::Image)0xd0, FVec2(0, 0), -1, TRANSITION_FADE);
    w->SetRotation(180.0f);
    w->SetVisible(false);
    bannerFrame[7].widget = w;
    bannerFrame[0].offset = FVec2(-255.0f, 0);
    bannerFrame[1].offset = FVec2(255.0f, 0);
    bannerFrame[2].offset = FVec2(0, 65.0f);
    bannerFrame[3].offset = FVec2(0, -65.0f);
    bannerFrame[4].offset = FVec2(-245.0f, -55.0f);
    bannerFrame[5].offset = FVec2(245.0f, -55.0f);
    bannerFrame[6].offset = FVec2(-245.0f, 55.0f);
    bannerFrame[7].offset = FVec2(245.0f, 55.0f);
    w = AddText(FVec2(0, 0), 1.0f, 0x220, TRANSITION_FADE);
    w->SetFont(0xc);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = COLOUR_WHITE;
    w->SetVisible(false);
    bannerText.widget = w;
    w = AddBox(bannerPosition, bannerSize, 0, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    w->SetBorder((Hud::Image)0xc);
    bannerPanel = w;
    bannerText.parent = w;
    for (int i = 0; i < FRAME_PARTS; i++)
        bannerFrame[i].parent = w;
}

}
