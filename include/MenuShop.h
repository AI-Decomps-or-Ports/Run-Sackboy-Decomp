#pragma once
#include "AppMainBase.h"
#include "Game.h"
#include "Locale.h"
#include "MenuConfirmPurchase.h"
#include "MenuDisplayOffer.h"
#include "MenuLuckyChest.h"
#include "MenuLuckyChestInfo.h"
#include "MenuNagPage.h"
#include "MenuParts.h"
#include "MenuPurchase.h"
#include "ShopKinds.h"

extern float g_feCameraOffset;  /* of the main menu, moved by dragging in the shop */

namespace Resource {
const char* IapGetProductPriceString(int product);
int IapGetProductCount();
bool AdvertIsReady(int zone);
void AdvertShowAdvert(int zone);
bool AdvertGetReward(int zone);
}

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
/** Which upgrade the items show, from the top. */
static const Upgradable UPGRADE_ORDER[3] = {UPGRADE_MAGNET, UPGRADE_JETPACK, UPGRADE_GLIDER};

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
    float arrowAlphas[4];        /* 0x648: in the order of the arrows */
    float arrowAngle;            /* 0x658 */
    char upgradeStrings[3][128]; /* 0x65c */
    char upperLine[32];          /* 0x7dc: a text cut into two lines, not shown anywhere */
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

