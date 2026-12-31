// The part of AppMain.cpp that comes before the limit for duplicated loops was used up, see tools/build.py.
#include <stdio.h>
#include <string.h>

#include "Locale.h"

namespace AppMain {
/** Writes a number with the separators of the language, for example 12.345. */
void FormatKNumberString(int number, char* outText) {
    int digits = 1;
    for (int rest = number; rest >= 10; rest /= 10)
        digits++;
    if (digits > 16)
        return;
    char plain[16];
    sprintf(plain, "%d", number);
    int format = GetCachedLocalesFormatDecMark();
    char separator = ',';
    if (format == 1)
        separator = '.';
    else if (format == 2 || format == 4)
        separator = ' ';
    /* Builds the text from its end. */
    char reversed[20];
    int group = 0;
    int length = 0;
    for (int i = digits; i > 0; i--) {
        reversed[length++] = plain[i - 1];
        group++;
        if (group >= 3 && i - 1 > 0 && ((format == 4 && digits > 4) || format != 4 || group > 3)) {
            reversed[length++] = separator;
            group = 0;
        }
    }
    reversed[length] = 0;
    int written = 0;
    while (length > 0)
        outText[written++] = reversed[--length];
    outText[written] = 0;
}
}
