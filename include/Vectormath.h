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
    void Store(FVec4& vector) const { memcpy(&vector, this, sizeof(*this)); }
    Vector4 operator-() const { Vector4 r; r.value = vnegq_f32(value); return r; }
    float GetX() const { return vgetq_lane_f32(value, 0); }
    float GetY() const { return vgetq_lane_f32(value, 1); }
    float GetZ() const { return vgetq_lane_f32(value, 2); }
    float GetW() const { return vgetq_lane_f32(value, 3); }
};

class Matrix4 {
public:
    Vector4 rows[4];

    Matrix4() {}
    explicit Matrix4(const Matrix44& matrix) { memcpy(this, &matrix, sizeof(*this)); }
    void Store(Matrix44& matrix) const { memcpy(&matrix, this, sizeof(*this)); }
};
}
}
