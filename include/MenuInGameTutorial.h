#pragma once
#define MENU_REAL_TUTORIAL
#include "AppMainInline.h"
#include "MenuParts.h"

namespace Menu {

enum InGameTutorialState {
    TUTORIAL_IDLE = 0,
    TUTORIAL_TAP = 1,
    TUTORIAL_TRUNDLE = 2,
    TUTORIAL_CLOSING = 4,
    TUTORIAL_PRAISE = 5,         /**< the text at the end */
    TUTORIAL_FINISHED = 6
};

/** The box at the lower right that explains the controls during the first run, with a finger and a tick for each success. */
struct InGameTutorial : Page {
    enum { FRAME_PARTS = 8, MAX_TICKS = 3, STAGES = 5 };
    /** Places in ticksByStage. */
    enum { STAGE_TAP, STAGE_HOLD, STAGE_SPIKES, STAGE_TRUNDLE, STAGE_DASH };

    struct Tick {
        AttachedWidget shadow;   /* 0x0 */
        AttachedWidget tick;     /* 0x18; ticks is 1 once it was earned */
    };

    Widget* panel;               /* 0x44 */
    Widget* tickPanel;           /* 0x48 */
    float extraTime;             /* 0x4c, for the text at the end */
    Widget* skipButton;          /* 0x50 */
    float confettiDelay;         /* 0x54 */
    bool startConfetti;          /* 0x58 */
    bool confettiArmed;          /* 0x59 */
    AttachedWidget ring;         /* 0x5c: around the finger tip */
    AttachedWidget finger;       /* 0x74 */
    AttachedWidget text;         /* 0x8c */
    AttachedWidget frame[FRAME_PARTS];  /* 0xa4: corners, then top, right, bottom, left */
    Tick ticks[MAX_TICKS];       /* 0x164 */
    PopAnim tickAnims[MAX_TICKS];  /* 0x1f4 */
    int state;                   /* 0x218, InGameTutorialState */
    int lastState;               /* 0x21c: the last one that explained something */
    PopAnim panelAnim;           /* 0x220 */
    PopAnim ticksAnim;           /* 0x22c */
    float stepTime;              /* 0x238 */
    float pageTime;              /* 0x23c */
    float doneTime;              /* 0x240 */
    UNKNOWN(0x244, 0x248);
    int step;                    /* 0x248, of the finger's movement */
    u32 count;                   /* 0x24c: ticks earned */
    u32 trundleCount;            /* 0x250 */
    float trundleTime;           /* 0x254 */
    int soundStage;              /* 0x258: the stage that the last sound was for */
    float confettiTime;          /* 0x25c */
    float confettiTimer;         /* 0x260 */
    float confettiInterval;      /* 0x264 */
    float unknown268;            /* 0x268 */
    bool needsInit;              /* 0x26c */
    float delay;                 /* 0x270: before the box comes */
    bool resumed;                /* 0x274 */
    u32 wanted;                  /* 0x278: ticks needed now */
    int ticksByStage[STAGES];    /* 0x27c */
    float ticksX;                /* 0x290 */
    bool finished;               /* 0x294 */

    InGameTutorial();
    virtual void OnBeginEnter();
    virtual int OnUpdate(float deltaTime);
    virtual void OnRelease(Widget* widget);
    void HandleStateChanges(float deltaTime);
    void TutorialStateExtraUpdate(float deltaTime);
    void TutorialOnTapUpdate();
    void TutorialOnTrundleUpdate(float deltaTime);
    void SetState(InGameTutorialState newState);
    void UpdateConfetti(float deltaTime);
    void Init();
    void TicksComeInUpdate(float deltaTime);
    void ResetTutorialValues();

