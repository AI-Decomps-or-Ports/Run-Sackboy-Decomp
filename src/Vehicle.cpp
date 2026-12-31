#include "Vehicle.h"

namespace Vehicle {

/* maxIncreasingSpeed and accelIncreasingSpeed get their values from the classes below. */
Config::Config() {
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

Sackboy::Sackboy() {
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

Jetpack::Jetpack() {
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

Negativitron::Negativitron() {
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
