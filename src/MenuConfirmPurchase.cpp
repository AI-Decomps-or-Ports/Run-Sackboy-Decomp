#include "MenuConfirmPurchase.h"
#include "Tether.h"
#include <math.h>

class Player { public: static bool AsyncLoadIsDone(); };

namespace Menu {

const u32 COLOUR_CLEAR = 0x00ffffff;
const float PI_OVER_180 = 3.14159f / 180.0f;

void ConfirmPurchase::OnBeginEnter() {
    stash.OnBeginEnter();
    yesButton->SetEnabled(true);
    noButton->SetEnabled(true);
    InitLayout();
    confirmed = false;
    refused = false;
    AppMain::SetCustomScreenActive(false);
    animState = ANIM_NONE;
    animTime = 0;
    multiplierText->textColour = COLOUR_WHITE;
    multiplierImage->SetVisible(true);
    multiplierImage->SetScale(1.0f);
    yesButton->colour = COLOUR_WHITE;
    noButton->colour = COLOUR_WHITE;
    doneText->textColour = COLOUR_CLEAR;
    questionText->textColour = COLOUR_WHITE;
    yesButton->SetVisible(true);
    noButton->SetVisible(true);
    questionText->SetVisible(true);
    costumeLoaded = false;
    costImage->SetScale(1.0f);
    costImage->SetImage((Hud::Image)0x41);
    offer.Hide();
    if (action == ACTION_HEARTS)
        offer.EnableOfferLayout(AppMain::g_pGame->commerce.promoHeartsMultiplier > 1.0f, oldHearts, newHearts);
}

void ConfirmPurchase::OnFinishExit() {
    unknown184 = false;
    previewOffset = FVec2(0, 0);
    AppMain::g_pTether->SetRgba(g_menuColours.tether);
}

void ConfirmPurchase::OnRelease(Widget* widget) {
    if (widget == yesButton) {
        if (noButton->flags & WIDGET_VISIBLE) {
            confirmed = true;
            refused = false;
            bool close = true;
            if (kind == 0) {
                switch (action) {
                case ACTION_6:
                    AppMain::IncrementShopPurchaseForAdvertCheck();
                    break;
                case ACTION_COSTUME:
                    InitCostumeAnim(false);
                    AppMain::IncrementShopPurchaseForAdvertCheck();
                    close = false;
                    break;
                case 1:
                case 2:
                case 3:
                case 5:
                case ACTION_HEARTS:
                    AppMain::TriggerPurchaseSucceeded();
                    break;
                case ACTION_UPGRADE:
                    TriggerUpgradePurchase();
                    AppMain::IncrementShopPurchaseForAdvertCheck();
                    break;
                }
            }
            if (close)
                PopPage(0, true);
        } else {
            confirmed = false;
            refused = true;
            PopPage(0, true);
            AppMain::TriggerCostumeNewBody();
        }
    }
    if (widget == noButton) {
        unknown184 = false;
        confirmed = false;
        refused = true;
        PopPage(0, true);
        if (action == ACTION_COSTUME)
            AppMain::TriggerCostumeNewBody();
        else
            AppMain::TriggerPurchaseFailed();
    }
}

/** Starts the animation of a new costume part. */
void ConfirmPurchase::InitCostumeAnim(bool hideButtons) {
    AppMain::TriggerPurchaseNewCostume();
    animState = ANIM_SPIN;
    PlaySound(0xf);
    yesButton->SetEnabled(false);
    noButton->SetEnabled(false);
    if (hideButtons == true) {
        yesButton->SetVisible(false);
        noButton->SetVisible(false);
        questionText->SetVisible(false);
        InitLayout();
    }
    doneText->textColour = COLOUR_CLEAR;
}

void ConfirmPurchase::TriggerUpgradePurchase() {
    if (upgrade == 0)
        AppMain::TriggerUpgradeGlider();
    if (upgrade == 1)
        AppMain::TriggerUpgradeMagnet();
    if (upgrade == 3)
        AppMain::TriggerUpgradeJetpack();
    PlaySound(0xb);
    char label[0x40];
    sprintf(label, "%s%d", GetLoc(titleText->stringId, FindLocale("en", false, true)),
            AppMain::g_playerState.upgradeLevel[upgrade]);
    AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)3, "Shoppit");
    AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)5, GameConfig::GetAnalyticsReportCode());
    AppMain::g_analytics.SendEvent((AnalyticsTracker)1, "Shoppit", "Upgrades", label, 1);
}

/** For the Owl costume: with too few tokens only a "no" button is left. */
void ConfirmPurchase::PrepareOwlLayout(bool canAfford) {
    if (!canAfford) {
        yesButton->SetX(centreX);
        noButton->SetVisible(false);
    } else {
        float centreY = AppMain::GetLogicalHeight() * 0.5f;
        costText->SetText(0x140);
        costBox->SetSize(FVec2(costText->textSize.x + 52.0f, 40.0f));
        costBox->SetPosition(FVec2(centreX, centreY - 110.0f));
        costText->SetPosition(FVec2(centreX, centreY - 110.0f));
    }
    costText->textColour = 0xff00dffe;
    costBox->colour = 0xff00dffe;
}

void ConfirmPurchase::PrepareTokenLayout(bool canAfford) {
    if (!canAfford) {
        yesButton->SetX(centreX);
        noButton->SetVisible(false);
    } else {
        float centreY = AppMain::GetLogicalHeight() * 0.5f;
        costText->SetText(0x140);
        costBox->SetSize(FVec2(costText->textSize.x + 52.0f, 40.0f));
        float y = centreY - 110.0f;
        costBox->SetPosition(FVec2(centreX, y));
        costText->SetPosition(FVec2(centreX - 12.0f, y));
        costImage->SetPosition(costBox->position + FVec2(costBox->size.x * 0.5f + -20.0f, 0));
    }
    costBox->colour = 0xff00dffe;
    costText->textColour = 0xff00dffe;
    costImage->SetScale(0.32f);
}

}
