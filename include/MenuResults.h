#pragma once
#include "DailyPlayTime.h"
#include "Leaderboard.h"
#include "MenuDailyPrize.h"
#include "MenuNagPage.h"

namespace Resource {
void FacebookSetBragSuccess(bool success);
bool FacebookGetBragSuccess();
void FacebookBrag(char* message);
bool AdvertIsReady(int kind);
bool AdvertGetReward(int kind);
void AdvertShowAdvert(int kind);
}

namespace Menu {

/** Opens an announcement, unless something is already open above the page. Returns whether it did. */
static inline bool ShowNag(int kind, int textId, int lowerTextId, int buttonCount, bool hasText, int firstTextId, int firstImage, int titleId) {
    if (!AppMain::g_pNagPage->active && !GetPage(1)) {
        AppMain::g_pNagPage->Setup(kind, textId, lowerTextId, buttonCount, hasText, firstTextId, (Hud::Image)firstImage, titleId, (Hud::Image)0, 0);
        PushPage(AppMain::g_pNagPage, 1, true);
        return true;
    }
    return false;
}

static inline void SetCounter(int counter, int value) {
    AppMain::g_playerState.stats[counter] = value;
    AppMain::g_playerState.dirty = true;
}

/** How often something has to happen until it is announced again: 10, then 25, then 50 times. */
static inline void RaiseLimit(int counter) {
    if (AppMain::g_playerState.stats[counter] == 10)
        SetCounter(counter, 25);
    else if (AppMain::g_playerState.stats[counter] == 25)
        SetCounter(counter, 50);
    else
        SetCounter(counter, 10);
}

/** The page after a run: the way to the next run, the missions, the stickers and the shop. It also decides which announcement
    to show (NagPage). */
struct Results : Page {
    enum { BUTTON_RESTART, BUTTON_MISSIONS, BUTTON_STICKERS, BUTTON_SHOP, BUTTON_PLAY, BUTTONS };
    enum Mode { MODE_BUTTONS, MODE_MISSIONS };

    int frames;                  /* 0x44: since the page was opened */
    AttachedWidget badges[3];    /* 0x48: "new" at the stickers, "complete" at the stickers, and at the missions */
    Widget* buttonShadow;        /* 0x90 */
    Widget* buttons[BUTTONS];    /* 0x94 */
    Widget* buttonImages[BUTTONS];  /* 0xa8 */
    Widget* buttonTexts[3];      /* 0xbc */
    UNKNOWN(0xc8, 0xd0);
    AttachedWidget playImage;    /* 0xd0: turns in a few pictures */
    float playImageTime;         /* 0xe8 */
    DailyPrizePage dailyPrize;   /* 0xec */
    DailyPrizePageInfo dailyInfo;  /* 0x6ac */
    Widget* dailyButton;         /* 0xb3c */
    Widget* dailyImage;          /* 0xb40 */
    Widget* lbp3Button;          /* 0xb44: tells about LittleBigPlanet 3 */
    Widget* lbp3Image;           /* 0xb48 */
    Widget* advertImage;         /* 0xb4c: a free lucky chest for watching an advert */
    Widget* advertButton;        /* 0xb50 */
    Widget* advertText;          /* 0xb54 */
    Widget* bragButton;          /* 0xb58: shares the score on Facebook */
    Widget* bragText;            /* 0xb5c */
    Widget* bragImage;           /* 0xb60 */
    int unknownB64;              /* 0xb64 */
    bool unknownB68;             /* 0xb68 */
    float bragTime;              /* 0xb6c, for its wobble */
    bool hasFacebook;            /* 0xb70 */
    bool canPublish;             /* 0xb71 */
    float facebookTimer;         /* 0xb74 */
    char unknownB78[0x48];       /* 0xb78, a text */
    bool unknownBc0;             /* 0xbc0: false if no mission was done, true after the finished missions were shown */
    UNKNOWN(0xbc1, 0xbc4);
    int score;                   /* 0xbc4: of the run; Game::UpdateFrame sets it */
    char scoreString[0x10];      /* 0xbc8 */
    int unknownBd8;              /* 0xbd8 */
    UNKNOWN(0xbdc, 0xbe0);
    int unknownBe0;              /* 0xbe0 */
    int unknownBe4;              /* 0xbe4 */
    Purchase purchase;           /* 0xbe8 */
    MissionWidgets missions;     /* 0xd44 */
    Widget* shade;               /* 0x1884: behind the missions */
    StashWidgets stash;          /* 0x1888 */
    int mode;                    /* 0x18d8, Mode */
    AttachedWidget closeButton;  /* 0x18dc: of the missions */
    bool closing;                /* 0x18f4 */
    bool nagsChecked;            /* 0x18f5 */
    bool canBuyCostume;          /* 0x18f6: enough bubbles for a costume that is not owned yet */
    bool canBuyUpgrade;          /* 0x18f7 */
    NagPage* nag;                /* 0x18f8 */
    bool nagPurchased;           /* 0x18fc, probably */
    RewardPage reward;           /* 0x1900 */
    float advertTimer;           /* 0x1c80 */
    float advertTextTime;        /* 0x1c84 */
    LeaderboardManager* leaderboards;  /* 0x1c88 */
    Widget* updatingImage;       /* 0x1c8c: turns while the leaderboard is loading */
    float updatingAngle;         /* 0x1c90 */
    bool unknown1c94;            /* 0x1c94 */

