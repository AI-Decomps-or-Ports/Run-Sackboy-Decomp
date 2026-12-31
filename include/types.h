#pragma once

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;

struct FVec1 { float x; };
struct FVec2 {
    float x, y;
    FVec2() : x(0.0f), y(0.0f) {}
    FVec2(float x, float y) : x(x), y(y) {}
};
struct FVec3 {
    float x, y, z;
    FVec3() : x(0.0f), y(0.0f), z(0.0f) {}
    FVec3(float x, float y, float z) : x(x), y(y), z(z) {}
};
struct FVec4 {
    float x, y, z, w;
    FVec4() : x(0.0f), y(0.0f), z(0.0f), w(0.0f) {}
    FVec4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
};
inline FVec2 operator+(const FVec2& a, const FVec2& b) { return FVec2(a.x + b.x, a.y + b.y); }
inline FVec2 operator-(const FVec2& a, const FVec2& b) { return FVec2(a.x - b.x, a.y - b.y); }
inline FVec2 operator*(const FVec2& a, float b) { return FVec2(a.x * b, a.y * b); }
inline FVec3 operator+(const FVec3& a, const FVec3& b) { return FVec3(a.x + b.x, a.y + b.y, a.z + b.z); }
inline FVec3 operator-(const FVec3& a, const FVec3& b) { return FVec3(a.x - b.x, a.y - b.y, a.z - b.z); }
inline FVec3 operator*(const FVec3& a, float b) { return FVec3(a.x * b, a.y * b, a.z * b); }
inline FVec3 Lerp(const FVec3& a, const FVec3& b, float part) { return a + (b - a) * part; }
inline float Lerp(float a, float b, float part) { return a + (b - a) * part; }
inline float Max(float a, float b) { return a > b ? a : b; }
inline float Min(float a, float b) { return a < b ? a : b; }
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
