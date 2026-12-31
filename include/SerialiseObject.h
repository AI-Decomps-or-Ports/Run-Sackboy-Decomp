#pragma once
#include "types.h"

/* The original uses std::string and std::vector from the NDK's libstdc++. The build has no include path for that library's
 * headers, so the few members needed are declared here, with its layout and its names. */
inline void* operator new(unsigned int size, void* place) throw() { return place; }

namespace std {
template <class T> class allocator {};
template <class C> struct char_traits;
template <class C, class Traits, class Allocator> class basic_string;
typedef basic_string<char, char_traits<char>, allocator<char> > string;
}

namespace __gnu_cxx {
inline int __exchange_and_add(volatile int* value, int amount) {
    return __atomic_fetch_add(value, amount, __ATOMIC_ACQ_REL);
}

template <class Iterator, class Container> struct __normal_iterator {
    Iterator current;
    explicit __normal_iterator(const Iterator& i) : current(i) {}
};
}

namespace std {
template <> struct char_traits<char> {
    static u32 length(const char* text) { return __builtin_strlen(text); }
};

/** Shared, counted text; the pointer is to the text, and the header is before it. */
template <> class basic_string<char, char_traits<char>, allocator<char> > {
public:
    struct _Rep {
        u32 length;
        u32 capacity;
        int references;
        static u32 _S_empty_rep_storage[];

        static _Rep& _S_empty_rep() { return *(_Rep*)(void*)&_S_empty_rep_storage; }
        void _M_destroy(const allocator<char>& a);
        void _M_dispose(const allocator<char>& a) {
            if (__builtin_expect(this != &_S_empty_rep(), false))
                if (__gnu_cxx::__exchange_and_add(&references, -1) <= 0)
                    _M_destroy(a);
        }
    };
    char* text;

    basic_string() : text((char*)&_Rep::_S_empty_rep_storage[3]) {}
    ~basic_string() { _M_rep()->_M_dispose(allocator<char>()); }

    _Rep* _M_rep() const { return (_Rep*)text - 1; }
    basic_string& assign(const char* newText, u32 length);
    basic_string& operator=(const char* newText) { return assign(newText, char_traits<char>::length(newText)); }
    u32 length() const { return _M_rep()->length; }
    bool empty() const { return length() == 0; }
};

template <class T, class Allocator = allocator<T> > class vector {
public:
    T* start;
    T* finish;
    T* endOfStorage;

    vector() : start(0), finish(0), endOfStorage(0) {}
    ~vector() {
        if (start)
            operator delete(start);
    }
    void push_back(const T& value) {
        if (finish != endOfStorage) {
            ::new ((void*)finish) T(value);
            ++finish;
        } else {
            _M_insert_aux(__gnu_cxx::__normal_iterator<T*, vector>(finish), value);
        }
    }
    void _M_insert_aux(__gnu_cxx::__normal_iterator<T*, vector> position, const T& value);
};
}

/** A tuning value that can be read from a text file by its name. */
struct SerialiseValue {
    enum Type { TYPE_INT = 0, TYPE_FLOAT = 1, TYPE_VEC2 = 2, TYPE_VEC3 = 3, TYPE_VEC4 = 4, TYPE_5 = 5, TYPE_HEADING = 6 };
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
    /** A line that only separates groups of values when the settings are written as text. */
    void AddHeading(const char* text) { values.push_back(SerialiseValue(SerialiseValue::TYPE_HEADING, 0, 0, text)); }
};
