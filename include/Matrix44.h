#pragma once
#include <math.h>

#include "Vectormath.h"
#include "types.h"

/** The order of the additions matters: other orders round differently. */
inline float Dot(const FVec3& a, const FVec3& b) { return a.x * b.x + (a.y * b.y + a.z * b.z); }
inline float Length(const FVec3& vector) {
    return sqrtf(vector.x * vector.x + vector.y * vector.y + vector.z * vector.z);
}
inline FVec3 Normalise(const FVec3& vector) { return vector * (1.0f / Length(vector)); }
inline FVec3 Cross(const FVec3& a, const FVec3& b) {
    return FVec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

/** The view from a camera at eye that looks at target. */
EMIT inline void Matrix44::LookAt(const FVec3& eye, const FVec3& target, const FVec3& up) {
    FVec3 axisY = Normalise(up);
    FVec3 axisZ = Normalise(eye - target);
    FVec3 axisX = Normalise(Cross(axisY, axisZ));
    axisY = Cross(axisZ, axisX);
    Vectormath::Aos::Matrix4 result;
    result.rows[0] = Vectormath::Aos::Vector4(axisX.x, axisY.x, axisZ.x, 0.0f);
    result.rows[1] = Vectormath::Aos::Vector4(axisX.y, axisY.y, axisZ.y, 0.0f);
    result.rows[2] = Vectormath::Aos::Vector4(axisX.z, axisY.z, axisZ.z, 0.0f);
    result.rows[3] = Vectormath::Aos::Vector4(-Dot(axisX, eye), -Dot(axisY, eye), -Dot(axisZ, eye), 1.0f);
    result.Store(*this);
}

/** Places something at eye so that its Y axis points at target. */
EMIT inline void Matrix44::PointYAt(const FVec3& eye, const FVec3& target, const FVec3& up) {
    FVec3 axisY = Normalise(up);
    FVec3 axisZ = Normalise(eye - target);
    FVec3 axisX = Normalise(Cross(axisY, axisZ));
    axisY = Cross(axisZ, axisX);
    FVec3 offset(-Dot(axisX, eye), -Dot(axisY, eye), -Dot(axisZ, eye));
    Vectormath::Aos::Matrix4 result;
    result.rows[0] = Vectormath::Aos::Vector4(axisY.x, axisY.y, axisY.z, 0.0f);
    result.rows[1] = -Vectormath::Aos::Vector4(axisZ.x, axisZ.y, axisZ.z, 0.0f);
    result.rows[2] = -Vectormath::Aos::Vector4(axisX.x, axisX.y, axisX.z, 0.0f);
    result.rows[3] = Vectormath::Aos::Vector4(-Dot(FVec3(axisX.x, axisY.x, axisZ.x), offset),
                                              -Dot(FVec3(axisX.y, axisY.y, axisZ.y), offset),
                                              -Dot(FVec3(axisX.z, axisY.z, axisZ.z), offset), 1.0f);
    result.Store(*this);
}
