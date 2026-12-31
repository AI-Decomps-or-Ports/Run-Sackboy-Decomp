#pragma once
#include <string>
#include <vector>

#include "types.h"

/** What kind of variable a SerialiseValue points to. */
enum SerialiseType {
    SERIALISE_INT = 0,
    SERIALISE_FLOAT = 1,
    SERIALISE_VEC3 = 3,
    SERIALISE_HEADING = 6  /**< a line of text that separates groups */
};

/** A variable that can be set by name from a settings file. */
struct SerialiseValue {
    SerialiseType type;
    void* value;
    const char* name;
    const char* description;

    SerialiseValue(SerialiseType type, void* value, const char* name, const char* description)
        : type(type), value(value), name(name), description(description) {}
};

/** A group of settings that is read from a text file. */
class SerialiseObject {
public:
    bool loaded;                         /* 0x4 */
    std::string fileName;                /* 0x8 */
    std::vector<SerialiseValue> values;  /* 0xc */
    SerialiseObject* next;               /* 0x18: list of every object, newest first */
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

    void RegisterHeading(const char* text) { values.push_back(SerialiseValue(SERIALISE_HEADING, 0, 0, text)); }
    void Register(int* value, const char* name, const char* description) {
        values.push_back(SerialiseValue(SERIALISE_INT, value, name, description));
    }
    void Register(FVec3* value, const char* name, const char* description) {
        values.push_back(SerialiseValue(SERIALISE_VEC3, value, name, description));
    }
    void Register(float* value, const char* name, const char* description) {
        values.push_back(SerialiseValue(SERIALISE_FLOAT, value, name, description));
    }

    bool SerialiseIn(const char* path);
    bool SerialiseIn(const char* text, u32 size);
};
