#pragma once
#include "MenuOptionsPage.h"
#include "MenuResults.h"
#include "Texture.h"
#include <math.h>

namespace Resource {
Texture* LoadTexture(const char* path, bool unknown1, bool unknown2);
}

namespace AppMain {
extern float g_frameDeltaTime;
extern FreeTypeFont* g_pTrueTypeFont[];
extern int g_trueTypeFontSize[];

inline bool FacebookHasConnection() {
    if (g_pCurrentScreen && g_pCurrentScreen == g_pGame && g_pGame->world)
        return g_pGame->world->FacebookHasConnection();
    return false;
}
inline void SetPostRaceScreenActive(bool active) {
    if (IsGameScreen())
        g_pGame->SetPostRaceScreenActive(active);
}
inline void SetIntroScreenActive(bool active) {
    if (IsGameScreen())
        g_pGame->SetIntroScreenActive(active);
}
inline void SetGameStart(bool start) {
    if (IsGameScreen())
        g_pGame->SetGameStart(start);
}
}

namespace Menu {

/** The page before a run: "touch to start", the menu, the missions, the leaderboard and what the player has achieved. */
struct IntroScreen : Page {
    enum IntroState { STATE_NONE = -1, STATE_START, STATE_BUTTONS, STATE_MISSIONS };
    enum { BUTTON_OPTIONS, BUTTON_MISSIONS, BUTTON_STICKERS, BUTTON_SHOP, BUTTON_PLAY, BUTTON_BACK, BUTTONS };

    /** The panel on the right: the leaderboard, and below it five things that each raise the score multiplier by 5. */
    struct PlayerProgress {
        enum { MAX_ENTRIES = 109, ROWS = 4 };
        enum { ROW_COSTUMES, ROW_STICKERS, ROW_UPGRADES, ROW_LEVEL };
        struct Row {
            Widget* image;           /* 0x0 */
            Widget* text;            /* 0x4 */
            Widget* countText;       /* 0x8 */
            Widget* totalText;       /* 0xc */
            Widget* bonusImage;      /* 0x10: what it gives */
            Widget* back;            /* 0x14 */
            Widget* starBack;        /* 0x18 */
            Widget* starImages[3];   /* 0x1c: empty, and two that blink when it is done */
            Widget* touchBox;        /* 0x28 */
        };

        Widget* titleText;           /* 0x0 */
        Widget* topLine;             /* 0x4 */
        Widget* listBox;             /* 0x8 */
        Widget* bottomLine;          /* 0xc */
        Row rows[ROWS];              /* 0x10 */
        Widget* background;          /* 0xc0 */
        Row facebook;                /* 0xc4 */
        Widget* updatingImage;       /* 0xf0: turns while the leaderboard is loading */
        float updatingAngle;         /* 0xf4 */
        bool dragging;               /* 0xf8: the leaderboard is being scrolled */
        bool visible;                /* 0xf9 */
        bool unknownFa, unknownFb;   /* 0xfa */
        float nameScroll[MAX_ENTRIES];   /* 0xfc: long names glide to and fro */
        float scoreScroll[MAX_ENTRIES];  /* 0x2b0 */
        bool nameReturns[MAX_ENTRIES];   /* 0x464 */
        bool scoreReturns[MAX_ENTRIES];  /* 0x4d1 */
        char* countStrings[ROWS];    /* 0x540 */
        char* totalStrings[ROWS];    /* 0x550 */
        float parts[ROWS];           /* 0x560: how much of each row is done, 0 to 1 */
        Texture* starTexture;        /* 0x570 */
        bool openMissions;           /* 0x574 */
        float idleTime;              /* 0x578: after six seconds the leaderboard scrolls by itself */
        bool scrollsBack;            /* 0x57c */
        UNKNOWN(0x580, 0x1f48);
        LeaderboardManager* leaderboards;  /* 0x1f48 */
        float moreAbove, moreBelow;  /* 0x1f4c: how visible the arrows are */
        bool unknown1f54;            /* 0x1f54 */
        float waveTime;              /* 0x1f58, of the arrows; never set to 0 */
        UNKNOWN(0x1f5c, 0x1f60);
        int unknown1f60;             /* 0x1f60 */
        FreeTypeFont* unknownFont;   /* 0x1f64 */
        FreeTypeFont* listFont;      /* 0x1f68 */
        float starScale;             /* 0x1f6c */
        float imageScale;            /* 0x1f70 */
        float blinkTime;             /* 0x1f74 */
        bool blink;                  /* 0x1f78 */
        bool hasFacebook;            /* 0x1f79 */
        bool canPublish;             /* 0x1f7a */
        float facebookTimer;         /* 0x1f7c */
        FVec2 scroll;                /* 0x1f80 */
        bool loggingIn;              /* 0x1f88 */
        bool askedToPublish;         /* 0x1f89 */
        char scoreString[0x22];      /* 0x1f8a */

