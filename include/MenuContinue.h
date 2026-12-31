#pragma once
#include "MenuMissionComplete.h"

namespace Menu {

const u32 BUY_COLOUR = 0xff311ddf;

/** After Sackboy was hit: a few seconds to go on for Save-Me Hearts, to buy some for real money, or to watch an advert for a
    free heart. Next to it: the player's score and the best score, or the next friend's. */
struct Continue : Page {
    enum { TIME = 6 };           /**< seconds to decide */

    MissionComplete missionComplete;  /* 0x44: the page that follows if the run is over */
    int bestScore;               /* 0x2b7c: from the runs before this one */
    bool heartbeatPlayed;        /* 0x2b80, the sound of the last four seconds */
    bool canContinue;            /* 0x2b81 */
    bool tooFewHearts;           /* 0x2b82 */
    bool purchasing;             /* 0x2b83 */
    bool confirming;             /* 0x2b84 */
    u32 packHearts;              /* 0x2b88: hearts in the pack that is offered */
    u32 promoHearts;             /* 0x2b8c: the same with the sale */
    const char* productId;       /* 0x2b90 */
    char question[0x100];        /* 0x2b94 */
    int unknown2c94;             /* 0x2c94 */
    float timeLeft;              /* 0x2c98 */
    Widget* continueButton;      /* 0x2c9c */
    Widget* heartImage;          /* 0x2ca0 */
    Widget* heartCountText;      /* 0x2ca4 */
    Widget* timeChart;           /* 0x2ca8 */
    Widget* timeChartBack;       /* 0x2cac */
    Widget* otherScoreText;      /* 0x2cb0 */
    Widget* otherText;           /* 0x2cb4 */
    Widget* ownScoreText;        /* 0x2cb8 */
    Widget* ownText;             /* 0x2cbc */
    u32 ownColour;               /* 0x2cc0: by whether the other score is beaten */
    Widget* panel;               /* 0x2cc4 */
    Widget* closeButton;         /* 0x2cc8 */
    Widget* closeImage;          /* 0x2ccc */
    Widget* topText;             /* 0x2cd0 */
    Widget* topArrow;            /* 0x2cd4 */
    FVec2 otherPosition;         /* 0x2cd8 */
    FVec2 ownPosition;           /* 0x2ce0 */
    UNKNOWN(0x2ce8, 0x2cec);
    Widget* heartGlow;           /* 0x2cec */
    Widget* buyButton;           /* 0x2cf0 */
    UNKNOWN(0x2cf4, 0x2d1c);
    int unknown2d1c;             /* 0x2d1c */
    float unknown2d20;           /* 0x2d20 */
    bool unknown2d24;            /* 0x2d24 */
    int friendIndex;             /* 0x2d28: the first in the list who is not better than the player */
    int friendCount;             /* 0x2d2c */
    AudioSource* heartbeat;      /* 0x2d30 */
    char timeString[8];          /* 0x2d34 */
    char heartCountString[8];    /* 0x2d3c */
    char ownScoreString[0x20];   /* 0x2d44 */
    char otherScoreString[0x20]; /* 0x2d64 */
    bool avatarEnters;           /* 0x2d84 */
    bool avatarLeaves;           /* 0x2d85 */
    float avatarTargetX, avatarTargetY;  /* 0x2d88 */
    FVec2 avatarPosition;        /* 0x2d90 */
    float deltaTime;             /* 0x2d98 */
    StashWidgets stash;          /* 0x2d9c */
    ConfirmPurchase confirm;     /* 0x2dec */
    Purchase purchase;           /* 0x2f74 */
    AttachedWidget continueIcon; /* 0x30d0, turns in a few pictures */
    float iconTime;              /* 0x30e8 */
    FVec2 centre;                /* 0x30ec */
    FVec2 panelSize;             /* 0x30f4 */
    float unknown30fc;           /* 0x30fc */
    FVec2 panelPosition;         /* 0x3100 */
    /* The offer of a free heart for watching an advert. */
    Widget* advertImage;         /* 0x3108 */
    Widget* advertButton;        /* 0x310c */
    AttachedWidget advertIcon;   /* 0x3110 */
    Widget* advertGlow;          /* 0x3128 */
    Widget* advertPanel;         /* 0x312c */
    Widget* orBack;              /* 0x3130 */
    Widget* orText;              /* 0x3134: "or", probably */
    LeaderboardManager* leaderboards;  /* 0x3138 */
    float heartY;                /* 0x313c */

    Continue();
    virtual void OnBeginEnter();
    virtual void OnFinishExit();
    virtual int OnUpdate(float deltaTime);
    virtual void OnRender(PrimitiveBuffer* buffer);
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer);
    virtual void OnRelease(Widget* widget);
    void CheckNagStatus();

