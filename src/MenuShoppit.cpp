#include "AppMainInline.h"
#include "MenuShoppit.h"

#include <math.h>

#include "Tether.h"

namespace AppMain {
extern int g_ShopArea;
extern Tether* g_pTether;
}

namespace Menu {

EMIT static Shoppit* CreateShoppit() { return new Shoppit; }

void Shoppit::OnBeginEnter() {
    AppMain::g_playerState.AddStat(72, 1);
    AppMain::g_playerState.stats[83] = 0;
    AppMain::g_playerState.dirty = true;
    AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)5, GameConfig::GetAnalyticsReportCode());
    char label[128];
    int visits = AppMain::g_playerState.stats[72];
    sprintf(label, "%d", visits);
    AppMain::g_analytics.SendEvent((AnalyticsTracker)1, "Shoppit", "Visits", label, visits);
    if (visits == 1) {
        AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)5, GameConfig::GetAnalyticsReportCode());
        int runs = AppMain::g_playerState.stats[70];
        snprintf(label, sizeof label, "%d", runs);
        AppMain::g_analytics.SendEvent((AnalyticsTracker)1, "Shoppit", "Runs Before 1st Visit", label, runs);
    }
    if (AppMain::g_pFrontEnd) {
        AppMain::g_pFrontEnd->costumeScreenActive = false;
        AppMain::g_pFrontEnd->customScreenActive = false;
    }
    float centreY = AppMain::GetLogicalHeight() * 0.5f;
    float width = AppMain::GetLogicalWidth();
    stash.OnBeginEnter();
    AppMain::GetPoppit()->image = 4;
    AppMain::GetPoppit()->SetVisible(true);
    AppMain::GetPoppit()->MoveTo(FVec2(width - 432.0f, centreY - 288.0f), FVec2(400.0f, 576.0f));
    backButton->SetVisible(true);
    areas[AREA_COSTUMES].box->SetEnabled(true);
    areas[AREA_BUBBLES].box->SetEnabled(true);
    areas[AREA_HEARTS].box->SetEnabled(true);
    areas[AREA_POWERS].box->SetEnabled(true);
    areas[AREA_CHESTS].box->SetEnabled(true);
    areas[AREA_UPGRADES].box->SetEnabled(true);
    if (!areaOpen)
        frames = 0;
    else
        areaOpen = false;
    bubbles.confirmPageIndex = -1;

    /* An announcement can send the player to an area. */
    if (AppMain::g_pNagPage) {
        if (AppMain::g_pNagPage->openCostumes) {
            AppMain::g_pNagPage->openCostumes = false;
            areaOpen = true;
            AppMain::g_playerState.progress |= PROGRESS_COSTUMES_SEEN;
            AppMain::g_playerState.dirty = true;
            costumes.InitLayout(true);
            PushPage(&costumes, 0, false);
        } else if (AppMain::g_pNagPage->openUpgrades) {
            AppMain::g_pNagPage->openUpgrades = false;
            areaOpen = true;
            AppMain::g_playerState.progress |= PROGRESS_UPGRADES_SEEN;
            AppMain::g_playerState.dirty = true;
            bubbles.InitLayout(ShopBubbles::PAGE_UPGRADES);
            PushPage(&bubbles, 0, false);
        } else if (AppMain::g_pNagPage->openBubbles) {
            AppMain::g_pNagPage->openBubbles = false;
            areaOpen = true;
            bubbles.InitLayout(ShopBubbles::PAGE_BUBBLES);
            PushPage(&bubbles, 0, false);
        } else if (AppMain::g_pNagPage->openBoosts) {
            AppMain::g_pNagPage->openBoosts = false;
            areaOpen = true;
            bubbles.InitLayout(ShopBubbles::PAGE_CHESTS);
            PushPage(&bubbles, 0, false);
        } else if (AppMain::g_pNagPage->openPacks) {
            AppMain::g_pNagPage->openPacks = false;
            areaOpen = true;
            bubbles.InitLayout(ShopBubbles::PAGE_POWERS);
            PushPage(&bubbles, 0, false);
        }
    }
    if (AppMain::g_ShopArea == 1) {
        areaOpen = true;
        costumes.InitLayout(true);
        PushPage(&costumes, 0, false);
        AppMain::g_ShopArea = 0;
    } else if (AppMain::g_ShopArea == 2) {
        areaOpen = true;
        bubbles.InitLayout(ShopBubbles::PAGE_UPGRADES);
        PushPage(&bubbles, 0, false);
        AppMain::g_ShopArea = 0;
    } else if (AppMain::g_ShopArea == 3) {
        areaOpen = true;
        bubbles.InitLayout(ShopBubbles::PAGE_CHESTS);
        PushPage(&bubbles, 0, false);
        AppMain::g_ShopArea = 0;
    }
    areas[AREA_COSTUMES].box->colour = COLOUR_AREA;
    areas[AREA_BUBBLES].box->colour = COLOUR_AREA;
    areas[AREA_HEARTS].box->colour = COLOUR_AREA;
    areas[AREA_POWERS].box->colour = COLOUR_AREA;
    areas[AREA_CHESTS].box->colour = COLOUR_AREA;
    areas[AREA_UPGRADES].box->colour = COLOUR_AREA;
    bool hasChest = false;
    for (u32 i = 0; i < 2; i++) {
        if (AppMain::g_playerState.chests[i]) {
            hasChest = true;
            break;
        }
    }
    chestBadge->SetVisible(hasChest);
}

