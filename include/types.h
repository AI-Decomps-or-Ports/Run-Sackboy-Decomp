#pragma once
#include <math.h>


typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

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
    FVec3& operator+=(const FVec3& other) { x += other.x; y += other.y; z += other.z; return *this; }
    FVec3& operator-=(const FVec3& other) { x -= other.x; y -= other.y; z -= other.z; return *this; }
    FVec3& operator*=(float scale) { x *= scale; y *= scale; z *= scale; return *this; }
    FVec3& operator/=(float divisor) { x /= divisor; y /= divisor; z /= divisor; return *this; }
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
inline FVec3 operator/(const FVec3& a, float b) { return FVec3(a.x / b, a.y / b, a.z / b); }
inline FVec3 Lerp(const FVec3& a, const FVec3& b, float part) { return a + (b - a) * part; }
inline float Lerp(float a, float b, float part) { return a + (b - a) * part; }
inline float Max(float a, float b) {
    if (b <= a)
        return a;
    return b;
}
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
inline FVec2 Rotate(const FVec2& v, float angle) {
    float s = sinf(angle);
    float c = cosf(angle);
    return FVec2(v.x * c - v.y * s, v.x * s + v.y * c);
}
struct Matrix44 {
    float m[4][4];

    void LookAt(const FVec3& eye, const FVec3& target, const FVec3& up);
    void PointYAt(const FVec3& eye, const FVec3& target, const FVec3& up);

    static Matrix44 Translation(const FVec3& position) {
        Matrix44 r;
        r.m[0][0] = 1.0f; r.m[0][1] = 0.0f; r.m[0][2] = 0.0f; r.m[0][3] = 0.0f;
        r.m[1][0] = 0.0f; r.m[1][1] = 1.0f; r.m[1][2] = 0.0f; r.m[1][3] = 0.0f;
        r.m[2][0] = 0.0f; r.m[2][1] = 0.0f; r.m[2][2] = 1.0f; r.m[2][3] = 0.0f;
        r.m[3][0] = position.x; r.m[3][1] = position.y; r.m[3][2] = position.z; r.m[3][3] = 1.0f;
        return r;
    }
};

/** Keeps an inline function in the object file even if nothing there calls it, as in the original. */
#ifndef EMIT
#define EMIT __attribute__((used))
#endif

/** Bytes of a class that no matched function has explained yet. */
#define UNKNOWN(from, to) char unknown_##from[to - from]
