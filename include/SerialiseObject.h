#pragma once
#include <string>
#include <vector>

#include "types.h"

/** A tuning value that can be read from a text file by its name. */
struct SerialiseValue {
    enum Type { TYPE_INT = 0, TYPE_FLOAT = 1, TYPE_VEC2 = 2, TYPE_VEC3 = 3, TYPE_VEC4 = 4, TYPE_STRING = 5, TYPE_HEADING = 6 };
    int type;                /* 0x0, Type */
    void* address;           /* 0x4 */
    const char* name;        /* 0x8 */
    const char* description; /* 0xc */

    SerialiseValue(Type type, void* address, const char* name, const char* description)
        : type(type), address(address), name(name), description(description) {}
};

/** A set of tuning values. All sets are in one list, so that a file can change any of them. */
class SerialiseObject {
public:
    bool loaded;                         /* 0x4 */
    std::string path;                    /* 0x8: the file it was read from */
    std::vector<SerialiseValue> values;  /* 0xc */
    SerialiseObject* next;               /* 0x18 */
    SerialiseObject* previous;           /* 0x1c */

    static SerialiseObject* g_pList;

    SerialiseObject() : loaded(false), previous(0) {
        next = g_pList;
        g_pList = this;
        if (next)
            next->previous = this;
    }
    virtual ~SerialiseObject() {
        if (next)
            next->previous = previous;
        if (previous)
            previous->next = next;
        if (g_pList == this)
            g_pList = next;
    }

    bool SerialiseIn(const char* path);
    bool SerialiseIn(const char* text, u32 size);

protected:
    void Add(int* address, const char* name, const char* description) {
        values.push_back(SerialiseValue(SerialiseValue::TYPE_INT, address, name, description));
    }
    void Add(float* address, const char* name, const char* description) {
        values.push_back(SerialiseValue(SerialiseValue::TYPE_FLOAT, address, name, description));
    }
    void Add(FVec3* address, const char* name, const char* description) {
        values.push_back(SerialiseValue(SerialiseValue::TYPE_VEC3, address, name, description));
    }
    void Add(FVec4* address, const char* name, const char* description) {
        values.push_back(SerialiseValue(SerialiseValue::TYPE_VEC4, address, name, description));
    }
    void Add(std::string* address, const char* name, const char* description) {
        values.push_back(SerialiseValue(SerialiseValue::TYPE_STRING, address, name, description));
    }
    /** A line that only separates groups of values when the settings are written as text. */
    void AddHeading(const char* text) { values.push_back(SerialiseValue(SerialiseValue::TYPE_HEADING, 0, 0, text)); }
};
