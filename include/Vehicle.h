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

namespace Vehicle {

/* maxIncreasingSpeed and accelIncreasingSpeed get their values from the classes below. */
inline Config::Config() {
    halfWidth = 0.25f;
    halfHeight = 0.5f;
    gravity = -0.01f;
    speedMinX = 0.08f;
    speedMaxX = 0.1f;
    speedMaxY = 0.16f;
    speedMaxNY = -100.0f;
    speedGlideMaxNY = -0.025f;
    speedAccelX = 0.000125f;
    speedAccelStartX = 0.00325f;
    gooX = 0.75f;
    stickyX = 0.005f;
    jumpVel = 0.13f;
    jumpVelExtend = 0.006f;
    jumpVelTick = 32;
    flyThrustAccel = 0.006f;
    firePosX = 0.525f;
    firePosY = 0.325f;
    fireAngle = 90.0f;

    Add(&halfWidth, "HalfWidth", "Half of vehicle's width for collision");
    Add(&halfHeight, "HalfHeight", "Half of vehicle's height for collision");
    Add(&gravity, "Gravity", "Gravity for this vehicle");
    Add(&speedMinX, "SpeedMinX", "Minimum forwards velocity (additionally use SpeedAccelStartX when slower)");
    Add(&speedMaxX, "SpeedMaxX", "Maximum forwards velocity");
    Add(&speedMaxY, "SpeedMaxY", "Maximum upwards velocity (e.g. thrusting)");
    Add(&speedMaxNY, "SpeedMaxNY", "Maximum downwards velocity (should be -ve)");
    Add(&speedGlideMaxNY, "SpeedGlideMaxNY", "Maximum downwards velocity when gliding (should be -ve)");
    Add(&speedAccelX, "SpeedAccelX", "Acceleration factor (+ve)");
    Add(&speedAccelStartX, "SpeedAccelStartX", "Acceleration factor up to SpeedMinX (+ve)");
    Add(&gooX, "GooX", "Goo deceleration factor (+ve)");
    Add(&stickyX, "StickyX", "Sticky Brake deceleration factor (+ve)");
    Add(&maxIncreasingSpeed, "MaxIncreasingSpeed", "Maximum speed sackboy can ever travel");
    Add(&accelIncreasingSpeed, "AccelIncreasingSpeed", "Acceleration factor for time based speed increase / difficulty");
    Add(&jumpVel, "JumpVel", "Initial jump velocity for ground vehicles");
    Add(&jumpVelExtend, "JumpVelExtend", "Extra velocity added to jump per frame during extended jump");
    Add(&jumpVelTick, "JumpVelTick", "Number of frame ticks allowed for extended jumps");
    Add(&flyThrustAccel, "FlyThrustAccel", "Vertical acceleration for flying vehicles");
    Add(&firePosX, "FirePosX", "Local fire position X");
    Add(&firePosY, "FirePosY", "Local fire position Y");
    Add(&fireAngle, "FireAngle", "Local firing angle");
}

inline Sackboy::Sackboy() {
    maxIncreasingSpeed = 0.15f;
    accelIncreasingSpeed = 0.000005f;
    boostY = 15.0f;
    pickupOffset = 0.004f;
    gliderSpeedMax = 0.1f;
    gliderFallVelocity = 0.01f;
    gliderSwoopAmount = 0.015f;
    gliderSwoopRate = 0.5f;
    gliderRotate = -10.0f;
    warmUpScalar = 0.5f;
    warmUpAccel = 0.0015f;
    runClipSpeed1 = 0.1f;
    runClipSpeed2 = 0.125f;
    footFallGain = 0.8f;

    Add(&boostY, "BoostY", "Designer Data - Y Boost");
    Add(&pickupOffset, "PickupOffset", "Offset Tweak for the Pickup effect (horizontal value)");
    Add(&gliderSpeedMax, "GliderSpeedMax", "Maximum speed while wearing the glider");
    Add(&gliderFallVelocity, "GliderFallVelocity", "Constant rate at which glider loses altitude");
    Add(&gliderSwoopAmount, "GliderSwoopAmount", "Amount of 'swoop' applied when gliding");
    Add(&gliderSwoopRate, "GliderSwoopRate", "Number of 'swoops' per second");
    Add(&gliderRotate, "GliderRotate", "Default rotation during glide");
    Add(&warmUpScalar, "WarmUpScalar", "Top speed scalar during warm-up (e.g. headstart / lose pickup etc)");
    Add(&warmUpAccel, "WarmUpAccel", "Accel for warm-up scalar (rate at which it returns to normal speed)");
    Add(&footFallGain, "FootFallGain", "Audio Gain for the footsteps");
    Add(&runClipSpeed1, "RunClipSpeed1", "Velocity at which run clip 1 begins");
    Add(&runClipSpeed2, "RunClipSpeed2", "Velocity at which run clip 2 begins");
}

inline Jetpack::Jetpack() {
    minThrustHeight = 2.0f;
    maxThrustHeight = 20.0f;
    minBubbleHeight = 3.0f;
    maxBubbleHeight = 7.0f;
    bubblePathAccel = 0.1f;
    bubblePathMaxY = 0.5f;
    maxIncreasingSpeed = 0.15f;
    accelIncreasingSpeed = 0.000005f;
    gravity = -0.0022f;

    Add(&minThrustHeight, "MinThrustHeight", "Minimum height jetpack can travel");
    Add(&maxThrustHeight, "MaxThrustHeight", "Height above which thrust is disabled");
    Add(&minBubbleHeight, "MinBubbleHeight", "Minimum target height for bubble path");
    Add(&maxBubbleHeight, "MaxBubbleHeight", "Maximum target height for bubble path");
    Add(&bubblePathAccel, "BubblePathAccel", "Rate of change in Y for bubble path");
    Add(&bubblePathMaxY, "BubblePathMaxY", "Max rate of change in Y for bubble path (clamp)");
}

}  // namespace Vehicle

