#include "MenuInGameTutorial.h"
#include <math.h>

/** Player.h can't be used with the menu headers yet; these are the two members that the tutorial looks at. */
class Player {
public:
    UNKNOWN(0x0, 0xe0a);
    bool unknownE0a;             /* 0xe0a: nothing can hurt him while set */
    UNKNOWN(0xe0b, 0xe40);
    int deathTicks;              /* 0xe40, probably: above 0 while dying */
};

namespace VeryRandom { u32 Get(); }
namespace AppMain { void SetTutorialActive(bool active); }

namespace Menu {

EMIT static InGameTutorial* CreateInGameTutorial() { return new InGameTutorial; }

/** From 0 to 1. */
static inline float Random() { return (VeryRandom::Get() & 0x7fff) * (1.0f / 32767.0f); }

/** Puts the box together at the lower right. */
void InGameTutorial::OnBeginEnter() {
    if (state == TUTORIAL_IDLE || state == TUTORIAL_PRAISE)
        return;
    float screenWidth = AppMain::GetLogicalWidth();
    float screenHeight = AppMain::GetLogicalHeight();
    float cornerWidth = Hud::GetImageWidth((Hud::Image)0xd0);
    float cornerHeight = Hud::GetImageHeight((Hud::Image)0xd0);
    float topWidth = Hud::GetImageWidth((Hud::Image)0xd1);
    float topHeight = Hud::GetImageHeight((Hud::Image)0xd1);
    float sideWidth = Hud::GetImageWidth((Hud::Image)0xd2);
    float sideHeight = Hud::GetImageHeight((Hud::Image)0xd2);
    float height = cornerHeight * 2.0f + sideHeight;
    float width = cornerWidth * 2.0f + topWidth;
    frame[0].offset = FVec2((cornerWidth - width) * 0.5f, (cornerHeight - height) * 0.5f);
    frame[1].offset = FVec2((width - cornerWidth) * 0.5f, (cornerHeight - height) * 0.5f);
    frame[2].offset = FVec2((width - cornerWidth) * 0.5f, -((cornerHeight - height) * 0.5f));
    frame[3].offset = FVec2((cornerWidth - width) * 0.5f, -((cornerHeight - height) * 0.5f));
    frame[4].offset = FVec2(0, (topHeight - height) * 0.5f);
    frame[5].offset = FVec2((width - sideWidth) * 0.5f, 0);
    frame[6].offset = FVec2(0, -((topHeight - height) * 0.5f));
    frame[7].offset = FVec2(-((width - sideWidth) * 0.5f), 0);
    panel->SetPosition(FVec2(screenWidth - width * 0.5f - 51.0f - 5.0f, screenHeight - height * 0.5f - 48.0f - 5.0f));
    panel->SetSize(FVec2(width + 2.0f + 10.0f, height + 10.0f));
    confettiTime = 0;
    confettiDelay = 2.0f;
    startConfetti = false;
    confettiArmed = false;
    extraTime = -0.5f;
    Init();
}

int InGameTutorial::OnUpdate(float deltaTime) {
    if (lastState >= 3) {
        skipButton->SetVisible(false);
    } else {
        skipButton->SetVisible(true);
        if (pressedWidget == skipButton)
            pressedWidget->colour = Colour(COLOUR_PINK);
        else
            skipButton->colour = Colour(COLOUR_BLUE);
    }
    if (lastState == TUTORIAL_TAP)
        AppMain::g_playerState.AddStat(18, deltaTime);
    else if (lastState == TUTORIAL_TRUNDLE)
        AppMain::g_playerState.AddStat(21, deltaTime);

    World* world = AppMain::g_pGame->world;
    if (world->player->deathTicks <= 0 && !world->player->unknownE0a) {
        u32 earned = state == TUTORIAL_TRUNDLE ? trundleCount : world->tutorialTriggerCount;
        if (earned > count) {
            count = earned;
            if (earned == wanted)
                AudioFX::Play((AudioFX::ID)0x57, 1.0f, 1.0f, false, true);
            else
                AudioFX::Play((AudioFX::ID)0x2d, 1.0f, 1.0f, false, true);
        }
        if (state != TUTORIAL_CLOSING)
            StartTicks(earned);
        HandleStateChanges(deltaTime);
        if (pageTime > 1.5f) {
            if (confettiDelay < 0.5f) {
                confettiDelay += deltaTime;
                if (startConfetti) {
                    startConfetti = false;
                    confettiTime = 1.0f;
                    confettiTimer = 0;
                    confettiInterval = 0;
                }
            }
            if (state != TUTORIAL_IDLE) {
                if (state == TUTORIAL_PRAISE) {
                    TutorialStateExtraUpdate(deltaTime);
                } else if (delay > 0) {
                    delay -= deltaTime;
                } else {
                    panelAnim.Update(deltaTime * 2.0f);
                    panel->SetScale(panelAnim.scale);
                    panel->colour = COLOUR_WHITE;
                    if (panelAnim.phase == PopAnim::DONE) {
                        finger.widget->SetVisible(true);
                        switch (state) {
                            case TUTORIAL_TAP:
                                TutorialOnTapUpdate();
                                break;
                            case TUTORIAL_TRUNDLE:
                                TutorialOnTrundleUpdate(deltaTime);
                                break;
                            case TUTORIAL_CLOSING:
                                if (AppMain::g_pGame->world->tutorialActive & ~(int)AppMain::g_pGame->creditsActive & 1) {
                                    SetState(TUTORIAL_IDLE);
                                } else {
                                    ring.widget->SetVisible(false);
                                    finger.widget->SetVisible(false);
                                    text.widget->SetVisible(false);
                                    SetState(TUTORIAL_PRAISE);
                                    confettiDelay = 2.0f;
                                    MarkDone();
                                }
                                break;
                        }
                    }
                }
            }
        }

        for (u32 i = 0; i < wanted; i++) {
            AttachedWidget& tick = ticks[i].tick;
            if (tick.ticks == 1) {
                tick.widget->SetVisible(true);
                tickAnims[i].Update(deltaTime);
                tick.scale = tickAnims[i].scale;
                tick.widget->SetScale(tick.scale * tick.parent->scale);
                u32 colour = ((int)(GetFade(tickAnims[i].scale * ticksAnim.scale) * 255.0f) << 24) | 0xffffff;
                tick.widget->textColour = colour;
                tick.widget->colour = colour;
            }
        }
        u16 alpha = (int)(GetFade(panelAnim.scale) * 255.0f);
        for (int i = 0; i < FRAME_PARTS; i++)
            frame[i].Update(alpha);
        ring.Update();
        finger.Update();
        text.Update(alpha);
        stepTime += deltaTime;
        pageTime += deltaTime;
        UpdateConfetti(deltaTime);
    }
    return 0;
}

/** Skipping the tutorial leaves the run, as quitting from the pause menu does. */
void InGameTutorial::OnRelease(Widget* widget) {
    if (skipButton == widget) {
        Flush(false, 0);
        Flush(false, 1);
        AppMain::SetPaused(false);
        AppMain::ResumeAudio();
        AppMain::StopAudio();
        PlaySound(2);
        if (!(AppMain::g_playerState.progress & PROGRESS_TUTORIAL_DONE)) {
            AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)0, (AnalyticsDimensions)0x14, GameConfig::GetAnalyticsReportCode());
            AppMain::g_analytics.SendEvent((AnalyticsTracker)0, "Tutorial", "Rage Quit", "Quit", 1);
            AppMain::g_playerState.progress |= PROGRESS_TUTORIAL_DONE | 1 << 15;
            AppMain::g_playerState.dirty = true;
            AppMain::g_playerState.SaveState();
        }
        AppMain::EndRun();
    }
}

