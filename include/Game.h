#pragma once
#include "AudioFX.h"
#include "Screen.h"
#include "SerialiseObject.h"
#include "GameCamera.h"
#include "MenuContinue.h"
#include "MenuInGameTutorial.h"
#include "MenuIntroScreen.h"
#include "MenuPause.h"
#include "MenuPauseCredits.h"
#include "PlayerState.h"
#include "World.h"
#include "types.h"

/** Boosts that can be bought before a run. */
enum Special {
    SPECIAL_MULTIPLIER = 0,
    SPECIAL_SHIELD = 1,
    SPECIAL_HEAD_START = 2,      /**< to Avalonia */
    SPECIAL_MEGA_HEAD_START = 3, /**< to the Canyons */
    SPECIAL_BLUE_BUBBLES = 4,
    SPECIAL_MORE_PRIZES = 5,
    SPECIAL_MISSILE_JAMMER = 6,
    SPECIAL_COUNT = 7
};

typedef unsigned long long u64;

class IntroStickers;
namespace Menu { struct InGameTutorial; }
/** Something that Sackboy wears for a while. */
enum CostumePickup {
    PICKUP_RANDOM = -1,
    PICKUP_0 = 0,
    PICKUP_GLIDER = 0,
    PICKUP_MAGNET = 1,
    PICKUP_ZAPPER = 2,           /* probably */
    PICKUP_JETPACK = 3
};

/** Prices, all in bubbles. Read from Config/Commerce.txt and from the game's web server. */
struct CommerceConfig : public SerialiseObject {
    int specialPrice[7];                /* 0x20 */
    int shieldPriceEasyPrefab;          /* 0x3c */
    int shieldPriceNormal;              /* 0x40 */
    int skipCostInitial;                /* 0x44 */
    int skipCostMax;                    /* 0x48 */
    int skipCostStep;                   /* 0x4c */
    int upgradePrice[5];                /* 0x50 */
    int followTwitterReward;            /* 0x64 */
    int facebookReward;                 /* 0x68 */
    int websiteReward;                  /* 0x6c */
    int luckyChestPrice[2];             /* 0x70 */
    int nessieTokensNeeded;             /* 0x78 */
    int wolfTokensNeeded;               /* 0x7c */
    float promoHeartsMultiplier;        /* 0x80 */
    int costumePrice[13][3];            /* 0x84 */

    CommerceConfig();
};

namespace Resource {
u64 GetTime();
float ScreenGetDisplayDensity();
}

