#pragma once
#include "MenuResults.h"
#include <math.h>

namespace Menu {

const Hud::Image CHEST_IMAGE = (Hud::Image)0x181;

/** After a run in which missions were done: shows them, lets their stars fly to the mission level, and gives the reward for a
    full level. The results page follows. */
struct MissionComplete : Page {
    enum { STARS = 5 };
    /** Steps. */
    enum State {
        STATE_OPEN = 0,              /**< the stone panel comes in */
        STATE_MISSIONS = 1,          /**< the list of missions runs its own steps */
        STATE_LEVEL_LEAVES = 2,      /**< the panel goes after a level up */
        STATE_REWARD = 3,            /**< the panel comes back with the higher multiplier */
        STATE_REWARD_LEAVES = 4,
        STATE_CLOSE = 5,
        STATE_NEW_MISSIONS = 6,
        STATE_FINISHED = 7
    };

    PopAnim box;                 /* 0x44 */
    PopAnim rewardAnim;          /* 0x50 */
    Widget* panel;               /* 0x5c */
    AttachedWidget levelText;    /* 0x60 */
    AttachedWidget plate;        /* 0x78: behind the text */
    AttachedWidget titleText;    /* 0x90: "level complete", probably */
    AttachedWidget rewardText;   /* 0xa8 */
    AttachedWidget hintText;     /* 0xc0 */
    AttachedWidget reward;       /* 0xd8: a bigger multiplier, or a lucky chest */
    AttachedWidget rewardShadow; /* 0xf0 */
    AttachedWidget stars[STARS]; /* 0x108 */
    AttachedWidget starBacks[STARS];  /* 0x180 */
    AttachedWidget glow;         /* 0x1f8 */
    AttachedWidget pattern;      /* 0x210: fills the panel */
    Widget* flyingStar;          /* 0x228 */
    char levelString[0xa0];      /* 0x22c */
    Widget* ring;                /* 0x2cc: spreads from a star that has arrived */
    u32 starCount;               /* 0x2d0: always 5 */
    bool ringActive;             /* 0x2d4 */
    bool levelUp;                /* 0x2d5 */
    bool nextStars;              /* 0x2d6: there are more stars to show from the same mission */
    u32 starIndex;               /* 0x2d8: the star that is filled next */
    UNKNOWN(0x2dc, 0x2e4);
    Results results;             /* 0x2e4 */
    MissionWidgets missions;     /* 0x1f7c */
    StashWidgets stash;          /* 0x2abc */
    float stateTime;             /* 0x2b0c */
    float levelUpTime;           /* 0x2b10 */
    int rewardStep;              /* 0x2b14: 0 spins, 1 shrinks and flies to the hearts, 2 fades, 3 done */
    float rewardTime;            /* 0x2b18 */
    float rewardScale;           /* 0x2b1c */
    FVec2 rewardStart;           /* 0x2b20 */
    FVec2 rewardOffset;          /* 0x2b28 */
    u32 state;                   /* 0x2b30, State */
    bool wasTapped;              /* 0x2b34 */
    bool unknown2b35;            /* 0x2b35 */

    MissionComplete();
    virtual void OnBeginEnter();
    virtual void OnFinishEnter();
    virtual int OnUpdate(float deltaTime);
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer);
    virtual void OnRelease(Widget* widget);
    void UpdateLevelUp(float deltaTime);
    void ActivateGlow(u32 star);
    void SetState(u32 newState);
    bool UpdateStarMove(float deltaTime);
    void ShowStoneDialogContents(int contents);
    void InitLevelUpTexts(bool lastLevel);

