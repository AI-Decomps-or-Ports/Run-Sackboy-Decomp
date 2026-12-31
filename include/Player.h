#pragma once
#include "AnimBlend.h"
#include "CostumeInfo.h"
#include "Engine.h"
#include "Tether.h"
#include "Vehicle.h"
#include "types.h"

class Prop;
class Ribbon;
struct Prefab;
struct World;

enum CostumePart { COSTUME_HEAD, COSTUME_BODY, COSTUME_LEGS, COSTUME_PART_COUNT };
/** Which animations are loaded with a costume. */
enum AnimSet { ANIM_SET_0, ANIM_SET_GAMEPLAY = 1, ANIM_SET_FRONTEND = 2 };
/** What killed him. The names are the ones sent to the analytics. */
enum DeathType {
    DEATH_GENERIC = 0,           /* falling, probably */
    DEATH_ELECTROCUTED = 1,
    DEATH_SPIKED = 2,
    DEATH_EXPLOSION = 3,
    DEATH_NEGATIVITRON = 4,
    DEATH_SUICIDE = 5            /* the player gave up */
};

/** Whether a costume goes with a girl's face. */
inline bool GetCostumeGender(Costume costume) {
    static bool flags[COSTUME_COUNT] = {false, false, true,  false, false, true, true,
                                        false, false, false, false, false, false};
    return flags[costume];
}

/** Layers of the meshes in a costume. A model is drawn with only one of the two. */
enum { FACE_BOY = 1, FACE_GIRL = 2 };

/** States of the Negativitron, the monster that chases the player. */
enum NegativitronState {
    NEGATIVITRON_INTRO = 0,       /* waiting out of sight until Sackboy gets into goo */
    NEGATIVITRON_GAME_START = 1,  /* he stands behind Sackboy when a run begins */
    NEGATIVITRON_COMING = 2,
    NEGATIVITRON_CHASING = 4,
    NEGATIVITRON_SUCKING = 5,     /* so near that he pulls Sackboy in */
    NEGATIVITRON_OFF = 7,         /* gives up and falls back */
    NEGATIVITRON_CATCHING = 8,
    NEGATIVITRON_CAUGHT = 9
};

/** What the fairy of the auto shield does. */
enum FairyState {
    FAIRY_COMING = 0,
    FAIRY_HERE = 1,
    FAIRY_SHIELD_GIVEN = 2,
    FAIRY_LEAVING = 3
};

/** One of the three parts of the costume (head, body and legs), and its animations. */
struct CostumeData {
    GenericModel* model;     /* 0x0 */
    AnimData anim;           /* 0x4 */
    int animSet;             /* 0x660, AnimSet */
    int costume;             /* 0x664, -1 if none */
    int request;             /* 0x668: AsyncFile request, or -1 */

    CostumeData() { Set(0, AnimData(), 0, -1, -1); }

    void Set(GenericModel* newModel, const AnimData& newAnim, int newAnimSet, int newCostume, int newRequest) {
        model = newModel;
        anim = newAnim;
        animSet = newAnimSet;
        costume = newCostume;
        request = newRequest;
    }
};

/** Sackboy in the run, with everything he can wear, and the Negativitron behind him. */
class Player {
public:
    AudioSource* pickupSound;    /* 0x0, probably: stopped when he loses a pickup */
    int faceLayer;               /* 0x4: FACE_BOY or FACE_GIRL */
    int newFaceLayer;            /* 0x8: for the costume that is still loading */
    Texture* shieldFxTexture;    /* 0xc */
    Texture* shieldUvTexture;    /* 0x10 */
    AnimBlend spawnAnim;         /* 0x14 */
    AnimBlend anim40;            /* 0x40 */
    AnimBlend anim;              /* 0x6c */
    AnimBlend negativitronAnim;  /* 0x98 */

