#include "MenuStickerBook.h"

#include <math.h>

namespace Menu {

EMIT static StickerBook* CreateStickerBook() { return new StickerBook; }

namespace {
const u32 COLOUR_GREY = 0xff565557;
const u32 COLOUR_DARK_GREY = 0xff484b4b;
const u32 COLOUR_BUTTON = 0xfffda633;
const u32 COLOUR_BUTTON_PRESSED = 0xffff76ff;
const float DEGREES = 6.2831807f / 360.0f;

inline u32 MakeColour(u32 red, u32 green, u32 blue) { return red | (green << 8) | (blue << 16); }

/** Every row has its own colour; they repeat after eight. The alpha is left out. */
inline u32 GetRowColour(int row) {
    u32 colours[] = {
        MakeColour(0x00, 0xa3, 0x88), MakeColour(0xac, 0x77, 0x62), MakeColour(0xeb, 0x65, 0x82), MakeColour(0xf7, 0xb0, 0x48),
        MakeColour(0x06, 0x99, 0xda), MakeColour(0xdf, 0x1d, 0x31), MakeColour(0x8f, 0x20, 0x8e), MakeColour(0x55, 0xb9, 0x49),
        MakeColour(0x00, 0xa3, 0x88), MakeColour(0xac, 0x77, 0x62), MakeColour(0xeb, 0x65, 0x82), MakeColour(0xf7, 0xb0, 0x48),
        MakeColour(0x06, 0x99, 0xda), MakeColour(0xdf, 0x1d, 0x31), MakeColour(0x8f, 0x20, 0x8e), MakeColour(0x55, 0xb9, 0x49),
    };
    return colours[row];
}

/** Bits of SpecialStickerRow::SetLogos, for each set of special stickers. */
const u32 VOUCHER_CONSOLES[StickerBook::SPECIAL_ROW_COUNT] = {14, 4, 4, 4};

inline void SetTextColour(Widget* widget, u32 colour) { widget->textColour = colour; }
inline void SetColour(Widget* widget, u32 colour) { widget->colour = colour; }

inline void ShowVoucherPage() {
    if (!AppMain::g_pNagPage->active && !GetPage(1)) {
        AppMain::g_pNagPage->Setup(NAG_VOUCHER, -1, 0x201, 1, true, 0x203, IMAGE_NONE, 0x1ff, IMAGE_NONE, 0);
        PushPage(AppMain::g_pNagPage, 1, true);
    }
}
/** Explains the sticker book. */
inline void ShowStickerHelp() {
    if (!AppMain::g_pNagPage->active && !GetPage(1)) {
        AppMain::g_pNagPage->Setup(16, 0x14a, -1, 0, false, -1, IMAGE_NONE, 60, IMAGE_NONE, 0);
        PushPage(AppMain::g_pNagPage, 1, true);
    }
}
/** Explains the first prize. */
inline void ShowAwardHelp() {
    if (!AppMain::g_pNagPage->active && !GetPage(1)) {
        AppMain::g_pNagPage->Setup(9, 76, 77, 0, false, -1, IMAGE_NONE, 75, IMAGE_NONE, 0);
        PushPage(AppMain::g_pNagPage, 1, true);
    }
}
}

StickerBook::StickerBook() {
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

    upperEdgeImage = AddImage((Hud::Image)238, FVec2(width, 0), -1, TRANSITION_FADE);
    lowerEdgeImage = AddImage((Hud::Image)238, FVec2(width, 0), -1, TRANSITION_FADE);
    upperEdgeImage->align = ALIGN_RIGHT;
    lowerEdgeImage->SetRotation(180.0f);
    lowerEdgeImage->SetPosition(FVec2(0, height));
    lowerEdgeImage->align = ALIGN_BOTTOM;

    float bottom = height - 44.0f;
    w = AddImage((Hud::Image)189, FVec2(width * 0.5f, bottom + 18.0f), -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    w->SetRotation(0);
    w->colour = COLOUR_GREY;
    downArrow = w;
    downArrowFade = 0;
    w = AddImage((Hud::Image)189, FVec2(width * 0.5f, 26.0f), -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    w->SetRotation(180.0f);
    w->colour = COLOUR_GREY;
    upArrow = w;
    upArrowFade = 0;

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

    float left = width * 0.5f - 380.0f;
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

    MoveToTop(lowerEdgeImage);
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

    float x = 0;
    for (float tileY = 0; tileY < height;) {
        AddImage((Hud::Image)244, FVec2(x, tileY), -1, TRANSITION_FADE)->align = 0;
        x += 213.0f;
        if (x >= width) {
            x = 0;
            tileY += 213.0f;
        }
    }
    specialArrowTime = 0;
    MoveToTop(voucherRedeem.shadeImage);
    MoveToTop(voucherRedeem.titleText);
    MoveToTop(voucherRedeem.messageText);
    MoveToTop(helpButton);

    w = AddBox(FVec2(width * 0.5f, height * 0.5f), FVec2(width + 100.0f, height + 100.0f), "", TRANSITION_FADE);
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

void StickerBook::VoucherRedeem::Init(Page* page) {
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    Widget* w = page->AddImage((Hud::Image)244, FVec2(0, 0), -1, TRANSITION_FADE);
    w->align = 0;
    w->SetFlag(WIDGET_FIXED_SIZE);
    w->SetSize(FVec2(width, height));
    w->colour = 0;
    shadeImage = w;
    w = page->AddText(FVec2(width * 0.5f, height * 0.5f - 65.0f), 1.0f, -1, TRANSITION_FADE);
    w->SetFont(20);
    w->SetTextAlign(ALIGN_CENTRE);
    titleText = w;
    w = page->AddText(FVec2(width * 0.5f, height * 0.5f), 1.0f, -1, TRANSITION_FADE);
    w->SetFont(21);
    w->SetTextAlign(ALIGN_CENTRE);
    messageText = w;
    memset(requested, 0, sizeof(requested));
}

void StickerBook::StickerRow::Init(Page* newPage, float x, float y, int row, int isSpecial, Hud::Image image) {
    page = newPage;
    special = isSpecial;
    firstImage = image;
    Widget* w = page->AddText(FVec2(x - 74.0f, y - 54.0f), 1.0f, 0x150 + row, TRANSITION_FADE);
    w->SetFont(1);
    w->SetTextAlign(ALIGN_CENTRE_Y);
    titleText = w;
    u32 colour = GetRowColour(row) | 0xff000000;
    w->textColour = colour;

    w = page->AddText(FVec2(0, 0), 1.0f, 0x14f, TRANSITION_FADE);
    w->SetFont(15);
    w->SetTextAlign(ALIGN_CENTRE_X | ALIGN_BOTTOM);
    w->SetVisible(false);
    awardText = w;
    w = page->AddText(FVec2(0, 0), 1.0f, -1, TRANSITION_FADE);
    w->SetFont(11);
    w->SetTextAlign(ALIGN_CENTRE_X);
    w->SetVisible(false);
    amountText = w;
    w = page->AddImage(IMAGE_NONE, FVec2(0, 0), -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    awardImage = w;

    y += 35.0f;
    for (u32 i = 0; i < STICKERS_PER_ROW; i++) {
        w = page->AddImage((Hud::Image)190, FVec2(x + i * 160 + 55.0f, y - 56.0f), 0x146, TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        w->textPlacement = TEXT_CENTRE;
        w->SetTextAlign(ALIGN_CENTRE);
        w->SetVisible(false);
        w->SetFont(16);
        w->textOffset.y = 1.0f;
        newImages[i] = w;
    }
    for (u32 i = 0; i < 5; i++) {
        w = page->AddButton((Hud::Image)(row * STICKERS_PER_ROW + i + firstImage), FVec2(x + i * 160, y), -1, TRANSITION_FADE, IMAGE_NONE);
        w->SetEnabled(false);
        w->align = ALIGN_CENTRE;
        w->SetTextAlign(ALIGN_CENTRE);
        w->SetAnchor(ANCHOR_RIGHT);
        w->sound = 1;
        buttons[i] = w;
        w = page->AddImage(i == 4 ? (Hud::Image)245 : (Hud::Image)239, w->GetPosition(), -1, TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        w->colour = colour;
        backImages[i] = w;
    }
    buttons[4]->SetPosition(buttons[4]->position + FVec2(60.0f, 0));
}

void StickerBook::StickerRow::AddItemsToSlider(Widget* slider) {
    for (int i = 0; i < 5; i++) {
        slider->AddSliderItem(backImages[i]);
        slider->AddSliderItem(buttons[i]);
    }
    for (int i = 0; i < STICKERS_PER_ROW; i++)
        slider->AddSliderItem(newImages[i]);
    slider->AddSliderItem(titleText);
    slider->AddSliderItem(awardText);
    slider->AddSliderItem(amountText);
    slider->AddSliderItem(awardImage);
}

void StickerBook::SpecialStickerRow::Init(Page* newPage, float x, float y, int row, int isSpecial, Hud::Image image) {
    Widget* w;
    for (int i = 1; i < LOGO_COUNT; i++) {
        w = newPage->AddImage((Hud::Image)(0x106 + i * 2), FVec2(0, 0), -1, TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        logos[i] = w;
    }
    for (int i = 1; i < LOGO_COUNT; i++) {
        w = newPage->AddImage((Hud::Image)245, FVec2(0, 0), -1, TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        w->SetFlag(WIDGET_FIXED_SIZE);
        w->SetSize(FVec2(210.0f, 56.0f));
        logoBackImages[i] = w;
    }
    StickerRow::Init(newPage, x, y + 36.0f, row, isSpecial, image);

    float titleWidth = titleText->textSize.x;
    float logoX = titleWidth + titleText->position.x + 86.0f;
    logoX = titleWidth + logoX + 86.0f;
    logos[1]->SetPosition(FVec2(logoX + 110.0f, y - 36.0f));
    logos[2]->SetPosition(FVec2(logoX + 220.0f, y - 36.0f));
    logos[3]->SetPosition(FVec2(logoX + 330.0f, y - 36.0f));
    logoX = titleWidth + titleText->position.x + 86.0f;
    logoBackImages[1]->SetPosition(FVec2(logoX + 110.0f + 110.0f, y - 36.0f));
    logoBackImages[2]->SetPosition(FVec2(logoX + 220.0f + 110.0f, y - 36.0f));
    logoBackImages[3]->SetPosition(FVec2(logoX + 330.0f + 110.0f, y - 36.0f));
    titleText->SetY(titleText->position.y - 20.0f);
    newPage->MoveToTop(titleText);
    OnPSNUpdate(0);
}

/** Lights up the consoles that the voucher is for. */
void StickerBook::SpecialStickerRow::SetLogos(u32 consoles) {
    Widget* w = logos[1];
    w->SetImage(consoles & 2 ? (Hud::Image)0x108 : (Hud::Image)0x109);
    w->SetFlag(WIDGET_ADDITIVE, (consoles & 2) != 0);
    w = logos[3];
    w->SetImage(consoles & 4 ? (Hud::Image)0x10a : (Hud::Image)0x10b);
    w->SetFlag(WIDGET_ADDITIVE, (consoles & 4) != 0);
    w = logos[2];
    w->SetImage(consoles & 8 ? (Hud::Image)0x10c : (Hud::Image)0x10d);
    w->SetFlag(WIDGET_ADDITIVE, (consoles & 8) != 0);
}

/** Shows what was found and scrolls to the most important news. */
void StickerBook::OnBeginEnter() {
    AppMain::g_playerState.newSticker = false;
    AppMain::g_playerState.dirty = true;
    arrowAngle = 0;
    voucherRedeem.Reset();

    int fullRow = -1, newRow = -1;
    for (int i = 0; i < ROW_COUNT; i++) {
        int status = StickerRow::STATUS_NOTHING;
        rows[i].OnBeginEnter(i, status);
        if (fullRow == -1 && status == StickerRow::STATUS_FULL)
            fullRow = i;
        if (newRow == -1 && status == StickerRow::STATUS_NEW_STICKER)
            newRow = i;
    }
    int fullSpecialRow = -1, newSpecialRow = -1;
    for (int i = 0; i < SPECIAL_ROW_COUNT; i++) {
        SpecialStickerRow& row = specialRows[i];
        int status = StickerRow::STATUS_NOTHING;
        row.OnBeginEnter(i, status);
        row.backImages[4]->SetX(rows[0].backImages[4]->position.x);
        Widget* w = row.amountText;
        w->SetText(-1);
        w->SetVisible(false);
        w->SetFlag(WIDGET_IMAGE);
        w->colour = COLOUR_DARK_GREY;
        w->SetImage((Hud::Image)122);
        w->SetRotation(-45.0f);
        w->SetPosition(FVec2(rows[0].awardText->position.x + 10.0f, row.awardText->position.y + 32.0f));
        w->SetScale(0.8f);
        w = row.buttons[4];
        w->SetScale(0.8f);
        w->SetImage((Hud::Image)(0x15e + i));
        w->colour = COLOUR_WHITE;
        w->SetVisible(true);
        w->SetEnabled(false);
        w->SetPosition(FVec2(rows[0].buttons[4]->position.x, row.newImages[0]->position.y + 30.0f));
        w = row.awardText;
        w->SetPosition(row.backImages[4]->position + FVec2(0, 50.0f));
        if (status == StickerRow::STATUS_FULL) {
            row.amountText->SetImage(IMAGE_NONE);
            row.buttons[4]->SetText(-1);
            w->SetText(0x1fd);
            w->textColour = COLOUR_WHITE;
            w->SetRotation(0);
            w->SetVisible(true);
        } else {
            int text;
            switch (i) {
                case 1: text = 0x234; break;
                case 2: text = 0x281; break;
                case 3: text = 0x283; break;
                default: text = 0x1f8; break;
            }
            w->SetText(text);
            w->SetRotation(0);
            w->textColour = COLOUR_DARK_GREY;
        }
        w = row.backImages[4];
        w->SetFlag(WIDGET_BUTTON);
        w->SetFlag(WIDGET_TOUCH_BOX);
        w->SetEnabled(status == StickerRow::STATUS_FULL);
        w->SetBorder((Hud::Image)0x165);
        w->colour = COLOUR_WHITE;
        row.hasButton = status == StickerRow::STATUS_FULL;
        if (status == StickerRow::STATUS_FULL) {
            w->SetImage((Hud::Image)206);
            w->SetImage((Hud::Image)207, 1);
            w->colour = COLOUR_BUTTON_PRESSED;
            w->SetFlag(WIDGET_BOX);
            w->SetSize(FVec2(234.0f, 110.0f));
            w->SetY(row.newImages[0]->position.y + 45.0f);
            if (fullSpecialRow == -1 && !AppMain::g_playerState.IsSpecialSetSeen(i)) {
                AppMain::g_playerState.SetSpecialSetSeen(i);
                fullSpecialRow = ROW_COUNT + i;
            }
        } else {
            w->SetFlag(WIDGET_BOX, false);
            w->SetImage((Hud::Image)245);
        }
        if (newSpecialRow == -1 && status == StickerRow::STATUS_NEW_STICKER)
            newSpecialRow = ROW_COUNT + i;
    }
    specialRows[1].buttons[4]->SetPosition(specialRows[1].buttons[4]->position + FVec2(0, -12.0f));
    specialRows[0].awardText->SetPosition(specialRows[0].buttons[4]->position + FVec2(0, 63.0f));
    specialRows[1].awardText->SetPosition(specialRows[1].buttons[4]->position + FVec2(0, 80.0f));
    specialRows[2].awardText->SetPosition(specialRows[2].buttons[4]->position + FVec2(0, 72.0f));
    specialRows[3].awardText->SetPosition(specialRows[3].buttons[4]->position + FVec2(0, 74.0f));

    float scrollY = slider->scrollMax.y;
    float rowHeight = (scrollY - slider->scrollMin.y) / 15.0f;
    if (fullSpecialRow != -1)
        scrollY -= fullSpecialRow * rowHeight + 60.0f;
    else if (newSpecialRow != -1)
        scrollY -= newSpecialRow * rowHeight;
    else if (fullRow != -1)
        scrollY -= fullRow * rowHeight + 60.0f;
    else if (newRow != -1)
        scrollY -= newRow * rowHeight;
    slider->SetScroll(FVec2(slider->scrollMax.x, scrollY));

    idleTime = 0;
    idleScroll = 0;
    buttonsEnabled = true;
    SetAllButtonsEnabled(true);

    Texture* texture = Hud::GetTexture((Hud::Image)244);
    if (texture) {
        SubImage* background = (SubImage*)texture->GetSubImage(Hud::GetTextureImageIndex((Hud::Image)244));
        if (background) {
            if (backgroundHeight == 0)
                backgroundHeight = background->height - 1;
            background->height = backgroundHeight;
        }
    }
    unknownD4a = false;
    unknownEa8 = false;
    specialRows[0].OnPSNUpdate(0);
    specialRows[1].OnPSNUpdate(0);
    specialRows[2].OnPSNUpdate(0);
    specialRows[3].OnPSNUpdate(0);
}

/** After five seconds without a touch the book scrolls up and down by itself. The original has this function in a header:
    its static variable belongs to the whole library. */
__attribute__((used)) inline int StickerBook::OnUpdate(float deltaTime) {
    SetAllButtonsEnabled(voucherRedeem.state == VoucherRedeem::STATE_DONE);
    if (voucherRedeem.OnVoucherUpdate(deltaTime)) {
        if (!scrolling && !pressedWidget && !GetPage(1)) {
            if (!(idleTime >= 5.0f)) {
                idleTime += deltaTime;
                if (idleTime >= 5.0f)
                    idleScroll = -1.0f;
            } else {
                FVec2 scroll = slider->GetScroll();
                scroll.y += idleScroll * deltaTime * 15.0f;
                if (scroll.y > slider->scrollMax.y - 52.0f)
                    idleScroll = -1.0f;
                if (scroll.y < slider->scrollMin.y + 40.0f)
                    idleScroll = 1.0f;
                slider->SetScroll(scroll);
            }
        } else {
            idleTime = 0;
        }
    }

    arrowAngle += 0.1f;
    float pulse = Abs(sinf(arrowAngle) * 0.25f) + 1.0f;
    downArrow->SetScale(pulse);
    upArrow->SetScale(2.25f - pulse);

    float scrollMax = slider->scrollMax.y - 52.0f;
    float scrollMin = slider->scrollMin.y + 40.0f;
    if (!scrolling) {
        FVec2 scroll = slider->GetScroll();
        if (scroll.y > scrollMax) {
            scroll.y -= (scroll.y - scrollMax) * 0.2f + 1.0f;
            slider->SetScroll(scroll);
        } else if (scroll.y < scrollMin) {
            scroll.y += (scrollMin - scroll.y) * 0.2f + 1.0f;
            slider->SetScroll(scroll);
        }
    }
    float scrollY = slider->scroll.y;
    if (scrollMin < scrollY) {
        downArrowFade += 0.075f;
        if (downArrowFade > 1.0f)
            downArrowFade = 1.0f;
    } else {
        downArrowFade -= 0.075f;
        if (downArrowFade < 0)
            downArrowFade = 0;
    }
    downArrow->colour = 0x565557 | ((int)(downArrowFade * 255.0f) << 24);
    if (scrollMax > scrollY) {
        upArrowFade += 0.075f;
        if (upArrowFade > 1.0f)
            upArrowFade = 1.0f;
    } else {
        upArrowFade -= 0.075f;
        if (upArrowFade < 0)
            upArrowFade = 0;
    }
    upArrow->colour = 0x565557 | ((int)(upArrowFade * 255.0f) << 24);

    for (int i = 0; i < ROW_COUNT; i++) {
        if (rows[i].OnUpdate(deltaTime, i) == StickerRow::AWARD_READY) {
            AwardSticker(i);
            if (rows[i].pop.phase == PopAnim::DONE) {
                if (i == 0 && !(AppMain::g_playerState.purchases & PURCHASE_STICKER_AWARD_SEEN)) {
                    ShowAwardHelp();
                    AppMain::g_playerState.purchases |= PURCHASE_STICKER_AWARD_SEEN;
                    AppMain::g_playerState.dirty = true;
                }
                rows[i].awardState = StickerRow::AWARD_NONE;
            }
        }
    }
    specialRows[0].OnPSNUpdate(deltaTime);
    specialRows[1].OnPSNUpdate(deltaTime);
    specialRows[2].OnPSNUpdate(deltaTime);
    specialRows[3].OnPSNUpdate(deltaTime);

    if (buttonsEnabled)
        specialArrowTime += deltaTime;
    static float fOrigPosY = specialArrows[0]->GetPosition().y;
    float arrowY = fOrigPosY + sinf(specialArrowTime * 3.0f) * 8.0f;
    specialArrows[0]->SetY(arrowY);
    specialArrows[1]->SetY(arrowY);

    if (!(AppMain::g_playerState.progress & PROGRESS_STICKERS_SEEN)) {
        AppMain::g_playerState.progress |= PROGRESS_STICKERS_SEEN;
        AppMain::g_playerState.dirty = true;
        AppMain::g_playerState.SaveState();
        ShowStickerHelp();
    }
    return 0;
}

void StickerBook::RenderFramePostMenu2D(PrimitiveBuffer* buffer) {
    if (voucherRedeem.state == VoucherRedeem::STATE_WAITING)
        AppMain::RenderLoadingTexture(FVec2(AppMain::GetLogicalWidth() * 0.5f, voucherRedeem.titleText->position.y - 54.0f), 32.0f);
    if (GetPage(1) && AppMain::GetPoppit())
        AppMain::GetPoppit()->Render(AppMain::g_pPrimBuffer);
}

void StickerBook::OnRelease(Widget* widget) {
    idleTime = 0;
    if (widget == backButton) {
        Flush(false, 0);
        Flush(false, 1);
        AppMain::StartTransition();
        AppMain::g_pPendingScreen = AppMain::g_pGame;
        AppMain::g_bScreenChangeRequested = true;
        return;
    }
    if (widget == helpButton) {
        ShowStickerHelp();
        return;
    }
    for (u32 i = 0; i < ROW_COUNT; i++) {
        if (widget == rows[i].buttons[4]) {
            if (!AppMain::g_playerState.IsSetAwarded(i)) {
                AppMain::g_playerState.stats[87] = 0;
                AppMain::g_playerState.dirty = true;
                rows[i].time = 0;
                rows[i].awardState = StickerRow::AWARD_ANIMATING;
                rows[i].backsLit = 0;
                rows[i].awardTicks = 0;
                widget->SetEnabled(false);
                rows[i].hasButton = false;
                for (int back = 0; back < 5; back++)
                    rows[i].glow[back] = 0;
                AudioFX::Play((AudioFX::ID)14, 1.0f, 1.0f, false, false);
            }
            return;
        }
    }
    for (u32 i = 0; i < SPECIAL_ROW_COUNT; i++) {
        if (widget == specialRows[i].backImages[4]) {
            InitiatePSNAward(i);
            return;
        }
    }
}

/** Shows the code of the voucher, or asks Sony's server for it first. */
void StickerBook::InitiatePSNAward(u32 set) {
    voucherRedeem.voucher = set;
    if (AppMain::g_playerState.vouchers[set][0]) {
        AppMain::g_VoucherIdx = set;
        ShowVoucherPage();
    } else if (Resource::IsInternetAvailable()) {
        voucherRedeem.state = VoucherRedeem::STATE_WAITING;
        if (!voucherRedeem.requested[set]) {
            Resource::PSNSignin();
            voucherRedeem.titleText->SetText(0x239);
            voucherRedeem.messageText->SetText(146);
            voucherRedeem.SetVisible(true);
            voucherRedeem.fading = VoucherRedeem::FADE_IN;
        }
    } else {
        voucherRedeem.Reset();
        Resource::ShowSystemNoInternet();
    }
}

void StickerBook::SetAllButtonsEnabled(bool enabled) {
    if (enabled != buttonsEnabled) {
        buttonsEnabled = enabled;
        backButton->SetEnabled(buttonsEnabled);
        helpButton->SetEnabled(buttonsEnabled);
        for (int i = 0; i < ROW_COUNT; i++) {
            if (rows[i].hasButton)
                rows[i].buttons[4]->SetEnabled(buttonsEnabled);
        }
        for (int i = 0; i < SPECIAL_ROW_COUNT; i++) {
            if (specialRows[i].hasButton)
                specialRows[i].backImages[4]->SetEnabled(buttonsEnabled);
        }
    }
    slider->SetEnabled(buttonsEnabled);
}

bool StickerBook::VoucherRedeem::OnVoucherUpdate(float deltaTime) {
    if (visible) {
        if (fading == FADE_IN) {
            fade += deltaTime * 5.0f;
            if (fade > 1.0f) {
                fade = 1.0f;
                fading = FADE_NONE;
            }
            ApplyFade();
        } else if (fading == FADE_OUT) {
            fade -= deltaTime * 5.0f;
            if (fade < 0) {
                fade = 0;
                fading = FADE_NONE;
            }
            ApplyFade();
        }
    }
    if (state == STATE_DONE) {
        if (fade > 0)
            fading = FADE_OUT;
        return true;
    }

    u32 login = Resource::PSNGetLoginState();
    if (login == 6) {
        RequestVoucher();
        if (Resource::PSNGetLoginState() == 6)
            Resource::PSNSetLoginState(1);
    } else if (login == 3 || login == 4) {
        messageTime += 1.0f / 60.0f;
        if (messageTime > 2.0f)
            Reset();
        return false;
    } else {
        waitTime += 1.0f / 60.0f;
        if (waitTime > 29.0f)
            Reset();
    }
    if (requested[voucher]) {
        if (Resource::NetRequestVoucherSucceeded()) {
            u32 size = 0;
            const char* code = strstr(Resource::NetRequestGetVoucherData(size), "\"voucher\":\"");
            if (code) {
                code += 11;
                int length = 0;
                do {
                    AppMain::g_playerState.vouchers[voucher][length] = code[length];
                    length++;
                } while (code[length] != '"' && length < 32);
                if (length < 32)
                    AppMain::g_playerState.vouchers[voucher][length] = 0;
                AppMain::g_VoucherIdx = voucher;
                ShowVoucherPage();
                AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)5, GameConfig::GetAnalyticsReportCode());
                AppMain::g_analytics.SendCustomDimension((AnalyticsTracker)1, (AnalyticsDimensions)3, "Shoppit");
                char label[64];
                sprintf(label, "Voucher %u", voucher);
                AppMain::g_analytics.SendEvent((AnalyticsTracker)1, "Voucher", "Claimed", label, 1);
                requested[voucher] = false;
                Reset();
            } else {
                ShowFailure();
            }
        } else if (Resource::NetRequestVoucherFailed()) {
            ShowFailure();
        }
    }
    return false;
}

/** Returns AwardState. While the prize is taken the backs light up one after another and then shine in waves. */
int StickerBook::StickerRow::OnUpdate(float deltaTime, int row) {
    pop.Update(deltaTime);
    OnUpdateNewStickers();
    if (awardState == AWARD_ANIMATING) {
        float fade = time * -2.0f + 1.0f;
        if (backsLit < 4 && awardTicks % 5 == 0)
            backImages[backsLit++]->SetImage((Hud::Image)246);
        if (backsLit == 4) {
            float elapsed = time;
            u32 done = 0;
            for (u32 i = 0; i < 4; i++) {
                float shine = Abs(sinf(i * 20 * DEGREES + (time * -2.0f + 1.0f)));
                if (elapsed > 1.35f && glow[i] > 0.95f) {
                    glow[i] = 1.0f;
                    done++;
                } else {
                    glow[i] = shine;
                }
                SetColour(backImages[i], GetRowColour(row) | ((int)(glow[i] * 255.0f) << 24));
            }
            if (elapsed > 1.35f && done >= 4)
                awardState = AWARD_READY;
        }
        u32 alpha = fade < 0 ? 0 : (int)(fade * 255.0f) << 24;
        buttons[4]->textColour = alpha | 0xffffff;
        buttons[4]->colour = alpha | 0xff76ff;
        time += deltaTime;
        awardTicks++;
    }
    buttons[4]->SetScale(pop.scale);
    awardText->SetScale(pop.scale);
    amountText->SetScale(pop.scale);
    awardImage->SetScale(pop.scale * 0.5f);
    if (awardState == AWARD_NONE && count == STICKERS_PER_ROW && !AppMain::g_playerState.IsSetAwarded(row)) {
        time += deltaTime;
        if (time < 0.1f) {
            buttons[4]->SetImage((Hud::Image)207);
            buttons[4]->SetImage((Hud::Image)207, 1);
        } else {
            buttons[4]->SetImage((Hud::Image)206);
            buttons[4]->SetImage((Hud::Image)206, 1);
        }
        if (time >= 0.2f)
            time = 0;
        Widget* w = buttons[4];
        if (page->pressedWidget == w) {
            w->textColour = COLOUR_WHITE;
            w->colour = COLOUR_BUTTON_PRESSED;
        } else {
            w->colour = COLOUR_BUTTON;
        }
    }
    return awardState;
}

/** Hands out the prize of a full set, once. */
void StickerBook::AwardSticker(int set) {
    if (AppMain::g_playerState.IsSetAwarded(set))
        return;
    AppMain::g_playerState.SetSetAwarded(set);
    rows[set].SetAward(set, true);
    const StickerAward& award = GetStickerAward(set);
    if (award.kind == StickerAward::BUBBLES) {
        AppMain::g_playerState.AddBubbles(award.amount);
    } else if (award.kind == StickerAward::HEARTS) {
        AppMain::g_playerState.hearts += award.amount;
        AppMain::g_playerState.dirty = true;
    }
    rows[set].pop = PopAnim();
    rows[set].pop.scale = 12.0f * (1.0f / 60.0f);
    rows[set].buttons[4]->SetScale(rows[set].pop.scale);
    rows[set].awardText->SetScale(rows[set].pop.scale);
    rows[set].amountText->SetScale(rows[set].pop.scale);
    rows[set].awardImage->SetScale(rows[set].pop.scale * 0.5f);
    AppMain::g_playerState.SaveState();
}

/** Lets the button of a full set flash. */
void StickerBook::SpecialStickerRow::OnPSNUpdate(float deltaTime) {
    OnUpdateNewStickers();
    if (count == STICKERS_PER_ROW) {
        time += deltaTime;
        if (time < 0.1f) {
            backImages[4]->SetImage((Hud::Image)207);
            backImages[4]->SetImage((Hud::Image)207, 1);
        } else {
            backImages[4]->SetImage((Hud::Image)206);
            backImages[4]->SetImage((Hud::Image)206, 1);
        }
        if (time >= 0.2f)
            time = 0;
        Widget* w = backImages[4];
        if (page->pressedWidget == w) {
            w->textColour = COLOUR_WHITE;
            w->colour = COLOUR_BUTTON_PRESSED;
        } else {
            w->colour = COLOUR_BUTTON;
        }
    }
}

void StickerBook::StickerRow::OnUpdateNewStickers() {
    float pulse = sinf(newAngle * DEGREES) * 0.1f + 1.0f;
    newAngle = (newAngle + 10) % 360;
    newImages[0]->SetScale(1.0f);
    newImages[0]->SetTextScale(1.0f);
    float textScale = 1.0f;
    if (newImages[0]->textSize.x - 44.0f > 0)
        textScale = 44.0f / newImages[0]->textSize.x;
    for (int i = 0; i < STICKERS_PER_ROW; i++) {
        if (newImages[i]->flags & WIDGET_VISIBLE) {
            newImages[i]->SetTextScale(textScale);
            newImages[i]->SetScale(pulse);
        }
    }
}

/** Shows the prize instead of the button. */
void StickerBook::StickerRow::SetAward(int row, bool opaque) {
    float imageOffset = 0;
    if (GetStickerAward(row).kind == StickerAward::BUBBLES) {
        AppMain::FormatKNumberString(GetStickerAward(row).amount, amountString);
        awardImage->SetImage((Hud::Image)39);
        imageOffset = 8.0f;
    } else if (GetStickerAward(row).kind == StickerAward::HEARTS) {
        AppMain::FormatKNumberString(GetStickerAward(row).amount, amountString);
        awardImage->SetImage((Hud::Image)116);
        imageOffset = 18.0f;
    }
    SetTextColour(amountText, GetRowColour(row) | 0xff000000);
    amountText->SetPosition(buttons[4]->position + FVec2(0, 5.0f));
    amountText->SetText(amountString);
    amountText->SetFont(12);
    amountText->SetVisible(true);
    awardImage->SetVisible(true);
    awardText->SetPosition(amountText->position + FVec2(0, -31.0f));
    awardText->SetVisible(true);
    SetTextColour(awardText, GetRowColour(row) | (opaque ? 0xff000000 : 0));
    if (!(AppMain::g_playerState.flags & FLAG_STICKER_AWARD_SHOWN)) {
        AppMain::g_playerState.flags |= FLAG_STICKER_AWARD_SHOWN;
        AppMain::g_playerState.dirty = true;
        AppMain::g_playerState.SaveState();
    }
    awardText->SetText(0x14f);
    FVec2 position = amountText->GetPosition();
    amountText->SetPosition(position + FVec2(0, imageOffset));
    awardImage->SetPosition(FVec2(position.x, position.y - 10.0f));
    awardImage->SetScale(0.5f);
    buttons[4]->SetScale(1.0f);
    buttons[4]->SetText(-1);
    buttons[4]->SetEnabled(false);
    buttons[4]->SetImage((Hud::Image)242);
    SetColour(buttons[4], GetRowColour(row) | 0xff000000);
    buttons[4]->SetFlag(WIDGET_TOUCH_BOX, false);
    buttons[4]->textColour = COLOUR_GREY;
    buttons[4]->SetFont(16);
    for (int i = 0; i < STICKERS_PER_ROW; i++)
        backImages[i]->SetImage((Hud::Image)246);
    time = 0;
}

void StickerBook::VoucherRedeem::RequestVoucher() {
    if (!requested[voucher]) {
        char name[16];
        sprintf(name, "Voucher%u", voucher + 1);
        if (Resource::NetRequestVoucherBegin(Resource::GetUniqueDeviceID(), name))
            requested[voucher] = true;
        else
            ShowFailure();
    }
}

/** Shows which stickers the player has. */
void StickerBook::StickerRow::OnBeginEnter(int row, int& status) {
    status = STATUS_NOTHING;
    pop.scale = 1.0f;
    pop.speed = 2.4f;
    pop.phase = PopAnim::DONE;
    buttons[4]->SetText(-1);
    buttons[4]->SetImage(IMAGE_NONE);
    awardText->SetPosition(buttons[4]->position + FVec2(0, -1.0f));
    amountText->SetPosition(buttons[4]->position + FVec2(0, 1.0f));
    amountText->SetFont(11);
    backImages[4]->SetPosition(buttons[4]->GetPosition());
    backImages[4]->colour = COLOUR_WHITE;
    buttons[4]->SetEnabled(false);
    awardText->SetVisible(false);
    amountText->SetVisible(false);
    awardText->textColour = COLOUR_GREY;
    amountText->textColour = COLOUR_GREY;
    awardState = AWARD_NONE;
    count = 0;
    time = 0;
    awardImage->SetVisible(false);
    newAngle = 0;

    for (u32 i = 0; i < STICKERS_PER_ROW; i++) {
        backImages[i]->SetImage((Hud::Image)239);
        int sticker = row * STICKERS_PER_ROW + i;
        bool seen = true;
        if ((special == 0 && AppMain::g_playerState.HasSticker(sticker)) ||
            (special == 1 && AppMain::g_playerState.HasSpecialSticker(sticker))) {
            count++;
            buttons[i]->SetImage((Hud::Image)(sticker + firstImage));
            buttons[i]->colour = COLOUR_WHITE;
            buttons[i]->SetText(-1);
            buttons[i]->SetRotation(0);
            if (special == 0) {
                if (!AppMain::g_playerState.IsStickerSeen(sticker)) {
                    seen = false;
                    status = STATUS_NEW_STICKER;
                    AppMain::g_playerState.SetStickerSeen(sticker);
                }
            } else if (special == 1) {
                if (!AppMain::g_playerState.IsSpecialStickerSeen(sticker)) {
                    seen = false;
                    status = STATUS_NEW_STICKER;
                    AppMain::g_playerState.SetSpecialStickerSeen(sticker);
                }
                backImages[i]->SetImage((Hud::Image)246);
            }
        } else {
            buttons[i]->SetImage((Hud::Image)(sticker + firstImage));
            buttons[i]->SetText(-1);
            buttons[i]->colour = 0x32000000;
        }
        newImages[i]->SetScale(1.0f - i * 0.1f);
        newImages[i]->SetVisible(!seen);
    }

    bool full = false;
    if (count == STICKERS_PER_ROW) {
        buttons[4]->textOffset.y = -68.0f;
        if (special == 0 && AppMain::g_playerState.IsSetAwarded(row)) {
            SetAward(row, true);
            status = STATUS_AWARDED;
        } else {
            buttons[4]->SetText(0x14c);
            buttons[4]->SetFont(16);
            buttons[4]->SetScale(0.8f);
            buttons[4]->SetEnabled(true);
            buttons[4]->SetFlag(WIDGET_TOUCH_BOX);
            buttons[4]->SetImage((Hud::Image)206);
            buttons[4]->colour = COLOUR_BUTTON;
            buttons[4]->SetImage((Hud::Image)207, 1);
            buttons[4]->textColour = COLOUR_WHITE;
            buttons[4]->colour = COLOUR_BUTTON_PRESSED;
            awardText->SetVisible(false);
            amountText->SetVisible(false);
            status = STATUS_FULL;
            full = true;
        }
    } else {
        buttons[4]->SetImage(IMAGE_NONE, 1);
        sprintf(amountString, "%d/4", count);
        amountText->SetText(amountString);
        awardText->SetText(0x14e);
        awardText->SetVisible(true);
        amountText->SetVisible(true);
        SetTextColour(awardText, GetRowColour(row) | 0xff000000);
        SetTextColour(amountText, GetRowColour(row) | 0xff000000);
        amountText->SetFont(15);
    }
    hasButton = full;
}

}
