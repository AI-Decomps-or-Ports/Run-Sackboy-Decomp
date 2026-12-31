#include "MenuMissionWidgets.h"
#include <math.h>

namespace Menu {

EMIT static MissionWidgets* CreateMissionWidgets() { return new MissionWidgets; }

void MissionWidgets::SetVisible(bool visible) {
    if (!visible) {
        background->SetVisible(false);
        titleText.widget->SetVisible(false);
        for (u32 i = 0; i < MISSIONS; i++)
            challenges[i].SetVisible(false, i);
        pie.widget->SetVisible(false);
        pieBack.widget->SetVisible(false);
        completeText.widget->SetVisible(false);
        percentText.widget->SetVisible(false);
        titleLine.widget->SetVisible(false);
        levelInfo.SetVisible(false);
    } else {
        titleLine.widget->SetVisible(true);
        titleText.widget->SetVisible(true);
        OnBeginEnter(showFinished);
    }
}

void MissionWidgets::ChallengeText::SetVisible(bool visible, u32 mission) {
    text.widget->SetVisible(visible);
    progress.widget->SetVisible(visible);
    tick.widget->SetVisible(visible);
    for (int i = 0; i < MAX_STARS; i++) {
        starBacks[i].widget->SetVisible(visible);
        stars[i].widget->SetVisible(visible);
    }
    line.widget->SetVisible(visible);
    doneStamp.widget->SetVisible(visible);
    starPanel.widget->SetVisible(visible);
    bool skip = false;
    if (visible == true && !AppMain::g_playerState.IsMissionDone(mission))
        skip = canSkip;
    skipButton.widget->SetVisible(skip);
    skipImage.widget->SetVisible(skip);
}

/** Moves everything with the box. The skip button changes between "skip" and the price. */
void MissionWidgets::ChallengeText::UpdateScalePosAlpha(u16 alpha) {
    u32 colour = (alpha << 24) | 0xffffff;
    text.Update(colour);
    progress.Update(colour);
    tick.Update(colour);
    for (int i = 0; i < MAX_STARS; i++) {
        starBacks[i].Update(colour);
        stars[i].Update(colour);
    }
    line.Update();
    line.widget->colour = (alpha << 24) | LINE_COLOUR;
    doneStamp.Update(colour);
    starPanel.Update(colour);
    if (skipButton.widget->flags & WIDGET_VISIBLE) {
        PrintNumber(AppMain::CalcSkipCost(), skipCostString);
        float width = skipButton.widget->textSize.x;
        float otherWidth;
        if (skipButton.widget->stringId == SKIP_TEXT) {
            skipButton.widget->SetText(skipCostString);
            otherWidth = skipButton.widget->textSize.x;
            skipButton.widget->SetText(SKIP_TEXT);
        } else {
            skipButton.widget->SetText(SKIP_TEXT);
            otherWidth = skipButton.widget->textSize.x;
            skipButton.widget->SetText(skipCostString);
        }
        if (otherWidth > width)
            width = otherWidth;
        skipButton.widget->SetWidth(width + 30.0f);
        skipButton.Update(colour);
        float fade = skipAlpha;
        skipImage.Update();
        u32 fadeColour = ((int)(fade * 255.0f) << 24) | 0xffffff;
        skipImage.widget->textColour = fadeColour;
        skipImage.widget->colour = fadeColour;
        skipButton.widget->textColour = fadeColour;
        if (page->pressedWidget == skipButton.widget) {
            skipButton.widget->colour = Colour(COLOUR_PINK);
            skipImage.scale = 0.4f;
        } else {
            skipButton.widget->colour = Colour(COLOUR_SKIP);
            skipImage.scale = 0.5f;
        }
        if (skipButton.widget->stringId == SKIP_TEXT) {
            skipImage.widget->textColour = 0xffffff;
            skipImage.widget->colour = 0xffffff;
        } else {
            skipImage.widget->colour = fadeColour;
        }
    }
}

void MissionWidgets::LevelInfo::Init(Page* page, Widget* parent, u32 transition) {
    Widget* w = page->AddText(FVec2(0, 0), 1.0f, -1, transition);
    w->SetFont(7);
    w->SetTextAlign(ALIGN_CENTRE_Y);
    text.widget = w;
    page->MoveToTop(w);
    text.parent = parent;
    for (int i = 0; i < LEVEL_STARS; i++) {
        w = page->AddImage(STAR_IMAGE, FVec2(0, 0), -1, transition);
        w->align = ALIGN_CENTRE;
        stars[i].widget = w;
        stars[i].offset.y = 0;
        page->MoveToTop(w);
        stars[i].parent = text.widget;
    }
    SetVisible(false);
}

void MissionWidgets::LevelInfo::SetLevel(u32 level, u32 starCount) {
    snprintf(string, sizeof string, GetLoc(0x13b, Resource::GetLocale()), level + 1);
    text.widget->SetText(string);
    float x = text.widget->textSize.x + 50.0f;
    for (u32 i = 0; i < LEVEL_STARS; i++) {
        float starScale;
        if (i < starCount) {
            stars[i].widget->SetImage(STAR_IMAGE);
            starScale = (float)Hud::GetImageWidth(STAR_BACK_IMAGE) / Hud::GetImageWidth((Hud::Image)0xc6) * 1.25f;
        } else {
            stars[i].widget->SetImage(STAR_BACK_IMAGE);
            starScale = 1.25f;
        }
        stars[i].scale = starScale;
        stars[i].offset.x = x + i * 35.0f;
    }
}

/** Builds the list: a box with a row for each mission. */
void MissionWidgets::Init(Page* newPage, float x, float y, bool allowSkip, u32 transition, u32 finished) {
    page = newPage;
    position.x = x;
    position.y = y;
    float screenWidth = AppMain::GetLogicalWidth();
    float screenHeight = AppMain::GetLogicalHeight();
    canSkip = allowSkip;
    showFinished = finished;

    Widget* w = page->AddText(FVec2(x + 10.0f, y + 10.0f), 1.0f, 0x113, transition);
    w->SetFont(7);
    titleText.widget = w;
    w->SetTextAlign(0);
    w = page->AddImage((Hud::Image)0x16, FVec2(x + 320.0f, w->position.y + 30.0f), -1, TRANSITION_FADE);
    w->transition = transition;
    w->align = ALIGN_CENTRE;
    w->SetVisible(true);
    w->colour = 0xff000000 | LINE_COLOUR;
    titleLine.widget = w;

    float starScale = (float)Hud::GetImageWidth(STAR_BACK_IMAGE) / Hud::GetImageWidth((Hud::Image)0xc6);
    float rowY = y + 50.0f;
    FVec2 origin(0, 0);
    for (u32 i = 0; i < MISSIONS; i++) {
        ChallengeText& c = challenges[i];
        c.canSkip = canSkip;
        w = page->AddImage((Hud::Image)0x27, origin, -1, transition);
        w->align = ALIGN_CENTRE;
        w->SetVisible(false);
        c.skipImage.widget = w;
        c.skipImage.scale = 0.5f;
        w = page->AddBox(origin, FVec2(50.0f, 50.0f), GetLoc(SKIP_TEXT, Resource::GetLocale()), transition);
        w->SetBorder((Hud::Image)0x165);
        w->align = ALIGN_RIGHT | ALIGN_CENTRE_Y;
        w->SetTextAlign(ALIGN_CENTRE);
        w->textPlacement = TEXT_CENTRE;
        w->SetVisible(false);
        w->SetFont(1);
        w->SetFlag(WIDGET_TOUCH_BOX);
        w->colour = Colour(COLOUR_SKIP);
        c.skipButton.widget = w;
        PrintNumber(AppMain::CalcSkipCost(), c.skipCostString);
        c.skipButton.widget->SetText(c.skipCostString);
        c.skipButton.widget->SetWidth(c.skipButton.widget->textSize.x + 30.0f);
        c.skipAlpha = i * -0.333333f + 1.0f;

        w = page->AddImage((Hud::Image)0xbe, origin, 0x146, transition);
        w->align = ALIGN_CENTRE;
        w->textPlacement = TEXT_CENTRE;
        w->SetTextAlign(ALIGN_CENTRE);
        w->SetVisible(false);
        w->SetFont(0x10);
        w->textOffset.y = 1.0f;
        w->textColour = COLOUR_WHITE;
        c.doneStamp.widget = w;
        w = page->AddText(origin, 1.0f, -1, transition);
        w->SetFont(0x15);
        w->SetTextAlign(ALIGN_CENTRE_Y);
        c.text.widget = w;
        w = page->AddText(origin, 1.0f, "0/0", transition);
        w->SetFont(1);
        w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
        c.progress.widget = w;
        w = page->AddImage((Hud::Image)1, origin, -1, transition);
        w->align = ALIGN_RIGHT | ALIGN_CENTRE_Y;
        w->SetVisible(false);
        c.tick.widget = w;
        w = page->AddImage((Hud::Image)0x18, origin, -1, TRANSITION_FADE);
        w->transition = transition;
        w->align = ALIGN_CENTRE;
        w->SetVisible(false);
        w->colour = LINE_COLOUR;
        c.line.widget = w;
        for (int j = 0; j < MAX_STARS; j++) {
            w = page->AddImage(STAR_IMAGE, origin, -1, transition);
            w->align = ALIGN_CENTRE;
            w->SetVisible(false);
            c.stars[j].widget = w;
            c.stars[j].scale = starScale;
        }
        for (int j = 0; j < MAX_STARS; j++) {
            w = page->AddImage(STAR_BACK_IMAGE, origin, -1, transition);
            w->align = ALIGN_CENTRE;
            w->SetVisible(true);
            c.starBacks[j].widget = w;
        }
        w = page->AddImage((Hud::Image)0x6b, origin, -1, transition);
        w->align = ALIGN_CENTRE;
        w->SetVisible(true);
        c.starPanel.widget = w;

        c.skipButton.widget->SetText(c.skipCostString);
        float width = c.skipButton.widget->textSize.x;
        c.skipButton.widget->SetText(SKIP_TEXT);
        c.skipButton.widget->SetWidth(width + 30.0f);
        rowY += ROW_HEIGHT;
    }

    w = page->AddImage((Hud::Image)0x29, FVec2(screenWidth * 0.5f, screenHeight * 0.5f), -1, TRANSITION_FADE);
    w->transition = transition;
    w->colour = PIE_COLOUR;
    w->SetFlag(WIDGET_PIE_CHART);
    w->SetFlag(WIDGET_IMAGE, false);
    w->SetScale(1.0f);
    w->align = ALIGN_CENTRE;
    pie.widget = w;
    w = page->AddImage((Hud::Image)0x29, FVec2(screenWidth * 0.5f, screenHeight * 0.5f), -1, TRANSITION_FADE);
    w->transition = transition;
    w->colour = PIE_BACK_COLOUR;
    w->SetFlag(WIDGET_PIE_CHART);
    w->SetFlag(WIDGET_IMAGE, false);
    w->SetScale(1.0f);
    w->SetRotation(0);
    w->align = ALIGN_CENTRE;
    pieBack.widget = w;
    pie.offset = FVec2(-45.0f, 40.0f);
    pieBack.offset = FVec2(-45.0f, 40.0f);

    w = page->AddText(FVec2(screenWidth * 0.5f, screenHeight * 0.5f), 1.0f, -1, transition);
    w->SetFont(1);
    w->textColour = COLOUR_WHITE;
    w->SetScale(1.0f);
    w->SetTextAlign(ALIGN_CENTRE_Y);
    percentText.widget = w;
    percentText.offset = FVec2(0, 30.0f);
    w = page->AddText(FVec2(screenWidth * 0.5f, screenHeight * 0.5f), 1.0f, 0x140, transition);
    w->SetFont(1);
    w->textColour = COLOUR_WHITE;
    w->SetScale(1.0f);
    w->SetTextAlign(ALIGN_CENTRE_Y);
    completeText.widget = w;
    completeText.offset = FVec2(0, 50.0f);

    height = rowY - y + 20.0f;
    w = page->AddBox(FVec2(x + 320.0f, height * 0.5f + y), FVec2(640.0f, height), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0xc);
    w->transition = transition;
    w->align = ALIGN_CENTRE;
    background = w;
    w = page->AddBox(FVec2(x + 320.0f, position.y + height * 0.5f), FVec2(217.0f, 70.0f), "", transition);
    w->SetBorder((Hud::Image)0x165);
    w->SetText(0x149);
    w->textPlacement = TEXT_CENTRE;
    w->align = ALIGN_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->SetVisible(false);
    w->SetFont(0xd);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->SetFlag(WIDGET_BACK_BUTTON);
    continueButton = w;
    page->MoveToTop(w);

    for (int i = 0; i < MISSIONS; i++)
        challenges[i].SetParent(background, page);
    titleText.parent = background;
    titleLine.parent = background;
    pie.parent = background;
    pieBack.parent = background;
    completeText.parent = background;
    percentText.parent = background;
    levelInfo.Init(page, background, transition);
    anyDone = false;
    phase = PHASE_DONE;
    skipRequested = false;
    continuePressed = false;
    SetAllSkipButtonsEnabled(false);
    OnBeginEnter(showFinished);
    OnUpdate(1.0f / 60.0f);
    levelInfo.SetVisible(false);
    confirm.stash.SetTransition(0);
}

/** Asks whether to skip a mission, or goes on after the finished missions. */
bool MissionWidgets::OnRelease(Widget* widget) {
    for (u32 i = 0; i < MISSIONS; i++) {
        if (challenges[i].skipButton.widget == widget) {
            MissionInfo* mission = _GetMission(AppMain::g_playerState.missions.slots[i].id, 0);
            u32 cost = AppMain::CalcSkipCost();
            confirm.previewImage->SetImage((Hud::Image)(i + 0x68));
            confirm.previewOffset.x = 0;
            confirm.previewOffset.y = -20.0f;
            confirm.SetCost(cost);
            snprintf(skipTitle, sizeof skipTitle, GetLoc(0x8c, Resource::GetLocale()), i + 1);
            confirm.titleText->SetText(skipTitle);
            char number1[16], number2[16], number3[16];
            PrintNumber(mission->targets[0], number1);
            PrintNumber(mission->targets[1], number2);
            PrintNumber(mission->targets[2], number3);
            snprintf(skipDescription, sizeof skipDescription, GetLoc(mission->textId, Resource::GetLocale()), number1, number2, number3);
            confirm.descriptionText->SetText(skipDescription);
            u32 bubbles = AppMain::g_playerState.bubbles;
            Page* question = &confirm;
            if (cost > bubbles) {
                confirm.kind = 1;
                confirm.SetCost(cost);
                AppMain::GetCantAffordNeedBubblesString(cost - bubbles, productId, productBubbles);
                confirm.questionText->SetText(g_menuColours.cantAffordText);
            } else {
                confirm.SetCost(cost);
                confirm.kind = 0;
                confirm.questionText->SetText(0x8b);
                confirm.action = 2;
            }
            skipRequested = true;
            skipIndex = i;
            PushPage(question, 0, true);
            return true;
        }
    }
    if (continueButton == widget)
        continuePressed = true;
    return false;
}

void MissionWidgets::SetAllSkipButtonsEnabled(bool enabled) {
    for (int i = 0; i < MISSIONS; i++) {
        Widget* button = challenges[i].skipButton.widget;
        button->SetEnabled(enabled);
        button->SetFlag(WIDGET_TOUCH_BOX);
        challenges[i].skipButton.widget->SetVisible(enabled);
        challenges[i].skipImage.widget->SetVisible(enabled);
    }
    if (enabled == true)
        HideSkipBtnOnFinishedMissions();
}

void MissionWidgets::HideSkipBtnOnFinishedMissions() {
    for (int i = 0; i < MISSIONS; i++) {
        bool canBeSkipped = !AppMain::g_playerState.IsMissionDone(i);
        Widget* button = challenges[i].skipButton.widget;
        button->SetEnabled(canBeSkipped);
        button->SetFlag(WIDGET_TOUCH_BOX);
        challenges[i].skipButton.widget->SetVisible(canBeSkipped);
        challenges[i].skipImage.widget->SetVisible(canBeSkipped);
    }
}

/** Centres the box, or the box together with the skip buttons that stick out on its left. */
void MissionWidgets::CenterBackgroundX(bool force) {
    bool withSkip = false;
    if (force || (AppMain::g_playerState.progress & PROGRESS_TUTORIAL_DONE)) {
        for (u32 i = 0; i < MISSIONS; i++) {
            if (!AppMain::g_playerState.IsMissionDone(i)) {
                withSkip = true;
                break;
            }
        }
    }
    if (background) {
        FVec2 newPosition(AppMain::GetLogicalWidth() * 0.5f, background->GetPosition().y);
        if (withSkip == true)
            newPosition.x = newPosition.x + challenges[0].skipButton.widget->size.x * 0.5f + 10.0f;
        background->SetPosition(newPosition);
    }
}

/** Shows the list on its own: it grows in the middle of the screen. */
void MissionWidgets::SetShowJustMissions() {
    state = STATE_NEW_MISSIONS;
    stateTime = 0;
    OnBeginEnter(0);
    titleText.widget->SetVisible(true);
    titleLine.widget->SetVisible(true);
    for (u32 i = 0; i < MISSIONS; i++) {
        challenges[i].tick.widget->SetVisible(false);
        UpdateDoneStamp(i);
        challenges[i].skipAlpha = i * -0.25f + 1.0f;
        challenges[i].doneStamp.ticks = i * 30;
        challenges[i].skipButton.widget->SetText(SKIP_TEXT);
        challenges[i].skipButton.ticks = 0;
    }
    StartGrowing();
    FVec2 centre(AppMain::GetLogicalWidth() * 0.5f, AppMain::GetLogicalHeight() * 0.5f - 30.0f);
    background->SetPosition(centre);
    CenterBackgroundX(false);
    PlaySound(0x51);
}

/** Goes on to the next finished mission that has not been shown. Returns whether there is none. */
bool MissionWidgets::AdvanceMissionIndex() {
    if (missionIndex >= 0) {
        int slot = missionIndex;
        if (AppMain::g_playerState.IsMissionDone(slot) && !AppMain::g_playerState.missions.slots[slot].celebrated)
            AppMain::g_playerState.missions.slots[missionIndex].celebrated = true;
    }
    for (u32 i = 0; i < MISSIONS; i++) {
        if (AppMain::g_playerState.IsMissionDone(i) && !AppMain::g_playerState.missions.slots[i].celebrated) {
            int id = AppMain::g_playerState.missions.slots[i].id;
            if (id >= 0) {
                missionId = id;
                missionIndex = i;
                missionStars = _GetMission(id, 0)->stars;
            }
            return false;
        }
    }
    return true;
}

/** Skips the mission if the player agreed. Returns whether a pack of bubbles is being bought instead. */
bool MissionWidgets::HandlePurchase() {
    if (confirm.confirmed && !confirm.refused) {
        if (confirm.kind == 1) {
            if (Resource::IapRequestPurchase(Resource::IapFindProduct(productId)) == true) {
                AppMain::g_playerState.stats[94] = 0;
                AppMain::g_playerState.dirty = true;
                return true;
            }
            if (!Resource::IsInternetAvailable())
                Resource::ShowSystemNoInternet();
            else if (!Resource::IapAvailable())
                Resource::ShowSystemIapUnavailable();
            else if (!Resource::IapProductDataAvailable())
                Resource::ShowSystemIapNoProductData();
            else
                Resource::ShowSystemGenericIapError();
        } else if (confirm.kind == 0) {
            MissionInfo* mission = _GetMission(AppMain::g_playerState.missions.slots[skipIndex].id, 0);
            bool done = true;
            MissionSlot& slot = AppMain::g_playerState.missions.slots[skipIndex];
            for (int part = 0; part < mission->partCount; part++) {
                if (!slot.done[part]) {
                    done = false;
                    break;
                }
            }
            if (!done) {
                slot.celebrated = false;
                for (int part = 0; part < 3; part++)
                    slot.done[part] = true;
                u32 cost = AppMain::CalcSkipCost();
                AppMain::SpendBubbles(cost);
                AppMain::g_playerState.skipCount++;
                AppMain::g_playerState.SaveState();
                AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)3, "Game");
                AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)5, GameConfig::GetAnalyticsReportCode());
                char label[64];
                sprintf(label, "Mission %d", AppMain::g_playerState.missions.slots[skipIndex].id);
                if (AppMain::GetPaused())
                    AppMain::g_analytics.SendEvent((AnalyticsTracker)1, "MissionSkip", "PauseMenu", label, cost);
                else if (AppMain::IsGameScreen() && AppMain::g_pGame->postRaceScreenActive)
                    AppMain::g_analytics.SendEvent((AnalyticsTracker)1, "MissionSkip", "PostRace", label, cost);
                else
                    AppMain::g_analytics.SendEvent((AnalyticsTracker)1, "MissionSkip", "Intro", label, cost);
            }
        }
    }
    return false;
}