    Results();
    virtual void OnBeginEnter();
    virtual int OnUpdate(float deltaTime);
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer);
    virtual void OnRelease(Widget* widget);
    virtual void InitAllDynamicText();
    void ShowMissions();
    void SetButtonsPageWidgetsVisible(bool visible);
    void UpdateNagStats();
    void CheckNagStats();
    void CheckNagStatsShowOnce();
    void SendAnalytics();

    void CheckFacebook() {
        hasFacebook = Resource::FacebookHasConnection();
        canPublish = Resource::FacebookHasPublishPermissions();
        stash.extraMultiplier = canPublish ? 5 : 0;
    }
    void HideBrag() {
        bragButton->SetVisible(false);
        bragText->SetVisible(false);
        bragImage->SetVisible(false);
    }
    /** For a pack of bubbles, because there were too few for skipping a mission. */
    void StartPurchase() {
        purchase.bubbles = missions.productBubbles;
        purchase.oldHearts = 0;
        purchase.hearts = 0;
        purchase.specialImage = 0xffff;
        purchase.special = -1;
        purchase.productId = missions.productId;
        PushPage(&purchase, 0, true);
    }
    void UpdateBragText() {
        if (canPublish == true)
            bragText->SetText(0xce);
        else
            bragText->SetText(0x29d);
    }
};

