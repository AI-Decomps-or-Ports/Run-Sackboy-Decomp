#pragma once
#include "MenuParts.h"

namespace Menu {

/** An "x% extra" sale on Save-Me Heart packs: the old number of hearts, crossed out, and the new one. */
template <u32 DIGITS>
struct DisplayOffer {
    Widget* badgeImage;          /* 0x0 */
    Widget* badgeText;           /* 0x4 */
    Widget* arrowImage;          /* 0x8, probably the line through the old value */
    Widget* oldText;             /* 0xc */
    Widget* newText;             /* 0x10 */
    Widget* oldDigits[DIGITS];   /* 0x14 */
    Widget* newDigits[DIGITS];   /* 0x20 */
    int newDigitCount;           /* 0x2c */
    FVec2 position;              /* 0x30 */

    void Init(Page* page, FVec2 newPosition);
    void MoveToTop(Page* page);
    void Hide();
    void EnableOfferLayout(bool offer, u32 oldValue, u32 newValue);
    void PositionOffer(FVec2 newPosition);
    void UpdateValues(u32 oldValue, u32 newValue);
    int AdjustValueWidgets(Widget** digits, u32 value);
    void AddToSlider(Widget* slider);
};

const float SMALL_DIGIT_SCALE = 0.67f;

template <u32 DIGITS>
void DisplayOffer<DIGITS>::Init(Page* page, FVec2 newPosition) {
    position = newPosition;
    Widget* w = page->AddImage((Hud::Image)0x61, position, -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    w->SetFlag(WIDGET_ADDITIVE);
    badgeImage = w;
    w = page->AddText(position, 1.0f, 0x2c8, TRANSITION_FADE);
    w->SetFont(0xf);
    w->SetRotation(-31.7f);
    w->textPlacement = TEXT_CENTRE;
    w->align = ALIGN_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    badgeText = w;
    w = page->AddImage((Hud::Image)0x62, position, -1, TRANSITION_FADE);
    w->align = ALIGN_CENTRE;
    arrowImage = w;
    w = page->AddText(position, 1.0f, 0x2c9, TRANSITION_FADE);
    w->SetFont(0xf);
    w->textColour = Colour(COLOUR_OFFER);
    w->align = ALIGN_CENTRE;
    w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
    w->SetTextScale(SMALL_DIGIT_SCALE);
    oldText = w;
    w = page->AddText(position, 1.0f, 0x2ca, TRANSITION_FADE);
    w->SetFont(0xf);
    w->textColour = Colour(COLOUR_OFFER);
    w->align = ALIGN_CENTRE;
    w->SetTextAlign(ALIGN_RIGHT | ALIGN_CENTRE_Y);
    newText = w;
    for (u32 i = 0; i < DIGITS; i++) {
        w = page->AddImage((Hud::Image)(0x4d + i), position, -1, TRANSITION_FADE);
        w->SetScale(SMALL_DIGIT_SCALE);
        oldDigits[i] = w;
        newDigits[i] = page->AddImage((Hud::Image)(0x4d + i), position, -1, TRANSITION_FADE);
    }
    badgeImage->SetPosition(position + FVec2(-179.0f, -14.0f));
    badgeText->SetPosition(badgeImage->position + FVec2(-30.0f, -14.0f));
    PositionOffer(position);
}

template <u32 DIGITS>
void DisplayOffer<DIGITS>::MoveToTop(Page* page) {
    page->MoveToTop(badgeImage);
    page->MoveToTop(badgeText);
    page->MoveToTop(oldText);
    page->MoveToTop(newText);
    for (u32 i = 0; i < DIGITS; i++) {
        page->MoveToTop(oldDigits[i]);
        page->MoveToTop(newDigits[i]);
    }
    page->MoveToTop(arrowImage);
}

template <u32 DIGITS>
void DisplayOffer<DIGITS>::Hide() {
    badgeImage->SetVisible(false);
    badgeText->SetVisible(false);
    arrowImage->SetVisible(false);
    oldText->SetVisible(false);
    newText->SetVisible(false);
    for (u32 i = 0; i < DIGITS; i++) {
        oldDigits[i]->SetVisible(false);
        newDigits[i]->SetVisible(false);
    }
}

/** With `offer`, both values are shown, the old one small; otherwise only the old value, in large digits. */
template <u32 DIGITS>
void DisplayOffer<DIGITS>::EnableOfferLayout(bool offer, u32 oldValue, u32 newValue) {
    badgeImage->SetVisible(offer);
    badgeText->SetVisible(offer);
    arrowImage->SetVisible(offer);
    oldText->SetVisible(offer);
    newText->SetVisible(offer);
    UpdateValues(oldValue, newValue);
    float spacing = 25.0f;
    float scale = SMALL_DIGIT_SCALE;
    FVec2 offset;
    if (!offer) {
        for (u32 i = 0; i < DIGITS; i++)
            newDigits[i]->SetVisible(offer);
        scale = 1.15f;
        spacing = 28.75f;
        offset.x = newDigitCount * -0.5f * spacing + 0.0f;
        offset.y = 23.0f;
    }
    for (u32 i = 0; i < DIGITS; i++) {
        Widget* w = oldDigits[i];
        FVec2 origin = position;
        FVec2 digitPosition(scale * 7.5f + scale * (spacing * i), 0);
        w->SetPosition(offset + (digitPosition + origin));
        w->SetScale(scale);
    }
}

template <u32 DIGITS>
void DisplayOffer<DIGITS>::PositionOffer(FVec2 newPosition) {
    position = newPosition;
    arrowImage->SetPosition(newPosition);
    oldText->SetPosition(newPosition + FVec2(-20.1f, 0));
    newText->SetPosition(newPosition + FVec2(-30.0f, 40.0f));
    for (u32 i = 0; i < DIGITS; i++) {
        oldDigits[i]->SetPosition(newPosition + FVec2(5.0f + i * 25.0f * SMALL_DIGIT_SCALE, 0));
        newDigits[i]->SetPosition(newPosition + FVec2(i * 25.0f, 40.0f));
    }
}

template <u32 DIGITS>
void DisplayOffer<DIGITS>::UpdateValues(u32 oldValue, u32 newValue) {
    for (u32 i = 0; i < DIGITS; i++) {
        oldDigits[i]->SetVisible(false);
        newDigits[i]->SetVisible(false);
    }
    AdjustValueWidgets(oldDigits, oldValue);
    newDigitCount = AdjustValueWidgets(newDigits, newValue);
}

/** Shows a number with one picture per digit. Returns how many characters it has. */
template <u32 DIGITS>
int DisplayOffer<DIGITS>::AdjustValueWidgets(Widget** digits, u32 value) {
    char string[12] = {0};
    PrintNumber(value, string);
    u32 length = strlen(string);
    const char* c = string;
    for (u32 i = 0; i < length; i++, c++, digits++) {
        u32 digit = *c - '0';
        if (digit <= 9) {
            Widget* w = *digits;
            w->SetVisible(true);
            w->SetImage((Hud::Image)(digit + 0x4d));
        }
    }
    return length;
}

template <u32 DIGITS>
void DisplayOffer<DIGITS>::AddToSlider(Widget* slider) {
    slider->AddSliderItem(badgeImage);
    slider->AddSliderItem(badgeText);
    slider->AddSliderItem(arrowImage);
    slider->AddSliderItem(oldText);
    slider->AddSliderItem(newText);
    for (u32 i = 0; i < DIGITS; i++) {
        slider->AddSliderItem(oldDigits[i]);
        slider->AddSliderItem(newDigits[i]);
    }
}

}
