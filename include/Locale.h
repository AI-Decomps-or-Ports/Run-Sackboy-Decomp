#pragma once
#include "types.h"

/** The text file ("bin"): a header, the names of the languages, then one row for each text. All offsets count from the start of
 *  the file. */
struct Locale {
    u32 unknown0;
    u32 count;              /* 0x4: number of languages */
    int defaultLocale;      /* 0x8 */
    int stringCount;        /* 0xc */
    u32 rowSize;            /* 0x10: not in the file, filled in after loading */
    u32 unknown14[3];

    /** Offsets of the names of the languages; they follow the header. */
    const u32* GetIsoCodes() const { return (const u32*)(this + 1); }

    /** Text for one id: a hash, then the offset of the text in each language. */
    const u32* GetRow(int index) const { return (const u32*)((const char*)this + index * rowSize + count * 4 + 0x20); }
    const char* GetIsoCode(int locale) const { return (const char*)(GetIsoCodes()[locale] + (u32)this); }

    int GetLocaleIndex(const char* name, bool ignoreRegion, bool useDefault) const;
};

/** How thousands are separated. */
enum DecimalMark {
    MARK_COMMA,
    MARK_DOT,
    MARK_SPACE,
    MARK_COMMA_FROM_10000,  /* four digits are written without a separator */
    MARK_SPACE_FROM_10000,
    MARK_DOT_FROM_10000
};

int GetDefaultLocale();
bool LoadLocaleStrings(const char* name);
const char* GetLoc(int stringId, int locale);
int FindLocale(const char* name, bool ignoreRegion, bool useDefault);
int FindString(u32 hash);
void CacheLocalesFormatDecMark();
int GetCachedLocalesFormatDecMark();
const char* GetLocIsoCode(int locale);
