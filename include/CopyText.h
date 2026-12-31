#pragma once
#include <string.h>

/** Copies a text with its closing zero. */
static inline void CopyText(char* out, const char* text) { memcpy(out, text, strlen(text) + 1); }
