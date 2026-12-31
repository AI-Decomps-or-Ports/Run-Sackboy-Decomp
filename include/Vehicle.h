#pragma once
#include "SerialiseObject.h"
#include "types.h"

/** How the player moves. The values can be changed by Config/Vehicles. Speeds are per frame unless something else is said. */
namespace Vehicle {

class Config : public SerialiseObject {
public:
    float halfWidth;             /* 0x20 */
    float halfHeight;            /* 0x24, for collision */
    float speedMinX;             /* 0x28 */
    float speedMaxX;             /* 0x2c */
    float speedMaxY;             /* 0x30 */
    float speedMaxNY;            /* 0x34: fastest downwards, negative */
    float speedGlideMaxNY;       /* 0x38: the same with the glider */
    float speedAccelX;           /* 0x3c */
    float speedAccelStartX;      /* 0x40: used up to speedMinX */
    float gravity;               /* 0x44 */
    float maxIncreasingSpeed;    /* 0x48: the most that the speed can grow to in a long run */
    float accelIncreasingSpeed;  /* 0x4c */
    float gooX;                  /* 0x50: slowing down in goo */
    float stickyX;               /* 0x54 */
    float jumpVel;               /* 0x58 */
    float jumpVelExtend;         /* 0x5c: added per frame while the jump is held */
    int jumpVelTick;             /* 0x60: frames for which it can be held */
    float flyThrustAccel;        /* 0x64 */
    float firePosX;              /* 0x68 */
    float firePosY;              /* 0x6c */
    float fireAngle;             /* 0x70 */
    int unknown74;               /* 0x74 */

    Config();
};

class Sackboy : public Config {
public:
    float boostY;                /* 0x78 */
    float pickupOffset;          /* 0x7c */
    float gliderSpeedMax;        /* 0x80 */
    float gliderFallVelocity;    /* 0x84 */
    float gliderSwoopAmount;     /* 0x88 */
    float gliderSwoopRate;       /* 0x8c: per second */
    float gliderRotate;          /* 0x90: degrees */
    float warmUpScalar;          /* 0x94: part of the full speed at first, after a head start or losing a pickup */
    float warmUpAccel;           /* 0x98 */
    float footFallGain;          /* 0x9c */
    float runClipSpeed1;         /* 0xa0: speed at which the first running animation begins */
    float runClipSpeed2;         /* 0xa4 */

    Sackboy();
};

class Jetpack : public Config {
public:
    float minThrustHeight;       /* 0x78 */
    float maxThrustHeight;       /* 0x7c */
    float minBubbleHeight;       /* 0x80: limits of the path that the bubbles take */
    float maxBubbleHeight;       /* 0x84 */
    float bubblePathAccel;       /* 0x88 */
    float bubblePathMaxY;        /* 0x8c */

    Jetpack();
};

}  // namespace Vehicle

/** The monster that chases the player. The values can be changed by Config/Negativitron.txt. */
class Negativitron : public SerialiseObject {
public:
    float negSpeed;              /* 0x20 */
    float zDepth;                /* 0x24 */
    float startPosition;         /* 0x28: for the intro, from Sackboy */
    float introTime;             /* 0x2c: seconds */
    float endPosition;           /* 0x30 */
    float deathDistance;         /* 0x34: closer than this he starts sucking the player in... */
    float deathPoint;            /* 0x38: ...and here the player is dead */
    float deathTime;             /* 0x3c: seconds of sucking */
    float glideMultiplier;       /* 0x40: helps the player to get away when gliding */
    float normalYLerp;           /* 0x44: how fast he follows the player up and down */
    float fastYLerp;             /* 0x48: the same when very near */
    int audioChance;             /* 0x4c: percent */
    float audioTime;             /* 0x50: seconds between chances to roar */
    float gooTime;               /* 0x54: seconds in goo before he speeds up */
    float gooRate;               /* 0x58 */
    float unknown5c;             /* 0x5c */
    float resetSpeed;            /* 0x60 */

    Negativitron();
};
