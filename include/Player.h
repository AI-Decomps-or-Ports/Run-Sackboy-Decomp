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
    NEGATIVITRON_INTRO = 0,       /* probably */
    NEGATIVITRON_OFF = 7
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
        int unknownC8;               /* 0xc8 */
        int unknownCc;               /* 0xcc */
        float tetherLength;          /* 0xd0, probably */
        int tetherProp;              /* 0xd4: type of the prop that hangs on the string */
        int tetherPropState;         /* 0xd8: -1 none, -2 to be loaded, probably */
        Texture* tetherTexture;      /* 0xdc */
        GenericModel* spawnModel;    /* 0xe0 */
        AnimData spawnData;          /* 0xe4 */
        Ribbon* ribbons[2];          /* 0x740 */
        Texture* contrailTexture;    /* 0x748 */
        GenericModel* gliderModel;   /* 0x74c */
        GenericModel* magnetModel;   /* 0x750 */
        int unknown754;              /* 0x754 */
        GenericModel* jetpackModel;  /* 0x758 */
        GenericModel* magnetRingModel;       /* 0x75c */
        GenericModel* magnetRingLayer2Model; /* 0x760 */
        GenericModel* shieldModel;           /* 0x764 */
        GenericModel* shieldHighlightModel;  /* 0x768 */
        GenericModel* stickersModel; /* 0x76c */
        AnimData bodyData;           /* 0x770 */
        int cameraBone;              /* 0xdcc: "trSkel_body_camera" */
        int aimBone;                 /* 0xdd0: "trSkel_body_aim" */

        World* world;                /* 0xdd4 */
        UNKNOWN(0xdd8, 0xe00);
        bool unknownE00;             /* 0xe00 */
        UNKNOWN(0xe01, 0xe03);
        bool unknownE03[2];          /* 0xe03 */
        bool unknownE05;             /* 0xe05 */
        bool jetpackOn;              /* 0xe06, probably */
        UNKNOWN(0xe07, 0xe08);
        bool unknownE08;             /* 0xe08: the level stands still while set */
        bool unknownE09;             /* 0xe09 */
        bool unknownE0a;             /* 0xe0a: nothing can hurt him while set */
        bool unknownE0b;             /* 0xe0b */
        bool unknownE0c;             /* 0xe0c */
        bool unknownE0d;             /* 0xe0d */
        bool unknownE0e;             /* 0xe0e */
        bool unknownE0f;             /* 0xe0f */
        bool unknownE10;             /* 0xe10: the level stands still while set */
        UNKNOWN(0xe11, 0xe14);
        float unknownE14;            /* 0xe14 */
        float runTime;               /* 0xe18, probably: the auto shield is only offered in the first 3 seconds */
        UNKNOWN(0xe1c, 0xe24);
        bool stuck;                  /* 0xe24: holds on to a sticky prop */
        bool unknownE25;             /* 0xe25 */
        bool unknownE26;             /* 0xe26 */
        UNKNOWN(0xe27, 0xe2c);
        Prop* standingOn;            /* 0xe2c, probably */
        bool unknownE30;             /* 0xe30: the level stands still while set */
        float spawnTime;             /* 0xe34: seconds until he can run after coming back */
        bool usedContinue;           /* 0xe38 */
        bool leaving;                /* 0xe39, probably: the spawn animation runs backwards */
        bool unknownE3a;             /* 0xe3a */
        bool unknownE3b;             /* 0xe3b */
        int dashTicks;               /* 0xe3c, probably: frames that the dash still lasts */
        int deathTicks;              /* 0xe40, probably: above 0 while dying */
        int deathType;               /* 0xe44, DeathType */
        UNKNOWN(0xe48, 0xe4c);
        bool electrocuted;           /* 0xe4c: which way he is dying */
        bool exploded;               /* 0xe4d */
        bool spiked;                 /* 0xe4e */
        bool died;                   /* 0xe4f */
        bool caught;                 /* 0xe50: by the Negativitron */
        UNKNOWN(0xe51, 0xe5c);
        int jumpClip;                /* 0xe5c, AnimClipID, probably: chosen at random */
        UNKNOWN(0xe60, 0xe78);
        float shieldFlash;           /* 0xe78, probably */
        UNKNOWN(0xe7c, 0xe84);
        float speedMax;              /* 0xe84 */
        float warmUp;                /* 0xe88: part of the full speed, after a head start or losing a pickup */
        int pickupCount;             /* 0xe8c */
        int lastPickup;              /* 0xe90, CostumePickup */
        float pickupTime[4];         /* 0xe94: seconds left of the glider, the magnet, the zapper (probably) and the jetpack */
        UNKNOWN(0xea4, 0xfb4);
        float shieldTime;            /* 0xfb4: seconds left */
        UNKNOWN(0xfb8, 0xfc4);
        int autoShieldState;         /* 0xfc4, FairyState */
        UNKNOWN(0xfc8, 0xfcc);
        float fairyOffsetX;          /* 0xfcc: from Sackboy; she flies in from the left, and out again */
        float fairyOffsetY;          /* 0xfd0 */
        float fairyPhase;            /* 0xfd4: of her bobbing up and down */
        UNKNOWN(0xfd8, 0xfe0);
        FVec2 fairyPosition;         /* 0xfe0 */
        UNKNOWN(0xfe8, 0x1144);
        FVec2 position;              /* 0x1144 */
        FVec2 velocity;              /* 0x114c, per frame */
        GenericModel* negativitronModel;  /* 0x1154 */
        float negativitronSpeed;     /* 0x1158 */
        UNKNOWN(0x115c, 0x1160);
        float negativitronX;         /* 0x1160: from Sackboy */
        float negativitronY;         /* 0x1164 */
        float negativitronAudioTime; /* 0x1168: seconds since it last could roar */
        float negativitronGooTime;   /* 0x116c: seconds in goo before he speeds up */
        UNKNOWN(0x1170, 0x1174);
        AnimData negativitronData;   /* 0x1174 */
        UNKNOWN(0x17d0, 0x17e0);
        int negativitronState;       /* 0x17e0, NegativitronState */
        AudioSource* negativitronVoice;   /* 0x17e4: only ours while its playId is negativitronVoiceId */
        u32 negativitronVoiceId;          /* 0x17e8 */
        AudioSource* negativitronLoop;    /* 0x17ec */
        float unknown17f0;
        bool unknown17f4;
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

    void AdvanceAnimation(float deltaTime);
    void SetTargetClip(int clip, bool restart);
    void SetTargetClipSync(int clip, bool restart);

    // The costume
    void RefreshCostume(bool async);
    static bool LoadCostumePart(CostumePart part, int costume, AnimSet set);
    static bool LoadCostumePartAsync(CostumePart part, int costume, AnimSet set);
    static void CancelCostumePartAsync(CostumePart part);
    void CheckCostumeAsync();
    static bool AsyncLoadIsDone();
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