/** The run: the level, the score and the pages that can lie over it. */
class Game : public Screen {
public:
    /** Tuning values. Read from Config/Game.txt and from the game's web server. */
    struct Config : public SerialiseObject {
        float ambient;                      /* 0x20 */
        float diffuse;                      /* 0x24 */
        FVec3 cameraPos;                    /* 0x28 */
        FVec3 cameraFocus;                  /* 0x34 */
        float cameraFovY;                   /* 0x40 */
        float cameraDistRunStart;           /* 0x44 */
        float cameraDistRunMax;             /* 0x48 */
        float cameraDistFly;                /* 0x4c */
        float cameraDistFrameIncrement;     /* 0x50 */
        float cameraPickupPauseTime;        /* 0x54 */
        float cameraPickupPauseSpeed;       /* 0x58 */
        float cameraPickupPauseDist;        /* 0x5c */
        float headstartPositionX;           /* 0x60 */
        float headStartSpeedAvalonia;       /* 0x64 */
        float headStartDistanceAvalonia;    /* 0x68 */
        int headStartScoreAvalonia;         /* 0x6c */
        float headStartSpeedCanyons;        /* 0x70 */
        float headStartDistanceCanyons;     /* 0x74 */
        int headStartScoreCanyons;          /* 0x78 */
        float shieldTime;                   /* 0x7c */
        float shieldTimeHeart;              /* 0x80: after a Save-Me Heart or with the auto shield */
        float shieldTimePickup;             /* 0x84: after losing a costume pickup */
        float shieldTimePerLevel;           /* 0x88 */
        float shieldCooldown;               /* 0x8c */
        FVec3 shieldOffset;                 /* 0x90 */
        float pickupTime[4][6];             /* 0x9c: seconds, by PickupKind and upgrade level */
        int costumeBoost[13];               /* 0xfc: score multiplier each costume adds. ORIGINAL BEHAVIOR: numbered differently from the costumes themselves, see Game::PostSerialiseSyncConfigVars */
        float jumpVelocityPerLevel;         /* 0x130 */
        float dashVelocityScalar;           /* 0x134 */
        float dashVelocityScalarPerLevel;   /* 0x138 */
        float bubblePromoteDuration;        /* 0x13c */
        float bubblePromoteScalarPerLevel;  /* 0x140 */
        float goodyPromoteDuration;         /* 0x144 */
        float goodyPromoteScalarPerLevel;   /* 0x148 */
        float goodyPromoteDefault;          /* 0x14c */
        float pickupPromoteDuration;        /* 0x150 */
        float pickupPromoteScalarPerLevel;  /* 0x154 */
        float pickupPromoteDefault;         /* 0x158 */
        float pickupPromoteDistance;        /* 0x15c */
        float startPrefabOffsetX;           /* 0x160 */
        int dashTicks;                      /* 0x164 */
        int dashTicksPerLevel;              /* 0x168 */
        float magnetDistMax;                /* 0x16c */
        float magnetAttract;                /* 0x170 */
        float magnetDistPerUpgradeLevel;    /* 0x174 */
        float magnetRotateAccel;            /* 0x178 */
        float magnetRotateIdle;             /* 0x17c */
        float magnetRotateIdle2;            /* 0x180 */
        float magnetRotateActive;           /* 0x184 */
        float magnetRotateActive2;          /* 0x188 */
        float magnetPulseIdle;              /* 0x18c */
        float magnetPulseIdle2;             /* 0x190 */
        float magnetPulseActive;            /* 0x194 */
        float magnetPulseActive2;           /* 0x198 */
        float missileJammedExplodeDist;     /* 0x19c */
        float resetPrefabOffset;            /* 0x1a0 */
        float bubbleSequenceTimeSecs;       /* 0x1a4 */
        int bubbleSequenceCount;            /* 0x1a8 */
        int bubbleSequenceTicks;            /* 0x1ac */
        float guideArrowFade;               /* 0x1b0 */
        float guideArrowMinDist;            /* 0x1b4 */
        float guideArrowMaxDist;            /* 0x1b8 */
        float guideArrowSafeRange;          /* 0x1bc */
        int tutorialTickNum;                /* 0x1c0 */
        int tutorialTapJumpTickNum;         /* 0x1c4 */
        int tutorialHoldJumpTickNum;        /* 0x1c8 */
        int tutorialSpikesTickNum;          /* 0x1cc */
        int tutorialTrundleTickNum;         /* 0x1d0 */
        int tutorialDashTickNum;            /* 0x1d4 */
        int adTextProbability;              /* 0x1d8 */
        int advertMinPlayerLevel;           /* 0x1dc */
        int advertDisplayDelaySuccess;      /* 0x1e0 */
        int advertDisplayDelay;             /* 0x1e4 */
        int advertDisplayShopTriggers;      /* 0x1e8 */
        int heartProbability;               /* 0x1ec */
        int freeBoostProbability;           /* 0x1f0 */
        int specialStickerProbability;      /* 0x1f4 */
        int specialSticker2Probability;     /* 0x1f8 */
        int specialSticker3Probability;     /* 0x1fc */
        int specialSticker4Probability;     /* 0x200 */
        int saveMeHeartAdverts;             /* 0x204 */

        Config();
    };