/** Follows the stage of the level: starts explaining the next thing, or finishes the current one. */
void InGameTutorial::HandleStateChanges(float deltaTime) {
    if (state >= TUTORIAL_CLOSING) {
        count = 0;
        trundleCount = 0;
        return;
    }
    if (state == TUTORIAL_TRUNDLE) {
        if (count == wanted) {
            finished = true;
            SetState(TUTORIAL_PRAISE);
            confettiDelay = 2.0f;
            MarkDone();
            AppMain::g_pGame->world->ResetTutorialTrigger();
        }
        return;
    }
    World* world = AppMain::g_pGame->world;
    const PrefabSlot& next = world->slots[(world->currentSlot + 1) % 4];
    if (next.groupIndex != -1)
        return;
    int stage = world->tutorialStage;
    if (state == stage)
        return;
    if (stage == next.prefabIndex) {
        if (state == TUTORIAL_CLOSING)
            return;
        if (state != TUTORIAL_IDLE || stage == TUTORIAL_CLOSING)
            Close();
        else if (stage >= 1 && stage <= 3)
            SetState((InGameTutorialState)stage);
        return;
    }
    if (stage != 1 && wanted > count) {
        count = wanted;
        if (soundStage != stage) {
            PlaySound(0x57);
            soundStage = stage;
        }
    }
    StartTicks(wanted);
    doneTime += deltaTime;
    if (doneTime > 1.0f && state != TUTORIAL_CLOSING)
        Close();
}

