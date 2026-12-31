#pragma once
#include "types.h"

/** The camera of the run. */
class GameCamera {
public:
    FVec3 focus;             /* 0x0 */
    FVec3 position;          /* 0xc */
    float fovY;              /* 0x18 */
    UNKNOWN(0x1c, 0x30);
    FVec3 currentFocus;      /* 0x30 */
    FVec3 currentPosition;   /* 0x3c */

    void Update();
};
