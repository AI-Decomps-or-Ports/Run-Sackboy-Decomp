#pragma once
#include "types.h"

/** The camera of the run. */
class GameCamera {
public:
    FVec3 focus;             /* 0x0 */
    FVec3 position;          /* 0xc */
    float fovY;              /* 0x18 */
    FVec3 unknown1c;         /* 0x1c */
    UNKNOWN(0x28, 0x30);
    FVec3 currentFocus;      /* 0x30 */
    FVec3 currentPosition;   /* 0x3c */

    GameCamera() : position(0.0f, 10.0f, 0.0f), fovY(70.0f) {}
    void Update();
};