        PlayerProgress() {
            blinkTime = 0;
            blink = true;
            openMissions = false;
            scrollsBack = false;
            moreAbove = 0;
            moreBelow = 0;
            dragging = false;
            visible = false;
            unknownFa = false;
            unknownFb = false;
            updatingAngle = 0;
            parts[ROW_COSTUMES] = 0;
            parts[ROW_STICKERS] = 0;
            parts[ROW_UPGRADES] = 0;
            parts[ROW_LEVEL] = 0;
            unknown1f54 = true;
            idleTime = 0;
            scroll.y = 0;
            scroll.x = 0;
            starScale = 0.54f;
            imageScale = 0.35f;
            unknownFont = AppMain::g_pTrueTypeFont[9];
            listFont = AppMain::g_pTrueTypeFont[21];
            countStrings[ROW_COSTUMES] = new char[5];
            countStrings[ROW_STICKERS] = new char[5];
            countStrings[ROW_UPGRADES] = new char[5];
            countStrings[ROW_LEVEL] = new char[7];
            totalStrings[ROW_COSTUMES] = new char[5];
            totalStrings[ROW_STICKERS] = new char[5];
            totalStrings[ROW_UPGRADES] = new char[5];
            totalStrings[ROW_LEVEL] = new char[7];
            starTexture = Resource::LoadTexture("Textures/star_filled", false, false);
        }
        ~PlayerProgress() {
            for (int i = 0; i < ROWS; i++) {
                if (countStrings[i]) {
                    delete[] countStrings[i];
                    countStrings[i] = 0;
                }
            }
            for (int i = 0; i < ROWS; i++) {
                if (totalStrings[i]) {
                    delete[] totalStrings[i];
                    totalStrings[i] = 0;
                }
            }
            if (starTexture) {
                delete starTexture;
                starTexture = 0;
            }
        }
        void SetVisible(bool newVisible);
        void UpdatePressedWidget(const Widget* pressed);
        /** The original repeated this in three functions, or forced it into them: it is too big for the compiler to do that on
            its own. */
        __attribute__((always_inline)) void UpdateFacebookRow(bool done) {
            if (done) {
                facebook.text->SetText(0x233);
                Widget* image = facebook.bonusImage;
                image->SetImage((Hud::Image)1);
                image->SetScale(1.0f);
                facebook.touchBox->SetFlag(WIDGET_TOUCH_BOX, false);
                facebook.touchBox->SetEnabled(false);
            } else {
                facebook.text->SetText(0x287);
                Widget* image = facebook.bonusImage;
                image->SetImage((Hud::Image)0x38);
                image->SetScale(imageScale);
                facebook.touchBox->SetFlag(WIDGET_TOUCH_BOX);
                facebook.touchBox->SetEnabled(true);
            }
        }
    };

