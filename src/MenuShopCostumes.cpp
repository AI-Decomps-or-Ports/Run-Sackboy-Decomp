#include "MenuShopCostumes.h"

#include <math.h>
#include <time.h>

#include "Locale.h"
#include "Player.h"

namespace Menu {

EMIT static ShopCostumes* CreateShopCostumes() { return new ShopCostumes; }

/** The Santa costume is sold from the 1st of December to the 6th of January. */
bool ShopCostumes::IsSantaPurchasable() {
    time_t now = Resource::GetNetworkTime();
    if (now == 0) {
        Resource::CheckNetworkTime();
        ::time(&now);
    }
    tm* date = localtime(&now);
    bool purchasable = false;
    int daysLeft;
    if (date->tm_mon == 11) {
        purchasable = date->tm_mday > 0;
        daysLeft = 31 + 6 - date->tm_mday;
    } else if (date->tm_mon == 0) {
        purchasable = date->tm_mday < 7;
        daysLeft = date->tm_mday == 6 ? 1 : 6 - date->tm_mday;
    } else {
        daysLeft = 31 + 6 - date->tm_mday;
    }
    santaText->SetTextScale(1.0f);
    if (daysLeft >= 2) {
        char number[16];
        PrintNumber(daysLeft, number);
        snprintf(santaDaysString, sizeof santaDaysString, GetLoc(0x269, Resource::GetLocale()), number);
        santaText->SetText(santaDaysString);
    } else {
        santaText->SetText(0x26a);
    }
    santaText->SetTextScale(104.0f / santaText->textSize.x);
    return purchasable;
}

/** Shows or hides a costume. The first one, Santa, has no ribbon. */
void ShopCostumes::SetVisible(int item, bool visible) {
    if (item != 0)
        items[item].ribbon->SetVisible(visible);
    items[item].wornText->SetVisible(visible);
    items[item].wornImage->SetVisible(visible);
    items[item].soldImage->SetVisible(visible);
    items[item].costText->SetVisible(visible);
    items[item].costBox->SetVisible(visible);
    items[item].picture->SetVisible(visible);
    items[item].titleText->SetVisible(visible);
    items[item].saleBox->SetVisible(visible);
    items[item].back->SetVisible(visible);
}

/** Shows what a costume adds to the score multiplier. */
void ShopCostumes::ApplyBoostInfoLayout(u32 item) {
    u32 total = items[item].boosts[0].amount + items[item].boosts[1].amount + items[item].boosts[2].amount + items[item].boosts[3].amount;
    if (total) {
        sprintf(items[item].boostString, "+%u", total);
        items[item].boostText->SetText(items[item].boostString);
    } else {
        items[item].boostText->SetText(-1);
        items[item].boostText->SetImage((Hud::Image)0);
    }
}

void ShopCostumes::CostumeItem::SetActive(bool on) {
    wornImage->SetVisible(on);
    wornText->SetVisible(on);
    soldImage->SetVisible(on);
    ribbon->SetVisible(on);
    picture->SetVisible(on);
    costImage->SetVisible(on);
    titleText->SetVisible(on);
    boostImage->SetVisible(on);
    boostText->SetVisible(on);
    back->SetVisible(on);
    costText->SetVisible(on);
    costBox->SetVisible(on);
    saleBox->SetVisible(on);
    active = on;
}

/** Writes the price on every costume that costs something. */
void ShopCostumes::UpdateCostumeCost() {
    AppMain::g_playerState.costumeOwned[COSTUME_DEFAULT] |= 7;
    AppMain::g_playerState.dirty = true;
    for (u32 i = 0; i < COSTUME_COUNT; i++) {
        if (costs[i]) {
            SetCost(i, costs[i]);
            continue;
        }
        switch (GetCostumeByUnlockOrder(i)) {
            case COSTUME_AVIATOR:
                SetTokenItemCost(i, 5);
                break;
            case COSTUME_SANTA:
                if (IsSantaPurchasable() == true)
                    SetSantaClausCost(i);
                break;
            case COSTUME_OWL:
                SetOwlCostumeCost(i);
                break;
            case COSTUME_WOLF:
                SetTokenItemCost(i, 6);
                break;
        }
    }
}

/** A price in bubbles. */
void ShopCostumes::SetCost(int item, int cost) {
    PrintNumber(cost, items[item].costString);
    items[item].costText->SetText(items[item].costString);
    items[item].costBox->SetSize(FVec2(items[item].costText->textSize.x + 50.0f, 40.0f));
    items[item].costBox->borderSize = 20.0f;
    items[item].costBox->SetPosition(items[item].costText->GetPosition() + FVec2(30.0f, 0.0f));
    items[item].costImage->SetPosition(items[item].costText->GetPosition() + FVec2(11.0f, 0.0f));
}

/** A price in tokens, which are found in lucky chests: how many the player has and how many are needed.
 *  kind: 5 for the aviator's tokens, 6 for the wolf's */
void ShopCostumes::SetTokenItemCost(int item, int kind) {
    bool enough = false;
    char ownedString[8];
    char neededString[8];
    if (kind == 6) {
        u32 owned = AppMain::g_playerState.wolfTokens;
        u32 needed = AppMain::g_pGame->commerce.wolfTokensNeeded;
        PrintNumber(owned, ownedString);
        PrintNumber(AppMain::g_pGame->commerce.wolfTokensNeeded, neededString);
        enough = owned >= needed;
    } else if (kind == 5) {
        u32 owned = AppMain::g_playerState.nessieTokens;
        u32 needed = AppMain::g_pGame->commerce.nessieTokensNeeded;
        PrintNumber(owned, ownedString);
        PrintNumber(AppMain::g_pGame->commerce.nessieTokensNeeded, neededString);
        enough = owned >= needed;
    }
    items[item].costImage->SetVisible(!items[item].owned);
    if (enough) {
        Widget* w = items[item].costText;
        w->SetText(0x140);
        w->SetTextScale(1.0f);
        float width = items[item].costText->textSize.x;
        float scale = 1.0f;
        if (width / 110.0f > 1.0f)
            scale = 1.0f / (width / 110.0f);
        items[item].costText->SetTextScale(scale);
        items[item].costBox->SetSize(FVec2(scale * (items[item].costText->textSize.x + 26.0f) + 24.0f, 40.0f));
        items[item].costBox->borderSize = 20.0f;
        items[item].costBox->SetPosition(items[item].costText->GetPosition() + FVec2(30.0f, 0.0f));
        items[item].costImage->SetPosition(items[item].costText->GetPosition() + FVec2(12.0f, 0.0f));
        items[item].saleBox->SetText(0x1fd);
    } else {
        snprintf(items[item].costString, sizeof items[item].costString, "%s/%s", ownedString, neededString);
        items[item].costText->SetText(items[item].costString);
        items[item].costBox->SetSize(FVec2(items[item].costText->textSize.x + 50.0f, 40.0f));
        items[item].costBox->borderSize = 20.0f;
        items[item].costBox->SetPosition(items[item].costText->GetPosition() + FVec2(30.0f, 0.0f));
        items[item].costImage->SetPosition(items[item].costText->GetPosition() + FVec2(12.0f, 0.0f));
        items[item].saleBox->SetText(0x115);
    }
    items[item].saleBox->SetSize(FVec2(items[item].saleBox->textSize.x + 20.0f, 40.0f));
    items[item].costText->SetFlag(WIDGET_ADDITIVE, enough);
    items[item].costBox->SetFlag(WIDGET_ADDITIVE, enough);
    items[item].costImage->SetFlag(WIDGET_ADDITIVE, enough);
}

/** The Santa costume costs real money. */
void ShopCostumes::SetSantaClausCost(int item) {
    int index = Resource::IapFindProduct(AppMain::kProductCostumeSantaClaus);
    if (index != -1)
        snprintf(items[item].costString, sizeof items[item].costString, "%s", Resource::IapGetProductPriceString(index));
    if (index == -1 || !items[item].costString[0])
        snprintf(items[item].costString, sizeof items[item].costString, "%s", GetLoc(134, Resource::GetLocale()));
    float centreX = AppMain::GetLogicalWidth() - 232.0f;
    items[item].costText->SetText(items[item].costString);
    Widget* w = items[item].costText;
    w->SetX(centreX + 184.0f - 45.0f - 24.0f);
    w->textOffset.x = 0;
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->align = ALIGN_CENTRE;
    w = items[item].costBox;
    w->SetSize(FVec2(items[item].costText->textSize.x + 28.0f, 40.0f));
    w->borderSize = 20.0f;
    w->SetPosition(items[item].costText->GetPosition());
    w->align = ALIGN_CENTRE;
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
}

/** The owl costume can't be bought: it shows 100,000 until it is unlocked, and is free then. */
void ShopCostumes::SetOwlCostumeCost(int item) {
    bool unlocked = (AppMain::g_playerState.purchases & PURCHASE_OWL_COSTUME) != 0;
    items[item].costImage->SetVisible(!unlocked);
    Widget* text = items[item].costText;
    text->SetX(items[0].costText->position.x - 55.0f);
    text->textOffset.x = 0;
    text->textPlacement = TEXT_CENTRE;
    text->SetTextAlign(ALIGN_CENTRE);
    text->align = ALIGN_CENTRE;
    Widget* box = items[item].costBox;
    box->borderSize = 20.0f;
    box->align = ALIGN_CENTRE;
    box->textPlacement = TEXT_CENTRE;
    box->SetTextAlign(ALIGN_CENTRE);
    if (unlocked) {
        items[item].costText->SetText(0x140);
        items[item].costText->SetTextScale(1.0f);
        float width = items[item].costText->textSize.x;
        float scale = 1.0f;
        if (width / 136.0f > 1.0f)
            scale = 1.0f / (width / 136.0f);
        items[item].costText->SetTextScale(scale);
        items[item].costText->SetPosition(items[item].costText->GetPosition() + FVec2(8.0f, 0.0f));
        items[item].costBox->SetSize(FVec2(scale * (items[item].costText->textSize.x + 26.0f), 40.0f));
        items[item].costBox->borderSize = 20.0f;
        items[item].costBox->SetPosition(items[item].costText->GetPosition());
        items[item].saleBox->SetText(0x1fd);
    } else {
        PrintNumber(100000, items[item].costString);
        items[item].costText->SetText(items[item].costString);
        items[item].costBox->SetSize(FVec2(items[item].costText->textSize.x + 50.0f, 40.0f));
        items[item].costBox->borderSize = 20.0f;
        items[item].costBox->SetPosition(items[item].costText->GetPosition() + FVec2(8.0f, 0.0f));
        items[item].costImage->SetPosition(items[item].costBox->GetPosition() + FVec2(items[item].costText->textSize.x * 0.5f + 6.0f, 0.0f));
        items[item].saleBox->SetText(0x115);
    }
    items[item].saleBox->SetSize(FVec2(items[item].saleBox->textSize.x + 20.0f, 40.0f));
    items[item].costText->SetFlag(WIDGET_ADDITIVE, unlocked);
    items[item].costBox->SetFlag(WIDGET_ADDITIVE, unlocked);
    items[item].costImage->SetFlag(WIDGET_ADDITIVE, unlocked);
}

void ShopCostumes::InitAllDynamicText() { RefreshLayout(); }

/** While Sackboy's new clothes are being loaded, a spinning picture lies over the costume. */
void ShopCostumes::RenderFramePostMenu2D(PrimitiveBuffer* buffer) {
    stash.RenderFramePostMenu2D(buffer);
    if (!costumeLoaded && loadingItem < COSTUME_COUNT) {
        FVec2 position = slider->GetPosition();
        FVec2 size = slider->GetSize();
        float scroll = slider->scroll.y;
        FVec2 centre = items[loadingItem].picture->GetPosition();
        AppMain::g_pPrimBuffer->clipMin = position;
        AppMain::g_pPrimBuffer->clipMax = position + size;
        AppMain::RenderLoadingTexture(centre + FVec2(0.0f, scroll), 32.0f);
    }
}

/** The button to share the costume that is worn, for as long as it has not been shared. */
void ShopCostumes::CheckBragButton() {
    for (u32 i = 0; i < COSTUME_COUNT; i++) {
        if (!items[i].owned || !items[i].worn)
            continue;
        /* ORIGINAL BEHAVIOR: takes the place in the list for the costume's number here. */
        if (!AppMain::g_playerState.costumeBragged[i] && GetCostumeByUnlockOrder(i) != COSTUME_DEFAULT) {
            if (Resource::FacebookGetCostumeBragStatus(i) == true) {
                AppMain::g_playerState.costumeBragged[i] = true;
                AppMain::g_playerState.dirty = true;
                AppMain::g_playerState.SaveState();
            }
            bragItem = i;
            if (!(bragButton->flags & WIDGET_VISIBLE) && Resource::FacebookHasPublishPermissions() == true) {
                bragButton->SetVisible(true);
                bragText->SetVisible(true);
                bragRibbon->SetVisible(true);
            }
        } else {
            HideBragButton();
        }
    }
}

/** Shows which costumes are owned and worn, and puts the frame around the one that is being pressed. */
void ShopCostumes::UpdateItemVisuals(float deltaTime) {
    float top = slider->position.y;
    float bottom = top + slider->size.y;
    Widget* touched = pressedWidget;
    bool pressed = false;
    const float FADE = 30.0f;
    for (u32 i = 0; i < COSTUME_COUNT; i++) {
        CostumeItem& item = items[i];
        item.soldImage->SetVisible(item.owned);
        if (item.owned) {
            if (item.worn) {
                CheckBragButton();
                item.soldImage->SetImage((Hud::Image)15);
                item.wornImage->SetPosition(item.back->GetPosition() + FVec2(-7.0f, slider->scroll.y + 50.0f - slider->scrollSpeed.y));
                item.wornText->SetPosition(item.wornImage->GetPosition());

                float y = item.wornImage->position.y;
                float shown = 0;
                if (!(top > y)) {
                    if (top + FADE < y && bottom - FADE > y)
                        shown = 1.0f;
                    else
                        shown = (y - top) / FADE;
                }
                if (bottom < y)
                    shown = 0;
                else if (bottom - FADE < y)
                    shown = (y - (bottom - FADE)) / -FADE + 1.0f;
                float swing = sinf(wornAngle);
                float scale = shown;
                if (scale < 1.0f) {
                    if (scale < 0)
                        scale = 0;
                } else {
                    scale = item.wornImage->scale + 0.05f;
                    if (scale >= 1.0f) {
                        scale = Abs(swing) * 0.075f + 1.0f;
                        wornAngle += deltaTime * 3.0f;
                        if (wornAngle > 6.28318f)
                            wornAngle -= 6.28318f;
                    } else {
                        wornAngle = 0;
                    }
                }
                item.wornImage->SetRotation(swing * 10.0f);
                item.wornText->SetRotation(swing * 10.0f);
                item.wornImage->SetScale(scale);
                item.wornText->SetScale(scale);
                u32 alpha = scale > 0.05f ? 0xff000000 : (u32)(scale * 255.0f) << 24;
                item.wornImage->colour = (g_menuColours.costumes[i] & 0xffffff) | alpha;
                item.wornText->colour = alpha | 0xffffff;
            } else {
                item.soldImage->SetImage((Hud::Image)16);
            }
        }
        if (touched == item.back) {
            item.saleBox->SetVisible(false);
            pressedBox->SetPosition(touched->position + touched->size * 0.5f);
            pressed = true;
        } else {
            item.saleBox->SetVisible(!item.owned && item.active);
        }
    }
    pressedBox->SetVisible(pressed);
}

/** Pays for a costume and hands it out. The fewer costumes are missing, the more urgent the phone's reminder. */
void ShopCostumes::PerformCostumePurchase() {
    if (purchaseKind == BUY_ALL) {
        AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)5, GameConfig::GetAnalyticsReportCode());
        AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)3, "Shoppit");
        AppMain::g_analytics.SendEvent((AnalyticsTracker)1, "Shoppit", "Costume",
                                       GetLoc(GetCostumeName((Costume)purchaseCostume), GetDefaultLocale()), 1);
        for (int part = 0; part < 3; part++) {
            AppMain::g_playerState.costumeOwned[purchaseCostume] |= 1 << part;
            AppMain::g_playerState.dirty = true;
        }
        AppMain::SpendBubbles(costs[purchaseCost]);
        costs[purchaseCost] = 0;
        items[purchaseItem].costText->SetText(0x114);
        items[purchaseItem].costText->SetFont(15);
        u32 owned = 0;
        for (int costume = 1; costume < COSTUME_COUNT; costume++) {
            if ((AppMain::g_playerState.costumeOwned[costume] & 7) == 7)
                owned++;
        }
        if (owned >= 10) {
            if (!(AppMain::g_playerState.flags & FLAG_TEN_COSTUMES)) {
                AppMain::g_playerState.flags |= FLAG_TEN_COSTUMES;
                AppMain::g_playerState.dirty = true;
                AppMain::g_playerState.SaveState();
            }
        } else {
            const int TWO_DAYS = 2 * 24 * 60 * 60;
            if (owned == 1)
                Resource::SetupLocalNotification(Resource::NOTIFICATION_COSTUMES, TWO_DAYS, 1, true, GetLoc(113, Resource::GetLocale()), 12);
            else if (owned > 0)
                Resource::SetupLocalNotification(Resource::NOTIFICATION_COSTUMES, TWO_DAYS, owned, true, GetLoc(114, Resource::GetLocale()), 12);
            else
                Resource::SetupLocalNotification(Resource::NOTIFICATION_COSTUMES, TWO_DAYS, 0, true, GetLoc(115, Resource::GetLocale()), 12);
            Resource::SetupLocalNotification(Resource::NOTIFICATION_0, 0, -1, false, "", -1);
        }
    }
    purchaseKind = BUY_NOTHING;
    AppMain::g_playerState.SaveState();
    CheckBragButton();
}

