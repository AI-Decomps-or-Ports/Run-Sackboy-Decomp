#pragma once
#define MENU_REAL_STICKER_BOOK
#include "MenuNagPage.h"
#include "MenuPurchase.h"

namespace Resource {
void NetRequestVoucherEnd();
bool NetRequestVoucherBegin(const char* deviceId, const char* voucher);
bool NetRequestVoucherSucceeded();
bool NetRequestVoucherFailed();
const char* NetRequestGetVoucherData(u32& outSize);
const char* GetUniqueDeviceID();
void PSNSignin();
u32 PSNGetLoginState();
void PSNSetLoginState(u32 state);
}

namespace AppMain { extern u32 g_VoucherIdx; }

namespace Menu {

/** What a full set of stickers gives. */
struct StickerAward {
    enum Kind { BUBBLES, HEARTS };
    int kind;
    int amount;
};

inline const StickerAward& GetStickerAward(int set) {
    static const StickerAward _StickerAward[] = {
        {StickerAward::HEARTS, 2}, {StickerAward::BUBBLES, 500}, {StickerAward::BUBBLES, 750}, {StickerAward::BUBBLES, 1000},
        {StickerAward::HEARTS, 3}, {StickerAward::BUBBLES, 1250}, {StickerAward::BUBBLES, 1500}, {StickerAward::BUBBLES, 1750},
        {StickerAward::HEARTS, 4}, {StickerAward::BUBBLES, 2000}, {StickerAward::BUBBLES, 2250}, {StickerAward::BUBBLES, 2500},
        {StickerAward::HEARTS, 5}, {StickerAward::BUBBLES, 3000}, {StickerAward::BUBBLES, 4000}, {StickerAward::BUBBLES, 5000},
    };
    return _StickerAward[set];
}

/** All stickers of the player, a row for each set of four. A full set gives bubbles or hearts; the four sets of special
    stickers gave a voucher for the PlayStation Store instead. */
struct StickerBook : Page {
    enum { ROW_COUNT = 16, SPECIAL_ROW_COUNT = 4, STICKERS_PER_ROW = 4 };

    /** Fetches the code of a voucher from Sony's server and shows how that goes. */
    struct VoucherRedeem {
        enum Fade { FADE_NONE, FADE_IN, FADE_OUT };
        enum State { STATE_DONE, STATE_WAITING, STATE_FAILED };

        Widget* shadeImage;          /* 0x0, over the whole screen */
        Widget* titleText;           /* 0x4 */
        Widget* messageText;         /* 0x8 */
        float fade;                  /* 0xc */
        int fading;                  /* 0x10, Fade */
        bool visible;                /* 0x14 */
        int state;                   /* 0x18, State */
        float messageTime;           /* 0x1c: how long the result has been shown */
        float waitTime;              /* 0x20 */
        u32 voucher;                 /* 0x24: number of the special set */
        bool requested[13];          /* 0x28 */

        VoucherRedeem() : fade(0), fading(FADE_NONE), visible(false) {}
        void Init(Page* page);
        /** Returns whether there is nothing to wait for. */
        bool OnVoucherUpdate(float deltaTime);
        void RequestVoucher();
        void ApplyFade() {
            shadeImage->colour = (int)(fade * 155.0f) << 24;
            u32 colour = 0xffffff | ((int)(fade * 255.0f) << 24);
            titleText->textColour = colour;
            messageText->textColour = colour;
        }
        void ShowFailure() {
            titleText->SetText(26);
            messageText->SetText(147);
            requested[voucher] = false;
            state = STATE_FAILED;
            Resource::PSNSetLoginState(3);
        }
        void Reset() {
            waitTime = 0;
            messageTime = 0;
            state = STATE_DONE;
            Resource::NetRequestVoucherEnd();
        }
        void SetVisible(bool newVisible) {
            visible = newVisible;
            shadeImage->SetVisible(visible);
            titleText->SetVisible(visible);
            messageText->SetVisible(visible);
        }
    };

    /** A set of four stickers and what it gives. */
    struct StickerRow {
        /** What OnBeginEnter found. */
        enum Status { STATUS_NOTHING, STATUS_NEW_STICKER, STATUS_FULL, STATUS_AWARDED };
        /** While the prize is taken. */
        enum AwardState { AWARD_NONE, AWARD_ANIMATING, AWARD_READY };

