#pragma once
#include "MenuShopCostumes.h"

namespace Menu {

/** The shop's first page: a button for each area. */
struct Shoppit : Page {
    /** A button with a picture and a name. */
    struct AreaButton {
        Widget* box;             /* 0x0 */
        Widget* image;           /* 0x4 */
        Widget* text;            /* 0x8 */
    };
    enum Area { AREA_COSTUMES, AREA_BUBBLES, AREA_HEARTS, AREA_POWERS, AREA_CHESTS, AREA_UPGRADES, AREA_COUNT };

    int frames;                  /* 0x44: since the page came */
    bool areaOpen;               /* 0x48: the page comes back from one of the areas */
    Widget* backButton;          /* 0x4c */
    AreaButton areas[AREA_COUNT];  /* 0x50 */
    Widget* chestBadge;          /* 0x98: pulses when there is a chest to open */
    u32 badgeAngle;              /* 0x9c, in degrees */
    StashWidgets stash;          /* 0xa0 */
    ShopBubbles bubbles;         /* 0xf0 */
    ShopCostumes costumes;       /* 0x18a8 */
    int unknown3544;             /* 0x3544, -1 */

    Shoppit();
    virtual void OnBeginEnter();
    virtual int OnUpdate(float deltaTime);
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer) { stash.RenderFramePostMenu2D(buffer); }
    virtual void OnRelease(Widget* widget);

    /** Whether things that cost real money can be shown; says why if not. */
    bool CheckStore() {
        if (bubbles.pricesKnown)
            return true;
        if (!Resource::IsInternetAvailable()) {
            Resource::ShowSystemNoInternet();
            return false;
        }
        if (!Resource::IapAvailable()) {
            Resource::ShowSystemIapUnavailable();
            return false;
        }
        if (!Resource::IapProductDataAvailable()) {
            Resource::ShowSystemIapNoProductData();
            return false;
        }
        return true;
    }
    void OpenBubbles(int page) {
        stash.SetTransition(0);
        areaOpen = true;
        bubbles.InitLayout(page);
        PushPage(&bubbles, 0, true);
    }
};

inline Shoppit::Shoppit() : badgeAngle(0) {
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

}
