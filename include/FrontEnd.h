#pragma once
#include "AnimBlend.h"
#include "MenuPages.h"
#include "Screen.h"
#include "SerialiseObject.h"
#include "types.h"

class GenericModel;
class Parallax;
class Player;
enum Chest { CHEST_0 };                 /* which of the two kinds of chest */
enum ChestAwardType { CHEST_AWARD_0 };
enum ChestReward { CHEST_REWARD_0 };    /* what comes out of it: one of the seven prize models */
enum Upgradable { UPGRADE_GLIDER, UPGRADE_MAGNET, UPGRADE_2, UPGRADE_JETPACK, UPGRADE_SHIELD };

/** The main menu, with Sackboy in his pod, the costume changer, the shop and the prize chests. */
class FrontEnd : public Screen {
public:
    /** Where the camera stands for each part of the menu. Read from Config/FrontEnd.txt, probably. */
    struct Config : public SerialiseObject {
        FVec3 cameraPos;                    /* 0x20 */
        FVec3 cameraFocus;                  /* 0x2c */
        float cameraFovY;                   /* 0x38 */
        FVec3 cameraMenuPos;                /* 0x3c */
        FVec3 cameraMenuFocus;              /* 0x48 */
        float cameraMenuFovY;               /* 0x54 */
        FVec3 cameraChestPos;               /* 0x58 */
        FVec3 cameraChestFocus;             /* 0x64 */
        float cameraChestFovY;              /* 0x70 */
        FVec3 cameraShoppitPos;             /* 0x74 */
        FVec3 cameraShoppitFocus;           /* 0x80 */
        float cameraShoppitFovY;            /* 0x8c */
        float cameraIntroTime;              /* 0x90 */
        FVec3 cameraIntroPos;               /* 0x94 */
        FVec3 cameraIntroFocus;             /* 0xa0 */
        float cameraIntroFovY;              /* 0xac */
        FVec3 podPosition;                  /* 0xb0 */
        float podRotate;                    /* 0xbc */

        Config();
    };

    Menu::MainStorage menu;      /* 0x4 */
    Parallax* parallax;          /* 0x35f8 */
    Player* player;              /* 0x35fc */
    /* Requests from the menu pages, handled by UpdateFrame. */
    bool costumeNewBody;         /* 0x3600 */
    bool costumeNewHead;         /* 0x3601 */
    bool costumeNewLegs;         /* 0x3602 */
    bool costumeReset;           /* 0x3603 */
    bool purchaseNewCostume;     /* 0x3604 */
    bool purchaseSucceeded;      /* 0x3605 */
    bool purchaseFailed;         /* 0x3606 */
    bool moveToBubbles;          /* 0x3607 */
    bool moveToHearts;           /* 0x3608 */
    bool upgradeMagnet;          /* 0x3609 */
    bool upgradeGlider;          /* 0x360a */
    bool upgradeJetpack;         /* 0x360b */
    bool costumeScreenActive;    /* 0x360c */
    bool customScreenActive;     /* 0x360d */
    FVec3 cameraFocus;           /* 0x3610 */
    FVec3 cameraPos;             /* 0x361c */
    float cameraFovY;            /* 0x3628 */
    int unknown362c;             /* 0x362c */
    Config config;               /* 0x3630 */
    float swayAngle;             /* 0x36f0: degrees, for the small movement of the camera */
    GenericModel* heldModel;     /* 0x36f4: another model on Sackboy; always null, probably */
    int heldBone;                /* 0x36f8 */
    GenericModel* upgradeModel;  /* 0x36fc: the one that Sackboy shows off, or null */
    int upgradeBone;             /* 0x3700 */
    float heldScale;             /* 0x3704 */
    GenericModel* groundModel;   /* 0x3708 */
    GenericModel* podModel;      /* 0x370c */
    /* By upgrade level. */
    GenericModel* gliderModels[6];   /* 0x3710 */
    GenericModel* jetpackModels[6];  /* 0x3728 */
    GenericModel* magnetModels[6];   /* 0x3740 */
    GenericModel* shieldModels[6];   /* 0x3758 */
    /* The bone of Sackboy that each of them hangs on. */
    int gliderBone;              /* 0x3770 */
    int jetpackBone;             /* 0x3774 */
    int magnetBone;              /* 0x3778 */
    int shieldBone;              /* 0x377c */
    GenericModel* chestModels[2];    /* 0x3780, by Chest */
    GenericModel* chestModel;    /* 0x3788: the one on the screen, or null */
    AnimBlend chestAnims[2];     /* 0x378c */
    AnimData chestData[2];       /* 0x37e4 */
    int chest;                   /* 0x449c, Chest */
    int chestState;              /* 0x44a0: 1 when it can be opened */
    GenericModel* fireworksModel;    /* 0x44a4 */
    AnimBlend fireworksAnim;     /* 0x44a8 */
    AnimData fireworksData;      /* 0x44d4 */
    bool fireworksOn;            /* 0x4b30 */
    float fireworksDelay;        /* 0x4b34 */
    GenericModel* sprayModel;    /* 0x4b38: a third kind of confetti */
    AnimBlend sprayAnim;         /* 0x4b3c */
    AnimData sprayData;          /* 0x4b68 */
    bool sprayOn;                /* 0x51c4 */
    GenericModel* confettiModels[2];  /* 0x51c8 */
    AnimBlend confettiAnims[2];  /* 0x51d0 */
    AnimData confettiData[2];    /* 0x5228 */
    bool confettiOn[2];          /* 0x5ee0 */
    GenericModel* prizeModels[7];    /* 0x5ee4 */
    GenericModel* prizeModel;    /* 0x5f00: the one on the screen, or null */
    AnimBlend prizeAnims[7];     /* 0x5f04 */
    AnimData prizeData[7];       /* 0x6038 */
    int prize;                   /* 0x8cbc, ChestReward */
    float prizeTime;             /* 0x8cc0: seconds it has been shown */
    GenericModel* godraysModel;  /* 0x8cc4 */
    GenericModel* godraysShown;  /* 0x8cc8: the same model while it is on the screen, or null */
    AnimBlend godraysAnim;       /* 0x8ccc */
    AnimData godraysData;        /* 0x8cf8 */
    float confettiDelay;         /* 0x9354, probably: seconds from opening the chest to the spray */
    bool confettiStarted;        /* 0x9358 */

    FrontEnd();
    virtual ~FrontEnd();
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

    void EnterMainMenu();
    void RefreshCostume();
    void RefreshPickupTransforms();
    void RenderChest(u32 pass);
    void TriggerUpgradeOn(Upgradable upgrade, bool unknown);
    void TriggerUpgradeOff();
    void TriggerChestOn(Chest chest);
    void TriggerChestOpen(ChestAwardType award);
    void TriggerChestOff();
    void TriggerChestConfetti(ChestAwardType award);
    void TriggerPrizeOn(ChestReward reward);
    void TriggerGodrays();
};

inline FrontEnd::FrontEnd() : sprayOn(false) {
    for (int i = 0; i < 2; i++)
        confettiOn[i] = false;
    unknown362c = 0;
}
