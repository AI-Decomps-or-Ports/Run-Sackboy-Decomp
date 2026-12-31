#pragma once
#define MENU_REAL_SHOPPIT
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

}
