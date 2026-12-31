#include "MenuDailyPrize.h"
#include "AppMainInline.h"

#include <math.h>

#include "DailyPlayTime.h"
#include "Resource.h"

namespace Menu {

EMIT static DailyPrizePage* CreateDailyPrizePage() { return new DailyPrizePage; }
EMIT static DailyPrizePageInfo* CreateDailyPrizePageInfo() { return new DailyPrizePageInfo; }

const u32 COLOUR_FADED = 0x7dffffff;
const u32 COLOUR_FADED_YELLOW = 0x7d64fffe;

/** Shows the box, marks the prizes of earlier days and lights up the one of today.
 *  ORIGINAL BEHAVIOR: on day 2 the texts "day 1" and on days 4 and 5 that of the day before are drawn faded, too. */
void DailyPrizePage::OnBeginEnter() {
    PlaySound(0x75);
    pop = PopAnim();
    unusedPop = PopAnim();
    titleText->SetVisible(true);
    titleText->SetScale(pop.scale);
    lineText->SetVisible(true);
    lineText->SetScale(pop.scale);
    box->SetVisible(true);
    box->SetScale(pop.scale);
    shadeImage->SetVisible(true);
    shadeImage->SetScale(pop.scale);
    Widget* w = takeButtons[0];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w->SetEnabled(false);
    w->colour = Colour(COLOUR_BLUE);
    w = takeButtons[1];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w->SetEnabled(false);
    w->colour = Colour(COLOUR_BLUE);
    w = takeButtons[2];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w->SetEnabled(false);
    w->colour = Colour(COLOUR_BLUE);
    w = takeButtons[3];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w->SetEnabled(false);
    w->colour = Colour(COLOUR_BLUE);
    w = takeButtons[4];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w->SetEnabled(false);
    w->colour = 0;
    w = prizes[0].image;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizes[1].image;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizes[2].image;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizes[3].image;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = chestImage;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizes[0].tickImage;
    w->SetScale(pop.scale);
    w->SetVisible(false);
    w = prizes[1].tickImage;
    w->SetScale(pop.scale);
    w->SetVisible(false);
    w = prizes[2].tickImage;
    w->SetScale(pop.scale);
    w->SetVisible(false);
    w = prizes[3].tickImage;
    w->SetScale(pop.scale);
    w->SetVisible(false);
    w = upperLine;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = lowerLine;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = chestFrontImage;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = chestRightImage;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = chestLeftImage;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    glows[0].widget->SetScale(pop.scale);
    glows[1].widget->SetScale(pop.scale);
    glows[2].widget->SetScale(pop.scale);
    glows[3].widget->SetScale(pop.scale);
    glows[4].widget->SetScale(pop.scale);
    active = true;
    leftEdge->SetScale(pop.scale);
    leftEdge->SetVisible(true);
    rightEdge->SetScale(pop.scale);
    rightEdge->SetVisible(true);
    topEdge->SetScale(pop.scale);
    topEdge->SetVisible(true);
    bottomEdge->SetScale(pop.scale);
    bottomEdge->SetVisible(true);
    corners[0]->SetScale(pop.scale);
    corners[0]->SetVisible(true);
    corners[1]->SetScale(pop.scale);
    corners[1]->SetVisible(true);
    corners[2]->SetScale(pop.scale);
    corners[2]->SetVisible(true);
    corners[3]->SetScale(pop.scale);
    corners[3]->SetVisible(true);
    w = texts[0].prizeText;
    w->SetText(prizeStrings[0]);
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = texts[1].prizeText;
    w->SetText(prizeStrings[1]);
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = texts[2].prizeText;
    w->SetText(prizeStrings[2]);
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = texts[3].prizeText;
    w->SetText(prizeStrings[3]);
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = texts[4].prizeText;
    w->SetText(prizeStrings[4]);
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = texts[0].dayText;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = texts[1].dayText;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = texts[2].dayText;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = texts[3].dayText;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = texts[4].dayText;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    prizes[0].image->colour = COLOUR_WHITE;
    prizes[1].image->colour = COLOUR_WHITE;
    prizes[2].image->colour = COLOUR_WHITE;
    prizes[3].image->colour = COLOUR_WHITE;
    chestImage->colour = COLOUR_WHITE;
    day = DailyPlayTime::GetDailyPlayDay();
    if (day > 5)
        day = 5;
    DailyPlayTime::SetShownDailyPlay();
    Resource::SetupLocalNotification(Resource::NOTIFICATION_DAILY_PRIZE, 0, -1, false, "", -1);
    Resource::SetupLocalNotification(Resource::NOTIFICATION_DAILY_PRIZE, DailyPlayTime::GetTimeToGo(), -1, true,
                                     GetLoc(0x24f, Resource::GetLocale()), -1);
    switch (day) {
        case 1:
            takeButtons[0]->SetEnabled(true);
            texts[0].prizeText->SetText(0x207);
            glows[0].widget->SetVisible(true);
            break;
        case 2:
            takeButtons[1]->SetEnabled(true);
            texts[1].prizeText->SetText(0x207);
            glows[1].widget->SetVisible(true);
            prizes[0].image->colour = COLOUR_FADED;
            w = prizes[0].tickImage;
            w->SetVisible(true);
            w->colour = COLOUR_FADED;
            texts[0].prizeText->textColour = COLOUR_FADED;
            texts[0].dayText->textColour = COLOUR_FADED_YELLOW;
            break;
        case 3:
            takeButtons[2]->SetEnabled(true);
            texts[2].prizeText->SetText(0x207);
            glows[2].widget->SetVisible(true);
            prizes[0].image->colour = COLOUR_FADED;
            prizes[1].image->colour = COLOUR_FADED;
            w = prizes[0].tickImage;
            w->SetVisible(true);
            w->colour = COLOUR_FADED;
            w = prizes[1].tickImage;
            w->SetVisible(true);
            w->colour = COLOUR_FADED;
            texts[0].prizeText->textColour = COLOUR_FADED;
            texts[1].prizeText->textColour = COLOUR_FADED;
            texts[0].dayText->textColour = COLOUR_FADED_YELLOW;
            texts[1].dayText->textColour = COLOUR_FADED_YELLOW;
            break;
        case 4:
            takeButtons[3]->SetEnabled(true);
            texts[3].prizeText->SetText(0x207);
            glows[3].widget->SetVisible(true);
            prizes[0].image->colour = COLOUR_FADED;
            prizes[1].image->colour = COLOUR_FADED;
            prizes[2].image->colour = COLOUR_FADED;
            w = prizes[0].tickImage;
            w->SetVisible(true);
            w->colour = COLOUR_FADED;
            w = prizes[1].tickImage;
            w->SetVisible(true);
            w->colour = COLOUR_FADED;
            w = prizes[2].tickImage;
            w->SetVisible(true);
            w->colour = COLOUR_FADED;
            texts[0].prizeText->textColour = COLOUR_FADED;
            texts[1].prizeText->textColour = COLOUR_FADED;
            texts[2].prizeText->textColour = COLOUR_FADED;
            texts[0].dayText->textColour = COLOUR_FADED_YELLOW;
            texts[1].dayText->textColour = COLOUR_FADED_YELLOW;
            texts[2].dayText->textColour = COLOUR_FADED_YELLOW;
            break;
        case 5:
            takeButtons[4]->SetEnabled(true);
            texts[4].prizeText->SetText(0x207);
            glows[4].widget->SetVisible(true);
            prizes[0].image->colour = COLOUR_FADED;
            prizes[1].image->colour = COLOUR_FADED;
            prizes[2].image->colour = COLOUR_FADED;
            prizes[3].image->colour = COLOUR_FADED;
            w = prizes[0].tickImage;
            w->SetVisible(true);
            w->colour = COLOUR_FADED;
            w = prizes[1].tickImage;
            w->SetVisible(true);
            w->colour = COLOUR_FADED;
            w = prizes[2].tickImage;
            w->SetVisible(true);
            w->colour = COLOUR_FADED;
            w = prizes[3].tickImage;
            w->SetVisible(true);
            w->colour = COLOUR_FADED;
            w = chestExtraImage;
            w->SetScale(pop.scale);
            w->SetVisible(true);
            texts[0].prizeText->textColour = COLOUR_WHITE;
            texts[1].prizeText->textColour = COLOUR_WHITE;
            texts[2].prizeText->textColour = COLOUR_WHITE;
            texts[3].prizeText->textColour = COLOUR_WHITE;
            texts[0].dayText->textColour = COLOUR_FADED_YELLOW;
            texts[1].dayText->textColour = COLOUR_FADED_YELLOW;
            texts[2].dayText->textColour = COLOUR_FADED_YELLOW;
            texts[3].dayText->textColour = COLOUR_FADED_YELLOW;
            break;
    }
    glowTime = 0;
}

void DailyPrizePage::OnBeginExit() {
    pop.phase = PopAnim::SHRINK;
    pop.speed = 2.4f;
    PlaySound(2);
}

void DailyPrizePage::OnFinishExit() { active = false; }

int DailyPrizePage::OnUpdate(float deltaTime) {
    if (active) {
        glowTime += deltaTime;
        switch (day) {
            case 1: {
                static const Hud::Image images[2] = {(Hud::Image)380, (Hud::Image)381};
                takeButtons[0]->colour = pressedWidget == takeButtons[0] ? Colour(COLOUR_PINK) : Colour(COLOUR_SPECIAL);
                glows[0].widget->SetScale(pop.scale);
                if (glowTime > 0.16f) {
                    glowTime = 0;
                    glows[0].ticks++;
                    glows[0].widget->SetImage(images[glows[0].ticks & 1]);
                }
                break;
            }
            case 2: {
                static const Hud::Image images[2] = {(Hud::Image)380, (Hud::Image)381};
                takeButtons[1]->colour = pressedWidget == takeButtons[1] ? Colour(COLOUR_PINK) : Colour(COLOUR_SPECIAL);
                glows[1].widget->SetScale(pop.scale);
                if (glowTime > 0.16f) {
                    glowTime = 0;
                    glows[1].ticks++;
                    glows[1].widget->SetImage(images[glows[1].ticks & 1]);
                }
                break;
            }
            case 3: {
                static const Hud::Image images[2] = {(Hud::Image)380, (Hud::Image)381};
                takeButtons[2]->colour = pressedWidget == takeButtons[2] ? Colour(COLOUR_PINK) : Colour(COLOUR_SPECIAL);
                glows[2].widget->SetScale(pop.scale);
                if (glowTime > 0.16f) {
                    glowTime = 0;
                    glows[2].ticks++;
                    glows[2].widget->SetImage(images[glows[2].ticks & 1]);
                }
                break;
            }
            case 4: {
                static const Hud::Image images[2] = {(Hud::Image)380, (Hud::Image)381};
                takeButtons[3]->colour = pressedWidget == takeButtons[3] ? Colour(COLOUR_PINK) : Colour(COLOUR_SPECIAL);
                glows[3].widget->SetScale(pop.scale);
                if (glowTime > 0.16f) {
                    glowTime = 0;
                    glows[3].ticks++;
                    glows[3].widget->SetImage(images[glows[3].ticks & 1]);
                }
                break;
            }
            case 5: {
                static const Hud::Image images[2] = {(Hud::Image)382, (Hud::Image)383};
                glows[4].widget->SetScale(pop.scale);
                if (glowTime > 0.16f) {
                    glowTime = 0;
                    glows[4].ticks++;
                    glows[4].widget->SetImage(images[glows[4].ticks & 1]);
                }
                break;
            }
        }
        shakeTime = deltaTime * 9.0f + shakeTime;
        if (shakeTime > 35.0f)
            shakeTime = 0;
        else if (shakeTime > 20.0f && extraScale < 1.0f) {
            extraScale = deltaTime * 4.0f + extraScale;
            chestExtraImage->SetScale(extraScale);
        }
        if (shakeTime < 6.0f) {
            float angle = (float)sin(shakeTime) * 2.0f;
            chestImage->SetRotation(angle);
        }
        pop.Update(deltaTime * 2.0f);
        titleText->SetScale(pop.scale);
        lineText->SetScale(pop.scale);
        box->SetScale(pop.scale);
        shadeImage->SetScale(pop.scale * 40.0f);
        upperLine->SetScale(pop.scale);
        lowerLine->SetScale(pop.scale);
        takeButtons[0]->SetScale(pop.scale);
        takeButtons[1]->SetScale(pop.scale);
        takeButtons[2]->SetScale(pop.scale);
        takeButtons[3]->SetScale(pop.scale);
        takeButtons[4]->SetScale(pop.scale);
        prizes[0].image->SetScale(pop.scale);
        prizes[1].image->SetScale(pop.scale);
        prizes[2].image->SetScale(pop.scale);
        prizes[3].image->SetScale(pop.scale);
        chestImage->SetScale(pop.scale);
        prizes[0].tickImage->SetScale(pop.scale * 0.35f);
        prizes[1].tickImage->SetScale(pop.scale * 0.35f);
        prizes[2].tickImage->SetScale(pop.scale * 0.35f);
        prizes[3].tickImage->SetScale(pop.scale * 0.35f);
        chestFrontImage->SetScale(pop.scale);
        chestRightImage->SetScale(pop.scale);
        chestLeftImage->SetScale(pop.scale);
        texts[0].prizeText->SetScale(pop.scale);
        texts[1].prizeText->SetScale(pop.scale);
        texts[2].prizeText->SetScale(pop.scale);
        texts[3].prizeText->SetScale(pop.scale);
        texts[4].prizeText->SetScale(pop.scale);
        texts[0].dayText->SetScale(pop.scale);
        texts[1].dayText->SetScale(pop.scale);
        texts[2].dayText->SetScale(pop.scale);
        texts[3].dayText->SetScale(pop.scale);
        texts[4].dayText->SetScale(pop.scale);
        Widget* w = leftEdge;
        w->SetPosition(FVec2(centreX - ((halfWidth - 10.0f) * pop.scale), centreY - 2.0f));
        w->SetScale(pop.scale);
        w = rightEdge;
        w->SetPosition(FVec2(centreX + ((halfWidth - 10.0f) * pop.scale), centreY - 2.0f));
        w->SetScale(pop.scale);
        w = topEdge;
        w->SetPosition(FVec2(centreX, centreY - ((halfHeight - 10.0f) * pop.scale)));
        w->SetScale(pop.scale);
        w = bottomEdge;
        w->SetPosition(FVec2(centreX, centreY + ((halfHeight - 10.0f) * pop.scale)));
        w->SetScale(pop.scale);
        w = corners[0];
        w->SetPosition(FVec2(centreX - ((halfWidth - 20.0f) * pop.scale), centreY - (pop.scale * (halfHeight - 20.0f))));
        w->SetScale(pop.scale);
        w = corners[1];
        w->SetPosition(FVec2(centreX + ((halfWidth - 20.0f) * pop.scale), centreY - (pop.scale * (halfHeight - 20.0f))));
        w->SetScale(pop.scale);
        w = corners[2];
        w->SetPosition(FVec2(centreX - ((halfWidth - 20.0f) * pop.scale), centreY + (pop.scale * (halfHeight - 20.0f))));
        w->SetScale(pop.scale);
        w = corners[3];
        w->SetPosition(FVec2(centreX + ((halfWidth - 20.0f) * pop.scale), centreY + (pop.scale * (halfHeight - 20.0f))));
        w->SetScale(pop.scale);
    }
    return 1;
}

/** Takes the prize of the day. The chests are opened in the shop. */
void DailyPrizePage::OnRelease(Widget* widget) {
    Flush(false, 1);
    reward.banner = 0;
    if (takeButtons[0] == widget) {
        AppMain::g_playerState.AddBubbles(100);
        reward.reward = RewardPage::REWARD_BUBBLES;
        reward.amount = 100;
        PushPage(&reward, 1, true);
        PlaySound(0x57);
    } else if (takeButtons[1] == widget) {
        AppMain::g_playerState.AddBubbles(200);
        reward.reward = RewardPage::REWARD_BUBBLES;
        reward.amount = 200;
        PushPage(&reward, 1, true);
        PlaySound(0x57);
    } else if (takeButtons[2] == widget) {
        AppMain::g_playerState.AddBubbles(300);
        reward.reward = RewardPage::REWARD_BUBBLES;
        reward.amount = 300;
        PushPage(&reward, 1, true);
        PlaySound(0x57);
    } else if (takeButtons[3] == widget) {
        AppMain::g_playerState.chests[0]++;
        AppMain::g_playerState.dirty = true;
        AppMain::g_ShopArea = 3;
        AppMain::g_playerState.SaveState();
        AppMain::StartTransition();
        AppMain::g_pPendingScreen = AppMain::g_pFrontEnd;
        AppMain::g_bScreenChangeRequested = true;
        PlaySound(0x57);
    } else if (takeButtons[4] == widget) {
        AppMain::g_playerState.chests[1]++;
        AppMain::g_playerState.dirty = true;
        AppMain::g_ShopArea = 3;
        AppMain::g_playerState.SaveState();
        AppMain::StartTransition();
        AppMain::g_pPendingScreen = AppMain::g_pFrontEnd;
        AppMain::g_bScreenChangeRequested = true;
        PlaySound(0x57);
    }
    AppMain::g_playerState.SaveState();
}

void DailyPrizePageInfo::OnBeginEnter() {
    PlaySound(0x75);
    pop = PopAnim();
    unusedPop = PopAnim();
    titleText->SetVisible(true);
    titleText->SetScale(pop.scale);
    lineText1->SetVisible(true);
    lineText1->SetScale(pop.scale);
    lineText2->SetVisible(true);
    lineText2->SetScale(pop.scale);
    box->SetVisible(true);
    box->SetScale(pop.scale);
    shadeImage->SetVisible(true);
    shadeImage->SetScale(pop.scale);
    netNeededText->SetScale(pop.scale);
    wrongTimeText->SetScale(pop.scale);
    Widget* w = chestImage;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = chestFrontImage;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = chestRightImage;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = chestLeftImage;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    glow.widget->SetScale(pop.scale);
    timeText->SetVisible(true);
    timeText->SetScale(pop.scale);
    clockImage->SetVisible(true);
    clockImage->SetScale(pop.scale);
    closeButton->SetVisible(true);
    closeButton->SetScale(pop.scale);
    active = true;
    leftEdge->SetScale(pop.scale);
    leftEdge->SetVisible(true);
    rightEdge->SetScale(pop.scale);
    rightEdge->SetVisible(true);
    topEdge->SetScale(pop.scale);
    topEdge->SetVisible(true);
    bottomEdge->SetScale(pop.scale);
    bottomEdge->SetVisible(true);
    corners[0]->SetScale(pop.scale);
    corners[0]->SetVisible(true);
    corners[1]->SetScale(pop.scale);
    corners[1]->SetVisible(true);
    corners[2]->SetScale(pop.scale);
    corners[2]->SetVisible(true);
    corners[3]->SetScale(pop.scale);
    corners[3]->SetVisible(true);
    chestImage->colour = COLOUR_WHITE;
    timer = 0;
}

void DailyPrizePageInfo::OnBeginExit() {
    pop.phase = PopAnim::SHRINK;
    pop.speed = 2.4f;
    PlaySound(2);
}

void DailyPrizePageInfo::OnFinishExit() { active = false; }

int DailyPrizePageInfo::OnUpdate(float deltaTime) {
    if (active) {
        timer += deltaTime;
        pop.Update(deltaTime * 2.0f);
        titleText->SetScale(pop.scale);
        lineText1->SetScale(pop.scale);
        lineText2->SetScale(pop.scale);
        box->SetScale(pop.scale);
        shadeImage->SetScale(pop.scale * 40.0f);
        timeText->SetScale(pop.scale);
        clockImage->SetScale(pop.scale);
        timeText->SetText(DailyPlayTime::GetCurrentTimeAsHHMMSS());
        closeButton->SetScale(pop.scale);
        chestImage->SetScale(pop.scale);
        chestFrontImage->SetScale(pop.scale);
        chestRightImage->SetScale(pop.scale);
        chestLeftImage->SetScale(pop.scale);
        Widget* w = leftEdge;
        w->SetPosition(FVec2(centreX - ((halfWidth - 10.0f) * pop.scale), centreY - 2.0f));
        w->SetScale(pop.scale);
        w = rightEdge;
        w->SetPosition(FVec2(centreX + ((halfWidth - 10.0f) * pop.scale), centreY - 2.0f));
        w->SetScale(pop.scale);
        w = topEdge;
        w->SetPosition(FVec2(centreX, centreY - ((halfHeight - 10.0f) * pop.scale)));
        w->SetScale(pop.scale);
        w = bottomEdge;
        w->SetPosition(FVec2(centreX, centreY + ((halfHeight - 10.0f) * pop.scale)));
        w->SetScale(pop.scale);
        w = corners[0];
        w->SetPosition(FVec2(centreX - ((halfWidth - 20.0f) * pop.scale), centreY - (pop.scale * (halfHeight - 20.0f))));
        w->SetScale(pop.scale);
        w = corners[1];
        w->SetPosition(FVec2(centreX + ((halfWidth - 20.0f) * pop.scale), centreY - (pop.scale * (halfHeight - 20.0f))));
        w->SetScale(pop.scale);
        w = corners[2];
        w->SetPosition(FVec2(centreX - ((halfWidth - 20.0f) * pop.scale), centreY + (pop.scale * (halfHeight - 20.0f))));
        w->SetScale(pop.scale);
        w = corners[3];
        w->SetPosition(FVec2(centreX + ((halfWidth - 20.0f) * pop.scale), centreY + (pop.scale * (halfHeight - 20.0f))));
        w->SetScale(pop.scale);
        netNeededText->SetScale(pop.scale);
        netNeededText->SetVisible(DailyPlayTime::ShowNetNeededText());
        wrongTimeText->SetScale(pop.scale);
        wrongTimeText->SetVisible(DailyPlayTime::ShowWrongTimeText());
        if (DailyPlayTime::GetCanShowDailyPlay() == true)
            PopPage(1, false);
    }
    return 1;
}

void DailyPrizePageInfo::OnRelease(Widget* widget) { PopPage(1, false); }

}
