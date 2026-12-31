#pragma once
#include "MenuConfirmPurchase.h"

namespace Menu {

const u32 LINE_COLOUR = 0x462615;
const u32 PIE_COLOUR = 0xffb7e200;
const u32 PIE_BACK_COLOUR = 0xff693d25;
const int SKIP_TEXT = 0x147;
const Hud::Image STAR_BACK_IMAGE = (Hud::Image)0xc7;
const Hud::Image STAR_IMAGE = (Hud::Image)0xc8;
const float ROW_HEIGHT = 75.0f;

static inline bool AreAllPartsDone(const MissionInfo* mission, const MissionSlot& slot) {
    for (int part = 0; part < mission->partCount; part++)
        if (!slot.done[part])
            return false;
    return true;
}

/** A widget that moves and grows with another one. */
struct AttachedWidget {
    Widget* parent;              /* 0x0 */
    Widget* widget;              /* 0x4 */
    FVec2 offset;                /* 0x8, from the parent */
    float scale;                 /* 0x10 */
    int ticks;                   /* 0x14, for animations */

    AttachedWidget() : widget(0), scale(1.0f), ticks(0) {}
    void Update() {
        widget->SetScale(scale * parent->scale);
        widget->SetPosition(FVec2(parent->position.x + parent->scale * offset.x, parent->position.y + parent->scale * offset.y));
    }
    void Update(u32 colour) {
        Update();
        widget->textColour = colour;
        widget->colour = colour;
    }
};

/** The list of the three missions, on the pause menu, before a run and after it. After a run it also shows, one by one, the
    missions that were done. */
struct MissionWidgets {
    enum { MISSIONS = 3, MAX_STARS = 3, LEVEL_STARS = 5 };

    /** Steps of showing finished missions. */
    enum State {
        STATE_HIDDEN = -1,
        STATE_APPEAR = 0,        /**< a finished mission comes in */
        STATE_GROW = 1,          /**< the box gets taller */
        STATE_PIE = 2,           /**< the "missions complete" pie turns */
        STATE_STARS = 3,         /**< its stars fly to the mission level */
        STATE_NEXT = 4,
        STATE_NEW_MISSIONS = 5,  /**< the new list, until the player goes on */
        STATE_LEAVE = 6,
        STATE_7 = 7,
        STATE_FINISHED = 8
    };
    /** What the size of the box does. */
    enum Phase { PHASE_GROW, PHASE_BOUNCE, PHASE_SHRINK, PHASE_DONE };

    /** One mission. */
    struct ChallengeText {
        AttachedWidget text;             /* 0x0 */
        AttachedWidget progress;         /* 0x18 */
        AttachedWidget tick;             /* 0x30 */
        AttachedWidget starBacks[MAX_STARS];  /* 0x48 */
        AttachedWidget stars[MAX_STARS]; /* 0x90 */
        AttachedWidget line;             /* 0xd8, below it */
        AttachedWidget doneStamp;        /* 0xf0, "complete!", probably */
        AttachedWidget starPanel;        /* 0x108 */
        AttachedWidget skipButton;       /* 0x120; ticks is 1 while its text fades out */
        AttachedWidget skipImage;        /* 0x138 */
        bool canSkip;                    /* 0x150 */
        UNKNOWN(0x151, 0x158);
        float skipAlpha;                 /* 0x158: "skip" and the price fade in and out in turn */
        char string[0x80];               /* 0x15c */
        char progressString[0x20];       /* 0x1dc */
        char skipCostString[0x10];       /* 0x1fc */
        Page* page;                      /* 0x20c */

        void SetVisible(bool visible, u32 mission);
        void UpdateScalePosAlpha(u16 alpha);
        void SetParent(Widget* parent, Page* newPage) {
            page = newPage;
            text.parent = parent;
            progress.parent = parent;
            tick.parent = parent;
            for (int i = 0; i < MAX_STARS; i++) {
                starBacks[i].parent = parent;
                stars[i].parent = parent;
            }
            line.parent = parent;
            doneStamp.parent = parent;
            starPanel.parent = parent;
            skipButton.parent = parent;
            skipImage.parent = parent;
        }
    };

    /** The mission level with its stars. */
    struct LevelInfo {
        AttachedWidget stars[LEVEL_STARS];  /* 0x0 */
        AttachedWidget text;         /* 0x78 */
        char string[0x100];          /* 0x90 */

        void Init(Page* page, Widget* parent, u32 transition);
        void SetLevel(u32 level, u32 starCount);
        void SetVisible(bool visible) {
            text.widget->SetVisible(visible);
            for (int i = 0; i < LEVEL_STARS; i++)
                stars[i].widget->SetVisible(visible);
        }
        void UpdateScalePosAlpha(u32 colour) {
            text.Update(colour);
            for (int i = 0; i < LEVEL_STARS; i++)
                stars[i].Update(colour);
        }
    };