template <u32 COUNT, bool UNKNOWN_CHOICE, int PAGES>
ShopItems<COUNT, UNKNOWN_CHOICE, PAGES>::ShopItems(Hud::Image image) {
    upperLine[0] = 0;
    lowerLine[0] = 0;
    for (u32 i = 0; i < 4; i++)
        arrowAlphas[i] = 0;

    float halfWidth = AppMain::GetLogicalWidth() * 0.5f;
    float y = AppMain::GetLogicalHeight() * 0.5f;
    float screenWidth = AppMain::GetLogicalWidth();
    float screenHeight = AppMain::GetLogicalHeight();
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

    float centreX = screenWidth - 232.0f;
    float bottom = screenHeight - 64.0f;
    w = AddText(FVec2(centreX - 184.0f + 8.0f, 54.0f), 1.0f, 179, TRANSITION_FADE);
    w->SetFont(12);
    titleText = w;
    AddImage((Hud::Image)112, FVec2(centreX, 110.0f), -1, TRANSITION_FADE);
    AddImage((Hud::Image)113, FVec2(centreX, 115.0f), -1, TRANSITION_FADE);
    AddImage((Hud::Image)112, FVec2(centreX, bottom), -1, TRANSITION_FADE);
    w = AddButton((Hud::Image)61, FVec2(screenWidth - 26.0f, 26.0f), -1, TRANSITION_FADE, (Hud::Image)0);
    w->SetImage((Hud::Image)62, 1);
    w->SetAnchor(ANCHOR_RIGHT);
    w->SetFlag(WIDGET_BACK_BUTTON);
    w->sound = 2;
    backButton = w;
    stash.Init(this, 10.0f, 0.0f, 0);

    for (u32 i = 0; i < 2; i++) {
        w = AddImage((Hud::Image)196, FVec2(0.0f, 0.0f), -1, TRANSITION_FADE);
        w->transition = 0;
        w->SetFont(21);
        w->textPlacement = TEXT_CENTRE;
        w->SetTextAlign(ALIGN_CENTRE);
        w->align = ALIGN_CENTRE;
        chestCounts[i] = w;
    }

    float usedWidth = halfWidth * 0.8f;
    float right = (screenWidth - usedWidth) * 0.5f + 384.0f;
    float itemWidth = (960.0f - usedWidth) * 0.5f - 50.0f;
    for (u32 i = 0; i < COUNT; i++) {
        ShopItem& item = items[i];
        item.hasCost = true;
        item.visible = true;

        w = AddImage(image, FVec2(right - (itemWidth - 100.0f), y + 100.0f), -1, TRANSITION_FADE);
        w->transition = 0;
        w->SetAnchor(ANCHOR_RELATIVE_X | ANCHOR_RELATIVE_WIDTH);
        w->align = ALIGN_CENTRE;
        w->SetFont(15);
        w->textPlacement = TEXT_CENTRE;
        w->SetTextAlign(ALIGN_RIGHT);
        w->textOffset = FVec2(-5.0f, 54.0f);
        item.image = w;

        w = AddText(FVec2(right - (itemWidth - 150.0f), y + 100.0f), 1.0f, "Item description", TRANSITION_FADE);
        w->SetFont(19);
        w->transition = 0;
        w->SetAnchor(ANCHOR_RELATIVE_X | ANCHOR_RELATIVE_WIDTH);
        w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
        w->textColour = COLOUR_WHITE;
        item.titleText = w;

        w = AddBox(FVec2(itemWidth - 120.0f + right, y + 100.0f + 4.0f), FVec2(100.0f, 40.0f), "", 0);
        w->SetBorder((Hud::Image)7);
        w->SetAnchor(ANCHOR_RELATIVE_X | ANCHOR_RELATIVE_WIDTH);
        w->SetFlag(WIDGET_TOUCH_BOX);
        w->align = ALIGN_RIGHT | ALIGN_CENTRE_Y;
        item.costBox = w;

        w = AddText(FVec2(itemWidth - 120.0f + right, y + 100.0f + 4.0f), 1.0f, 134, 0);
        w->SetFont(10);
        w->SetAnchor(ANCHOR_RELATIVE_X | ANCHOR_RELATIVE_WIDTH);
        w->textPlacement = TEXT_CENTRE;
        w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
        w->textColour = COLOUR_WHITE;
        item.costText = w;

        w = AddBox(FVec2(right - itemWidth, y), FVec2(100.0f, 30.0f), "", 0);
        w->SetBorder((Hud::Image)121, 15.0f);
        w->SetText(0x166);
        w->textPlacement = TEXT_CENTRE;
        w->SetTextAlign(ALIGN_CENTRE);
        w->align = ALIGN_BOTTOM;
        item.saleBox = w;

        item.ribbon = AddImage((Hud::Image)122, FVec2(right - itemWidth, y), -1, TRANSITION_GROW);

        w = AddBox(FVec2(right - itemWidth, y), FVec2(itemWidth - 60.0f, 200.0f), 0, TRANSITION_FADE);
        w->SetAnchor(ANCHOR_RELATIVE_X);
        w->SetBorder((Hud::Image)10);
        w->SetFlag(WIDGET_TOUCH_BOX);
        w->SetFlag(WIDGET_BUTTON);
        item.back = w;
        w->colour = i >= 7 && i < 13 ? COLOUR_OFFER : COLOUR_ITEM;

        w = AddImage((Hud::Image)15, FVec2((itemWidth - 60.0f) * 0.5f + (right - itemWidth), y + 100.0f), -1, 0);
        w->align = ALIGN_CENTRE;
        w->SetVisible(false);
        item.soldImage = w;
        MoveToTop(item.titleText);
        y += 200.0f;
    }

    for (u32 i = 0; i < 5; i++)
        bubbleImages[i] = AddImage((Hud::Image)65, FVec2(itemWidth - 120.0f + right, y + 100.0f + 4.0f), -1, TRANSITION_FADE);
    for (u32 i = 0; i < 3; i++) {
        w = AddText(FVec2(0.0f, 0.0f), 1.0f, 0x13e, 0);
        w->SetFont(15);
        w->SetRotation(-10.0f);
        w->align = ALIGN_CENTRE;
        w->SetTextAlign(ALIGN_CENTRE);
        w->textPlacement = TEXT_CENTRE;
        upgradeTexts[i] = w;
        upgradeImages[i] = AddImage((Hud::Image)232, FVec2(500.0f, i * 50.0f), -1, TRANSITION_FADE);
    }

    w = AddSlider(FVec2(centreX - 184.0f, 120.0f), FVec2(centreX + 184.0f, bottom));
    w->transition = 0;
    w->SetAnchor(ANCHOR_STRETCH_X | ANCHOR_STRETCH_Y);
    w->SetFlag(WIDGET_CLAMP_X);
    w->SetFlag(WIDGET_SCROLL_X, false);
    w->SetFlag(WIDGET_SWIPER_X);
    w->SetFlag(WIDGET_SCROLL_Y);
    w->SetFlag(WIDGET_SWIPER_Y, false);
    w->pageThreshold = FVec2(0.2f, 0.2f);
    w->pageSpring = 0.25f;
    w->itemFarScale = 1.0f;
    w->pageCountX = PAGES;
    slider = w;
    for (u32 i = 0; i < COUNT; i++) {
        slider->AddSliderItem(items[i].saleBox);
        slider->AddSliderItem(items[i].ribbon);
        slider->AddSliderItem(items[i].titleText);
        slider->AddSliderItem(items[i].costText);
        slider->AddSliderItem(items[i].costBox);
        slider->AddSliderItem(items[i].image);
        slider->AddSliderItem(items[i].soldImage);
        slider->AddSliderItem(items[i].back);
    }
    for (u32 i = 0; i < 5; i++)
        slider->AddSliderItem(bubbleImages[i]);
    for (u32 i = 0; i < 2; i++)
        slider->AddSliderItem(chestCounts[i]);
    for (u32 i = 0; i < 3; i++) {
        items[i + 13].ribbon->SetImage((Hud::Image)123);
        slider->AddSliderItem(upgradeTexts[i]);
        slider->AddSliderItem(upgradeImages[i]);
    }
    Layout();
    strcpy(name, "shopitems");
}

