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
    FVec3 operator+(const FVec3& other) const { return FVec3(x + other.x, y + other.y, z + other.z); }
    FVec3 operator-(const FVec3& other) const { return FVec3(x - other.x, y - other.y, z - other.z); }
    FVec3 operator*(float scale) const { return FVec3(x * scale, y * scale, z * scale); }
    FVec3 operator/(float divisor) const { return FVec3(x / divisor, y / divisor, z / divisor); }
    FVec3& operator+=(const FVec3& other) { x += other.x; y += other.y; z += other.z; return *this; }
    FVec3& operator-=(const FVec3& other) { x -= other.x; y -= other.y; z -= other.z; return *this; }
    FVec3& operator*=(float scale) { x *= scale; y *= scale; z *= scale; return *this; }
    FVec3& operator/=(float divisor) { x /= divisor; y /= divisor; z /= divisor; return *this; }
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