    /** Everything that the constructor clears at once. The offsets are from the start of Player. */
    struct Data {
        Tether* tether;              /* 0xc4 */
        FVec2 tetherEnd;             /* 0xc8 */
        float tetherTime;            /* 0xd0: seconds that the prop on the string has been shown; from 3.75 it goes away */
        int tetherProp;              /* 0xd4: type of the prop that hangs on the string */
        int tetherPropState;         /* 0xd8: -1 none, -2 to be loaded, probably */
        Texture* tetherTexture;      /* 0xdc */
        GenericModel* spawnModel;    /* 0xe0 */
        AnimData spawnData;          /* 0xe4 */
        Ribbon* ribbons[2];          /* 0x740 */
        Texture* contrailTexture;    /* 0x748 */
        GenericModel* pickupModels[4];  /* 0x74c, by CostumePickup. The zapper has none */
        GenericModel* magnetRingModel;       /* 0x75c */
        GenericModel* magnetRingLayer2Model; /* 0x760 */
        GenericModel* shieldModel;           /* 0x764 */
        GenericModel* shieldHighlightModel;  /* 0x768 */
        GenericModel* stickersModel; /* 0x76c */
        AnimData bodyData;           /* 0x770 */
        int cameraBone;              /* 0xdcc: "trSkel_body_camera" */
        int aimBone;                 /* 0xdd0: "trSkel_body_aim" */