/** Puts everything in its place: a page for each kind of thing, and in it one item below the other. */
template <u32 COUNT, bool UNKNOWN_CHOICE, int PAGES>
void ShopItems<COUNT, UNKNOWN_CHOICE, PAGES>::Layout() {
    static bool bFirstTime = true;
    const float ROW = 208.0f;
    const float COLUMN = 1.1f;
    float screenWidth = AppMain::GetLogicalWidth();
    FVec2 sliderPosition = slider->GetPosition();
    FVec2 sliderSize = slider->GetSize();
    backButton->SetPosition(FVec2(screenWidth - 16.0f - 37.0f, 50.0f));

    float left = sliderPosition.x;
    float right = left + sliderSize.x;
    float top = sliderPosition.y + ROW;
    float width = right - left;
    float centre = left + ((left + right) * 0.5f - left);
    float x = centre;
    float y = top;
    for (u32 i = 0; i < COUNT; i++) {
        ShopItem& item = items[i];
        item.back->SetSize(FVec2(width, 200.0f));
        item.saleBox->SetScale(1.0f);
        item.back->SetScale(1.0f);
        item.soldImage->SetScale(1.0f);
        item.ribbon->SetScale(1.0f);
        item.titleText->SetScale(1.0f);
        item.image->SetScale(1.0f);
        item.costText->SetScale(1.0f);
        item.costBox->SetScale(1.0f);
        item.saleBox->SetVisible(item.visible);
        item.back->SetVisible(item.visible);
        item.ribbon->SetVisible(item.visible);
        item.titleText->SetVisible(item.visible);
        item.image->SetVisible(item.visible);
        item.costText->SetVisible(item.visible);
        item.costBox->SetVisible(item.visible);
        if (!item.visible)
            continue;
        FVec2 place(width * 0.0f + x, y);
        if (!item.hasCost)
            item.costText->SetVisible(false);
        item.back->align = ALIGN_CENTRE;
        item.image->align = ALIGN_CENTRE;
        item.image->SetTextAlign(ALIGN_CENTRE_Y);
        item.titleText->SetTextAlign(ALIGN_CENTRE);
        item.ribbon->SetPosition(place + FVec2(0, 35.0f));
        item.back->SetPosition(place);
        item.soldImage->SetPosition(item.back->GetPosition());
        item.image->SetPosition(item.back->GetPosition() + FVec2(-100.0f, -12.0f));
        item.costText->SetPosition(item.back->GetPosition() + FVec2(item.back->size.x * 0.5f - 32.0f, item.back->size.y * 0.5f - 34.0f));
        item.costBox->SetPosition(item.back->GetPosition() + FVec2(item.back->size.x * 0.5f - 19.0f, item.back->size.y * 0.5f - 34.0f));
        item.saleBox->SetPosition(FVec2(item.back->position.x - item.back->size.x * 0.5f + 17.0f, item.costBox->position.y + 20.0f));
        if (bFirstTime) {
            item.titleY = y - 16.0f;
            item.titleText->SetPosition(FVec2(item.costText->position.x - 96.0f, y - 16.0f));
        }
        y += ROW;
        switch (i) {
            case 6:
                x = width * COLUMN + centre;
                y = top;
                break;
            case 12:
                x = width * 2.0f * COLUMN + centre;
                y = top;
                break;
            case 15:
                x = width * 3.0f * COLUMN + centre;
                y = top;
                break;
            case 17:
                x = width * 4.0f * COLUMN + centre;
                y = top;
                break;
        }
    }

    for (u32 i = 0; i < 3; i++) {
        ShopItem& item = items[i + 13];
        item.saleBox->SetText(upgradeStrings[i]);
        Widget* w = item.saleBox;
        w->SetWidth(w->textSize.x + 40.0f);
        w->textOffset.x = 4.0f;
        item.titleText->SetFont(7);
        item.titleText->SetScale(0.75f);
        item.back->SetSize(FVec2(width, 200.0f));
        item.back->SetPosition(FVec2(width * 2.0f * COLUMN + centre + 0.0f, top + i * ROW));
        item.costText->SetPosition(item.back->GetPosition() + FVec2(item.back->size.x * 0.5f - 55.0f, item.back->size.y * 0.5f - 20.0f));
        item.costBox->SetPosition(item.back->GetPosition() + FVec2(item.back->size.x * 0.5f - 39.0f, item.back->size.y * 0.5f - 34.0f));
        bubbleImages[i]->SetPosition(item.back->GetPosition() + FVec2(item.back->size.x * 0.5f - 39.0f, item.back->size.y * 0.5f - 34.0f));
        item.titleText->SetPosition(item.back->GetPosition() + FVec2(-40.0f, 48.0f));
        item.saleBox->SetPosition(FVec2(item.back->position.x - item.back->size.x * 0.5f + 17.0f, item.costText->position.y + 7.0f));
        if (i == 2) {
            item.image->SetPosition(item.back->GetPosition() + FVec2(width * -0.5f + 10.0f, -25.0f));
            item.image->align = ALIGN_CENTRE_Y;
        } else {
            float x = 0;
            if (i == 0)
                x = -108.0f;
            else if (i == 1)
                x = -98.0f;
            item.image->SetPosition(item.back->GetPosition() + FVec2(x, -20.0f));
        }
        upgradeImages[i]->SetPosition(item.back->GetPosition() + FVec2(108.0f, -10.0f));
        upgradeTexts[i]->SetPosition(upgradeImages[i]->GetPosition() + FVec2(0.0f, upgradeImages[i]->size.y * -0.5f - 7.0f));
        item.ribbon->SetPosition(item.back->GetPosition() + FVec2(27.0f, 25.0f));
    }

    for (u32 i = 0; i < 2; i++) {
        ShopItem& item = items[i + 16];
        item.titleText->SetFont(15);
        item.back->SetSize(FVec2(width, 200.0f));
        item.back->SetPosition(FVec2(width * 3.0f * COLUMN + centre + 0.0f, top + i * ROW));
        item.image->SetPosition(item.image->GetPosition() + FVec2(4.0f, AppMain::g_playerState.chests[i] ? 0.0f : -12.0f));
        item.costText->SetPosition(item.back->GetPosition() + FVec2(item.back->size.x * 0.5f - 55.0f, item.back->size.y * 0.5f - 20.0f));
        item.titleText->SetPosition(item.back->GetPosition() + FVec2(item.back->size.x * 0.25f, -32.0f));
    }

    for (u32 i = 18; i < 23; i++) {
        items[i].ribbon->SetVisible(false);
        items[i].titleText->SetPosition(items[i].back->GetPosition() + FVec2(items[i].back->size.x * 0.25f - 25.0f, -18.0f));
    }
    items[20].image->SetScale(0.95f);
    items[20].image->SetPosition(items[20].back->GetPosition() + FVec2(-105.0f, -12.0f));
    items[21].image->SetScale(0.95f);
    items[21].image->SetPosition(items[21].back->GetPosition() + FVec2(-105.0f, -12.0f));
    /* What is bought has no price and moves to the middle. */
    if (AppMain::g_playerState.purchases & PURCHASE_MORE_GOODIES) {
        items[20].image->SetY(items[20].back->position.y - 4.0f);
        items[20].titleText->SetY(items[20].back->position.y - 4.0f);
    }
    if (AppMain::g_playerState.purchases & PURCHASE_FREE_BOOSTS) {
        items[21].image->SetY(items[21].back->position.y - 4.0f);
        items[21].titleText->SetY(items[21].back->position.y - 4.0f);
    }
    if (AppMain::g_playerState.purchases & PURCHASE_AUTO_SHIELD) {
        items[22].image->SetY(items[22].back->position.y - 4.0f);
        items[22].titleText->SetY(items[22].back->position.y - 4.0f);
    }

    slider->pageSize = FVec2(width * COLUMN, 500.0f);
    slider->pageOffset = FVec2((1 - slider->pageCountX) * slider->pageSize.x, 32.0f);
    slider->scrollSpeed = FVec2(0, 0);
    slider->UpdateBounds();
    arrowAngle = 0;
    FVec2 position = slider->GetPosition();
    FVec2 size = slider->GetSize();
    upArrow->SetPosition(FVec2(position.x + size.x * 0.5f, position.y - 5.0f));
    downArrow->SetPosition(FVec2(position.x + size.x * 0.5f, size.y + (position.y - 5.0f) + 8.0f));
    position = slider->GetPosition();
    size = slider->GetSize();
    leftArrow->SetPosition(FVec2(position.x - 7.0f, size.y * 0.5f - 12.0f + position.y));
    rightArrow->SetPosition(FVec2(size.x + 14.0f + (position.x - 7.0f), size.y * 0.5f - 12.0f + position.y));
    bFirstTime = false;

    items[0].image->SetPosition(items[0].image->GetPosition() + FVec2(0.0f, -5.0f));
    items[2].image->SetPosition(items[2].image->GetPosition() + FVec2(0.0f, -15.0f));
    items[3].image->SetPosition(items[3].image->GetPosition() + FVec2(0.0f, -7.0f));
    items[4].image->SetPosition(items[4].image->GetPosition() + FVec2(0.0f, -8.0f));
    items[5].image->SetPosition(items[5].image->GetPosition() + FVec2(0.0f, -15.0f));
    items[6].image->SetPosition(items[6].image->GetPosition() + FVec2(0.0f, -2.0f));
    items[7].image->SetPosition(items[7].image->GetPosition() + FVec2(0.0f, -17.0f));
    items[8].image->SetPosition(items[8].image->GetPosition() + FVec2(0.0f, -15.0f));
    items[9].image->SetPosition(items[9].image->GetPosition() + FVec2(0.0f, -6.0f));
    items[10].image->SetPosition(items[10].image->GetPosition() + FVec2(0.0f, -3.0f));
    items[12].image->SetPosition(items[12].image->GetPosition() + FVec2(0.0f, -6.0f));
}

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

