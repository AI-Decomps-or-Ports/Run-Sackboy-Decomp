#include "FrontEnd.h"

#include <GLES2/gl2.h>

#include "AppMain.h"
#include "Engine.h"
#include "GameConfig.h"
#include "Parallax.h"
#include "Player.h"
#include "PlayerState.h"
#include "Poppit.h"
#include "Tether.h"
#include "ToolTipManager.h"

class PrimitiveBuffer;
extern float g_feCameraOffset;
void AudioStopMusic();
void AudioSetMusicVolume(float volume);
namespace AppMain {
void LoadFeTex();
bool TouchTestRect(const FVec2& position, const FVec2& size, FVec2* outPosition, bool allowRear);
FVec2 TouchGetDragDelta(bool allowRear);
}
namespace Menu {
class Page;
Page* GetPage(u32 layer);
bool RestoreState();
void Flush(bool immediately, int layer);
void SetPage(Page* page, int layer);
void PushPage(Page* page, int layer, bool immediately);
}

#define DELETE(pointer) \
    if (pointer) {      \
        delete pointer; \
        pointer = 0;    \
    }

/** What the camera of the main menu looks at. */
enum FESceneFocus { SCENE_FOCUS_MAIN };
FESceneFocus g_sceneFocus;
void FrontendSetSceneFocus(FESceneFocus focus) { g_sceneFocus = focus; }

void FrontEnd::RefreshCostume() { player->RefreshCostume(true); }
void FrontEnd::BeginLoad() { AppMain::SetRender2d(true); }

