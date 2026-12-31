#pragma once
#include "AppMainInline.h"
#include "MenuParts.h"

namespace Menu {

/** The options: a row of settings that can be dragged, with credits, restoring purchases and the privacy policy above. */
struct MenuOptions : Page {
    enum { ITEMS = 6, BUTTONS = 3, DECORATIONS = 32 };
    enum Setting { SETTING_ANALYTICS, SETTING_SOUND, SETTING_MUSIC, SETTING_TUTORIAL, SETTING_FACEBOOK, SETTING_QUALITY };

    /** A round button with a picture above and its name below. */
    struct Button {
        Widget* button;          /* 0x0 */
        Widget* image;           /* 0x4 */
        Widget* text;            /* 0x8 */
    };
    struct OptionItem {
        Widget* button;          /* 0x0 */
        AttachedWidget text;     /* 0x4 */
        AttachedWidget icon;     /* 0x1c */
        AttachedWidget box;      /* 0x34 */
        AttachedWidget tick;     /* 0x4c: or a cross */

        void SetTickOrCross(bool ticked);
        void UpdateScalePos();
        void Enable(bool enabled, float alpha);
        void SetColour(MenuColour colour) {
            button->colour = Colour(colour);
            tick.widget->colour = Colour(colour);
        }
        /** Shows the name of the setting and whether it is on. */
        void Show(int stringId, bool on) {
            text.widget->SetText(stringId);
            Show(on);
        }
        void Show(bool on) {
            SetTickOrCross(on);
            if (on == true)
                SetColour(COLOUR_ON);
            else
                SetColour(COLOUR_OFF);
            UpdateScalePos();
        }
    };

    Button buttons[BUTTONS];     /* 0x44: credits, restore purchases, privacy policy */
    OptionItem items[ITEMS];     /* 0x68, by Setting */
    Widget* statusText;          /* 0x2c0: how restoring the purchases goes */
    Widget* backButton;          /* 0x2c4 */
    Widget* decorations[DECORATIONS];  /* 0x2c8 */
    float arrowPhase;            /* 0x348 */
    float itemDistance;          /* 0x34c */
    float scrollSpeed;           /* 0x350 */
    bool restoring;              /* 0x354 */
    float restoreTime;           /* 0x358 */
    float fade;                  /* 0x35c: the page is dimmed during restoring */
    u32 colour;                  /* 0x360 */
    char statusString[0x80];     /* 0x364 */
    bool oldTutorialDone;        /* 0x3e4 */
    float firstItemX;            /* 0x3e8 */
    u32 noInternetTime;          /* 0x3ec: when "no internet" was last shown, in seconds since 1970 */

    MenuOptions();
    virtual void OnBeginEnter();
    virtual void OnBeginExit();
    virtual int OnUpdate(float deltaTime);
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer);
    virtual void OnRelease(Widget* widget);
    void ToggleSetting(int setting);
    void InitLayout();
    void UpdateButtons();

    void ShowQuality() {
        int stringId = AppMain::g_playerState.quality == 0 ? 0x1e4 : AppMain::g_playerState.quality == 1 ? 0x1e3 : 0x1e2;
        items[SETTING_QUALITY].text.widget->SetText(stringId);
        OptionItem& item = items[SETTING_QUALITY];
        switch (AppMain::g_playerState.quality) {
            case 0: item.SetColour(COLOUR_ON); break;
            case 1: item.SetColour(COLOUR_HALF); break;
            case 2: item.SetColour(COLOUR_OFF); break;
        }
        item.UpdateScalePos();
    }
    void CentreStatusText() {
        FVec2 centre(AppMain::GetLogicalWidth() * 0.5f, AppMain::GetLogicalHeight() * 0.5f);
        statusText->SetPosition(FVec2(centre.x - statusText->textSize.x * 0.5f, centre.y));
    }
};

