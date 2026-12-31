#include "MenuRewardPage.h"
#include "AppMainInline.h"

namespace Menu {

EMIT static RewardPage* CreateRewardPage() { return new RewardPage; }

void RewardPage::OnBeginEnter() {
    titleText->SetText(0x220);
    shownAmount = 1;
    countProgress = 0;
    PrintNumber(shownAmount, amountString);
    detailScale = 1.0f;
    switch (reward) {
        case REWARD_BUBBLES:
            if (amount > 500)
                rewardImage->SetImage((Hud::Image)0x175);
            else
                rewardImage->SetImage((Hud::Image)0xa5);
            PrintNumber(shownAmount, amountString);
            snprintf(detailString, 0x40, GetLoc(0x208, Resource::GetLocale()), amountString);
            detailText->SetText(detailString);
            break;
        case REWARD_HEARTS:
            if (amount <= 1)
                strcpy(detailString, GetLoc(0x145, Resource::GetLocale()));
            else
                snprintf(detailString, 0x40, GetLoc(0x218, Resource::GetLocale()), amountString);
            detailText->SetText(detailString);
            rewardImage->SetImage((Hud::Image)0x74);
            break;
        case REWARD_FREE_BOOST:
            detailText->SetText(0x219);
            rewardImage->SetImage((Hud::Image)0xfd);
            break;
        case REWARD_STICKERS:
            snprintf(detailString, 0x40, amount <= 1 ? GetLoc(0x21a, Resource::GetLocale()) : GetLoc(0x232, Resource::GetLocale()), amountString);
            detailText->SetText(detailString);
            rewardImage->SetImage((Hud::Image)0x66);
            break;
        case REWARD_SPECIAL_STICKER:
            detailText->SetText(0x5e);
            rewardImage->SetImage((Hud::Image)0x67);
            break;
        case REWARD_NESSIE_TOKENS: {
            int missing = AppMain::g_pGame->commerce.nessieTokensNeeded - AppMain::g_playerState.nessieTokens;
            snprintf(titleString, sizeof titleString, amount == 1 ? GetLoc(0x23e, Resource::GetLocale()) : GetLoc(0x217, Resource::GetLocale()), amountString);
            titleText->SetText(titleString);
            if (missing <= 0) {
                snprintf(detailString, sizeof detailString, "%s\n%s", GetLoc(0x22f, Resource::GetLocale()), GetLoc(0x230, Resource::GetLocale()));
            } else {
                char number[32];
                PrintNumber(missing, number);
                snprintf(detailString, sizeof detailString, GetLoc(0x21b, Resource::GetLocale()), number);
            }
            detailText->SetText("1\n2");
            float height = detailText->textSize.y;
            detailText->SetText(detailString);
            if (detailText->textSize.y > height + 5.0f)
                detailScale = height / detailText->textSize.y;
            rewardImage->SetImage((Hud::Image)0x4a);
            break;
        }
        case REWARD_WOLF_TOKENS: {
            int missing = AppMain::g_pGame->commerce.wolfTokensNeeded - AppMain::g_playerState.wolfTokens;
            snprintf(titleString, sizeof titleString, amount == 1 ? GetLoc(0x2a4, Resource::GetLocale()) : GetLoc(0x2a5, Resource::GetLocale()), amountString);
            titleText->SetText(titleString);
            if (missing <= 0) {
                snprintf(detailString, sizeof detailString, "%s\n%s", GetLoc(0x2a2, Resource::GetLocale()), GetLoc(0x230, Resource::GetLocale()));
            } else {
                char number[32];
                PrintNumber(missing, number);
                snprintf(detailString, sizeof detailString, GetLoc(0x2a6, Resource::GetLocale()), number);
            }
            detailText->SetText("1\n2");
            float height = detailText->textSize.y;
            detailText->SetText(detailString);
            if (detailText->textSize.y > height + 5.0f)
                detailScale = height / detailText->textSize.y;
            rewardImage->SetImage((Hud::Image)0x4b);
            break;
        }
        case REWARD_7:
            detailText->SetText(0x22c);
            rewardImage->SetImage((Hud::Image)0xc2);
            banner = 0;
            break;
    }

    if (banner) {
        shade->SetVisible(false);
        bannerText.Update();
        for (int i = 0; i < FRAME_PARTS; i++) {
            bannerFrame[i].Update();
            bannerFrame[i].widget->SetVisible(true);
        }
        active = true;
        Widget* w = bannerText.widget;
        w->SetText(0x220);
        w->SetVisible(true);
        bannerTime = 0;
        bannerY = 0;
    } else {
        anim = PopAnim();
        anim2 = PopAnim();
        active = true;
        Widget* w = titleText;
        w->SetScale(anim.scale);
        w->SetVisible(true);
        w = detailText;
        w->SetScale(anim.scale * detailScale);
        w->SetVisible(true);
        w = panel;
        w->SetScale(anim.scale);
        w->SetVisible(true);
        w = rewardImage;
        w->SetScale(anim.scale);
        w->SetVisible(true);
        w = okButton;
        w->SetScale(anim.scale);
        w->SetVisible(true);
        shade->SetVisible(true);
        shade->colour = 0xaa000000;
        glowImage->SetVisible(true);
        glowImage->SetScale(anim.scale);
        leftEdge->SetScale(anim.scale);
        leftEdge->SetVisible(true);
        rightEdge->SetScale(anim.scale);
        rightEdge->SetVisible(true);
        topEdge->SetScale(anim.scale);
        topEdge->SetVisible(true);
        bottomEdge->SetScale(anim.scale);
        bottomEdge->SetVisible(true);
        topLeftCorner->SetScale(anim.scale);
        topLeftCorner->SetVisible(true);
        topRightCorner->SetScale(anim.scale);
        topRightCorner->SetVisible(true);
        bottomLeftCorner->SetScale(anim.scale);
        bottomLeftCorner->SetVisible(true);
        bottomRightCorner->SetScale(anim.scale);
        bottomRightCorner->SetVisible(true);
    }
    PlaySound(0);
    countedUp = false;
    countChanged = false;
    soundTicks = 0;
}

void RewardPage::OnBeginExit() {
    anim.phase = PopAnim::SHRINK;
    anim.speed = 2.4f;
    PlaySound(2);
}

void RewardPage::OnFinishExit() { active = false; }

/** The banner comes in, changes from the title to the amount and goes out; the dialog waits for its button. */
int RewardPage::OnUpdate(float deltaTime) {
    soundTicks++;
    if (!active)
        return 1;
    if (banner) {
        bannerTime += deltaTime * 2.0f;
        if (bannerTime > 9.0f) {
            PopPage(1, false);
        } else if (bannerTime > 8.0f) {
            bannerY -= deltaTime * 400.0f;
            bannerPanel->SetPosition(FVec2(centreX, bannerY - 100.0f));
        } else if (bannerTime > 5.0f) {
        } else if (bannerTime > 4.0f) {
            bannerY += deltaTime * 400.0f;
            bannerPanel->SetPosition(FVec2(centreX, bannerY - 100.0f));
        } else if (bannerTime > 3.9f) {
            Widget* w = bannerText.widget;
            const char* text = detailText->text;
            if (!text)
                text = GetLoc(detailText->stringId, Resource::GetLocale());
            w->SetText(text);
        } else if (bannerTime > 3.0f) {
            bannerY -= deltaTime * 400.0f;
            bannerPanel->SetPosition(FVec2(centreX, bannerY - 100.0f));
        } else if (bannerTime > 1.0f) {
        } else {
            bannerY += deltaTime * 400.0f;
            bannerPanel->SetPosition(FVec2(centreX, bannerY - 100.0f));
        }
        bannerText.Update();
        for (int i = 0; i < FRAME_PARTS; i++)
            bannerFrame[i].Update();
        return 1;
    }

    shade->colour = 0xaa000000;
    if (anim.Update(deltaTime * 2.0f)) {
        countProgress += deltaTime;
        if (countProgress >= 1.0f) {
            countProgress = 1.0f;
            shownAmount = amount;
            if (!countedUp) {
                countedUp = true;
                if (amount > 1)
                    AudioFX::Play((AudioFX::ID)0x1a, 1.5f, 1.0f, false, false);
            }
        } else {
            int oldAmount = shownAmount;
            shownAmount = (int)(countProgress * amount);
            if (shownAmount <= 0) {
                shownAmount = 1;
            } else {
                if (shownAmount != oldAmount)
                    countChanged = true;
                if (countChanged && soundTicks >= (amount > 20 ? 10 : 0)) {
                    AudioFX::Play((AudioFX::ID)0x1a, countProgress * 0.5f + 0.5f, 1.0f, false, false);
                    soundTicks = 0;
                    countChanged = false;
                }
            }
        }
        if (amount == 1)
            shownAmount = 1;
        PrintNumber(shownAmount, amountString);
        char nessieNumber[32], wolfNumber[32];
        switch (reward) {
            case REWARD_BUBBLES:
                snprintf(detailString, 0x40, GetLoc(0x208, Resource::GetLocale()), amountString);
                detailText->SetText(detailString);
                break;
            case REWARD_HEARTS:
                if (amount <= 1)
                    strcpy(detailString, GetLoc(0x145, Resource::GetLocale()));
                else
                    snprintf(detailString, 0x40, GetLoc(0x218, Resource::GetLocale()), amountString);
                detailText->SetText(detailString);
                break;
            case REWARD_FREE_BOOST:
            case REWARD_SPECIAL_STICKER:
                break;
            case REWARD_STICKERS:
                snprintf(detailString, 0x40, amount <= 1 ? GetLoc(0x21a, Resource::GetLocale()) : GetLoc(0x232, Resource::GetLocale()), amountString);
                detailText->SetText(detailString);
                break;
            case REWARD_WOLF_TOKENS: {
                int missing = AppMain::g_pGame->commerce.wolfTokensNeeded - AppMain::g_playerState.wolfTokens;
                snprintf(titleString, sizeof titleString, amount == 1 ? GetLoc(0x2a4, Resource::GetLocale()) : GetLoc(0x2a5, Resource::GetLocale()), amountString);
                titleText->SetText(titleString);
                if (missing <= 0) {
                    snprintf(detailString, sizeof detailString, "%s\n%s", GetLoc(0x2a2, Resource::GetLocale()), GetLoc(0x230, Resource::GetLocale()));
                } else {
                    PrintNumber(missing + amount - shownAmount, wolfNumber);
                    snprintf(detailString, sizeof detailString, GetLoc(0x2a6, Resource::GetLocale()), wolfNumber);
                }
                detailText->SetText(detailString);
                break;
            }
            case REWARD_NESSIE_TOKENS: {
                int missing = AppMain::g_pGame->commerce.nessieTokensNeeded - AppMain::g_playerState.nessieTokens;
                snprintf(titleString, sizeof titleString, amount == 1 ? GetLoc(0x23e, Resource::GetLocale()) : GetLoc(0x217, Resource::GetLocale()), amountString);
                titleText->SetText(titleString);
                if (missing <= 0) {
                    snprintf(detailString, sizeof detailString, "%s\n%s", GetLoc(0x22f, Resource::GetLocale()), GetLoc(0x230, Resource::GetLocale()));
                } else {
                    PrintNumber(missing + amount - shownAmount, nessieNumber);
                    snprintf(detailString, sizeof detailString, GetLoc(0x21b, Resource::GetLocale()), nessieNumber);
                }
                detailText->SetText(detailString);
                break;
            }
        }
    }

    titleText->SetScale(anim.scale);
    detailText->SetScale(anim.scale * detailScale);
    panel->SetScale(anim.scale);
    rewardImage->SetScale(anim.scale);
    okButton->SetScale(anim.scale);
    okButton->colour = pressedWidget == okButton ? Colour(COLOUR_PINK) : Colour(COLOUR_SPECIAL);
    glowImage->SetScale(anim.scale * 15.0f);
    Widget* w = leftEdge;
    w->SetPosition(FVec2(centreX - (halfWidth - 10.0f) * anim.scale, centreY + 1.0f));
    w->SetScale(anim.scale);
    w = rightEdge;
    w->SetPosition(FVec2(centreX + (halfWidth - 10.0f) * anim.scale, centreY + 1.0f));
    w->SetScale(anim.scale);
    w = topEdge;
    w->SetPosition(FVec2(centreX, centreY - (halfHeight - 10.0f) * anim.scale));
    w->SetScale(anim.scale);
    w = bottomEdge;
    w->SetPosition(FVec2(centreX, centreY + (halfHeight - 10.0f) * anim.scale));
    w->SetScale(anim.scale);
    w = topLeftCorner;
    w->SetPosition(FVec2(centreX - (halfWidth - 20.0f) * anim.scale, centreY - (halfHeight - 20.0f) * anim.scale));
    w->SetScale(anim.scale);
    w = topRightCorner;
    w->SetPosition(FVec2(centreX + (halfWidth - 20.0f) * anim.scale, centreY - (halfHeight - 20.0f) * anim.scale));
    w->SetScale(anim.scale);
    w = bottomLeftCorner;
    w->SetPosition(FVec2(centreX - (halfWidth - 20.0f) * anim.scale, centreY + (halfHeight - 20.0f) * anim.scale));
    w->SetScale(anim.scale);
    w = bottomRightCorner;
    w->SetPosition(FVec2(centreX + (halfWidth - 20.0f) * anim.scale, centreY + (halfHeight - 20.0f) * anim.scale));
    w->SetScale(anim.scale);
    return 1;
}

void RewardPage::OnRelease(Widget* widget) {
    if (okButton == widget)
        Flush(false, 1);
}

}