/** Tries on a costume that costs tokens and asks whether to buy it, or says how many tokens are missing. */
void ShopCostumes::HandleTokenItemPress(int item, Costume costume) {
    SaveWorn();
    u32 owned;
    u32 needed;
    bool enough;
    int missingId;
    int enoughId;
    int image;
    if (costume == COSTUME_WOLF) {
        owned = AppMain::g_playerState.wolfTokens;
        needed = AppMain::g_pGame->commerce.wolfTokensNeeded;
        enough = owned >= needed;
        missingId = 0x2a1;
        enoughId = 0x2a3;
        image = 75;
    } else if (costume == COSTUME_AVIATOR) {
        owned = AppMain::g_playerState.nessieTokens;
        needed = AppMain::g_pGame->commerce.nessieTokensNeeded;
        enough = owned >= needed;
        missingId = 0x21f;
        enoughId = 0x231;
        image = 74;
    } else {
        return;
    }
    Wear(costume);
    RefreshCostume();
    AppMain::TriggerPurchaseNewCostume();
    loadingItem = item;
    if (items[item].owned)
        return;
    purchaseCostume = costume;
    purchaseItem = item;
    for (u32 i = 0; i < COSTUME_COUNT; i++) {
        if (GetCostumeByUnlockOrder(i) == costume) {
            purchaseCost = i;
            break;
        }
    }
    purchaseKind = BUY_ALL;
    confirmPage.previewImage->SetImage(items[item].picture->images[0]);
    confirmPage.kind = 0;
    if (enough == true) {
        confirmPage.questionText->SetText(enoughId);
        confirmPage.titleText->SetText(items[item].nameId);
        confirmPage.action = ConfirmPurchase::ACTION_COSTUME;
        PushPage(&confirmPage, 0, true);
        confirmPage.costImage->SetImage((Hud::Image)image);
        confirmPage.PrepareTokenLayout(true);
    } else {
        char number[12];
        char neededString[8];
        PrintNumber(owned, number);
        PrintNumber(needed, neededString);
        snprintf(questionString, 20, "%s/%s", number, neededString);
        confirmPage.SetCost(0);
        snprintf(confirmPage.costString, sizeof confirmPage.costString, "%s", questionString);
        confirmPage.costText->SetText(confirmPage.costString);
        PrintNumber(needed - owned, number);
        snprintf(tokensString, sizeof tokensString, GetLoc(missingId, Resource::GetLocale()), number);
        confirmPage.questionText->SetText(tokensString);
        confirmPage.titleText->SetText(items[item].nameId);
        confirmPage.action = ConfirmPurchase::ACTION_COSTUME;
        PushPage(&confirmPage, 0, true);
        confirmPage.costImage->SetImage((Hud::Image)image);
        confirmPage.yesButton->SetX(confirmPage.centreX);
        confirmPage.noButton->SetVisible(false);
        confirmPage.costBox->colour = TOKEN_COLOUR;
        confirmPage.costText->textColour = TOKEN_COLOUR;
        confirmPage.costImage->SetScale(0.32f);
    }
}