/** The end: the text changes and glows for a while. */
void InGameTutorial::TutorialStateExtraUpdate(float deltaTime) {
    if (extraTime < 0) {
        extraTime += deltaTime;
        return;
    }
    UpdatePanel(deltaTime);
    extraTime += deltaTime;
    int degrees = (int)(extraTime * (180.0f / 3.14159f));
    float glow = sinf(extraTime);
    degrees *= 2;
    if (degrees >= 120) {
        text.widget->SetText(0x9e);
        text.widget->textColour = ((int)(glow * 255.0f) << 24) | 0xffffff;
        if (degrees >= 450)
            state = TUTORIAL_FINISHED;
    }
}

/** The finger comes down, a ring spreads from it, and both fade. */
void InGameTutorial::TutorialOnTapUpdate() {
    finger.offset = FVec2(150.0f, Hud::GetImageHeight((Hud::Image)0xd4) * 0.5f + Hud::GetImageHeight((Hud::Image)0xd4) * 0.5f * (finger.scale - 1.0f));
    ring.offset = FVec2(150.0f, Hud::GetImageHeight((Hud::Image)0xd4) * 0.5f - 95.0f);
    switch (step) {
        case 0:
            finger.widget->textColour = 0xffffff;
            finger.widget->colour = 0xffffff;
            if (stepTime > 0.5f) {
                step = 1;
                stepTime = 0;
            }
            break;
        case 1: {
            float shown = stepTime / 0.6f;
            if (shown >= 1.0f) {
                ring.widget->SetVisible(true);
                ring.scale = 1.0f;
                ring.widget->textColour = COLOUR_WHITE;
                ring.widget->colour = COLOUR_WHITE;
                step++;
                stepTime = 0;
                shown = 1.0f;
            }
            u32 colour = ((int)(shown * 255.0f) << 24) | 0xffffff;
            finger.scale = 2.0f - shown;
            finger.widget->textColour = colour;
            finger.widget->colour = colour;
            break;
        }
        case 2:
            FadeFinger();
            break;
    }
}

/** The ticks for rolling come by time alone, after 2.5, 5.5 and 8.5 seconds. */
void InGameTutorial::TutorialOnTrundleUpdate(float deltaTime) {
    if (delay > 0)
        return;
    trundleTime += deltaTime;
    if (trundleTime > 8.5f && trundleCount <= 2)
        trundleCount++;
    else if (trundleTime > 5.5f && trundleCount <= 1)
        trundleCount++;
    else if (trundleTime > 2.5f && trundleCount == 0)
        trundleCount++;
    if (trundleCount == wanted) {
        trundleTime = 0;
        delay = 0.1f;
    }
    finger.offset = FVec2(160.0f, Hud::GetImageHeight((Hud::Image)0xd4) * 0.5f + Hud::GetImageHeight((Hud::Image)0xd4) * 0.5f * (finger.scale - 1.0f) + 5.0f);
    ring.offset = FVec2(160.0f, Hud::GetImageHeight((Hud::Image)0xd4) * 0.5f - 95.0f + 5.0f);
    switch (step) {
        case 0:
            finger.widget->textColour = 0xffffff;
            finger.widget->colour = 0xffffff;
            if (stepTime > 0.5f) {
                step = 1;
                stepTime = 0;
            }
            break;
        case 1: {
            float shown = stepTime / 0.6f;
            if (shown >= 1.0f) {
                ring.widget->SetVisible(true);
                ring.scale = 1.0f;
                ring.widget->textColour = COLOUR_WHITE;
                ring.widget->colour = COLOUR_WHITE;
                step++;
                stepTime = 0;
                ring.ticks = 0;
                shown = 1.0f;
            }
            u32 colour = ((int)(shown * 255.0f) << 24) | 0xffffff;
            finger.scale = 2.0f - shown;
            finger.widget->textColour = colour;
            finger.widget->colour = colour;
            break;
        }
        case 2:
            ring.ticks += 15;
            ring.scale = sinf(ring.ticks * (3.14159f / 180.0f)) * 0.1f + 1.0f;
            ring.widget->textColour = COLOUR_WHITE;
            ring.widget->colour = COLOUR_WHITE;
            if (ring.ticks >= 720) {
                step++;
                stepTime = 0;
            }
            break;
        case 3:
            FadeFinger();
            break;
    }
}

