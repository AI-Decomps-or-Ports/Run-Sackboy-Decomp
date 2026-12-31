#include "World.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Engine.h"
#include "Leaderboard.h"
#include "Player.h"
#include "PlayerState.h"
#include "Prefab.h"

PrefabQueue* World::g_pPrefabQueue;
PrefabQueueData World::g_prefabQueueData;
bool g_bTutorialWidthsInitialised;
float g_tutorialPrefabWidth[16];
bool World::g_bHardMode;

/** Reads how long each tutorial prefab is, once. */
EMIT inline void InitTutorialPrefabWidths() {
    if (g_bTutorialWidthsInitialised)
        return;
    g_bTutorialWidthsInitialised = true;
    for (int i = 0; i < 16; i++) {
        PrefabHeader header;
        char path[0x100];
        sprintf(path, "Prefabs/Gardens/Jumping/prefab_tutorial_%d.pfb", i);
        Pak::File* file = Resource::OpenFile(path);
        if (!file)
            break;
        file->Read(&header, sizeof(header));
        g_tutorialPrefabWidth[i] = header.width;
        file->Close();
        delete file;
    }
}

/** Loads the list of themes, groups and prefabs that the run is built from. */
void World::LoadThemes(const char* path) {
    g_pPrefabQueue = (PrefabQueue*)Resource::LoadFile(path, "pfq");
    u32 offset = sizeof(PrefabQueue);
    g_prefabQueueData.themes = (PrefabTheme*)((char*)g_pPrefabQueue + offset);
    offset += g_pPrefabQueue->themeCount * sizeof(PrefabTheme);
    g_prefabQueueData.groups = (PrefabGroup*)((char*)g_pPrefabQueue + offset);
    offset += g_pPrefabQueue->groupCount * sizeof(PrefabGroup);
    g_prefabQueueData.prefabs = (PrefabInfo*)((char*)g_pPrefabQueue + offset);
    offset += g_pPrefabQueue->prefabCount * sizeof(PrefabInfo);
    g_prefabQueueData.text = (char*)g_pPrefabQueue + offset + g_pPrefabQueue->indexSize;
    g_prefabQueueData.indices = (int*)((char*)g_pPrefabQueue + offset);
}

bool World::LoadCredits(const char* path, Credits& credits) {
    u32* file = (u32*)Resource::LoadFile(path, "credits");
    if (!file)
        return false;
    credits.file = file;
    credits.lines = (CreditsLine*)(file + 2);
    credits.afterLines = (char*)file + 8 + *file * sizeof(CreditsLine);
    for (u32 i = 0; i < *credits.file; i++) {
        CreditsLine* line = &credits.lines[i];
        if (line->flags & 1)
            line->text = FindString(line->hash);
    }
    return true;
}

void World::SetCreditsScoreboard(Prop* scoreboard) { creditsScoreboard = scoreboard; }

/** Rain or snow in the current theme, at a random place above the camera. Half as much on slow devices. */
void World::AddRain(int count) {
    if (!count)
        return;
    if (Resource::GetDevice() < 10) {
        count >>= 1;
        if (count < 1)
            count = 1;
    }
    bool paused = AppMain::GetPaused();
    float height = cameraHeightTarget + 6.0f;
    for (int i = 0; !paused && i < count; i++) {
        float randomX = VeryRandom::GetRange(-10.0f, 20.0f);
        float randomY = VeryRandom::GetRange(1.0f, 4.0f);
        float randomZ = VeryRandom::GetRange(-2.0f, 2.0f);
        FVec3 position(randomX, height + randomY, randomZ);
        AppMain::GetParticleSystem()->Add(6, position, FVec3(0.0f, 0.0f, 0.0f), 1);
    }
}

void World::AddSpark(int count, const FVec3& position) {
    if (AppMain::GetPaused())
        return;
    if (Resource::GetDevice() < 10) {
        count >>= 1;
        if (count < 1)
            count = 1;
    }
    AppMain::GetParticleSystem()->Add(21, position, FVec3(0.0f, 0.0f, 0.0f), count);
}

void World::AddIntroSnow(int count) {
    if (!count)
        return;
    if (Resource::GetDevice() < 10) {
        count >>= 1;
        if (count < 1)
            count = 1;
    }
    bool paused = AppMain::GetPaused();
    for (int i = 0; !paused && i < count; i++) {
        FVec3 position(VeryRandom::GetRange(-10.0f, 5.0f), 6.0f, VeryRandom::GetRange(-2.0f, 2.0f));
        AppMain::GetParticleSystem()->Add(28, position, FVec3(0.0f, 0.0f, 0.0f), 1);
    }
}