    float starProgress;          /* 0x0 */
    float starTime;              /* 0x4 */
    int starPhase;               /* 0x8 */
    int starIndex;               /* 0xc */
    float scale;                 /* 0x10, of the box */
    float scaleSpeed;            /* 0x14 */
    int phase;                   /* 0x18, Phase */
    Widget* background;          /* 0x1c */
    ChallengeText challenges[MISSIONS];  /* 0x20 */
    AttachedWidget titleText;    /* 0x650 */
    AttachedWidget titleLine;    /* 0x668 */
    AttachedWidget pie;          /* 0x680 */
    AttachedWidget pieBack;      /* 0x698 */
    AttachedWidget completeText; /* 0x6b0 */
    AttachedWidget percentText;  /* 0x6c8 */
    Widget* continueButton;      /* 0x6e0 */
    LevelInfo levelInfo;         /* 0x6e4 */
    float stateTime;             /* 0x874 */
    int missionId;               /* 0x878: the finished mission that is shown */
    int missionIndex;            /* 0x87c, 0 to 2 */
    u32 missionStars;            /* 0x880: stars that have not flown away yet */
    u32 showFinished;            /* 0x884: not 0 to show finished missions one by one */
    int state;                   /* 0x888, State */
    char percentString[8];       /* 0x88c */
    FVec2 position;              /* 0x894 */
    float height;                /* 0x89c */
    bool anyDone;                /* 0x8a0 */
    bool skipPie;                /* 0x8a1, probably */
    bool canSkip;                /* 0x8a2 */
    bool continuePressed;        /* 0x8a3 */
    ConfirmPurchase confirm;     /* 0x8a4 */
    bool skipRequested;          /* 0xa2c: the player was asked whether to skip a mission */
    int skipIndex;               /* 0xa30 */
    char skipTitle[0x80];        /* 0xa34 */
    char skipDescription[0x80];  /* 0xab4 */
    const char* productId;       /* 0xb34: the pack of bubbles that is offered if there are too few */
    int productBubbles;          /* 0xb38 */
    Page* page;                  /* 0xb3c */

    MissionWidgets() : scale(0), scaleSpeed(2.4f), phase(PHASE_GROW) {}
    void Init(Page* newPage, float x, float y, bool allowSkip, u32 transition, u32 finished);
    void OnBeginEnter(u32 finished);
    void OnUpdate(float deltaTime);
    bool OnRelease(Widget* widget);
    void SetVisible(bool visible);
    void CenterBackgroundX(bool withoutSkip);
    void SetAllSkipButtonsEnabled(bool enabled);
    void HideSkipBtnOnFinishedMissions();
    void SetShowJustMissions();
    void UpdateMissionComplete(float deltaTime, bool tapped, bool automatic);
    bool AdvanceMissionIndex();
    bool HandlePurchase();

    /** Shows "complete!" on a mission if it is done. The original forced this into its callers or repeated it there: it is
        too big for the compiler to do that on its own. */
    __attribute__((always_inline)) void UpdateDoneStamp(int mission) {
        switch (mission) {
            case 0:
                challenges[0].doneStamp.widget->SetVisible((AppMain::g_playerState.missionsDone & (1 << 0)) != 0);
                _GetMission(AppMain::g_playerState.missions.slots[mission].id, 0);
                break;
            case 1:
                challenges[1].doneStamp.widget->SetVisible((AppMain::g_playerState.missionsDone & (1 << 1)) != 0);
                _GetMission(AppMain::g_playerState.missions.slots[mission].id, 0);
                break;
            case 2:
                challenges[2].doneStamp.widget->SetVisible((AppMain::g_playerState.missionsDone & (1 << 2)) != 0);
                _GetMission(AppMain::g_playerState.missions.slots[mission].id, 0);
                break;
        }
    }
    void HideDoneStamp(int mission) {
        challenges[mission].doneStamp.widget->SetVisible(false);
        _GetMission(AppMain::g_playerState.missions.slots[mission].id, 0);
    }
    /** Starts to let the box grow. */
    void StartGrowing() {
        scaleSpeed = 2.4f;
        scale = 0.05f;
        phase = PHASE_GROW;
    }