        World* world;                /* 0xdd4 */
        AudioSource* soundDd8;       /* 0xdd8 */
        AudioSource* soundDdc;       /* 0xddc */
        float unknownDe0;            /* 0xde0, starts at 1: how high the jetpack sounds */
        AudioSource* soundDe4;       /* 0xde4 */
        AudioSource* soundDe8;       /* 0xde8 */
        AudioSource* soundDec;       /* 0xdec */
        bool starting;               /* 0xdf0: the camera is flying to him at the beginning of a run */
        float startTicks;            /* 0xdf4: frames that this still lasts */
        int touchTicks;              /* 0xdf8: frames that the finger has been on the screen */
        int runClip;                 /* 0xdfc: which of the three running animations, by speed */
        bool unknownE00;             /* 0xe00: a touch does nothing until the finger is lifted, probably */
        bool unknownE01;             /* 0xe01, probably: this touch cannot start a jump any more */
        bool unknownE02;             /* 0xe02, probably: the touch was used */
        bool jumping;                /* 0xe03: going up while the finger is held */
        bool jumpUsed;               /* 0xe04: this touch started a jump */
        bool jumpFinished;           /* 0xe05: held as long as it can be, without the glider */
        bool jetpackOn;              /* 0xe06, probably */
        bool thrusting;              /* 0xe07: the jetpack is burning */
        bool bounced;                /* 0xe08: thrown by a bounce pad, until he lands */
        bool unknownE09;             /* 0xe09 */
        bool unknownE0a;             /* 0xe0a: nothing can hurt him while set */
        bool touchHeld;              /* 0xe0b */
        bool onGround;               /* 0xe0c */
        bool gliding;                /* 0xe0d: right now, not just wearing the glider */
        bool unknownE0e;             /* 0xe0e */
        bool unknownE0f;             /* 0xe0f */
        bool unknownE10;             /* 0xe10: the level stands still while set */
        UNKNOWN(0xe11, 0xe14);
        float unknownE14;            /* 0xe14 */
        float runTime;               /* 0xe18: not a time, but where the pod is that he came out of; it stays behind when he runs */
        float bubbleHeightSum;       /* 0xe1c: of the bubbles a little way ahead, for the arrow that shows the way */
        int bubbleHeightCount;       /* 0xe20 */
        bool stuck;                  /* 0xe24: holds on to a sticky prop */
        bool unknownE25;             /* 0xe25: he cannot jump off it */
        bool unknownE26;             /* 0xe26: he has stopped, and is carried along */
        float standingOnX;           /* 0xe28: where it was then */
        Prop* standingOn;            /* 0xe2c: the sticky prop, probably */
        bool unknownE30;             /* 0xe30: the level stands still while set */
        float spawnTime;             /* 0xe34: seconds until he can run after coming back */
        bool usedContinue;           /* 0xe38 */
        bool leaving;                /* 0xe39, probably: the spawn animation runs backwards */
        bool inGoo;                  /* 0xe3a */
        bool unknownE3b;             /* 0xe3b */
        int dashTicks;               /* 0xe3c: frames that the dash still lasts */
        int deathTicks;              /* 0xe40, probably: above 0 while dying */
        int deathType;               /* 0xe44, DeathType */
        int unknownE48;              /* 0xe48 */
        bool electrocuted;           /* 0xe4c: which way he is dying */
        bool exploded;               /* 0xe4d */
        bool spiked;                 /* 0xe4e */
        bool died;                   /* 0xe4f */
        bool caught;                 /* 0xe50: by the Negativitron */
        UNKNOWN(0xe51, 0xe54);
        int jumpTicks;               /* 0xe54: frames that the jump has been held */
        int airTicks;                /* 0xe58: frames since he left the ground; for 14 of them he can still jump */
        int jumpClip;                /* 0xe5c, AnimClipID, probably: chosen at random */
        float magnetRingAngles[4];   /* 0xe60, in radians */
        float magnetRingSpeeds[2];   /* 0xe70: the first is for angles 0 and 1, the second for the others */
        float shieldFlash;           /* 0xe78, probably */
        float swoop;                 /* 0xe7c: the glider goes up and down, from 0 to 1 */
        float glideAngle;            /* 0xe80, in degrees */
        float speedMax;              /* 0xe84 */
        float warmUp;                /* 0xe88: part of the full speed, after a head start or losing a pickup */
        int pickupCount;             /* 0xe8c */
        int lastPickup;              /* 0xe90, CostumePickup */
        float pickupTime[4];         /* 0xe94: seconds left of the glider, the magnet, the zapper (probably) and the jetpack */
        int pickupBlink[4];          /* 0xea4: frames; in its last two seconds a pickup is drawn for 4 frames out of 8 */
        Matrix44 pickupMatrices[4];  /* 0xeb4: where they hang on Sackboy */
        float shieldTime;            /* 0xfb4: seconds left */
        UNKNOWN(0xfb8, 0xfbc);
        float unknownFbc;            /* 0xfbc: how far the shield has rolled, in radians */
        float unknownFc0;            /* 0xfc0: the speed that it grows with */
        int autoShieldState;         /* 0xfc4, FairyState */
        int fairyFrame;              /* 0xfc8: the picture of her; from 2 on she waves her wand */
        FVec2 fairyOffset;           /* 0xfcc: from Sackboy; she flies in from the left, and out again */
        float fairyPhase;            /* 0xfd4: of her bobbing up and down */
        FVec2 fairyWand;             /* 0xfd8: where she is drawn; it follows fairyPosition softly */
        FVec2 fairyPosition;         /* 0xfe0: where she wants to be */
        Texture* fairyFlyTextures[2];    /* 0xfe8 */
        Texture* fairyWandTextures[9];   /* 0xff0 */
        FVec2 starPositions[9];      /* 0x1014: the trail of stars behind her */
        Texture* starTexture;        /* 0x105c */
        float starTimes[9];          /* 0x1060: how bright a star is; it is brighter and bigger up to 1, then fades out */
        float starLifetimes[9];      /* 0x1084: how fast they change, 2 to 7 per second */
        float starTurns[9];          /* 0x10a8: 0 to 8; turns and grows the picture */
        bool starFlags[9];           /* 0x10cc: gets brighter */
        Texture* twinkleTexture;     /* 0x10d8 */
        FVec2 twinklePositions[5];   /* 0x10dc: from her */
        float twinkle1104[5];        /* 0x1104: how much a twinkle is turned */
        float twinkle1118[5];        /* 0x1118: its size and brightness, from 1 to 0 */
        float twinkle112c[5];        /* 0x112c: 0 to 4 at random */
        int fairyTicks;              /* 0x1140: frames since fairyFrame changed */
        FVec2 position;              /* 0x1144 */
        FVec2 velocity;              /* 0x114c, per frame */
        GenericModel* negativitronModel;  /* 0x1154 */
        float negativitronSpeed;     /* 0x1158 */
        UNKNOWN(0x115c, 0x1160);
        FVec2 negativitronPosition;  /* 0x1160: x is from Sackboy */
        float negativitronAudioTime; /* 0x1168: seconds since it last could roar */
        float negativitronGooTime;   /* 0x116c: seconds in goo before he speeds up */
        UNKNOWN(0x1170, 0x1174);
        AnimData negativitronData;   /* 0x1174 */
        UNKNOWN(0x17d0, 0x17dc);
        float suckTime;              /* 0x17dc: seconds until he has him */
        int negativitronState;       /* 0x17e0, NegativitronState */
        AudioSource* negativitronVoice;   /* 0x17e4: only ours while its playId is negativitronVoiceId */
        u32 negativitronVoiceId;          /* 0x17e8 */
        AudioSource* negativitronLoop;    /* 0x17ec */
        float unknown17f0;
        bool roaring;                /* 0x17f4 */
        float unknown17f8;
        int sparksBone;              /* 0x17fc: "trSkel_body_sparksR" */

