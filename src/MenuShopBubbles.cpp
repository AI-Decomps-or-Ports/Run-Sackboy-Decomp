#include "MenuShop.h"
#include "AppMainInline.h"

#include <math.h>

#include "PrintNumber.h"
#include "Resource.h"

namespace Menu {

template struct ShopItems<23, true, 5>;

EMIT static ShopBubbles* CreateShopBubbles() { return new ShopBubbles; }

/** Goes to a page of the shop. */
void ShopBubbles::InitLayout(int page) {
    slider->SetPage(page, 0);
    items[1].titleText->SetText(0x2bc);
    items[2].titleText->SetText(0x2bd);
    items[3].titleText->SetText(0x2be);
    items[4].titleText->SetText(0x2bf);
    items[5].titleText->SetText(0x2c0);
    items[6].titleText->SetText(0x2c1);
    if (page == PAGE_HEARTS) {
        items[7].titleText->SetText(0x2b6);
        items[8].titleText->SetText(0x2b7);
        items[9].titleText->SetText(0x2b8);
        items[10].titleText->SetText(0x2b9);
        items[11].titleText->SetText(0x2ba);
        items[12].titleText->SetText(0x2bb);
        bool sale = AppMain::g_pGame->commerce.promoHeartsMultiplier > 1.0f;
        u32 colour = sale ? Colour(COLOUR_OFFER) : Colour(COLOUR_ITEM);
        float offset = sale ? -30.0f : -10.0f;
        for (u32 i = 0; i < 6; i++) {
            items[i + ITEM_HEART_PACK].back->colour = colour;
            offers[i].EnableOfferLayout(sale, HEART_PACK_SIZES[i], GetPromoHearts(HEART_PACK_SIZES[i]));
            items[i + ITEM_HEART_PACK].titleText->SetY(items[i + ITEM_HEART_PACK].titleY + offset);
        }
    }
    float x = slider->pageOffset.x + page * slider->pageSize.x;
    slider->scrollSpeed = FVec2(0, 0);
    slider->SetScroll(FVec2(x, slider->scrollMax.y - 30.0f));
    RefreshConsumables();
    RefreshUpgrades();
    slider->UpdateBounds();
    UpdateScrollEnds();
}

void ShopBubbles::RefreshConsumables() {
    bool doubleBubble = (AppMain::g_playerState.progress & PROGRESS_DOUBLE_BUBBLE) != 0;
    yeahImage->SetVisible(doubleBubble);
    yeahText->SetVisible(doubleBubble);
    SetSold(ITEM_DOUBLE_BUBBLE, doubleBubble);
    items[ITEM_DOUBLE_BUBBLE].titleText->SetText(doubleBubble ? 0xb5 : 0xb4);
    SetSold(ITEM_STICKER_CHANCE, (AppMain::g_playerState.purchases & PURCHASE_MORE_GOODIES) != 0);
    SetSold(ITEM_AUTO_SHIELD, (AppMain::g_playerState.purchases & PURCHASE_AUTO_SHIELD) != 0);
    SetSold(ITEM_FREE_BOOSTS, (AppMain::g_playerState.purchases & PURCHASE_FREE_BOOSTS) != 0);
}

/** The texts of the two packs say how many special stickers are in them. */
void ShopBubbles::UpdateSackPowerPackText() {
    u32 count = AppMain::g_playerState.stateStats[11] - AppMain::g_playerState.stateStats[7] + 64;
    if (count > 4)
        count = 4;
    if (count == 0) {
        strcpy(bumperPackString, GetLoc(0x2c5, Resource::GetLocale()));
        strcpy(megaPackString, GetLoc(0x2c7, Resource::GetLocale()));
    } else if (count == 1) {
        strcpy(bumperPackString, GetLoc(0x2cb, Resource::GetLocale()));
        strcpy(megaPackString, GetLoc(0x2cd, Resource::GetLocale()));
    } else {
        AppMain::FormatKNumberString(count, packCountString);
        sprintf(bumperPackString, GetLoc(0x240, Resource::GetLocale()), packCountString);
        sprintf(megaPackString, GetLoc(0x2c6, Resource::GetLocale()), packCountString);
    }
    items[ITEM_BUMPER_PACK].titleText->SetText(bumperPackString);
    items[ITEM_MEGA_PACK].titleText->SetText(megaPackString);
}

void ShopBubbles::RefreshChests() {
    char number[20];
    for (u32 i = 0; i < 2; i++) {
        int count = AppMain::g_playerState.chests[i];
        chestCounts[i]->SetVisible(count != 0);
        if (count) {
            PrintNumber(count, number);
            snprintf(chestCountStrings[i], 20, "%s", number);
            chestCounts[i]->SetText(chestCountStrings[i]);
        }
    }
    InitChestStrings();
}

/** Shows or hides everything that costs real money, probably for when the store can't be reached. */
void ShopBubbles::SetAllPurchasableItemsVisible(bool visible) {
    for (u32 i = 0; i <= ITEM_HEART_PACK + 3; i++) {
        items[i].visible = visible;
        items[i].back->SetVisible(visible);
        items[i].titleText->SetVisible(items[i].visible);
        items[i].image->SetVisible(items[i].visible);
        items[i].costText->SetVisible(items[i].visible);
        items[i].saleBox->SetVisible(items[i].visible);
        items[i].ribbon->SetVisible(items[i].visible);
        if (items[i].visible && !items[i].hasCost)
            items[i].costText->SetVisible(false);
    }
    for (u32 i = 0; i < 6; i++) {
        packs.separators[i]->SetVisible(visible);
        packs.numbers[i]->SetVisible(visible);
        packs.units[i]->SetVisible(visible);
    }
}

/** Switches the buttons of all items on or off, except of those that are sold. */
void ShopBubbles::EnablePurchaseButtons(bool enable) {
    if (!(items[ITEM_DOUBLE_BUBBLE].soldImage->flags & WIDGET_VISIBLE))
        items[ITEM_DOUBLE_BUBBLE].back->SetEnabled(enable);
    for (u32 i = ITEM_BUBBLE_PACK; i < ITEM_UPGRADE; i++)
        items[i].back->SetEnabled(enable);
    for (u32 i = ITEM_BUMPER_PACK; i <= ITEM_AUTO_SHIELD; i++)
        if (!(items[i].soldImage->flags & WIDGET_VISIBLE))
            items[i].back->SetEnabled(enable);
}

/** Names the page that is shown. */
void ShopBubbles::RefreshTitleText() {
    int page = slider->pageX;
    chestInfoButton->SetVisible(false);
    switch (page) {
        case 0:
            titleText->SetText(0x23f);
            break;
        case 1:
            titleText->SetText(0x210);
            chestInfoButton->SetVisible(true);
            break;
        case 2:
            titleText->SetText(0xb9);
            break;
        case 3:
            titleText->SetText(0xeb);
            break;
        case 4:
            titleText->SetText(0xb3);
            break;
    }
}

void ShopBubbles::InitAllDynamicText() {
    PrintNumber(AppMain::g_pGame->commerce.upgradePrice[0], upgradePriceStrings[0]);
    PrintNumber(AppMain::g_pGame->commerce.upgradePrice[1], upgradePriceStrings[1]);
    PrintNumber(AppMain::g_pGame->commerce.upgradePrice[2], upgradePriceStrings[2]);
    PrintNumber(AppMain::g_pGame->commerce.upgradePrice[3], upgradePriceStrings[3]);
    PrintNumber(AppMain::g_pGame->commerce.upgradePrice[4], upgradePriceStrings[4]);
    RefreshUpgrades();
    ShopItems<23, true, 5>::InitAllDynamicText();
}

/** Opens a chest that the player has, or asks whether to buy one. */
void ShopBubbles::PressedLuckyChest(int chest) {
    if (AppMain::g_playerState.chests[chest]) {
        chestOpened = true;
        AppMain::GetPoppit()->SetVisible(false);
        chestPage.PrePushChest((Chest)chest);
        PushPage(&chestPage, 0, true);
        Layout();
        RefreshChests();
        return;
    }
    confirmPage.descriptionText->SetText(-1);
    confirmPageIndex = PAGE_CHESTS;
    confirmItem = chest + ITEM_CHEST;
    if (chest == 0)
        confirmPage.titleText->SetText(0x209);
    else if (chest == 1)
        confirmPage.titleText->SetText(0x20a);
    confirmPage.action = 3;
    char number[32];
    int bubbles = 0;
    if (AppMain::g_playerState.bubbles < (u32)AppMain::g_pGame->commerce.luckyChestPrice[chest]) {
        confirmPage.kind = 1;
        AppMain::GetCantAffordNeedBubblesString(
            AppMain::g_pGame->commerce.luckyChestPrice[chest] - AppMain::g_playerState.bubbles, product, bubbles);
        snprintf(confirmString, sizeof confirmString, "%s", g_menuColours.cantAffordText);
    } else {
        confirmPage.kind = 0;
        PrintNumber(AppMain::g_pGame->commerce.luckyChestPrice[chest], number);
        int locale = Resource::GetLocale();
        snprintf(confirmString, sizeof confirmString, GetLoc(chest == 0 ? 0x223 : 0x224, locale), number);
    }
    confirmPage.previewImage->SetImage(items[chest + ITEM_CHEST].image->images[0]);
    confirmPage.questionText->SetText(confirmString);
    confirmPage.SetCost(AppMain::g_pGame->commerce.luckyChestPrice[chest]);
    PushPage(&confirmPage, 0, true);
    confirmPage.costBox->SetVisible(true);
    confirmPage.costText->SetVisible(true);
    SaveScroll();
}

/** Shows the level, the price and what the next level brings for each of the upgrades. */
void ShopBubbles::RefreshUpgrades() {
    for (u32 i = 0; i < 3; i++) {
        u32 level = AppMain::g_playerState.upgradeLevel[UPGRADE_ORDER[i]];
        int pips;
        if (level < 5) {
            SetItemCostString(i + ITEM_UPGRADE, upgradePriceStrings[level], true);
            Widget* w = items[i + ITEM_UPGRADE].costText;
            w->align = ALIGN_RIGHT | ALIGN_BOTTOM;
            w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
            w->SetFont(10);
            w->SetImage((Hud::Image)0);
            upgradeTexts[i]->textColour = COLOUR_WHITE;
            if (i == 2)
                items[i + ITEM_UPGRADE].image->SetX(items[ITEM_UPGRADE + 1].image->GetPosition().x - 85.0f);
            pips = level;
        } else {
            if (!(AppMain::g_playerState.flags & FLAG_UPGRADE_COMPLETE)) {
                AppMain::g_playerState.flags |= FLAG_UPGRADE_COMPLETE;
                AppMain::g_playerState.dirty = true;
                AppMain::g_playerState.SaveState();
            }
            items[i + ITEM_UPGRADE].costText->SetVisible(true);
            items[i + ITEM_UPGRADE].costText->SetText(0x165);
            items[i + ITEM_UPGRADE].costText->SetFont(16);
            items[i + ITEM_UPGRADE].costText->SetPosition(items[i + ITEM_UPGRADE].back->GetPosition() + FVec2(0.0f, items[i + ITEM_UPGRADE].back->GetSize().y * 0.45f));
            Widget* w = items[i + ITEM_UPGRADE].costText;
            w->align = ALIGN_CENTRE_X | ALIGN_BOTTOM;
            w->SetTextAlign(ALIGN_CENTRE_X | ALIGN_BOTTOM);
            w->SetImage((Hud::Image)0);
            pips = 5;
        }
        bool available = level < 5;
        items[i + ITEM_UPGRADE].soldImage->SetVisible(!available);
        items[i + ITEM_UPGRADE].costBox->SetVisible(available);
        items[i + ITEM_UPGRADE].back->colour = (Colour(COLOUR_ITEM) & 0xffffff) | ((available ? 0xff : 0) << 24);
        items[i + ITEM_UPGRADE].back->SetEnabled(available);
        bubbleImages[i]->SetVisible(available);
        items[i + ITEM_UPGRADE].titleText->SetVisible(available);
        items[i + ITEM_UPGRADE].saleBox->SetVisible(available);
        upgradeImages[i]->SetImage((Hud::Image)(pips + 0xe8));
        upgradeImages[i]->SetScale(0.9f);
    }
    items[ITEM_UPGRADE].image->SetImage((Hud::Image)(AppMain::g_playerState.upgradeLevel[UPGRADE_MAGNET] + 0xe2));
    items[ITEM_UPGRADE + 1].image->SetImage((Hud::Image)(AppMain::g_playerState.upgradeLevel[UPGRADE_JETPACK] + 0xdc));
    items[ITEM_UPGRADE + 2].image->SetImage((Hud::Image)(AppMain::g_playerState.upgradeLevel[UPGRADE_GLIDER] + 0xd6));
}

/** Puts the frame around the item that is being pressed, and hides that item's small box meanwhile. */
void ShopBubbles::UpdatePressColoring() {
    Widget* touched = pressedWidget;
    pressedItem = -1;
    bool pressed = false;
    for (u32 i = 0; i < 23; i++) {
        items[i].saleBox->SetSize(FVec2(items[i].saleBox->textSize.x + 40.0f, 30.0f));
        if (touched == items[i].back) {
            items[i].saleBox->SetVisible(false);
            pressedBox->SetPosition(touched->GetPosition());
            pressedItem = i;
            pressed = true;
        } else {
            bool show = true;
            if (i >= ITEM_UPGRADE && i < ITEM_CHEST)
                show = AppMain::g_playerState.upgradeLevel[UPGRADE_ORDER[i - ITEM_UPGRADE]] < 5;
            if (i == ITEM_DOUBLE_BUBBLE)
                show = !(AppMain::g_playerState.progress & PROGRESS_DOUBLE_BUBBLE);
            else if (i == ITEM_STICKER_CHANCE)
                show = !(AppMain::g_playerState.purchases & PURCHASE_MORE_GOODIES);
            else if (i == ITEM_FREE_BOOSTS)
                show = !(AppMain::g_playerState.purchases & PURCHASE_FREE_BOOSTS);
            else if (i == ITEM_AUTO_SHIELD)
                show = !(AppMain::g_playerState.purchases & PURCHASE_AUTO_SHIELD);
            else if (i == ITEM_CHEST || i == ITEM_CHEST + 1)
                show = AppMain::g_playerState.chests[i - ITEM_CHEST] == 0;
            else if (i == ITEM_BUMPER_PACK)
                show = (items[ITEM_BUMPER_PACK].titleText->flags & WIDGET_VISIBLE) != 0;
            else if (i == ITEM_MEGA_PACK)
                show = (items[ITEM_MEGA_PACK].titleText->flags & WIDGET_VISIBLE) != 0;
            items[i].saleBox->SetVisible(show);
        }
    }
    pressedBox->SetVisible(pressed);
}

/** Lets the "yeah!" over the double bubble rock, and shrinks it when it comes to the edge of the list. */
void ShopBubbles::UpdateYeah(float deltaTime) {
    if (!(yeahImage->flags & WIDGET_VISIBLE))
        return;
    Widget* back = items[ITEM_DOUBLE_BUBBLE].back;
    float left = slider->position.x;
    float top = slider->position.y;
    float width = slider->size.x;
    float height = slider->size.y;
    yeahImage->SetPosition(back->GetPosition() + FVec2(back->size.x * -0.5f + slider->scroll.x - slider->scrollSpeed.x,
                                                       slider->scroll.y - 50.0f - slider->scrollSpeed.y));
    yeahText->SetPosition(yeahImage->GetPosition());

    const float FADE = 30.0f;
    FVec2 position = yeahImage->GetPosition();
    float bottom = top + height;
    float bottomEdge = bottom - FADE;
    float shownY = 0;
    if (!(top > position.y)) {
        if (top + FADE < position.y && bottomEdge > position.y)
            shownY = 1.0f;
        else
            shownY = (position.y - top) / FADE;
    }
    if (bottom < position.y)
        shownY = 0;
    else if (bottomEdge < position.y)
        shownY = (position.y - bottomEdge) / -FADE + 1.0f;
    float leftEdge = left - FADE;
    float right = left + width;
    float shownX = 0;
    if (!(leftEdge > position.x))
        shownX = (position.x - leftEdge) / FADE;
    if (right < position.x)
        shownX = 0;
    else if (right + FADE < position.x)
        /* ORIGINAL BEHAVIOR: y instead of x; it can't come here anyway. */
        shownX = (position.y - right) / -FADE + 1.0f;

    float swing = sinf(yeahAngle);
    float scale = shownX < shownY ? shownX : shownY;
    if (scale >= 1.0f) {
        scale = yeahImage->scale + 0.05f;
        if (scale >= 1.0f) {
            scale = Abs(swing) * 0.075f + 1.0f;
            yeahAngle += deltaTime * 3.0f;
            if (yeahAngle > 6.2831807f)
                yeahAngle -= 6.2831807f;
        } else {
            yeahAngle = 0;
        }
    } else if (scale < 0) {
        scale = 0;
    }
    yeahImage->SetRotation(swing * 10.0f);
    yeahText->SetRotation(swing * 10.0f);
    yeahImage->SetScale(scale);
    yeahText->SetScale(scale);
    u32 alpha = (u32)(scale * 255.0f) << 24;
    if (scale > 0.05f)
        alpha = 0xff000000;
    yeahImage->colour = alpha | 0xb61ce9;
    yeahText->colour = alpha | 0xffffff;
}

/** Asks whether to buy a pack or a power-up for real money, or says why the store can't be reached. */
void ShopBubbles::PressedSuperPowers(u32 item) {
    int titleId = 0;
    int questionId = 0;
    int image = 0x103;
    switch (item) {
        case ITEM_BUMPER_PACK:
            product = AppMain::kProductBumperpack;
            image = 0xff;
            titleId = 0x245;
            questionId = 0x246;
            break;
        case ITEM_MEGA_PACK:
            product = AppMain::kProductMegaPack;
            image = 0x104;
            titleId = 0x293;
            questionId = 0x2d2;
            break;
        case ITEM_FREE_BOOSTS:
            product = AppMain::kProductFreeBost;
            image = 0x102;
            titleId = 0x24b;
            questionId = 0x24c;
            break;
        case ITEM_AUTO_SHIELD:
            product = AppMain::kProductAutoShield;
            image = 0x101;
            titleId = 0x249;
            questionId = 0x24a;
            break;
        case ITEM_STICKER_CHANCE:
            product = AppMain::kProductStickerChance;
            image = 0x100;
            titleId = 0x247;
            questionId = 0x248;
            break;
    }
    int index = Resource::IapFindProduct(product);
    if (index == -1) {
        ShowStoreError();
        return;
    }
    purchasePage.spinnerImage->SetImage((Hud::Image)image);
    confirmPageIndex = PAGE_POWERS;
    purchasePage.bubbles = -1;
    purchasePage.oldHearts = 0;
    purchasePage.hearts = 0;
    purchasePage.specialImage = 0;
    purchasePage.special = -1;
    confirmPage.descriptionText->SetText(-1);
    confirmItem = 0;
    confirmPage.action = 5;
    confirmPage.kind = 0;
    char price[16];
    snprintf(price, sizeof price, "%s", Resource::IapGetProductPriceString(index));
    snprintf(confirmString, sizeof confirmString, "%s", GetLoc(68, Resource::GetLocale()));
    snprintf(questionString, sizeof questionString, GetLoc(questionId, Resource::GetLocale()), price);
    confirmPage.questionText->SetText(questionString);
    confirmPage.titleText->SetText(titleId);
    confirmPage.previewImage->SetImage((Hud::Image)image);
    confirmPage.SetCostString(price);
    PushPage(&confirmPage, 0, true);
    SaveScroll();
}

/** What the page that asks and the page that buys have decided is carried out here, when the shop comes back. */
void ShopBubbles::OnBeginEnter() {
    if (chestOpened) {
        AppMain::g_playerState.SaveState();
        chestOpened = false;
    }
    lastPage = -1;
    ShopItems<23, true, 5>::OnBeginEnter();
    RefreshUpgrades();
    int purchased = 0;
    if (purchasePage.cancelled || purchasePage.finished) {
        purchasePage.finished = false;
        purchasePage.cancelled = false;
    } else if (confirmItem >= 0 && confirmPage.confirmed && !confirmPage.refused) {
        if (confirmPage.kind == 0 ||
            (purchasePage.succeeded && (confirmPageIndex == PAGE_CHESTS || confirmPageIndex == PAGE_UPGRADES))) {
            switch (confirmPageIndex) {
                case PAGE_POWERS:
                case PAGE_HEARTS:
                case PAGE_BUBBLES:
                    if (Resource::IapRequestPurchase(Resource::IapFindProduct(product)) == true) {
                        int separator = GetSeparatorImage();
                        int first = -1;
                        int second = -1;
                        int image = 0;
                        int image2 = 0;
                        if (confirmPageIndex == PAGE_BUBBLES) {
                            int pack = -1;
                            if (AppMain::kProductBubblePack1String == product)
                                pack = 0;
                            else if (AppMain::kProductBubblePack2String == product)
                                pack = 1;
                            else if (AppMain::kProductBubblePack3String == product)
                                pack = 2;
                            else if (AppMain::kProductBubblePack4String == product)
                                pack = 3;
                            else if (AppMain::kProductBubblePack5String == product)
                                pack = 4;
                            else if (AppMain::kProductBubblePack6String == product)
                                pack = 5;
                            if (pack >= 0) {
                                first = pack + 189;
                                second = 196;
                                image = pack + 90;
                                image2 = separator;
                            }
                        } else if (AppMain::kProductHeartPack1String == product) {
                            first = 0x2b6;
                        } else if (AppMain::kProductHeartPack2String == product) {
                            first = 0x2b7;
                        } else if (AppMain::kProductHeartPack3String == product) {
                            first = 0x2b8;
                        } else if (AppMain::kProductHeartPack4String == product) {
                            first = 0x2b9;
                        } else if (AppMain::kProductHeartPack5String == product) {
                            first = 0x2ba;
                        } else if (AppMain::kProductHeartPack6String == product) {
                            first = 0x2bb;
                        }
                        purchasePage.SetBubbleHeartsStrImg(first, second, (Hud::Image)image, (Hud::Image)image2);
                        if (first == -1 && confirmPageIndex == PAGE_BUBBLES)
                            purchasePage.spinnerImage->SetImage((Hud::Image)169);
                        purchasePage.productId = product;
                        PushPage(&purchasePage, 0, true);
                    } else {
                        ShowStoreError();
                    }
                    break;
                case PAGE_CHESTS: {
                    int chest = confirmItem - ITEM_CHEST;
                    AppMain::SpendBubbles(AppMain::g_pGame->commerce.luckyChestPrice[chest]);
                    AppMain::g_playerState.chests[chest]++;
                    AppMain::g_playerState.dirty = true;
                    AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)3, "Shoppit");
                    AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)5, GameConfig::GetAnalyticsReportCode());
                    char label[64];
                    sprintf(label, "%u", chest);
                    AppMain::g_analytics.SendEvent((AnalyticsTracker)1, "Shoppit", "Chests", label, 1);
                    chestInfoButton->SetVisible(true);
                    RefreshChests();
                    chestOpened = true;
                    AppMain::GetPoppit()->SetVisible(false);
                    chestPage.PrePushChest((Chest)chest);
                    PushPage(&chestPage, 0, true);
                    break;
                }
                case PAGE_UPGRADES: {
                    purchasePage.succeeded = false;
                    confirmPage.TriggerUpgradePurchase();
                    int which = UPGRADE_ORDER[confirmItem - ITEM_UPGRADE];
                    AppMain::SpendBubbles(AppMain::g_pGame->commerce.upgradePrice[AppMain::g_playerState.upgradeLevel[which]]);
                    if (AppMain::g_playerState.upgradeLevel[which] < 5) {
                        AppMain::g_playerState.upgradeLevel[which]++;
                        AppMain::g_playerState.unknown38 = which;
                        AppMain::g_playerState.dirty = true;
                    }
                    RefreshUpgrades();
                    break;
                }
            }
            AppMain::g_playerState.SaveState();
        } else if (confirmPage.kind == 1) {
            /* Too few bubbles: the player agreed to buy the smallest pack that is enough. */
            int missing = 0;
            if (confirmPageIndex == PAGE_UPGRADES) {
                int level = AppMain::g_playerState.upgradeLevel[UPGRADE_ORDER[confirmItem - ITEM_UPGRADE]];
                missing = AppMain::g_playerState.bubbles - AppMain::g_pGame->commerce.upgradePrice[level];
            } else if (confirmPageIndex == PAGE_CHESTS) {
                chestInfoButton->SetVisible(true);
                missing = AppMain::g_playerState.bubbles - AppMain::g_pGame->commerce.luckyChestPrice[confirmItem - ITEM_CHEST];
            }
            int pack;
            const char* packProduct = AppMain::GetBubbleProduct(-missing, pack);
            purchased = 1;
            if (pack >= 0) {
                if (Resource::IapRequestPurchase(Resource::IapFindProduct(packProduct)) == true) {
                    AppMain::g_playerState.stats[94] = 0;
                    purchasePage.bubbles = BUBBLE_PACK_SIZES[pack];
                    purchasePage.oldHearts = 0;
                    purchasePage.hearts = 0;
                    purchasePage.spinnerImage->SetImage((Hud::Image)(pack + 163));
                    purchasePage.specialImage = confirmPageIndex == -1 ? 0xffff : confirmPageIndex;
                    purchasePage.special = -1;
                    purchasePage.SetBubbleHeartsStrImg(pack + 189, 196, (Hud::Image)(pack + 90), (Hud::Image)GetPurchaseSeparatorImage());
                    purchasePage.productId = packProduct;
                    PushPage(&purchasePage, 0, true);
                    return;
                }
                ShowStoreError();
            }
        }
    }

    stash.OnBeginEnter();
    if (confirmPageIndex != -1 && !purchased)
        InitLayout(confirmPageIndex);
    else
        slider->scroll.y = slider->scrollMax.y - 30.0f;
    SetAllPurchasableItemsVisible(true);
    if (slider->pageX == PAGE_UPGRADES && confirmItem == -1 && !(AppMain::g_playerState.progress & PROGRESS_UPGRADES_SEEN)) {
        AppMain::g_playerState.progress |= PROGRESS_UPGRADES_SEEN;
        AppMain::g_playerState.SaveState();
        ShowUpgradeHint();
    }
    confirmPageIndex = -1;
    confirmItem = -1;
    RefreshTitleText();
    RefreshConsumables();
    UpdateYeah(0);
    UpdateSackPowerPackText();
    if (keepScroll) {
        keepScroll = false;
        slider->SetScroll(savedScroll);
    }
    UpdatePressColoring();
    RefreshChests();
}

