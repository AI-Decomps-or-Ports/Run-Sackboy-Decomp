#include "MenuLuckyChest.h"
#include "AppMainInline.h"

namespace VeryRandom { u32 Get(); }

namespace Menu {

static inline int Min(int a, int b) { return a > b ? b : a; }

EMIT static MenuLuckyChest* CreateMenuLuckyChest() { return new MenuLuckyChest; }

/** Decides how good the chest is before it is shown, and plays the sound that goes with it. */
void MenuLuckyChest::PrePushChest(Chest newChest) {
    chest = newChest;
    int sound = 0x13;
    if (chest == 0) {
        u32 roll = VeryRandom::Get() % 1000;
        if (roll < 775)
            awardType = 1;
        else if (roll < 948)
            awardType = 2;
        else if (roll < 998)
            awardType = 0;
        else
            awardType = 3;
        switch (awardType) {
            case 0: sound = 0x13; break;
            case 1: sound = 0x14; break;
            case 2: sound = 0x15; break;
            case 3: sound = 0x16; break;
        }
    } else if (chest == 1) {
        awardType = 0;
        u32 roll = VeryRandom::Get() % 1000;
        if (roll < 700)
            awardType = 1;
        else if (roll < 998)
            awardType = 2;
        else
            awardType = 3;
        switch (awardType) {
            case 1: sound = 0x17; break;
            case 2: sound = 0x18; break;
            case 3: sound = 0x19; break;
        }
    }
    PlaySound(sound);
}

void MenuLuckyChest::OnBeginEnter() {
    rewardShown = false;
    if (AppMain::g_pFrontEnd)
        AppMain::g_pFrontEnd->TriggerChestOn((Chest)chest);
    openTime = -1.0f;
    waitTime = 0;
    awarded = false;
}

int MenuLuckyChest::OnUpdate(float deltaTime) {
    if (AppMain::g_pFrontEnd) {
        if (AppMain::g_pFrontEnd->chestState == 2) {
            openTime = 0.00001f;
            return 0;
        } else if (AppMain::g_pFrontEnd->chestState == 1) {
            if (waitTime < 0.5f)
                waitTime += deltaTime;
            else
                AppMain::g_pFrontEnd->TriggerChestOpen((ChestAwardType)awardType);
            return 0;
        }
    }
    if (openTime >= 0) {
        openTime += deltaTime;
        if (!awarded && openTime >= 1.5f) {
            awarded = true;
            if (AppMain::g_pFrontEnd)
                AppMain::g_pFrontEnd->TriggerChestConfetti((ChestAwardType)awardType);
            rewardPage.banner = 0;
            if (chest == 0)
                GiveLuckyChestAward();
            else if (chest == 1)
                GiveMegaLuckyChestAward();
            AppMain::g_playerState.SaveState();
            if (AppMain::g_pFrontEnd)
                AppMain::g_pFrontEnd->TriggerPrizeOn((ChestReward)rewardPage.reward);
        }
        if (openTime >= 3.25f) {
            openTime = -1.0f;
            rewardShown = true;
            PushPage(&rewardPage, 1, true);
            if (awardType == 0) {
                if (rewardPage.titleText)
                    rewardPage.titleText->SetText(0x1a);
            } else if (awardType == 3) {
                if (rewardPage.titleText)
                    rewardPage.titleText->SetText(0x213);
            }
        }
    }
    if (rewardShown && !GetPage(1)) {
        rewardShown = false;
        if (AppMain::g_pFrontEnd)
            AppMain::g_pFrontEnd->TriggerChestOff();
        PopPage(0, true);
    }
    return 0;
}

void MenuLuckyChest::RenderFramePostMenu2D(PrimitiveBuffer* buffer) {}
void MenuLuckyChest::OnRelease(Widget* widget) {}
void MenuLuckyChest::InitAllDynamicText() {}

/** ORIGINAL BEHAVIOR: the good award is worth less than its odds suggest: once all tokens are found, half of them are one to
 *  three hearts and the others 700 to 1000 bubbles. */
void MenuLuckyChest::GiveLuckyChestAward() {
    if (awardType == 1) {
        if (VeryRandom::Get() % 1000 < 150) {
            if (!AppMain::g_playerState.freebieCollected && !(AppMain::g_playerState.purchases & PURCHASE_FREE_BOOSTS)) {
                AppMain::g_playerState.freebieCollected = true;
                rewardPage.reward = RewardPage::REWARD_FREE_BOOST;
                rewardPage.amount = 1;
                return;
            }
        }
        if (VeryRandom::Get() % 850 < 600) {
            int missing = AppMain::g_pGame->commerce.nessieTokensNeeded - AppMain::g_playerState.nessieTokens;
            if (missing > 0) {
                int count = Min(VeryRandom::Get() % 2 + 1, missing);
                if (count > 0) {
                    GiveNessieTokens(count);
                    return;
                }
            }
        }
        GiveBubbles((VeryRandom::Get() % 6) * 100 + 100);
    } else if (awardType == 2) {
        if (VeryRandom::Get() % 1000 < 500) {
            int missing = AppMain::g_pGame->commerce.nessieTokensNeeded - AppMain::g_playerState.nessieTokens;
            if (missing > 0) {
                int count = Min(VeryRandom::Get() % 2 + 3, missing);
                if (count > 0) {
                    GiveNessieTokens(count);
                    return;
                }
            }
        }
        if (VeryRandom::Get() % 1000 < 500) {
            GiveBubbles((VeryRandom::Get() % 4) * 100 + 700);
        } else {
            GiveHearts(VeryRandom::Get() % 3 + 1);
        }
    } else if (awardType == 0) {
        GiveBubbles(5);
    } else {
        GiveBubbles(75000);
    }
}

/** ORIGINAL BEHAVIOR: as in PlayerState::AddStickers, the first missing sticker is twice as likely. */
void MenuLuckyChest::GiveMegaLuckyChestAward() {
    if (awardType == 1) {
        if (VeryRandom::Get() % 1000 < 150) {
            if (VeryRandom::Get() % 1000 < 66) {
                int missing = 0;
                for (int i = 0; i < 16; i++)
                    if (!AppMain::g_playerState.HasSpecialSticker(i))
                        missing++;
                if (missing > 0) {
                    int pick = VeryRandom::Get() % missing;
                    int seen = 0;
                    for (u32 i = 0; i < 16; i++) {
                        if (!AppMain::g_playerState.HasSpecialSticker(i)) {
                            seen++;
                            if (seen >= pick) {
                                AppMain::g_playerState.CollectSpecialSticker(i);
                                rewardPage.reward = RewardPage::REWARD_SPECIAL_STICKER;
                                rewardPage.amount = 1;
                                break;
                            }
                        }
                    }
                    return;
                }
            }
            int missing = 0;
            for (int i = 0; i < 64; i++)
                if (!AppMain::g_playerState.HasSticker(i))
                    missing++;
            if (missing > 0) {
                int pick = VeryRandom::Get() % missing;
                int seen = 0;
                for (u32 i = 0; i < 64; i++) {
                    if (!AppMain::g_playerState.HasSticker(i)) {
                        seen++;
                        if (seen >= pick) {
                            AppMain::g_playerState.CollectSticker(i);
                            rewardPage.reward = RewardPage::REWARD_STICKERS;
                            rewardPage.amount = 1;
                            break;
                        }
                    }
                }
                return;
            }
        }
        u32 roll = VeryRandom::Get() % 1000;
        if (roll < 500) {
            if (roll % 3 == 1) {
                int missing = AppMain::g_pGame->commerce.wolfTokensNeeded - AppMain::g_playerState.wolfTokens;
                if (missing > 0) {
                    u8 count = Min(VeryRandom::Get() % 1 + 1, missing);
                    if (count > 0) {
                        GiveWolfTokens(count);
                        return;
                    }
                }
            }
            int missing = AppMain::g_pGame->commerce.nessieTokensNeeded - AppMain::g_playerState.nessieTokens;
            if (missing > 0) {
                int count = Min(VeryRandom::Get() % 6 + 5, missing);
                if (count > 0) {
                    GiveNessieTokens(count);
                    return;
                }
            }
        }
        GiveBubbles((VeryRandom::Get() % 21) * 100 + 1000);
    } else if (awardType == 2) {
        u32 roll = VeryRandom::Get() % 1000;
        if (roll < 450) {
            if (roll % 3 == 1) {
                int missing = AppMain::g_pGame->commerce.wolfTokensNeeded - AppMain::g_playerState.wolfTokens;
                if (missing > 0) {
                    u8 count = Min(VeryRandom::Get() % 2 + 2, missing);
                    if (count > 0) {
                        GiveWolfTokens(count);
                        return;
                    }
                }
            }
            int missing = AppMain::g_pGame->commerce.nessieTokensNeeded - AppMain::g_playerState.nessieTokens;
            if (missing > 0) {
                int count = Min(VeryRandom::Get() % 11 + 10, missing);
                if (count > 0) {
                    GiveNessieTokens(count);
                    return;
                }
            }
        }
        if (VeryRandom::Get() % 550 < 350) {
            GiveBubbles((VeryRandom::Get() % 20) * 100 + 3100);
        } else {
            GiveHearts(VeryRandom::Get() % 3 + 2);
        }
    } else {
        GiveBubbles(150000);
    }
}

}
