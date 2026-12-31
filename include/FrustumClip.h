#pragma once
#include <math.h>

#include "types.h"

/** The six sides of what the camera sees; a point is inside when it is in front of all of them. */
struct FrustumClip {
    FVec4 planes[6];     /* top, bottom, left, right, near, far */

    inline void Init(const Matrix44& viewProjection);
};

void FrustumClip::Init(const Matrix44& viewProjection) {
    const float (*m)[4] = viewProjection.m;
    planes[3].x = m[0][3] - m[0][0];
    planes[3].y = m[1][3] - m[1][0];
    planes[3].z = m[2][3] - m[2][0];
    planes[3].w = m[3][3] - m[3][0];
    planes[2].x = m[0][3] + m[0][0];
    planes[2].y = m[1][3] + m[1][0];
    planes[2].z = m[2][3] + m[2][0];
    planes[2].w = m[3][3] + m[3][0];
    planes[1].x = m[0][3] + m[0][1];
    planes[1].y = m[1][3] + m[1][1];
    planes[1].z = m[2][3] + m[2][1];
    planes[1].w = m[3][3] + m[3][1];
    planes[0].x = m[0][3] - m[0][1];
    planes[0].y = m[1][3] - m[1][1];
    planes[0].z = m[2][3] - m[2][1];
    planes[0].w = m[3][3] - m[3][1];
    planes[5].x = m[0][3] - m[0][2];
    planes[5].y = m[1][3] - m[1][2];
    planes[5].z = m[2][3] - m[2][2];
    planes[5].w = m[3][3] - m[3][2];
    planes[4].x = m[0][3] + m[0][2];
    planes[4].y = m[1][3] + m[1][2];
    planes[4].z = m[2][3] + m[2][2];
    planes[4].w = m[3][3] + m[3][2];
    for (int i = 0; i < 6; i++) {
        FVec4& plane = planes[i];
        float length = sqrtf(plane.x * plane.x + plane.y * plane.y + plane.z * plane.z);
        plane.x /= length;
        plane.y /= length;
        plane.z /= length;
        plane.w /= length;
    }
}
