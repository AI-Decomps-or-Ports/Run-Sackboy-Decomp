#pragma once
#include "MenuShop.h"

namespace Resource {
u32 GetNetworkTime();
void CheckNetworkTime();
bool FacebookGetCostumeBragStatus(int costume);
void FacebookShare(int kind, const char* title, const char* text, const char* picture);
}

namespace Menu {

/** Of prices that are not bubbles. */
const u32 TOKEN_COLOUR = 0xff00dffe;

/** The shop for costumes: a list with one panel for each, in the order in which they are announced. */
struct ShopCostumes : Page {
    /** One costume. */
    struct CostumeItem {
        /** What the costume adds. */
        struct Boost {
            char text[0x40];         /* 0x0 */
            int amount;              /* 0x40 */
            int kind;                /* 0x44, CostumeBoost */
            int textId;              /* 0x48 */
        };

        Widget* wornImage;           /* 0x0: "yeah!" on the costume that is worn */
        Widget* wornText;            /* 0x4 */
        Widget* soldImage;           /* 0x8: the tick on costumes that the player has */
        Widget* ribbon;              /* 0xc */
        int nameId;                  /* 0x10 */
        Widget* picture;             /* 0x14 */
        Widget* costImage;           /* 0x18: a bubble or a token */
        Widget* titleText;           /* 0x1c */
        Widget* boostImage;          /* 0x20 */
        Widget* boostText;           /* 0x24 */
        Widget* back;                /* 0x28: the panel; it is the button */
        int unknown2c;               /* 0x2c, 2 */
        Widget* costText;            /* 0x30 */
        Widget* costBox;             /* 0x34 */
        Widget* saleBox;             /* 0x38: a small box with a text at the lower edge */
        Boost boosts[4];             /* 0x3c */
        FVec2 picturePosition;       /* 0x16c */
        char costString[20];         /* 0x174 */
        char boostString[4];         /* 0x188 */
        bool owned;                  /* 0x18c */
        bool worn;                   /* 0x18d */
        bool active;                 /* 0x18e */

        CostumeItem() : active(true) {}
        void SetActive(bool on);
    };

    /** What is being bought. */
    enum PurchaseKind { BUY_HEAD = 0, BUY_BODY = 1, BUY_LEGS = 2, BUY_NOTHING = 4, BUY_ALL = 5 };
    /** Steps of buying a costume for real money. */
    enum StoreStep { STORE_NONE = 0, STORE_ASKED = 1, STORE_BUYING = 2 };

    Widget* santaImage;              /* 0x44 */
    Widget* santaText;               /* 0x48: how many days the Santa costume can still be bought */
    char santaDaysString[0x40];      /* 0x4c */
    Widget* titleText;               /* 0x8c */
    Widget* backButton;              /* 0x90 */
    Widget* slider;                  /* 0x94 */
    Widget* pageImage;               /* 0x98 */
    Widget* upArrow;                 /* 0x9c */
    Widget* downArrow;               /* 0xa0 */
    Widget* leftArrow;               /* 0xa4 */
    Widget* rightArrow;              /* 0xa8 */
    float arrowAlphas[4];            /* 0xac */
    Widget* pressedBox;              /* 0xbc */
    CostumeItem items[COSTUME_COUNT];  /* 0xc0 */
    Widget* bragButton;              /* 0x1510: shares the costume on Facebook */
    Widget* bragText;                /* 0x1514 */
    Widget* bragRibbon;              /* 0x1518 */
    float bragTime;                  /* 0x151c, for the button's pulse */
    int bragItem;                    /* 0x1520 */
    ConfirmPurchase confirmPage;     /* 0x1524 */
    Purchase purchasePage;           /* 0x16ac */
    bool bubblesBought;              /* 0x1808: bubbles for a costume were bought, ask again when the shop comes back */
    int storeStep;                   /* 0x180c, StoreStep */
    const char* product;             /* 0x1810 */
    char questionString[0x100];      /* 0x1814 */
    char tokensString[0x100];        /* 0x1914 */
    StashWidgets stash;              /* 0x1a14 */
    int unknown1a64[114];            /* 0x1a64: only ever set to 0 */
    int purchaseKind;                /* 0x1c2c, PurchaseKind */
    int purchaseCostume;             /* 0x1c30, Costume */
    int oldWorn[3];                  /* 0x1c34: what was worn before trying a costume on */
    int purchaseItem;                /* 0x1c40: its place in the list */
    int purchaseCost;                /* 0x1c44: which of costs is paid */
    bool retryPurchase;              /* 0x1c48 */
    int costs[COSTUME_COUNT];        /* 0x1c4c, in bubbles, by place in the list */
    float arrowAngle;                /* 0x1c80 */
    float wornAngle;                 /* 0x1c84 */
    bool scrollBack;                 /* 0x1c88: glide to savedScroll */
    FVec2 savedScroll;               /* 0x1c8c */
    int loadingItem;                 /* 0x1c94: the costume that Sackboy is putting on, or something else for none */
    bool costumeLoaded;              /* 0x1c98 */
    bool unknown1c99;                /* 0x1c99 */
    bool wornChanged;                /* 0x1c9a */