template <u32 COUNT, bool UNKNOWN_CHOICE, int PAGES>
void ShopItems<COUNT, UNKNOWN_CHOICE, PAGES>::InitAllDynamicText() {
    char text[32];
    snprintf(text, sizeof text, "%s", GetLoc(28, Resource::GetLocale()));
    /* Cuts the text at the first space or hyphen; the hyphen gets lost. */
    bool upper = true;
    int length = 0;
    for (u32 i = 0; i < sizeof text; i++) {
        char c = text[i];
        if (!upper) {
            lowerLine[length] = c;
        } else if (c == ' ' || c == '-') {
            upperLine[length] = 0;
            length = 0;
            upper = false;
            continue;
        } else {
            upperLine[length] = c;
            lowerLine[length] = c;
        }
        if (!c)
            break;
        length++;
    }
    /* How many seconds the next level adds. ORIGINAL BEHAVIOR: the level is that of the upgrade shown, but the seconds are taken
     * in the order of the pickups. */
    for (u32 i = 0; i < 3; i++) {
        u32 level = AppMain::g_playerState.upgradeLevel[UPGRADE_ORDER[i]];
        int seconds = 0;
        if (level < 5)
            seconds = (int)(AppMain::GetPickupTime(i, level + 1) - AppMain::GetPickupTime(i, level));
        snprintf(upgradeStrings[i], sizeof upgradeStrings[i], GetLoc(0x163, Resource::GetLocale()), seconds);
        ShopItem& item = (items + 13)[i];
        item.saleBox->SetText(upgradeStrings[i]);
        Widget* box = item.saleBox;
        box->SetWidth(box->textSize.x + 40.0f);
        box->textOffset.x = 4.0f;
    }
    InitChestStrings();
    stash.Refresh();
}

