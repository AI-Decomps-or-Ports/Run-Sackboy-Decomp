#pragma once
#include <arm_neon.h>
#include <math.h>
#include <string.h>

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
inline float Abs(float value) { return value < 0.0f ? -value : value; }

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
/** A row of a matrix. Like the original's it only needs the alignment of a float. */
typedef float32x4_t MatrixRow __attribute__((aligned(4)));

/** A point is a row vector to the left of a matrix. */
struct Matrix44 {
    union {
        float m[4][4];
        MatrixRow row[4];
    };

    void LookAt(const FVec3& eye, const FVec3& target, const FVec3& up);
    void PointYAt(const FVec3& eye, const FVec3& target, const FVec3& up);

    /** The first three numbers of a row, for a direction or the position. */
    FVec3 GetRow3(int i) const {
        float32x4_t v = row[i];
        return FVec3(v[0], v[1], v[2]);
    }

    static Matrix44 Identity() {
        Matrix44 r;
        r.row[0] = (float32x4_t){1.0f, 0.0f, 0.0f, 0.0f};
        r.row[1] = (float32x4_t){0.0f, 1.0f, 0.0f, 0.0f};
        r.row[2] = (float32x4_t){0.0f, 0.0f, 1.0f, 0.0f};
        r.row[3] = (float32x4_t){0.0f, 0.0f, 0.0f, 1.0f};
        return r;
    }
    static Matrix44 Translation(FVec3 position) {
        Matrix44 r;
        r.row[0] = (float32x4_t){1.0f, 0.0f, 0.0f, 0.0f};
        r.row[1] = (float32x4_t){0.0f, 1.0f, 0.0f, 0.0f};
        r.row[2] = (float32x4_t){0.0f, 0.0f, 1.0f, 0.0f};
        r.row[3] = (float32x4_t){position.x, position.y, position.z, 1.0f};
        return r;
    }
    static Matrix44 RotationY(float radians) {
        float s = sinf(radians);
        float c = cosf(radians);
        Matrix44 r;
        r.row[0] = (float32x4_t){c, 0.0f, -s, 0.0f};
        r.row[1] = (float32x4_t){0.0f, 1.0f, 0.0f, 0.0f};
        r.row[2] = (float32x4_t){s, 0.0f, c, 0.0f};
        r.row[3] = (float32x4_t){0.0f, 0.0f, 0.0f, 1.0f};
        return r;
    }
    static Matrix44 RotationZ(float radians) {
        float s = sinf(radians);
        float c = cosf(radians);
        Matrix44 r;
        r.row[0] = (float32x4_t){c, s, 0.0f, 0.0f};
        r.row[1] = (float32x4_t){-s, c, 0.0f, 0.0f};
        r.row[2] = (float32x4_t){0.0f, 0.0f, 1.0f, 0.0f};
        r.row[3] = (float32x4_t){0.0f, 0.0f, 0.0f, 1.0f};
        return r;
    }
};
/** Multiplies the row vector by the matrix. ORIGINAL BEHAVIOR: takes the numbers of the vector out through memory. */
inline float32x4_t TransformRow(const float32x4_t& vector, const float32x4_t (&matrix)[4]) {
    const float* numbers = (const float*)&vector;
    return vaddq_f32(vaddq_f32(vaddq_f32(vmulq_n_f32(matrix[0], numbers[0]), vmulq_n_f32(matrix[1], numbers[1])),
                               vmulq_n_f32(matrix[2], numbers[2])),
                     vmulq_n_f32(matrix[3], numbers[3]));
}
inline Matrix44 operator*(const Matrix44& a, const Matrix44& b) {
    /* Copies, because Matrix44 has less alignment than the vector instructions want. */
    float32x4_t first[4], second[4], product[4];
    memcpy(first, &a, sizeof(first));
    memcpy(second, &b, sizeof(second));
    for (int i = 0; i < 4; i++)
        product[i] = TransformRow(first[i], second);
    Matrix44 r;
    memcpy(&r, product, sizeof(r));
    return r;
}

/** Keeps an inline function in the object file even if nothing there calls it, as in the original. */
#ifndef EMIT
#define EMIT __attribute__((used))
#endif

/** Bytes of a class that no matched function has explained yet. */
#define UNKNOWN(from, to) char unknown_##from[to - from]
