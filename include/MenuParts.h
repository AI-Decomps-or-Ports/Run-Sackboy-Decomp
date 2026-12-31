#pragma once
#include "AppMainInline.h"
#include "Menu.h"
#include <stdio.h>
#include <string.h>

/** Plays a menu sound once at normal volume. */
inline void PlaySound(int sound) { AudioFX::Play((AudioFX::ID)sound, 1.0f, 1.0f, false, false); }

namespace Menu {

/** Colours (ABGR) and other values that the pages use. In the original these are separate static variables of AppMain.cpp,
    filled at start-up, which the compiler put into one block; the names are not in the library. */
struct MenuColours {
    u32 values[39];              /* 0x0, see MenuColour */
    FVec4 tether;                /* 0x9c */
    UNKNOWN(0xac, 0x1f0);
    MenuColours();
};
static MenuColours g_menuColours;

/** Index into MenuColours::values. */
enum MenuColour {
    COLOUR_BLUE,                 /* a button */
    COLOUR_PINK                  /* a button that is being pressed */
};
static inline const u32& Colour(MenuColour colour) { return g_menuColours.values[colour]; }

const u32 COLOUR_WHITE = 0xffffffff;
const u32 COLOUR_BLACK = 0xff000000;

enum AwardAnimHighlightType { HIGHLIGHT_0, HIGHLIGHT_BUBBLES, HIGHLIGHT_WHOLE };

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

    AwardAnimHighlight() : partSize(MakeVec2(0, 0)), position(MakeVec2(0, 0)) {}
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

    void Init(Page* page, float x, float y, u32 transition);
    void RenderFramePostMenu2D(PrimitiveBuffer* buffer);
    void Refresh();
    void SetVisible(bool visible);
};

/** The list of the three missions. */
struct MissionWidgets {
    UNKNOWN(0x0, 0xb40);

    MissionWidgets();
    void Init(Page* page, float x, float y, bool flag, u32 transition, u32 unknown);
    void OnBeginEnter(u32 unknown);
    void OnUpdate(float deltaTime);
    void OnRelease(Widget* widget);
    void SetVisible(bool visible);
    void CenterBackgroundX(bool centre);
    void SetAllSkipButtonsEnabled(bool enabled);
    bool HandlePurchase();
};

}
