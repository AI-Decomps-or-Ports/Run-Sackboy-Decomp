#pragma once
#include <arm_neon.h>
#include <string.h>

#include "types.h"

/** The part of the math library with vector instructions that the game uses. */
namespace Vectormath {
namespace Aos {
/** Four floats that are calculated with as one vector. */
class Vector4 {
public:
    float32x4_t m;

    Vector4() {}
    Vector4(float x, float y, float z, float w) { Set((float32x4_t){x, y, z, w}); }
    explicit Vector4(float32x4_t value) { Set(value); }
    explicit Vector4(const FVec4& vector) { memcpy(this, &vector, sizeof(*this)); }
    void Store(FVec4& vector) const { memcpy(&vector, this, sizeof(*this)); }
    float32x4_t Get() const { return m; }
    void Set(float32x4_t value) { m = value; }
    Vector4 operator-() const { return Vector4(vnegq_f32(Get())); }
    Vector4 operator+(const Vector4& b) const { return Vector4(vaddq_f32(Get(), b.Get())); }
    Vector4 operator*(float b) const { return Vector4(vmulq_n_f32(Get(), b)); }
    float GetX() const { return vgetq_lane_f32(Get(), 0); }
    float GetY() const { return vgetq_lane_f32(Get(), 1); }
    float GetZ() const { return vgetq_lane_f32(Get(), 2); }
    float GetW() const { return vgetq_lane_f32(Get(), 3); }
    FVec3 GetXYZ() const { return FVec3(GetX(), GetY(), GetZ()); }
};

/** The order of the additions matters: other orders round differently. */
inline float Dot3(const Vector4& a, const Vector4& b) {
    return a.GetX() * b.GetX() + (a.GetY() * b.GetY() + a.GetZ() * b.GetZ());
}

class Matrix4 {
public:
    Vector4 rows[4];

