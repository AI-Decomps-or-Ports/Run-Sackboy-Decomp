#pragma once
#include "AnimBlend.h"
#include "MenuPages.h"
#include "Screen.h"
#include "SerialiseObject.h"
#include "types.h"

class Player;
enum Chest { CHEST_0 };
enum ChestAwardType { CHEST_AWARD_0 };
enum ChestReward { CHEST_REWARD_0 };
enum Upgradable { UPGRADABLE_0 };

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
    FVec3 cameraPos;             /* 0x3610 */
    FVec3 cameraFocus;           /* 0x361c */
    float cameraFovY;            /* 0x3628 */
    int unknown362c;             /* 0x362c */
    Config config;               /* 0x3630 */
    float introTime;             /* 0x36f0, probably */
    UNKNOWN(0x36f4, 0x36fc);
    int upgradeState;            /* 0x36fc: 0 when nothing is being upgraded */
    UNKNOWN(0x3700, 0x3788);
    int chestState3788;          /* 0x3788 */
    AnimBlend chestAnims[2];     /* 0x378c */
    AnimData chestData[2];       /* 0x37e4 */
    UNKNOWN(0x449c, 0x44a0);
    int chestAnimState;          /* 0x44a0 */
    int unknown44a4;             /* 0x44a4 */
    AnimBlend anim44a8;          /* 0x44a8 */
    AnimData data44d4;           /* 0x44d4 */
    bool unknown4b30;            /* 0x4b30 */
    UNKNOWN(0x4b31, 0x4b3c);
    AnimBlend anim4b3c;          /* 0x4b3c */
    AnimData data4b68;           /* 0x4b68 */
    bool unknown51c4;            /* 0x51c4 */
    UNKNOWN(0x51c5, 0x51d0);
    AnimBlend anims51d0[2];      /* 0x51d0 */
    AnimData data5228[2];        /* 0x5228 */
    bool unknown5ee0[2];         /* 0x5ee0 */
    UNKNOWN(0x5ee2, 0x5f00);
    int unknown5f00;             /* 0x5f00 */
    AnimBlend prizeAnims[7];     /* 0x5f04 */
    AnimData prizeData[7];       /* 0x6038 */
    UNKNOWN(0x8cbc, 0x8cc4);
    int godraysModel;            /* 0x8cc4, probably */
    int unknown8cc8;             /* 0x8cc8 */
    AnimBlend godraysAnim;       /* 0x8ccc */
    AnimData godraysData;        /* 0x8cf8 */
    int unknown9354;             /* 0x9354 */
    bool unknown9358;            /* 0x9358 */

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
