#pragma once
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

const u32 COLOUR_GREY = 0xff565557;
/** Bits of SpecialStickerRow::SetLogos, for each set of special stickers. */
const u32 VOUCHER_CONSOLES[StickerBook::SPECIAL_ROW_COUNT] = {14, 4, 4, 4};

/** Inline because AppMain::InitialiseStep makes the sticker book and calls this as a function that it can see. */
inline StickerBook::StickerBook() {
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    voucherRedeem.Init(this);

    Widget* w = AddText(FVec2(12.0f, 30.0f), 1.0f, 0x14b, TRANSITION_FADE);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_BOTTOM);
    w->textColour = COLOUR_GREY;
    titleText = w;

    w = AddButton((Hud::Image)61, FVec2(width - 37.0f, 32.0f), -1, TRANSITION_FROM_RIGHT, (Hud::Image)62);
    w->align = ALIGN_CENTRE;
    w->textPlacement = TEXT_CENTRE;
    w->SetFlag(WIDGET_BACK_BUTTON);
    w->SetAnchor(ANCHOR_RIGHT);
    w->sound = 2;
    backButton = w;

    w = AddButton((Hud::Image)59, FVec2(70.0f, height), -1, TRANSITION_FADE, (Hud::Image)60);
    w->align = ALIGN_RIGHT | ALIGN_BOTTOM;
    w->SetAnchor(ANCHOR_CENTRE_X);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->sound = 1;
    w->SetScale(0.8f);
    helpButton = w;

    for (int i = 0; i < 2; i++)
        edgeImages[i] = AddImage((Hud::Image)238, FVec2(width, 0), -1, TRANSITION_FADE);
    edgeImages[0]->align = ALIGN_RIGHT;
    edgeImages[1]->SetRotation(180.0f);
    edgeImages[1]->SetPosition(FVec2(0, height));
    edgeImages[1]->align = ALIGN_BOTTOM;

    float left = width * 0.5f - 380.0f;
    float centreY = height * 0.5f;
    float bottom = height - 44.0f;
    for (int i = 0; i < 2; i++) {
        w = AddImage((Hud::Image)189, FVec2(width * 0.5f, i == 0 ? bottom + 18.0f : 26.0f), -1, TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        w->SetRotation(i * 180.0f);
        w->colour = COLOUR_GREY;
        arrows[i] = w;
        arrowFades[i] = 0;
    }

    for (float x = 0; x < width; x += 364.0f) {
        w = AddImage((Hud::Image)113, FVec2(x, 37.0f), -1, TRANSITION_FADE);
        w->colour = COLOUR_GREY;
        w->align = ALIGN_CENTRE_Y;
        w = AddImage((Hud::Image)113, FVec2(x, bottom + 7.0f), -1, TRANSITION_FADE);
        w->colour = COLOUR_GREY;
        w->align = ALIGN_CENTRE_Y;
    }
    for (float x = 0; x < width; x += 213.0f) {
        w = AddImage((Hud::Image)249, FVec2(x, 44.0f), -1, TRANSITION_FADE);
        w->align = ALIGN_BOTTOM;
    }
    w = AddImage((Hud::Image)251, FVec2(0, 34.0f), -1, TRANSITION_FADE);
    w->align = 0;
    w->SetFlag(WIDGET_FIXED_SIZE);
    w->SetSize(FVec2(width, 44.0f));
    for (float x = -100.0f; x < width; x += 213.0f) {
        w = AddImage((Hud::Image)249, FVec2(x, bottom), -1, TRANSITION_FADE);
        w->align = 0;
    }
    w = AddImage((Hud::Image)252, FVec2(0, bottom + 10.0f), -1, TRANSITION_FADE);
    w->align = ALIGN_BOTTOM;
    w->SetFlag(WIDGET_FIXED_SIZE);
    w->SetSize(FVec2(width, 44.0f));

    w = AddSlider(FVec2(0, 42.0f), FVec2(width, bottom));
    w->transition = 0;
    w->SetAnchor(ANCHOR_STRETCH_X | ANCHOR_STRETCH_Y);
    w->SetFlag(WIDGET_SCROLL_X, false);
    w->SetFlag(WIDGET_SCROLL_Y);
    w->SetFlag(WIDGET_SWIPER_X, false);
    w->SetFlag(WIDGET_SWIPER_Y, false);
    w->itemFarScale = 1.0f;
    slider = w;

    float y;
    for (u32 i = 0; i < ROW_COUNT; i++) {
        y = i * 190.0f + 44.0f;
        rows[i].Init(this, left, y, i, 0, (Hud::Image)0x10e);
        rows[i].AddItemsToSlider(slider);
    }
    for (u32 i = 0; i < ROW_COUNT; i++) {
        for (float x = 0; x < width; x += 364.0f) {
            w = AddImage((Hud::Image)113, FVec2(x, i * 190.0f + 44.0f - 76.0f), -1, TRANSITION_FADE);
            w->textColour = COLOUR_GREY;
            w->colour = COLOUR_GREY;
            w->align = 0;
            slider->AddSliderItem(w);
        }
    }

    y += 156.0f;
    w = AddText(FVec2(width * 0.5f, y + 20.0f), 1.0f, 0x1fc, TRANSITION_FADE);
    w->SetFont(16);
    w->SetTextAlign(ALIGN_CENTRE_X | ALIGN_BOTTOM);
    w->textColour = COLOUR_WHITE;
    specialTitleText = w;
    slider->AddSliderItem(specialTitleText);
    float titleWidth = specialTitleText->textSize.x + 80.0f;
    w = AddImage((Hud::Image)0x163, FVec2((width - titleWidth) * 0.5f, y), -1, TRANSITION_FADE);
    w->SetFlag(WIDGET_FIXED_SIZE);
    w->colour = COLOUR_WHITE;
    w->align = ALIGN_RIGHT | ALIGN_CENTRE_Y;
    w->SetSize(FVec2(36.0f, 25.0f));
    specialArrows[0] = w;
    w = AddImage((Hud::Image)0x163, FVec2((width + titleWidth) * 0.5f, y), -1, TRANSITION_FADE);
    w->SetFlag(WIDGET_FIXED_SIZE);
    w->colour = COLOUR_WHITE;
    w->align = ALIGN_CENTRE_Y;
    w->SetSize(FVec2(36.0f, 25.0f));
    specialArrows[1] = w;
    slider->AddSliderItem(specialArrows[0]);
    slider->AddSliderItem(specialArrows[1]);
    w = AddImage(IMAGE_NONE, FVec2(width * 0.5f, y), -1, TRANSITION_FADE);
    w->textColour = COLOUR_WHITE;
    w->textPlacement = TEXT_CENTRE;
    w->align = ALIGN_CENTRE_Y;
    w->SetTextAlign(ALIGN_CENTRE_X | ALIGN_BOTTOM);
    w->SetFont(16);
    specialTitleImage = w;
    slider->AddSliderItem(specialTitleImage);
    for (float x = 0; x < width; x += 213.0f) {
        w = AddImage((Hud::Image)250, FVec2(x, y), -1, TRANSITION_FADE);
        w->align = ALIGN_CENTRE_Y;
        slider->AddSliderItem(w);
    }

    y += 106.0f;
    for (u32 i = 0; i < SPECIAL_ROW_COUNT; i++) {
        SpecialStickerRow& row = specialRows[i];
        row.Init(this, left, y + i * 232.0f, i, 1, (Hud::Image)0x14e);
        Widget* list = slider;
        row.AddItemsToSlider(list);
        for (int logo = 1; logo < SpecialStickerRow::LOGO_COUNT; logo++) {
            list->AddSliderItem(row.logos[logo]);
            list->AddSliderItem(row.logoBackImages[logo]);
        }
        row.SetLogos(VOUCHER_CONSOLES[i]);
    }
    specialRows[0].titleText->SetText(0x1f7);
    specialRows[1].titleText->SetText(0x233);
    specialRows[2].titleText->SetText(0x2ae);
    specialRows[3].titleText->SetText(0x2af);
    y += 148.0f;
    for (int i = 0; i < SPECIAL_ROW_COUNT; i++) {
        for (float x = 0; x < width; x += 364.0f) {
            w = AddImage((Hud::Image)113, FVec2(x, y + i * 232.0f), -1, TRANSITION_FADE);
            w->textColour = COLOUR_GREY;
            w->colour = COLOUR_GREY;
            w->align = 0;
            slider->AddSliderItem(w);
        }
    }

    MoveToTop(edgeImages[1]);
    w = AddImage((Hud::Image)240, FVec2(50.0f, height + 10.0f), -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE_Y;
    w->SetRotation(15.0f);
    decorations[0] = w;
    MoveToTop(w);
    w = AddImage((Hud::Image)241, FVec2(width, 130.0f), -1, TRANSITION_FADE);
    w->align = ALIGN_RIGHT | ALIGN_CENTRE_Y;
    decorations[1] = w;
    w = AddImage((Hud::Image)243, FVec2(width, height), -1, TRANSITION_FADE);
    w->align = ALIGN_RIGHT | ALIGN_BOTTOM;
    decorations[2] = w;
    w = AddImage((Hud::Image)247, FVec2(0, 130.0f), -1, TRANSITION_FADE);
    w->colour = 0x78ffe400;
    w->align = ALIGN_CENTRE;
    w->SetRotation(-5.0f);
    decorations[3] = w;
    w = AddImage((Hud::Image)247, FVec2(width - 12.0f, 130.0f), -1, TRANSITION_FADE);
    w->colour = 0xdcffe400;
    w->align = ALIGN_CENTRE;
    decorations[4] = w;
    w = AddImage((Hud::Image)248, FVec2(width - 20.0f, height + 30.0f), -1, TRANSITION_FADE);
    w->colour = 0xdcffe400;
    w->align = ALIGN_CENTRE;
    decorations[6] = w;
    w = AddImage((Hud::Image)248, FVec2(80.0f, height - 40.0f), -1, TRANSITION_FADE);
    w->colour = 0xff00f6ff;
    w->align = ALIGN_CENTRE_X;
    bottomDecoration = w;
    MoveToTop(w);

    for (FVec2 tile(0, 0); tile.y < height;) {
        AddImage((Hud::Image)244, tile, -1, TRANSITION_FADE)->align = 0;
        tile.x += 213.0f;
        if (tile.x > width) {
            tile.x = 0;
            tile.y += 213.0f;
        }
    }
    specialArrowTime = 0;
    MoveToTop(voucherRedeem.shadeImage);
    MoveToTop(voucherRedeem.titleText);
    MoveToTop(voucherRedeem.messageText);
    MoveToTop(helpButton);

    w = AddBox(FVec2(width * 0.5f, centreY), FVec2(width + 100.0f, height + 100.0f), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)12);
    w->align = ALIGN_CENTRE;
    w->SetVisible(false);
    w->colour = 0;
    shadeBox = w;
    unknownD49 = false;
    MoveToTop(shadeBox);
    unknownEa9 = true;
    backgroundHeight = 0;
    strcpy(name, "stickerbook");
}

}
