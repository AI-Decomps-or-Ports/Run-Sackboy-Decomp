#pragma once
#include "AnimBlend.h"
#include "Engine.h"
#include "Tether.h"
#include "Vehicle.h"
#include "types.h"

class Prop;
class Ribbon;
struct Prefab;
struct World;

enum CostumePart { COSTUME_PART_0, COSTUME_PART_COUNT = 3 };
enum AnimSet { ANIM_SET_0 };
enum DeathType { DEATH_0 };

/** States of the Negativitron, the monster that chases the player. */
enum NegativitronState {
    NEGATIVITRON_INTRO = 0,       /* probably */
    NEGATIVITRON_OFF = 7
};

/** One of the three parts of the costume (probably head, body and legs), and its animations. */
struct CostumeData {
    GenericModel* model;     /* 0x0 */
    AnimData anim;           /* 0x4 */
    int unknown660;          /* 0x660 */
    int unknown664;          /* 0x664, starts at -1 */
    int request;             /* 0x668: AsyncFile request, or -1 */

    CostumeData() { Clear(); }

    void Clear() {
        AnimData empty;
        model = 0;
        anim = empty;
        unknown660 = 0;
        unknown664 = -1;
        request = -1;
    }
};

/** Sackboy in the run, with everything he can wear, and the Negativitron behind him. */
class Player {
public:
    int unknown0;
    int unknown4;                /* 0x4: chooses which meshes of the costume are drawn; probably the size of the head part or a hat */
    UNKNOWN(0x8, 0xc);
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
        UNKNOWN(0xe01, 0xe08);
        bool unknownE08;             /* 0xe08: the level stands still while set */
        UNKNOWN(0xe09, 0xe0a);
        bool unknownE0a;             /* 0xe0a: set once the run is over for him, probably */
        UNKNOWN(0xe0b, 0xe0f);
        bool unknownE0f;             /* 0xe0f */
        bool unknownE10;             /* 0xe10: the level stands still while set */
        UNKNOWN(0xe11, 0xe24);
        bool stuck;                  /* 0xe24: holds on to a sticky prop */
        bool unknownE25;             /* 0xe25 */
        bool unknownE26;             /* 0xe26 */
        UNKNOWN(0xe27, 0xe2c);
        Prop* standingOn;            /* 0xe2c, probably */
        bool unknownE30;             /* 0xe30: the level stands still while set */
        float unknownE34;            /* 0xe34 */
        bool usedContinue;           /* 0xe38 */
        UNKNOWN(0xe39, 0xe40);
        int deathTicks;              /* 0xe40, probably: above 0 while dying */
        UNKNOWN(0xe44, 0xe78);
        float shieldFlash;           /* 0xe78, probably */
        UNKNOWN(0xe7c, 0xe84);
        float speedMax;              /* 0xe84 */
        float warmUp;                /* 0xe88: part of the full speed, after a head start or losing a pickup */
        int pickupCount;             /* 0xe8c */
        UNKNOWN(0xe90, 0xe94);
        float pickupTime[4];         /* 0xe94: seconds left of the glider, the magnet, the zapper (probably) and the jetpack */
        UNKNOWN(0xea4, 0xfb4);
        float shieldTime;            /* 0xfb4: seconds left */
        UNKNOWN(0xfb8, 0xfc4);
        int autoShieldState;         /* 0xfc4, probably: what the fairy of the auto shield does */
        UNKNOWN(0xfc8, 0x1144);
        FVec2 position;              /* 0x1144 */
        FVec2 velocity;              /* 0x114c, per frame */
        GenericModel* negativitronModel;  /* 0x1154 */
        float negativitronSpeed;     /* 0x1158 */
        UNKNOWN(0x115c, 0x1160);
        float negativitronX;         /* 0x1160: from Sackboy */
        UNKNOWN(0x1164, 0x1168);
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

        ~Data() {}
    };
    Data data;                   /* 0xc4 */
    Negativitron negativitron;   /* 0x1800 */
    Vehicle::Sackboy sackboy;    /* 0x1864 */
    Vehicle::Jetpack jetpack;    /* 0x190c */

    static CostumeData m_costumeData[COSTUME_PART_COUNT];
    static CostumeData m_costumeDataAsync[COSTUME_PART_COUNT];
    static GenericModel* m_pModelPickup[4];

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
    static void LoadCostumePart(CostumePart part, int costume, AnimSet set);
    static void LoadCostumePartAsync(CostumePart part, int costume, AnimSet set);
    static void CancelCostumePartAsync(CostumePart part);
    void CheckCostumeAsync();
    static bool AsyncLoadIsDone();
    bool IsCostumeLoadPending();
    static void DeleteCostume();
    void FindCostumeTransforms();

    // The string he hangs on in the menu, with a prop on it
    void UpdateTether(float deltaTime);
    void CollectFreebie();

    // Things he touches
    void BouncePad(Prop* prop);
    void BounceBrain();
    void Unsticky(Prop* prop);
    void UnloadPrefab(Prefab* prefab);
    void DeadlyTouch(DeathType death);
    void UseContinue(bool unused);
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
