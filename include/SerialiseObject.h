#pragma once
#include "types.h"
#include <string>
#include <vector>

/** Base of everything whose settings come from a text file: a list of named fields. */
class SerialiseObject {
public:
    /* 0x0: virtual functions */
    int unknown4;                /* 0x4 */
    std::string name;            /* 0x8, probably */
    std::vector<void*> fields;   /* 0xc; the real element type is not known */
    SerialiseObject* next;       /* 0x18 */
    SerialiseObject* prev;       /* 0x1c */

    static SerialiseObject* g_pList;

    inline virtual ~SerialiseObject() {
        if (next)
            next->prev = prev;
        if (prev)
            prev->next = next;
        if (g_pList == this)
            g_pList = next;
    }
};