/** A bubble pops. With Double Bubble a "x2" (probably) flies up as well. */
void World::AddBubbleSmoke(int count, const FVec3& position, const FVec3& velocity) {
    if (Resource::GetDevice() < 10) {
        count >>= 1;
        if (count < 1)
            count = 1;
    }
    AppMain::GetParticleSystem()->Add(8, position, FVec3(0.0f, 0.0f, 0.0f), 3);
    AppMain::GetParticleSystem()->Add(9, position, velocity, count);
    if (AppMain::GetPlayerState()->boostPurchases & PURCHASE_DOUBLE_BUBBLE) {
        FVec3 textVelocity(player->data.velocity.x, 3.0f, 0.0f);
        FVec3 textPosition = position;
        textPosition.z += 0.5f;
        AppMain::GetParticleSystem()->Add(2, textPosition, textVelocity, 1);
    }
}

void World::AddBubbleSmokeMedium(int count, const FVec3& position, const FVec3& velocity) {
    if (Resource::GetDevice() < 10) {
        count >>= 1;
        if (count < 1)
            count = 1;
    }
    AppMain::GetParticleSystem()->Add(8, position, FVec3(0.0f, 0.0f, 0.0f), 3);
    AppMain::GetParticleSystem()->Add(10, position, velocity, count);
    FVec3 textVelocity(player->data.velocity.x, 3.0f, 0.0f);
    FVec3 textPosition = position;
    textPosition.z += 0.5f;
    if (AppMain::GetPlayerState()->boostPurchases & PURCHASE_DOUBLE_BUBBLE)
        AppMain::GetParticleSystem()->Add(3, textPosition, textVelocity, 1);
    else
        AppMain::GetParticleSystem()->Add(0, textPosition, textVelocity, 1);
}

void World::AddBubbleSmokeLarge(int count, const FVec3& position, const FVec3& velocity) {
    if (Resource::GetDevice() < 10) {
        count >>= 1;
        if (count < 1)
            count = 1;
    }
    AppMain::GetParticleSystem()->Add(8, position, FVec3(0.0f, 0.0f, 0.0f), 3);
    AppMain::GetParticleSystem()->Add(11, position, velocity, count);
    FVec3 textVelocity(player->data.velocity.x, 3.0f, 0.0f);
    FVec3 textPosition = position;
    textPosition.z += 0.5f;
    if (AppMain::GetPlayerState()->boostPurchases & PURCHASE_DOUBLE_BUBBLE)
        AppMain::GetParticleSystem()->Add(4, textPosition, textVelocity, 1);
    else
        AppMain::GetParticleSystem()->Add(1, textPosition, textVelocity, 1);
}

/** Smoke in the colour of the jetpack the player has chosen. */
void World::AddJetpackSmoke(const FVec3& position, const FVec3& velocity) {
    Resource::GetDevice();
    if (AppMain::GetPaused())
        return;
    int effect = 14 + AppMain::GetPlayerState()->jetpackStyle;
    FVec3 playerVelocity(player->data.velocity.x * 60.0f, 0.0f, 0.0f);
    AppMain::GetParticleSystem()->Add(effect, position, velocity * 2.0f + playerVelocity, 1);
    AppMain::GetParticleSystem()->Add(20, position, velocity * 1.5f + playerVelocity, 1);
}

void World::AddExplode(int count, const FVec3& position, const FVec3& velocity) {
    if (Resource::GetDevice() < 10) {
        count >>= 1;
        if (count < 1)
            count = 1;
    }
    AppMain::GetParticleSystem()->Add(22, position, velocity, count);
    AppMain::GetParticleSystem()->Add(23, position, velocity, count);
}

void World::AddVehicleExplode(int count, const FVec3& position, const FVec3& velocity) {
    AppMain::GetParticleSystem()->Add(24, position, velocity, count);
}

/** Every theme has music with its own name; the file starts with a small letter. */
void World::BeginThemeMusic() {
    char name[32];
    const char* source = g_prefabQueueData.Text(g_prefabQueueData.themes[theme].name);
    memcpy(name, source, strlen(source) + 1);
    name[0] |= 0x20;
    AudioBeginMusic(name, true);
}

