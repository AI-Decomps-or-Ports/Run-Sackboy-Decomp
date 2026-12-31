#pragma once
#include "MenuMissionWidgets.h"
#include "MenuOptionsPage.h"
#include "MenuPurchase.h"

/** The costumes in the order in which the player is told about them. */
inline int GetCostumeByUnlockOrder(int index) {
    static int order[COSTUME_COUNT] = {10, 0, 6, 4, 2, 3, 1, 11, 8, 12, 7, 5, 9};
    return order[index];
}

namespace Menu {

/** What the box is about; most are named after their picture (see kNagTextures). */
enum NagKind {
    NAG_ANALYTICS = 1,           /**< asks whether statistics may be sent */
    NAG_MORE_BUBBLES = 2,
    NAG_COSTUMES = 3,
    NAG_5 = 5,
    NAG_SHIELD = 6,
    NAG_NEW_COSTUME = 7,
    NAG_FACEBOOK = 11,
    NAG_MISSION_1 = 12,          /**< offers to skip a mission */
    NAG_MISSION_2 = 13,
    NAG_MISSION_3 = 14,
    NAG_UPGRADES = 15,
    NAG_STICKERS = 17,
    NAG_FACEBOOK_LOGIN = 19,
    NAG_MORE_BUBBLES_FACEBOOK = 20,
    NAG_DOUBLE_BUBBLE = 21,      /**< the three with a price */
    NAG_BUBBLE_SALE = 22,
    NAG_HEART_SALE = 23,
    NAG_FACEBOOK_SHARE = 26,     /**< asks for the right to write on Facebook */
    NAG_BOOSTS = 27,
    NAG_STICKER_GROUP_STARTED = 29,    /**< a special sticker was found */
    NAG_STICKER_GROUP_COMPLETED = 30,
    NAG_LEGAL = 36,              /**< terms of use and privacy policy */
    NAG_OPTIONS = 37,
    NAG_38 = 38,
    NAG_VOUCHER = 39,            /**< shows the code of a PlayStation voucher */
    NAG_MEGA_CHEST = 40,
    NAG_42 = 42,
    NAG_FACEBOOK_REWARDS = 43,
    NAG_44 = 44,
    NAG_LBP3 = 45,               /**< LittleBigPlanet 3, five pages */
    NAG_LBP3_LAST = 49,
    NAG_WHATS_NEW = 50,
    NAG_FREE_BOOSTS = 51,        /**< things that cost real money */
    NAG_AUTO_SHIELD = 52,
    NAG_PACK_FOOTBALLER = 53,
    NAG_PACK_HORSE_RIDER = 54,
    NAG_PACK_CROC = 55,
    NAG_BEAT_ODDSOCK = 56,
    NAG_BEATEN_ODDSOCK = 57,
    NAG_58 = 58,
    NAG_ADVERT = 60              /**< an advert from the game's web server */
};

/** An advert from the web server, after its header; there is none in the released game. */
struct AdvertText : Advert::Data {
    char url[0x100];             /* 0x10: the page that the button opens */
    char title[0x80];            /* 0x110 */
    char text[1];                /* 0x190 */
};

/** A question or an announcement over any page: rate the game, Facebook, restore purchases and the like. */
struct NagPage : Page {
    /** Places in frame. */
    enum { FRAME_LEFT, FRAME_RIGHT, FRAME_TOP, FRAME_BOTTOM, FRAME_SIDES = 4, FRAME_CORNERS = 8, FRAME_PARTS = 12 };

    PopAnim box;                 /* 0x44 */
    PopAnim shadeAnim;           /* 0x50: the page behind gets dark first */
    Widget* panel;               /* 0x5c */
    Widget* shade;               /* 0x60 */
    Widget* titleText;           /* 0x64 */
    Widget* text;                /* 0x68 */
    Widget* lowerText;           /* 0x6c */
    bool active;                 /* 0x70 */
    bool shown;                  /* 0x71: the picture is loaded, the box comes in */
    bool textureRequested;       /* 0x72 */
    int unknown74;               /* 0x74 */
    Texture* texture;            /* 0x78 */
    Widget* picture;             /* 0x7c */
    char texturePath[0x40];      /* 0x80 */
    Widget* buttons[2];          /* 0xc0 */
    Widget* buttonImages[2];     /* 0xc8 */
    Widget* closeButton;         /* 0xd0 */
    Widget* pictures[4];         /* 0xd4 */
    Widget* boxes[2];            /* 0xe4 */
    Widget* extraText;           /* 0xec */
    int buttonTextId;            /* 0xf0 */
    char priceString[10];        /* 0xf4 */
    char numberString[16];       /* 0xfe */
    char textString[0x80];       /* 0x10e */
    char lowerTextString[0x80];  /* 0x18e */
    int kind;                    /* 0x210, NagKind */
    FVec2 size;                  /* 0x214 */
    FVec2 panelPosition;         /* 0x21c */
    float priceAlpha;            /* 0x224: the button fades between its text and the price */
    bool priceFadesIn;           /* 0x228 */
    bool showsPrice;             /* 0x229 */
    Widget* frame[FRAME_PARTS];  /* 0x22c */
    float halfWidth, halfHeight; /* 0x25c */
    float centreX, centreY;      /* 0x264 */
    float screenWidth, screenHeight;   /* 0x26c */
    float duration;              /* 0x274: seconds until it closes itself */
    bool closesItself;           /* 0x278 */
    int buttonCount;             /* 0x27c */
    float timeShown;             /* 0x280 */
    MissionWidgets missions;     /* 0x284 */
    Purchase purchase;           /* 0xdc4 */
    bool unknownF20;             /* 0xf20, never read */
    MenuOptions options;         /* 0xf24 */
    /* What the shop has to open with. */
    bool openCostumes;           /* 0x1314 */
    bool openUpgrades;           /* 0x1315 */
    bool openBubbles;            /* 0x1316 */
    bool openBoosts;             /* 0x1317 */
    bool openPacks;              /* 0x1318 */
    int unknown131c;             /* 0x131c */
    bool closeNext;              /* 0x1320 */
    bool textureChanged;         /* 0x1321: for the next page of an announcement */
    float wobble;                /* 0x1324 */