inline Negativitron::Negativitron() {
    negSpeed = 0.1f;
    zDepth = 3.4f;
    startPosition = -5.0f;
    introTime = 2.0f;
    endPosition = -3.33f;
    deathDistance = -2.4f;
    deathPoint = -0.55f;
    deathTime = 4.75f;
    glideMultiplier = 3.33f;
    normalYLerp = 0.02f;
    fastYLerp = 0.1f;
    audioTime = 3.0f;
    audioChance = 33;
    gooTime = 1.5f;
    gooRate = 3.0f;
    resetSpeed = 2.0f;
    unknown5c = 3.0f;

    Add(&negSpeed, "NegSpeed", "Speed of the Negativitron");
    Add(&zDepth, "ZDepth", "Z Depth of the Neg (+ve is out of the screen)");
    Add(&startPosition, "StartPosition", "Start X of the Neg for the Intro (relative to sackboy)");
    Add(&introTime, "IntroTime", "Time (Secs) Of the Neg Intro");
    Add(&endPosition, "EndPosition", "End X of the Neg for the Intro (relative to sackboy)");
    Add(&deathDistance, "DeathDistance", "Distance from the Centre of the Neg model root bone Neggi Begins to Suck");
    Add(&deathPoint, "DeathPoint", "Distance from the Centre of the Neg model root bone Neggi Kills SackBoy");
    Add(&deathTime, "DeathTime", "Length of Suction Time... ");
    Add(&glideMultiplier, "GlideMultiplier", "Multiplier to help sackboy get away when Gliding");
    Add(&normalYLerp, "NormalYLerp", "Y lerp movement of the Neg when running/jumping");
    Add(&fastYLerp, "FastYLerp", "Y lerp movement of the Neg when very near");
    Add(&audioTime, "AudioTime", "Time trigger (seconds) for Neg saying something");
    Add(&audioChance, "AudioChance", "Percentage Chance of Neg saying something when triggered");
    Add(&gooTime, "GooTime", "Neggi Goo Timer... before he accelerates");
    Add(&gooRate, "GooRate", "Neggi Goo Multiplier");
    Add(&resetSpeed, "ResetSpeed", "Neggi Reset Speed");
}