/** Shows the price of each lucky chest, or that some are waiting to be opened. */
template <u32 COUNT, bool UNKNOWN_CHOICE, int PAGES>
void ShopItems<COUNT, UNKNOWN_CHOICE, PAGES>::InitChestStrings() {
    for (u32 i = 0; i < 2; i++) {
        int count = AppMain::g_playerState.chests[i];
        bubbleImages[i + 3]->SetVisible(!count);
        MoveToTop(items[i + 16].costText);
        items[i + 16].saleBox->SetVisible(!count);
        if (count) {
            items[i + 16].costText->SetText(0x20e);
            items[i + 16].costBox->SetSize(FVec2(items[i + 16].costText->textSize.x * 1.4, 40.0f));
            items[i + 16].costBox->borderSize = 20.0f;
            items[i + 16].costText->SetTextAlign(ALIGN_CENTRE);
            items[i + 16].costText->align = ALIGN_CENTRE;
            items[i + 16].costText->SetPosition(FVec2(items[i + 16].costBox->position.x + items[i + 16].costBox->size.x * -0.5f, items[i + 16].costBox->position.y));
            items[i + 16].costBox->SetBorder((Hud::Image)4, 20.0f);
        } else {
            char number[16];
            PrintNumber(AppMain::g_pGame->commerce.luckyChestPrice[i], number);
            snprintf(chestStrings[i], sizeof chestStrings[i], "%s", number);
            SetItemCostString(i + 16, chestStrings[i], true);
            items[i + 16].costText->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
            items[i + 16].costText->align = ALIGN_RIGHT | ALIGN_BOTTOM;
            items[i + 16].costBox->SetBorder((Hud::Image)7, 20.0f);
        }
        chestCounts[i]->SetPosition(items[i + 16].image->GetPosition() + FVec2(60.0f, -55.0f));
    }
}

static const int BUBBLE_PACK_SIZES[6] = {10000, 30000, 50000, 100000, 250000, 500000};
static const u32 HEART_PACK_SIZES[6] = {10, 30, 50, 100, 250, 500};

/** The hearts in a pack while a sale adds some. */
static inline u32 GetPromoHearts(u32 hearts) {
    float multiplier = AppMain::g_pGame->commerce.promoHeartsMultiplier;
    return multiplier <= 1.0f ? hearts : (u32)(multiplier * hearts);
}

/** The picture of the comma, the dot or the space in the number of bubbles in a pack. */
static inline int GetSeparatorImage() {
    int mark = GetCachedLocalesFormatDecMark();
    int image = 0x59;
    if (mark == MARK_DOT)
        image = 0x58;
    if (mark == MARK_SPACE)
        image = 0x57;
    if (mark == MARK_SPACE_FROM_10000)
        image = 0x57;
    if (mark == MARK_COMMA_FROM_10000)
        image = 0x59;
    if (mark == MARK_DOT_FROM_10000)
        image = 0x58;
    return image;
}