/** Whether the first part of a mission is met. */
static inline bool IsTargetMet(const MissionInfo* mission, int value) {
    switch (mission->compare[0]) {
        case COMPARE_EQUAL: return mission->targets[0] == value;
        case COMPARE_NOT_EQUAL: return mission->targets[0] != value;
        case COMPARE_GREATER: return mission->targets[0] < value;
        case COMPARE_LESS: return mission->targets[0] > value;
        case COMPARE_LESS_EQUAL: return mission->targets[0] >= value;
        case COMPARE_GREATER_EQUAL: return mission->targets[0] <= value;
    }
    return false;
}

/** Fills the list in. Later the box shows either all three missions or the finished ones one by one. */
void MissionWidgets::OnBeginEnter(u32 finished) {
    showFinished = finished;
    skipPie = false;
    for (int i = 0; i < MISSIONS; i++)
        challenges[i].SetParent(background, page);
    int doneCount = 0;
    if (showFinished) {
        levelInfo.SetVisible(false);
        starIndex = 0;
        AppMain::g_playerState.missionsDone = 0;
        for (int i = 0; i < MISSIONS; i++) {
            if (AppMain::g_playerState.IsMissionDone(i)) {
                doneCount++;
                AppMain::g_playerState.missionsDone |= 1 << i;
            }
        }
        stateTime = 0;
        SetMissionCompleteState(STATE_HIDDEN);
        background->SetHeight(136.0f);
        background->SetPosition(FVec2(position.x + background->size.x * 0.5f, position.y + height * 0.5f));
    } else {
        levelInfo.SetVisible(true);
        levelInfo.SetLevel(AppMain::g_playerState.playerLevel, AppMain::g_playerState.levelStars);
        pie.widget->SetVisible(false);
        pieBack.widget->SetVisible(false);
        completeText.widget->SetVisible(false);
        percentText.widget->SetVisible(false);
        if (state != STATE_NEW_MISSIONS && state != STATE_LEAVE) {
            scale = 1.0f;
            phase = PHASE_DONE;
            continuePressed = false;
            continueButton->SetVisible(false);
        }
        float rowY = 0;
        for (int i = 0; i < MISSIONS; i++) {
            MissionInfo* mission = _GetMission(AppMain::g_playerState.missions.slots[i].id, 0);
            int value;
            if (GetPlayerStatDataType((PlayerStatType)mission->stats[0]))
                value = (int)AppMain::g_playerState.missions.slots[i].progress[0].f;
            else
                value = AppMain::g_playerState.missions.slots[i].progress[0].i;
            if (IsTargetMet(mission, value))
                value = mission->targets[0];
            ChallengeText& c = challenges[i];
            if (AreAllPartsDone(mission, AppMain::g_playerState.missions.slots[i])) {
                c.tick.widget->SetVisible(true);
                c.progress.widget->SetVisible(false);
                c.doneStamp.widget->SetVisible(false);
                _GetMission(AppMain::g_playerState.missions.slots[i].id, 0);
                doneCount++;
            } else {
                UpdateDoneStamp(i);
                c.tick.widget->SetVisible(false);
                c.progress.widget->SetVisible(true);
                char* text = c.progressString;
                if (value != -1 && mission->compare[0] == COMPARE_GREATER_EQUAL)
                    sprintf(text, "%d%%", (int)((float)value / (float)mission->targets[0] * 100.0f));
                else
                    strcpy(text, "-");
                c.progress.widget->SetText(text);
            }
            char number1[16], number2[16], number3[16];
            PrintNumber(mission->targets[0], number1);
            PrintNumber(mission->targets[1], number2);
            PrintNumber(mission->targets[2], number3);
            snprintf(c.string, sizeof c.string, GetLoc(mission->textId, Resource::GetLocale()), number1, number2, number3);
            c.text.widget->SetText(c.string);
            c.text.widget->SetVisible(true);
            c.starPanel.widget->SetVisible(true);
            c.line.widget->SetVisible(false);
            for (int j = 0; j < MAX_STARS; j++) {
                c.stars[j].widget->SetVisible(mission->stars > j);
                c.starBacks[j].widget->SetVisible(false);
            }
            rowY += ROW_HEIGHT;
        }
        background->SetHeight(rowY + 60.0f);
        background->SetVisible(true);
    }

    float starScale = (float)Hud::GetImageWidth(STAR_BACK_IMAGE) / Hud::GetImageWidth((Hud::Image)0xc6);
    for (int i = 0; i < MISSIONS; i++)
        for (int j = 0; j < MAX_STARS; j++)
            challenges[i].stars[j].widget->SetScale(starScale);
    if (challenges[1].text.widget->flags & WIDGET_VISIBLE)
        challenges[0].line.widget->SetVisible(true);
    if (challenges[2].text.widget->flags & WIDGET_VISIBLE)
        challenges[1].line.widget->SetVisible(true);
    titleText.widget->SetText(0x113);
    anyDone = doneCount > 0;
}