    Matrix4() {}
    explicit Matrix4(const Matrix44& matrix) { memcpy(this, &matrix, sizeof(*this)); }
    void Store(Matrix44& matrix) const { memcpy(&matrix, this, sizeof(*this)); }
    Matrix44 ToMatrix44() const { Matrix44 r; Store(r); return r; }
    static Matrix4 Identity() {
        Matrix4 r;
        r.rows[0] = Vector4(1.0f, 0.0f, 0.0f, 0.0f);
        r.rows[1] = Vector4(0.0f, 1.0f, 0.0f, 0.0f);
        r.rows[2] = Vector4(0.0f, 0.0f, 1.0f, 0.0f);
        r.rows[3] = Vector4(0.0f, 0.0f, 0.0f, 1.0f);
        return r;
    }
    static Matrix4 Scale(float scale) {
        Matrix4 r;
        r.rows[0] = Vector4(scale, 0.0f, 0.0f, 0.0f);
        r.rows[1] = Vector4(0.0f, scale, 0.0f, 0.0f);
        r.rows[2] = Vector4(0.0f, 0.0f, scale, 0.0f);
        r.rows[3] = Vector4(0.0f, 0.0f, 0.0f, 1.0f);
        return r;
    }
};

/** A row vector times a matrix. */
inline Vector4 operator*(const Vector4& row, const Matrix4& m) {
    return m.rows[0] * row.GetX() + m.rows[1] * row.GetY() + m.rows[2] * row.GetZ() + m.rows[3] * row.GetW();
}
inline Matrix4 operator*(const Matrix4& a, const Matrix4& b) {
    Vector4 row0 = a.rows[0] * b;
    Vector4 row1 = a.rows[1] * b;
    Vector4 row2 = a.rows[2] * b;
    Vector4 row3 = a.rows[3] * b;
    Matrix4 r;
    r.rows[0] = row0;
    r.rows[1] = row1;
    r.rows[2] = row2;
    r.rows[3] = row3;
    return r;
}

/** Where a direction points after the matrix has turned it. */
inline Vector4 TransformDirection(const Matrix4& m, const FVec3& direction) {
    return m.rows[0] * direction.x + m.rows[1] * direction.y + m.rows[2] * direction.z;
}

/** Where a point is after the matrix has turned and moved it. */
inline Vector4 TransformPoint(const Matrix4& m, const FVec3& point) {
    return m.rows[0] * point.x + m.rows[1] * point.y + m.rows[2] * point.z + m.rows[3];
}

/** The projection for a camera that sees fovY radians from top to bottom. */
inline Matrix4 Perspective(float fovY, float aspect, float zNear, float zFar) {
    float scale = tanf(1.570796327f - fovY * 0.5f);
    float recipDepth = 1.0f / (zNear - zFar);
    Matrix4 r;
    r.rows[0] = Vector4(scale / aspect, 0.0f, 0.0f, 0.0f);
    r.rows[1] = Vector4(0.0f, scale, 0.0f, 0.0f);
    r.rows[2] = Vector4(0.0f, 0.0f, (zNear + zFar) * recipDepth, -1.0f);
    r.rows[3] = Vector4(0.0f, 0.0f, zNear * zFar * recipDepth * 2.0f, 0.0f);
    return r;
}

/** The projection without perspective. */
inline Matrix4 Orthographic(float left, float right, float bottom, float top, float zNear, float zFar) {
    float recipWidth = 1.0f / (right - left);
    float recipHeight = 1.0f / (top - bottom);
    float recipDepth = 1.0f / (zNear - zFar);
    Matrix4 r;
    r.rows[0] = Vector4(recipWidth + recipWidth, 0.0f, 0.0f, 0.0f);
    r.rows[1] = Vector4(0.0f, recipHeight + recipHeight, 0.0f, 0.0f);
    r.rows[2] = Vector4(0.0f, 0.0f, recipDepth + recipDepth, 0.0f);
    r.rows[3] = Vector4(-(left + right) * recipWidth, -(bottom + top) * recipHeight, (zNear + zFar) * recipDepth, 1.0f);
    return r;
}

/** The inverse of a matrix that only turns and moves things. */
inline Matrix4 OrthoInverse(const Matrix4& m) {
    Matrix4 r;
    r.rows[0] = Vector4(m.rows[0].GetX(), m.rows[1].GetX(), m.rows[2].GetX(), 0.0f);
    r.rows[1] = Vector4(m.rows[0].GetY(), m.rows[1].GetY(), m.rows[2].GetY(), 0.0f);
    r.rows[2] = Vector4(m.rows[0].GetZ(), m.rows[1].GetZ(), m.rows[2].GetZ(), 0.0f);
    r.rows[3] = Vector4(-Dot3(m.rows[0], m.rows[3]), -Dot3(m.rows[1], m.rows[3]), -Dot3(m.rows[2], m.rows[3]), 1.0f);
    return r;
}

/** The return type follows from how the callers read it: it only has the alignment of a float. */
EMIT inline Matrix44 inverse(const Matrix4& matrix) {
    /* The original reads the matrix as if it could lie at any float. */
    const Matrix44& lines = *(const Matrix44*)&matrix;
    float32x4_t line0 = lines.Row(0);
    float32x4_t line1 = lines.Row(1);
    float32x4_t line2 = lines.Row(2);
    float32x4_t line3 = lines.Row(3);
    float a = vgetq_lane_f32(line0, 0), b = vgetq_lane_f32(line0, 1), c = vgetq_lane_f32(line0, 2), d = vgetq_lane_f32(line0, 3);
    float e = vgetq_lane_f32(line1, 0), f = vgetq_lane_f32(line1, 1), g = vgetq_lane_f32(line1, 2), h = vgetq_lane_f32(line1, 3);
    float i = vgetq_lane_f32(line2, 0), j = vgetq_lane_f32(line2, 1), k = vgetq_lane_f32(line2, 2), l = vgetq_lane_f32(line2, 3);
    float m = vgetq_lane_f32(line3, 0), n = vgetq_lane_f32(line3, 1), o = vgetq_lane_f32(line3, 2), p = vgetq_lane_f32(line3, 3);
    float kdcl = k * d - c * l, ohgp = o * h - g * p, bkjc = b * k - j * c;
    float fong = f * o - n * g, jdbl = j * d - b * l, nhfp = n * h - f * p;
    Vector4 row0(j * ohgp - l * fong - k * nhfp, n * kdcl - p * bkjc - o * jdbl, d * fong + c * nhfp - b * ohgp,
                 h * bkjc + g * jdbl - f * kdcl);
    float scale = 1.0f / (a * row0.GetX() + e * row0.GetY() + i * row0.GetZ() + m * row0.GetW());
    float idal = i * d - a * l, mhep = m * h - e * p, ibaj = i * b - a * j;
    float mfen = m * f - e * n, icak = i * c - a * k, mgeo = m * g - e * o;
    Vector4 row1(k * mhep - l * mgeo - i * ohgp, o * idal - p * icak - m * kdcl, d * mgeo - c * mhep + a * ohgp,
                 h * icak - g * idal + e * kdcl);
    Vector4 row2(l * mfen - j * mhep + i * nhfp, p * ibaj - n * idal + m * jdbl, b * mhep - d * mfen - a * nhfp,
                 f * idal - h * ibaj - e * jdbl);
    Vector4 row3(j * mgeo - k * mfen + i * fong, n * icak - o * ibaj + m * bkjc, c * mfen - b * mgeo - a * fong,
                 g * ibaj - f * icak - e * bkjc);
    Matrix44 result;
    result.Row(0) = (row0 * scale).Get();
    result.Row(1) = (row1 * scale).Get();
    result.Row(2) = (row2 * scale).Get();
    result.Row(3) = (row3 * scale).Get();
    return result;
}
}
}