/** The same, on the page that buys. */
static inline int GetPurchaseSeparatorImage() {
    int mark = GetCachedLocalesFormatDecMark();
    int image = 0x59;
    if (mark == MARK_DOT)
        image = 0x58;
    else if (mark == MARK_SPACE)
        image = 0x57;
    else if (mark == MARK_SPACE_FROM_10000)
        image = 0x57;
    else if (mark == MARK_COMMA_FROM_10000)
        image = 0x59;
    else if (mark == MARK_DOT_FROM_10000)
        image = 0x58;
    return image;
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

    /** Pages of the slider, probably from left to right. */
    enum ShopPage { PAGE_POWERS = 0, PAGE_CHESTS = 1, PAGE_UPGRADES = 2, PAGE_HEARTS = 3, PAGE_BUBBLES = 4 };

    char chestCountStrings[2][20];   /* 0x84c */
    DisplayOffer<3u> offers[6];  /* 0x874: of the heart packs */
    ConfirmPurchase confirmPage; /* 0x9c4 */
    int confirmItem;             /* 0xb4c */
    char confirmString[0x100];   /* 0xb50 */
    /** What the bubble packs show besides, only the first six of each are used. */
    struct Packs {
        Widget* separators[7];   /* 0xc50: the comma or dot in the number of bubbles, which is a picture */
        Widget* numbers[7];      /* 0xc6c: the picture of the number */
        Widget* units[7];        /* 0xc88: "bubbles" */
    } packs;
    int confirmPageIndex;        /* 0xca4, ShopPage: where the question was asked, or -1 */
    int lastPage;                /* 0xca8 */
    float scrollEnds[5];         /* 0xcac: how far each page scrolls, last page first */
    int products[23];            /* 0xcc0: numbers of the store's products, by item; -1 for unknown */
    bool pricesKnown;            /* 0xd1c */
    Purchase purchasePage;       /* 0xd20 */
    const char* product;         /* 0xe7c */
    char questionString[0x100];  /* 0xe80 */
    char bumperPackString[0x100];  /* 0xf80 */
    char megaPackString[0x100];  /* 0x1080 */
    char packCountString[0x10];  /* 0x1180 */
    int pressedItem;             /* 0x1190, or -1 */
    int upgrade;                 /* 0x1194, Upgradable: the one that was pressed last */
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
    Widget* advertImage;         /* 0x17a4: a chest for watching an advert, while there is one */
    Widget* advertButton;        /* 0x17a8 */
    Widget* advertText;          /* 0x17ac */
    float advertTime;            /* 0x17b0, for the pulse of the text */
    float advertCheckTime;       /* 0x17b4 */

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

    /** Says why something can't be bought for real money. */
    static void ShowStoreError() {
        if (!Resource::IsInternetAvailable())
            Resource::ShowSystemNoInternet();
        else if (!Resource::IapAvailable())
            Resource::ShowSystemIapUnavailable();
        else if (!Resource::IapProductDataAvailable())
            Resource::ShowSystemIapNoProductData();
        else
            Resource::ShowSystemGenericIapError();
    }
    /** Explains the upgrades once. */
    static void ShowUpgradeHint() {
        if (!AppMain::g_pNagPage->active && !GetPage(1)) {
            AppMain::g_pNagPage->Setup(4, 39, 40, 0, false, -1, (Hud::Image)0, 185, (Hud::Image)0, 0);
            PushPage(AppMain::g_pNagPage, 1, true);
        }
    }
    /** Shows moving dots where the price will be. */
    void ShowDots(int item, const char* dots) {
        if (items[item].image->flags & WIDGET_VISIBLE) {
            items[item].hasCost = true;
            items[item].costText->SetVisible(true);
        }
        SetItemCostString(item, dots, false);
        items[item].costBox->SetPosition(items[item].costText->GetPosition() + FVec2(10.0f, 0.0f));
    }
    /** How far a page with items of this height scrolls. */
    float GetScrollEnd(float height) {
        float hidden = height - slider->size.y;
        return slider->scrollMax.y - (hidden < 0 ? 0 : hidden) - 96.0f;
    }
    void UpdateScrollEnds() {
        scrollEnds[0] = GetScrollEnd(1456.0f);
        scrollEnds[1] = GetScrollEnd(1248.0f);
        scrollEnds[2] = GetScrollEnd(624.0f);
        scrollEnds[3] = GetScrollEnd(416.0f);
        scrollEnds[4] = GetScrollEnd(1040.0f);
    }
    void SaveScroll() {
        keepScroll = true;
        savedScroll = slider->GetScroll();
    }
    /** Shows whether something that can be bought once is bought. */
    void SetSold(int item, bool sold) {
        items[item].soldImage->SetVisible(sold);
        items[item].costBox->SetVisible(!sold);
        items[item].back->colour = (COLOUR_ITEM & 0xffffff) | ((sold ? 0 : 0xff) << 24);
        items[item].back->SetEnabled(!sold);
        items[item].saleBox->SetVisible(!sold);
        items[item].costText->SetVisible(!sold);
    }
};

