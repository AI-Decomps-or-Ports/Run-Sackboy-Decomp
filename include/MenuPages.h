#pragma once
#include "types.h"

/* The menu pages that Game, FrontEnd and StickerBook contain, by size only. Their real layout belongs to the Menu code. */
namespace Menu {
class Page;
#define MENU_PAGE(Name, size) class Name { public: Name(); char unknown_0[size]; }
#ifdef MENU_REAL_MAIN
/* MenuMain.h needs FrontEnd.h and defines the real page after it. */
MENU_PAGE(MainStorage, 0x35f4);
#else
MENU_PAGE(Main, 0x35f4);
typedef Main MainStorage;
#endif
#ifdef MENU_REAL_STICKER_BOOK
/* The same for MenuStickerBook.h. */
MENU_PAGE(StickerBookStorage, 0xeb0);
#else
MENU_PAGE(StickerBook, 0xeb0);
#endif
#undef MENU_PAGE
}