/** Tries on the Santa costume and asks whether to buy it for real money. */
void ShopCostumes::HandleSantaPress(int item) {
    SaveWorn();
    Wear(COSTUME_SANTA);
    RefreshCostume();
    AppMain::TriggerPurchaseNewCostume();
    loadingItem = item;
    if (AppMain::g_playerState.purchases & PURCHASE_SANTA_COSTUME)
        return;
    purchaseCostume = COSTUME_SANTA;
    purchaseItem = item;
    purchaseCost = COSTUME_SANTA;
    purchaseKind = BUY_ALL;
    product = AppMain::kProductCostumeSantaClaus;
    int index = Resource::IapFindProduct(product);
    if (index != -1)
        snprintf(questionString, 20, "%s", Resource::IapGetProductPriceString(index));
    if (index == -1 || !questionString[0])
        snprintf(questionString, 20, "%s", GetLoc(134, Resource::GetLocale()));
    confirmPage.SetCostString(questionString);
    confirmPage.previewImage->SetImage(items[item].picture->images[0]);
    confirmPage.kind = 0;
    confirmPage.questionText->SetText(0x26b);
    confirmPage.titleText->SetText(items[item].nameId);
    confirmPage.action = ConfirmPurchase::ACTION_6;
    confirmPage.multiplierText->SetText("");
    confirmPage.multiplierImage->SetImage((Hud::Image)0);
    PushPage(&confirmPage, 0, true);
    confirmPage.costImage->SetImage((Hud::Image)0);
    float y = AppMain::GetLogicalHeight() * 0.5f - 110.0f;
    confirmPage.costBox->SetSize(FVec2(confirmPage.costText->textSize.x + 28.0f, 40.0f));
    confirmPage.costBox->SetPosition(FVec2(confirmPage.centreX, y));
    confirmPage.costText->SetPosition(FVec2(confirmPage.centreX, y));
    confirmPage.costBox->colour = COLOUR_WHITE;
    confirmPage.costText->textColour = COLOUR_WHITE;
    storeStep = STORE_ASKED;
}

