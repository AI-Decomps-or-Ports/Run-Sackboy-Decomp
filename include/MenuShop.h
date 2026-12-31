#pragma once
#include "MenuConfirmPurchase.h"
#include "MenuDisplayOffer.h"
#include "MenuLuckyChest.h"
#include "MenuLuckyChestInfo.h"
#include "MenuParts.h"
#include "MenuPurchase.h"

namespace Menu {

/** Something in the shop: a panel with a picture, a name and a price. */
struct ShopItem {
    Widget* soldImage;           /* 0x0: over things that can be bought only once */
    Widget* titleText;           /* 0x4 */
    Widget* costText;            /* 0x8 */
    Widget* costBox;             /* 0xc */
    Widget* image;               /* 0x10 */
    Widget* back;                /* 0x14: the panel; it is the button */
    Widget* ribbon;              /* 0x18 */
    Widget* saleBox;             /* 0x1c: a small box with a text at the lower edge */
    float titleY;                /* 0x20 */
    char costString[20];         /* 0x24 */
    bool visible;                /* 0x38 */
    bool hasCost;                /* 0x39 */
};

/** A shop with pages side by side, each a column of items.
 *  COUNT: number of items; PAGES: number of pages. What the second parameter chooses is not known. */
template <u32 COUNT, bool UNKNOWN_CHOICE, int PAGES>
struct ShopItems : Page {
    StashWidgets stash;          /* 0x44 */
    UNKNOWN(0x94, 0x98);
    Widget* slider;              /* 0x98 */
    Widget* backButton;          /* 0x9c */
    Widget* titleText;           /* 0xa0 */
    Widget* upgradeTexts[3];     /* 0xa4 */
    Widget* upgradeImages[3];    /* 0xb0 */
    Widget* bubbleImages[5];     /* 0xbc: beside the prices of the upgrades and of the chests */
    Widget* pressedBox;          /* 0xd0: a frame around the item that is being pressed */
    ShopItem items[COUNT];       /* 0xd4 */
    Widget* upArrow;             /* 0x638: the arrows that show where there is more; they pulse */
    Widget* downArrow;           /* 0x63c */
    Widget* leftArrow;           /* 0x640 */
    Widget* rightArrow;          /* 0x644 */
    FVec2 unknown648;            /* 0x648 */
    FVec2 unknown650;            /* 0x650 */
    float arrowAngle;            /* 0x658 */
    char upgradeStrings[3][128]; /* 0x65c */
    char upperLine[32];          /* 0x7dc: a text cut into two lines */
    char lowerLine[32];          /* 0x7fc */
    char chestStrings[2][20];    /* 0x81c */
    Widget* chestCounts[2];      /* 0x844: how many chests of each kind are waiting to be opened */

    ShopItems(Hud::Image image);
    virtual void OnBeginEnter();
    virtual int OnUpdate(float deltaTime);
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer) { stash.RenderFramePostMenu2D(buffer); }
    virtual void OnRelease(Widget* widget) { stash.Refresh(); }
    virtual void InitAllDynamicText();
    void InitChestStrings();
    void Layout();
    void SetItemCostString(int item, const char* text, bool withPicture);
};

/** Writes the price of an item and fits its box around it. */
template <u32 COUNT, bool UNKNOWN_CHOICE, int PAGES>
void ShopItems<COUNT, UNKNOWN_CHOICE, PAGES>::SetItemCostString(int item, const char* text, bool withPicture) {
    u32 length = strlen(text);
    if (length > 16) {
        items[item].costText->SetText("ERROR LENGTH > 16!");
        return;
    }
    memcpy(items[item].costString, text, length + 1);
    items[item].costText->SetText(items[item].costString);
    if (withPicture == true) {
        items[item].costBox->SetSize(FVec2(items[item].costText->textSize.x + 50.0f, 40.0f));
        items[item].costBox->SetPosition(items[item].costText->GetPosition() + FVec2(40.0f, -15.0f));
        bubbleImages[item - 13]->SetPosition(FVec2(items[item].costBox->GetPosition().x - 20.0f, items[item].costBox->GetPosition().y));
    } else {
        items[item].costBox->SetSize(FVec2(items[item].costText->textSize.x + 20.0f, 40.0f));
    }
    items[item].costBox->borderSize = 20.0f;
}

/** Lets the arrows grow and shrink, up and down against left and right. */
template <u32 COUNT, bool UNKNOWN_CHOICE, int PAGES>
int ShopItems<COUNT, UNKNOWN_CHOICE, PAGES>::OnUpdate(float deltaTime) {
    arrowAngle += 0.1f;
    float pulse = Abs(sinf(arrowAngle) * 0.25f) + 1.0f;
    upArrow->SetScale(pulse);
    downArrow->SetScale(pulse);
    leftArrow->SetScale(2.25f - pulse);
    rightArrow->SetScale(2.25f - pulse);
    return 0;
}