inline Results::Results() {
    float centreX = AppMain::GetLogicalWidth() * 0.5f;
    float centreY = AppMain::GetLogicalHeight() * 0.5f;
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    bragTime = 0;
    unknownB64 = 0;
    stash.Init(this, 10.0f, 0, TRANSITION_FROM_TOP);
    Widget* w;
    for (int i = 0; i < 3; i++) {
        w = AddImage((Hud::Image)0xc0, FVec2(21200.0f, 200.0f), -1, TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        w->SetVisible(false);
        badges[i].widget = w;
        badges[i].offset.x = 45.0f;
        badges[i].offset.y = -45.0f;
    }
    badges[1].widget->SetImage((Hud::Image)0xbf);
    strcpy(unknownB78, "0");
    nag = 0;
    unknownBd8 = 0;

    w = AddImage((Hud::Image)0x63, FVec2(0, 0), -1, TRANSITION_FADE);
    buttonImages[0] = w;
    w = AddText(FVec2(0, 0), 1.0f, 0x1, TRANSITION_FADE);
    w->SetRotation(-10.0f);
    w->SetFont(0x15);
    buttonTexts[0] = w;
    w = AddImage((Hud::Image)0x64, FVec2(0, 0), -1, TRANSITION_FADE);
    buttonImages[1] = w;
    w = AddText(FVec2(0, 0), 1.0f, 0xa7, TRANSITION_FADE);
    w->SetRotation(-10.0f);
    w->SetFont(0x15);
    buttonTexts[1] = w;
    w = AddImage((Hud::Image)0x66, FVec2(0, 0), -1, TRANSITION_FADE);
    buttonImages[2] = w;
    w = AddText(FVec2(0, 0), 1.0f, 0xa6, TRANSITION_FADE);
    w->SetRotation(-10.0f);
    w->SetFont(0x15);
    buttonTexts[2] = w;
    w = AddImage((Hud::Image)0x91, FVec2(0, 0), -1, TRANSITION_FADE);
    buttonImages[3] = w;
    w = AddImage((Hud::Image)0x90, FVec2(0, 0), -1, TRANSITION_FADE);
    buttonImages[4] = w;

    float middle = width - 110.0f - 114.0f;
    float x = middle - 130.0f;
    float y = centreY - 35.0f;
    for (int i = 0; i < BUTTONS; i++) {
        if (i == BUTTON_SHOP) {
            w = AddBox(FVec2(x, y), FVec2(373.0f, 114.0f), "", TRANSITION_FADE);
            w->SetBorder((Hud::Image)0x77, 42.0f);
            w->SetFlag(WIDGET_TOUCH_BOX);
            w->colour = Colour(COLOUR_SPECIAL);
            buttons[BUTTON_SHOP] = w;
        } else if (i == BUTTON_PLAY) {
            w = AddBox(FVec2(x, y), FVec2(373.0f, 114.0f), "", TRANSITION_FADE);
            w->SetBorder((Hud::Image)0x77, 42.0f);
            w->SetFlag(WIDGET_TOUCH_BOX);
            w->colour = Colour(COLOUR_BLUE);
            buttons[BUTTON_PLAY] = w;
        } else {
            w = AddBox(FVec2(x, y - 7.0f), FVec2(118.0f, 118.0f), "", TRANSITION_FADE);
            w->SetBorder((Hud::Image)0x77, 42.0f);
            w->SetFlag(WIDGET_TOUCH_BOX);
            w->colour = Colour(COLOUR_BLUE);
            buttons[i] = w;
        }
        buttons[i]->textPlacement = TEXT_CENTRE;
        buttons[i]->SetTextAlign(ALIGN_CENTRE);
        buttons[i]->align = ALIGN_CENTRE;
        buttons[i]->sound = 1;
        if (i == BUTTON_STICKERS) {
            w = AddImage((Hud::Image)0x71, FVec2(middle, y + 70.0f), -1, TRANSITION_FADE);
            w->align = ALIGN_CENTRE;
            buttonShadow = w;
        }
        if (i <= BUTTON_STICKERS) {
            buttonImages[i]->SetPosition(FVec2(buttons[i]->position.x + 0.0f, buttons[i]->position.y - 5.0f));
            buttonTexts[i]->SetPosition(FVec2(buttons[i]->position.x + 0.0f, buttons[i]->position.y + 55.0f));
        }
        if (i <= 1) {
            x += 130.0f;
        } else if (i == 2) {
            y += 141.0f;
            x = middle;
        } else {
            y += 125.0f;
        }
    }
    buttonImages[3]->SetPosition(FVec2(buttons[BUTTON_SHOP]->position.x - 120.0f, buttons[BUTTON_SHOP]->position.y - 5.0f));
    buttonImages[4]->SetPosition(FVec2(buttons[BUTTON_PLAY]->position.x - 120.0f, buttons[BUTTON_PLAY]->position.y - 5.0f));
    for (int i = 0; i < 3; i++) {
        buttonImages[i]->align = ALIGN_CENTRE;
        buttonTexts[i]->SetTextAlign(ALIGN_CENTRE);
    }

    w = AddImage((Hud::Image)0x185, FVec2(stash.bubbleBox->position.x + stash.bubbleBox->size.x + 100.0f, stash.bubbleBox->position.y + stash.bubbleBox->size.y - 50.0f), -1, TRANSITION_FADE);
    w->transition = TRANSITION_FROM_TOP;
    dailyImage = w;
    w = AddBox(FVec2(100.0f, 50.0f), FVec2(93.0f, 93.0f), "", TRANSITION_FROM_TOP);
    w->SetBorder((Hud::Image)0x77, 42.0f);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->colour = Colour(COLOUR_BLUE);
    dailyButton = w;
    w = AddImage((Hud::Image)0x188, FVec2(57.0f, -60.0f), -1, TRANSITION_FADE);
    w->transition = TRANSITION_FROM_TOP;
    lbp3Image = w;
    w = AddBox(FVec2(10.0f, 40.0f), FVec2(93.0f, 93.0f), "", TRANSITION_FROM_TOP);
    w->SetBorder((Hud::Image)0x77, 42.0f);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->colour = Colour(COLOUR_SPECIAL);
    lbp3Button = w;
    w = AddText(FVec2(30.0f, -60.0f), 1.0f, 0xe, TRANSITION_FROM_TOP);
    w->SetRotation(-10.0f);
    w->SetVisible(false);
    advertText = w;
    w = AddImage((Hud::Image)0x176, FVec2(10.0f, -60.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->SetScale(0.5f);
    w->transition = TRANSITION_FROM_TOP;
    advertImage = w;
    w = AddBox(FVec2(57.0f, -60.0f), FVec2(93.0f, 93.0f), "", TRANSITION_FROM_TOP);
    w->SetBorder((Hud::Image)0x77, 42.0f);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->colour = Colour(COLOUR_BLUE);
    w->SetVisible(false);
    advertButton = w;
    buttons[BUTTON_SHOP]->SetText(0xa5);
    w = buttons[BUTTON_SHOP];
    w->SetTextAlign(ALIGN_CENTRE_Y);
    w->SetFont(0xd);
    w->UpdateBounds();
    buttons[BUTTON_SHOP]->textOffset.x = 120.0f;
    buttons[BUTTON_PLAY]->SetText(0x9);
    w = buttons[BUTTON_PLAY];
    w->SetTextAlign(ALIGN_CENTRE_Y);
    w->SetFont(0xd);
    w->UpdateBounds();
    buttons[BUTTON_PLAY]->textOffset.x = 120.0f;
    buttons[BUTTON_RESTART]->SetFlag(WIDGET_BACK_BUTTON);
    closeButton.widget = AddButton((Hud::Image)0x3d, FVec2(0, 0), -1, TRANSITION_FADE, IMAGE_NONE);
    closeButton.widget->textPlacement = TEXT_CENTRE;
    closeButton.widget->SetTextAlign(ALIGN_CENTRE);
    closeButton.widget->align = ALIGN_CENTRE;
    closeButton.widget->SetImage((Hud::Image)0x3e, 1);
    closeButton.widget->sound = 2;
    closeButton.widget->SetFlag(WIDGET_BACK_BUTTON);
    closeButton.widget->SetVisible(false);

    playImage.widget = AddImage((Hud::Image)0x2c, FVec2(0, 0), -1, TRANSITION_FADE);
    playImage.parent = buttons[BUTTON_PLAY];
    playImage.Update();
    unknownBe0 = 0;
    unknownBe4 = 0;
    missions.Init(this, centreX - 320.0f, 32.0f, true, TRANSITION_FROM_TOP | TRANSITION_WHOLE_SCREEN, 0);
    w = AddBox(FVec2(centreX, centreY), FVec2(width + 200.0f, height + 200.0f), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0xc);
    w->align = ALIGN_CENTRE;
    w->SetVisible(false);
    w->colour = 0;
    shade = w;
    badges[0].parent = buttons[BUTTON_STICKERS];
    badges[1].parent = buttons[BUTTON_STICKERS];
    badges[2].parent = buttons[BUTTON_MISSIONS];
    playImageTime = 0;
    updatingAngle = 0;
    w = AddImage((Hud::Image)0x192, FVec2(35.0f, height - 83.0f), -1, TRANSITION_FADE);
    w->SetScale(0.35f);
    w->SetVisible(false);
    updatingImage = w;
    w = AddButton((Hud::Image)0x38, FVec2(60.0f, height - 60.0f), -1, TRANSITION_FADE, IMAGE_NONE);
    w->SetImage((Hud::Image)0x38, 1);
    w->sound = 1;
    w->SetScale(0.8f);
    bragButton = w;
    w = AddText(FVec2(120.0f, height - 120.0f), 1.0f, 0xce, TRANSITION_FADE);
    w->SetRotation(10.0f);
    w->SetFont(0x11);
    bragText = w;
    w = AddImage((Hud::Image)0x7a, FVec2(135.0f, height - 70.0f), -1, TRANSITION_FADE);
    w->SetRotation(-30.0f);
    bragImage = w;
    facebookTimer = 0;
    advertTimer = 2.0f;
    Resource::FacebookSetBragSuccess(false);
    CheckFacebook();
    UpdateBragText();
    nagsChecked = false;
    strcpy(name, "results");
    leaderboards = LeaderboardManager::GetLeaderboardManager();
}

}