    PlayerProgress progress;     /* 0x44 */
    Widget* anchor;              /* 0x1ff0: an empty picture that the buttons move and grow with */
    AttachedWidget shadows[2];   /* 0x1ff4 */
    AttachedWidget buttons[BUTTONS];  /* 0x2024 */
    AttachedWidget images[3];    /* 0x20b4: on the first three buttons */
    AttachedWidget texts[3];     /* 0x20fc */
    AttachedWidget shopImage;    /* 0x2144 */
    AttachedWidget playImage;    /* 0x215c */
    AttachedWidget playArrow;    /* 0x2174: turns in a few pictures */
    float playArrowTime;         /* 0x218c */
    Widget* startText;           /* 0x2190 */
    AttachedWidget badges[3];    /* 0x2194: "new" and "complete" at the stickers, and one at the missions */
    bool runAgainMode;           /* 0x21dc: the player chose "again" after a run, so the next one starts at once */
    bool backPressed;            /* 0x21dd */
    FVec2 backOffset;            /* 0x21e0 */
    float logoTime;              /* 0x21e8 */
    int settleFrames;            /* 0x21ec */
    Widget* logo;                /* 0x21f0 */
    Widget* menuButton;          /* 0x21f4 */
    Widget* dailyButton;         /* 0x21f8 */
    Widget* dailyImage;          /* 0x21fc */
    Widget* lbp3Button;          /* 0x2200: tells about LittleBigPlanet 3 */
    Widget* lbp3Image;           /* 0x2204 */
    Widget* advertImage;         /* 0x2208: a free lucky chest for watching an advert */
    Widget* advertButton;        /* 0x220c */
    Widget* advertText;          /* 0x2210 */
    StashWidgets stash;          /* 0x2214 */
    int state;                   /* 0x2264, IntroState */
    u32 noInternetTime;          /* 0x2268: when that was last said */
    bool touched;                /* 0x226c: a touch that isn't on the leaderboard */
    bool panelTouched;           /* 0x226d */
    float logoX;                 /* 0x2270: where the logo glides to */
    float logoScale;             /* 0x2274 */
    float startTextY;            /* 0x2278 */
    FVec2 hiddenPosition;        /* 0x227c */
    FVec2 panelPosition;         /* 0x2284 */
    FVec2 panelSize;             /* 0x228c */
    MissionWidgets missions;     /* 0x2294 */
    Purchase purchase;           /* 0x2dd4 */
    MenuOptions options;         /* 0x2f30 */
    DailyPrizePage dailyPrize;   /* 0x3320 */
    DailyPrizePageInfo dailyInfo;  /* 0x38e0 */
    float shown;                 /* 0x3d70: of the panel, 0 to 1 */
    bool wasTouched;             /* 0x3d74 */
    bool menuKnown;              /* 0x3d75: the first tutorial is over */
    bool hasLevel;               /* 0x3d76: at least one mission level is done */
    bool missionsOnly;           /* 0x3d77: back from the missions leads to the start */
    bool unknown3d78;            /* 0x3d78 */
    float advertTextTime;        /* 0x3d7c */
    float advertTimer;           /* 0x3d80 */

    IntroScreen();
    virtual void OnBeginEnter();
    virtual void OnBeginExit();
    virtual int OnUpdate(float deltaTime);
    virtual void OnRender(PrimitiveBuffer* buffer);
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer);
    virtual void OnRelease(Widget* widget);
    virtual void InitAllDynamicText();
    void SetupProgressBox();
    void SetState(IntroState newState);
    void SetButtonsPageWidgetsVisible(bool visible);
    void UpdateProgressStats();

    bool HasProgress() { return menuKnown && hasLevel; }
    void CheckFacebook(bool connected) {
        progress.hasFacebook = connected;
        progress.canPublish = Resource::FacebookHasPublishPermissions();
        stash.extraMultiplier = progress.canPublish ? 5 : 0;
    }
    /** For a pack of bubbles, because there were too few for skipping a mission. */
    void StartPurchase() {
        Page* page = &purchase;
        purchase.bubbles = missions.productBubbles;
        purchase.oldHearts = 0;
        purchase.hearts = 0;
        purchase.specialImage = 0xffff;
        purchase.special = -1;
        purchase.productId = missions.productId;
        PushPage(page, 0, true);
    }
};

