#include "MenuPurchase.h"
#include "AppMainInline.h"
#include "Tether.h"
#include <math.h>

namespace Menu {

void Purchase::OnFinishExit() { AppMain::g_pTether->SetRgba(g_menuColours.tether); }
void Purchase::RenderFramePostMenu2D(PrimitiveBuffer* buffer) { stash.RenderFramePostMenu2D(buffer); }

/** Sets the texts and pictures above and below what is bought. */
void Purchase::SetBubbleHeartsStrImg(int stringId, int stringId2, Hud::Image image, Hud::Image image2) {
    titleText->SetText(stringId);
    titleText2->SetText(stringId2);
    titleImages[0]->SetImage(image);
    titleImages[1]->SetImage(image2);
}

EMIT static Purchase* CreatePurchase() { return new Purchase; }
/** How many bubbles to hand out in this frame; a big pack goes faster. */
static inline int GetBubbleStep(int bubbles) {
    int step = 1;
    if (bubbles > 20)
        step = 2;
    if (bubbles > 40)
        step = 4;
    if (bubbles > 60)
        step = 8;
    if (bubbles > 80)
        step = 10;
    if (bubbles > 100)
        step = 20;
    if (bubbles > 200)
        step = 30;
    if (bubbles > 400)
        step = 40;
    if (bubbles > 500)
        step = 50;
    if (bubbles > 1000)
        step = 100;
    if (bubbles > 10000)
        step = 1000;
    if (bubbles > 100000)
        step = 10000;
    if (bubbles > 1000000)
        step = 100000;
    return step;
}

const AnalyticsTracker SHOP_TRACKER = (AnalyticsTracker)1;

int Purchase::OnUpdate(float deltaTime) {
    stash.Refresh();
    spinnerAngle += 10.0f * (3.14159f / 180.0f);
    float pulse = sinf(spinnerAngle);
    if (succeeded || finished) {
        okButton->SetEnabled(true);
        SetButtonColour(this, okButton, COLOUR_WHITE);
    } else if (Resource::IapPurchaseSucceeded() == true) {
        AppMain::g_playerState.progress |= 1 << 24;
        AppMain::g_playerState.dirty = true;
        messageText->SetX(centreX);
        Resource::IapResetPurchase();
        succeeded = true;
        messageText->SetFont(1);
        messageText->SetText(0x75);
        messageText->SetTextAlign(ALIGN_CENTRE);
        messageText->SetVisible(true);
        spinnerImage->SetVisible(true);
        okButton->SetEnabled(true);
        SetButtonColour(this, okButton, COLOUR_WHITE);
        if (AppMain::g_pCurrentScreen == AppMain::g_pGame)
            AppMain::g_analytics.SendCustomDimension(SHOP_TRACKER, (AnalyticsDimensions)3, "Game");
        else
            AppMain::g_analytics.SendCustomDimension(SHOP_TRACKER, (AnalyticsDimensions)3, "Shoppit");
        AppMain::g_analytics.SendCustomDimension(SHOP_TRACKER, (AnalyticsDimensions)5, GameConfig::GetAnalyticsReportCode());
        if (bubbles > 0) {
            AppMain::AddBoughtBubbles(bubbles);
            stash.highlight.Start(HIGHLIGHT_WHOLE, stash.bubbleImage);
            AppMain::g_analytics.SendEvent(SHOP_TRACKER, "Shoppit", "Bubbles", Resource::IapGetLastProduct(), bubbles);
        }
        if (hearts > 0) {
            AppMain::g_playerState.hearts += hearts;
            AppMain::g_playerState.dirty = true;
            stash.highlight.Start(HIGHLIGHT_BUBBLES, stash.heartImage);
            AppMain::g_analytics.SendEvent(SHOP_TRACKER, "Shoppit", "Hearts", Resource::IapGetLastProduct(), hearts);
        }
        if (bubbles == -1) {
            if (!strcmp(productId, AppMain::kProductDoubleBubbleString)) {
                stash.highlight.Start(HIGHLIGHT_WHOLE, stash.bubbleImage);
                AppMain::RestoreProduct(productId);
                AppMain::g_playerState.SaveState();
                AppMain::g_analytics.SendEvent(SHOP_TRACKER, "Shoppit", "Bubbles", Resource::IapGetLastProduct(), 1);
                AppMain::g_playerState.SaveState();
            } else {
                if (!strcmp(productId, AppMain::kProductStickerChance)) {
                    AppMain::RestoreProduct(productId);
                    AppMain::g_playerState.SaveState();
                } else if (!strcmp(productId, AppMain::kProductFreeBost)) {
                    AppMain::RestoreProduct(productId);
                    AppMain::g_playerState.SaveState();
                } else if (!strcmp(productId, AppMain::kProductAutoShield)) {
                    AppMain::RestoreProduct(productId);
                    AppMain::g_playerState.SaveState();
                } else if (!strcmp(productId, AppMain::kProductBumperpack)) {
                    AppMain::ExplicitAwardPurchase(productId);
                    stash.highlight.Start(HIGHLIGHT_WHOLE, stash.bubbleImage);
                } else if (!strcmp(productId, AppMain::kProductMegaPack)) {
                    AppMain::ExplicitAwardPurchase(productId);
                    stash.highlight.Start(HIGHLIGHT_WHOLE, stash.bubbleImage);
                }
                AppMain::g_analytics.SendEvent(SHOP_TRACKER, "Shoppit", "Super Powers", Resource::IapGetLastProduct(), 1);
            }
        }
        AppMain::g_playerState.SaveState();
        AppMain::TriggerPurchaseSucceeded();
    } else if (Resource::IapPurchaseCancelled() == true) {
        finished = true;
        Resource::IapResetPurchase();
        cancelled = true;
        if (specialImage == 0xffff)
            AppMain::GetPoppit()->SetVisible(false);
        PopPage(0, true);
        AppMain::g_analytics.SendEvent(SHOP_TRACKER, "Shoppit", "Cancel", Resource::IapGetLastProduct(), 1);
    } else if (Resource::IapPurchaseFailed() == true) {
        spinnerImage->SetVisible(true);
        messageText->SetX(centreX);
        Resource::IapResetPurchase();
        AppMain::GetPoppit()->image = 4;
        AppMain::GetPoppit()->SetVisible(true);
        finished = true;
        messageText->SetFont(1);
        messageText->SetText(0x76);
        messageText->SetTextAlign(ALIGN_CENTRE);
        messageText->SetVisible(true);
        okButton->SetEnabled(true);
        SetButtonColour(this, okButton, COLOUR_WHITE);
        AppMain::g_analytics.SendEvent(SHOP_TRACKER, "Shoppit", "Failed", Resource::IapGetLastProduct(), 1);
        AppMain::TriggerPurchaseFailed();
    } else {
        if (specialImage == 0xffff) {
            AppMain::GetPoppit()->image = 4;
            AppMain::GetPoppit()->SetVisible(true);
        }
        dotsTicks %= 150;
        if (dotsTicks < 20)
            snprintf(message, sizeof message, "%s", GetLoc(messageStringId, Resource::GetLocale()));
        else if (dotsTicks < 30)
            snprintf(message, sizeof message, "%s.", GetLoc(messageStringId, Resource::GetLocale()));
        else if (dotsTicks < 40)
            snprintf(message, sizeof message, "%s..", GetLoc(messageStringId, Resource::GetLocale()));
        else
            snprintf(message, sizeof message, "%s...", GetLoc(messageStringId, Resource::GetLocale()));
        dotsTicks++;
        messageText->SetText(message);
        messageText->SetVisible(true);
        spinnerImage->SetVisible(true);
        spinnerImage->SetScale(pulse * 0.1f + 1.0f);
    }
    if (bubbles > 0) {
        AppMain::g_playerState.stats[94] = 0;
        AppMain::g_playerState.dirty = true;
    }
    if (succeeded && bubbles > 0)
        bubbles -= GetBubbleStep(bubbles);
    return 0;
}

/** Leaves the page. A boost bought in the first seconds of a run is switched on, and the run goes on. */
void Purchase::OnRelease(Widget* widget) {
    if (widget != okButton)
        return;
    AppMain::g_playerState.SaveState();
    if (specialImage != -1 && special != -1) {
        if (succeeded && !AppMain::g_pGame->specialActive[special]) {
            AppMain::g_pGame->AddSpecialStatThroughImage(spinnerImage->images[0]);
            AppMain::g_pGame->SetSpecialActive(special, true);
            AppMain::SpendBubbles(AppMain::g_pGame->commerce.specialPrice[special]);
        }
        Game* game = AppMain::g_pGame;
        if (game) {
            if (succeeded) {
                game->startSpecials.timer = game->startSpecials.slotState[game->startSpecials.selected] < 2 ? 0xff : 0x100;
                game->SetShieldPressableThroughSpecial(game->startSpecials.slots[game->startSpecials.selected].special);
                game->missionDisplayActive = true;
            } else {
                game->startSpecials.Restart();
                game->missionDisplayActive = false;
            }
        }
    }
    if (AppMain::g_pCurrentScreen == AppMain::g_pGame)
        PopPage(0, false);
    else
        PopPage(0, true);
}

const float PANEL_HEIGHT = 322.0f;

/** Lays the page out: the message with its picture, the panel (Poppit's frame) and what is bought. */
void Purchase::OnBeginEnter() {
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    float right = AppMain::GetLogicalWidth();
    messageText->SetText(messageStringId);
    float halfTextWidth = messageText->textSize.x * 0.5f;
    float panelWidth = 400.0f;
    if ((halfTextWidth + 16.0f) * 2.0f > panelWidth)
        panelWidth = (halfTextWidth + 16.0f) * 2.0f;
    float x = right - (panelWidth * 0.5f + 16.0f);
    centreX = x;
    AppMain::GetPoppit()->image = 4;
    AppMain::GetPoppit()->SetVisible(true);
    if (specialImage == 0xffff && AppMain::g_pCurrentScreen && AppMain::g_pCurrentScreen == AppMain::g_pGame && AppMain::g_pGame->paused) {
        x = width * 0.5f;
        AppMain::g_pTether->SetRgba(FVec4(0, 0, 0, 0));
        centreX = x;
    }
    float top = height * 0.5f - 100.0f;
    stash.OnBeginEnter();

    messageText->SetPosition(FVec2(centreX - halfTextWidth, top + 25.0f));
    messageText->SetTextAlign(ALIGN_CENTRE_Y);
    spinnerImage->SetPosition(FVec2(centreX, top + PANEL_HEIGHT * 0.5f - 21.0f));
    float left = x - panelWidth * 0.5f;
    AppMain::GetPoppit()->MoveTo(FVec2(left, top), FVec2(panelWidth, PANEL_HEIGHT));
    float centre = left + panelWidth * 0.5f;
    okButton->SetPosition(FVec2(centre, top + PANEL_HEIGHT - 45.0f));
    messageBackImage->SetPosition(FVec2(centreX + 0.0f, messageText->position.y + 22.0f));
    buttonBackImage->SetPosition(okButton->position + FVec2(0, -47.0f));
    messageText->SetVisible(false);
    spinnerImage->SetVisible(false);
    succeeded = false;
    finished = false;
    spinnerAngle = 0;
    dotsTicks = 0;
    okButton->SetEnabled(false);
    SetButtonColour(this, okButton, 0x55ffffff, 0x55ffffff);

    if (AppMain::g_pCurrentScreen != AppMain::g_pGame && AppMain::g_pCurrentScreen != (Screen*)AppMain::g_pStickerBook) {
        titleText->SetPosition(FVec2(centreX + spinnerImage->size.x * 0.5f, spinnerImage->position.y - 35.0f));
        titleText2->SetPosition(titleText->position + FVec2(0, 65.0f));
        if (bubbles > 0) {
            float imageWidth = titleImages[0]->size.x;
            if (titleImages[1]->images[0]) {
                titleImages[0]->SetPosition(FVec2(titleText->position.x + (imageWidth + titleImages[1]->size.x) * -0.5f, spinnerImage->GetPosition().y));
                titleImages[1]->SetPosition(titleImages[0]->position + FVec2(imageWidth, 0));
                titleImages[1]->SetVisible(true);
            } else {
                titleImages[0]->SetPosition(FVec2(titleText->position.x + imageWidth * -0.5f, spinnerImage->GetPosition().y));
                titleImages[1]->SetVisible(false);
            }
            titleText->SetVisible(true);
            titleImages[0]->SetVisible(true);
            titleText2->SetVisible(true);
            spinnerImage->SetPosition(spinnerImage->position + FVec2(spinnerImage->size.x * -0.5f, 0));
        } else if (hearts > 0) {
            titleImages[0]->SetPosition(FVec2(titleText->position.x + titleImages[0]->size.x * -0.5f, spinnerImage->GetPosition().y));
            titleText->SetVisible(true);
            titleImages[0]->SetVisible(true);
            titleImages[1]->SetVisible(false);
            titleText2->SetVisible(true);
            spinnerImage->SetPosition(spinnerImage->position + FVec2(spinnerImage->size.x * -0.5f, 0));
        } else if (bubbles == -1) {
            titleText->SetVisible(false);
            titleImages[0]->SetVisible(false);
            titleImages[1]->SetVisible(false);
            titleText2->SetVisible(false);
        }
    }

    offer.Hide();
    if (hearts > 0) {
        float saleFactor = AppMain::g_pGame->commerce.promoHeartsMultiplier;
        offer.EnableOfferLayout(saleFactor > 1.0f, oldHearts, hearts);
        FVec2 badgeSize(Hud::GetImageWidth((Hud::Image)0x61), Hud::GetImageHeight((Hud::Image)0x61));
        offer.badgeImage->SetPosition(FVec2(left, top) + badgeSize * 0.5f);
        offer.badgeText->SetPosition(offer.badgeImage->position + FVec2(-30.0f, -14.0f));
        offer.PositionOffer(titleText->position + FVec2(0, 30.0f));
        if (!(saleFactor > 1.0f)) {
            offer.Hide();
            spinnerImage->SetX(centre);
            titleText->SetVisible(false);
        }
    }
}

}
