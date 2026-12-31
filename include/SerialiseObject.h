#pragma once
#include <string>
#include <vector>

#include "types.h"

/** A tuning value that can be read from a text file by its name. */
struct SerialiseValue {
    enum Type { TYPE_INT = 0, TYPE_FLOAT = 1, TYPE_VEC3 = 3 };
    Type type;               /* 0x0 */
    void* address;           /* 0x4 */
    const char* name;        /* 0x8 */
    const char* description; /* 0xc */

    SerialiseValue(Type type, void* address, const char* name, const char* description)
        : type(type), address(address), name(name), description(description) {}
};

/** A set of tuning values. All sets are in one list, so that a file can change any of them. */
class SerialiseObject {
public:
    bool unknown4;                       /* 0x4 */
    std::string path;                    /* 0x8, probably the file it was read from */
    std::vector<SerialiseValue> values;  /* 0xc */
    SerialiseObject* next;               /* 0x18 */
    SerialiseObject* previous;           /* 0x1c */

    static SerialiseObject* g_pList;

    SerialiseObject() : unknown4(false), previous(0) {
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

    void SerialiseIn(const char* path);
    void SerialiseIn(const char* text, u32 size);

protected:
    void Add(int* address, const char* name, const char* description) {
        values.push_back(SerialiseValue(SerialiseValue::TYPE_INT, address, name, description));
    }
    void Add(float* address, const char* name, const char* description) {
        values.push_back(SerialiseValue(SerialiseValue::TYPE_FLOAT, address, name, description));
    }
};
