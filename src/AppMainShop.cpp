/* AppMain: products for real money, and adverts. */
#include "AppMain.h"

#include <string.h>

namespace Resource {
bool IsInternetAvailable();
bool IapAvailable();
void ShowSystemNoInternet();
void ShowSystemIapUnavailable();
void ShowSystemIapNoProductData();
void ShowSystemGenericIapError();
}

namespace AppMain {

/** Whether products can be bought now; if not, tells the player why unless quiet. */
bool PerformIapSystemChecks(bool showMessage) {
    if (!Resource::IsInternetAvailable()) {
        if (showMessage == true)
            Resource::ShowSystemNoInternet();
        return false;
    }
    if (!Resource::IapAvailable()) {
        if (showMessage == true)
            Resource::ShowSystemIapUnavailable();
        return false;
    }
    if (!Resource::IapProductDataAvailable()) {
        if (showMessage == true)
            Resource::ShowSystemIapNoProductData();
        return false;
    }
    return true;
}

void ShowIapSystemError() {
    if (!Resource::IsInternetAvailable())
        Resource::ShowSystemNoInternet();
    else if (!Resource::IapAvailable())
        Resource::ShowSystemIapUnavailable();
    else if (!Resource::IapProductDataAvailable())
        Resource::ShowSystemIapNoProductData();
    else
        Resource::ShowSystemGenericIapError();
}

/** Hearts in a pack, with the promotion that may be running. */
u32 GetPromoHeartsPackValue(u32 pack) {
    static const u32 packValues[] = {10, 30, 50, 100, 250, 500};
    if (pack >= 6)
        return 0;
    u32 value = packValues[pack];
    if (g_pGame->commerce.promoHeartsMultiplier <= 1.0f)
        return value;
    return value * g_pGame->commerce.promoHeartsMultiplier;
}

/** Gives back what was bought before and is not used up. */
void RestoreProduct(const char* product) {
    if (!strcmp(product, kProductDoubleBubbleString)) {
        g_playerState.progress |= PROGRESS_DOUBLE_BUBBLE;
    } else if (!strcmp(product, kProductFreeBost)) {
        g_playerState.purchases |= PURCHASE_FREE_BOOSTS;
    } else if (!strcmp(product, kProductStickerChance)) {
        g_playerState.purchases |= PURCHASE_MORE_GOODIES;
    } else if (!strcmp(product, kProductAutoShield)) {
        g_playerState.purchases |= PURCHASE_AUTO_SHIELD;
    } else if (!strcmp(product, kProductCostumeSantaClaus)) {
        g_playerState.purchases |= PURCHASE_SANTA_COSTUME;
        for (int part = 0; part < 3; part++)
            g_playerState.AddCostumePart(COSTUME_SANTA, part);
    }
}

void RemoveAllProducts() {
    g_playerState.progress &= ~PROGRESS_DOUBLE_BUBBLE;
    g_playerState.purchases &= ~PURCHASE_FREE_BOOSTS;
    g_playerState.purchases &= ~PURCHASE_MORE_GOODIES;
    g_playerState.purchases &= ~PURCHASE_AUTO_SHIELD;
    g_playerState.purchases &= ~PURCHASE_SANTA_COSTUME;
    for (int part = 0; part < 3; part++)
        g_playerState.RemoveCostumePart(COSTUME_SANTA, part);
}

/** Counts real money spent, for the statistics. */
void AddSpentAmount(float amount) {
    float& run = (float&)g_playerState.runStats[STAT_MONEY_SPENT];
    if (run >= 0.0f)
        run += amount;
    float& total = (float&)g_playerState.stats[STAT_MONEY_SPENT];
    if (total >= 0.0f) {
        total += amount;
        g_playerState.dirty = true;
    }
    g_playerState.AddMissionStat(STAT_MONEY_SPENT, amount);
}

/** The smallest pack that covers the bubbles needed, or null if none does. outPack gets its number, or -1. */
const char* GetBubbleProduct(u32 bubbles, int& outPack) {
    static const u32 packValues[] = {10000, 30000, 50000, 100000, 250000, 500000};
    outPack = -1;
    u32 pack = 0;
    while (packValues[pack] < bubbles) {
        pack++;
        if (pack > 5)
            return 0;
    }
    outPack = pack;
    switch (pack) {
        case 0: return kProductBubblePack1String;
        case 1: return kProductBubblePack2String;
        case 2: return kProductBubblePack3String;
        case 3: return kProductBubblePack4String;
        case 4: return kProductBubblePack5String;
        case 5: return kProductBubblePack6String;
    }
    return 0;
}

/** Full-screen adverts come after a while, and sooner after a success. New players see none. */
bool CanShowAdvert() {
    if (g_pGame && g_playerState.playerLevel >= g_pGame->config.advertMinPlayerLevel) {
        int seconds = (int)g_timeSinceAdvert;
        if (g_bCanShowAdvert && seconds > g_pGame->config.advertDisplayDelaySuccess)
            return true;
        return seconds > g_pGame->config.advertDisplayDelay;
    }
    return false;
}

void IncrementShopPurchaseForAdvertCheck() {
    const Game::Config& config = g_pGame->config;
    if (++g_advertPurchaseCheck >= config.advertDisplayShopTriggers) {
        g_advertPurchaseCheck = 0;
        g_bCanShowAdvert = true;
    }
}

}  // namespace AppMain