void ShopBubbles::OnRelease(Widget* widget) {
    purchasePage.cancelled = false;
    purchasePage.succeeded = false;
    purchasePage.finished = false;
    UpdatePressColoring();
    if (chestInfoButton == widget)
        PushPage(&chestInfoPage, 1, true);

    int handled = 0;
    if (products[ITEM_DOUBLE_BUBBLE] != -1) {
        int bubbles = 0;
        int image = 163;
        if (items[1].back == widget) {
            handled = 1;
            bubbles = 10000;
            product = AppMain::kProductBubblePack1String;
        }
        if (items[2].back == widget) {
            handled = 1;
            bubbles = 30000;
            image = 164;
            product = AppMain::kProductBubblePack2String;
        }
        if (items[3].back == widget) {
            handled = 1;
            bubbles = 50000;
            image = 165;
            product = AppMain::kProductBubblePack3String;
        }
        if (items[4].back == widget) {
            handled = 1;
            bubbles = 100000;
            image = 166;
            product = AppMain::kProductBubblePack4String;
        }
        if (items[5].back == widget) {
            handled = 1;
            bubbles = 250000;
            image = 167;
            product = AppMain::kProductBubblePack5String;
        }
        if (items[6].back == widget) {
            handled = 1;
            bubbles = 500000;
            image = 168;
            product = AppMain::kProductBubblePack6String;
        }
        if (items[ITEM_DOUBLE_BUBBLE].back == widget) {
            handled = 1;
            bubbles = -1;
            image = 169;
            product = AppMain::kProductDoubleBubbleString;
        }
        if (handled) {
            int index = Resource::IapFindProduct(product);
            if (index != -1) {
                confirmPageIndex = PAGE_BUBBLES;
                AppMain::g_playerState.stats[94] = 0;
                if (bubbles) {
                    purchasePage.bubbles = bubbles;
                    purchasePage.oldHearts = 0;
                    purchasePage.hearts = 0;
                }
                purchasePage.spinnerImage->SetImage((Hud::Image)image);
                purchasePage.specialImage = confirmPageIndex == -1 ? 0xffff : confirmPageIndex;
                purchasePage.special = -1;
                confirmPage.descriptionText->SetText(-1);
                confirmItem = 0;
                confirmPage.action = 5;
                confirmPage.kind = 0;
                char number[20];
                char price[16];
                PrintNumber(bubbles, number);
                snprintf(price, sizeof price, "%s", Resource::IapGetProductPriceString(index));
                if (bubbles == -1) {
                    snprintf(confirmString, sizeof confirmString, "%s", GetLoc(68, Resource::GetLocale()));
                    snprintf(questionString, sizeof questionString, GetLoc(124, Resource::GetLocale()), price);
                } else {
                    int pack = 0;
                    for (u32 i = 0; i < 6; i++) {
                        if (bubbles == BUBBLE_PACK_SIZES[i]) {
                            pack = i;
                            break;
                        }
                    }
                    snprintf(confirmString, sizeof confirmString, "%s %s %s", GetLoc(pack + 189, Resource::GetLocale()), number,
                             GetLoc(196, Resource::GetLocale()));
                    /* The Turkish text has the price first. */
                    if (Resource::GetLocale() == FindLocale("tr", true, false))
                        snprintf(questionString, sizeof questionString, GetLoc(123, Resource::GetLocale()), price, number);
                    else
                        snprintf(questionString, sizeof questionString, GetLoc(123, Resource::GetLocale()), number, price);
                }
                confirmPage.questionText->SetText(questionString);
                confirmPage.titleText->SetText(confirmString);
                confirmPage.previewImage->SetImage((Hud::Image)image);
                confirmPage.SetCostString(price);
                PushPage(&confirmPage, 0, true);
            } else {
                ShowStoreError();
            }
        }
        if (!handled) {
            int pack = 0;
            u32 hearts = 0;
            u32 oldHearts = 0;
            if (items[7].back == widget) {
                handled = 1;
                pack = 0;
                image = 170;
                oldHearts = 10;
                product = AppMain::kProductHeartPack1String;
                hearts = GetPromoHearts(10);
            }
            if (items[8].back == widget) {
                handled = 1;
                pack = 1;
                image = 171;
                oldHearts = 30;
                product = AppMain::kProductHeartPack2String;
                hearts = GetPromoHearts(30);
            }
            if (items[9].back == widget) {
                handled = 1;
                pack = 2;
                image = 172;
                oldHearts = 50;
                product = AppMain::kProductHeartPack3String;
                hearts = GetPromoHearts(50);
            }
            if (items[10].back == widget) {
                handled = 1;
                pack = 3;
                image = 173;
                oldHearts = 100;
                product = AppMain::kProductHeartPack4String;
                hearts = GetPromoHearts(100);
            }
            if (items[11].back == widget) {
                handled = 1;
                pack = 4;
                image = 174;
                oldHearts = 250;
                product = AppMain::kProductHeartPack5String;
                hearts = GetPromoHearts(250);
            }
            if (items[12].back == widget) {
                handled = 1;
                pack = 5;
                image = 175;
                oldHearts = 500;
                product = AppMain::kProductHeartPack6String;
                hearts = GetPromoHearts(500);
            }
            if (handled) {
                int index = Resource::IapFindProduct(product);
                if (index != -1) {
                    confirmPageIndex = PAGE_HEARTS;
                    char price[16];
                    snprintf(price, sizeof price, "%s", Resource::IapGetProductPriceString(index));
                    confirmPage.descriptionText->SetText(-1);
                    confirmItem = 0;
                    confirmPage.action = ConfirmPurchase::ACTION_HEARTS;
                    confirmPage.kind = 0;
                    char number[20];
                    PrintNumber(hearts, number);
                    if (hearts) {
                        purchasePage.bubbles = 0;
                        purchasePage.oldHearts = oldHearts;
                        purchasePage.hearts = hearts;
                    }
                    snprintf(confirmString, sizeof confirmString, "%s %s %s", GetLoc(pack + 189, Resource::GetLocale()), number,
                             GetLoc(195, Resource::GetLocale()));
                    if (Resource::GetLocale() == FindLocale("tr", true, false))
                        snprintf(questionString, sizeof questionString, GetLoc(122, Resource::GetLocale()), price, number);
                    else
                        snprintf(questionString, sizeof questionString, GetLoc(122, Resource::GetLocale()), number, price);
                    confirmPage.questionText->SetText(questionString);
                    confirmPage.titleText->SetText(confirmString);
                    purchasePage.specialImage = 0xffff;
                    purchasePage.special = -1;
                    purchasePage.spinnerImage->SetImage((Hud::Image)image);
                    confirmPage.previewImage->SetImage((Hud::Image)image);
                    confirmPage.SetCostString(price);
                    confirmPage.oldHearts = oldHearts;
                    confirmPage.newHearts = hearts;
                    PushPage(&confirmPage, 0, true);
                } else {
                    ShowStoreError();
                }
            }
        }
    } else {
        for (u32 i = 0; i < ITEM_UPGRADE; i++) {
            if (items[i].back == widget) {
                ShowStoreError();
                return;
            }
        }
    }
    if (!handled) {
        for (u32 i = 0; i < 3; i++) {
            if (items[i + ITEM_UPGRADE].back != widget)
                continue;
            upgrade = UPGRADE_ORDER[i];
            if (AppMain::g_pFrontEnd)
                AppMain::g_pFrontEnd->TriggerUpgradeOn(UPGRADE_ORDER[i], true);
            u32 level = AppMain::g_playerState.upgradeLevel[upgrade];
            if (level >= 5)
                return;
            confirmPage.descriptionText->SetText(-1);
            confirmPageIndex = PAGE_UPGRADES;
            confirmItem = i + ITEM_UPGRADE;
            confirmPage.titleText->SetText(i + 0x160);
            confirmPage.action = ConfirmPurchase::ACTION_UPGRADE;
            confirmPage.upgrade = UPGRADE_ORDER[i];
            if (AppMain::g_playerState.bubbles < (u32)AppMain::g_pGame->commerce.upgradePrice[level]) {
                confirmPage.kind = 1;
                int packBubbles = 0;
                AppMain::GetCantAffordNeedBubblesString(
                    AppMain::g_pGame->commerce.upgradePrice[level] - AppMain::g_playerState.bubbles, product, packBubbles);
                snprintf(confirmString, sizeof confirmString, "%s", g_menuColours.cantAffordText);
            } else {
                confirmPage.kind = 0;
                snprintf(confirmString, sizeof confirmString, GetLoc(141, Resource::GetLocale()), level + 2);
            }
            confirmPage.previewImage->SetImage((Hud::Image)(items[i + ITEM_UPGRADE].image->images[0] + 1));
            confirmPage.questionText->SetText(confirmString);
            confirmPage.SetCost(AppMain::g_pGame->commerce.upgradePrice[level]);
            PushPage(&confirmPage, 0, true);
            SaveScroll();
            return;
        }
        for (u32 i = 0; i < 2; i++) {
            if (items[i + ITEM_CHEST].back == widget) {
                PressedLuckyChest(i);
                return;
            }
        }
        for (u32 i = 0; i < 5; i++) {
            if (items[i + ITEM_BUMPER_PACK].back == widget) {
                PressedSuperPowers(i + ITEM_BUMPER_PACK);
                return;
            }
        }
    }

    if (advertButton == widget)
        Resource::AdvertShowAdvert(0);
    if (backButton != widget) {
        stash.Refresh();
        return;
    }
    advertImage->SetVisible(false);
    advertButton->SetVisible(false);
    advertText->SetVisible(false);
    if (confirmPageIndex != -1) {
        InitLayout(confirmPageIndex);
        return;
    }
    PopPage(0, true);
    if (AppMain::g_pFrontEnd)
        AppMain::g_pFrontEnd->TriggerUpgradeOff();
}