/** Tries on the owl costume; it can be taken once it is unlocked. */
void ShopCostumes::HandleOwlPress(int item) {
    SaveWorn();
    Wear(COSTUME_OWL);
    RefreshCostume();
    AppMain::TriggerPurchaseNewCostume();
    loadingItem = item;
    if (items[item].owned)
        return;
    for (u32 i = 0; i < COSTUME_COUNT; i++) {
        if (GetCostumeByUnlockOrder(i) == COSTUME_OWL) {
            purchaseCost = i;
            break;
        }
    }
    purchaseCostume = COSTUME_OWL;
    purchaseItem = item;
    purchaseKind = BUY_ALL;
    confirmPage.previewImage->SetImage(items[item].picture->images[0]);
    confirmPage.kind = 0;
    confirmPage.titleText->SetText(items[item].nameId);
    confirmPage.action = ConfirmPurchase::ACTION_COSTUME;
    if (AppMain::g_playerState.purchases & PURCHASE_OWL_COSTUME) {
        confirmPage.questionText->SetText(0x29e);
        PushPage(&confirmPage, 0, true);
        confirmPage.costImage->SetImage((Hud::Image)0);
        confirmPage.PrepareOwlLayout(true);
    } else {
        PrintNumber(100000, questionString);
        confirmPage.SetCost(0);
        snprintf(confirmPage.costString, sizeof confirmPage.costString, "%s", questionString);
        confirmPage.costText->SetText(confirmPage.costString);
        confirmPage.questionText->SetText(0x27c);
        PushPage(&confirmPage, 0, true);
        confirmPage.costImage->SetImage(items[item].costImage->images[0]);
        confirmPage.yesButton->SetX(confirmPage.centreX);
        confirmPage.noButton->SetVisible(false);
        confirmPage.costText->textColour = TOKEN_COLOUR;
        confirmPage.costBox->colour = TOKEN_COLOUR;
    }
}

int ShopCostumes::OnUpdate(float deltaTime) {
    costumeLoaded = AppMain::GetPlayer()->AsyncLoadIsDone();
    backButton->SetVisible(true);
    int page = -slider->nextPageX;
    if (page > 0)
        page = 0;
    pageImage->SetImage(page == 0 ? (Hud::Image)109 : (Hud::Image)108);
    switch (page) {
        case 0:
            titleText->SetText(176);
            break;
        case 1:
            titleText->SetText(249);
            break;
        case 2:
            titleText->SetText(250);
            break;
        case 3:
            titleText->SetText(251);
            break;
    }
    arrowAngle += 0.1f;
    float pulse = Abs(sinf(arrowAngle) * 0.25f) + 1.0f;
    upArrow->SetScale(pulse);
    downArrow->SetScale(pulse);
    leftArrow->SetScale(2.25f - pulse);
    rightArrow->SetScale(2.25f - pulse);

    FVec2 low = slider->scrollMin;
    FVec2 high = slider->scrollMax;
    for (u32 i = 0; i < COSTUME_COUNT; i++)
        items[i].picture->colour = COLOUR_WHITE;
    if (loadingItem < COSTUME_COUNT)
        items[loadingItem].picture->colour = costumeLoaded ? COLOUR_WHITE : 0x77ffffff;
    low = low + FVec2(30.0f, 30.0f);
    high = high + FVec2(-30.0f, -30.0f);
    if (scrolling) {
        scrollBack = false;
    } else {
        FVec2 scroll = slider->GetScroll();
        if (scrollBack && costumeLoaded)
            slider->SetScroll(scroll + (savedScroll - scroll) * 0.1f);
        if (scroll.y > high.y)
            slider->SetScroll(FVec2(scroll.x, scroll.y - ((scroll.y - high.y) * 0.2f + 1.0f)));
        else if (scroll.y < low.y)
            slider->SetScroll(FVec2(scroll.x, scroll.y + ((low.y - scroll.y) * 0.2f + 1.0f)));
    }

    FVec2 scroll = slider->GetScroll();
    bool moreAbove = high.y > scroll.y + 1.0f;
    bool moreBelow = low.y < scroll.y - 1.0f;
    for (u32 i = 0; i < 4; i++) {
        bool show = false;
        switch (i) {
            case 0:
                show = (!scrolling || canScrollY) && moreAbove;
                break;
            case 1:
                show = (!scrolling || canScrollY) && moreBelow;
                break;
            case 2:
                show = (!scrolling || canScrollX) && high.x > scroll.x + 100.0f;
                break;
            case 3:
                show = (!scrolling || canScrollX) && low.x < scroll.x - 100.0f;
                break;
        }
        if (show) {
            arrowAlphas[i] += 0.075f;
            if (arrowAlphas[i] > 1.0f)
                arrowAlphas[i] = 1.0f;
        } else {
            arrowAlphas[i] -= 0.075f;
            if (arrowAlphas[i] < 0)
                arrowAlphas[i] = 0;
        }
        (&upArrow)[i]->colour = ((int)(arrowAlphas[i] * 255.0f) << 24) | 0xffffff;
    }

    if (bragButton->flags & WIDGET_VISIBLE) {
        float scale;
        if (bragTime < 2.0f) {
            scale = bragButton->scale;
        } else {
            bragTime += 10.0f;
            scale = (Abs(sinf((bragTime - 2.0f) * 0.01745328f)) * 0.2f + 1.0f) * 0.8f;
            if (bragTime > 362.0f)
                bragTime = 0;
        }
        bragButton->SetScale(scale);
        bragTime += deltaTime;
    }
    UpdateItemVisuals(deltaTime);
    return 0;
}

