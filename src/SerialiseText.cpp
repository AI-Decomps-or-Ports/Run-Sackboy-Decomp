/* Reading the text files with the tuning values. */
#include "SerialiseObject.h"

#include <stdlib.h>
#include <string.h>

/** The next word of a line, or "=". Null at the end of the text. The text of the last word is overwritten. */
inline const char* GetNextToken(u32& position, u32 size, const char* text) {
    static char tmpstr[128];
    if (position >= size)
        return 0;
    char c;
    while ((c = text[position]) == '\t' || c == ' ') {
        if (position >= size)
            break;
        position++;
    }
    if (c == '=') {
        position++;
        return "=";
    }
    int length = 0;
    if (c > ' ' && position < size) {
        do {
            tmpstr[length++] = c;
            position++;
            if (position >= size)
                break;
            c = text[position];
        } while (c != '=' && c > ' ');
    }
    tmpstr[length] = 0;
    return tmpstr;
}

/** Reads lines like "Name = 1.5" and sets the values of these names. A line that starts with a slash is a comment.
 *  ORIGINAL BEHAVIOR: returns true only if nothing but empty lines or comments follow the last value. */
bool SerialiseObject::SerialiseIn(const char* text, u32 size) {
    loaded = true;
    u32 position = 0;
    while (position < size) {
        /* Goes to the next line with a name on it. */
        for (;;) {
            if (position >= size)
                return true;
            char c = text[position];
            if (c == '/') {
                while (position < size && c != '\n' && c != '\r')
                    c = text[++position];
            }
            if (c > ' ')
                break;
            position++;
        }
        const char* name = GetNextToken(position, size, text);
        int index = -1;
        for (u32 i = 0; i < values.size(); i++)
            if (values[i].name && strcmp(values[i].name, name) == 0) {
                index = i;
                break;
            }
        if (index != -1 && strcmp(GetNextToken(position, size, text), "=") == 0) {
            if (values[index].type == SerialiseValue::TYPE_INT)
                *(int*)values[index].address = atoi(GetNextToken(position, size, text));
            if (values[index].type == SerialiseValue::TYPE_FLOAT)
                *(float*)values[index].address = atof(GetNextToken(position, size, text));
            if (values[index].type == SerialiseValue::TYPE_VEC2) {
                ((FVec2*)values[index].address)->x = atof(GetNextToken(position, size, text));
                ((FVec2*)values[index].address)->y = atof(GetNextToken(position, size, text));
            }
            if (values[index].type == SerialiseValue::TYPE_VEC3) {
                ((FVec3*)values[index].address)->x = atof(GetNextToken(position, size, text));
                ((FVec3*)values[index].address)->y = atof(GetNextToken(position, size, text));
                ((FVec3*)values[index].address)->z = atof(GetNextToken(position, size, text));
            }
            if (values[index].type == SerialiseValue::TYPE_VEC4) {
                ((FVec4*)values[index].address)->x = atof(GetNextToken(position, size, text));
                ((FVec4*)values[index].address)->y = atof(GetNextToken(position, size, text));
                ((FVec4*)values[index].address)->z = atof(GetNextToken(position, size, text));
                ((FVec4*)values[index].address)->w = atof(GetNextToken(position, size, text));
            }
            if (values[index].type == SerialiseValue::TYPE_STRING)
                *(std::string*)values[index].address = GetNextToken(position, size, text);
        }
        while (text[position] != '\n' && text[position] != '\r') {
            if (position >= size)
                break;
            position++;
        }
    }
    return false;
}