    UNKNOWN(0x4, 0x8);
    u64 configRequestTime;       /* 0x8: when the game last asked for new settings; the next two are for adverts */
    u64 advertRequestTime;       /* 0x10 */
    u64 catalogRequestTime;      /* 0x18 */
    float displayDensity;        /* 0x20 */
    bool missionDisplayActive;   /* 0x24, probably */
    bool creditsActive;          /* 0x25 */
    bool paused;                 /* 0x26 */
    bool unknown27;              /* 0x27 */
    bool introScreenActive;      /* 0x28 */
    bool postRaceScreenActive;   /* 0x29 */
    bool gameStart;              /* 0x2a */
    bool running;                /* 0x2b */
    bool unknown2c;              /* 0x2c */
    bool specialActive[SPECIAL_COUNT];  /* 0x2d: boosts bought for this run */
    bool canHeadStart;           /* 0x34 */
    bool unknown35;              /* 0x35 */
    bool showsGuideArrow;        /* 0x36: with the jetpack, when the bubbles are elsewhere */
    bool guideArrowUp;           /* 0x37 */
    bool unknown38;              /* 0x38 */
    bool unknown39;              /* 0x39 */
    GameCamera camera;           /* 0x3c: for the results */
    Config config;               /* 0x84 */
    CommerceConfig commerce;     /* 0x28c */
    u32 shieldBubblesNeeded;     /* 0x3ac: bubbles for a shield */
    World* world;                /* 0x3b0 */
    IntroStickers* introStickers;  /* 0x3b4 */
    UNKNOWN(0x3b8, 0x3bc);
    float deltaTime;             /* 0x3bc */
    float timeError;             /* 0x3c0: how far the real time is ahead of the game's frames of 1/60 second */
    float runTime;               /* 0x3c4: probably seconds since the run began */
    int frameCount;              /* 0x3c8 */
    int runBubbles;              /* 0x3cc: collected in this run, less what was spent */
    u32 shieldBubbles;           /* 0x3d0 */
    u32 shieldGlowTicks;         /* 0x3d4: for the moving glow around the button when the shield is ready */
    float shieldShown;           /* 0x3d8: shield bubbles as the ring around the button shows them; follows the real number */
    float shieldButtonScale;     /* 0x3dc */
    bool shieldButtonGrows;      /* 0x3e0 */
    float shieldGlowScale;       /* 0x3e4 */
    bool shieldGlowGrows;        /* 0x3e8 */
    bool shieldInUse;            /* 0x3e9 */
    int score;                   /* 0x3ec */
    int bonusScore;              /* 0x3f0 */
    int continuesUsed;           /* 0x3f4, a continue costs one Save-Me Heart more than this */
    int multiplier;              /* 0x3f8 */
    char runBubblesText[0x20];   /* 0x3fc: runBubbles as a text */

    /** The boosts that can be bought in the first seconds of a run. */
    struct StartSpecials {
        struct Slot {
            int image;               /* 0x0, Hud::Image */
            char text[0xc];          /* 0x4 */
            int textId;              /* 0x10, -1 for none */
            FVec2 position;          /* 0x14 */
            u32 touchTicks;          /* 0x1c: how long a finger has been on it; 0xffff after it was pressed */
            int special;             /* 0x20 */
            float unknown24;         /* 0x24 */
            float unknown28;         /* 0x28 */
            float scale;             /* 0x2c */

            Slot() : image(0x92), textId(-1), position(0.0f, 0.0f), touchTicks(0), unknown24(1.0f), unknown28(0.0f) {}
        };
        Slot slots[2];               /* 0x0 */
        FVec2 pressedPosition;       /* 0x60: where the pressed one flies up from */
        u32 slotState[2];            /* 0x68: which boost is in each slot, as a number of its own */
        int timer;                   /* 0x70: after a press; the lowest 8 bits are how visible the picture is */
        float pressedScale;          /* 0x74; before that, how far the pictures are in their swing */
        float pressedTime;           /* 0x78, in seconds */
        float freeTextAngle;         /* 0x7c: the text around the picture for a free boost turns, from -90 degrees */
        bool isFree;                 /* 0x80 */
        bool needsLayout;            /* 0x81 */
        UNKNOWN(0x82, 0x84);
        bool opensShop;              /* 0x84: too few bubbles: offers to buy some */
        int selected;                /* 0x88: the slot that was pressed, -1 for none */

