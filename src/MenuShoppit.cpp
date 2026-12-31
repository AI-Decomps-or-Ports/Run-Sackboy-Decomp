#include "MenuShoppit.h"

#include <math.h>

#include "Tether.h"

namespace AppMain {
extern int g_ShopArea;
extern Tether* g_pTether;
}

namespace Menu {

/** Inline in the original, where all pages are one file. Here the main menu, which contains this page, is in another one. */
Shoppit::Shoppit() : badgeAngle(0) {
    float centreY = AppMain::GetLogicalHeight() * 0.5f;
    float width = AppMain::GetLogicalWidth();
    float centreX = width - 232.0f;
    Widget* w = AddText(FVec2(centreX, centreY - 251.0f), 1.0f, 165, TRANSITION_FADE);
    w->SetFont(12);
    w->SetTextAlign(ALIGN_CENTRE);
    w = AddButton((Hud::Image)61, FVec2(width - 49.0f, centreY - 269.0f), -1, TRANSITION_FADE, (Hud::Image)0);
    w->SetImage((Hud::Image)62, 1);
    w->SetAnchor(ANCHOR_RIGHT);
    w->SetFlag(WIDGET_BACK_BUTTON);
    w->sound = 2;
    backButton = w;
    AddImage((Hud::Image)112, FVec2(centreX, centreY - 222.0f), -1, TRANSITION_FADE);
    AddImage((Hud::Image)113, FVec2(centreX, centreY - 217.0f), -1, TRANSITION_FADE);
    w = AddImage((Hud::Image)192, FVec2(centreX - 95.0f + 60.0f, centreY + 197.0f - 60.0f), -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    chestBadge = w;
    w = AddImage((Hud::Image)114, FVec2(centreX - 95.0f, centreY - 131.0f), -1, TRANSITION_FADE);
    w->SetAnchor(ANCHOR_RIGHT | ANCHOR_CENTRE_Y);
    areas[AREA_COSTUMES].image = w;
    w = AddImage((Hud::Image)115, FVec2(centreX - 95.0f, centreY + 34.0f), -1, TRANSITION_FADE);
    w->SetAnchor(ANCHOR_RIGHT | ANCHOR_CENTRE_Y);
    areas[AREA_BUBBLES].image = w;
    w = AddImage((Hud::Image)116, FVec2(centreX + 95.0f, centreY + 34.0f), -1, TRANSITION_FADE);
    w->SetAnchor(ANCHOR_RIGHT | ANCHOR_CENTRE_Y);
    areas[AREA_HEARTS].image = w;
    w = AddImage((Hud::Image)254, FVec2(centreX + 95.0f, centreY + 197.0f), -1, TRANSITION_FADE);
    w->SetAnchor(ANCHOR_RIGHT | ANCHOR_CENTRE_Y);
    areas[AREA_POWERS].image = w;
    w = AddImage((Hud::Image)194, FVec2(centreX - 95.0f, centreY + 197.0f), -1, TRANSITION_FADE);
    w->SetAnchor(ANCHOR_RIGHT | ANCHOR_CENTRE_Y);
    areas[AREA_CHESTS].image = w;
    w = AddImage((Hud::Image)118, FVec2(centreX + 95.0f, centreY - 131.0f), -1, TRANSITION_FADE);
    w->SetAnchor(ANCHOR_RIGHT | ANCHOR_CENTRE_Y);
    areas[AREA_UPGRADES].image = w;

    for (u32 i = 0; i < AREA_COUNT; i++) {
        w = AddBox(areas[i].image->GetPosition(), FVec2(148.0f, 148.0f), "", TRANSITION_GROW);
        w->align = ALIGN_CENTRE;
        w->SetAnchor(ANCHOR_RIGHT | ANCHOR_CENTRE_Y);
        w->SetFlag(WIDGET_TOUCH_BOX);
        w->sound = 1;
        w->SetBorder((Hud::Image)119, 42.0f);
        areas[i].box = w;
        w = AddText(areas[i].image->GetPosition() + FVec2(0.0f, 59.0f), 1.0f, -1, TRANSITION_FADE);
        w->SetFont(20);
        w->SetTextAlign(ALIGN_CENTRE);
        w->SetRotation(-10.0f);
        w->textColour = COLOUR_WHITE;
        areas[i].text = w;
        MoveToTop(w);
    }
    areas[AREA_COSTUMES].image->SetPosition(areas[AREA_COSTUMES].image->GetPosition() + FVec2(0.0f, -13.0f));
    areas[AREA_BUBBLES].image->SetPosition(areas[AREA_BUBBLES].image->GetPosition() + FVec2(0.0f, -6.0f));
    areas[AREA_HEARTS].image->SetPosition(areas[AREA_HEARTS].image->GetPosition() + FVec2(-4.0f, -8.0f));
    w = areas[AREA_POWERS].image;
    w->SetPosition(w->GetPosition() + FVec2(0.0f, -8.0f));
    w->SetScale(0.94f);
    areas[AREA_UPGRADES].image->SetPosition(areas[AREA_UPGRADES].image->GetPosition() + FVec2(0.0f, -11.0f));
    areas[AREA_COSTUMES].text->SetText(178);
    areas[AREA_BUBBLES].text->SetText(179);
    areas[AREA_HEARTS].text->SetText(235);
    areas[AREA_POWERS].text->SetText(0x23f);
    areas[AREA_CHESTS].image->SetPosition(areas[AREA_CHESTS].image->GetPosition() + FVec2(2.0f, -14.0f));
    areas[AREA_CHESTS].text->SetText(0x210);
    areas[AREA_UPGRADES].text->SetText(185);
    stash.Init(this, 10.0f, 0.0f, 32);
    strcpy(name, "shoppit");
    areaOpen = false;
    unknown3544 = -1;
}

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
    areas[AREA_COSTUMES].box->colour = Colour(COLOUR_AREA);
    areas[AREA_BUBBLES].box->colour = Colour(COLOUR_AREA);
    areas[AREA_HEARTS].box->colour = Colour(COLOUR_AREA);
    areas[AREA_POWERS].box->colour = Colour(COLOUR_AREA);
    areas[AREA_CHESTS].box->colour = Colour(COLOUR_AREA);
    areas[AREA_UPGRADES].box->colour = Colour(COLOUR_AREA);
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
    areas[AREA_COSTUMES].box->colour = pressedWidget == areas[AREA_COSTUMES].box ? Colour(COLOUR_AREA_PRESSED) : Colour(COLOUR_AREA);
    areas[AREA_BUBBLES].box->colour = pressedWidget == areas[AREA_BUBBLES].box ? Colour(COLOUR_AREA_PRESSED) : Colour(COLOUR_AREA);
    areas[AREA_HEARTS].box->colour = pressedWidget == areas[AREA_HEARTS].box ? Colour(COLOUR_AREA_PRESSED) : Colour(COLOUR_AREA);
    areas[AREA_POWERS].box->colour = pressedWidget == areas[AREA_POWERS].box ? Colour(COLOUR_AREA_PRESSED) : Colour(COLOUR_AREA);
    areas[AREA_CHESTS].box->colour = pressedWidget == areas[AREA_CHESTS].box ? Colour(COLOUR_AREA_PRESSED) : Colour(COLOUR_AREA);
    areas[AREA_UPGRADES].box->colour = pressedWidget == areas[AREA_UPGRADES].box ? Colour(COLOUR_AREA_PRESSED) : Colour(COLOUR_AREA);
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
