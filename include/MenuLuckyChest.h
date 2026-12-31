#pragma once
#include "AppMainBase.h"
#include "MenuRewardPage.h"
#include "ShopKinds.h"

namespace Menu {

/** Opens a lucky chest on the main menu: the chest comes in, opens, and the reward page shows what was in it. */
struct MenuLuckyChest : Page {
    int chest;                   /* 0x44, Chest: 0 the ordinary one, 1 the mega chest */
    RewardPage rewardPage;       /* 0x48 */
    bool rewardShown;            /* 0x3c8 */
    float openTime;              /* 0x3cc: since the chest opened, -1 before that */
    float waitTime;              /* 0x3d0: before it opens */
    bool awarded;                /* 0x3d4 */
    int awardType;               /* 0x3d8: 0 a joke (five bubbles), 1 ordinary, 2 good, 3 the jackpot */

    MenuLuckyChest() : chest(0) {
        rewardShown = false;
        strcpy(name, "MenuLuckyChest");
    }
    void PrePushChest(Chest newChest);
    virtual void OnBeginEnter();
    virtual int OnUpdate(float deltaTime);
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer);
    virtual void OnRelease(Widget* widget);
    virtual void InitAllDynamicText();
    void GiveLuckyChestAward();
    void GiveMegaLuckyChestAward();

    /* Hand something out and tell the reward page. */
    void GiveBubbles(int count) {
        AppMain::g_playerState.AddBubbles(count);
        rewardPage.amount = count;
        rewardPage.reward = RewardPage::REWARD_BUBBLES;
    }
    void GiveHearts(int count) {
        AppMain::g_playerState.hearts += count;
        AppMain::g_playerState.dirty = true;
        rewardPage.amount = count;
        rewardPage.reward = RewardPage::REWARD_HEARTS;
    }
    void GiveNessieTokens(int count) {
        AppMain::g_playerState.nessieTokens += count;
        AppMain::g_playerState.dirty = true;
        rewardPage.amount = count;
        rewardPage.reward = RewardPage::REWARD_NESSIE_TOKENS;
    }
    void GiveWolfTokens(u8 count) {
        AppMain::g_playerState.wolfTokens += count;
        AppMain::g_playerState.dirty = true;
        rewardPage.amount = count;
        rewardPage.reward = RewardPage::REWARD_WOLF_TOKENS;
    }
};

}