/** Runs the show of finished missions. In automatic mode a tap goes on, otherwise the button. */
void MissionWidgets::UpdateMissionComplete(float deltaTime, bool tapped, bool automatic) {
    int oldPhase = phase;
    bool phaseDone = false;
    if (phase == PHASE_GROW) {
        scale += scaleSpeed * deltaTime;
        if (scale > 1.0f)
            phase = PHASE_BOUNCE;
    }
    if (phase == PHASE_BOUNCE) {
        scale += scaleSpeed * deltaTime;
        scaleSpeed += deltaTime * -18.0f;
        if (scale < 1.0f) {
            scale = 1.0f;
            scaleSpeed = 2.4f;
            phase = PHASE_DONE;
            phaseDone = true;
        }
    } else if (phase == PHASE_SHRINK) {
        scale -= scaleSpeed * deltaTime;
        if (scale <= 0.05f) {
            scale = 0.05f;
            phase = PHASE_DONE;
            phaseDone = true;
        }
    } else {
        phaseDone = phase == PHASE_DONE;
    }
    background->SetScale(scale);
    bool justDone = phaseDone && oldPhase != PHASE_DONE;

    if (state == STATE_APPEAR) {
        if (skipPie) {
            float alpha = (scale - 0.25f) * 2.0f;
            if (alpha > 1.0f)
                alpha = 1.0f;
            else if (alpha < 0)
                alpha = 0;
            background->SetHeight(220.0f);
            pie.scale = 1.0f;
            pieBack.scale = 1.05f;
            percentText.scale = 1.0f;
            completeText.scale = 1.0f;
            u32 colour = ((int)(alpha * 255.0f) << 24) | 0xffffff;
            pie.Update();
            pie.widget->textColour = colour;
            pie.widget->colour = PIE_COLOUR;
            completeText.Update(colour);
            percentText.Update(colour);
            pie.widget->SetRotation(0);
            pie.widget->SetVisible(true);
            completeText.widget->SetVisible(true);
            percentText.widget->SetVisible(true);
        }
        if (justDone) {
            if (skipPie) {
                state = STATE_STARS;
                stateTime = 0;
                starPhase = 0;
                starTime = 0;
                starProgress = 0;
                skipPie = false;
            } else {
                state = STATE_GROW;
                stateTime = 0;
            }
        }
    }
    if (state == STATE_GROW) {
        FVec2 size = background->GetSize();
        size.y += deltaTime * 300.0f;
        if (size.y >= 82.0f && size.y <= 102.0f) {
            challenges[0].line.widget->SetVisible(true);
            challenges[0].line.widget->colour = ((int)((size.y - 82.0f) / 20.0f * 255.0f) << 24) | LINE_COLOUR;
        }
        if (size.y > 220.0f) {
            SetMissionCompleteState(STATE_PIE);
            size.y = 220.0f;
        }
        background->SetSize(size);
    }
    if (state == STATE_PIE) {
        float rotation = pie.widget->rotation;
        float fade = stateTime * 12.0f;
        int alpha;
        pie.scale = fade;
        if (fade > 1.0f) {
            pie.scale = sinf(rotation * 10.0f) * 0.1f + 1.0f;
            fade = 1.0f;
            alpha = 255;
        } else {
            alpha = (int)(fade * 255.0f);
        }
        pieBack.scale = pie.scale * 1.05f;
        percentText.scale = fade;
        completeText.scale = fade;
        pie.Update();
        pieBack.Update();
        pie.widget->colour = PIE_COLOUR;
        pieBack.widget->colour = PIE_BACK_COLOUR;
        u32 colour = (alpha << 24) | 0xffffff;
        completeText.Update(colour);
        percentText.Update(colour);
        rotation -= deltaTime;
        if (rotation <= 0) {
            rotation = 0;
            state = STATE_STARS;
            stateTime = 0;
            starPhase = 0;
            starProgress = 0;
            starTime = 0;
        }
        sprintf(percentString, "%d%%", (int)((1.0f - rotation) * 100.0f));
        percentText.widget->SetText(percentString);
        pie.widget->SetRotation(rotation);
    }
    if (state == STATE_STARS) {
        starTime += deltaTime;
        switch (starPhase) {
            case 0:
                if (starTime > 0.25f) {
                    if (starIndex == -1)
                        starIndex = 0;
                    challenges[0].stars[starIndex].widget->SetVisible(false);
                    starTime = 0;
                    starPhase = 1;
                }
                break;
            case 1:
                starProgress += deltaTime * 3.0f;
                if (starProgress >= 1.0f) {
                    missionStars--;
                    starTime = 0;
                    starPhase = 2;
                    starProgress = 0;
                }
                break;
            case 2:
                state = STATE_7;
                stateTime = 0;
                phase = PHASE_SHRINK;
                PlaySound(0x52);
                starTime = 0;
                starPhase = 3;
                break;
        }
    }
    if (state == STATE_NEXT && justDone) {
        if (AdvanceMissionIndex() == true) {
            SetMissionCompleteState(STATE_HIDDEN);
            state = STATE_FINISHED;
            stateTime = 0;
        } else {
            SetMissionCompleteState(STATE_APPEAR);
        }
    }
    if (state == STATE_NEW_MISSIONS) {
        if (!automatic) {
            continueButton->colour = page->pressedWidget == continueButton ? Colour(COLOUR_PINK) : Colour(COLOUR_BLUE);
            continueButton->SetVisible(true);
        }
        if (continuePressed || (automatic && tapped)) {
            continueButton->SetVisible(false);
            continuePressed = false;
            state = STATE_LEAVE;
            stateTime = 0;
            phase = PHASE_SHRINK;
            PlaySound(0x52);
        }
    }
    if (state == STATE_LEAVE && justDone)
        SetMissionCompleteState(STATE_HIDDEN);
    if (state == STATE_7 && justDone)
        SetMissionCompleteState(STATE_HIDDEN);
    stateTime += deltaTime;
}