inline IntroScreen::IntroScreen() {
    float centreX = AppMain::GetLogicalWidth() * 0.5f;
    float centreY = AppMain::GetLogicalHeight() * 0.5f;
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    stash.Init(this, 10.0f, 0, TRANSITION_FROM_TOP);
    Widget* w = AddImage(IMAGE_NONE, FVec2(0, 0), -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    anchor = w;
    w = AddText(FVec2(centreX + centreX / -2.5f, height - 50.0f), 1.0f, 0x3, TRANSITION_FADE);
    w->SetFont(7);
    w->SetTextAlign(ALIGN_CENTRE);
    startText = w;
    for (int i = 0; i < 3; i++) {
        w = AddImage((Hud::Image)0xc0, FVec2(200.0f, 200.0f), -1, TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        w->SetVisible(false);
        badges[i].widget = w;
        badges[i].offset.x = 45.0f;
        badges[i].offset.y = -45.0f;
    }
    badges[1].widget->SetImage((Hud::Image)0xbf);

    w = AddBox(FVec2(width - 198.0f, 68.0f), FVec2(373.0f, 114.0f), " ", TRANSITION_FADE);
    w->SetText(0x2);
    w->align = ALIGN_CENTRE;
    w->SetBorder((Hud::Image)0x77, 42.0f);
    w->SetFlag(WIDGET_TOUCH_BOX);
    menuButton = w;
    menuButton->colour = Colour(COLOUR_BLUE);
    menuButton->SetAnchor(ANCHOR_RIGHT);
    menuButton->textPlacement = TEXT_CENTRE;
    menuButton->SetTextAlign(ALIGN_CENTRE);
    menuButton->SetFont(0xd);
    menuButton->sound = 1;
    logoX = centreX + centreX / -3.0f;
    logoScale = 0.9f;
    logo = AddImage((Hud::Image)0x25, FVec2(centreX + centreX / -3.0f, centreY - 10.0f), -1, TRANSITION_FADE);
    logo->SetAnchor(ANCHOR_CENTRE_X);
    logo->SetRotation(-20.0f);
    logo->SetVisible(true);
    logoTime = 0;
    runAgainMode = false;

    w = AddImage((Hud::Image)0x64, FVec2(0, 0), -1, TRANSITION_FADE);
    images[1].widget = w;
    w = AddText(FVec2(0, 0), 1.0f, 0xa7, TRANSITION_FADE);
    w->SetRotation(-10.0f);
    w->SetFont(0x15);
    texts[1].widget = w;
    w = AddImage((Hud::Image)0x66, FVec2(0, 0), -1, TRANSITION_FADE);
    images[2].widget = w;
    w = AddText(FVec2(0, 0), 1.0f, 0xa6, TRANSITION_FADE);
    w->SetRotation(-10.0f);
    w->SetFont(0x15);
    texts[2].widget = w;
    w = AddImage((Hud::Image)0x65, FVec2(0, 0), -1, TRANSITION_FADE);
    images[0].widget = w;
    w = AddText(FVec2(0, 0), 1.0f, 0xa8, TRANSITION_FADE);
    w->SetRotation(-10.0f);
    w->SetFont(0x15);
    texts[0].widget = w;
    w = AddImage((Hud::Image)0x91, FVec2(0, 0), -1, TRANSITION_FADE);
    shopImage.widget = w;
    w = AddImage((Hud::Image)0x90, FVec2(0, 0), -1, TRANSITION_FADE);
    playImage.widget = w;
    unknown3d78 = false;

    float y = -140.0f;
    float x = -130.0f;
    for (int i = 0; i < BUTTONS; i++) {
        if (i == BUTTON_SHOP) {
            w = AddBox(FVec2(0, 0), FVec2(373.0f, 114.0f), "", TRANSITION_FADE);
            w->SetBorder((Hud::Image)0x77, 42.0f);
            w->SetFlag(WIDGET_TOUCH_BOX);
            w->colour = Colour(COLOUR_SPECIAL);
            buttons[i].widget = w;
        } else if (i == BUTTON_PLAY) {
            w = AddBox(FVec2(0, 0), FVec2(373.0f, 114.0f), "", TRANSITION_FADE);
            w->SetBorder((Hud::Image)0x77, 42.0f);
            w->SetFlag(WIDGET_TOUCH_BOX);
            w->colour = Colour(COLOUR_BLUE);
            buttons[i].widget = w;
        } else if (i == BUTTON_BACK) {
            w = AddButton(IMAGE_NONE, FVec2(0, 0), -1, TRANSITION_FADE, IMAGE_NONE);
            w->SetFlag(WIDGET_BACK_BUTTON);
            buttons[i].widget = w;
        } else {
            w = AddBox(FVec2(0, 0), FVec2(118.0f, 118.0f), "", TRANSITION_FADE);
            w->SetBorder((Hud::Image)0x77, 42.0f);
            w->SetFlag(WIDGET_TOUCH_BOX);
            w->colour = Colour(COLOUR_SPECIAL);
            buttons[i].widget = w;
        }
        buttons[i].offset = FVec2(x, y);
        buttons[i].widget->textPlacement = TEXT_CENTRE;
        buttons[i].widget->SetTextAlign(ALIGN_CENTRE);
        buttons[i].widget->align = ALIGN_CENTRE;
        buttons[i].widget->SetFont(0xd);
        buttons[i].widget->sound = 1;
        if (i <= BUTTON_STICKERS) {
            images[i].offset = FVec2(buttons[i].offset.x + 0.0f, buttons[i].offset.y - 5.0f);
            images[i].widget->align = ALIGN_CENTRE;
            texts[i].offset = FVec2(buttons[i].offset.x + 0.0f, buttons[i].offset.y + 56.0f);
            texts[i].widget->SetTextAlign(ALIGN_CENTRE);
        }
        if (i <= 1) {
            x += 130.0f;
        } else if (i == 2) {
            x = 0.0f;
            y += 166.0f;
        } else {
            y += 136.0f;
        }
    }
    shopImage.offset = FVec2(buttons[BUTTON_SHOP].offset.x - 120.0f, buttons[BUTTON_SHOP].offset.y - 5.0f);
    playImage.offset = FVec2(buttons[BUTTON_PLAY].offset.x - 120.0f, buttons[BUTTON_PLAY].offset.y - 5.0f);
    buttons[BUTTON_BACK].widget->SetImage((Hud::Image)0x3d);
    buttons[BUTTON_BACK].widget->SetImage((Hud::Image)0x3e, 1);
    w = AddImage((Hud::Image)0x71, FVec2(0, 0), -1, TRANSITION_FADE);
    shadows[0].widget = w;
    w = AddImage((Hud::Image)0x71, FVec2(0, 0), -1, TRANSITION_FADE);
    shadows[1].widget = w;
    shadows[0].offset = FVec2(0, -222.0f);
    shadows[1].offset = FVec2(0, -57.0f);
    buttons[BUTTON_SHOP].widget->SetText(0xa5);
    buttons[BUTTON_SHOP].widget->SetTextAlign(ALIGN_CENTRE_Y);
    buttons[BUTTON_SHOP].widget->textOffset.x = 120.0f;
    buttons[BUTTON_PLAY].widget->SetText(0x9);
    buttons[BUTTON_PLAY].widget->SetTextAlign(ALIGN_CENTRE_Y);
    buttons[BUTTON_PLAY].widget->textOffset.x = 120.0f;
    buttons[BUTTON_SHOP].widget->SetFlag(WIDGET_ADDITIVE);
    w = AddImage((Hud::Image)0x2c, FVec2(0, 0), -1, TRANSITION_FADE);
    playArrow.widget = w;
    playArrow.offset = buttons[BUTTON_PLAY].offset;

    w = AddImage((Hud::Image)0x185, FVec2(stash.bubbleBox->position.x + stash.bubbleBox->size.x + 100.0f, stash.bubbleBox->position.y + stash.bubbleBox->size.y - 50.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->transition = TRANSITION_FROM_TOP;
    dailyImage = w;
    w = AddBox(FVec2(100.0f, 50.0f), FVec2(93.0f, 93.0f), "", TRANSITION_FROM_TOP);
    w->SetBorder((Hud::Image)0x77, 42.0f);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->colour = Colour(COLOUR_SPECIAL);
    w->SetVisible(false);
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
    advertText = w;
    w = AddImage((Hud::Image)0x176, FVec2(57.0f, -60.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->SetScale(0.5f);
    w->transition = TRANSITION_FROM_TOP;
    advertImage = w;
    w = AddBox(FVec2(10.0f, 40.0f), FVec2(93.0f, 93.0f), "", TRANSITION_FROM_TOP);
    w->SetBorder((Hud::Image)0x77, 42.0f);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->colour = Colour(COLOUR_SPECIAL);
    w->SetVisible(false);
    advertButton = w;
    advertTimer = 2.0f;

    panelPosition = FVec2(menuButton->position.x - 246.05f, centreY - 252.5f);
    panelSize = FVec2(423.0f, 505.0f);
    hiddenPosition = FVec2(centreX - 248.05f, centreY + 100.0f);
    anchor->SetPosition(hiddenPosition);
    anchor->SetScale(0);
    backOffset = FVec2(194.5f, -232.5f);
    buttons[BUTTON_BACK].offset = backOffset;
    missions.Init(this, centreX - 320.0f, 32.0f, true, TRANSITION_FROM_TOP | TRANSITION_WHOLE_SCREEN, 0);
    playArrow.parent = anchor;
    for (int i = 0; i < BUTTONS; i++)
        buttons[i].parent = anchor;
    for (int i = 0; i < 3; i++) {
        images[i].parent = anchor;
        texts[i].parent = anchor;
    }
    shadows[0].parent = anchor;
    shadows[0].widget->align = ALIGN_CENTRE;
    shadows[1].parent = anchor;
    shadows[1].widget->align = ALIGN_CENTRE;
    shopImage.parent = anchor;
    playImage.parent = anchor;
    badges[0].parent = buttons[BUTTON_STICKERS].widget;
    badges[1].parent = buttons[BUTTON_STICKERS].widget;
    badges[2].parent = buttons[BUTTON_MISSIONS].widget;
    shown = 0;
    wasTouched = false;
    playArrowTime = 0;
    SetupProgressBox();
    purchase.stash.SetTransition(0);
    missions.confirm.stash.SetTransition(0);
    missionsOnly = false;
    strcpy(name, "introscreen");
    progress.leaderboards = LeaderboardManager::GetLeaderboardManager();
}

}