    EMIT void SetMissionCompleteState(u32 newState) {
        state = newState;
        stateTime = 0;
        switch (state) {
            case STATE_LEAVE:
            case STATE_7:
                phase = PHASE_SHRINK;
                PlaySound(0x52);
                break;
            case STATE_HIDDEN:
                background->SetVisible(false);
                titleText.widget->SetVisible(false);
                for (u32 i = 0; i < MISSIONS; i++)
                    challenges[i].SetVisible(false, i);
                pie.widget->SetVisible(false);
                pieBack.widget->SetVisible(false);
                completeText.widget->SetVisible(false);
                percentText.widget->SetVisible(false);
                titleLine.widget->SetVisible(false);
                scale = 0;
                phase = PHASE_DONE;
                break;
            case STATE_APPEAR: {
                background->SetHeight(136.0f);
                background->SetVisible(true);
                titleText.widget->SetVisible(true);
                challenges[0].SetVisible(true, 0);
                for (int i = 0; i < MISSIONS; i++)
                    challenges[i].tick.widget->SetVisible(false);
                challenges[0].line.widget->SetVisible(false);
                MissionInfo* mission = _GetMission(missionId, 0);
                char number1[16], number2[16], number3[16];
                PrintNumber(mission->targets[0], number1);
                PrintNumber(mission->targets[1], number2);
                PrintNumber(mission->targets[2], number3);
                snprintf(challenges[0].string, sizeof challenges[0].string, GetLoc(mission->textId, Resource::GetLocale()), number1, number2, number3);
                challenges[0].text.widget->SetText(challenges[0].string);
                sprintf(challenges[0].progressString, "%d%%", 100);
                challenges[0].progress.widget->SetText(challenges[0].progressString);
                StartGrowing();
                titleLine.widget->SetVisible(true);
                pie.widget->SetVisible(false);
                pieBack.widget->SetVisible(false);
                percentText.widget->SetVisible(false);
                completeText.widget->SetVisible(false);
                u32 gone = mission->stars - missionStars;
                for (u32 j = 0; j < MAX_STARS; j++) {
                    bool earned = mission->stars > j;
                    challenges[0].stars[j].widget->SetVisible(earned & (gone < j + 1));
                    challenges[0].starBacks[j].widget->SetVisible(earned);
                }
                PlaySound(0x51);
                break;
            }
            case STATE_PIE:
                pie.widget->SetRotation(1.0f);
                pie.widget->SetVisible(true);
                pieBack.widget->SetVisible(true);
                percentText.widget->SetVisible(true);
                completeText.widget->SetVisible(true);
                pie.scale = 0;
                pieBack.scale = 0;
                sprintf(percentString, "%d%%", 0);
                percentText.widget->SetText(percentString);
                PlaySound(0x53);
                break;
            case STATE_STARS:
                starPhase = 0;
                starProgress = 0;
                starTime = 0;
                break;
            case STATE_NEXT:
                starIndex = 0;
                phase = PHASE_SHRINK;
                PlaySound(0x52);
                break;
            case STATE_NEW_MISSIONS: {
                AppMain::g_playerState.AdvanceCompletedMissions();
                AppMain::g_playerState.SetStat(-11, AppMain::g_playerState.TotalStat(-11));
                AppMain::g_playerState.CheckCostumeCounts();
                AppMain::g_playerState.CheckStickerCounts();
                if (AppMain::g_pCurrentScreen)
                    AppMain::g_pGame->UpdateMission(false);
                OnBeginEnter(0);
                for (int i = 0; i < MISSIONS; i++) {
                    MissionInfo* mission = _GetMission(AppMain::g_playerState.missions.slots[i].id, 0);
                    if (AreAllPartsDone(mission, AppMain::g_playerState.missions.slots[i])) {
                        static char strMissionComplete[0x80];
                        char number1[16], number2[16], number3[16];
                        PrintNumber(mission->targets[0], number1);
                        PrintNumber(mission->targets[1], number2);
                        PrintNumber(mission->targets[2], number3);
                        snprintf(strMissionComplete, sizeof strMissionComplete, GetLoc(mission->textId, Resource::GetLocale()), number1, number2, number3);
                        AppMain::g_pGame->AddToolTip(strMissionComplete, mission->stars, (AudioFX::ID)0x2d);
                    }
                }
                titleText.widget->SetVisible(true);
                titleLine.widget->SetVisible(true);
                for (int i = 0; i < MISSIONS; i++) {
                    challenges[i].tick.widget->SetVisible(false);
                    UpdateDoneStamp(i);
                    challenges[i].doneStamp.ticks = i * 30;
                }
                StartGrowing();
                FVec2 centre(AppMain::GetLogicalWidth() * 0.5f, AppMain::GetLogicalHeight() * 0.5f - 30.0f);
                background->SetPosition(centre);
                PlaySound(0x51);
                break;
            }
        }
    }
};

}
