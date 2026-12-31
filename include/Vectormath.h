#pragma once
#include <arm_neon.h>
#include <string.h>

#include "types.h"

/** The part of the math library with vector instructions that the game uses. */
namespace Vectormath {
namespace Aos {
class Vector4 {
public:
    float32x4_t value;

    Vector4() {}
    Vector4(float x, float y, float z, float w) { value = (float32x4_t){x, y, z, w}; }
    /** The game's own vectors are only aligned to 4 bytes, so they are copied. */
    explicit Vector4(const FVec4& vector) { memcpy(this, &vector, sizeof(*this)); }
    FVec3 GetXYZ() const { return FVec3(GetX(), GetY(), GetZ()); }
    void Store(FVec4& vector) const { memcpy(&vector, this, sizeof(*this)); }
    Vector4 operator-() const { Vector4 r; r.value = vnegq_f32(value); return r; }
    Vector4 operator+(const Vector4& b) const { Vector4 r; r.value = vaddq_f32(value, b.value); return r; }
    Vector4 operator*(float b) const { Vector4 r; r.value = vmulq_n_f32(value, b); return r; }
    float GetX() const { return vgetq_lane_f32(value, 0); }
    float GetY() const { return vgetq_lane_f32(value, 1); }
    float GetZ() const { return vgetq_lane_f32(value, 2); }
    float GetW() const { return vgetq_lane_f32(value, 3); }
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
};

/** Where a point is after the matrix has turned and moved it. */
inline Vector4 TransformPoint(const Matrix4& m, const FVec3& point) {
    return m.rows[0] * point.x + m.rows[1] * point.y + m.rows[2] * point.z + m.rows[3];
}

/** The return type follows from how the callers read it: it only has the alignment of a float. */
Matrix44 inverse(const Matrix4& m);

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
}
}