template <u32 COUNT, bool UNKNOWN_CHOICE, int PAGES>
void ShopItems<COUNT, UNKNOWN_CHOICE, PAGES>::OnBeginEnter() {
    stash.OnBeginEnter();
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    AppMain::GetPoppit()->image = 4;
    AppMain::GetPoppit()->SetVisible(true);
    AppMain::GetPoppit()->MoveTo(FVec2(width - 432.0f, 32.0f), FVec2(400.0f, height - 64.0f));
    pressedBox->SetVisible(false);
    InitAllDynamicText();
    Layout();
    InitChestStrings();
}

/** The shop for bubbles, upgrades, lucky chests and super powers. */
struct ShopBubbles : ShopItems<23, true, 5> {
    /** Numbers of the items. */
    enum Item {
        ITEM_DOUBLE_BUBBLE = 0,
        ITEM_BUBBLE_PACK = 1,        /**< 1 to 6 */
        ITEM_HEART_PACK = 7,         /**< 7 to 12 */
        ITEM_UPGRADE = 13,           /**< 13 to 15 */
        ITEM_CHEST = 16,             /**< 16 and 17 */
        ITEM_BUMPER_PACK = 18,
        ITEM_MEGA_PACK = 19,
        ITEM_STICKER_CHANCE = 20,
        ITEM_FREE_BOOSTS = 21,
        ITEM_AUTO_SHIELD = 22
    };

    char chestCountStrings[2][20];   /* 0x84c */
    DisplayOffer<3u> offers[6];  /* 0x874: of the heart packs */
    ConfirmPurchase confirmPage; /* 0x9c4 */
    int confirmItem;             /* 0xb4c */
    char confirmString[0x100];   /* 0xb50 */
    /** What the bubble packs show besides, only the first six of each are used. */
    struct Packs {
        Widget* images[7];       /* 0xc50 */
        Widget* images2[7];      /* 0xc6c */
        Widget* texts[7];        /* 0xc88 */
    } packs;
    int confirmKind;             /* 0xca4: 1 when bubbles are spent */
    int unknownCa8;              /* 0xca8 */
    float unknownCac[5];         /* 0xcac: places in the slider, probably */
    int unknownCc0[23];          /* 0xcc0 */
    int unknownD1c;              /* 0xd1c */
    Purchase purchasePage;       /* 0xd20 */
    const char* product;         /* 0xe7c */
    char questionString[0x100];  /* 0xe80 */
    char bumperPackString[0x100];  /* 0xf80 */
    char megaPackString[0x100];  /* 0x1080 */
    char packCountString[0x10];  /* 0x1180 */
    int pressedItem;             /* 0x1190, or -1 */
    bool unknown1194;            /* 0x1194 */
    Widget* chestInfoButton;     /* 0x1198 */
    LuckyChestInfoPage chestInfoPage;  /* 0x119c */
    Widget* yeahImage;           /* 0x1334: over the double bubble once it is bought */
    Widget* yeahText;            /* 0x1338 */
    float yeahAngle;             /* 0x133c */
    bool keepScroll;             /* 0x1340: go back to savedScroll when the page comes again */
    FVec2 savedScroll;           /* 0x1344 */
    char upgradePriceStrings[5][24];  /* 0x134c */
    MenuLuckyChest chestPage;    /* 0x13c4 */
    bool chestOpened;            /* 0x17a0 */
    Widget* unknown17a4;         /* 0x17a4 */
    Widget* unknown17a8;         /* 0x17a8 */
    Widget* unknown17ac;         /* 0x17ac */
    float unknown17b0;           /* 0x17b0 */
    float unknown17b4;           /* 0x17b4 */

    ShopBubbles();
    virtual void OnBeginEnter();
    virtual int OnUpdate(float deltaTime);
    virtual void OnRelease(Widget* widget);
    virtual void InitAllDynamicText();
    void InitLayout(int page);
    void RefreshConsumables();
    void RefreshUpgrades();
    void RefreshChests();
    void RefreshTitleText();
    void UpdateSackPowerPackText();
    void UpdatePressColoring();
    void UpdateYeah(float deltaTime);
    void SetAllPurchasableItemsVisible(bool visible);
    void EnablePurchaseButtons(bool enable);
    void PressedLuckyChest(int chest);
    void PressedSuperPowers(u32 item);

    /** Shows whether something that can be bought once is bought. */
    void SetSold(int item, bool sold) {
        items[item].soldImage->SetVisible(sold);
        items[item].costBox->SetVisible(!sold);
        items[item].back->colour = (Colour(COLOUR_ITEM) & 0xffffff) | ((sold ? 0 : 0xff) << 24);
        items[item].back->SetEnabled(!sold);
        items[item].saleBox->SetVisible(!sold);
        items[item].costText->SetVisible(!sold);
    }
};

}