/** One piece of the loading; true when everything is there. The steps left out do nothing. */
bool FrontEnd::LoadStep(int step) {
    switch (step) {
        case 0:
            Player::DeleteCostume();
            break;
        case 5:
            AppMain::GetParticleSystem()->Reset();
            AppMain::GetParticleSystem()->SetAreaMin(FVec2(-5.0f, -0.25f));
            AppMain::GetParticleSystem()->SetAreaMax(FVec2(5.0f, 5.0f));
            AudioStopMusic();
            config.SerialiseIn("Config/FrontEnd.txt");
            GameConfig::ProcessSerialiseObject(&config, 2);
            break;
        case 6:
            AppMain::CheckSeason();
            break;
        case 7:
            AppMain::LoadFeTex();
            break;
        case 8:
            AudioFX::Load(AudioFX::MENU);
            break;
        case 9:
            parallax = new Parallax("Gardens", false);
            break;
        case 10:
            player = new Player(0);
            /* ORIGINAL BEHAVIOR: set twice. */
            player->SetTargetClip(ANIM_CLIP_FRONT_END, true);
            player->SetTargetClip(ANIM_CLIP_FRONT_END, true);
            break;
        case 11:
            groundModel = Resource::LoadModel("Models/Ground/Gardens/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 12:
            podModel = Resource::LoadModel("Models/Pods/Pod01/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 13:
            gliderModels[0] = Resource::LoadModel("Models/Misc/Glider_1/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 14:
            gliderModels[1] = Resource::LoadModel("Models/Misc/Glider_2/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 15:
            gliderModels[2] = Resource::LoadModel("Models/Misc/Glider_3/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 16:
            gliderModels[3] = Resource::LoadModel("Models/Misc/Glider_4/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 17:
            gliderModels[4] = Resource::LoadModel("Models/Misc/Glider_5/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 18:
            gliderModels[5] = Resource::LoadModel("Models/Misc/Glider_6/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 19:
            jetpackModels[0] = Resource::LoadModel("Models/Misc/Jetpack_1/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 20:
            jetpackModels[1] = Resource::LoadModel("Models/Misc/Jetpack_2/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 21:
            jetpackModels[2] = Resource::LoadModel("Models/Misc/Jetpack_3/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 22:
            jetpackModels[3] = Resource::LoadModel("Models/Misc/Jetpack_4/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 23:
            jetpackModels[4] = Resource::LoadModel("Models/Misc/Jetpack_5/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 24:
            jetpackModels[5] = Resource::LoadModel("Models/Misc/Jetpack_6/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 25:
            magnetModels[0] = Resource::LoadModel("Models/Misc/Magnet_1/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 26:
            magnetModels[1] = Resource::LoadModel("Models/Misc/Magnet_2/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 27:
            magnetModels[2] = Resource::LoadModel("Models/Misc/Magnet_3/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 28:
            magnetModels[3] = Resource::LoadModel("Models/Misc/Magnet_4/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 29:
            magnetModels[4] = Resource::LoadModel("Models/Misc/Magnet_5/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 30:
            magnetModels[5] = Resource::LoadModel("Models/Misc/Magnet_6/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 31:
            shieldModels[0] = Resource::LoadModel("Models/Misc/Shield_1/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 32:
            shieldModels[1] = Resource::LoadModel("Models/Misc/Shield_2/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 33:
            shieldModels[2] = Resource::LoadModel("Models/Misc/Shield_3/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 34:
            shieldModels[3] = Resource::LoadModel("Models/Misc/Shield_4/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 35:
            shieldModels[4] = Resource::LoadModel("Models/Misc/Shield_5/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 36:
            shieldModels[5] = Resource::LoadModel("Models/Misc/Shield_6/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 37:
            chestModels[0] = Resource::LoadModel("Models/Chest/gameplay/costume1/body/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 38:
            LoadAnimClip(chestData[0], "Models/Chest/gameplay/costume1/body/model", AsyncFile::PRIORITY_0);
            break;
        case 39:
            chestModels[1] = Resource::LoadModel("Models/Chest/gameplay/costume0/body/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 40:
            LoadAnimClip(chestData[1], "Models/Chest/gameplay/costume0/body/model", AsyncFile::PRIORITY_0);
            break;
        case 41:
            confettiModels[0] = Resource::LoadModel("Models/confetti/gameplay/costume2/body/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 42:
            LoadAnimClip(confettiData[0], "Models/confetti/gameplay/costume2/body/model", AsyncFile::PRIORITY_0);
            break;
        case 43:
            confettiModels[1] = Resource::LoadModel("Models/confetti/gameplay/costume6/body/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 44:
            LoadAnimClip(confettiData[1], "Models/confetti/gameplay/costume6/body/model", AsyncFile::PRIORITY_0);
            break;
        case 45:
            sprayModel = Resource::LoadModel("Models/confetti/gameplay/costume3/body/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 46:
            LoadAnimClip(sprayData, "Models/confetti/gameplay/costume3/body/model", AsyncFile::PRIORITY_0);
            break;
        case 47:
            fireworksModel = Resource::LoadModel("Models/Fireworks/gameplay/costume3/body/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 48:
            LoadAnimClip(fireworksData, "Models/Fireworks/gameplay/costume3/body/model", AsyncFile::PRIORITY_0);
            break;
        case 49:
            prizeModels[1] = Resource::LoadModel("Models/Chest/gameplay/costume2/body/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 50:
            LoadAnimClip(prizeData[1], "Models/Chest/gameplay/costume2/body/model", AsyncFile::PRIORITY_0);
            break;
        case 51:
            prizeModels[2] = Resource::LoadModel("Models/Chest/gameplay/costume3/body/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 52:
            LoadAnimClip(prizeData[2], "Models/Chest/gameplay/costume3/body/model", AsyncFile::PRIORITY_0);
            break;
        case 53:
            prizeModels[3] = Resource::LoadModel("Models/Chest/gameplay/costume4/body/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 54:
            LoadAnimClip(prizeData[3], "Models/Chest/gameplay/costume4/body/model", AsyncFile::PRIORITY_0);
            break;
        case 55:
            prizeModels[0] = Resource::LoadModel("Models/Chest/gameplay/costume5/body/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 56:
            LoadAnimClip(prizeData[0], "Models/Chest/gameplay/costume5/body/model", AsyncFile::PRIORITY_0);
            break;
        case 57:
            prizeModels[5] = Resource::LoadModel("Models/Chest/gameplay/costume6/body/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 58:
            LoadAnimClip(prizeData[5], "Models/Chest/gameplay/costume6/body/model", AsyncFile::PRIORITY_0);
            break;
        case 59:
            prizeModels[4] = Resource::LoadModel("Models/Chest/gameplay/costume7/body/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 60:
            LoadAnimClip(prizeData[4], "Models/Chest/gameplay/costume7/body/model", AsyncFile::PRIORITY_0);
            break;
        case 61:
            prizeModels[6] = Resource::LoadModel("Models/Chest/gameplay/costume8/body/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 62:
            LoadAnimClip(prizeData[6], "Models/Chest/gameplay/costume8/body/model", AsyncFile::PRIORITY_0);
            break;
        case 63:
            godraysModel = Resource::LoadModel("Models/Godrays/gameplay/costume0/body/model", false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
            break;
        case 64:
            LoadAnimClip(godraysData, "Models/Godrays/gameplay/costume0/body/model", AsyncFile::PRIORITY_0);
            break;
    }
    return step > 64;
}

void FrontEnd::Enter() {
    AppMain::SetCameraUp(FVec3(0.0f, 1.0f, 0.0f));
    AppMain::SetCameraPos(FVec3(0.0f, 5.0f, 20.0f));
    AppMain::SetCameraFocus(FVec3(0.0f, 5.0f, 0.0f));
    cameraFocus = config.cameraFocus;
    cameraPos = config.cameraPos;
    cameraFovY = config.cameraFovY;
    swayAngle = 0.0f;
    /* ORIGINAL BEHAVIOR: set twice. */
    player->SetTargetClip(ANIM_CLIP_FRONT_END, true);
    player->SetTargetClip(ANIM_CLIP_FRONT_END, true);
    unknown362c = 0;
    chestModel = 0;
    prizeModel = 0;
    godraysShown = 0;
    fireworksOn = false;
    for (int i = 0; i < 2; i++)
        confettiOn[i] = false;
    sprayOn = false;
    costumeNewBody = false;
    costumeNewHead = false;
    costumeNewLegs = false;
    costumeReset = false;
    purchaseNewCostume = false;
    purchaseSucceeded = false;
    purchaseFailed = false;
    moveToBubbles = false;
    moveToHearts = false;
    upgradeMagnet = false;
    upgradeGlider = false;
    upgradeJetpack = false;
    costumeScreenActive = false;
    heldModel = 0;
    heldBone = 0;
    upgradeModel = 0;
    upgradeBone = 0;
    heldScale = 0;
    AudioSetMusicVolume(AppMain::GetMusicVolume() * 0.25f);
    AudioBeginMusic("credits", true);
    AppMain::GetTether()->SetPhysics(-0.00002f, 0.3f, 0.075f, 0.91f);
    if (!Menu::RestoreState())
        Menu::PushPage((Menu::Page*)&menu.unknown_0[0x44], 0, false);
    if (AppMain::GetPlayerState()->season == 1)
        AppMain::AddSnow(100, -3.5f, 1.0f);
}

void FrontEnd::EnterMainMenu() { Menu::PushPage((Menu::Page*)&menu.unknown_0[0x44], 0, false); }

void FrontEnd::Exit() {
    AppMain::GetPlayerState()->SaveState();
    Player::DeleteCostume();
    DELETE(groundModel)
    DELETE(podModel)
    DELETE(player)
    for (int level = 0; level < 6; level++) {
        DELETE(gliderModels[level])
        DELETE(jetpackModels[level])
        DELETE(magnetModels[level])
        DELETE(shieldModels[level])
    }
    DELETE(chestModels[0])
    chestData[0].Release();
    DELETE(chestModels[1])
    chestData[1].Release();
    for (int i = 0; i < 7; i++) {
        DELETE(prizeModels[i])
        prizeData[i].Release();
    }
    DELETE(confettiModels[0])
    confettiData[0].Release();
    DELETE(confettiModels[1])
    confettiData[1].Release();
    DELETE(fireworksModel)
    DELETE(sprayModel)
    DELETE(godraysModel)
    fireworksData.Release();
    sprayData.Release();
    godraysData.Release();
    AppMain::GetTether()->SetPhysics(-0.00001f, 0.3f, 0.1f, 0.91f);
    AudioFX::Release(AudioFX::MENU);
    DELETE(parallax)
    Menu::Flush(false, 0);
    Menu::SetPage(0, 0);
    AppMain::ReleaseFeTex();
}

/** Finds the bones that the upgrades hang on. */
void FrontEnd::RefreshPickupTransforms() {
    gliderBone = Player::m_costumeData[1].anim.FindBone(StringCrc32("trSkel_body_glide"));
    magnetBone = Player::m_costumeData[1].anim.FindBone(StringCrc32("trSkel_body_right"));
    jetpackBone = Player::m_costumeData[1].anim.FindBone(StringCrc32("trSkel_body_jet"));
    shieldBone = Player::m_costumeData[1].anim.FindBone(StringCrc32("trSkel_body_jet"));
}

void FrontEnd::RenderFrame2D(PrimitiveBuffer*) { AppMain::IsEnteringTransition(); }
void FrontEnd::RenderFramePostMenu2D(PrimitiveBuffer*) {}

void FrontEnd::TriggerGodrays() {
    godraysShown = godraysModel;
    godraysAnim.SetClip(ANIM_CLIP_GODRAYS, true);
    confettiDelay = 0.0f;
}

/** Puts an upgrade on Sackboy: the one the player has, or the one they could buy next. */
void FrontEnd::TriggerUpgradeOn(Upgradable upgrade, bool next) {
    int level = AppMain::GetPlayerState()->upgradeLevel[upgrade];
    if (next)
        level++;
    if (level > 5)
        level = 5;
    switch (upgrade) {
        case UPGRADE_GLIDER:
            upgradeBone = gliderBone;
            upgradeModel = gliderModels[level];
            break;
        case UPGRADE_MAGNET:
            upgradeBone = magnetBone;
            upgradeModel = magnetModels[level];
            break;
        case UPGRADE_JETPACK:
            upgradeBone = jetpackBone;
            upgradeModel = jetpackModels[level];
            break;
        case UPGRADE_SHIELD:
            upgradeBone = shieldBone;
            upgradeModel = shieldModels[level];
            break;
        default:
            break;
    }
}

void FrontEnd::TriggerUpgradeOff() { upgradeModel = 0; }

/** Shows a chest that has not been opened, and gets everything ready that comes out of it. */
void FrontEnd::TriggerChestOn(Chest newChest) {
    chest = newChest;
    chestModel = chestModels[newChest];
    chestAnims[0].SetSubFrames(1);
    chestAnims[1].SetSubFrames(1);
    fireworksAnim.SetSubFrames(1);
    fireworksAnim.from.clip = ANIM_CLIP_FIREWORKS;
    fireworksAnim.to.clip = ANIM_CLIP_FIREWORKS;
    confettiAnims[0].SetSubFrames(1);
    confettiAnims[1].SetSubFrames(1);
    confettiAnims[0].from.clip = ANIM_CLIP_CONFETTI_0;
    confettiAnims[0].to.clip = ANIM_CLIP_CONFETTI_0;
    confettiAnims[1].from.clip = ANIM_CLIP_CONFETTI_1;
    confettiAnims[1].to.clip = ANIM_CLIP_CONFETTI_1;
    sprayAnim.SetSubFrames(1);
    sprayAnim.from.clip = ANIM_CLIP_SPRAY;
    sprayAnim.to.clip = ANIM_CLIP_SPRAY;
    fireworksData.clips[ANIM_CLIP_FIREWORKS].loops = false;
    confettiData[0].clips[ANIM_CLIP_CONFETTI_0].loops = false;
    /* ORIGINAL BEHAVIOR: probably meant to be ANIM_CLIP_CONFETTI_1. */
    confettiData[1].clips[ANIM_CLIP_CONFETTI_0].loops = false;
    sprayData.clips[ANIM_CLIP_SPRAY].loops = false;
    chestAnims[0].from.clip = ANIM_CLIP_CHEST_0;
    chestAnims[0].to.clip = ANIM_CLIP_CHEST_0;
    chestAnims[1].from.clip = ANIM_CLIP_CHEST_1;
    chestAnims[1].to.clip = ANIM_CLIP_CHEST_1;
    chestAnims[0].SetClip(ANIM_CLIP_CHEST_0, true);
    chestAnims[1].SetClip(ANIM_CLIP_CHEST_1, true);
    chestData[0].clips[ANIM_CLIP_CHEST_0].loops = false;
    chestData[0].clips[ANIM_CLIP_CHEST_0_OPEN].loops = false;
    chestData[0].clips[ANIM_CLIP_CHEST_0_OPENED].loops = true;
    chestData[1].clips[ANIM_CLIP_CHEST_1].loops = false;
    chestData[1].clips[ANIM_CLIP_CHEST_1_OPEN].loops = false;
    chestData[1].clips[ANIM_CLIP_CHEST_1_OPENED].loops = true;
    godraysShown = 0;
    godraysAnim.SetSubFrames(1);
    godraysAnim.from.clip = ANIM_CLIP_GODRAYS;
    godraysAnim.from.ticks = 0;
    godraysAnim.to.clip = ANIM_CLIP_GODRAYS;
    godraysAnim.to.ticks = 0;
    godraysData.clips[ANIM_CLIP_GODRAYS].loops = false;
    godraysData.clips[ANIM_CLIP_90].loops = true;
    fireworksDelay = 0.0f;
    confettiDelay = 0.0f;
    confettiStarted = false;
}

void FrontEnd::TriggerPrizeOn(ChestReward reward) {
    prize = reward;
    prizeModel = prizeModels[reward];
    prizeAnims[reward].SetSubFrames(1);
    int clip = ANIM_CLIP_PRIZE_0 + prize;
    prizeAnims[prize].from.clip = clip;
    prizeAnims[prize].from.ticks = 0;
    prizeAnims[prize].to.clip = clip;
    prizeAnims[prize].to.ticks = 0;
    prizeAnims[prize].SetClip(clip, false);
    prizeData[prize].clips[clip].loops = false;
    prizeTime = 0.0f;
}

void FrontEnd::TriggerChestOpen(ChestAwardType) {
    if (chestState != 1)
        return;
    purchaseSucceeded = true;
    if (chestAnims[chest].to.clip == ANIM_CLIP_CHEST_0) {
        chestAnims[chest].SetClip(ANIM_CLIP_CHEST_0_OPEN, true);
        if (!sprayOn)
            confettiDelay = 0.2f;
    } else if (chestAnims[chest].to.clip == ANIM_CLIP_CHEST_1) {
        chestAnims[chest].SetClip(ANIM_CLIP_CHEST_1_OPEN, true);
        if (!sprayOn)
            confettiDelay = 0.4f;
    }
    PlayerState* state = AppMain::GetPlayerState();
    state->chests[chest]--;
    state->dirty = true;
}

void FrontEnd::TriggerChestConfetti(ChestAwardType award) {
    confettiStarted = true;
    if (award == 0) {
        sprayAnim.SetClip(ANIM_CLIP_SPRAY, true);
        sprayOn = true;
    } else {
        if (award == 2 || award == 3) {
            AudioFX::Play((AudioFX::ID)(VeryRandom::Get() % 3 + 0x10), 1.0f, 1.0f, false, false);
            confettiAnims[0].SetClip(ANIM_CLIP_CONFETTI_0, true);
            confettiOn[0] = true;
            confettiAnims[1].SetClip(ANIM_CLIP_CONFETTI_1, true);
            confettiOn[1] = true;
        }
        if (award == 3)
            fireworksDelay = 0.5f;
    }
}

void FrontEnd::TriggerChestOff() {
    chestModel = 0;
    prizeModel = 0;
    godraysShown = 0;
    fireworksOn = false;
    for (int i = 0; i < 2; i++)
        confettiOn[i] = false;
    sprayOn = false;
    confettiStarted = false;
}

/** Draws the chest and all that comes out of it. */
void FrontEnd::RenderChest(u32 pass) {
    if (!chestModel)
        return;
    if (chest == CHEST_0)
        AppMain::SetModelMatrix(Matrix44::Translation(FVec3(0.38f, 0.0f, 0.0f)), 0.05f);
    else
        AppMain::SetModelMatrix(Matrix44::Translation(FVec3(0.275f, 0.0f, 0.0f)), 0.05f);
    chestAnims[chest].Render(chestModel, chestData[chest], pass, ~0u);
    if (godraysShown && !sprayOn) {
        AppMain::SetModelMatrix(Matrix44::Translation(FVec3(-0.2f, 0.0f, 0.0f)), 0.05f);
        godraysAnim.Render(godraysShown, godraysData, pass, ~0u);
    }
    if (confettiOn[1]) {
        AppMain::SetModelMatrix(Matrix44::Translation(FVec3(-1.75f, 2.0f, 1.2f)), 0.05f);
        confettiAnims[1].Render(confettiModels[1], confettiData[1], pass, ~0u);
        AppMain::SetModelMatrix(Matrix44::Translation(FVec3(0.25f, 2.0f, 1.2f)), 0.05f);
        confettiAnims[1].Render(confettiModels[1], confettiData[1], pass, ~0u);
    }
    AppMain::SetModelMatrix(Matrix44::Translation(FVec3(0.275f, 0.0f, 0.0f)), 0.05f);
    if (confettiOn[0])
        confettiAnims[0].Render(confettiModels[0], confettiData[0], pass, ~0u);
    if (sprayOn)
        sprayAnim.Render(sprayModel, sprayData, pass, ~0u);
    if (fireworksOn)
        fireworksAnim.Render(fireworksModel, fireworksData, pass, ~0u);
    if (prizeModel) {
        FVec3 position(0.275f, 0.0f, 0.0f);
        position.y += sinf(prizeTime * 4.0f) * 0.05f + 0.2f;
        AppMain::SetModelMatrix(Matrix44::Translation(position), 0.05f);
        prizeAnims[prize].Render(prizeModel, prizeData[prize], pass, ~0u);
    }
}

/** Draws what throws a shadow. */
void FrontEnd::RenderFrameShadowBuffer() {
    int face = player->faceLayer;
    AppMain::SetModelMatrix(Matrix44::RotationY(config.podRotate * (3.14159f / 180.0f)) * Matrix44::Translation(config.podPosition), 0.05f);
    AppMain::SetModelMatrix(Matrix44::Translation(FVec3(0.0f, 0.0f, 0.0f)), 0.05f);
    AnimBlend& anim = player->anim;
    u32 meshMask = 1 | 1 << face;
    for (int part = 0; part < 3; part++)
        anim.Render(Player::m_costumeData[part].model, Player::m_costumeData[part].anim, 1, meshMask);
    RenderChest(1);
}

/** Draws the pod and what stands in it, and hangs the string of the menu's panel on Sackboy. */
void FrontEnd::RenderFrame3D() {
    /* The camera moves a little all the time. */
    FVec3 eye(cameraPos.x + sinf(swayAngle * (3.14159f / 180.0f)) * 0.02f + g_feCameraOffset,
              cameraPos.y + cosf(swayAngle * (3.14159f / 180.0f) * 2.0f) * 0.01f, cameraPos.z);
    AppMain::SetCameraFocus(cameraFocus);
    AppMain::SetCameraPos(eye);
    AppMain::SetCameraFov(cameraFovY);
    AppMain::SetShadowSize(8.0f, 6.0f);
    AppMain::SetLightDirection(FVec3(0.25f, 1.0f, 0.5f), cameraFocus);
    Matrix44 rotation = Matrix44::RotationY(config.podRotate * (3.14159f / 180.0f));
    Matrix44 place = Matrix44::Translation(config.podPosition);
    AppMain::SetModelMatrix(rotation * place, 1.0f);
    podModel->RenderSolid(PROGRAM_OF_MESH);
    for (float x = -10.0f; x < 10.0f; x += 10.8f) {
        place = Matrix44::Translation(FVec3(x, 0.0f, 0.0f));
        AppMain::SetModelMatrix(place, 1.0f);
        groundModel->RenderSolid(PROGRAM_OF_MESH);
    }
    parallax->Render(AppMain::GetView(), AppMain::GetEyePos(), 0.0f, 0.0f, 0.0f, 0.0f);
    RenderChest(1);
    AppMain::SetModelMatrix(Matrix44::Identity(), 1.0f);

    /* The end of the string: the left side of the panel, in the plane in which Sackboy stands. */
    Menu::Poppit* poppit = AppMain::GetPoppit();
    FVec2 position = poppit->position;
    FVec2 size = poppit->size;
    float hidden = 1.0f - poppit->shown;
    position.x += hidden * (poppit->hiddenPosition.x - position.x);
    position.y += hidden * (poppit->hiddenPosition.y - position.y);
    size.x += hidden * (poppit->hiddenSize.x - size.x);
    size.y += hidden * (poppit->hiddenSize.y - size.y);
    FVec2 centre(position.x + size.x * 0.5f, position.y + size.y * 0.5f);
    FVec3 point(centre.x - size.x * 0.5f + 1.0f, centre.y, 0.98f);
    AppMain::Unproject(point, point);
    float depth = point.z - eye.z;
    float part = -eye.z / depth;
    FVec3 end = eye + (point - eye) * part;
    player->UpdateTether(1.0f / 60.0f);
    AppMain::GetTether()->SetEndPos(end);
}

/** Draws Sackboy, after the picture of the pod was copied for what bends the light. */
void FrontEnd::RenderFramePostCopy3D() {
    int face = player->faceLayer;
    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    AnimBlend& anim = player->anim;
    AppMain::SetDefaultLights();
    AppMain::SetModelMatrix(Matrix44::Translation(FVec3(0.0f, 0.0f, 0.0f)), 0.05f);
    u32 meshMask = 1 | 1 << face;
    for (int part = 0; part < 3; part++)
        anim.Render(Player::m_costumeData[part].model, Player::m_costumeData[part].anim, 1, meshMask);
    if (heldModel) {
        Matrix44 transform = anim.GetCurrentMatrix(Player::m_costumeData[1].anim, heldBone);
        FVec3& position = *(FVec3*)transform.m[3];
        position = position * 0.05f;
        AppMain::SetModelMatrix(transform, heldScale * 0.05f);
        heldModel->RenderAll(PROGRAM_OF_MESH);
    }
    ParamTable* parameters = AppMain::GetParamTable();
    FVec3 light(1.0f, 1.0f, 1.0f);
    FVec3 dark(0.0f, 0.0f, 0.0f);
    parameters->Set(ParamTable::kLightCol, &dark);
    parameters->Set(ParamTable::kAmbientCol, &light);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    AppMain::SetReflectParams();
    AppMain::SetModelMatrix(Matrix44::Translation(FVec3(0.0f, 0.0f, 0.0f)), 0.05f);
    for (int part = 0; part < 3; part++)
        anim.Render(Player::m_costumeData[part].model, Player::m_costumeData[part].anim, 14, meshMask);
    AppMain::SetDefaultLights();
    RenderChest(6);
}

FrontEnd::~FrontEnd() {}

/** Moves the camera, picks what Sackboy does, and runs the chest with its prizes and confetti. */
void FrontEnd::UpdateFrame(float deltaTime) {
    player->CheckCostumeAsync();
    RefreshPickupTransforms();
    /* What Sackboy holds shrinks away before something else grows in its place. */
    if (upgradeModel != heldModel) {
        heldScale -= 0.1f;
        if (heldScale <= 0.0f) {
            heldScale = 0.0f;
            heldModel = upgradeModel;
            heldBone = upgradeBone;
        }
    } else {
        heldScale += 0.1f;
        if (heldScale > 1.0f)
            heldScale = 1.0f;
    }
    AppMain::GetToolTipManager()->Update(deltaTime);

    static float s_unusedAngle = 0.0f;
    s_unusedAngle += deltaTime * 10.0f;
    if (s_unusedAngle > 200.0f)
        s_unusedAngle -= 200.0f;
    swayAngle += deltaTime * 50.0f;
    if (swayAngle > 360.0f)
        swayAngle -= 360.0f;

    FVec3 focus = config.cameraFocus;
    FVec3 position = config.cameraPos;
    float fovY = config.cameraFovY;
    bool showsChest = false;
    Menu::Page* page = Menu::GetPage(0);
    g_feCameraOffset *= 0.99f;
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    if (AppMain::TouchTestRect(FVec2(0.0f, 0.0f), FVec2(width, height), 0, false) == true) {
        FVec2 drag = AppMain::TouchGetDragDelta(true);
        g_feCameraOffset += drag.x * -0.002f;
    }
    if (g_feCameraOffset < -2.0f)
        g_feCameraOffset = -2.0f;
    else if (g_feCameraOffset > 2.0f)
        g_feCameraOffset = 2.0f;
    if (page) {
        if (Menu::GetPage(0) == (Menu::Page*)&menu) {
            position = config.cameraMenuPos;
            focus = config.cameraMenuFocus;
            fovY = config.cameraMenuFovY;
        } else {
            bool chestWaits = false;
            if (chestModel) {
                chestWaits = !confettiStarted;
                g_feCameraOffset *= 0.1f;
            }
            if (chestWaits) {
                position = config.cameraChestPos;
                focus = config.cameraChestFocus;
                fovY = config.cameraChestFovY;
                showsChest = true;
            } else {
                /* ORIGINAL BEHAVIOR: of the settings for the shop only the angle is used. */
                position = FVec3(0.0f, 0.65f, 3.0f);
                focus = FVec3(0.0f, 0.8f, 0.0f);
                fovY = config.cameraShoppitFovY;
            }
        }
        float aspect = AppMain::GetLogicalWidth() / AppMain::GetLogicalHeight();
        fovY += aspect * -9.0f;
        if (!showsChest)
            focus.x += (aspect - 2.0) * 0.75;
    }
    cameraFocus += (focus - cameraFocus) * 0.05f;
    cameraPos += (position - cameraPos) * 0.05f;
    cameraFovY += (fovY - cameraFovY) * 0.05f;

    bool finished = player->anim.finished;
    int clip = player->anim.to.clip;
    bool restart = false;
    int nextClip = 49;
    if (costumeScreenActive) {
        if (clip == 50) {
            nextClip = 51;
            finished = false;
        } else if (clip == ANIM_CLIP_FRONT_END) {
            nextClip = ANIM_CLIP_FRONT_END;
            if (finished)
                nextClip = 46;
        } else {
            nextClip = clip;
        }
        if (purchaseNewCostume && !player->IsCostumeLoadPending()) {
            nextClip = 54 + AppMain::GetPlayerState()->costumeWorn[1];
            purchaseNewCostume = false;
            restart = true;
        } else if (purchaseFailed) {
            purchaseFailed = false;
            nextClip = 53;
            restart = true;
        } else if (clip == 46 && !(VeryRandom::Get() & 0xff)) {
            nextClip = (VeryRandom::Get() & 1) + 47;
        }
        if (finished == true) {
            if (clip == 47 || clip == 48 || clip == 51 || clip == 52 || clip == 53 || clip == 54 || clip == 55 || clip == 56 ||
                clip == 57 || clip == 58 || clip == 59 || clip == 60 || clip == 61 || clip == 62 || clip == 63 || clip == 64 ||
                clip == 66)
                nextClip = 46;
            else if (clip == 49)
                nextClip = 51;
            else if (clip == 65)
                nextClip = 46;
        }
    } else {
        switch (clip) {
            case 38:
                nextClip = 38;
                if (player->anim.finished)
                    nextClip = 46;
                break;
            case 39:
                nextClip = 39;
                if (player->anim.finished)
                    nextClip = 46;
                break;
            case 40:
                nextClip = 40;
                if (player->anim.finished)
                    nextClip = 42;
                break;
            case 41:
                nextClip = 41;
                if (player->anim.finished)
                    nextClip = 49;
                break;
            case 42:
                nextClip = customScreenActive == false ? 41 : 42;
                break;
            case 43:
                nextClip = 43;
                if (player->anim.finished)
                    nextClip = 45;
                break;
            case 44:
                nextClip = 44;
                if (player->anim.finished)
                    nextClip = 49;
                break;
            case 45:
            case 50:
                nextClip = clip;
                if (clip == 45 && !customScreenActive)
                    nextClip = 44;
                break;
            case 49:
                nextClip = 49;
                if (player->anim.finished)
                    nextClip = 50;
                break;
            case 52:
                nextClip = 52;
                if (player->anim.finished)
                    nextClip = 54 + AppMain::GetPlayerState()->costumeWorn[1];
                break;
            case 53:
                nextClip = 53;
                if (player->anim.finished)
                    nextClip = 50;
                break;
            case 67:
                nextClip = 67;
                if (player->anim.finished)
                    nextClip = 49;
                break;
            case 68:
                nextClip = 68;
                if (player->anim.finished)
                    nextClip = 49;
                break;
            case 69:
                nextClip = 69;
                if (player->anim.finished)
                    nextClip = 49;
                break;
        }
        if (purchaseSucceeded) {
            purchaseSucceeded = false;
            nextClip = 52;
            restart = true;
        }
        if (purchaseFailed) {
            purchaseFailed = false;
            nextClip = 53;
            restart = true;
        }
        if (moveToBubbles) {
            moveToBubbles = false;
            nextClip = 40;
            restart = true;
        }
        if (moveToHearts) {
            moveToHearts = false;
            nextClip = 43;
            restart = true;
        }
        if (upgradeMagnet) {
            upgradeMagnet = false;
            nextClip = 69;
            restart = true;
        }
        if (upgradeGlider) {
            upgradeGlider = false;
            nextClip = 67;
            restart = true;
        }
        if (upgradeJetpack) {
            upgradeJetpack = false;
            nextClip = 68;
            restart = true;
        }
    }
    player->SetTargetClip(nextClip, restart);
    player->AdvanceAnimation(deltaTime);

    if (chestModel) {
        if (chestAnims[chest].finished) {
            int chestClip = chestAnims[chest].to.clip;
            switch (chestClip) {
                case ANIM_CLIP_CHEST_0:
                case ANIM_CLIP_CHEST_1:
                    chestState = 1;
                    break;
                case ANIM_CLIP_CHEST_0_OPEN:
                case ANIM_CLIP_CHEST_1_OPEN:
                    chestState = 2;
                    if (chestClip == ANIM_CLIP_CHEST_0_OPEN) {
                        chestAnims[0].from.clip = ANIM_CLIP_CHEST_0_OPENED;
                        chestAnims[0].to.clip = ANIM_CLIP_CHEST_0_OPENED;
                        chestAnims[chest].SetClip(ANIM_CLIP_CHEST_0_OPENED, true);
                    } else if (chestClip == ANIM_CLIP_CHEST_1_OPEN) {
                        chestAnims[1].from.clip = ANIM_CLIP_CHEST_1_OPENED;
                        chestAnims[1].to.clip = ANIM_CLIP_CHEST_1_OPENED;
                        chestAnims[chest].SetClip(ANIM_CLIP_CHEST_1_OPENED, true);
                    }
                    break;
            }
        } else {
            chestState = 0;
            chestAnims[chest].Advance(chestData[chest], deltaTime);
        }
        for (int i = 0; i < 2; i++)
            if (confettiOn[i])
                confettiAnims[i].Advance(confettiData[i], deltaTime);
        if (sprayOn)
            sprayAnim.Advance(sprayData, deltaTime);
        if (fireworksOn)
            fireworksAnim.Advance(fireworksData, deltaTime);
        if (prizeModel) {
            prizeTime += deltaTime;
            prizeAnims[prize].Advance(prizeData[prize], deltaTime);
        }
        if (godraysShown) {
            if (godraysAnim.to.clip == ANIM_CLIP_GODRAYS && godraysAnim.finished)
                godraysAnim.SetClip(ANIM_CLIP_90, true);
            else
                godraysAnim.Advance(godraysData, deltaTime);
        }
        if (fireworksDelay > 0.0f) {
            fireworksDelay -= deltaTime;
            if (fireworksDelay <= 0.0f) {
                fireworksDelay = 0.0f;
                fireworksAnim.SetClip(89, true);
                fireworksOn = true;
            }
        }
        if (confettiDelay > 0.0f) {
            confettiDelay -= deltaTime;
            if (confettiDelay <= 0.0f)
                TriggerGodrays();
        }
    }
}