    static void SetConfetti(bool active) {
        if (AppMain::g_pGame)
            AppMain::g_pGame->world->missionConfettiActive = active;
    }
    void UpdateGlow(u16 alpha) {
        glow.Update(alpha);
        glow.widget->colour &= 0xb0ffffff;
        glow.widget->SetScale(glow.widget->scale * 4.875f);
    }
    /** The reward pops up and then swings. */
    void UpdateReward(float deltaTime, u16 alpha) {
        rewardAnim.Update(deltaTime);
        rewardText.scale = rewardAnim.scale;
        glow.scale = rewardAnim.scale;
        if (rewardAnim.phase == PopAnim::DONE) {
            float wave = sinf(rewardText.ticks * (3.14159f / 180.0f)) * 0.1f;
            rewardText.scale = wave + 1.0f;
            rewardText.ticks = (rewardText.ticks + 15) % 360;
            glow.scale = 1.0f - wave;
        }
        rewardText.Update(alpha);
        UpdateGlow(alpha);
    }
};

inline MissionComplete::MissionComplete() {
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    unknown2b35 = false;
    Widget* w = AddImage((Hud::Image)0xc8, FVec2(0, 0), -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    w->SetScale(1.0f);
    w->SetVisible(false);
    flyingStar = w;
    stash.Init(this, 10.0f, 0, TRANSITION_FROM_TOP);
    for (int i = 0; i < STARS; i++) {
        w = AddImage((Hud::Image)0xc8, FVec2(0, 0), -1, TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        w->SetScale(0.1f);
        stars[i].widget = w;
        w = AddImage((Hud::Image)0xc6, FVec2(0, 0), -1, TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        w->SetScale(0.1f);
        starBacks[i].widget = w;
    }
    w = AddImage((Hud::Image)0xc5, FVec2(0, 0), -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    w->SetScale(2.81f);
    w->SetVisible(false);
    ring = w;
    w = AddText(FVec2(0, 0), 1.0f, -1, TRANSITION_FADE);
    w->SetFont(7);
    w->SetTextAlign(ALIGN_CENTRE);
    levelText.widget = w;
    levelText.offset = FVec2(0, -38.0f);
    w = AddImage((Hud::Image)0xca, FVec2(0, 0), -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    w->SetVisible(false);
    glow.widget = w;
    glow.offset = levelText.offset;
    w = AddText(FVec2(0, 0), 1.0f, 0x13f, TRANSITION_FADE);
    w->SetFont(7);
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetVisible(false);
    titleText.widget = w;
    titleText.offset = levelText.offset;
    w = AddText(FVec2(0, 0), 1.0f, 0x141, TRANSITION_FADE);
    w->SetFont(7);
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetVisible(false);
    rewardText.widget = w;
    rewardText.offset = levelText.offset + FVec2(0, -25.0f);
    w = AddText(FVec2(0, 0), 1.0f, 0x142, TRANSITION_FADE);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_CENTRE_X);
    w->SetVisible(false);
    hintText.widget = w;
    w = AddImage((Hud::Image)0xcb, FVec2(0, 0), -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    reward.widget = w;
    reward.offset = rewardText.offset;
    reward.offset.y += Hud::GetImageHeight((Hud::Image)0xcb) * 0.5f + 20.0f;
    rewardOffset = reward.offset;
    w = AddImage((Hud::Image)0xcb, FVec2(0, 0), -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    rewardShadow.widget = w;
    rewardShadow.offset = rewardOffset;
    rewardShadow.scale = 1.0f;
    MoveToTop(rewardShadow.widget);
    MoveToTop(reward.widget);
    hintText.offset = reward.offset + FVec2(0, Hud::GetImageHeight((Hud::Image)0xcb) * 0.5f - 8.0f);
    w = AddImage((Hud::Image)0xc9, FVec2(0, 0), -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    plate.widget = w;
    plate.offset = levelText.offset;
    w = AddImage((Hud::Image)0x13, FVec2(0, 0), -1, TRANSITION_FADE);
    w->SetFlag(WIDGET_FIXED_SIZE);
    w->align = ALIGN_CENTRE;
    w->SetSize(FVec2(192.0f, 192.0f));
    pattern.widget = w;
    pattern.offset = FVec2(0, 0);

    w = AddBox(FVec2(width * 0.5f, height * 0.5f - 82.0f), FVec2(528.0f, 192.0f), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)4);
    w->transition = TRANSITION_FADE;
    w->SetScale(0.1f);
    w->align = ALIGN_CENTRE;
    panel = w;
    levelText.parent = w;
    plate.parent = w;
    titleText.parent = w;
    glow.parent = w;
    rewardText.parent = w;
    hintText.parent = w;
    reward.parent = w;
    rewardShadow.parent = w;
    for (int i = 0; i < STARS; i++) {
        stars[i].parent = w;
        starBacks[i].parent = w;
    }
    pattern.parent = w;
    starCount = STARS;
    missions.Init(this, width * 0.5f - 320.0f, height * 0.5f + 24.0f, false, TRANSITION_FROM_BOTTOM | TRANSITION_WHOLE_SCREEN, 0);
    strcpy(name, "missioncomplete");
}

/** The reward spins, and the heart for a level flies to the others. Returns whether it has arrived. */
EMIT inline bool MissionComplete::UpdateStarMove(float deltaTime) {
    static bool startedSequence = false;
    bool spins = reward.widget->images[0] != CHEST_IMAGE;
    rewardShadow.Update(0x78);
    reward.offset = FVec2(0, 0);
    bool finished = false;
    float scale = reward.widget->scale;
    if (rewardStep == 0) {
        if (!startedSequence) {
            PlaySound(9);
            startedSequence = true;
        }
        float angle = reward.Angle() + rewardTime * 5.0f;
        rewardTime += deltaTime * 2.0f;
        scale += rewardTime;
        if (scale > 1.75f)
            scale = 1.75f;
        scale *= reward.scale;
        if (spins)
            reward.widget->SetRotation(angle);
        else if (scale > reward.scale * 1.1f)
            scale = reward.scale * 1.1f;
        reward.widget->SetScale(scale);
        if (angle >= 720.0f) {
            rewardScale = scale;
            rewardStep = 1;
            rewardTime = 0;
            PlaySound(8);
            angle = 720.0f;
        }
        reward.Angle() = angle;
    }
    if (rewardStep == 1) {
        if (rewardTime <= 1.0f) {
            rewardTime += deltaTime * 2.0f;
            float scale;
            if (rewardTime > 1.0f) {
                rewardTime = 0;
                rewardScale = 0.25f;
                AudioFX::Play((AudioFX::ID)0x2d, 1.0f, 1.0f, false, true);
                scale = 0.25f;
                if (spins) {
                    rewardStep = 2;
                    stash.Refresh();
                    stash.highlight.Start(HIGHLIGHT_0, stash.heartImage);
                } else {
                    finished = true;
                }
            } else {
                scale = rewardScale - rewardTime * (rewardScale - 0.25f);
            }
            reward.widget->textColour = COLOUR_WHITE;
            reward.widget->colour = COLOUR_WHITE;
            reward.widget->SetScale(scale);
        }
        if (spins) {
            float time = rewardTime;
            float wayX = rewardStart.x - (stash.heartImage->position.x + 26.0f);
            float wayY = rewardStart.y - (stash.heartImage->position.y + 26.0f);
            float gone = time * wayX;
            float height = gone * (gone * gone) / (wayX * (wayX * wayX)) * wayY;
            reward.widget->SetPosition(FVec2(rewardStart.x - gone, rewardStart.y - height));
        }
    }
    if (rewardStep == 2) {
        rewardTime += deltaTime * 2.0f;
        float scale = rewardTime + 1.0f;
        float fade = 1.0f - rewardTime;
        if (scale > 2.0f) {
            scale = 1.0f;
            fade = 1.0f;
            rewardStep = 3;
            reward.offset = rewardOffset;
            finished = true;
            startedSequence = false;
        }
        reward.widget->textColour = ((int)(fade * 255.0f) << 24) | 0xffffff;
        reward.widget->colour = ((int)(fade * 255.0f) << 24) | 0xffffff;
        reward.widget->SetScale(scale);
    }
    return finished;
}

}