/** Sees how the page that asks and the page that buys were left, and dresses Sackboy as before if nothing was bought. */
void ShopCostumes::OnBeginEnter() {
    wornChanged = false;
    if (AppMain::g_pFrontEnd) {
        AppMain::g_pFrontEnd->costumeScreenActive = true;
        AppMain::g_pFrontEnd->customScreenActive = false;
    }
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    AppMain::GetPoppit()->image = 4;
    AppMain::GetPoppit()->SetVisible(true);
    AppMain::GetPoppit()->MoveTo(FVec2(width - 432.0f, 32.0f), FVec2(400.0f, height - 64.0f));
    backButton->SetPosition(FVec2(width - 16.0f - 37.0f, 50.0f));

    bool undress = true;
    bool buyBubbles = false;
    if (storeStep == STORE_NONE) {
        if (bubblesBought) {
            bubblesBought = false;
            if (purchasePage.succeeded) {
                confirmPage.kind = 0;
                PushPage(&confirmPage, 0, true);
                confirmPage.confirmed = true;
                confirmPage.InitCostumeAnim(true);
                return;
            }
        } else if (purchaseKind != BUY_NOTHING && confirmPage.confirmed && !confirmPage.refused) {
            if (confirmPage.kind == 1) {
                buyBubbles = true;
            } else {
                if (confirmPage.kind == 0)
                    PerformCostumePurchase();
                purchaseKind = BUY_NOTHING;
                undress = false;
            }
        }
    } else if (storeStep == STORE_BUYING) {
        storeStep = STORE_NONE;
        if (purchasePage.succeeded) {
            AppMain::TriggerPurchaseNewCostume();
            AudioFX::Play((AudioFX::ID)15, 1.0f, 1.0f, false, false);
            AppMain::ExplicitAwardPurchase(product);
            AppMain::g_playerState.SaveState();
            undress = false;
        }
    } else if (storeStep == STORE_ASKED) {
        if (confirmPage.confirmed && !confirmPage.refused && Resource::IapRequestPurchase(Resource::IapFindProduct(product)) == true) {
            storeStep = STORE_BUYING;
            purchasePage.bubbles = -1;
            purchasePage.oldHearts = 0;
            purchasePage.hearts = 0;
            purchasePage.productId = product;
            purchasePage.spinnerImage->SetImage(confirmPage.previewImage->images[0]);
            purchasePage.specialImage = -1;
            purchasePage.special = -1;
            purchasePage.SetBubbleHeartsStrImg(189, 196, (Hud::Image)0, (Hud::Image)0);
            PushPage(&purchasePage, 0, true);
            undress = false;
        } else {
            storeStep = STORE_NONE;
        }
    }

    if (retryPurchase) {
        purchaseKind = BUY_ALL;
        undress = true;
        retryPurchase = false;
    }
    if (buyBubbles == true) {
        int pack;
        const char* packProduct = AppMain::GetBubbleProduct(confirmPage.cost - AppMain::g_playerState.bubbles, pack);
        if (pack >= 0) {
            if (Resource::IapRequestPurchase(Resource::IapFindProduct(packProduct)) == true) {
                purchasePage.bubbles = BUBBLE_PACK_SIZES[pack];
                purchasePage.oldHearts = 0;
                purchasePage.hearts = 0;
                purchasePage.spinnerImage->SetImage((Hud::Image)(pack + 163));
                purchasePage.specialImage = -1;
                purchasePage.special = -1;
                purchasePage.SetBubbleHeartsStrImg(pack + 189, 196, (Hud::Image)(pack + 90), (Hud::Image)GetSeparatorImage());
                purchasePage.productId = packProduct;
                PushPage(&purchasePage, 0, true);
                bubblesBought = true;
                return;
            }
            ShopBubbles::ShowStoreError();
            undress = true;
        }
    }
    if (undress == true) {
        loadingItem = oldWorn[0];
        for (u32 i = 0; i < COSTUME_COUNT; i++) {
            if (GetCostumeByUnlockOrder(i) == oldWorn[0]) {
                loadingItem = i;
                break;
            }
        }
        switch (purchaseKind) {
            case BUY_HEAD:
                AppMain::g_playerState.costumeWorn[0] = oldWorn[0];
                AppMain::g_playerState.dirty = true;
                break;
            case BUY_BODY:
                AppMain::g_playerState.costumeWorn[1] = oldWorn[1];
                AppMain::g_playerState.dirty = true;
                break;
            case BUY_LEGS:
                AppMain::g_playerState.costumeWorn[2] = oldWorn[2];
                AppMain::g_playerState.dirty = true;
                break;
            case BUY_ALL:
                AppMain::g_playerState.costumeWorn[0] = oldWorn[0];
                AppMain::g_playerState.costumeWorn[1] = oldWorn[1];
                AppMain::g_playerState.costumeWorn[2] = oldWorn[2];
                AppMain::g_playerState.dirty = true;
                break;
        }
        if (AppMain::g_pFrontEnd)
            AppMain::g_pFrontEnd->RefreshCostume();
        purchaseKind = BUY_NOTHING;
    }

    UpdateCostumeCost();
    stash.OnBeginEnter();
    InitLayout(false);
    arrowAngle = 0;
    UpdateItemVisuals(0);
    if (!(AppMain::g_playerState.progress & PROGRESS_COSTUMES_SEEN)) {
        AppMain::g_playerState.progress |= PROGRESS_COSTUMES_SEEN;
        AppMain::g_playerState.dirty = true;
        AppMain::g_playerState.SaveState();
        if (!AppMain::g_pNagPage->active && !GetPage(1)) {
            AppMain::g_pNagPage->Setup(NAG_COSTUMES, 37, 38, 0, false, -1, (Hud::Image)0, 178, (Hud::Image)0, 0);
            PushPage(AppMain::g_pNagPage, 1, true);
        }
    }
    pressedBox->SetVisible(false);
    scrollBack = false;
    CheckBragButton();
    costumeLoaded = true;
}

void ShopCostumes::OnRelease(Widget* widget) {
    /** Pictures for sharing on Facebook, by costume. */
    static const char* const kPictures[COSTUME_COUNT] = {
        "",
        "http://rsbr.s3-website-eu-west-1.amazonaws.com/FacebookAssets/04_COS_HORSERIDER.jpg?",
        "http://rsbr.s3-website-eu-west-1.amazonaws.com/FacebookAssets/02_COS_PRINCESS.jpg?",
        "http://rsbr.s3-website-eu-west-1.amazonaws.com/FacebookAssets/05_COS_FOOTBALLER.jpg?",
        "http://rsbr.s3-website-eu-west-1.amazonaws.com/FacebookAssets/03_COS_YETI.jpg?",
        "http://rsbr.s3-website-eu-west-1.amazonaws.com/FacebookAssets/08_COS_SAKICORN.jpg?",
        "http://rsbr.s3-website-eu-west-1.amazonaws.com/FacebookAssets/01_COS_KANGAROO.jpg?",
        "http://rsbr.s3-website-eu-west-1.amazonaws.com/FacebookAssets/07_COS_MAYAN.jpg?",
        "http://rsbr.s3-website-eu-west-1.amazonaws.com/FacebookAssets/06_COS_CROC.jpg?",
        "http://rsbr.s3-website-eu-west-1.amazonaws.com/FacebookAssets/09_COS_AVIATOR.jpg?",
        "http://rsbr.s3-website-eu-west-1.amazonaws.com/FacebookAssets/10_COS_SANTA.jpg?",
        "http://rsbr.s3-website-eu-west-1.amazonaws.com/FacebookAssets/11_COS_OWL.jpg?",
        "http://rsbr.s3-website-eu-west-1.amazonaws.com/FacebookAssets/12_COS_WOLF.jpg?"};

    stash.Refresh();
    wornChanged = false;
    if (backButton == widget) {
        purchaseKind = BUY_NOTHING;
        confirmPage.confirmed = false;
        PopPage(0, true);
        return;
    }
    bool goOn = true;
    for (u32 i = 0; goOn && i < COSTUME_COUNT; i++) {
        CostumeItem& item = items[i];
        goOn = true;
        if (item.back == widget) {
            if (item.worn) {
                RefreshLayout();
                return;
            }
            const char* packProduct = 0;
            int packBubbles = 0;
            int costume = GetCostumeByUnlockOrder(i);
            confirmPage.multiplierText->SetText(item.boostString);
            confirmPage.multiplierImage->SetImage(item.boostImage->images[0]);
            switch (costume) {
                case COSTUME_AVIATOR:
                case COSTUME_WOLF:
                    HandleTokenItemPress(i, (Costume)costume);
                    goOn = true;
                    break;
                case COSTUME_SANTA:
                    HandleSantaPress(i);
                    goOn = true;
                    break;
                case COSTUME_OWL:
                    HandleOwlPress(i);
                    goOn = true;
                    break;
                default:
                    goOn = false;
                    loadingItem = i;
                    SaveWorn();
                    if (i == 1) {
                        /* The second one is the costume that everybody has. */
                        Wear(COSTUME_DEFAULT);
                        wornChanged = true;
                        AppMain::TriggerPurchaseNewCostume();
                        HideBragButton();
                    } else if (costs[i]) {
                        u32 bubbles = AppMain::g_playerState.bubbles;
                        u32 cost = costs[i];
                        Wear(costume);
                        wornChanged = true;
                        AppMain::TriggerCostumeNewBody();
                        purchaseCostume = costume;
                        purchaseItem = i;
                        purchaseCost = i;
                        purchaseKind = BUY_ALL;
                        confirmPage.SetCost(costs[i]);
                        confirmPage.previewImage->SetImage(item.picture->images[0]);
                        if (bubbles < cost) {
                            confirmPage.action = ConfirmPurchase::ACTION_COSTUME;
                            confirmPage.kind = 1;
                            AppMain::GetCantAffordNeedBubblesString(costs[i] - AppMain::g_playerState.bubbles, packProduct, packBubbles);
                            snprintf(questionString, sizeof questionString, "%s", g_menuColours.cantAffordText);
                        } else {
                            confirmPage.kind = 0;
                            snprintf(questionString, sizeof questionString, GetLoc(121, Resource::GetLocale()), costs[i]);
                        }
                        confirmPage.questionText->SetText(questionString);
                        confirmPage.titleText->SetText(item.nameId);
                        confirmPage.action = ConfirmPurchase::ACTION_COSTUME;
                        PushPage(&confirmPage, 0, true);
                    } else {
                        Wear(costume);
                        wornChanged = true;
                        AppMain::TriggerCostumeNewBody();
                    }
                    break;
            }
        }
        if (bragButton == widget) {
            if (Resource::IsInternetAvailable() == true) {
                char title[0x100];
                snprintf(title, sizeof title, GetLoc(200, Resource::GetLocale()), GetLoc(items[bragItem].nameId, Resource::GetLocale()));
                Resource::FacebookShare(bragItem, title, GetLoc(items[bragItem].nameId, Resource::GetLocale()),
                                        kPictures[GetCostumeByUnlockOrder(bragItem)]);
            } else {
                Resource::ShowSystemNoInternet();
            }
            break;
        }
    }
    if (wornChanged)
        RefreshCostume();
    UpdateCostumeCost();
    stash.Refresh();
    CheckBragButton();
}