    static u32 GetHeartsNeeded() { return AppMain::g_pGame->continuesUsed + 1; }
    /** Closes everything; the run goes on. */
    void GoOn(bool immediately) {
        Flush(immediately, 0);
        Flush(immediately, 1);
        AppMain::g_bUsedHeart = true;
        avatarLeaves = true;
    }
};

inline Continue::Continue() {
    const u32 FROM_TOP = TRANSITION_FROM_TOP | TRANSITION_WHOLE_SCREEN;
    heartbeat = 0;
    tooFewHearts = false;
    centre = FVec2(AppMain::GetLogicalWidth() * 0.5f, AppMain::GetLogicalHeight() * 0.5f);
    panelSize = FVec2(280.0f, 280.0f);
    unknown30fc = 280.0f;
    panelPosition = FVec2(centre.x - panelSize.x * 0.5f, centre.y - panelSize.y * 0.75f + 18.0f);
    heartY = centre.y - panelSize.y * 0.32f;
    avatarTargetX = centre.x + centre.x * 0.5f;
    avatarTargetY = centre.y + panelSize.y * 0.5f;
    avatarPosition = FVec2(avatarTargetX, -50.0f);
    deltaTime = 0.01f;
    unknown2c94 = 0;
    Widget* w;
    w = AddText(FVec2(centre.x - 29.0f, centre.y - 50.0f), 1.0f, 0x24e, TRANSITION_FADE);
    w->SetFont(12);
    w->transition = FROM_TOP;
    w->SetRotation(-20.0f);
    w->SetVisible(false);
    orText = w;
    w = AddImage((Hud::Image)0x29, FVec2(centre.x, centre.y - 50.0f), -1, TRANSITION_FADE);
    w->transition = FROM_TOP;
    w->colour = 0xff693d25;
    w->SetScale(1.0f);
    w->SetVisible(false);
    orBack = w;
    w = AddText(FVec2(centre.x + centre.x / 3.0f, centre.y + panelSize.y * 0.65f), 1.0f, -1, TRANSITION_FADE);
    w->SetFont(10);
    w->transition = FROM_TOP;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetRotation(10.0f);
    otherScoreText = w;
    w = AddText(FVec2(centre.x + centre.x / 3.0f, centre.y + panelSize.y), 1.0f, 22, TRANSITION_FADE);
    w->SetFont(15);
    w->transition = FROM_TOP;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetRotation(-5.0f);
    otherText = w;
    otherPosition = FVec2(centre.x + centre.x / 3.0f, centre.y + panelSize.y * 0.65f);
    w = AddText(FVec2(centre.x - centre.x / 3.0f, centre.y + panelSize.y * 0.65f), 1.0f, -1, TRANSITION_FADE);
    w->SetFont(10);
    w->transition = FROM_TOP;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetRotation(10.0f);
    w->SetScale(0.8f);
    ownScoreText = w;
    w = AddText(FVec2(centre.x - centre.x / 3.0f, centre.y + panelSize.y), 1.0f, 24, TRANSITION_FADE);
    w->SetFont(15);
    w->transition = FROM_TOP;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetRotation(-5.0f);
    ownText = w;
    ownPosition = FVec2(centre.x - centre.x / 3.0f, centre.y + panelSize.y * 0.65f);
    w = AddText(FVec2(otherPosition.x + 175.0f, otherPosition.y - 90.0f), 1.0f, 21, TRANSITION_FADE);
    w->transition = FROM_TOP;
    w->SetFont(15);
    w->SetRotation(-10.0f);
    w->textColour = COLOUR_WHITE;
    topText = w;
    w = AddImage((Hud::Image)0x7a, FVec2(otherPosition.x + 185.0f, otherPosition.y - 40.0f), -1, TRANSITION_FADE);
    w->transition = FROM_TOP;
    w->SetRotation(-45.0f);
    w->SetScale(1.0f);
    topArrow = w;
    w = AddButton((Hud::Image)0x3d, FVec2(centre.x + panelSize.x * 0.5f - 10.0f, panelPosition.y + 10.0f), -1, TRANSITION_FADE, IMAGE_NONE);
    w->transition = FROM_TOP;
    w->SetFlag(WIDGET_BACK_BUTTON);
    w->colour = 0;
    closeButton = w;
    w = AddImage((Hud::Image)0x166, FVec2(centre.x + panelSize.x * 0.5f - 10.0f, panelPosition.y + 10.0f), -1, TRANSITION_FADE);
    w->transition = FROM_TOP;
    w->SetTextAlign(ALIGN_CENTRE);
    closeImage = w;
    w = AddImage((Hud::Image)0x29, FVec2(centre.x + panelSize.x * 0.5f - 10.0f, panelPosition.y + 10.0f), -1, TRANSITION_FADE);
    w->transition = FROM_TOP;
    w->colour = 0xffeba95b;
    w->SetFlag(WIDGET_PIE_CHART);
    w->SetFlag(WIDGET_IMAGE, false);
    w->SetScale(1.0f);
    timeChart = w;
    w = AddImage((Hud::Image)0x29, FVec2(centre.x + panelSize.x * 0.5f - 10.0f, panelPosition.y + 10.0f), -1, TRANSITION_FADE);
    w->transition = FROM_TOP;
    w->colour = 0xff693d25;
    w->SetFlag(WIDGET_PIE_CHART);
    w->SetFlag(WIDGET_IMAGE, false);
    w->SetScale(1.1f);
    timeChartBack = w;
    unknown2d20 = 1.0f;
    unknown2d24 = 1;
    w = AddBox(FVec2(centre.x, heartY + 100.0f), FVec2(0, 0), "", TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x165);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->SetVisible(false);
    w->colour = BUY_COLOUR;
    w->transition = FROM_TOP;
    w->SetFont(12);
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->align = ALIGN_CENTRE;
    w->SetText(0x134);
    buyButton = w;
    w->SetSize(FVec2(w->textSize.x + 30.0f, w->textSize.y + 40.0f));
    unknown2d1c = 0;
    w = AddText(FVec2(centre.x + 60.0f, heartY), 1.0f, -1, TRANSITION_FADE);
    w->SetFont(13);
    w->transition = FROM_TOP;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetRotation(0);
    heartCountText = w;
    w = AddImage((Hud::Image)0x74, FVec2(centre.x - 40.0f, heartY), -1, TRANSITION_FADE);
    w->transition = FROM_TOP;
    heartImage = w;
    w = AddBox(FVec2(centre.x, heartY + 100.0f), FVec2(0, 0), "", TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x165);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->transition = FROM_TOP;
    w->align = ALIGN_CENTRE;
    w->sound = 1;
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetFont(12);
    w->SetText(0x134);
    continueButton = w;
    w->SetSize(FVec2(w->textSize.x + 30.0f, w->textSize.y + 40.0f));
    w = AddImage((Hud::Image)0x2f, FVec2(0, 0), -1, TRANSITION_FADE);
    w->transition = FROM_TOP;
    continueIcon.widget = w;
    continueIcon.parent = continueButton;
    w = AddImage((Hud::Image)0x13, FVec2(centre.x, heartY), -1, TRANSITION_FADE);
    w->transition = FROM_TOP;
    w->SetScale(15.0f);
    heartGlow = w;
    w = AddBox(FVec2(panelPosition.x, panelPosition.y), FVec2(panelSize.x, panelSize.y), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x4);
    w->transition = FROM_TOP;
    panel = w;
    w = AddImage((Hud::Image)0x187, FVec2(centre.x, heartY), -1, TRANSITION_FADE);
    w->transition = FROM_TOP;
    w->SetVisible(false);
    advertImage = w;
    w = AddBox(FVec2(centre.x + 40.0f, heartY + 100.0f), FVec2(0, 0), "", TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x165);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->transition = FROM_TOP;
    w->align = ALIGN_CENTRE;
    w->sound = 1;
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetFont(12);
    w->SetText(0x134);
    w->SetVisible(false);
    advertButton = w;
    w->SetSize(FVec2(continueButton->textSize.x + 30.0f, continueButton->textSize.y + 40.0f));
    w = AddImage((Hud::Image)0x2f, FVec2(0, 0), -1, TRANSITION_FADE);
    w->transition = FROM_TOP;
    w->SetVisible(false);
    advertIcon.widget = w;
    advertIcon.parent = continueButton;
    w = AddImage((Hud::Image)0x13, FVec2(centre.x + 40.0f, heartY), -1, TRANSITION_FADE);
    w->transition = FROM_TOP;
    w->SetScale(15.0f);
    w->SetVisible(false);
    advertGlow = w;
    w = AddBox(FVec2(panelPosition.x * 1.6f, panelPosition.y), FVec2(panelSize.x, panelSize.y), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x4);
    w->transition = FROM_TOP;
    w->SetVisible(false);
    advertPanel = w;
    stash.Init(this, 10.0f, 0, TRANSITION_FROM_TOP);
    purchasing = false;
    confirming = false;
    strcpy(name, "continue");
    friendIndex = 0;
    friendCount = 0;
    leaderboards = LeaderboardManager::GetLeaderboardManager();
}

}