        Widget* backImages[5];       /* 0x0: the fifth one belongs to the prize; on special rows it is the button */
        Widget* buttons[5];          /* 0x14: the stickers; the fifth one takes the prize */
        Widget* newImages[4];        /* 0x28: "new" on a sticker */
        Widget* titleText;           /* 0x38 */
        Widget* awardText;           /* 0x3c */
        Widget* amountText;          /* 0x40 */
        Widget* awardImage;          /* 0x44 */
        char amountString[8];        /* 0x48 */
        int count;                   /* 0x50: stickers found */
        float time;                  /* 0x54: for flashing and for taking the prize */
        Page* page;                  /* 0x58 */
        int firstImage;              /* 0x5c: picture of the first sticker of all rows */
        int special;                 /* 0x60: 1 for special stickers */
        int awardState;              /* 0x64, AwardState */
        u32 backsLit;                /* 0x68: while the prize is taken: how many backs have changed */
        int awardTicks;              /* 0x6c */
        float glow[5];               /* 0x70: of the backs; the fifth is not used */
        PopAnim pop;                 /* 0x84 */
        int newAngle;                /* 0x90, in degrees: the "new" pictures pulsate */
        bool hasButton;              /* 0x94 */

        StickerRow() : awardState(AWARD_NONE), newAngle(0) {}
        void Init(Page* newPage, float x, float y, int row, int isSpecial, Hud::Image image);
        void AddItemsToSlider(Widget* slider);
        void OnBeginEnter(int row, int& status);
        int OnUpdate(float deltaTime, int row);
        void OnUpdateNewStickers();
        void SetAward(int row, bool opaque);
    };

    /** A set of special stickers. */
    struct SpecialStickerRow : StickerRow {
        enum { LOGO_COUNT = 4 };
        Widget* logos[LOGO_COUNT];       /* 0x98: of the PlayStation consoles that the voucher is for; the first is not used */
        Widget* logoBackImages[LOGO_COUNT];  /* 0xa8 */

        void Init(Page* newPage, float x, float y, int row, int isSpecial, Hud::Image image);
        void SetLogos(u32 consoles);
        void OnPSNUpdate(float deltaTime);
    };

    VoucherRedeem voucherRedeem;     /* 0x44 */
    Widget* shadeBox;                /* 0x7c: never made visible */
    Widget* backButton;              /* 0x80 */
    Widget* helpButton;              /* 0x84 */
    Widget* titleText;               /* 0x88 */
    Widget* edgeImages[2];           /* 0x8c: upper and lower edge */
    Widget* arrows[2];               /* 0x94: down and up; they show that the book can be scrolled */
    Widget* specialTitleImage;       /* 0x9c */
    Widget* specialTitleText;        /* 0xa0 */
    Widget* specialArrows[2];        /* 0xa4 */
    float arrowFades[2];             /* 0xac */
    float arrowAngle;                /* 0xb4 */
    Widget* decorations[7];          /* 0xb8: stickers and tape at the edges */
    Widget* bottomDecoration;        /* 0xd4 */
    Widget* slider;                  /* 0xd8 */
    StickerRow rows[ROW_COUNT];      /* 0xdc */
    SpecialStickerRow specialRows[SPECIAL_ROW_COUNT];  /* 0xa5c */
    float idleTime;                  /* 0xd3c */
    float idleScroll;                /* 0xd40: 1 or -1 while the book scrolls by itself */
    float specialArrowTime;          /* 0xd44 */
    bool buttonsEnabled;             /* 0xd48 */
    bool unknownD49;                 /* 0xd49 */
    bool unknownD4a;                 /* 0xd4a */
    Purchase purchase;               /* 0xd4c: never shown */
    bool unknownEa8;                 /* 0xea8 */
    bool unknownEa9;                 /* 0xea9 */
    int backgroundHeight;            /* 0xeac: of the picture behind the page, less a line that would show as a seam */

    StickerBook();
    virtual ~StickerBook() {}
    virtual void OnBeginEnter();
    virtual int OnUpdate(float deltaTime);
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer);
    virtual void OnRelease(Widget* widget);
    void InitiatePSNAward(u32 set);
    void SetAllButtonsEnabled(bool enabled);
    void AwardSticker(int set);
};

}