/** Fills in everything about the costumes that can change. toTop: start at the beginning of the list */
void ShopCostumes::InitLayout(bool toTop) {
    bool santaPurchasable = IsSantaPurchasable();
    u32 santaOwned = AppMain::g_playerState.purchases & PURCHASE_SANTA_COSTUME;
    u32 wornItem = 0;
    for (u32 i = 0; i < COSTUME_COUNT; i++) {
        CostumeItem& item = items[i];
        int costume = GetCostumeByUnlockOrder(i);
        item.saleBox->SetText(0x115);
        item.saleBox->SetSize(FVec2(item.saleBox->textSize.x + 20.0f, 40.0f));
        SetVisible(i, true);
        if (AppMain::g_playerState.costumeWorn[0] == costume && AppMain::g_playerState.costumeWorn[2] == costume) {
            item.worn = true;
            item.owned = true;
            wornItem = i;
            item.back->SetBorder((Hud::Image)11);
        } else {
            item.worn = false;
            item.owned = false;
            item.back->SetBorder((Hud::Image)10);
        }
        item.picture->SetImage((Hud::Image)(costume + 176));
    }

    bool santaHidden = !santaOwned && !santaPurchasable;
    for (u32 i = 0; i < COSTUME_COUNT; i++) {
        CostumeItem& item = items[i];
        int costume = GetCostumeByUnlockOrder(i);
        CostumeBoostInfo* info = GetCostumeInfo((Costume)costume);
        item.active = true;
        item.owned = false;
        for (int part = 0; part < 4; part++) {
            CostumeItem::Boost& boost = item.boosts[part];
            int kind = info->kinds[part];
            int amount = info->amounts[part];
            if (kind && amount) {
                if (kind == BOOST_MULTIPLIER) {
                    boost.textId = 0x11b;
                    sprintf(boost.text, "+%d ", amount);
                }
                boost.amount = amount;
                boost.kind = kind;
            } else {
                boost.amount = 0;
            }
        }
        ApplyBoostInfoLayout(i);

        const int* prices = AppMain::g_pGame->commerce.costumePrice[costume];
        costs[i] = prices[1] + prices[0] + prices[2];
        if (AppMain::g_playerState.costumeOwned[costume] & 1)
            costs[i] -= prices[0];
        if (AppMain::g_playerState.costumeOwned[costume] & 2)
            costs[i] -= prices[1];
        if (AppMain::g_playerState.costumeOwned[costume] & 4)
            costs[i] -= prices[2];
        if (costume == COSTUME_DEFAULT || costs[i] == 0) {
            item.costText->SetVisible(false);
            item.costBox->SetVisible(false);
            item.owned = !(costume == COSTUME_SANTA && santaHidden);
        }
        switch (costume) {
            case COSTUME_SANTA: {
                costs[i] = 0;
                bool shown = santaOwned || santaPurchasable;
                item.SetActive(shown);
                santaImage->SetVisible(santaPurchasable && !santaOwned);
                santaText->SetVisible(santaPurchasable && !santaOwned);
                if (shown != true)
                    continue;
                break;
            }
            case COSTUME_AVIATOR:
            case COSTUME_OWL:
            case COSTUME_WOLF:
                costs[i] = 0;
                break;
        }

        item.costImage->SetVisible(!item.owned);
        item.costText->SetVisible(!item.owned);
        item.costBox->SetVisible(!item.owned);
        item.saleBox->SetVisible(!item.owned);
        item.back->SetFlag(WIDGET_ADDITIVE, !item.owned);
        item.back->colour = (Colour(COLOUR_ITEM) & 0xffffff) | ((item.owned ? 0 : 0xff) << 24);
        item.soldImage->SetVisible(item.owned);
        item.wornImage->SetVisible(item.worn);
        item.wornText->SetVisible(item.worn);
        item.wornImage->SetScale(0);
        item.wornText->SetScale(0);
        if (item.owned)
            item.picture->SetPosition(item.picturePosition);
        else
            item.picture->SetPosition(item.picturePosition + FVec2(0.0f, -18.0f));
        FVec2 place(item.back->position.x + 184.0f + 92.0f, item.back->position.y);
        item.titleText->SetPosition(place + FVec2(-2.0f, 27.0f));
        item.boostText->SetPosition(place + FVec2(21.0f, 94.0f));
        item.boostText->SetVisible(!item.owned);
        item.ribbon->SetVisible(!item.owned);
        if (item.owned) {
            item.titleText->SetText(GetLoc(GetCostumeName((Costume)costume), Resource::GetLocale()));
            item.titleText->SetPosition(place + FVec2(-40.0f, 27.0f));
            item.titleText->SetFont(16);
            item.boostImage->SetImage((Hud::Image)0);
            item.boostImage->SetText(0x114);
            item.boostImage->SetRotation(item.titleText->rotation);
            item.boostImage->SetFont(13);
            item.boostImage->SetPosition(place + FVec2(-40.0f, 40.0f));
            item.boostImage->SetScale(0.9f);
        } else if (costume == COSTUME_SANTA) {
            item.boostImage->SetImage((Hud::Image)0x105);
            item.boostImage->SetText(-1);
            item.boostImage->SetRotation(0);
            item.boostImage->SetPosition(place + FVec2(-15.0f, 80.0f));
            item.titleText->SetText(0x29b);
            item.titleText->SetFont(16);
            item.titleText->SetPosition(item.boostImage->GetPosition() + FVec2(8.0f, 50.0f));
        } else {
            item.boostImage->SetImage((Hud::Image)203);
            item.boostImage->SetText(-1);
            item.boostImage->SetRotation(0);
            item.boostImage->SetPosition(place + FVec2(-25.0f, 90.0f));
            item.titleText->SetText(0x11b);
            item.titleText->SetFont(16);
        }
    }

    memset(unknown1a64, 0, sizeof unknown1a64);
    UpdateCostumeCost();
    if (toTop == true) {
        slider->SetPage(0, 0);
        slider->SetScroll(FVec2(slider->pageOffset.x + slider->pageSize.x * 0.0f, slider->pageOffset.y));
        slider->scrollSpeed = FVec2(0, 0);
    }
    slider->UpdateBounds();
    float y;
    if (wornItem == 0 || (santaPurchasable && !santaOwned) || (santaOwned && wornItem == 1)) {
        y = slider->scrollMax.y - 30.0f + 1.0f;
    } else {
        y = slider->scrollMin.y + 30.0f;
        float wanted = -(wornItem * 204.0f - 102.0f - 15.0f);
        if (y <= wanted)
            y = wanted;
    }
    slider->scroll.y = y;

    FVec2 position = slider->GetPosition();
    FVec2 size = slider->GetSize();
    upArrow->SetPosition(FVec2(position.x + size.x * 0.5f, position.y - 5.0f));
    downArrow->SetPosition(FVec2(position.x + size.x * 0.5f, size.y + (position.y - 5.0f) + 8.0f));
    position = slider->GetPosition();
    size = slider->GetSize();
    leftArrow->SetPosition(FVec2(position.x - 7.0f, size.y * 0.5f - 12.0f + position.y));
    rightArrow->SetPosition(FVec2(size.x + 14.0f + (position.x - 7.0f), size.y * 0.5f - 12.0f + position.y));
    wornAngle = 0;
}