void InGameTutorial::SetState(InGameTutorialState newState) {
    if (state == newState)
        return;
    doneTime = 0;
    if (newState == TUTORIAL_CLOSING) {
        state = TUTORIAL_CLOSING;
        ShrinkAll();
        return;
    }
    needsInit = true;
    Init();
    state = newState;
    if (newState == TUTORIAL_TAP)
        wanted = ticksByStage[STAGE_TAP];
    else if (newState == TUTORIAL_TRUNDLE)
        wanted = ticksByStage[STAGE_TRUNDLE];
    float centreX = AppMain::GetLogicalWidth() * 0.5f;
    ticksX = (wanted - 1) * 64.0f;
    for (u32 i = 0; i < MAX_TICKS; i++) {
        if (i < wanted) {
            ticks[i].tick.widget->SetPosition(FVec2(centreX - ticksX + i * 128.0f, 64.0f));
            ticks[i].shadow.widget->SetPosition(FVec2(centreX - ticksX + 6.0f + i * 128.0f, 68.0f));
        } else {
            ticks[i].tick.widget->SetVisible(false);
            ticks[i].shadow.widget->SetVisible(false);
        }
    }
    if (state == TUTORIAL_TAP) {
        panel->SetVisible(true);
        if (wanted == 1)
            text.widget->SetText(0x1f0);
        else if (wanted == 2)
            text.widget->SetText(0x1ef);
        else
            text.widget->SetText(0x97);
        finished = false;
        text.widget->SetFont(0x15);
        confettiArmed = true;
        lastState = state;
        resumed = false;
    } else if (state >= TUTORIAL_TRUNDLE && !finished) {
        panel->SetVisible(true);
        text.widget->SetText(0x9a);
        if (!resumed)
            delay = 0.1f;
        state = TUTORIAL_TRUNDLE;
        lastState = state;
        resumed = false;
    } else if (state >= TUTORIAL_TRUNDLE && state == TUTORIAL_PRAISE) {
        extraTime = -0.5f;
        panel->SetVisible(true);
        text.widget->SetText(0x9d);
        text.widget->SetFont(0xc);
        text.widget->SetVisible(true);
        lastState = state;
        resumed = false;
    } else {
        resumed = false;
        return;
    }
    text.widget->SetVisible(true);
    for (int i = 0; i < FRAME_PARTS; i++)
        frame[i].widget->SetVisible(true);
}

void InGameTutorial::UpdateConfetti(float deltaTime) {
    if (confettiTime > 0) {
        confettiTime -= deltaTime;
        if (confettiTimer >= confettiInterval) {
            float x = Random() * 7.0f + 3.0f;
            float cameraHeight = AppMain::g_pGame && AppMain::g_pGame->world ? AppMain::g_pGame->world->cameraHeight : 0;
            FVec3 position(x, cameraHeight + (Random() * 2.0f + 1.0f), 1.0f);
            if (AppMain::g_pGame && AppMain::g_pGame->world)
                AppMain::g_pGame->world->AddConfetti(position);
            confettiInterval = Random() * 0.09f + 0.06f;
            confettiTimer = 0;
        }
        confettiTimer += deltaTime;
    }
}

void InGameTutorial::Init() {
    if (!needsInit)
        return;
    needsInit = false;
    step = 0;
    for (int i = 0; i < FRAME_PARTS; i++)
        frame[i].widget->SetVisible(false);
    for (int i = 0; i < MAX_TICKS; i++) {
        ticks[i].shadow.widget->SetVisible(false);
        ticks[i].shadow.ticks = 0;
        ticks[i].tick.widget->SetVisible(false);
        ticks[i].tick.ticks = 0;
    }
    if (confettiArmed)
        startConfetti = true;
    panelAnim = PopAnim();
    ticksAnim = PopAnim();
    UpdatePanel(0);
    TicksComeInUpdate(0);
    stepTime = 0;
    panel->colour = 0xffffff;
    ring.widget->SetScale(1.0f);
    ring.widget->textColour = COLOUR_WHITE;
    ring.widget->colour = COLOUR_WHITE;
    ring.widget->SetVisible(false);
    finger.widget->SetVisible(false);
    finger.widget->textColour = 0xffffff;
    finger.widget->colour = 0xffffff;
    state = TUTORIAL_IDLE;
    text.widget->SetVisible(false);
    text.widget->textColour = 0xffffff;
    text.widget->colour = 0xffffff;
    count = 0;
    trundleCount = 0;
}

void InGameTutorial::TicksComeInUpdate(float deltaTime) {
    if (delay > 0)
        return;
    ticksAnim.Update(deltaTime);
    tickPanel->SetScale(ticksAnim.scale);
    float fade = GetFade(ticksAnim.scale);
    for (u32 i = 0; i < wanted; i++) {
        AttachedWidget& shadow = ticks[i].shadow;
        shadow.widget->SetScale(shadow.scale * shadow.parent->scale);
        shadow.widget->colour = ((int)(fade * 255.0f) << 24) & 0x7f000000;
    }
}

/** Lets the box go and come back. */
void InGameTutorial::ResetTutorialValues() {
    panelAnim.phase = PopAnim::SHRINK;
    trundleTime = 0;
    if (lastState == TUTORIAL_TRUNDLE) {
        trundleTime = trundleCount * 3.0f - 0.5f;
        AppMain::SetTutorialActive(true);
    }
    if (state != TUTORIAL_CLOSING)
        Close();
    UpdatePanel(0);
    needsInit = true;
    resumed = true;
}

}