        StartSpecials(FVec2 position = FVec2(0.0f, 0.0f)) : pressedPosition(position) { Init(); }
        void Init();
        /** Starts again with the same two boosts. */
        void Restart() {
            Slot oldSlots[2];
            u32 oldState[2];
            for (int i = 0; i < 2; i++) {
                oldSlots[i] = slots[i];
                oldState[i] = slotState[i];
            }
            Init();
            for (int i = 0; i < 2; i++) {
                slots[i] = oldSlots[i];
                slotState[i] = oldState[i];
            }
            opensShop = false;
            timer = 0;
            selected = -1;
        }
    } startSpecials;             /* 0x41c */
    float specialPressTime;      /* 0x4a8: seconds since one of these boosts was pressed */
    bool isTutorialRun;          /* 0x4ac */
    u32 gaugeBlinkTicks;         /* 0x4b0: pickups that are nearly over blink */
    /* The pages, each with its real layout in the header of its own. */
    Menu::MissionOverlay missionOverlay;   /* 0x4b4 */
    Menu::Pause pausePage;                 /* 0x103c */
    Menu::PauseCredits pauseCreditsPage;   /* 0x1fc0 */
    Menu::IntroScreen introScreenPage;     /* 0x2080 */
    Menu::Continue continuePage;           /* 0x5e04 */
    Menu::InGameTutorial tutorialPage;           /* 0x8f44 */

    static bool m_bEnableDrawDebug;

    Game();
    virtual ~Game();
    virtual void BeginLoad();
    virtual bool LoadStep(int step);
    virtual void Enter();
    virtual void Exit();
    virtual void RenderFrame2D(PrimitiveBuffer* buffer);
    virtual void RenderFramePostMenu2D(PrimitiveBuffer* buffer);
    virtual void RenderFrame3D();
    virtual void RenderFrameShadowBuffer();
    virtual void RenderFramePostCopy3D();
    virtual void UpdateFrame(float deltaTime);

    void Reset();
    void PostSerialiseSyncConfigVars();
    void EndRun();
    /** The player bought a head start, and it was not used yet. */
    bool HasHeadStartToUse() const { return (specialActive[2] | specialActive[3]) && !unknown35; }
    void SetPaused(bool pause, bool unknown);
    bool IsCounting();
    bool HasHeadStart();
    void SetIntroScreenActive(bool active);
    void SetPostRaceScreenActive(bool active);
    void SetGameStart(bool start);
    void UpdateMission(bool unknown);
    void ShowMissionOverlay();
    bool HasShownMissionDisplay();
    Menu::InGameTutorial* GetTutorialMenu();
    int GetCurrentMultiplier();
    void SetCurrentMultiplier();
    void SetSpecial(int special, bool active) {
        specialActive[special] = active;
        SetCurrentMultiplier();
    }
    double CalculateScore();
    void AddStat(int stat, int amount);
    void AddStat(int stat, u32 amount);
    void AddStat(int stat, float amount);
    void SetStat(int stat, int value);
    void SetStat(int stat, float value);
    void UpdateStatsInOneGame();
    void AddDistance(float distance);
    void AddTime(float time);
    void AddShieldBubbles(u32 count);
    void AddBubbles(u32 count);
    void RemoveBubbles(u32 count);
    void DumpPickup(CostumePickup pickup, bool unknown);
    void StartCameraPickupPause();
    bool IsCameraPickupPauseActive();
    void RenderSpecialsSelection2D(PrimitiveBuffer* buffer);
    void RenderPostSpecialsSelection2D(PrimitiveBuffer* buffer);
    void AddSpecialStatThroughImage(int image);
    void SetSpecialActive(int special, bool active);
    void SetShieldPressableThroughSpecial(int special);
    void AddToolTip(const char* text, int icon, AudioFX::ID sound);
    void FlushToolTips();
};

inline Game::Game() {
    world = 0;
    paused = false;
    introScreenActive = true;
    postRaceScreenActive = false;
    gameStart = false;
    running = false;
    startSpecials.opensShop = false;
    isTutorialRun = false;
    creditsActive = false;
    multiplier = 0;
    configRequestTime = Resource::GetTime();
    advertRequestTime = Resource::GetTime();
    catalogRequestTime = Resource::GetTime();
    displayDensity = Resource::ScreenGetDisplayDensity();
    Reset();
}
