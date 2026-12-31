#pragma once
#include "AppMainInline.h"
#include "Menu.h"
#include <stdio.h>
#include <string.h>

/** Keeps a function that the original defined in a header, although nothing here uses it. */
#ifndef EMIT
#define EMIT __attribute__((used))
#endif

/** Plays a menu sound once at normal volume. */
inline void PlaySound(int sound) { AudioFX::Play((AudioFX::ID)sound, 1.0f, 1.0f, false, false); }

/** Writes a number with separators for thousands. */
void PrintNumber(int number, char* out);

namespace AppMain {
/** What wearing or owning a costume adds to the score multiplier. */
inline int GetCostumeMultiplier(int costume) {
    CostumeBoostInfo* info = GetCostumeInfo((Costume)costume);
    for (int i = 0; i < 4; i++) {
        if (info->kinds[i] == BOOST_MULTIPLIER)
            return info->amounts[i];
    }
    return 0;
}

/** What the costumes that the player owns add to the score multiplier. */
inline int GetCostumeMultiplier() {
    int fromCostumes = 0;
    for (int costume = 0; costume < COSTUME_COUNT; costume++) {
        if (g_playerState.costumeOwned[costume] & 1)
            fromCostumes += GetCostumeMultiplier(costume);
    }
    return fromCostumes;
}
}

namespace Menu {

/** Colours (ABGR) and other values that the pages use. In the original these are separate static variables of AppMain.cpp,
    filled at start-up, which the compiler put into one block; the names are not in the library. */
struct MenuColours {
    u32 values[19];              /* 0x0, see MenuColour */
    int latestGroupCollected;    /* 0x4c: group of the special sticker that was found last */
    int latestGroupCompleted;    /* 0x50 */
    u32 values54[17];            /* 0x54 */
    int loadingFrame;            /* 0x98, of the spinning loading picture */
    FVec4 tether;                /* 0x9c */
    UNKNOWN(0xac, 0xf0);
    char cantAffordText[0x100];  /* 0xf0: written by AppMain::GetCantAffordNeedBubblesString */
    MenuColours();
};
static MenuColours g_menuColours;

/** Makes a dialog pop up with a little bounce, and shrink again when it goes. */
struct PopAnim {
    enum Phase { GROW, BOUNCE, SHRINK, DONE };
    float scale;
    float speed;
    int phase;                   /* Phase */

    PopAnim() : scale(0), speed(2.4f), phase(GROW) {}
    /** Returns whether it has finished. */
    bool Update(float deltaTime) {
        switch (phase) {
            case GROW:
                scale += speed * deltaTime;
                if (!(scale > 1.0f))
                    break;
                phase = BOUNCE;
                /* fallthrough */
            case BOUNCE:
                scale += speed * deltaTime;
                speed -= deltaTime * 18.0f;
                if (scale < 1.0f) {
                    scale = 1.0f;
                    speed = 2.4f;
                    phase = DONE;
                }
                break;
            case SHRINK:
                scale -= speed * deltaTime;
                if (scale <= 0.05f) {
                    scale = 0.05f;
                    phase = DONE;
                }
                break;
        }
        return phase == DONE;
    }
};

/** Index into MenuColours::values. */
enum MenuColour {
    COLOUR_BLUE,                 /* a button */
    COLOUR_PINK,                 /* a button that is being pressed */
    COLOUR_SPECIAL = 2,          /* the buttons that skip a mission and take a reward */
    COLOUR_OFFER = 6,            /* texts of a sale */
    COLOUR_ON = 9,               /* options that are on */
    COLOUR_HALF = 10,
    COLOUR_OFF = 11
};
static inline const u32& Colour(MenuColour colour) { return g_menuColours.values[colour]; }

/** The copy byte by byte is how the original must have done it: the compiler reads the page's fields again after it. */
static inline void SetWidgetColour(Widget* widget, const u32& colour) { memcpy(&widget->colour, &colour, sizeof(widget->colour)); }

/** Colours a button by whether its page has it pressed. */
static inline void SetButtonColour(Page* page, Widget* const& button, u32 textColour, u32 mask = 0xffffffff) {
    u32 colour = button == page->pressedWidget ? Colour(COLOUR_PINK) : Colour(COLOUR_BLUE);
    memcpy(&button->textColour, &textColour, sizeof(textColour));
    button->colour = colour & mask;
}

}

namespace AppMain {
/** Draws the spinning loading picture. */
inline void RenderLoadingTexture(FVec2 position, float size) {
    if (g_pLoadingTex) {
        int frame = Menu::g_menuColours.loadingFrame;
        g_pPrimBuffer->SetTexture(g_pLoadingTex);
        float u = ((frame >> 1) & 3) * 0.25f;
        float v = ((frame >> 4) & 7) * 0.125f;
        g_pPrimBuffer->AddQuadClipFast(FVec2(position.x - size, position.y - size), FVec2(position.x + size, position.y + size),
                                       FVec2(u, v), FVec2(u + 0.25f, v + 0.125f), 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff);
        Menu::g_menuColours.loadingFrame++;
    }
}
}

