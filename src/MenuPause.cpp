#include "MenuPause.h"
#include "AppMainInline.h"

namespace Menu {

EMIT static Pause* CreatePause() { return new Pause; }

/** Copies a text without its line breaks. */
static inline void RemoveLineBreaks(char* out, const char* in, u32 size) {
    int length = 0;
    for (u32 i = 0; i < size; i++) {
        if (in[i] == '\r')
            continue;
        if (in[i] == '\n') {
            out[length] = ' ';
        } else {
            out[length] = in[i];
            if (!in[i])
                break;
        }
        length++;
    }
}

void Pause::OnBeginEnter() {
    layoutChanged = true;
    stash.OnBeginEnter();
    AppMain::GetPoppit()->SetVisible(false);
    bool resume = false;
    if (purchaseStep == PURCHASE_ASKED) {
        purchaseStep = PURCHASE_BUYING;
        if (confirm.confirmed && !confirm.refused && Resource::IapRequestPurchase(Resource::IapFindProduct(AppMain::kProductBubblePack1String)) == true) {
            purchase.productId = AppMain::kProductBubblePack1String;
            PushPage(&purchase, 0, true);
            AppMain::g_playerState.stats[94] = 0;
            AppMain::g_playerState.dirty = true;
        } else {
            Game* game = AppMain::g_pGame;
            if (game) {
                game->startSpecials.Restart();
                game->missionDisplayActive = false;
            }
            resume = true;
        }
    } else if (purchaseStep == PURCHASE_ASK) {
        purchaseStep = PURCHASE_ASKED;
        confirm.SetCost(purchaseCost);
        char text[64];
        snprintf(text, sizeof text, "%s", GetLoc(purchaseNameId, Resource::GetLocale()));
        RemoveLineBreaks(purchaseName, text, sizeof text);
        confirm.titleText->SetText(purchaseName);
        confirm.descriptionText->SetText(-1);
        confirm.kind = 1;
        const char* productId = 0;
        int bubbles = 0;
        AppMain::GetCantAffordNeedBubblesString(purchaseCost - AppMain::g_playerState.bubbles, productId, bubbles);
        confirm.questionText->SetText(g_menuColours.cantAffordText);
        purchase.productId = productId;
        PushPage(&confirm, 0, true);
    } else if (purchaseStep == PURCHASE_BUYING) {
        resume = true;
    } else if (purchase.cancelled || purchase.finished) {
        purchase.cancelled = false;
        purchase.finished = false;
        purchase.succeeded = false;
        missions.skipRequested = false;
    } else if (missions.skipRequested) {
        if (purchase.succeeded)
            missions.confirm.kind = 0;
        if (missions.HandlePurchase() == true) {
            purchase.bubbles = missions.productBubbles;
            purchase.oldHearts = 0;
            purchase.hearts = 0;
            purchase.specialImage = 0xffff;
            purchase.special = -1;
            purchase.productId = missions.productId;
            PushPage(&purchase, 0, true);
        } else {
            missions.confirm.confirmed = false;
            missions.skipRequested = false;
        }
        if (purchase.succeeded)
            purchase.succeeded = false;
    }
    if (resume) {
        purchase.succeeded = false;
        purchaseStep = PURCHASE_NONE;
        PushPage(&countdown, 0, true);
    }
    missions.CenterBackgroundX(false);
    missions.OnBeginEnter(0);
    missions.OnUpdate(0);
    missions.state = MissionWidgets::STATE_FINISHED;
    missions.stateTime = 0;
    missions.SetAllSkipButtonsEnabled(false);
    quitButton->colour = Colour(COLOUR_BLUE);
    resumeButton->colour = Colour(COLOUR_BLUE);
    stash.Refresh();
}

void Pause::OnFinishEnter() {
    if (AppMain::g_playerState.progress & PROGRESS_TUTORIAL_DONE)
        missions.SetAllSkipButtonsEnabled(true);
}

int Pause::OnUpdate(float deltaTime) {
    missions.OnUpdate(deltaTime);
    if (layoutChanged) {
        missions.CenterBackgroundX(false);
        layoutChanged = false;
    }
    resumeButton->colour = pressedWidget == resumeButton ? Colour(COLOUR_PINK) : Colour(COLOUR_BLUE);
    quitButton->colour = pressedWidget == quitButton ? Colour(COLOUR_PINK) : Colour(COLOUR_BLUE);
    return 0;
}

void Pause::RenderFramePostMenu2D(PrimitiveBuffer* buffer) { stash.RenderFramePostMenu2D(buffer); }

/** Quitting during the tutorial counts as having done it. */
void Pause::OnRelease(Widget* widget) {
    if (resumeButton == widget) {
        PushPage(&countdown, 0, false);
    } else if (quitButton == widget) {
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
    } else {
        missions.OnRelease(widget);
    }
}

void Pause::InitAllDynamicText() { layoutChanged = true; }

void MissionOverlay::OnBeginEnter() { missions.OnBeginEnter(0); }

int MissionOverlay::OnUpdate(float deltaTime) {
    missions.OnUpdate(deltaTime);
    if (!AppMain::GetPaused()) {
        timeLeft -= deltaTime;
        if (timeLeft <= 0) {
            timeLeft = 0;
            PopPage(0, false);
        }
    }
    return 0;
}

void MissionOverlay::OnRelease(Widget* widget) {}

}