/** Goes on with the run after a Save-Me Heart. */
void World::UseContinue(bool unused) {
    player->UseContinue(unused);
    slots[0].prefab->ResetPickups();
    slots[1].prefab->ResetPickups();
    slots[2].prefab->ResetPickups();
    slots[3].prefab->ResetPickups();
    BeginThemeMusic();
    cameraDistance = 1.0f;
}

/** ORIGINAL BEHAVIOR: also marks the tutorial prefabs as (not) still to be loaded. */
void World::SetTutorialActive(bool active) {
    tutorialActive = active;
    tutorialPrefabs = active;
}

/** After the player has used "start with a jetpack" boosts: begins that many themes further. */
void World::InitHeadStart(int themes) {
    LoadTheme(theme + themes, true);
    game->AddStat(58, themes);
    queueGroup = 0;
    queueTheme = theme;
    for (int i = 0; i < 4; i++) {
        slots[i].x = AppMain::GetGame()->startPrefabOffsetX;
        slots[i].width = 0.0f;
    }
    LoadPrefabSlot(0, false);
    LoadPrefabSlot(1, true);
    LoadPrefabSlot(2, true);
    LoadPrefabSlot(3, true);
    currentSlot = 0;
    player->data.warmUp = player->sackboy.warmUpScalar;
}

/** For the Double Bubble upgrade. */
void World::UpgradeAllBubbles() {
    slots[0].prefab->UpgradeAllBubbles();
    slots[1].prefab->UpgradeAllBubbles();
    slots[2].prefab->UpgradeAllBubbles();
    slots[3].prefab->UpgradeAllBubbles();
}

/** Shoots confetti at a place, unless four are already in the air. */
bool World::AddConfetti(FVec3 position) {
    for (u32 i = 0; i < 4; i++) {
        if (confettiFrames[i] == -1) {
            confettiFrames[i] = 0;
            confettiPositions[i] = position;
            AudioFX::Play((AudioFX::ID)(84 + VeryRandom::Get() % 3), 1.0f, 1.0f, false, false);
            return true;
        }
    }
    return false;
}

/** The confetti model has four animation steps per frame. */
void World::UpdateConfetti(float distance) {
    int lastFrame = confettiModel->meshes->frameCount * 4;
    for (int i = 0; i < 4; i++) {
        if (confettiFrames[i] >= 0) {
            confettiPositions[i].x += distance;
            confettiFrames[i]++;
            if (confettiFrames[i] >= lastFrame)
                confettiFrames[i] = -1;
        }
    }
}

/** Whether one of the loaded prefabs has a prop of a type. */
bool World::PropExistsInQueue(int type, bool visibleOnly) {
    for (int i = 0; i < 4; i++) {
        Prefab* prefab = slots[i].prefab;
        if (prefab && prefab->FindProp(type, visibleOnly) >= 0)
            return true;
    }
    return false;
}

void World::SetElectricDisabled(bool disabled) {
    if (currentSlot >= 0)
        slots[currentSlot].prefab->electricDisabled = disabled;
}

bool World::IsElectricDisabled() { return currentSlot >= 0 && slots[currentSlot].prefab->electricDisabled; }

void World::DisableDangers() {
    if (currentSlot >= 0)
        slots[currentSlot].prefab->HideDangers();
}

/** The player has done what the tutorial asked. After enough times the next stage starts. */
void World::TutorialTrigger() {
    tutorialTriggerCount++;
    if (tutorialTriggerCount >= AppMain::GetGame()->GetTutorialMenu()->triggersNeeded) {
        for (int i = 0; i < 4; i++)
            if (slots[i].prefab)
                slots[i].prefab->HideTutorialTriggers();
        tutorialTriggerCount = 0;
        tutorialStage++;
    }
}

bool World::GetTutorialDashAllowed() { return tutorialDashAllowed; }
void World::SetTutorialDashAllowed(bool allowed) { tutorialDashAllowed = allowed; }
void World::ResetTutorialTrigger() { tutorialTriggerCount = 0; }

void World::ResetTutorial() {
    if (AppMain::GetGame()->GetTutorialMenu()->state == 2)
        tutorialPrefabCount = AppMain::GetGame()->GetTutorialMenu()->unknown250;
    else
        tutorialPrefabCount = tutorialTriggerCount;
}

