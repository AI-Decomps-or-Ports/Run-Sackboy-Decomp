#include "Locale.h"

#include "CopyText.h"
#include "Resource.h"

int g_CachedFormatDecMark;

static Locale* s_locale;

/** Compares without regard to case.
 *  ORIGINAL BEHAVIOR: it sets bit 5 of both characters, which also makes some signs equal ('-' and '\r', '@' and '`'). */
static inline bool EqualNoCase(const char* a, const char* b, u32 max = 0x7fffffff) {
    u32 lengthA = strlen(a);
    u32 lengthB = strlen(b);
    u32 length = lengthA > lengthB ? lengthB : lengthA;
    if (length < max) {
        if (lengthA != lengthB)
            return false;
        max = length;
    }
    for (u32 i = 0; i < max; i++)
        if ((a[i] | 0x20) != (b[i] | 0x20))
            return false;
    return true;
}

int GetDefaultLocale() { return s_locale->defaultLocale; }

bool LoadLocaleStrings(const char* name) {
    u32 size = 0;
    s_locale = (Locale*)Resource::LoadFile(name, "bin", size);
    if (!s_locale)
        return false;
    s_locale->rowSize = s_locale->count * 4 + 4;
    return true;
}

const char* GetLoc(int stringId, int locale) {
    return (const char*)(s_locale->GetRow(stringId)[locale + 1] + (u32)s_locale);
}

int FindLocale(const char* name, bool ignoreRegion, bool useDefault) {
    return s_locale->GetLocaleIndex(name, ignoreRegion, useDefault);
}

int FindString(u32 hash) {
    for (int i = 0; i < s_locale->stringCount; i++)
        if (s_locale->GetRow(i)[0] == hash)
            return i;
    return -1;
}

/** Chooses how numbers are written in the current language. */
void CacheLocalesFormatDecMark() {
    const char* code = s_locale->GetIsoCode(Resource::GetLocale());
    if (EqualNoCase(code, "en"))
        g_CachedFormatDecMark = MARK_COMMA;
    else if (EqualNoCase(code, "en-us"))
        g_CachedFormatDecMark = MARK_COMMA;
    else if (EqualNoCase(code, "zh-hans"))
        g_CachedFormatDecMark = MARK_COMMA;
    else if (EqualNoCase(code, "zh-hant"))
        g_CachedFormatDecMark = MARK_COMMA;
    else if (EqualNoCase(code, "jp"))
        g_CachedFormatDecMark = MARK_COMMA;
    else if (EqualNoCase(code, "ko"))
        g_CachedFormatDecMark = MARK_COMMA;
    else if (EqualNoCase(code, "ru"))
        g_CachedFormatDecMark = MARK_SPACE;
    else if (EqualNoCase(code, "fr"))
        g_CachedFormatDecMark = MARK_SPACE;
    else if (EqualNoCase(code, "fi"))
        g_CachedFormatDecMark = MARK_SPACE;
    else if (EqualNoCase(code, "es"))
        g_CachedFormatDecMark = MARK_SPACE_FROM_10000;
    else if (EqualNoCase(code, "pt-pt"))
        g_CachedFormatDecMark = MARK_SPACE_FROM_10000;
    else if (EqualNoCase(code, "pl"))
        g_CachedFormatDecMark = MARK_SPACE_FROM_10000;
    else if (EqualNoCase(code, "sv"))
        g_CachedFormatDecMark = MARK_DOT_FROM_10000;
    else if (EqualNoCase(code, "no"))
        g_CachedFormatDecMark = MARK_DOT_FROM_10000;
    else if (EqualNoCase(code, "nb"))
        g_CachedFormatDecMark = MARK_DOT_FROM_10000;
    else if (EqualNoCase(code, "es-mx"))
        g_CachedFormatDecMark = MARK_COMMA_FROM_10000;
    else
        g_CachedFormatDecMark = MARK_DOT;
}

int GetCachedLocalesFormatDecMark() { return g_CachedFormatDecMark; }

const char* GetLocIsoCode(int locale) { return s_locale->GetIsoCode(locale); }

/** Position of a language in the file. With ignoreRegion, "en-AU" also finds "en", and then any "en-..". */
int Locale::GetLocaleIndex(const char* name, bool ignoreRegion, bool useDefault) const {
    if (!name)
        return defaultLocale;
    for (u32 i = 0; i < count; i++)
        if (EqualNoCase(GetIsoCode(i), name))
            return i;
    if (ignoreRegion) {
        char language[32];
        CopyText(language, name);
        int length = strlen(name);
        for (int i = 0; i < length; i++) {
            if (name[i] == '-' || name[i] == '_') {
                language[i] = 0;
                break;
            }
        }
        for (u32 i = 0; i < count; i++)
            if (EqualNoCase(GetIsoCode(i), language))
                return i;
        for (u32 i = 0; i < count; i++) {
            int end = strlen(name);
            for (int j = 0; j < end; j++) {
                if (name[j] == '-' || name[j] == '_') {
                    end = j;
                    break;
                }
            }
            if (EqualNoCase(GetIsoCode(i), name, end))
                return i;
        }
    }
    return useDefault ? defaultLocale : -1;
}
