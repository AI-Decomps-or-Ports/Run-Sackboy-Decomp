#include "MenuShop.h"

#include <math.h>

#include "PrintNumber.h"
#include "Resource.h"

namespace Menu {

template struct ShopItems<23, true, 5>;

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
    for (int i = 0; i < 2; i++) {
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
    for (int i = 0; i <= ITEM_HEART_PACK + 3; i++) {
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
    for (int i = 0; i < 6; i++) {
        packs.images[i]->SetVisible(visible);
        packs.images2[i]->SetVisible(visible);
        packs.texts[i]->SetVisible(visible);
    }
}

/** Switches the buttons of all items on or off, except of those that are sold. */
void ShopBubbles::EnablePurchaseButtons(bool enable) {
    if (!(items[ITEM_DOUBLE_BUBBLE].soldImage->flags & WIDGET_VISIBLE))
        items[ITEM_DOUBLE_BUBBLE].back->SetEnabled(enable);
    for (int i = ITEM_BUBBLE_PACK; i < ITEM_UPGRADE; i++)
        items[i].back->SetEnabled(enable);
    for (int i = ITEM_BUMPER_PACK; i <= ITEM_AUTO_SHIELD; i++)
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
    confirmKind = 1;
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
int locale = Resource::GetLocale();snprintf(confirmString, sizeof confirmString, GetLoc(chest == 0 ? 0x223 : 0x224, locale), number);
    }
    confirmPage.previewImage->SetImage(items[chest + ITEM_CHEST].image->images[0]);
    confirmPage.questionText->SetText(confirmString);
    confirmPage.SetCost(AppMain::g_pGame->commerce.luckyChestPrice[chest]);
    PushPage(&confirmPage, 0, true);
    confirmPage.costBox->SetVisible(true);
    confirmPage.costText->SetVisible(true);
    keepScroll = true;
    savedScroll = slider->GetScroll();
}

}