/** Puts everything in its place in the box and animates the stamps and skip buttons. */
void MissionWidgets::OnUpdate(float deltaTime) {
    if (showFinished) {
        for (int i = 0; i < MISSIONS; i++)
            HideDoneStamp(i);
    } else {
        OnBeginEnter(0);
    }
    if (state == STATE_HIDDEN)
        return;

    FVec2 half = background->size * 0.5f;
    float starWidth = Hud::GetImageWidth(STAR_BACK_IMAGE) - 4.0f;
    float left = 10.0f - half.x;
    float right = half.x - 30.0f;
    float starX = right - 165.0f + starWidth * 2.0f;
    for (int i = 0; i < MISSIONS; i++) {
        ChallengeText& c = challenges[i];
        MissionInfo* mission = _GetMission(showFinished ? missionId : AppMain::g_playerState.missions.slots[i].id, 0);
        int stars = mission->stars;
        float rowY = 70.0f - half.y + i * ROW_HEIGHT + 37.5f;
        c.skipButton.offset = FVec2(-24.0f - half.x, rowY - 8.0f);
        c.skipImage.offset = c.skipButton.offset + FVec2(7.0f, 0);
        c.doneStamp.offset = FVec2(half.x + 30.0f, rowY - 8.0f);
        c.text.offset = FVec2(left, rowY - 8.0f);
        c.progress.offset = FVec2(right, rowY - 10.0f);
        c.tick.offset = FVec2(right, rowY - 10.0f);
        c.line.offset = FVec2(0, c.tick.offset.y + 37.5f + 2.0f);
        c.starPanel.offset = FVec2(starX, rowY - 10.0f);
        FVec2 star(starX, rowY - 10.0f);
        switch (stars) {
            case 1:
                c.stars[0].offset = star;
                c.starBacks[0].offset = star;
                break;
            case 2:
                for (int j = 0; j < stars; j++) {
                    star.x = starWidth * 0.5f + starX + j * starWidth - starWidth;
                    c.stars[j].offset = star;
                    c.starBacks[j].offset = star;
                }
                break;
            case 3:
                star.y -= starWidth * 0.5f - 2.0f;
                for (int j = 0; j < stars; j++) {
                    c.stars[j].offset = star;
                    c.starBacks[j].offset = star;
                    if (j == 0) {
                        star.x += starWidth;
                    } else {
                        star = star + FVec2(starWidth * 0, starWidth - 2.0f);
                        star.x -= starWidth * 0.5f;
                    }
                }
                break;
        }
    }

    float fade = (background->scale - 0.25f) * 2.0f;
    if (fade > 1.0f)
        fade = 1.0f;
    else if (fade < 0)
        fade = 0;
    u32 alpha = (u32)(int)(fade * 255.0f);
    u32 colour = (alpha << 24) | 0xffffff;
    background->colour = colour;
    const float FADE_STEP = 0.0375f;
    for (int i = 0; i < MISSIONS; i++) {
        ChallengeText& c = challenges[i];
        if (c.skipButton.ticks == 1) {
            if (i == 0 || challenges[i - 1].skipAlpha < 0.7f) {
                c.skipAlpha -= FADE_STEP;
                if (c.skipAlpha <= 0) {
                    c.skipAlpha += FADE_STEP;
                    c.skipButton.ticks = 0;
                    if (c.skipButton.widget->stringId == SKIP_TEXT)
                        c.skipButton.widget->SetText(c.skipCostString);
                    else
                        c.skipButton.widget->SetText(SKIP_TEXT);
                }
            }
        } else if (c.skipButton.ticks == 0) {
            if (i == 0 || challenges[i - 1].skipAlpha > 0.3f) {
                c.skipAlpha += FADE_STEP;
                if (c.skipAlpha >= 1.0f) {
                    c.skipAlpha = 1.0f;
                    if (i != 0 || (challenges[1].skipAlpha == 1.0f && challenges[2].skipAlpha == 1.0f))
                        c.skipButton.ticks = 1;
                }
            }
        }
        c.UpdateScalePosAlpha(alpha);
        c.doneStamp.widget->textColour = colour;
    }

    titleText.offset = FVec2(left, 10.0f - half.y);
    titleLine.offset = FVec2(0, titleText.offset.y + 50.0f);
    titleText.Update(colour);
    titleLine.Update(colour);
    if (state != STATE_GROW && state != STATE_PIE) {
        pie.Update();
        pieBack.Update();
        pie.widget->colour = (alpha << 24) | (PIE_COLOUR & 0xffffff);
        pieBack.widget->colour = (alpha << 24) | (PIE_BACK_COLOUR & 0xffffff);
        completeText.Update(colour);
        percentText.Update(colour);
    }
    if (levelInfo.text.widget->flags & WIDGET_VISIBLE) {
        titleText.widget->SetVisible(false);
        levelInfo.text.offset = titleText.offset + FVec2(0, 20.0f);
        levelInfo.UpdateScalePosAlpha(colour);
    }

    Widget* stamp = challenges[0].doneStamp.widget;
    float oldScale = stamp->scale;
    float oldTextScale = stamp->textScale;
    challenges[0].doneStamp.widget->SetScale(1.0f);
    challenges[0].doneStamp.widget->SetTextScale(1.0f);
    float textWidth = challenges[0].doneStamp.widget->textSize.x;
    float textScale = textWidth - 44.0f > 0 ? 44.0f / textWidth : 1.0f;
    challenges[0].doneStamp.widget->SetScale(oldScale);
    challenges[0].doneStamp.widget->SetTextScale(oldTextScale);
    for (int i = 0; i < MISSIONS; i++) {
        AttachedWidget& w = challenges[i].doneStamp;
        if (w.widget->flags & WIDGET_VISIBLE) {
            if (w.ticks >= 0) {
                w.scale = sinf(w.ticks * (3.14159f / 180.0f)) * 0.1f + 1.0f;
                w.ticks = (w.ticks + 10) % 360;
                w.widget->SetTextScale(textScale);
            } else {
                w.ticks++;
            }
        }
    }
}

}