inline MenuOptions::MenuOptions() {
    firstItemX = 0;
    float screenWidth = AppMain::GetLogicalWidth();
    float screenHeight = AppMain::GetLogicalHeight();
    float centreX = screenWidth * 0.5f;
    float centreY = screenHeight * 0.5f;

    Widget* w = AddText(FVec2(centreX - 200.0f, centreY), 1.0f, 0x90, TRANSITION_FADE);
    w->SetFont(0xc);
    w->SetTextAlign(ALIGN_BOTTOM);
    w->colour = 0xffffff;
    w->SetVisible(false);
    statusText = w;
    for (int i = 0; i < DECORATIONS; i++)
        decorations[i] = 0;
    w = AddImage((Hud::Image)0, FVec2(centreX - 2.0f, 58.0f), 0xa8, TRANSITION_FADE);
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = COLOUR_WHITE;
    w->SetFont(7);
    decorations[0] = w;
    w = AddImage((Hud::Image)0xc9, FVec2(centreX, 60.0f), 0xa8, TRANSITION_FADE);
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = 0xc8000000;
    w->SetFont(7);
    decorations[1] = w;

    int count = 2;
    float tileWidth = Hud::GetImageWidth((Hud::Image)0x19);
    for (int i = 0; i * tileWidth < screenWidth; i++) {
        if (count < DECORATIONS) {
            w = AddImage((Hud::Image)0x19, FVec2(i * tileWidth, centreY), -1, TRANSITION_FADE);
            w->align = 0;
            w->transition = TRANSITION_FADE;
            decorations[count++] = w;
        }
    }
    for (int i = 0; centreX - 72.0f - i * tileWidth > 0; i++) {
        w = AddImage((Hud::Image)0x19, FVec2(centreX - 72.0f - i * tileWidth, 82.5f), -1, TRANSITION_FADE);
        w->align = ALIGN_RIGHT;
        w->transition = TRANSITION_FADE;
        decorations[count++] = w;
    }
    for (int i = 0; centreX + 72.0f + i * tileWidth < screenWidth; i++) {
        if (count < DECORATIONS) {
            w = AddImage((Hud::Image)0x19, FVec2(centreX + 72.0f + i * tileWidth, 82.5f), -1, TRANSITION_FADE);
            w->align = 0;
            w->transition = TRANSITION_FADE;
            decorations[count++] = w;
        }
    }

    arrowPhase = 0;
    for (int i = 0; i < ITEMS; i++) {
        OptionItem& item = items[i];
        w = AddText(FVec2(0, 0), 1.0f, 0x16, TRANSITION_FADE);
        w->SetFont(0x14);
        w->transition = TRANSITION_FADE;
        w->SetTextAlign(ALIGN_CENTRE);
        w->SetRotation(-10.0f);
        item.text.widget = w;
        w = AddImage((Hud::Image)0x32, FVec2(0, 0), -1, TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        item.tick.widget = w;
        w = AddButton((Hud::Image)0x165, FVec2(0, 0), -1, TRANSITION_FADE, (Hud::Image)0x165);
        w->colour = COLOUR_WHITE;
        w->align = ALIGN_CENTRE;
        item.box.widget = w;
        item.icon.widget = AddImage((Hud::Image)0, FVec2(0, 0), -1, TRANSITION_FADE);
        w = AddButton((Hud::Image)0x172, FVec2(100.0f, 50.0f), -1, TRANSITION_FADE, (Hud::Image)0x172);
        item.button = w;
        item.text.parent = w;
        item.icon.parent = w;
        item.box.parent = w;
        item.tick.parent = item.box.widget;
        item.text.offset = FVec2(0, -65.0f);
        item.box.offset = FVec2(52.0f, 52.0f);
    }
    items[SETTING_TUTORIAL].text.offset.y += -6.0f;
    items[SETTING_MUSIC].icon.widget->SetImage((Hud::Image)0x16b);
    items[SETTING_SOUND].icon.widget->SetImage((Hud::Image)0x16d);
    items[SETTING_ANALYTICS].icon.widget->SetImage((Hud::Image)0x168);
    items[SETTING_FACEBOOK].icon.widget->SetImage((Hud::Image)0x38);
    items[SETTING_QUALITY].icon.widget->SetImage((Hud::Image)0x170);
    items[SETTING_FACEBOOK].icon.scale = 0.7f;
    items[SETTING_TUTORIAL].icon.widget->SetImage((Hud::Image)0x16e);

    w = AddButton((Hud::Image)0x3d, FVec2(screenWidth - 5.0f, 5.0f), -1, TRANSITION_FADE, (Hud::Image)0x3e);
    w->SetFlag(WIDGET_BACK_BUTTON);
    w->align = ALIGN_RIGHT;
    backButton = w;

    float y = (centreY - 82.5f) * 0.5f + 82.5f - 20.0f;
    float x = centreX - 188.0f;
    for (int i = 0; i < BUTTONS; i++) {
        w = AddText(FVec2(x, y + 80.0f), 1.0f, 0x1d0, TRANSITION_FADE);
        w->SetFont(0x14);
        w->transition = TRANSITION_FADE;
        w->SetTextAlign(ALIGN_CENTRE);
        w->SetRotation(-10.0f);
        buttons[i].text = w;
        w = AddImage((Hud::Image)0x16c, FVec2(x, y - 5.0f), -1, TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        buttons[i].image = w;
        w = AddBox(FVec2(x, y), FVec2(118.0f, 118.0f), "", TRANSITION_FADE);
        w->align = ALIGN_CENTRE;
        w->sound = 1;
        w->SetBorder((Hud::Image)0x77, 42.0f);
        w->SetFlag(WIDGET_TOUCH_BOX);
        w->colour = Colour(COLOUR_BLUE);
        buttons[i].button = w;
        x += 188.0f;
    }
    buttons[0].image->SetImage((Hud::Image)0x169);
    buttons[0].text->SetText(0x1d0);
    buttons[1].image->SetImage((Hud::Image)0x16a);
    buttons[1].text->SetText(0x1d7);
    buttons[2].image->SetImage((Hud::Image)0x167);
    buttons[2].text->SetText(0x22e);
    w = AddBox(FVec2(-50.0f, -50.0f), FVec2(screenWidth + 100.0f, screenHeight + 100.0f), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0x165);
    w->transition = TRANSITION_FADE;
    w->colour = COLOUR_BLACK;
    scrollSpeed = 0;
    strcpy(name, "");
    noInternetTime = 0;
}

}
