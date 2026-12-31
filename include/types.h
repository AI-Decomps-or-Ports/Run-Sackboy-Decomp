#pragma once

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

struct FVec1 { float x; };
struct FVec2 {
    float x, y;
    FVec2() : x(0.0f), y(0.0f) {}
    FVec2(float newX, float newY) : x(newX), y(newY) {}
};
struct FVec3 {
    float x, y, z;
    FVec3() : x(0.0f), y(0.0f), z(0.0f) {}
    FVec3(float newX, float newY, float newZ) : x(newX), y(newY), z(newZ) {}
};
struct FVec4 {
    float x, y, z, w;
    FVec4() : x(0.0f), y(0.0f), z(0.0f), w(0.0f) {}
    FVec4(float newX, float newY, float newZ, float newW) : x(newX), y(newY), z(newZ), w(newW) {}
};
/** Four 0..255 numbers that stand for 0..1. */
struct UBNVec4 {
    union {
        struct { u8 x, y, z, w; };
        u8 m[4];
    };
    UBNVec4() : x(0), y(0), z(0), w(0) {}
    /** The lowest byte is the first component (red). */
    void Set(u32 colour) {
        m[0] = colour;
        m[1] = colour >> 8;
        m[2] = colour >> 16;
        m[3] = colour >> 24;
    }
};
struct Matrix44 { float m[4][4]; };

/** Bytes of a class that no matched function has explained yet. */
#define UNKNOWN(from, to) char unknown_##from[to - from]
