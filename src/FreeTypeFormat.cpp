#include <string.h>

#include "FreeTypeFont.h"

struct FreeTypeFormatLine {
    char* text;
    u16 width;
};

/** A text cut into lines. */
struct FreeTypeFormatData {
    int count;                   /* 0x0 */
    FreeTypeFormatLine* lines;   /* 0x4 */
    char* text;                  /* 0x8: all lines, each with its closing zero */
};

extern int g_formatStart[1024], g_formatEnd[1024];
extern u16 g_formatWidth[1024];

/** Copies a text without everything between '<' and '>'. */
char* FreeTypeFormatStripHTML(const char* text, u32 maxLength) {
    u32 length = 0;
    while (length < maxLength && text[length])
        length++;
    int size = length;
    char* out = new char[size + 1];
    int count = 0;
    for (int i = 0; i < size;) {
        if (text[i] == '<') {
            while (i < size && text[i] != '>')
                i++;
            if (i < size)
                i++;
        } else {
            out[count++] = text[i++];
        }
    }
    out[count] = 0;
    return out;
}

/** End of the piece of text that is tried first: the end of the line, or 128 characters. */
static inline int FindLineEnd(const char* text, int start, u32 length) {
    int end = start;
    while ((u32)end < length) {
        if (text[end] == 0 || text[end] == '\n' || text[end] == '\r' || end - start >= 128)
            break;
        end++;
    }
    return end;
}

/** One character back; in UTF-8 that can be several bytes.
 *  ORIGINAL BEHAVIOR: it also goes over the first byte, so it ends one byte too early after each such character. */
static inline int StepBack(const char* text, int start, int position) {
    if (position > start) {
        position--;
        if (position > start && (signed char)text[position] < 0) {
            position--;
            if ((signed char)text[position] < 0) {
                position--;
                if ((signed char)text[position] < 0) {
                    position--;
                    if ((signed char)text[position] < 0)
                        position--;
                }
            }
        }
    }
    return position;
}

/** Breaks a text into lines that fit a width.
 *  ORIGINAL BEHAVIOR: the texts of an earlier call (data.text) are never freed. */
bool FreeTypeFormat(const char* text, FreeTypeFormatData& data, FreeTypeFont* font, int size, int maxWidth, u32 length,
                    bool stripHTML) {
    if (data.lines) {
        delete[] data.lines;
        data.lines = 0;
    }
    data.count = 0;
    if (stripHTML)
        text = FreeTypeFormatStripHTML(text, length);

    int end = FindLineEnd(text, 0, length);
    int start = 0;
    int total = 0;
    bool force = false;
    while ((u32)start < length && text[start]) {
        FreeTypeFont::Metrics metrics;
        if (end > start)
            font->GetMetrics(text + start, size, metrics, FreeTypeFont::JUSTIFY_LEFT, end - start);
        else
            metrics.width = 0;
        if (metrics.width <= maxWidth || force) {
            g_formatStart[data.count] = start;
            g_formatEnd[data.count] = end;
            g_formatWidth[data.count] = metrics.width;
            data.count++;
            total += end - start + 1;
            start = end;
            while ((u32)start < length && (text[start] == '\t' || text[start] == ' '))
                start++;
            if (text[start] == '\r')
                start++;
            if (text[start] == '\n')
                start++;
            end = FindLineEnd(text, start, length);
            force = false;
            continue;
        }
        int next = StepBack(text, start, end);
        while (next > start && text[next] != '\t' && text[next] != ' ')
            next = StepBack(text, start, next);
        if (next != start) {
            end = next;
            continue;
        }
        /* One long word: cut it, in steps that depend on how much too long it is. */
        int steps = 1;
        if (end - start > 1) {
            int average = metrics.width / (end - start);
            if (average > 0) {
                steps = (metrics.width - maxWidth) / average >> 1;
                if (steps < 1)
                    steps = 1;
            }
        }
        next = end;
        do {
            next = StepBack(text, start, next);
        } while (--steps);
        force = next == start;
        if (next != start)
            end = next;
    }

    data.lines = new FreeTypeFormatLine[data.count];
    data.text = new char[total];
    int position = 0;
    for (int i = 0; i < data.count; i++) {
        data.lines[i].text = data.text + position;
        int count = g_formatEnd[i] - g_formatStart[i];
        if (count > 0) {
            memcpy(data.text + position, text + g_formatStart[i], count);
            position += count;
        }
        data.text[position] = 0;
        position++;
        data.lines[i].width = g_formatWidth[i];
    }
    if (text && stripHTML)
        delete[] text;
    return true;
}
