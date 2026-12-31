#pragma once
#include "World.h"
#include "types.h"

struct CommerceConfig;
namespace Menu { class InGameTutorial; }
/** Something that Sackboy wears for a while. */
enum CostumePickup {
    PICKUP_RANDOM = -1,
    PICKUP_0 = 0,
    PICKUP_GLIDER = 0,
    PICKUP_MAGNET = 1,
    PICKUP_ZAPPER = 2,           /* probably */
    PICKUP_JETPACK = 3
};
namespace AudioFX { enum ID { ID_0 }; }

struct Game {
    UNKNOWN(0x0, 0x25);
    bool creditsActive;          /* 0x25 */
    bool paused;                 /* 0x26 */
    UNKNOWN(0x27, 0x28);
    bool introScreenActive;      /* 0x28 */
    bool postRaceScreenActive;   /* 0x29 */
    bool gameStart;              /* 0x2a */
    UNKNOWN(0x2b, 0x2d);
    bool specialActive[7];       /* 0x2d, boosts chosen for the next run; length probably 7 */
    bool canHeadStart;           /* 0x34 */
    UNKNOWN(0x35, 0xc4);
    /* From here to 0x288: tuning values, with the names they have in the game's own configuration (Game::Config). */
    float cameraFovY;            /* 0xc4 */
    float cameraDistRunStart;    /* 0xc8 */
    float cameraDistRunMax;      /* 0xcc */
    float cameraDistFly;         /* 0xd0 */
    float cameraDistFrameIncrement;  /* 0xd4 */
    float cameraPickupPauseTime; /* 0xd8 */
    float cameraPickupPauseSpeed;  /* 0xdc */
    float cameraPickupPauseDist; /* 0xe0 */
    float headstartPositionX;    /* 0xe4 */
    UNKNOWN(0xe8, 0x100);
    float shieldTime;            /* 0x100, seconds */
    float shieldTimeHeart;       /* 0x104, after a Save-Me Heart or with the auto shield */
    float shieldTimePickup;      /* 0x108, after losing a costume pickup */
    UNKNOWN(0x10c, 0x120);
    float pickupTime[4][6];      /* 0x120: seconds, by CostumePickup and its level */
    UNKNOWN(0x180, 0x1e4);
    float startPrefabOffsetX;    /* 0x1e4 */
    UNKNOWN(0x1e8, 0x224);
    float resetPrefabOffset;     /* 0x224: distance to the prefab when using a continue */
    float bubbleSequenceTimeSecs;  /* 0x228 */
    int bubbleSequenceCount;     /* 0x22c: bubbles in a row before it is shown */
    int bubbleSequenceTicks;     /* 0x230: frames without a bubble that end it */
    UNKNOWN(0x234, 0x288);
    int allowSaveMeHeartAdverts; /* 0x288, from the game configuration */
    char commerceConfig[0x20];   /* 0x28c, a CommerceConfig; real size unknown */
    int specialPrice[1];         /* 0x2ac, real length unknown */
    UNKNOWN(0x2b0, 0x3ac);
    u32 shieldBubblesNeeded;     /* 0x3ac: bubbles for a shield */
    World* world;                /* 0x3b0 */
    UNKNOWN(0x3b4, 0x3d0);
    u32 shieldBubbles;           /* 0x3d0 */
    UNKNOWN(0x3d4, 0x3f4);
    int continuesUsed;           /* 0x3f4, a continue costs one Save-Me Heart more than this */
    int multiplier;              /* 0x3f8 */
    UNKNOWN(0x3fc, 0x4ac);
    bool tutorialRun;            /* 0x4ac */

    Menu::InGameTutorial* GetTutorialMenu();
    int GetCurrentMultiplier();
    void SetCurrentMultiplier();
    void AddStat(int stat, int amount);
    void AddStat(int stat, u32 amount);
    void AddStat(int stat, float amount);
    void SetStat(int stat, int value);
    void SetStat(int stat, float value);
    void AddDistance(float distance);
    void AddTime(float time);
    void AddShieldBubbles(u32 count);
    void AddBubbles(u32 count);
    void DumpPickup(CostumePickup pickup, bool);
    void StartCameraPickupPause();
    bool HasShownMissionDisplay();
    void AddSpecialStatThroughImage(int image);
    void SetSpecialActive(int special, bool active);
    void AddToolTip(const char* text, int icon, AudioFX::ID sound);
};
