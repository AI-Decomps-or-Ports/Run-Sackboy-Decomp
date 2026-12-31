#pragma once
#include "MenuShop.h"

/** Text number of a costume's name. */
inline int GetCostumeName(Costume costume) {
    static int name[COSTUME_COUNT] = {253, 254, 255, 256, 257, 258, 259, 260, 261, 540, 612, 634, 671};
    return name[costume];
}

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
    u32 loadingItem;                 /* 0x1c94: the costume that Sackboy is putting on, or at least COSTUME_COUNT */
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

}
