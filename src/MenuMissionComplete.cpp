#include "MenuMissionComplete.h"
#include "AppMainInline.h"
#include "Player.h"
#include <math.h>

namespace Menu {

EMIT static MissionComplete* CreateMissionComplete() { return new MissionComplete; }

void MissionComplete::RenderFramePostMenu2D(PrimitiveBuffer* buffer) { stash.RenderFramePostMenu2D(buffer); }
void MissionComplete::OnRelease(Widget* widget) { missions.OnRelease(widget); }
void MissionComplete::OnFinishEnter() { PlaySound(0x2e); }

/** From 0 to 1 while something grows from a quarter to three quarters of its size. */
static inline float GetFade(float scale) {
    float fade = (scale - 0.25f) * 2.0f;
    if (fade > 1.0f)
        fade = 1.0f;
    else if (fade < 0)
        fade = 0;
    return fade;
}

void MissionComplete::OnBeginEnter() {
    if (AppMain::IsGameScreen())
        AppMain::g_pGame->SetStat(-1, 1);
    if (AppMain::g_pCurrentScreen)
        AppMain::g_pGame->UpdateMission(false);
    state = STATE_OPEN;
    stash.OnBeginEnter();
    stash.SetVisible(true);
    missions.missionId = -1;
    missions.missionIndex = -1;
    /* Runs since each of the three missions was last done. */
    for (int i = 0; i < 3; i++) {
        AppMain::g_playerState.stats[73 + i * 2]++;
        AppMain::g_playerState.dirty = true;
        if (AppMain::g_playerState.IsMissionDone(i)) {
            AppMain::g_playerState.missions.slots[i].celebrated = false;
            AppMain::g_playerState.stats[73 + i * 2] = 0;
            AppMain::g_playerState.dirty = true;
        }
    }
    bool noneDone = missions.AdvanceMissionIndex();
    missions.OnBeginEnter(1);
    if (noneDone) {
        AppMain::g_playerState.missionsDone = 0;
        missions.SetVisible(false);
        results.unknownBc0 = false;
        PushPage(&results, 0, true);
    } else {
        if (AppMain::GetPoppit()->shown > 0)
            AppMain::GetPoppit()->SetVisible(false);
        stateTime = 0;
        starCount = STARS;
        box.scale = 0.1f;
        box.speed = 2.4f;
        box.phase = PopAnim::GROW;
        panel->SetScale(0.1f);
        InitLevelUpTexts(false);
        ShowStoneDialogContents(0);
        ringActive = false;
        levelUp = false;
        nextStars = false;
        OnUpdate(1.0f / 60.0f);
    }
}

/** Messages of the phone for a player who stays away: the last star of a level, or the costumes that are still missing. */
static inline void SetNotifications() {
    u32 stars = AppMain::g_playerState.levelStars;
    if (stars >= 4) {
        Resource::SetupLocalNotification(Resource::NOTIFICATION_0, 172800, 5 - stars, true, GetLoc(0x6f, Resource::GetLocale()), -1);
        Resource::SetupLocalNotification((Resource::NotificationMessageType)2, 0, -1, false, "", -1);
    } else {
        Resource::SetupLocalNotification(Resource::NOTIFICATION_0, 0, -1, false, "", -1);
        u32 costumes = 1;
        for (int i = 1; i < COSTUME_COUNT; i++)
            if ((AppMain::g_playerState.costumeOwned[i] & 7) == 7)
                costumes++;
        if (costumes < COSTUME_COUNT) {
            if (costumes == 2) {
                Resource::SetupLocalNotification((Resource::NotificationMessageType)2, 172800, costumes - 1, true, GetLoc(0x71, Resource::GetLocale()), 12);
            } else if (costumes == 1) {
                Resource::SetupLocalNotification((Resource::NotificationMessageType)2, 172800, costumes - 1, true, GetLoc(0x73, Resource::GetLocale()), 12);
            } else {
                Resource::SetupLocalNotification((Resource::NotificationMessageType)2, 172800, costumes - 1, true, GetLoc(0x72, Resource::GetLocale()), 12);
            }
        }
    }
}

int MissionComplete::OnUpdate(float deltaTime) {
    bool tapped = AppMain::TouchTestRect(FVec2(0, 0), FVec2(AppMain::GetLogicalWidth(), AppMain::GetLogicalHeight()), 0, false);
    if (tapped)
        deltaTime *= 2.0f;
    stateTime += deltaTime;
    int oldPhase = box.phase;
    bool done = box.Update(deltaTime);
    panel->SetScale(box.scale);
    /* Only in the frame in which the panel comes to rest. */
    done = done && oldPhase != PopAnim::DONE;
    u32 alpha = (int)(GetFade(box.scale) * 255.0f);
    panel->colour = (alpha << 24) | 0xffffff;
    for (u32 i = 0; i < starCount; i++) {
        stars[i].Update(alpha);
        starBacks[i].Update(alpha);
    }
    levelText.Update(alpha);
    titleText.Update(alpha);
    UpdateGlow(alpha);
    plate.Update(alpha);
    pattern.widget->textColour = (alpha / 2 << 24) | 0xffffff;
    pattern.widget->colour = (alpha / 2 << 24) | 0xffffff;
    pattern.widget->SetSize(FVec2(box.scale * panel->size.y, box.scale * panel->size.y));
    pattern.widget->SetPosition(panel->GetPosition());

    if (state == STATE_OPEN) {
        if (nextStars)
            missions.UpdateMissionComplete(deltaTime, tapped, false);
        if (done == true) {
            state = STATE_MISSIONS;
            if (nextStars) {
                nextStars = false;
            } else {
                missions.SetMissionCompleteState(MissionWidgets::STATE_APPEAR);
                missions.OnUpdate(1.0f / 60.0f);
            }
        }
    }
    if (state != STATE_OPEN) {
        if (ringActive) {
            float size = ring->scale / 2.81f + deltaTime * 3.0f;
            ring->SetScale(size * 2.81f);
            float fade = 1.25f - (size - 1.0f);
            if (fade < 0) {
                ring->SetVisible(false);
                fade = 0;
                ringActive = false;
            } else if (fade > 1.0f) {
                fade = 1.0f;
            }
            ring->colour = ((int)(fade * 255.0f) << 24) | 0xffffff;
        }
        UpdateLevelUp(deltaTime);
        int step = missions.UpdateMissionComplete(deltaTime, tapped, false);
        if (state == STATE_MISSIONS && !levelUp) {
            if (step == MissionWidgets::STATE_STARS) {
                switch (missions.starPhase) {
                    case 1: {
                        /* A star flies from the mission to the level. */
                        FVec2 from(0, 0);
                        if ((u32)missions.starIndex <= 2)
                            from = missions.challenges[0].stars[missions.starIndex].widget->position;
                        for (u32 i = 0; i < starCount; i++) {
                            if (!(stars[i].widget->flags & WIDGET_VISIBLE)) {
                                starIndex = i;
                                break;
                            }
                        }
                        flyingStar->SetVisible(true);
                        flyingStar->SetPosition(from + (starBacks[starIndex].widget->position - from) * missions.starProgress);
                        float small = (float)Hud::GetImageWidth((Hud::Image)0xc7) / Hud::GetImageWidth((Hud::Image)0xc6);
                        flyingStar->SetScale(small + (1.0f - small) * missions.starProgress);
                        break;
                    }
                    case 2: {
                        flyingStar->SetVisible(false);
                        stars[starIndex].widget->SetVisible(true);
                        AppMain::g_playerState.levelStars++;
                        ActivateGlow(starIndex);
                        missions.starIndex++;
                        if (missions.missionStars == 0)
                            missions.starIndex = -1;
                        if (starIndex == starCount - 1) {
                            AppMain::g_playerState.levelStars = 0;
                            AppMain::g_bCanShowAdvert = true;
                            bool lastLevel = false;
                            if ((u32)AppMain::g_playerState.multiplier <= 39) {
                                AppMain::g_playerState.multiplier++;
                                AppMain::g_playerState.playerLevel++;
                            } else {
                                AppMain::g_playerState.progress |= 1 << 31;
                                AppMain::g_playerState.dirty = true;
                                lastLevel = true;
                            }
                            Resource::SetupLocalNotification((Resource::NotificationMessageType)3, 432000, AppMain::g_playerState.playerLevel + 2, true,
                                                             GetLoc(0x74, Resource::GetLocale()), -1);
                            if (AppMain::g_playerState.multiplier == 2) {
                                if (!(AppMain::g_playerState.flags & 1)) {
                                    AppMain::g_playerState.flags |= 1;
                                    AppMain::g_playerState.dirty = true;
                                    AppMain::g_playerState.SaveState();
                                }
                            }
                            if (AppMain::g_playerState.multiplier == 20) {
                                if (!(AppMain::g_playerState.flags & 2)) {
                                    AppMain::g_playerState.flags |= 2;
                                    AppMain::g_playerState.dirty = true;
                                    AppMain::g_playerState.SaveState();
                                }
                            }
                            InitLevelUpTexts(lastLevel);
                            levelUp = true;
                            levelUpTime = 0;
                            glow.offset = levelText.offset;
                            if (titleText.widget->textSize.x > Hud::GetImageWidth((Hud::Image)0xc9) - 30.0f)
                                plate.widget->SetVisible(false);
                        } else {
                            if (missions.starIndex != -1) {
                                missions.challenges[0].stars[missions.starIndex].widget->SetVisible(false);
                                missions.starPhase = 1;
                            } else {
                                missions.starPhase = 3;
                            }
                            missions.starTime = 0;
                        }
                        SetNotifications();
                        break;
                    }
                    case 3:
                        if (missions.missionStars == 0) {
                            missions.SetMissionCompleteState(MissionWidgets::STATE_NEXT);
                        } else {
                            if (missions.starIndex == -1)
                                missions.starIndex = 0;
                            missions.challenges[0].stars[missions.starIndex].widget->SetVisible(false);
                            missions.starPhase = 1;
                            missions.starTime = 0;
                        }
                        break;
                }
            } else if (step == MissionWidgets::STATE_FINISHED) {
                SetState(STATE_CLOSE);
            }
        }
        if (state == STATE_LEVEL_LEAVES && done)
            SetState(STATE_REWARD);
        if (state == STATE_REWARD) {
            if (stateTime > 0.25f) {
                AnimateReward(deltaTime);
                rewardText.Update(alpha);
                UpdateGlow(alpha);
            }
            bool finished = false;
            if (box.phase == PopAnim::DONE) {
                finished = UpdateStarMove(deltaTime);
            } else {
                reward.Update(alpha);
                rewardShadow.Update(alpha);
                rewardTime = 0;
                rewardStart = reward.widget->GetPosition();
                reward.widget->SetRotation(0);
                reward.Angle() = 0;
                rewardStep = 0;
            }
            hintText.Update(alpha);
            bool skip = !wasTapped && tapped;
            if (finished || skip == true) {
                if (skip == true) {
                    stash.Refresh();
                    stash.highlight.Start(HIGHLIGHT_0, stash.heartImage);
                }
                SetState(STATE_REWARD_LEAVES);
                done = false;
                if (AppMain::g_playerState.playerLevel == 1) {
                    if (!AppMain::g_pNagPage->active && !GetPage(1)) {
                        AppMain::g_pNagPage->Setup(24, 0x52, 0x53, 0, false, -1, (Hud::Image)0, 0x51, (Hud::Image)0, 0);
                        PlaySound(0xc);
                        PushPage(AppMain::g_pNagPage, 1, true);
                    }
                    return 0;
                } else if ((u32)AppMain::g_playerState.playerLevel % 5 == 0 && !Resource::FacebookHasPublishPermissions() &&
                           Resource::IsInternetAvailable() == true) {
                    if (!AppMain::g_pNagPage->active && !GetPage(1)) {
                        AppMain::g_pNagPage->Setup(NAG_FACEBOOK, 0x34, -1, 1, true, 0xd5, (Hud::Image)0, 0x33, (Hud::Image)0, 0);
                        PushPage(AppMain::g_pNagPage, 1, true);
                    }
                    return 0;
                }
            }
        }
        if (state == STATE_REWARD_LEAVES) {
            AnimateReward(deltaTime);
            rewardText.Update(alpha);
            UpdateGlow(alpha);
            if (rewardStep == 3) {
                reward.Update(alpha);
            } else {
                u32 rewardAlpha = (int)(GetFade(reward.scale) * 255.0f);
                if (rewardAlpha > alpha)
                    rewardAlpha = alpha;
                u32 colour = (rewardAlpha << 24) | 0xffffff;
                reward.widget->textColour = colour;
                reward.widget->colour = colour;
            }
            rewardShadow.Update(alpha < 0x78 ? alpha : 0x78);
            hintText.Update(alpha);
            if (done == true) {
                if (missions.missionStars) {
                    SetState(STATE_OPEN);
                    nextStars = true;
                    missions.skipPie = true;
                    missions.SetMissionCompleteState(MissionWidgets::STATE_APPEAR);
                } else if (missions.AdvanceMissionIndex() == true) {
                    SetState(STATE_CLOSE);
                } else {
                    SetState(STATE_OPEN);
                }
            }
        }
        if (state == STATE_CLOSE && done)
            SetState(STATE_NEW_MISSIONS);
        if (state == STATE_NEW_MISSIONS) {
            if (missions.UpdateMissionComplete(deltaTime, false, false) == -1) {
                SetState(STATE_FINISHED);
                done = true;
            }
        }
        if (state == STATE_FINISHED && done) {
            results.unknownBc0 = true;
            PushPage(&results, 0, true);
        }
    }
    missions.OnUpdate(deltaTime);
    wasTapped = tapped;
    return 0;
}

/** The number of the level fades, and "level complete" pops up. */
void MissionComplete::UpdateLevelUp(float deltaTime) {
    if (!levelUp)
        return;
    if (levelText.widget->flags & WIDGET_VISIBLE) {
        levelText.scale -= deltaTime * 6.0f;
        if (levelText.scale <= 0.05f) {
            levelText.widget->SetVisible(false);
            titleText.widget->SetVisible(true);
            glow.widget->SetVisible(true);
            titleText.ticks = 0;
            PlaySound(0x58);
        }
        u32 colour = ((int)(GetFade(levelText.scale) * 255.0f) << 24) | 0xffffff;
        levelText.widget->textColour = colour;
        levelText.widget->colour = colour;
    } else {
        switch (titleText.ticks) {
            case 0: {
                titleText.scale += deltaTime * 6.0f;
                if (titleText.scale >= 1.75f) {
                    titleText.scale = 1.75f;
                    titleText.ticks = 1;
                }
                u32 colour = ((int)(GetFade(titleText.scale) * 255.0f) << 24) | 0xffffff;
                titleText.widget->textColour = colour;
                titleText.widget->colour = colour;
                glow.scale = titleText.scale;
                break;
            }
            case 1:
                titleText.scale -= deltaTime * 6.0f;
                if (titleText.scale <= 1.0f) {
                    titleText.scale = 1.0f;
                    titleText.ticks = 2;
                    levelUpTime = 0;
                    glow.ticks = 0;
                }
                glow.scale = titleText.scale;
                break;
            case 2: {
                float wave = sinf(glow.ticks * (3.14159f / 180.0f)) * 0.1f;
                titleText.scale = wave * -0.75f + 1.0f;
                glow.scale = wave + 1.0f;
                glow.ticks = (glow.ticks + 10) % 360;
                if (levelUpTime > 0.5f) {
                    state = STATE_LEVEL_LEAVES;
                    box.phase = PopAnim::SHRINK;
                    stateTime = 0;
                    levelUp = false;
                }
                break;
            }
        }
        u32 colour = ((int)(GetFade(glow.scale) * 255.0f) << 24) | 0xffffff;
        glow.widget->textColour = colour;
        glow.widget->colour = colour & 0xb0ffffff;
    }
    levelUpTime += deltaTime;
}

void MissionComplete::ActivateGlow(u32 star) {
    if (star < STARS) {
        stars[star].widget->SetVisible(true);
        ringActive = true;
        ring->SetVisible(true);
        ring->SetScale(2.81f);
        ring->SetPosition(starBacks[star].widget->GetPosition());
        ring->colour = COLOUR_WHITE;
        PlaySound(0x59);
    }
}

void MissionComplete::SetState(u32 newState) {
    state = newState;
    switch (newState) {
        case STATE_OPEN:
            ShowStoneDialogContents(0);
            InitLevelUpTexts(false);
            box.phase = PopAnim::GROW;
            PlaySound(0x51);
            break;
        case STATE_REWARD:
            SetConfetti(true);
            PlaySound(0x57);
            ShowStoneDialogContents(1);
            box.phase = PopAnim::GROW;
            rewardText.widget->SetVisible(true);
            rewardText.Update(0);
            rewardText.ticks = 0;
            rewardText.scale = 0;
            hintText.widget->SetVisible(true);
            glow.offset = rewardText.offset;
            glow.widget->SetVisible(true);
            glow.scale = 0;
            rewardAnim = PopAnim();
            break;
        case STATE_REWARD_LEAVES:
            SetConfetti(false);
            box.phase = PopAnim::SHRINK;
            box.speed = 2.4f;
            PlaySound(0x52);
            break;
        case STATE_CLOSE:
            stash.SetVisible(false);
            PlaySound(0x52);
            box.phase = PopAnim::SHRINK;
            break;
        case STATE_LEVEL_LEAVES:
        case STATE_FINISHED:
            box.phase = PopAnim::SHRINK;
            break;
        case STATE_NEW_MISSIONS:
            missions.SetMissionCompleteState(MissionWidgets::STATE_NEW_MISSIONS);
            missions.OnUpdate(1.0f / 60.0f);
            break;
    }
    stateTime = 0;
}

/** What is on the stone panel: 0 the level and its stars, 1 the reward. */
void MissionComplete::ShowStoneDialogContents(int contents) {
    FVec2 place((starCount + 1) * -80.0f * 0.5f, 38.0f);
    bool level = false;
    bool showReward = false;
    if (contents == 0)
        level = true;
    else if (contents == 1)
        showReward = true;
    u32 earned = AppMain::g_playerState.levelStars;
    u16 alpha = (int)(GetFade(box.scale) * 255.0f);
    for (u32 i = 0; i < STARS; i++) {
        bool showBack = (i < starCount) & level;
        bool showStar = (i < earned) & level;
        if (showBack) {
            place.x += 80.0f;
            stars[i].offset = place;
            stars[i].Update(alpha);
            starBacks[i].offset = place;
            starBacks[i].Update(alpha);
        }
        stars[i].widget->SetVisible(showStar);
        starBacks[i].widget->SetVisible(showBack);
    }
    levelText.widget->SetVisible(level);
    titleText.widget->SetVisible(level);
    plate.widget->SetVisible(level);
    reward.widget->SetVisible(showReward);
    reward.offset = rewardOffset;
    rewardShadow.widget->SetVisible(showReward);
    rewardText.widget->SetVisible(false);
    hintText.widget->SetVisible(false);
    glow.widget->SetVisible(false);
}

void MissionComplete::InitLevelUpTexts(bool lastLevel) {
    int level = AppMain::g_playerState.playerLevel;
    levelText.scale = 1.0f;
    levelText.widget->SetVisible(true);
    float size;
    if (lastLevel == true) {
        titleText.widget->SetText(GetLoc(0x13c, Resource::GetLocale()));
        reward.widget->SetImage(CHEST_IMAGE);
        rewardShadow.widget->SetImage(CHEST_IMAGE);
        hintText.widget->SetText(0x22c);
        size = 0.6f;
    } else {
        titleText.widget->SetText(0x13f);
        snprintf(levelString, 32, GetLoc(0x13d, Resource::GetLocale()), level + 1);
        levelText.widget->SetText(levelString);
        reward.widget->SetImage((Hud::Image)0xcb);
        rewardShadow.widget->SetImage((Hud::Image)0xcb);
        hintText.widget->SetText(0x142);
        size = 1.0f;
    }
    rewardShadow.scale = size;
    reward.scale = size;
    levelUp = false;
    titleText.widget->SetVisible(false);
    glow.widget->SetVisible(false);
    titleText.scale = 0.05f;
    glow.scale = 0.05f;
    rewardText.widget->SetVisible(false);
}

}