inline ShopBubbles::ShopBubbles() : ShopItems<23, true, 5>((Hud::Image)115) {
    float screenHeight = AppMain::GetLogicalHeight();
    for (u32 i = 0; i < 5; i++)
        strcpy(upgradePriceStrings[i], "0");
    items[1].image->SetImage((Hud::Image)163);
    items[2].image->SetImage((Hud::Image)164);
    items[3].image->SetImage((Hud::Image)165);
    items[4].image->SetImage((Hud::Image)166);
    items[5].image->SetImage((Hud::Image)167);
    items[6].image->SetImage((Hud::Image)168);
    items[ITEM_DOUBLE_BUBBLE].image->SetImage((Hud::Image)169);
    SetItemCostString(1, "", false);
    SetItemCostString(2, "", false);
    SetItemCostString(3, "", false);
    SetItemCostString(4, "", false);
    SetItemCostString(5, "", false);
    SetItemCostString(6, "", false);
    SetItemCostString(ITEM_DOUBLE_BUBBLE, "", false);
    items[ITEM_DOUBLE_BUBBLE].titleText->SetPosition(items[ITEM_DOUBLE_BUBBLE].titleText->GetPosition() + FVec2(20.0f, 0.0f));
    items[1].titleText->SetText(0x2bc);
    items[2].titleText->SetText(0x2bd);
    items[3].titleText->SetText(0x2be);
    items[4].titleText->SetText(0x2bf);
    items[5].titleText->SetText(0x2c0);
    items[6].titleText->SetText(0x2c1);
    items[7].titleText->SetText(0x2b6);
    items[8].titleText->SetText(0x2b7);
    items[9].titleText->SetText(0x2b8);
    items[10].titleText->SetText(0x2b9);
    items[11].titleText->SetText(0x2ba);
    items[12].titleText->SetText(0x2bb);
    /* The number of bubbles is put together from two pictures and a text. */
    for (u32 i = 0; i < 6; i++) {
        ShopItem& item = items[i + ITEM_BUBBLE_PACK];
        item.titleText->SetPosition(item.titleText->GetPosition() + FVec2(15.0f, -20.0f));
        Widget* title = item.titleText;
        title->SetFont(16);
        title->textOffset.y = -22.0f;
        title->align = ALIGN_CENTRE;
        title->SetTextAlign(ALIGN_CENTRE);
        title->textPlacement = TEXT_CENTRE;
        packs.separators[i] = AddImage((Hud::Image)0x59, title->GetPosition() + FVec2(i < 3 ? -10.0f : 0.0f, 22.0f), -1, TRANSITION_FADE);
        packs.separators[i]->align = ALIGN_CENTRE_Y;
        Widget* w = AddImage((Hud::Image)(i + 0x5a), packs.separators[i]->GetPosition(), -1, TRANSITION_FADE);
        w->align = ALIGN_RIGHT | ALIGN_CENTRE_Y;
        packs.numbers[i] = w;
        w = AddText(item.titleText->GetPosition() + FVec2(0.0f, 60.0f), 1.0f, 196, 0);
        w->SetFont(16);
        w->align = ALIGN_CENTRE;
        w->SetTextAlign(ALIGN_CENTRE);
        w->textPlacement = TEXT_CENTRE;
        packs.units[i] = w;
        MoveToTop(item.titleText);
        MoveToTop(packs.units[i]);
        MoveToTop(packs.separators[i]);
        MoveToTop(packs.numbers[i]);
        slider->AddSliderItem(packs.separators[i]);
        slider->AddSliderItem(packs.numbers[i]);
        slider->AddSliderItem(packs.units[i]);
    }
    for (u32 i = 0; i < 6; i++) {
        ShopItem& item = (items + ITEM_HEART_PACK)[i];
        offers[i].Init(this, item.titleText->GetPosition() + FVec2(15.0f, -20.0f));
        item.titleText->SetPosition(item.titleText->GetPosition() + FVec2(15.0f, -20.0f) + FVec2(0.0f, -15.0f));
        Widget* title = item.titleText;
        title->SetFont(16);
        title->textOffset.y = -22.0f;
        title->align = ALIGN_CENTRE_X | ALIGN_BOTTOM;
        title->SetTextAlign(ALIGN_CENTRE_X | ALIGN_BOTTOM);
        title->textPlacement = TEXT_CENTRE;
        MoveToTop(item.titleText);
        offers[i].AddToSlider(slider);
        offers[i].MoveToTop(this);
    }
    for (u32 i = 0; i < 5; i++)
        MoveToTop(bubbleImages[i]);
    for (u32 i = 0; i < 3; i++) {
        MoveToTop(upgradeImages[i]);
        MoveToTop(upgradeTexts[i]);
    }

    Widget* w = AddText(FVec2(30.0f, -60.0f), 1.0f, 14, TRANSITION_FADE);
    w->SetRotation(-10.0f);
    w->SetVisible(false);
    advertText = w;
    w = AddImage((Hud::Image)0x176, FVec2(57.0f, -60.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->SetScale(0.5f);
    advertImage = w;
    w = AddBox(FVec2(10.0f, -60.0f), FVec2(93.0f, 93.0f), "", TRANSITION_FADE);
    w->SetBorder((Hud::Image)119, 42.0f);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->colour = COLOUR_SPECIAL;
    w->SetVisible(false);
    advertButton = w;
    advertTime = 0;
    advertCheckTime = 2.0f;

    items[ITEM_DOUBLE_BUBBLE].titleText->SetText(180);
    items[ITEM_DOUBLE_BUBBLE].titleText->SetFont(16);
    items[7].image->SetImage((Hud::Image)170);
    items[8].image->SetImage((Hud::Image)171);
    items[9].image->SetImage((Hud::Image)172);
    items[10].image->SetImage((Hud::Image)173);
    items[11].image->SetImage((Hud::Image)174);
    items[12].image->SetImage((Hud::Image)175);
    SetItemCostString(7, "", false);
    SetItemCostString(8, "", false);
    SetItemCostString(9, "", false);
    SetItemCostString(10, "", false);
    SetItemCostString(11, "", false);
    SetItemCostString(12, "", false);
    items[15].image->SetImage((Hud::Image)214);
    items[13].image->SetImage((Hud::Image)226);
    items[14].image->SetImage((Hud::Image)220);
    SetItemCostString(15, "987", true);
    SetItemCostString(13, "987", true);
    SetItemCostString(14, "987", true);
    items[15].costText->SetImage((Hud::Image)120);
    items[15].costText->SetImage((Hud::Image)120, 1);
    items[13].costText->SetImage((Hud::Image)120);
    items[13].costText->SetImage((Hud::Image)120, 1);
    items[14].costText->SetImage((Hud::Image)120);
    items[14].costText->SetImage((Hud::Image)120, 1);
    items[15].titleText->SetRotation(10.0f);
    items[13].titleText->SetRotation(10.0f);
    items[14].titleText->SetRotation(10.0f);
    items[15].titleText->SetText(-1);
    items[13].titleText->SetText(-1);
    items[14].titleText->SetText(-1);
    for (u32 i = 0; i < 2; i++) {
        items[i + ITEM_CHEST].costText->SetImage((Hud::Image)120);
        items[i + ITEM_CHEST].costText->SetImage((Hud::Image)120, 1);
        w = items[i + ITEM_CHEST].costText;
        w->align = ALIGN_RIGHT | ALIGN_BOTTOM;
        w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
        w->SetImage((Hud::Image)0);
    }
    items[ITEM_CHEST].image->SetImage((Hud::Image)195);
    items[ITEM_CHEST].titleText->SetText(0x20f);
    items[ITEM_CHEST + 1].image->SetImage((Hud::Image)194);
    items[ITEM_CHEST + 1].titleText->SetText(0x211);
    chestOpened = false;
    items[ITEM_BUMPER_PACK].image->SetImage((Hud::Image)0xff);
    items[ITEM_STICKER_CHANCE].image->SetImage((Hud::Image)0x100);
    items[ITEM_AUTO_SHIELD].image->SetImage((Hud::Image)0x101);
    items[ITEM_FREE_BOOSTS].image->SetImage((Hud::Image)0x102);
    items[ITEM_MEGA_PACK].image->SetImage((Hud::Image)0x104);
    UpdateSackPowerPackText();
    items[ITEM_STICKER_CHANCE].titleText->SetText(0x241);
    items[ITEM_AUTO_SHIELD].titleText->SetText(0x242);
    items[ITEM_FREE_BOOSTS].titleText->SetText(0x243);

    w = AddButton((Hud::Image)59, FVec2(22.5f, screenHeight - 22.5f), -1, TRANSITION_FADE, (Hud::Image)60);
    w->align = ALIGN_BOTTOM;
    w->SetAnchor(ANCHOR_CENTRE_X);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->SetVisible(false);
    w->sound = 1;
    w->SetScale(0.8f);
    chestInfoButton = w;
    confirmItem = -1;
    confirmPageIndex = -1;
    lastPage = -1;

    w = AddBox(FVec2(-1000.0f, -1000.0f),
               FVec2(items[ITEM_DOUBLE_BUBBLE].back->size.x - 16.0f - 4.0f, items[ITEM_DOUBLE_BUBBLE].back->size.y - 16.0f - 2.0f), 0,
               TRANSITION_FADE);
    w->SetAnchor(ANCHOR_RELATIVE_X);
    w->SetBorder((Hud::Image)8);
    w->align = ALIGN_CENTRE;
    pressedBox = w;
    slider->AddSliderItem(w);

    Widget* back = items[ITEM_DOUBLE_BUBBLE].back;
    yeahImage = AddImage((Hud::Image)17, FVec2(back->position.x - back->size.x * 0.5f - 5.0f, back->position.y - back->size.y * 0.5f + 13.0f), -1,
                         TRANSITION_FADE);
    yeahText = AddImage((Hud::Image)18, yeahImage->GetPosition(), -1, TRANSITION_FADE);
    w = yeahImage;
    w->SetScale(0);
    w->SetVisible(false);
    w = yeahText;
    w->SetScale(0);
    w->SetVisible(false);
    MoveToTop(yeahText);
    MoveToTop(yeahImage);
    InitLayout(0);
    OnUpdate(0);
    strcpy(name, "shopbubbles");
    upgrade = UPGRADE_MAGNET;
    pricesKnown = false;
    confirmPage.stash.SetTransition(0);
    purchasePage.stash.SetTransition(0);
    memset(products, 0xff, sizeof products);
    yeahAngle = 0;
    keepScroll = false;
    savedScroll = FVec2(0, 0);
    product = 0;
}

}
