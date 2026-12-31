#pragma once
#include "types.h"

/** A colour of the menu, as ABGR. In the original every file that includes this header (AppMain.cpp with all menu pages, GameConfig.cpp
 *  and Player.cpp) has a copy of each colour, filled at start-up, used or not. The names are not in the library. */
struct Colour {
    u32 value;
    Colour(u32 red, u32 green, u32 blue) : value(red | green << 8 | blue << 16 | 0xff000000) {}
    operator u32() const { return value; }
};

/** All colours: MENU_COLOUR(name, place in the block of AppMain.cpp, red, green, blue). */
#define MENU_COLOUR_LIST_1(MENU_COLOUR)                                                                              \
    MENU_COLOUR(COLOUR_BLUE, 0, 0x33, 0xa6, 0xfd)          /* a button */                                          \
    MENU_COLOUR(COLOUR_PINK, 1, 0xff, 0x76, 0xff)          /* a button that is being pressed */                    \
    MENU_COLOUR(COLOUR_SPECIAL, 2, 0xe2, 0x00, 0xd0)       /* the buttons that skip a mission and take a reward */ \
    MENU_COLOUR(COLOUR_3, 3, 0x1e, 0x32, 0x57)             /* not used, dark blue */                               \
    MENU_COLOUR(COLOUR_4, 4, 0xff, 0x76, 0xff)             /* not used, the same pink */                           \
    MENU_COLOUR(COLOUR_ITEM, 5, 0x17, 0x2e, 0x57)          /* the panel of something in the shop */                \
    MENU_COLOUR(COLOUR_OFFER, 6, 0x03, 0xdc, 0x56)         /* texts of a sale */                                   \
    MENU_COLOUR(COLOUR_ON, 9, 0x55, 0xb9, 0x49)            /* options that are on */                               \
    MENU_COLOUR(COLOUR_HALF, 10, 0xa6, 0xb3, 0x49)                                                                 \
    MENU_COLOUR(COLOUR_OFF, 11, 0xf7, 0xb0, 0x48)                                                                  \
    MENU_COLOUR(COLOUR_7, 7, 0x60, 0x8c, 0xf5)             /* not used, light blue */                              \
    MENU_COLOUR(COLOUR_8, 8, 0x23, 0x3b, 0x66)             /* not used, dark blue */
#define MENU_COLOUR_LIST_2(MENU_COLOUR)                                                                            \
    MENU_COLOUR(COLOUR_AREA_PRESSED, 12, 0xff, 0x76, 0xff) /* the buttons on the shop's first page */              \
    MENU_COLOUR(COLOUR_AREA, 13, 0x33, 0xa6, 0xfd)                                                                 \
    MENU_COLOUR(COLOUR_ROW, 14, 0x33, 0xa6, 0xfd)          /* what the player has achieved, on the first page */   \
    MENU_COLOUR(COLOUR_ROW_STAR, 15, 0x25, 0x3d, 0x69)                                                             \
    MENU_COLOUR(COLOUR_ROW_PRESSED, 16, 0xff, 0x76, 0xff)                                                          \
    MENU_COLOUR(COLOUR_SCORE_BEHIND, 17, 0xdf, 0x1d, 0x31) /* behind the player's score after a run */             \
    MENU_COLOUR(COLOUR_SCORE_AHEAD, 18, 0x00, 0xe2, 0xb7)

/** The colours of "yeah!" on a costume, by its place in the shop. */
#define COSTUME_COLOUR_LIST(MENU_COLOUR)                                                                    \
    MENU_COLOUR(0xe9, 0x1c, 0xb6), MENU_COLOUR(0xec, 0x8c, 0xba), MENU_COLOUR(0xe8, 0xbe, 0x18),            \
        MENU_COLOUR(0x65, 0x91, 0xc6), MENU_COLOUR(0x7f, 0x7f, 0x7f), MENU_COLOUR(0xfb, 0x13, 0x59),        \
        MENU_COLOUR(0x6a, 0xa1, 0x39), MENU_COLOUR(0x6a, 0xa1, 0x39), MENU_COLOUR(0x0b, 0xc6, 0xc7),        \
        MENU_COLOUR(0x9f, 0x21, 0xce), MENU_COLOUR(0xec, 0x8c, 0xba), MENU_COLOUR(0xd0, 0x1a, 0x0d),        \
        MENU_COLOUR(0xd0, 0xd0, 0xd0)
#define TETHER_COLOUR_VALUES 100 / 255.0f, 187 / 255.0f, 254 / 255.0f, 1.0f

#ifdef MENU_COLOURS_OF_THIS_FILE
/* Player.cpp and GameConfig.cpp: separate objects, as in the original. */
static FVec4 TETHER_COLOUR(TETHER_COLOUR_VALUES);
#define MENU_COLOUR(name, place, red, green, blue) static Colour name(red, green, blue);
MENU_COLOUR_LIST_1(MENU_COLOUR)
static Colour COSTUME_COLOURS[13] = {COSTUME_COLOUR_LIST(Colour)};
MENU_COLOUR_LIST_2(MENU_COLOUR)
#undef MENU_COLOUR
#else
/* AppMain.cpp and the menu pages: in the original they are one source file, whose static variables the compiler put into one block.
   Our pages are separate files, so the block has a name here, and all files share one. */
namespace Menu {
struct MenuColours {
    u32 values[19];              /* 0x0: the colours */
    int latestGroupCollected;    /* 0x4c: group of the special sticker that was found last */
    int latestGroupCompleted;    /* 0x50 */
    u32 values54[16];            /* 0x54 */
    float saveIconTime;          /* 0x94: seconds that the picture for saving still shows */
    int loadingFrame;            /* 0x98, of the spinning loading picture */
    FVec4 tether;                /* 0x9c */
    UNKNOWN(0xac, 0xbc);
    u32 costumes[13];            /* 0xbc */
    char cantAffordText[0x100];  /* 0xf0: written by AppMain::GetCantAffordNeedBubblesString */
    MenuColours();
};
/* The one member of a template exists once in the whole program, and as it is hidden, the files reach it like a static variable. */
template <int block>
struct SharedColours {
    static MenuColours value __attribute__((visibility("hidden")));
};
template <int block>
MenuColours SharedColours<block>::value;
static MenuColours& g_menuColours = SharedColours<0>::value;
inline MenuColours::MenuColours() : tether(TETHER_COLOUR_VALUES) {
#define MENU_COLOUR(name, place, red, green, blue) values[place] = Colour(red, green, blue);
    MENU_COLOUR_LIST_1(MENU_COLOUR)
    MENU_COLOUR_LIST_2(MENU_COLOUR)
#undef MENU_COLOUR
    const Colour colours[13] = {COSTUME_COLOUR_LIST(Colour)};
    for (int i = 0; i < 13; i++)
        costumes[i] = colours[i];
}
#define MENU_COLOUR(name, place, red, green, blue) static const u32& name = g_menuColours.values[place];
MENU_COLOUR_LIST_1(MENU_COLOUR)
MENU_COLOUR_LIST_2(MENU_COLOUR)
#undef MENU_COLOUR
static const FVec4& TETHER_COLOUR = g_menuColours.tether;
static const u32 (&COSTUME_COLOURS)[13] = g_menuColours.costumes;
}
#endif
