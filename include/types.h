#pragma once
#include <arm_neon.h>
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
inline FVec4 operator*(const FVec4& a, float b) { return FVec4(a.x * b, a.y * b, a.z * b, a.w * b); }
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
/** A row of a matrix as one NEON register. Unlike a plain float32x4_t it may lie at any float: the packed struct is what
 *  makes the compiler use that alignment when it stores a row (World::RenderConfetti). */
struct __attribute__((packed, aligned(4))) MatrixRow {
    float32x4_t v;

    operator float32x4_t() const { return v; }
    MatrixRow& operator=(float32x4_t value) {
        v = value;
        return *this;
    }
};

/** The rows of a matrix by number. They are floats underneath: with a member of the vector type the compiler would assume
 *  a better alignment (World::RenderConfetti). */
struct MatrixRows {
    float m[4][4];

    MatrixRow& operator[](int i) { return *(MatrixRow*)m[i]; }
    const MatrixRow& operator[](int i) const { return *(const MatrixRow*)m[i]; }
};

/** A point is a row vector to the left of a matrix. */
struct Matrix44 {
    union {
        float m[4][4];
        MatrixRows row;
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
    /** Turns around X first, then Y, then Z. */
    static Matrix44 Rotation(FVec3 radians) {
        float sx = sinf(radians.x), cx = cosf(radians.x);
        float sy = sinf(radians.y), cy = cosf(radians.y);
        float sz = sinf(radians.z), cz = cosf(radians.z);
        Matrix44 r;
        r.row[0] = (float32x4_t){cy * cz, cy * sz, -sy, 0.0f};
        r.row[1] = (float32x4_t){sx * sy * cz - cx * sz, sx * sy * sz + cx * cz, sx * cy, 0.0f};
        r.row[2] = (float32x4_t){cx * sy * cz + sx * sz, cx * sy * sz - sx * cz, cx * cy, 0.0f};
        r.row[3] = (float32x4_t){0.0f, 0.0f, 0.0f, 1.0f};
        return r;
    }
};
/** A row vector times a matrix. */
inline float32x4_t MultiplyRow(const float* row, const Matrix44& b) {
    float x = row[0], y = row[1], z = row[2], w = row[3];
    return vaddq_f32(vaddq_f32(vaddq_f32(vmulq_n_f32(b.row[0], x), vmulq_n_f32(b.row[1], y)), vmulq_n_f32(b.row[2], z)),
                     vmulq_n_f32(b.row[3], w));
}
inline Matrix44 operator*(const Matrix44& a, const Matrix44& b) {
    float32x4_t row0 = MultiplyRow(a.m[0], b);
    float32x4_t row1 = MultiplyRow(a.m[1], b);
    float32x4_t row2 = MultiplyRow(a.m[2], b);
    float32x4_t row3 = MultiplyRow(a.m[3], b);
    Matrix44 r;
    r.row[0] = row0;
    r.row[1] = row1;
    r.row[2] = row2;
    r.row[3] = row3;
    return r;
}

/** Keeps an inline function in the object file even if nothing there calls it, as in the original. */
#ifndef EMIT
#define EMIT __attribute__((used))
#endif

/** Bytes of a class that no matched function has explained yet. */
#define UNKNOWN(from, to) char unknown_##from[to - from]