inline ShopCostumes::ShopCostumes() {
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    memset(items, 0, sizeof items);
    stash.Init(this, 10.0f, 0.0f, 0);
    confirmPage.stash.SetTransition(0);
    purchasePage.stash.SetTransition(0);

    Widget* w = AddImage((Hud::Image)189, FVec2(200.0f, 300.0f), -1, TRANSITION_FROM_TOP);
    w->SetRotation(180.0f);
    w->SetAnchor(ANCHOR_RELATIVE_X);
    w->align = ALIGN_CENTRE_X | ALIGN_BOTTOM;
    upArrow = w;
    w = AddImage((Hud::Image)189, FVec2(200.0f, 400.0f), -1, TRANSITION_FROM_BOTTOM);
    w->SetAnchor(ANCHOR_RELATIVE_X);
    w->align = ALIGN_CENTRE_X;
    downArrow = w;
    w = AddImage((Hud::Image)189, FVec2(100.0f, 350.0f), -1, TRANSITION_FROM_LEFT);
    w->SetRotation(90.0f);
    w->SetAnchor(ANCHOR_RELATIVE_X);
    w->align = ALIGN_CENTRE;
    leftArrow = w;
    w = AddImage((Hud::Image)189, FVec2(100.0f, 350.0f), -1, TRANSITION_FROM_RIGHT);
    w->SetRotation(270.0f);
    w->SetAnchor(ANCHOR_RELATIVE_X);
    w->align = ALIGN_CENTRE;
    rightArrow = w;
    leftArrow->SetVisible(false);
    rightArrow->SetVisible(false);

    w = AddButton((Hud::Image)61, FVec2(width - 49.0f, 26.0f), -1, TRANSITION_FADE, (Hud::Image)0);
    w->SetImage((Hud::Image)62, 1);
    w->SetAnchor(ANCHOR_RIGHT);
    w->SetFlag(WIDGET_BACK_BUTTON);
    w->sound = 2;
    backButton = w;
    w = AddButton((Hud::Image)56, FVec2(60.0f, height - 60.0f), -1, TRANSITION_FADE, (Hud::Image)0);
    w->SetImage((Hud::Image)56, 1);
    w->sound = 1;
    w->SetVisible(false);
    w->SetScale(0.8f);
    bragButton = w;
    w = AddText(FVec2(120.0f, height - 120.0f), 1.0f, 206, TRANSITION_FADE);
    w->SetRotation(10.0f);
    w->SetFont(17);
    w->SetVisible(false);
    bragText = w;
    w = AddImage((Hud::Image)122, FVec2(135.0f, height - 70.0f), -1, TRANSITION_FADE);
    w->SetRotation(-30.0f);
    w->SetVisible(false);
    bragRibbon = w;

    float centreX = width - 232.0f;
    float left = centreX - 184.0f;
    float right = centreX + 184.0f;
    w = AddImage((Hud::Image)109, FVec2(centreX - 5.0f, height - 16.0f - 16.0f), -1, TRANSITION_FADE);
    w->SetAnchor(ANCHOR_RELATIVE_X);
    w->align = 0;
    pageImage = w;
    w->SetVisible(false);
    w = AddText(FVec2(left + 8.0f, 46.0f), 1.0f, 176, TRANSITION_FADE);
    w->SetFont(12);
    titleText = w;
    AddImage((Hud::Image)112, FVec2(centreX, 100.0f), -1, TRANSITION_FADE);
    AddImage((Hud::Image)113, FVec2(centreX, 105.0f), -1, TRANSITION_FADE);
    AddImage((Hud::Image)112, FVec2(centreX, height - 48.0f - 5.0f), -1, TRANSITION_FADE);

    w = AddSlider(FVec2(left, 106.0f), FVec2(right, height - 64.0f + 10.0f));
    w->transition = 0;
    w->SetAnchor(ANCHOR_STRETCH_X | ANCHOR_STRETCH_Y);
    w->SetFlag(WIDGET_SCROLL_X, false);
    w->SetFlag(WIDGET_SWIPER_X, false);
    w->SetFlag(WIDGET_SCROLL_Y);
    w->SetFlag(WIDGET_SWIPER_Y, false);
    w->pageThreshold = FVec2(0.12f, 0.12f);
    w->pageSpring = 0.35f;
    w->itemFarScale = 1.0f;
    w->pageCountX = 1;
    w->pageCountY = COSTUME_COUNT;
    w->pageSize = FVec2(468.0f, 200.0f);
    slider = w;

    for (u32 i = 0; i < COSTUME_COUNT; i++) {
        CostumeItem& item = items[i];
        int costume = GetCostumeByUnlockOrder(i);
        float y = i * 204.0f;
        float centreY = y + 99.0f;
        float costY = y + 198.0f - 35.0f;
        item.nameId = costume + 0x106;
        item.wornImage = AddImage((Hud::Image)17, FVec2(left - 5.0f, centreY + 13.0f), -1, TRANSITION_FADE);
        item.wornText = AddImage((Hud::Image)18, item.wornImage->GetPosition(), -1, TRANSITION_FADE);
        if (costume == COSTUME_AVIATOR) {
            w = AddImage((Hud::Image)74, FVec2(right, costY), -1, TRANSITION_FADE);
            w->SetScale(0.32f);
            item.costImage = w;
            item.nameId = 0x21d;
        } else if (costume == COSTUME_SANTA) {
            item.costImage = AddImage((Hud::Image)0, FVec2(right, costY), -1, TRANSITION_FADE);
            item.nameId = 0x265;
        } else if (costume == COSTUME_OWL) {
            item.costImage = AddImage((Hud::Image)76, FVec2(right, costY), -1, TRANSITION_FADE);
            item.nameId = 0x27b;
        } else if (costume == COSTUME_WOLF) {
            w = AddImage((Hud::Image)75, FVec2(right, costY), -1, TRANSITION_FADE);
            w->SetScale(0.32f);
            item.costImage = w;
            item.nameId = 0x2a0;
        } else {
            item.costImage = AddImage((Hud::Image)65, FVec2(right, costY), -1, TRANSITION_FADE);
        }
        item.unknown2c = 2;

        w = AddText(FVec2(right - 45.0f, costY), 1.0f, -1, TRANSITION_FADE);
        w->SetAnchor(ANCHOR_RELATIVE_X);
        w->SetFont(10);
        w->textPlacement = TEXT_CENTRE;
        w->textOffset.x = -6.0f;
        w->textColour = COLOUR_WHITE;
        w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
        w->align = ALIGN_RIGHT | ALIGN_CENTRE_Y;
        item.costText = w;
        w = AddBox(FVec2(centreX + 92.0f, costY), FVec2(100.0f, 30.0f), "", TRANSITION_FADE);
        w->SetBorder((Hud::Image)7);
        w->SetAnchor(ANCHOR_RELATIVE_X);
        w->align = ALIGN_RIGHT | ALIGN_CENTRE_Y;
        item.costBox = w;
        if (costume == COSTUME_OWL || costume == COSTUME_WOLF) {
            w->colour = TOKEN_COLOUR;
            item.costText->textColour = TOKEN_COLOUR;
        }
        w = AddText(FVec2(0.0f, 0.0f), 1.0f, -1, TRANSITION_FADE);
        w->SetFont(6);
        w->align = ALIGN_CENTRE;
        w->SetTextAlign(ALIGN_CENTRE_Y);
        w->textPlacement = TEXT_CENTRE;
        w->SetAnchor(ANCHOR_RELATIVE_X);
        item.boostText = w;

        if (costume == COSTUME_SANTA) {
            w = AddText(FVec2(centreX + 135.0f, y + 36.0f), 1.0f, 0x26a, TRANSITION_FADE);
            w->SetRotation(32.0f);
            w->align = ALIGN_CENTRE;
            w->SetTextAlign(ALIGN_CENTRE);
            w->textPlacement = TEXT_CENTRE;
            santaText = w;
            w = AddImage((Hud::Image)96, FVec2(right + 5.0f, y - 1.0f), -1, TRANSITION_FADE);
            w->align = ALIGN_RIGHT;
            w->SetFlag(WIDGET_ADDITIVE);
            santaImage = w;
            w = AddImage((Hud::Image)0x105, FVec2(0.0f, 0.0f), -1, TRANSITION_FADE);
            w->align = ALIGN_CENTRE;
            w->SetAnchor(ANCHOR_RELATIVE_X);
            w->SetScale(1.0f);
            item.boostImage = w;
            w = AddText(FVec2(0.0f, 0.0f), 1.0f, 0x29b, TRANSITION_FADE);
            w->SetFont(16);
            w->SetTextAlign(ALIGN_CENTRE);
            w->SetRotation(-10.0f);
            w->textColour = COLOUR_WHITE;
            item.titleText = w;
        } else {
            w = AddImage((Hud::Image)203, FVec2(0.0f, 0.0f), -1, TRANSITION_FADE);
            w->align = ALIGN_CENTRE;
            w->SetAnchor(ANCHOR_RELATIVE_X);
            w->SetScale(0.9f);
            item.boostImage = w;
            w = AddText(FVec2(0.0f, 0.0f), 1.0f, 0x11b, TRANSITION_FADE);
            w->SetFont(16);
            w->SetTextAlign(ALIGN_CENTRE);
            w->SetRotation(-10.0f);
            w->textColour = COLOUR_WHITE;
            item.titleText = w;
        }

        w = AddImage((Hud::Image)122, FVec2(centreX, centreY + 25.0f), -1, TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        item.ribbon = w;
        MoveToTop(item.titleText);
        item.picturePosition = FVec2(centreX - 111.0f, centreY);
        w = AddImage((Hud::Image)176, item.picturePosition, -1, TRANSITION_FADE);
        w->SetAnchor(ANCHOR_RELATIVE_X);
        item.picture = w;
        w->SetImage((Hud::Image)(costume + 176));
        w = AddBox(FVec2(centreX - 166.5f, item.costText->position.y + 5.0f), FVec2(150.0f, 40.0f), "", TRANSITION_FADE);
        w->SetBorder((Hud::Image)121);
        w->SetAnchor(ANCHOR_RELATIVE_X | ANCHOR_RELATIVE_WIDTH);
        w->SetTextAlign(ALIGN_CENTRE);
        w->SetText(0x115);
        w->align = ALIGN_CENTRE_Y;
        w->textPlacement = TEXT_CENTRE;
        item.saleBox = w;
        w = AddBox(FVec2(left, y), FVec2(368.0f, 198.0f), 0, TRANSITION_FADE);
        w->SetAnchor(ANCHOR_RELATIVE_X);
        w->SetBorder((Hud::Image)10);
        w->colour = Colour(COLOUR_ITEM);
        w->SetFlag(WIDGET_TOUCH_BOX);
        w->SetFlag(WIDGET_BUTTON);
        item.back = w;
        w = AddImage((Hud::Image)15, FVec2(centreX, centreY), -1, TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        w->SetVisible(false);
        item.soldImage = w;
        MoveToTop(item.ribbon);
        if (i == 0) {
            item.ribbon->SetImage((Hud::Image)0);
            item.boostText->SetImage((Hud::Image)0);
            items[0].boostImage->SetImage((Hud::Image)0);
            item.titleText->SetText(-1);
        }
    }

    for (u32 i = 0; i < COSTUME_COUNT; i++) {
        if (i != 0)
            slider->AddSliderItem(items[i].ribbon);
        slider->AddSliderItem(items[i].soldImage);
        slider->AddSliderItem(items[i].costText);
        slider->AddSliderItem(items[i].costBox);
        slider->AddSliderItem(items[i].costImage);
        slider->AddSliderItem(items[i].picture);
        slider->AddSliderItem(items[i].titleText);
        slider->AddSliderItem(items[i].saleBox);
        slider->AddSliderItem(items[i].back);
        slider->AddSliderItem(items[i].boostImage);
        slider->AddSliderItem(items[i].boostText);
    }
    slider->AddSliderItem(santaText);
    slider->AddSliderItem(santaImage);
    w = AddBox(FVec2(-1000.0f, -1000.0f), FVec2(items[0].back->size.x - 16.0f - 4.0f, items[0].back->size.y - 16.0f), 0, TRANSITION_FADE);
    w->SetAnchor(ANCHOR_RELATIVE_X);
    w->SetBorder((Hud::Image)8);
    w->align = ALIGN_CENTRE;
    w->SetVisible(false);
    pressedBox = w;
    slider->AddSliderItem(w);

    slider->pageOffset = FVec2((1 - slider->pageCountX) * slider->pageSize.x, 141.0f);
    slider->SetScroll(FVec2(slider->pageOffset.x + slider->pageSize.x * slider->pageCountX, 0));
    purchaseKind = BUY_NOTHING;
    arrowAngle = 0;
    retryPurchase = false;
    bubblesBought = false;
    storeStep = STORE_NONE;
    product = 0;
    strcpy(name, "shopcostumes");
    unknown1c99 = false;
}

}