/* Inline as in the original, where the whole page is; it matters for the static variables. */
__attribute__((used)) inline int ShopBubbles::OnUpdate(float deltaTime) {
    int page = slider->pageX;
    int last = lastPage;
    switch (page) {
        case PAGE_POWERS:
        case PAGE_HEARTS:
        case PAGE_BUBBLES:
            if (!(Resource::IsInternetAvailable() == true && Resource::IapAvailable() == true && Resource::IapProductDataAvailable()))
                OnRelease(backButton);
            break;
    }
    if (page != last) {
        if (page == PAGE_UPGRADES) {
            if (AppMain::g_pFrontEnd)
                AppMain::g_pFrontEnd->TriggerUpgradeOn((Upgradable)upgrade, false);
        } else {
            if (AppMain::g_pFrontEnd)
                AppMain::g_pFrontEnd->TriggerUpgradeOff();
        }
    }
    lastPage = page;
    if (page == PAGE_UPGRADES && confirmItem == -1 && !(AppMain::g_playerState.progress & PROGRESS_UPGRADES_SEEN)) {
        AppMain::g_playerState.progress |= PROGRESS_UPGRADES_SEEN;
        AppMain::g_playerState.SaveState();
        ShowUpgradeHint();
        return 0;
    }

    if (page != PAGE_CHESTS) {
        if (page == PAGE_BUBBLES)
            AppMain::g_playerState.stats[94] = 0;
        advertImage->SetVisible(false);
        advertButton->SetVisible(false);
        advertText->SetVisible(false);
    } else {
        advertCheckTime += deltaTime;
        if (advertCheckTime > 1.0f) {
            advertCheckTime = 0;
            advertImage->SetVisible(Resource::AdvertIsReady(0));
        }
        if (advertImage->flags & WIDGET_VISIBLE) {
            advertButton->SetVisible(true);
            advertText->SetVisible(true);
            advertImage->SetPosition(FVec2(57.0f, stash.heartImage->position.y + stash.heartImage->size.y + 50.0f));
            advertButton->SetPosition(FVec2(10.0f, stash.heartImage->position.y + stash.heartImage->size.y + 10.0f));
            advertImage->colour = stash.bubbleBox->colour;
            advertText->SetPosition(FVec2(30.0f, stash.heartImage->position.y + stash.heartImage->size.y + 80.0f));
            if (pressedWidget == advertButton)
                advertButton->colour = Colour(COLOUR_PINK) & stash.bubbleBox->colour;
            else
                advertButton->colour = Colour(COLOUR_BLUE) & stash.bubbleBox->colour;
            float scale;
            if (advertTime >= 2.0f) {
                advertTime += 10.0f;
                scale = Abs(sinf((advertTime - 2.0f) * 0.01745328f)) * 0.2f + 1.0f;
                if (advertTime > 362.0f)
                    advertTime = 0;
            } else {
                scale = advertText->textScale;
            }
            advertText->SetTextScale(scale);
            advertTime += deltaTime;
        } else {
            advertImage->SetVisible(false);
            advertButton->SetVisible(false);
            advertText->SetVisible(false);
        }
        if (Resource::AdvertGetReward(0) == true) {
            AppMain::g_playerState.chests[0]++;
            AppMain::g_playerState.dirty = true;
            AppMain::g_playerState.SaveState();
            RefreshChests();
        }
    }
    AppMain::SetCustomScreenActive(false);

    if (products[ITEM_DOUBLE_BUBBLE] == -1) {
        if (Resource::IapProductDataAvailable() == true) {
            if (Resource::IapGetProductCount() >= 1) {
                products[1] = Resource::IapFindProduct(AppMain::kProductBubblePack1String);
                products[2] = Resource::IapFindProduct(AppMain::kProductBubblePack2String);
                products[3] = Resource::IapFindProduct(AppMain::kProductBubblePack3String);
                products[4] = Resource::IapFindProduct(AppMain::kProductBubblePack4String);
                products[5] = Resource::IapFindProduct(AppMain::kProductBubblePack5String);
                products[6] = Resource::IapFindProduct(AppMain::kProductBubblePack6String);
                products[ITEM_DOUBLE_BUBBLE] = Resource::IapFindProduct(AppMain::kProductDoubleBubbleString);
                products[7] = Resource::IapFindProduct(AppMain::kProductHeartPack1String);
                products[8] = Resource::IapFindProduct(AppMain::kProductHeartPack2String);
                products[9] = Resource::IapFindProduct(AppMain::kProductHeartPack3String);
                products[10] = Resource::IapFindProduct(AppMain::kProductHeartPack4String);
                products[11] = Resource::IapFindProduct(AppMain::kProductHeartPack5String);
                products[12] = Resource::IapFindProduct(AppMain::kProductHeartPack6String);
                products[ITEM_BUMPER_PACK] = Resource::IapFindProduct(AppMain::kProductBumperpack);
                products[ITEM_STICKER_CHANCE] = Resource::IapFindProduct(AppMain::kProductStickerChance);
                products[ITEM_AUTO_SHIELD] = Resource::IapFindProduct(AppMain::kProductAutoShield);
                products[ITEM_FREE_BOOSTS] = Resource::IapFindProduct(AppMain::kProductFreeBost);
                products[ITEM_MEGA_PACK] = Resource::IapFindProduct(AppMain::kProductMegaPack);
                for (u32 i = 0; i < 23; i++) {
                    if (products[i] < 0)
                        continue;
                    char price[16];
                    snprintf(price, sizeof price, "%s", Resource::IapGetProductPriceString(products[i]));
                    if (items[i].image->flags & WIDGET_VISIBLE) {
                        items[i].hasCost = true;
                        items[i].costText->SetVisible(true);
                    }
                    SetItemCostString(i, price, false);
                }
                SetAllPurchasableItemsVisible(true);
                RefreshConsumables();
                RefreshUpgrades();
                pricesKnown = true;
                EnablePurchaseButtons(true);
            }
        } else {
            if (!pricesKnown) {
                /* Moving dots instead of the prices. */
                static float counter = 0;
                static u32 count = 0;
                counter += deltaTime;
                if (counter > 1.0f) {
                    counter = 0;
                    count = (count + 1) % 5;
                    if (count == 0)
                        count = 1;
                }
                char dots[16] = {0};
                for (u32 i = 0; i < count; i++)
                    strcat(dots, ". ");
                for (u32 i = count; i < 4; i++)
                    strcat(dots, "  ");
                for (u32 i = 0; i < ITEM_UPGRADE; i++)
                    ShowDots(i, dots);
                for (u32 i = ITEM_BUMPER_PACK; i < 23; i++)
                    ShowDots(i, dots);
            }
            RefreshConsumables();
            EnablePurchaseButtons(pricesKnown);
        }
    }

    RefreshTitleText();
    UpdateScrollEnds();
    int shownPage = 0;
    if (slider->pageX >= 0)
        shownPage = slider->pageX > 4 ? 4 : slider->pageX;
    float top = slider->scrollMax.y - 30.0f;
    float bottom = scrollEnds[4 - shownPage] + 30.0f;
    FVec2 scroll = slider->GetScroll();
    if (scrolling) {
        g_feCameraOffset += AppMain::TouchGetDragDelta(true).x * 0.002f;
    } else {
        if (scroll.y > top + 1.0f) {
            scroll.y -= (scroll.y - top) * 0.2f + 1.0f;
            slider->SetScroll(scroll);
        }
        if (scroll.y < bottom - 1.0f) {
            scroll.y += (bottom - scroll.y) * 0.2f + 1.0f;
            slider->SetScroll(scroll);
        }
    }

    bool moreAbove = top > scroll.y + 1.0f;
    bool moreBelow = bottom < scroll.y - 1.0f;
    for (u32 i = 0; i < 4; i++) {
        bool show = false;
        if (i == 0)
            show = (!scrolling || canScrollY) && moreAbove;
        else if (i == 1)
            show = (!scrolling || canScrollY) && moreBelow;
        /* The arrows to the left and right never come up. */
        if (i == 2 || i == 3)
            show = false;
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

    UpdatePressColoring();
    int mark = GetCachedLocalesFormatDecMark();
    for (u32 i = 0; i < 6; i++) {
        if (mark == MARK_SPACE)
            packs.separators[i]->SetImage((Hud::Image)0x57);
        else if (mark == MARK_SPACE_FROM_10000)
            packs.separators[i]->SetImage((Hud::Image)0x57);
        else if (mark == MARK_COMMA)
            packs.separators[i]->SetImage((Hud::Image)0x59);
        else if (mark == MARK_COMMA_FROM_10000)
            packs.separators[i]->SetImage((Hud::Image)0x59);
        else
            packs.separators[i]->SetImage((Hud::Image)0x58);
    }
    UpdateYeah(deltaTime);
    return ShopItems<23, true, 5>::OnUpdate(deltaTime);
}

}