    ShopCostumes();
    virtual void OnBeginEnter();
    virtual int OnUpdate(float deltaTime);
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer);
    virtual void OnRelease(Widget* widget);
    virtual void InitAllDynamicText();
    void InitLayout(bool toTop);
    bool IsSantaPurchasable();
    void SetVisible(int item, bool visible);
    void ApplyBoostInfoLayout(u32 item);
    void UpdateCostumeCost();
    void SetCost(int item, int cost);
    void SetTokenItemCost(int item, int kind);
    void SetSantaClausCost(int item);
    void SetOwlCostumeCost(int item);
    void HandleTokenItemPress(int item, Costume costume);
    void HandleSantaPress(int item);
    void HandleOwlPress(int item);
    void CheckBragButton();
    void UpdateItemVisuals(float deltaTime);
    void PerformCostumePurchase();

    /** Rebuilds the list without moving it. */
    void RefreshLayout() {
        FVec2 scroll = slider->GetScroll();
        InitLayout(false);
        slider->SetScroll(scroll);
    }
    /** Remembers what is worn before a costume is tried on. */
    void SaveWorn() {
        oldWorn[0] = AppMain::g_playerState.costumeWorn[0];
        oldWorn[1] = AppMain::g_playerState.costumeWorn[1];
        oldWorn[2] = AppMain::g_playerState.costumeWorn[2];
    }
    static void Wear(int costume) {
        AppMain::g_playerState.costumeWorn[0] = costume;
        AppMain::g_playerState.costumeWorn[1] = costume;
        AppMain::g_playerState.costumeWorn[2] = costume;
    }
    /** Dresses Sackboy anew and lets the list glide back to where it was. */
    void RefreshCostume() {
        if (AppMain::g_pFrontEnd)
            AppMain::g_pFrontEnd->RefreshCostume();
        FVec2 scroll = slider->GetScroll();
        InitLayout(false);
        savedScroll = slider->GetScroll();
        scrollBack = true;
        slider->SetScroll(scroll);
    }
    void HideBragButton() {
        if (bragButton->flags & WIDGET_VISIBLE) {
            bragButton->SetVisible(false);
            bragText->SetVisible(false);
            bragRibbon->SetVisible(false);
        }
    }
};

