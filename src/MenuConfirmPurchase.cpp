#include "MenuConfirmPurchase.h"
#include "Tether.h"
#include <math.h>

/** The one function needed here; Player.h does not go together with the drawing classes yet. */
class Player {
public:
    bool AsyncLoadIsDone();
};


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

int ConfirmPurchase::OnUpdate(float deltaTime) {
    stash.Refresh();
    Widget* image = multiplierImage;
    float scale = image->scale;
    costumeLoaded = AppMain::GetPlayer()->AsyncLoadIsDone();
    previewImage->colour = costumeLoaded ? COLOUR_WHITE : 0x77ffffff;
    if (animState == ANIM_SPIN) {
        float time = animTime;
        float rotation = image->rotation;
        animTime = deltaTime * 2.0f + time;
        scale += animTime;
        if (scale > 1.75f)
            scale = 1.75f;
        image->SetScale(scale);
        rotation += time * 5.0f;
        if (rotation >= 720.0f) {
            rotation = 720.0f;
            animTime = 0;
            animState = ANIM_FLY;
        }
        image->SetRotation(rotation);
    }
    if (animState == ANIM_FLY) {
        FVec2 position = previewImage->GetPosition();
        if (position.x < centreX) {
            position.x += (centreX - position.x) * 0.1f + 1.0f;
            previewImage->SetPosition(position);
        }
        float part = animTime / 0.2f;
        if (part > 1.0f)
            part = 1.0f;
        u32 fadeOut = (u32)((1.0f - part) * 255.0f) << 24 | 0xffffff;
        u32 fadeIn = (u32)(part * 255.0f) << 24 | 0xffffff;
        yesButton->colour = fadeOut;
        noButton->colour = fadeOut;
        questionText->textColour = fadeOut;
        multiplierText->textColour = fadeOut;
        doneText->textColour = fadeIn;
        if (animTime > 1.0f) {
            stash.Refresh();
            animState = ANIM_DONE;
            image->SetVisible(false);
            stash.highlight.Start(HIGHLIGHT_0, stash.heartImage);
        } else {
            image->SetScale(animTime * -1.35f + 1.75f);
            float pulse = Abs(sinf(animTime * 360.0f * PI_OVER_180)) * -0.1f + 1.0f;
            doneText->SetScale(pulse);
            float time = animTime;
            FVec2 way = animStart - (stash.heartImage->position + FVec2(26.0f, 26.0f));
            float x = time * way.x;
            float curve = x * x * x / (way.x * way.x * way.x);
            float y = curve * way.y;
            image->SetPosition(animStart - FVec2(x, y));
            animTime += deltaTime;
        }
    } else if (animState == ANIM_DONE) {
        if (animTime > 2.0f) {
            image->SetRotation(0);
            animState = ANIM_NONE;
            animTime = 0;
            PopPage(0, true);
        } else {
            float pulse = Abs(sinf(animTime * 360.0f * PI_OVER_180)) * -0.1f + 1.0f;
            doneText->SetScale(pulse);
            animTime += deltaTime;
        }
    }
    return 0;
}

