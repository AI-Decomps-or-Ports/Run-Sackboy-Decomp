#pragma once
#include "types.h"

/* The menu pages that Game, FrontEnd and StickerBook contain, by size only. Their real layout belongs to the Menu code. */
namespace Menu {
class Page;
#define MENU_PAGE(Name, size) class Name { public: Name(); char unknown_0[size]; }
MENU_PAGE(Main, 0x35f8);
MENU_PAGE(StickerBook, 0xeb0);
#undef MENU_PAGE
}