inline ShopCostumes::ShopCostumes() {
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    memset(items, 0, sizeof items);
    stash.Init(this, 10.0f, 0.0f, 0);
    confirmPage.stash.SetTransition(0);
    purchasePage.stash.SetTransition(0);

    Widget* w = AddImage((Hud::Image)189, FVec2(200.0f, 300.0f), -1, TRANSITION_FROM_TOP);
    w->SetRotation(180.0f);
    w->SetAnchor(ANCHOR_RELATIVE_X);
    w->align = ALIGN_CENTRE_X | ALIGN_BOTTOM;
    upArrow = w;
    w = AddImage((Hud::Image)189, FVec2(200.0f, 400.0f), -1, TRANSITION_FROM_BOTTOM);
    w->SetAnchor(ANCHOR_RELATIVE_X);
    w->align = ALIGN_CENTRE_X;
    downArrow = w;
    w = AddImage((Hud::Image)189, FVec2(100.0f, 350.0f), -1, TRANSITION_FROM_LEFT);
    w->SetRotation(90.0f);
    w->SetAnchor(ANCHOR_RELATIVE_X);
    w->align = ALIGN_CENTRE;
    leftArrow = w;
    w = AddImage((Hud::Image)189, FVec2(100.0f, 350.0f), -1, TRANSITION_FROM_RIGHT);
    w->SetRotation(270.0f);
    w->SetAnchor(ANCHOR_RELATIVE_X);
    w->align = ALIGN_CENTRE;
    rightArrow = w;
    leftArrow->SetVisible(false);
    rightArrow->SetVisible(false);

    w = AddButton((Hud::Image)61, FVec2(width - 49.0f, 26.0f), -1, TRANSITION_FADE, (Hud::Image)0);
    w->SetImage((Hud::Image)62, 1);
    w->SetAnchor(ANCHOR_RIGHT);
    w->SetFlag(WIDGET_BACK_BUTTON);
    w->sound = 2;
    backButton = w;
    w = AddButton((Hud::Image)56, FVec2(60.0f, height - 60.0f), -1, TRANSITION_FADE, (Hud::Image)0);
    w->SetImage((Hud::Image)56, 1);
    w->sound = 1;
    w->SetVisible(false);
    w->SetScale(0.8f);
    bragButton = w;
    w = AddText(FVec2(120.0f, height - 120.0f), 1.0f, 206, TRANSITION_FADE);
    w->SetRotation(10.0f);
    w->SetFont(17);
    w->SetVisible(false);
    bragText = w;
    w = AddImage((Hud::Image)122, FVec2(135.0f, height - 70.0f), -1, TRANSITION_FADE);
    w->SetRotation(-30.0f);
    w->SetVisible(false);
    bragRibbon = w;

    float centreX = width - 232.0f;
    float left = centreX - 184.0f;
    float right = centreX + 184.0f;
    w = AddImage((Hud::Image)109, FVec2(centreX - 5.0f, height - 16.0f - 16.0f), -1, TRANSITION_FADE);
    w->SetAnchor(ANCHOR_RELATIVE_X);
    w->align = 0;
    pageImage = w;
    w->SetVisible(false);
    w = AddText(FVec2(left + 8.0f, 46.0f), 1.0f, 176, TRANSITION_FADE);
    w->SetFont(12);
    titleText = w;
    AddImage((Hud::Image)112, FVec2(centreX, 100.0f), -1, TRANSITION_FADE);
    AddImage((Hud::Image)113, FVec2(centreX, 105.0f), -1, TRANSITION_FADE);
    AddImage((Hud::Image)112, FVec2(centreX, height - 48.0f - 5.0f), -1, TRANSITION_FADE);

    w = AddSlider(FVec2(left, 106.0f), FVec2(right, height - 64.0f + 10.0f));
    w->transition = 0;
    w->SetAnchor(ANCHOR_STRETCH_X | ANCHOR_STRETCH_Y);
    w->SetFlag(WIDGET_SCROLL_X, false);
    w->SetFlag(WIDGET_SWIPER_X, false);
    w->SetFlag(WIDGET_SCROLL_Y);
    w->SetFlag(WIDGET_SWIPER_Y, false);
    w->pageThreshold = FVec2(0.12f, 0.12f);
    w->pageSpring = 0.35f;
    w->itemFarScale = 1.0f;
    w->pageCountX = 1;
    w->pageCountY = COSTUME_COUNT;
    w->pageSize = FVec2(468.0f, 200.0f);
    slider = w;

    float y = 0;
    for (u32 i = 0; i < COSTUME_COUNT; i++) {
        CostumeItem& item = items[i];
        int costume = GetCostumeByUnlockOrder(i);
        float centreY = y + 99.0f;
        float costY = y + 198.0f - 35.0f;
        item.nameId = costume + 0x106;
        item.wornImage = AddImage((Hud::Image)17, FVec2(left - 5.0f, centreY + 13.0f), -1, TRANSITION_FADE);
        item.wornText = AddImage((Hud::Image)18, item.wornImage->GetPosition(), -1, TRANSITION_FADE);
        if (costume == COSTUME_AVIATOR) {
            w = AddImage((Hud::Image)74, FVec2(right, costY), -1, TRANSITION_FADE);
            w->SetScale(0.32f);
            item.costImage = w;
            item.nameId = 0x21d;
        } else if (costume == COSTUME_WOLF) {
            w = AddImage((Hud::Image)75, FVec2(right, costY), -1, TRANSITION_FADE);
            w->SetScale(0.32f);
            item.costImage = w;
            item.nameId = 0x2a0;
        } else if (costume == COSTUME_SANTA) {
            item.costImage = AddImage((Hud::Image)0, FVec2(right, costY), -1, TRANSITION_FADE);
            item.nameId = 0x265;
        } else if (costume == COSTUME_OWL) {
            item.costImage = AddImage((Hud::Image)76, FVec2(right, costY), -1, TRANSITION_FADE);
            item.nameId = 0x27b;
        } else {
            item.costImage = AddImage((Hud::Image)65, FVec2(right, costY), -1, TRANSITION_FADE);
        }
        item.unknown2c = 2;

        w = AddText(FVec2(right - 45.0f, costY), 1.0f, -1, TRANSITION_FADE);
        w->SetAnchor(ANCHOR_RELATIVE_X);
        w->SetFont(10);
        w->textPlacement = TEXT_CENTRE;
        w->textOffset.x = -6.0f;
        w->textColour = COLOUR_WHITE;
        w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
        w->align = ALIGN_RIGHT | ALIGN_CENTRE_Y;
        item.costText = w;
        w = AddBox(FVec2(centreX + 92.0f, costY), FVec2(100.0f, 30.0f), "", TRANSITION_FADE);
        w->SetBorder((Hud::Image)7);
        w->SetAnchor(ANCHOR_RELATIVE_X);
        w->align = ALIGN_RIGHT | ALIGN_CENTRE_Y;
        item.costBox = w;
        if (costume == COSTUME_AVIATOR || costume == COSTUME_OWL) {
            w->colour = TOKEN_COLOUR;
            item.costText->textColour = TOKEN_COLOUR;
        } else if (costume == COSTUME_WOLF) {
            w->colour = TOKEN_COLOUR;
            item.costText->textColour = TOKEN_COLOUR;
        }
        w = AddText(FVec2(0.0f, 0.0f), 1.0f, -1, TRANSITION_FADE);
        w->SetFont(6);
        w->align = ALIGN_CENTRE;
        w->SetTextAlign(ALIGN_CENTRE_Y);
        w->textPlacement = TEXT_CENTRE;
        w->SetAnchor(ANCHOR_RELATIVE_X);
        item.boostText = w;

        if (costume == COSTUME_SANTA) {
            w = AddText(FVec2(centreX + 135.0f, y + 36.0f), 1.0f, 0x26a, TRANSITION_FADE);
            w->SetRotation(32.0f);
            w->align = ALIGN_CENTRE;
            w->SetTextAlign(ALIGN_CENTRE);
            w->textPlacement = TEXT_CENTRE;
            santaText = w;
            w = AddImage((Hud::Image)96, FVec2(right + 5.0f, y - 1.0f), -1, TRANSITION_FADE);
            w->align = ALIGN_RIGHT;
            w->SetFlag(WIDGET_ADDITIVE);
            santaImage = w;
            w = AddImage((Hud::Image)0x105, FVec2(0.0f, 0.0f), -1, TRANSITION_FADE);
            w->align = ALIGN_CENTRE;
            w->SetAnchor(ANCHOR_RELATIVE_X);
            w->SetScale(1.0f);
            item.boostImage = w;
            w = AddText(FVec2(0.0f, 0.0f), 1.0f, 0x29b, TRANSITION_FADE);
            w->SetFont(16);
            w->SetTextAlign(ALIGN_CENTRE);
            w->SetRotation(-10.0f);
            w->textColour = COLOUR_WHITE;
            item.titleText = w;
            w = AddImage((Hud::Image)122, FVec2(centreX, centreY + 15.0f), -1, TRANSITION_FADE);
        } else {
            w = AddImage((Hud::Image)203, FVec2(0.0f, 0.0f), -1, TRANSITION_FADE);
            w->align = ALIGN_CENTRE;
            w->SetAnchor(ANCHOR_RELATIVE_X);
            w->SetScale(0.9f);
            item.boostImage = w;
            w = AddText(FVec2(0.0f, 0.0f), 1.0f, 0x11b, TRANSITION_FADE);
            w->SetFont(16);
            w->SetTextAlign(ALIGN_CENTRE);
            w->SetRotation(-10.0f);
            w->textColour = COLOUR_WHITE;
            item.titleText = w;
            w = AddImage((Hud::Image)122, FVec2(centreX, centreY + 25.0f), -1, TRANSITION_FADE);
        }

        w->align = ALIGN_CENTRE;
        item.ribbon = w;
        MoveToTop(item.titleText);
        item.picturePosition = FVec2(centreX - 111.0f, centreY);
        w = AddImage((Hud::Image)176, item.picturePosition, -1, TRANSITION_FADE);
        w->SetAnchor(ANCHOR_RELATIVE_X);
        item.picture = w;
        w->SetImage((Hud::Image)(costume + 176));
        w = AddBox(FVec2(centreX - 166.5f, item.costText->position.y + 5.0f), FVec2(150.0f, 40.0f), "", TRANSITION_FADE);
        w->SetBorder((Hud::Image)121);
        w->SetAnchor(ANCHOR_RELATIVE_X | ANCHOR_RELATIVE_WIDTH);
        w->SetTextAlign(ALIGN_CENTRE);
        w->SetText(0x115);
        w->align = ALIGN_CENTRE_Y;
        w->textPlacement = TEXT_CENTRE;
        item.saleBox = w;
        w = AddBox(FVec2(left, y), FVec2(368.0f, 198.0f), 0, TRANSITION_FADE);
        w->SetAnchor(ANCHOR_RELATIVE_X);
        w->SetBorder((Hud::Image)10);
        w->colour = Colour(COLOUR_ITEM);
        w->SetFlag(WIDGET_TOUCH_BOX);
        w->SetFlag(WIDGET_BUTTON);
        item.back = w;
        w = AddImage((Hud::Image)15, FVec2(centreX, centreY), -1, TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        w->SetVisible(false);
        item.soldImage = w;
        MoveToTop(item.ribbon);
        if (i == 0) {
            item.ribbon->SetImage((Hud::Image)0);
            item.boostText->SetImage((Hud::Image)0);
            items[0].boostImage->SetImage((Hud::Image)0);
            item.titleText->SetText(-1);
        }
        y += 204.0f;
    }

    for (u32 i = 0; i < COSTUME_COUNT; i++) {
        if (i != 0)
            slider->AddSliderItem(items[i].ribbon);
        slider->AddSliderItem(items[i].soldImage);
        slider->AddSliderItem(items[i].costText);
        slider->AddSliderItem(items[i].costBox);
        slider->AddSliderItem(items[i].costImage);
        slider->AddSliderItem(items[i].picture);
        slider->AddSliderItem(items[i].titleText);
        slider->AddSliderItem(items[i].saleBox);
        slider->AddSliderItem(items[i].back);
        slider->AddSliderItem(items[i].boostImage);
        slider->AddSliderItem(items[i].boostText);
    }
    slider->AddSliderItem(santaText);
    slider->AddSliderItem(santaImage);
    w = AddBox(FVec2(-1000.0f, -1000.0f), FVec2(items[0].back->size.x - 16.0f - 4.0f, items[0].back->size.y - 16.0f), 0, TRANSITION_FADE);
    w->SetAnchor(ANCHOR_RELATIVE_X);
    w->SetBorder((Hud::Image)8);
    w->align = ALIGN_CENTRE;
    w->SetVisible(false);
    pressedBox = w;
    slider->AddSliderItem(w);

    slider->pageOffset = FVec2((1 - slider->pageCountX) * slider->pageSize.x, 141.0f);
    slider->SetScroll(FVec2(slider->pageOffset.x + slider->pageSize.x * slider->pageCountX, 0));
    purchaseKind = BUY_NOTHING;
    arrowAngle = 0;
    retryPurchase = false;
    bubblesBought = false;
    storeStep = STORE_NONE;
    product = 0;
    strcpy(name, "shopcostumes");
    unknown1c99 = false;
}

}