/** Shows the spinning loading picture while the costume is still being loaded. */
void ConfirmPurchase::RenderFramePostMenu2D(PrimitiveBuffer* buffer) {
    stash.RenderFramePostMenu2D(buffer);
    if (!costumeLoaded && !entering)
        AppMain::RenderLoadingTexture(previewImage->GetPosition(), 32.0f);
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

/** Moves everything to fit the texts, and the panel behind it. */
void ConfirmPurchase::InitLayout() {
    float height = AppMain::GetLogicalHeight();
    float width = AppMain::GetLogicalWidth();
    float centreY = height * 0.5f;
    float top = centreY - 200.0f;

    float extra = titleText->textSize.y > 50.0f ? titleText->textSize.y * 0.5f : 0.0f;
    float half = questionText->textSize.y * 0.5f + 10.0f;
    float y = half + image2->position.y;
    questionText->SetY(y);
    y = half + y;
    if (yesButton->flags & WIDGET_ENABLED) {
        y += Hud::GetImageHeight((Hud::Image)0x32) * 0.5f;
        yesButton->SetY(extra + y);
        noButton->SetY(yesButton->GetPosition().y);
        y += Hud::GetImageHeight((Hud::Image)0x32) * 0.5f;
    }
    float panelHeight = extra + (y + 15.0f - top);

    Poppit* poppit = AppMain::GetPoppit();
    if (kind == 1) {
        poppit->image = 14;
        poppit->SetVisible(true);
        costBox->colour = 0xff311ddf;
        if (AppMain::g_pTether->GetRgba().w > 0)
            AppMain::g_pTether->SetRgba(FVec4(223.0f / 255.0f, 29.0f / 255.0f, 49.0f / 255.0f, 1.0f));
    } else {
        poppit->image = 4;
        poppit->SetVisible(true);
        costBox->colour = COLOUR_WHITE;
    }
    costText->textColour = costBox->colour;

    float right = width - 30.0f;
    float panelWidth = questionText->textSize.x + 30.0f;
    panelWidth = Max(descriptionText->textSize.x + 30.0f, panelWidth);
    panelWidth = Max(titleText->textSize.x + 30.0f, panelWidth);
    if (panelWidth < 400.0f)
        panelWidth = 400.0f;
    float left = width - (panelWidth + 30.0f);
    AppMain::GetPoppit()->MoveTo(FVec2(left, top), FVec2(panelWidth, panelHeight));

    centreX = right + panelWidth * -0.5f;
    titleText->SetPosition(FVec2(centreX, centreY - 185.0f));
    image1->SetPosition(FVec2(centreX, centreY - 145.0f + extra));
    image2->SetPosition(FVec2(centreX, centreY + 85.0f + extra));
    yesButton->SetX(centreX - 100.0f);
    noButton->SetX(centreX + 100.0f);
    questionText->SetPosition(FVec2(centreX, extra + questionText->position.y));

    if (action == ACTION_HEARTS) {
        FVec2 badgePosition(left + Hud::GetImageWidth((Hud::Image)0x61) * 0.5f,
                            top + Hud::GetImageHeight((Hud::Image)0x61) * 0.5f);
        offer.badgeImage->SetPosition(badgePosition);
        offer.badgeText->SetPosition(offer.badgeImage->position + FVec2(-30.0f, -14.0f));
        offer.PositionOffer(FVec2(width - (panelWidth * 0.3f + 30.0f),
                                  top + panelHeight * 0.5f - 25.0f +
                                      (AppMain::g_pCurrentScreen == AppMain::g_pGame ? -30.0f : 0.0f)));
        previewImage->SetPosition(FVec2(centreX - panelWidth * 0.2f, centreY - 3.0f + extra) + previewOffset);
    } else {
        previewImage->SetPosition(FVec2(centreX, centreY - 3.0f + extra) + previewOffset);
    }

    if (multiplierImage->images[0]) {
        float x = centreX - 65.0f;
        FVec2 position = previewImage->position;
        previewImage->SetX(x);
        x += 130.0f;
        multiplierText->SetPosition(FVec2(x + 50.0f, position.y + 0.0f));
        multiplierImage->SetPosition(FVec2(x - 28.0f, position.y + 0.0f));
        float previewLeft = previewImage->position.x;
        float shift = previewLeft - (centreX + (multiplierImage->position.x - previewLeft) * -0.5f);
        previewImage->SetPosition(previewImage->position + FVec2(shift, 0));
        multiplierText->SetPosition(multiplierText->position + FVec2(shift, 0));
        multiplierImage->SetPosition(multiplierImage->position + FVec2(shift, 0));
        animStart = multiplierImage->position;
        previewImage->transition = TRANSITION_FADE | TRANSITION_FROM_RIGHT | TRANSITION_GROW;
    } else {
        previewImage->transition = TRANSITION_FADE;
    }

    if (costImage->flags & WIDGET_VISIBLE) {
        costBox->SetSize(FVec2(costText->textSize.x + 50.0f, 40.0f));
        y = centreY - 110.0f + extra;
        costBox->SetPosition(FVec2(centreX, y));
        costText->SetPosition(FVec2(centreX - 10.0f, y));
        costImage->SetPosition(costBox->position + FVec2(costBox->size.x * 0.5f + -20.0f, 0));
    } else {
        costText->SetVisible(true);
        costBox->SetVisible(true);
        y = centreY - 110.0f + extra;
        costText->SetPosition(FVec2(centreX + 5.0f, y));
        costBox->SetSize(FVec2(costText->textSize.x * 1.3f, 40.0f));
        costBox->SetPosition(FVec2(centreX, y));
    }
    doneText->SetPosition(FVec2(centreX, centreY + 150.0f));
    descriptionText->SetPosition(FVec2(centreX, centreY + 30.0f));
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