namespace Menu {

const u32 COLOUR_WHITE = 0xffffffff;
const u32 COLOUR_BLACK = 0xff000000;

enum AwardAnimHighlightType { HIGHLIGHT_0, HIGHLIGHT_BUBBLES, HIGHLIGHT_WHOLE };

/** A widget that moves and grows with another one. */
struct AttachedWidget {
    Widget* parent;              /* 0x0 */
    Widget* widget;              /* 0x4 */
    FVec2 offset;                /* 0x8, from the parent */
    float scale;                 /* 0x10 */
    int ticks;                   /* 0x14, for animations */

    AttachedWidget() : widget(0), scale(1.0f), ticks(0) {}
    /** ORIGINAL BEHAVIOR: the page for finished missions keeps an angle in degrees in the same place. */
    float& Angle() { return (float&)ticks; }
    void Update() {
        widget->SetScale(scale * parent->scale);
        widget->SetPosition(FVec2(parent->GetPosition().x + parent->scale * offset.x, parent->GetPosition().y + parent->scale * offset.y));
    }
    void Update(u16 alpha) {
        Update();
        u32 colour = (alpha << 24) | 0xffffff;
        widget->textColour = colour;
        widget->colour = colour;
    }
};

/** Lets a picture light up for a second. */
struct AwardAnimHighlight {
    float timeLeft;              /* 0x0, 1 to 0 */
    AwardAnimHighlightType type; /* 0x4 */
    float offsetY;               /* 0x8 */
    float partY;                 /* 0xc, the lit part of the picture */
    FVec2 partSize;              /* 0x10 */
    bool active;                 /* 0x18 */
    float unknown1c;             /* 0x1c */
    FVec2 position;              /* 0x20 */
    int image;                   /* 0x28 */
    bool flag2c;                 /* 0x2c */

    AwardAnimHighlight() {}
    void Reset() {
        timeLeft = 0;
        type = HIGHLIGHT_0;
        active = false;
        unknown1c = 0;
        flag2c = false;
    }
    bool RenderFramePostMenu2D(PrimitiveBuffer* buffer, float& glow);
    void Start(AwardAnimHighlightType type, Widget* widget);
};

/** The display of the player's bubbles, Save-Me Hearts and score multiplier at the top of many pages. */
struct StashWidgets {
    Widget* bubbleImage;         /* 0x0 */
    Widget* bubbleBox;           /* 0x4 */
    Widget* heartImage;          /* 0x8 */
    Widget* heartBox;            /* 0xc */
    Widget* bubbleText;          /* 0x10 */
    Widget* heartText;           /* 0x14 */
    Widget* multiplierText;      /* 0x18 */
    AwardAnimHighlight highlight; /* 0x1c */
    int extraMultiplier;         /* 0x4c */

    void SetTransition(u32 transition) {
        heartText->transition = transition;
        multiplierText->transition = transition;
        bubbleText->transition = transition;
        heartImage->transition = transition;
        bubbleImage->transition = transition;
        heartBox->transition = transition;
        bubbleBox->transition = transition;
    }

    /** ORIGINAL BEHAVIOR: "Multipler" is the original spelling. The three texts are shared by all pages. */
    static char* GetBubbleString() {
        static char sString[32];
        return sString;
    }
    static char* GetHeartString() {
        static char sString[32];
        return sString;
    }
    static char* GetMultiplerString() {
        static char sString[32];
        return sString;
    }

    /** Connecting to Facebook raises the multiplier by 5. */
    void OnBeginEnter() {
        extraMultiplier = Resource::FacebookHasPublishPermissions() ? 5 : 0;
        highlight.Reset();
        Refresh();
    }
    void Init(Page* page, float x, float y, u32 transition);
    void RenderFramePostMenu2D(PrimitiveBuffer* buffer);
    void Refresh();
    void SetVisible(bool visible);
};

/** The panel ("Poppit") behind the shop and the confirmation pages. It glides from place to place. */
struct Poppit {
    int image;                   /* 0x0: 4 the normal one, 14 a golden one */
    bool visible;                /* 0x4 */
    float moveTime;              /* 0x8 */
    float fade;                  /* 0xc */
    float shown;                 /* 0x10: 0 hidden, 1 at its place */
    FVec2 position, size;        /* 0x14 */
    FVec2 targetPosition, targetSize;   /* 0x24 */
    FVec2 hiddenPosition, hiddenSize;   /* 0x34: where it comes from */
    FVec2 movePosition, moveSize;       /* 0x44: what is left to go */

    void Render(PrimitiveBuffer* buffer);
    void SetVisible(bool show) {
        if (visible != show) {
            visible = show;
            fade = 1.0f - fade;
        }
    }
    /** Puts it somewhere at once, and lets it go back there when it is hidden. */
    void Place(const FVec2& newPosition, const FVec2& newSize) {
        position = newPosition;
        size = newSize;
        hiddenPosition = newPosition;
        hiddenSize = newSize;
    }
    void MoveTo(const FVec2& newPosition, const FVec2& newSize) {
        moveTime = 0;
        targetPosition = newPosition;
        targetSize = newSize;
        movePosition = newPosition - position;
        moveSize = newSize - size;
    }
};

}
