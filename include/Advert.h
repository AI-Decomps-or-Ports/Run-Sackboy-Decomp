#pragma once
#include <stdio.h>
#include <string.h>

#include "types.h"

/** Pictures and texts that the game's web server offers for the loading screen. */
namespace Advert {

/** Identifies a picture; its file name is made from it. */
struct UID {
    u32 words[4];

    const char* GetFilename() {
        static char uidstr[0x40];
        sprintf(uidstr, "%x_%x_%x_%x.pad", words[0], words[1], words[2], words[3]);
        return uidstr;
    }
    bool operator==(const UID& other) const {
        return words[0] == other.words[0] && words[1] == other.words[1] && words[2] == other.words[2] &&
               words[3] == other.words[3];
    }
};

/** The file "ad.cat": which adverts there are, for one language. */
struct Catalog {
    enum { MAGIC = 0xadca7a16, MAX_ADVERTS = 16, MAX_TEXTS = 16 };

    u32 magic;                   /* 0x0 */
    u32 size;                    /* 0x4, of all of this */
    u32 advertCount;             /* 0x8 */
    u32 textCount;               /* 0xc */
    char locale[0x10];           /* 0x10 */
    UID adverts[MAX_ADVERTS];    /* 0x20 */
    char texts[MAX_TEXTS][0x100];  /* 0x120 */

    Catalog() {
        memset(this, 0, sizeof(Catalog));
        magic = MAGIC;
        size = sizeof(Catalog);
    }
};

/** Start of an advert file; two JPEGs follow, the picture and its transparency. */
struct Data {
    enum { MAGIC = 0x00adda7a };

    u32 magic;                   /* 0x0 */
    u32 pictureOffset;           /* 0x4 */
    u32 pictureSize;             /* 0x8 */
    u32 alphaSize;               /* 0xc */
};

}