        static int m_pickupTransform[4];  /**< the bone of the costume that each CostumePickup hangs on */

        ~Data() {}
    };
    Data data;                   /* 0xc4 */
    Negativitron negativitron;   /* 0x1800 */
    Vehicle::Sackboy sackboy;    /* 0x1864 */
    Vehicle::Jetpack jetpack;    /* 0x190c */

    static CostumeData m_costumeData[COSTUME_PART_COUNT];
    static CostumeData m_costumeDataAsync[COSTUME_PART_COUNT];
    static GenericModel* m_pModelPickup[4];

    // Bones of the body, -1 if it has none
    static int m_tetherTransformIndexRight;
    static int m_tetherTransformIndexLeft;
    static int m_gliderTransformIndex;
    static int m_jetpackTransformIndex;

    Player(World* world);
    ~Player();

    void Update(float deltaTime);
    void Render(float deltaTime);
    void RenderAlpha(float deltaTime);
    void RenderShadow();

    bool HasPickup(CostumePickup kind) const { return data.pickupTime[kind] > 0.0f; }
    /** Whether the level stands still. */
    bool IsStopped() const { return data.deathTicks > 0 || data.unknownE30 || data.unknownE10; }

    void AdvanceAnimation(float deltaTime);
    void SetTargetClip(int clip, bool restart);
    void SetTargetClipSync(int clip, bool restart);

    // The costume
    void RefreshCostume(bool async);
    static bool LoadCostumePart(CostumePart part, int costume, AnimSet set);
    static bool LoadCostumePartAsync(CostumePart part, int costume, AnimSet set);
    static void CancelCostumePartAsync(CostumePart part);
    void CheckCostumeAsync();
    bool AsyncLoadIsDone();
    bool IsCostumeLoadPending();
    static void DeleteCostume();
    static void FindCostumeTransforms();

    // The string he hangs on in the menu, with a prop on it
    void UpdateTether(float deltaTime);
    void CollectFreebie();

    // Things he touches
    void BouncePad(Prop* prop);
    void BounceBrain();
    void Unsticky(Prop* prop);
    void UnloadPrefab(Prefab* prefab);
    void DeadlyTouch(DeathType death);
    void UseContinue(bool free);
    void CollectPickup(CostumePickup pickup);
    void DumpPickup(CostumePickup pickup);
    void DumpAllPickups();
    void CollectSticker(int sticker);
    void CollectSpecialSticker(int sticker);

    // The shield
    void CollectShield();
    void CollectShieldWithAutoShield();
    void CollectShieldAfterUsingHeart();
    void CollectShieldAfterDeadlyTouchWithCostumePickup();
    void DumpShield();
    void UpdateAutoShieldFairy(float deltaTime);
    void RenderAutoShieldFairy(float deltaTime);

    // The Negativitron
    void InitialiseNegativitron();
    void RestartNegativitron();
    void ResetNegativitron(bool reset);
    void UpdateNegativitron(float deltaTime);
    void NegativitronRandomRoar(float deltaTime);
    void PlayNegativatronAudio(AudioFX::ID sound);
    int GetNegState();
    void RenderNegativitron();
    void RenderAlphaNegativitron();
};