    void Close() {
        doneTime = 0;
        state = TUTORIAL_CLOSING;
        ShrinkAll();
    }
    void ShrinkAll() {
        panelAnim.speed = 2.4f;
        ticksAnim.speed = 2.4f;
        panelAnim.phase = PopAnim::SHRINK;
        ticksAnim.phase = PopAnim::SHRINK;
    }
    void UpdatePanel(float deltaTime) {
        if (delay > 0) {
            delay -= deltaTime;
        } else {
            panelAnim.Update(deltaTime * 2.0f);
            panel->SetScale(panelAnim.scale);
            panel->colour = COLOUR_WHITE;
        }
    }
    void FadeFinger() {
        float shown = stepTime / -0.4f + 1.0f;
        if (shown <= 0) {
            ring.widget->SetVisible(false);
            step = 0;
            stepTime = 0;
            shown = 0;
        }
        u32 colour = ((int)(shown * 255.0f) << 24) | 0xffffff;
        ring.scale = (1.0f - shown) * 0.75f * 4.0f + 1.0f;
        finger.scale = 2.0f - shown;
        finger.widget->textColour = colour;
        finger.widget->colour = colour;
        ring.widget->textColour = colour;
        ring.widget->colour = colour;
    }
    /** Lets the ticks that were earned since the last time come in. */
    void StartTicks(u32 earned) {
        for (u32 i = 0; i < wanted; i++) {
            if (i < earned && ticks[i].tick.ticks == 0) {
                tickAnims[i] = PopAnim();
                ticks[i].tick.ticks = 1;
            }
        }
    }
    /** The tutorial counts as done from now on. */
    void MarkDone() {
        AppMain::g_pGame->world->SetTutorialActive(false);
        if (!(AppMain::g_playerState.progress & PROGRESS_TUTORIAL_DONE)) {
            AppMain::g_playerState.progress |= PROGRESS_TUTORIAL_DONE | 1 << 15;
            AppMain::g_playerState.dirty = true;
            AppMain::g_playerState.SaveState();
        }
    }
    static float GetFade(float scale) {
        float fade = (scale - 0.25f) * 2.0f;
        if (fade > 1.0f)
            fade = 1.0f;
        else if (fade < 0)
            fade = 0;
        return fade;
    }
};

inline InGameTutorial::InGameTutorial() {
    float screenWidth = AppMain::GetLogicalWidth();
    FVec2 origin(0, 0);
    wanted = 3;
    for (int i = 0; i < STAGES; i++)
        ticksByStage[i] = 3;

    Widget* w = AddBox(FVec2(50.0f, AppMain::GetLogicalHeight() - 50.0f), FVec2(50.0f, 75.0f), GetLoc(0x147, Resource::GetLocale()), TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x165);
    w->align = ALIGN_RIGHT | ALIGN_CENTRE_Y;
    w->SetTextAlign(ALIGN_CENTRE);
    w->textPlacement = TEXT_CENTRE;
    w->SetVisible(true);
    w->SetFont(1);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->colour = Colour(COLOUR_BLUE);
    skipButton = w;
    float textWidth = w->textSize.x;
    w->SetWidth(textWidth + 30.0f);
    skipButton->SetPosition(FVec2(textWidth + 75.0f, AppMain::GetLogicalHeight() - 75.0f));

    float centreX = screenWidth * 0.5f;
    ticksX = 128.0f;
    for (int i = 0; i < MAX_TICKS; i++) {
        w = AddImage((Hud::Image)0xd5, FVec2(centreX - ticksX + i * 128.0f, 64.0f), -1, TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        w->SetVisible(false);
        ticks[i].tick.widget = w;
        w = AddImage((Hud::Image)0xd5, FVec2(centreX - ticksX + 6.0f + i * 128.0f, 68.0f), -1, TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        w->colour = 0x4f000000;
        w->SetVisible(false);
        ticks[i].shadow.widget = w;
        ticks[i].shadow.scale = 1.065f;
    }
    w = AddImage((Hud::Image)0xd4, origin, -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    w->SetVisible(true);
    w->align = ALIGN_CENTRE;
    finger.widget = w;
    w = AddImage((Hud::Image)0xd3, origin, -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    w->SetVisible(false);
    w->align = ALIGN_CENTRE;
    ring.widget = w;
    w = AddText(FVec2(0, 0), 1.0f, 0x97, TRANSITION_FADE);
    w->SetFont(0x15);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = COLOUR_WHITE;
    text.widget = w;
    frame[0].widget = AddImage((Hud::Image)0xd0, origin, -1, TRANSITION_FADE);
    frame[1].widget = AddImage((Hud::Image)0xd0, origin, -1, TRANSITION_FADE);
    frame[2].widget = AddImage((Hud::Image)0xd0, origin, -1, TRANSITION_FADE);
    frame[3].widget = AddImage((Hud::Image)0xd0, origin, -1, TRANSITION_FADE);
    frame[4].widget = AddImage((Hud::Image)0xd1, origin, -1, TRANSITION_FADE);
    frame[5].widget = AddImage((Hud::Image)0xd2, origin, -1, TRANSITION_FADE);
    frame[6].widget = AddImage((Hud::Image)0xd1, origin, -1, TRANSITION_FADE);
    frame[7].widget = AddImage((Hud::Image)0xd2, origin, -1, TRANSITION_FADE);
    frame[0].widget->SetRotation(0);
    frame[1].widget->SetRotation(90.0f);
    frame[2].widget->SetRotation(180.0f);
    frame[3].widget->SetRotation(270.0f);
    float farAway = centreX * 4.0f;
    w = AddBox(FVec2(farAway, farAway), FVec2(0, 0), 0, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    w->SetBorder((Hud::Image)0xc);
    panel = w;
    tickPanel = AddBox(FVec2(farAway, farAway), FVec2(0, 0), 0, TRANSITION_FADE);
    for (int i = 0; i < FRAME_PARTS; i++) {
        frame[i].parent = panel;
        frame[i].widget->SetVisible(false);
        frame[i].widget->align = ALIGN_CENTRE;
    }
    text.parent = panel;
    finger.parent = panel;
    ring.parent = panel;
    soundStage = 0;
    unknown268 = 3.0f;
    trundleTime = 0;
    trundleCount = 0;
    pageTime = 0;
    needsInit = true;
    resumed = false;
    delay = 1.0f;
    for (int i = 0; i < MAX_TICKS; i++) {
        ticks[i].shadow.parent = tickPanel;
        ticks[i].shadow.ticks = 0;
        ticks[i].tick.parent = tickPanel;
        ticks[i].tick.ticks = 0;
    }
    lastState = TUTORIAL_TAP;
    finished = false;
    state = TUTORIAL_CLOSING;
    strcpy(name, "ingametutorial");
}

}
