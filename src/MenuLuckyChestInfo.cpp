#include "MenuLuckyChestInfo.h"
#include "AppMainInline.h"

namespace Menu {

EMIT static LuckyChestInfoPage* CreateLuckyChestInfoPage() { return new LuckyChestInfoPage; }

void LuckyChestInfoPage::OnBeginEnter() {
    active = true;
    pop = PopAnim();
    shadePop = PopAnim();
    Widget* w = titleText;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = hintText;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = starText;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = closeButton;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizeImages[0];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizeBoxes[0];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizeImages[1];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizeBoxes[1];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizeImages[2];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizeBoxes[2];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizeImages[3];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizeBoxes[3];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizeImages[4];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizeBoxes[4];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizeImages[5];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizeBoxes[5];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = prizeImages[4];
    w->SetScale(pop.scale * 0.8f);
    w->SetVisible(true);
    w = smallChest;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = bigChest;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = leftEdge;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = rightEdge;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = topEdge;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = bottomEdge;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = corners[0];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = corners[1];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = corners[2];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = corners[3];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = smallTitleText;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = smallPriceText;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = smallBubbleImage;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = bigTitleText;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = bigPriceText;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = bigBubbleImage;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = box;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    shade->SetVisible(true);
    w = glowImage;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    shade->colour = 0;
    w = bigPanel;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = smallPanel;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = stars[0];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = stars[1];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = stars[2];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = stars[3];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = stars[4];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = stars[5];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = stars[6];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = stars[7];
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = smallShadow;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = bigShadow;
    w->SetScale(pop.scale);
    w->SetVisible(true);
    w = movingStar;
    w->SetScale(pop.scale);
    w->SetVisible(true);
}

void LuckyChestInfoPage::OnBeginExit() {
    pop.phase = PopAnim::SHRINK;
    pop.speed = 2.4f;
    PlaySound(2);
}

void LuckyChestInfoPage::OnFinishExit() { active = false; }

int LuckyChestInfoPage::OnUpdate(float deltaTime) {
    if (active) {
        shadePop.Update(deltaTime * 2.0f);
        float fade = (shadePop.scale - 0.25f) * 2.0f;
        if (fade > 1.0f)
            fade = 1.0f;
        else if (fade < 0)
            fade = 0;
        int alpha = (u8)(fade * 255.0f);
        shade->colour = (int)(alpha / 1.5f) << 24;
        pop.Update(deltaTime * 2.0f);
        titleText->SetScale(pop.scale * 0.9f);
        hintText->SetScale(pop.scale * 0.9f);
        starText->SetScale(pop.scale);
        box->SetScale(pop.scale);
        bigPanel->SetScale(pop.scale);
        smallPanel->SetScale(pop.scale);
        smallShadow->SetScale(pop.scale);
        bigShadow->SetScale(pop.scale);
        glowImage->SetScale(pop.scale * 40.0f);

        moveTime = deltaTime * 7.0f + moveTime;
        if (moveTime > 25.0f) {
            if (moveTime < 26.0f)
                movingStar->SetScale((moveTime - 25.0f) * 0.6f);
            else if (moveTime < 31.0f)
                movingStar->SetPosition(movingStar->GetPosition() + FVec2(deltaTime * 310.0f, 0));
            else if (moveTime < 32.0f)
                movingStar->SetScale((1.0f - (moveTime - 31.0f)) * 0.6f);
            else {
                moveTime = 0;
                movingStar->SetPosition(FVec2(centreX + 100.0f, contentY + 110.0f));
            }
        }
        prizeImages[0]->SetScale(pop.scale * 0.5f);
        prizeBoxes[0]->SetScale(pop.scale);
        prizeImages[1]->SetScale(pop.scale * 0.5f);
        prizeBoxes[1]->SetScale(pop.scale);
        prizeImages[2]->SetScale(pop.scale * 0.5f);
        prizeBoxes[2]->SetScale(pop.scale);
        prizeImages[3]->SetScale(pop.scale * 0.5f);
        prizeBoxes[3]->SetScale(pop.scale);
        prizeImages[4]->SetScale(pop.scale * 0.5f);
        prizeBoxes[4]->SetScale(pop.scale);
        prizeImages[5]->SetScale(pop.scale * 0.5f);
        prizeBoxes[5]->SetScale(pop.scale);
        prizeImages[3]->SetScale(pop.scale * 0.8f);
        prizeImages[4]->SetScale(pop.scale * 0.4f);

        /* Each star grows for a second and shrinks for a second, and then waits. */
        for (int i = 0; i < STAR_COUNT; i++) {
            starTimes[i] += deltaTime;
            if (starTimes[i] > starDelays[i]) {
                float age = starTimes[i] - starDelays[i];
                float angle = age * 360.0f;
                if (starTimes[i] < starDelays[i] + 1.0f) {
                    stars[i]->SetScale(age);
                    stars[i]->SetRotation(angle);
                } else if (starTimes[i] < starDelays[i] + 2.0f) {
                    stars[i]->SetScale(2.0f - age);
                    stars[i]->SetRotation(angle);
                } else {
                    starDelays[i] = VeryRandom::GetRange(1.0f, 6.0f);
                    starTimes[i] = 0;
                }
            }
        }

        smallChest->SetScale(pop.scale);
        bigChest->SetScale(pop.scale);
        Widget* w = closeButton;
        w->SetPosition(FVec2(centreX + ((halfWidth - 10.0f) * pop.scale), centreY - (pop.scale * (halfHeight - 10.0f))));
        w->SetScale(pop.scale * 0.85f);
        smallTitleText->SetScale(pop.scale * 0.8f);
        smallPriceText->SetScale(pop.scale);
        smallBubbleImage->SetScale(pop.scale * 0.7f);
        bigTitleText->SetScale(pop.scale * 0.8f);
        bigPriceText->SetScale(pop.scale);
        bigBubbleImage->SetScale(pop.scale * 0.7f);
        w = leftEdge;
        w->SetPosition(FVec2(centreX - ((halfWidth - 10.0f) * pop.scale), centreY - 2.0f));
        w->SetScale(pop.scale);
        w = rightEdge;
        w->SetPosition(FVec2(centreX + ((halfWidth - 10.0f) * pop.scale), centreY - 2.0f));
        w->SetScale(pop.scale);
        w = topEdge;
        w->SetPosition(FVec2(centreX, centreY - ((halfHeight - 10.0f) * pop.scale)));
        w->SetScale(pop.scale);
        w = bottomEdge;
        w->SetPosition(FVec2(centreX, centreY + ((halfHeight - 10.0f) * pop.scale)));
        w->SetScale(pop.scale);
        w = corners[0];
        w->SetPosition(FVec2(centreX - ((halfWidth - 20.0f) * pop.scale), centreY - (pop.scale * (halfHeight - 20.0f))));
        w->SetScale(pop.scale);
        w = corners[1];
        w->SetPosition(FVec2(centreX + ((halfWidth - 20.0f) * pop.scale), centreY - (pop.scale * (halfHeight - 20.0f))));
        w->SetScale(pop.scale);
        w = corners[2];
        w->SetPosition(FVec2(centreX - ((halfWidth - 20.0f) * pop.scale), centreY + (pop.scale * (halfHeight - 20.0f))));
        w->SetScale(pop.scale);
        w = corners[3];
        w->SetPosition(FVec2(centreX + ((halfWidth - 20.0f) * pop.scale), centreY + (pop.scale * (halfHeight - 20.0f))));
        w->SetScale(pop.scale);
    }
    return 1;
}

void LuckyChestInfoPage::OnRelease(Widget* widget) {
    if (closeButton == widget)
        Flush(false, 1);
}

}
