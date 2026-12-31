#pragma once
#include <stdio.h>

#include "Locale.h"

/** Writes a number with thousands separators. */
__attribute__((used)) inline void PrintNumber(int number, char* text) {
    switch (GetCachedLocalesFormatDecMark()) {
        case MARK_COMMA:
            if (number < 1000)
                sprintf(text, "%d", number);
            else if (number < 1000000)
                sprintf(text, "%d,%03d", number / 1000, number % 1000);
            else
                sprintf(text, "%d,%03d,%03d", number / 1000000, number % 1000000 / 1000, number % 1000);
            break;
        case MARK_DOT:
        default:
            if (number < 1000)
                sprintf(text, "%d", number);
            else if (number < 1000000)
                sprintf(text, "%d.%03d", number / 1000, number % 1000);
            else
                sprintf(text, "%d.%03d.%03d", number / 1000000, number % 1000000 / 1000, number % 1000);
            break;
        case MARK_SPACE:
            if (number < 1000)
                sprintf(text, "%d", number);
            else if (number < 1000000)
                sprintf(text, "%d %03d", number / 1000, number % 1000);
            else
                sprintf(text, "%d %03d %03d", number / 1000000, number % 1000000 / 1000, number % 1000);
            break;
        case MARK_COMMA_FROM_10000:
            if (number < 10000)
                sprintf(text, "%d", number);
            else if (number < 1000000)
                sprintf(text, "%d,%03d", number / 1000, number % 1000);
            else
                sprintf(text, "%d,%03d,%03d", number / 1000000, number % 1000000 / 1000, number % 1000);
            break;
        case MARK_SPACE_FROM_10000:
            if (number < 10000)
                sprintf(text, "%d", number);
            else if (number < 1000000)
                sprintf(text, "%d %03d", number / 1000, number % 1000);
            else
                sprintf(text, "%d %03d %03d", number / 1000000, number % 1000000 / 1000, number % 1000);
            break;
        case MARK_DOT_FROM_10000:
            if (number < 10000)
                sprintf(text, "%d", number);
            else if (number < 1000000)
                sprintf(text, "%d.%03d", number / 1000, number % 1000);
            else
                sprintf(text, "%d.%03d.%03d", number / 1000000, number % 1000000 / 1000, number % 1000);
            break;
    }
}