/** Where the camera is before the run starts; it then moves to the player. */
void World::SetGameStartCamera(const FVec3& focus, const FVec3& position) {
    gameStartCameraFocus = focus;
    gameStartCameraPos = position;
}

void World::UpdateCameraPickupPause(float deltaTime) {
    UpdateCamera(deltaTime);
    pickupPauseTime = Max(0.0f, pickupPauseTime - deltaTime);
}

/** Height of the ground at x between two heights, and its slope; -10000 if there is none. */
float World::CollideVertical(float x, float top, float bottom, int& outSurface, float& outSlope) {
    for (int i = 0; i < 4; i++) {
        float local = x - slots[i].x;
        if (local >= 0.0f && local < slots[i].prefab->width) {
            int surface = -1;
            float height = slots[i].prefab->GetCollisionPosV(slots[i].x, x, top, bottom, surface, outSlope);
            outSurface = surface;
            return height;
        }
    }
    outSlope = 0.0f;
    outSurface = -1;
    return -10000.0f;
}

/** Where a wall is between two places at a height; -10000 if there is none. */
float World::CollideHorizontal(float fromX, float toX, float y, int& outSurface) {
    float hit = -10000.0f;
    int hitSurface = -1;
    for (int i = 0; i < 4; i++) {
        if (fromX - slots[i].x >= 0.0f && toX - slots[i].x < slots[i].prefab->width) {
            int surface = -1;
            hit = slots[i].prefab->GetCollisionPosH(slots[i].x, fromX, toX, y, surface);
            hitSurface = surface;
            break;
        }
    }
    outSurface = hitSurface;
    return hit;
}

float World::CollideProps(const FVec2& from, const FVec2& to, Prop*& outProp, BoxIntersection* outIntersection, bool unknown,
                          u32 flags) {
    outProp = 0;
    for (int i = 0; i < 4; i++) {
        float local = from.x - slots[i].x;
        if (local >= 0.0f && local < slots[i].prefab->width)
            return slots[i].prefab->GetCollisionPos(from, to, outProp, outIntersection, unknown, flags);
    }
    return -10000.0f;
}

void World::StopPropAudio() {
    slots[0].prefab->StopAudio();
    slots[1].prefab->StopAudio();
    slots[2].prefab->StopAudio();
    slots[3].prefab->StopAudio();
}

/** The player has collected enough bubbles in a row: shows how many, and then adds them to those for the shield. */
void World::StartBubbleSequence(int bubbles) {
    bubbleSequenceBlend = 0.0f;
    bubbleSequenceGrowing = true;
    bubbleSequenceTime = 0.0f;
    bubbleSequenceShrinkTime = 0.0f;
    bubbleSequenceAdded = false;
    shieldFullGrowing = false;
    shieldBubbles = bubbles << (int)((AppMain::GetPlayerState()->boostPurchases & PURCHASE_DOUBLE_BUBBLE) != 0);
    bubbleSequenceSide = VeryRandom::GetRange(-1.0f, 1.0f) > 0.0f ? 1.0f : -1.0f;
    bubbleSequenceActive = true;
    bubbleSequenceHalfTime = AppMain::GetGame()->bubbleSequenceTimeSecs * 0.5f;
    game->SetStat(-10, shieldBubbles);
}

void World::SetLeaderboardNeedsUpdating() { leaderboards->updateLeaderboards(); }

void World::FacebookLogout() {
    leaderboards->removeFacebook();
    facebookPermissions = false;
}

bool World::FacebookHasConnection() { return Resource::FacebookHasConnection(); }
bool World::FacebookHasPermissions() { return facebookPermissions; }
int World::GetCurrentLeaderboardPosition() { return leaderboardPosition; }

void World::ResetNegitivitronTutorial() {
    negativitronTutorial[0] = 0.0f;
    negativitronTutorial[1] = 0.0f;
    negativitronTutorialState = 0;
}

/** Gives the bubbles of a sequence that is still being shown. */
void World::CleanUpBubbleSequence() {
    if (bubbleSequenceActive) {
        if (!bubbleSequenceAdded && player->data.shieldTime == 0.0f)
            game->AddShieldBubbles(shieldBubbles);
        bubbleSequenceActive = false;
    }
}

void World::CheckParallaxTextures() {
    if (parallax)
        parallax->CheckInitTextures();
}