    NagPage();
    virtual void OnBeginEnter();
    virtual void OnBeginExit();
    virtual void OnFinishExit();
    virtual int OnUpdate(float deltaTime);
    virtual void OnRelease(Widget* widget);
    void Setup(int newKind, int textId, int lowerTextId, int newButtonCount, bool hasText, int firstTextId, Hud::Image firstImage,
               int titleId, Hud::Image secondImage, float newDuration);
    void RefreshNagPage();
    void ActivateNag();
};

inline NagPage::NagPage() {
    closesItself = false;
    duration = 0;
    size = FVec2(920.0f, 600.0f);
    centreX = AppMain::GetLogicalWidth() * 0.5f;
    centreY = AppMain::GetLogicalHeight() * 0.5f;
    screenWidth = AppMain::GetLogicalWidth();
    screenHeight = AppMain::GetLogicalHeight();
    halfWidth = size.x * 0.5f;
    halfHeight = size.y * 0.5f;
    panelPosition = FVec2(centreX, centreY);
    texture = 0;
    textureRequested = false;
    shown = false;
    showsPrice = false;
    priceFadesIn = false;
    unknown131c = 0;
    closeNext = false;
    textureChanged = false;
    openPacks = false;
    openBoosts = false;
    openBubbles = false;
    openUpgrades = false;
    openCostumes = false;

    Widget* w;
    w = AddImage(IMAGE_NONE, FVec2(centreX, centreY + size.y * 0.5f - 75.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    buttonImages[0] = w;
    w = AddBox(FVec2(centreX, centreY + halfHeight - 75.0f), FVec2(0, 0), 0, TRANSITION_FADE);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->SetBorder((Hud::Image)0x165, 25.0f);
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->align = ALIGN_CENTRE;
    w->textOffset.y = 0;
    w->SetVisible(false);
    buttons[0] = w;
    w = AddImage(IMAGE_NONE, FVec2(centreX + 100.0f, centreY + halfHeight - 65.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    buttonImages[1] = w;
    w = AddBox(FVec2(centreX + 100.0f, centreY + halfHeight - 65.0f), FVec2(0, 0), 0, TRANSITION_FADE);
    w->SetFlag(WIDGET_TOUCH_BOX);
    w->SetBorder((Hud::Image)0x165, 25.0f);
    w->textPlacement = TEXT_CENTRE;
    w->SetTextAlign(ALIGN_CENTRE);
    w->align = ALIGN_CENTRE;
    w->textOffset.y = 0;
    w->SetVisible(false);
    buttons[1] = w;
    w = AddButton((Hud::Image)0x34, FVec2(centreX + halfWidth - 25.0f, centreY - halfHeight + 25.0f), -1, TRANSITION_FADE, IMAGE_NONE);
    w->SetImage((Hud::Image)0x33, 1);
    w->SetVisible(false);
    w->SetFlag(WIDGET_BACK_BUTTON);
    w->align = ALIGN_RIGHT;
    closeButton = w;
    w = AddImage(IMAGE_NONE, FVec2(0, 0), -1, TRANSITION_FADE);
    w->SetVisible(false);
    pictures[0] = w;
    w = AddImage(IMAGE_NONE, FVec2(0, 0), -1, TRANSITION_FADE);
    w->SetVisible(false);
    pictures[1] = w;
    w = AddImage(IMAGE_NONE, FVec2(0, 0), -1, TRANSITION_FADE);
    w->SetVisible(false);
    pictures[2] = w;
    w = AddImage(IMAGE_NONE, FVec2(0, 0), -1, TRANSITION_FADE);
    w->SetVisible(false);
    pictures[3] = w;
    w = AddBox(FVec2(0, 0), FVec2(0, 0), "", TRANSITION_FADE);
    w->SetVisible(false);
    boxes[0] = w;
    w = AddBox(FVec2(0, 0), FVec2(0, 0), "", TRANSITION_FADE);
    w->SetVisible(false);
    boxes[1] = w;
    w = AddText(FVec2(0, 0), 1.0f, -1, TRANSITION_FADE);
    w->SetFont(0x11);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = COLOUR_WHITE;
    w->SetVisible(false);
    extraText = w;
    active = 0;
    w = AddText(FVec2(centreX, centreY - 220.0f), 1.0f, -1, TRANSITION_FADE);
    w->SetFont(5);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = 0xffff76ff;
    w->SetVisible(false);
    titleText = w;
    w = AddText(FVec2(centreX, centreY - 150.0f), 1.0f, -1, TRANSITION_FADE);
    w->SetFont(0x14);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = COLOUR_WHITE;
    w->SetVisible(false);
    text = w;
    w = AddText(FVec2(centreX, centreY + 220.0f), 1.0f, -1, TRANSITION_FADE);
    w->SetFont(0x14);
    w->SetTextAlign(ALIGN_CENTRE);
    w->textColour = COLOUR_WHITE;
    w->SetVisible(false);
    lowerText = w;
    w = AddImage(IMAGE_NONE, FVec2(centreX, centreY), -1, TRANSITION_FADE);
    w->SetScale(0);
    w->SetVisible(false);
    picture = w;
    w = AddImage((Hud::Image)0x23, FVec2(centreX - (halfWidth - 10.0f), centreY - 2.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->SetRotation(90.0f);
    frame[0] = w;
    w = AddImage((Hud::Image)0x23, FVec2(centreX + halfWidth - 10.0f, centreY - 2.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    w->SetRotation(90.0f);
    frame[1] = w;
    w = AddImage((Hud::Image)0x24, FVec2(centreX, centreY - (halfHeight - 10.0f)), -1, TRANSITION_FADE);
    w->SetVisible(false);
    frame[2] = w;
    w = AddImage((Hud::Image)0x24, FVec2(centreX, centreY + (halfHeight - 10.0f)), -1, TRANSITION_FADE);
    w->SetVisible(false);
    frame[3] = w;
    w = AddImage((Hud::Image)0xd0, FVec2(centreX - halfWidth - 20.0f, centreY + halfHeight + 20.0f), -1, TRANSITION_FADE);
    w->SetVisible(false);
    frame[8] = w;
    w = AddImage((Hud::Image)0xd0, FVec2(centreX + halfWidth - 20.0f, centreY + halfHeight + 20.0f), -1, TRANSITION_FADE);
    w->SetRotation(90.0f);
    w->SetVisible(false);
    frame[9] = w;
    w = AddImage((Hud::Image)0xd0, FVec2(centreX - halfWidth - 20.0f, centreY - halfHeight - 20.0f), -1, TRANSITION_FADE);
    w->SetRotation(270.0f);
    w->SetVisible(false);
    frame[10] = w;
    w = AddImage((Hud::Image)0xd0, FVec2(centreX + halfWidth - 20.0f, centreY - halfHeight - 20.0f), -1, TRANSITION_FADE);
    w->SetRotation(180.0f);
    w->SetVisible(false);
    frame[11] = w;
    w = AddImage((Hud::Image)0xd2, FVec2(centreX - (halfWidth - 10.0f), centreY), -1, TRANSITION_FADE);
    w->SetVisible(false);
    frame[4] = w;
    w = AddImage((Hud::Image)0xd2, FVec2(centreX + halfWidth - 10.0f, centreY), -1, TRANSITION_FADE);
    w->SetVisible(false);
    frame[5] = w;
    w = AddImage((Hud::Image)0xd2, FVec2(centreX - (halfWidth - 10.0f), centreY), -1, TRANSITION_FADE);
    w->SetVisible(false);
    frame[6] = w;
    w = AddImage((Hud::Image)0xd2, FVec2(centreX + halfWidth - 10.0f, centreY), -1, TRANSITION_FADE);
    w->SetVisible(false);
    frame[7] = w;

    missions.Init(this, centreX - 320.0f, centreY * 1.5f - 157.0f, true, TRANSITION_GROW, 0);
    missions.SetVisible(false);
    missions.skipRequested = false;
    w = AddBox(panelPosition, size, 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0xc);
    w->align = ALIGN_CENTRE;
    w->colour = COLOUR_WHITE;
    w->SetVisible(false);
    panel = w;
    w = AddBox(panelPosition, FVec2(screenWidth + 100.0f, screenHeight + 100.0f), 0, TRANSITION_FADE);
    w->SetBorder((Hud::Image)0xc);
    w->align = ALIGN_CENTRE;
    w->SetVisible(false);
    w->colour = 0;
    shade = w;
    if (!(AppMain::g_playerState.progress & (1 << 11))) {
        AppMain::g_playerState.progress |= 1 << 11;
        AppMain::g_playerState.stats[82] = 0;
        AppMain::g_playerState.stats[74] = 10;
        AppMain::g_playerState.stats[76] = 10;
        AppMain::g_playerState.stats[78] = 10;
        AppMain::g_playerState.stats[81] = 10;
        AppMain::g_playerState.stats[84] = 3;
        AppMain::g_playerState.stats[86] = 20;
        AppMain::g_playerState.stats[92] = 10;
        AppMain::g_playerState.dirty = true;
    }
    texture = 0;
}

}