int Shoppit::OnUpdate(float deltaTime) {
    frames++;
    if (frames <= 1)
        AppMain::g_pTether->Stabilise(500);
    areas[AREA_COSTUMES].box->colour = pressedWidget == areas[AREA_COSTUMES].box ? COLOUR_AREA_PRESSED : COLOUR_AREA;
    areas[AREA_BUBBLES].box->colour = pressedWidget == areas[AREA_BUBBLES].box ? COLOUR_AREA_PRESSED : COLOUR_AREA;
    areas[AREA_HEARTS].box->colour = pressedWidget == areas[AREA_HEARTS].box ? COLOUR_AREA_PRESSED : COLOUR_AREA;
    areas[AREA_POWERS].box->colour = pressedWidget == areas[AREA_POWERS].box ? COLOUR_AREA_PRESSED : COLOUR_AREA;
    areas[AREA_CHESTS].box->colour = pressedWidget == areas[AREA_CHESTS].box ? COLOUR_AREA_PRESSED : COLOUR_AREA;
    areas[AREA_UPGRADES].box->colour = pressedWidget == areas[AREA_UPGRADES].box ? COLOUR_AREA_PRESSED : COLOUR_AREA;
    if (AppMain::g_pNagPage) {
        if (AppMain::g_pNagPage->openCostumes) {
            AppMain::g_pNagPage->openCostumes = false;
            areaOpen = true;
            AppMain::g_playerState.progress |= PROGRESS_COSTUMES_SEEN;
            AppMain::g_playerState.dirty = true;
            costumes.InitLayout(true);
            PushPage(&costumes, 0, false);
        } else if (AppMain::g_pNagPage->openUpgrades) {
            AppMain::g_pNagPage->openUpgrades = false;
            areaOpen = true;
            AppMain::g_playerState.progress |= PROGRESS_UPGRADES_SEEN;
            AppMain::g_playerState.dirty = true;
            bubbles.InitLayout(ShopBubbles::PAGE_UPGRADES);
            PushPage(&bubbles, 0, false);
        } else if (AppMain::g_pNagPage->openBubbles) {
            AppMain::g_pNagPage->openBubbles = false;
            areaOpen = true;
            bubbles.InitLayout(ShopBubbles::PAGE_BUBBLES);
            PushPage(&bubbles, 0, false);
        }
    }
    if (chestBadge->flags & WIDGET_VISIBLE) {
        chestBadge->SetScale(sinf(badgeAngle * 0.01745328f) * 0.1f + 1.0f);
        badgeAngle = (badgeAngle + 10) % 360;
    }
    return 0;
}

void Shoppit::OnRelease(Widget* widget) {
    if (backButton == widget) {
        stash.SetTransition(32);
        AppMain::GetPoppit()->SetVisible(false);
        Flush(false, 0);
        Flush(false, 1);
        AppMain::RequestScreen(AppMain::g_pGame);
    } else if (areas[AREA_BUBBLES].box == widget) {
        if (CheckStore())
            OpenBubbles(ShopBubbles::PAGE_BUBBLES);
    } else if (areas[AREA_HEARTS].box == widget) {
        if (CheckStore())
            OpenBubbles(ShopBubbles::PAGE_HEARTS);
    } else if (areas[AREA_COSTUMES].box == widget) {
        stash.SetTransition(0);
        areaOpen = true;
        costumes.InitLayout(true);
        PushPage(&costumes, 0, true);
    } else if (areas[AREA_UPGRADES].box == widget) {
        OpenBubbles(ShopBubbles::PAGE_UPGRADES);
    } else if (areas[AREA_POWERS].box == widget) {
        if (CheckStore())
            OpenBubbles(ShopBubbles::PAGE_POWERS);
    } else if (areas[AREA_CHESTS].box == widget) {
        OpenBubbles(ShopBubbles::PAGE_CHESTS);
    }
}

}
