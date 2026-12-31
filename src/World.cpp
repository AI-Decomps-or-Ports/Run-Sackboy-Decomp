#include "World.h"

#include <GLES2/gl2.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Engine.h"
#include "Leaderboard.h"
#include "Player.h"
#include "PlayerState.h"
#include "Prefab.h"
#include "PrimitiveBuffer.h"

PrefabQueue* World::g_pPrefabQueue;
PrefabQueueData World::g_prefabQueueData;
bool g_bTutorialWidthsInitialised;
template <class T> static inline void SafeDelete(T*& pointer) {
    if (pointer) {
        delete pointer;
        pointer = 0;
    }
}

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

/** Index of a theme by name, or -1. */
inline int FindTheme(const char* name) {
    for (int i = 0; i < World::g_pPrefabQueue->themeCount; i++)
        if (strcmp(World::g_prefabQueueData.Text(World::g_prefabQueueData.themes[i].name), name) == 0)
            return i;
    return -1;
}

/** Reads a text file with the name of a theme, and then the name of a prefab on each line.
 *  ORIGINAL BEHAVIOR: never closes the file, and forgets the last line if it does not end with a line break. */
bool PrefabSequence::Load(const char* path) {
    names.clear();
    FILE* file = fopen(path, "rb");
    if (!file)
        return false;
    std::string line;
    bool haveTheme = false;
    while (!feof(file)) {
        int c = fgetc(file);
        if (c >= ' ') {
            line += (char)c;
        } else if (line.length()) {
            if (haveTheme)
                names.push_back(line);
            else
                theme = FindTheme(line.c_str());
            line.clear();
            haveTheme = true;
        }
    }
    return names.size() != 0;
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
    for (int i = 0; i < count && !paused; i++) {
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
    for (int i = 0; i < count && !paused; i++) {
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
    if (AppMain::GetPlayerState()->progress & PROGRESS_DOUBLE_BUBBLE) {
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
    if (AppMain::GetPlayerState()->progress & PROGRESS_DOUBLE_BUBBLE)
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
    if (AppMain::GetPlayerState()->progress & PROGRESS_DOUBLE_BUBBLE)
        AppMain::GetParticleSystem()->Add(4, textPosition, textVelocity, 1);
    else
        AppMain::GetParticleSystem()->Add(1, textPosition, textVelocity, 1);
}

/** Smoke in the colour of the jetpack the player has chosen. */
void World::AddJetpackSmoke(const FVec3& position, const FVec3& velocity) {
    Resource::GetDevice();
    if (AppMain::GetPaused())
        return;
    int effect = 14 + AppMain::GetPlayerState()->upgradeLevel[PICKUP_JETPACK];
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

/** Moves the level so that the player is on a prefab again, a little after its start. */
void World::ResetWorldAfterDeath() {
    float x = AppMain::GetGame()->config.resetPrefabOffset;
    float playerX = player->data.position.x;
    int best = GetMostSuitablePrefabByPos(playerX);
    if (AppMain::GetTutorialActive() == true) {
        AppMain::GetGame()->GetTutorialMenu()->ResetTutorialValues();
        tutorialStage = AppMain::GetGame()->GetTutorialMenu()->state;
        unknown2568 = true;
        AppMain::GetGame()->GetTutorialMenu()->SetState((Menu::InGameTutorialState)tutorialStage);
        for (int i = best; i < best + 4; i++) {
            PrefabSlot& slot = slots[i % 4];
            if (slot.x + slot.width > playerX) {
                slot.x = x;
                slot.width = slot.prefab->width;
                slot.prefab->RestorePropsFromBackup();
                x += slot.width;
            }
        }
    } else {
        for (int i = best; i < best + 4; i++) {
            PrefabSlot& slot = slots[i % 4];
            if (slot.x + slot.width > playerX) {
                slot.x = x;
                slot.width = slot.prefab->width;
                x += slot.width;
            }
        }
    }
    AppMain::WhiteOut();
}

/** The slot that a place is in; otherwise the next one after it, or -1. */
int World::GetMostSuitablePrefabByPos(float x) {
    int next = -1;
    float nextX = 999999.0f;
    int inside = -1;
    for (int i = 0; i < 4; i++) {
        if (x - slots[i].x > 0.0f && slots[i].width + slots[i].x - x > 0.0f) {
            inside = i;
        } else if (slots[i].x > x && slots[i].x < nextX) {
            nextX = slots[i].x;
            next = i;
        }
    }
    return inside != -1 ? inside : next;
}

/** Starts a new run without loading everything again; the tutorial if it is on. */
void World::ResetWorldFromOptions() {
    float x = AppMain::GetGame()->config.startPrefabOffsetX;
    bool tutorial = AppMain::GetTutorialActive();
    if (tutorial == true) {
        tutorialStage = 0;
        AppMain::GetGame()->GetTutorialMenu()->state = 0;
        AppMain::GetGame()->GetTutorialMenu()->OnBeginEnter();
        AppMain::GetGame()->GetTutorialMenu()->ResetTutorialValues();
        Prefab* start = new Prefab("Prefabs/Gardens/Jumping/prefab_start_fast.pfb", 0.0f,
                                   g_prefabQueueData.themes[theme].alternative, false, false);
        slots[0].name = "Tutorial start";
        slots[0].prefab = start;
        unknown2568 = true;
        AppMain::GetGame()->GetTutorialMenu()->SetState((Menu::InGameTutorialState)tutorialStage);
        slots[3].x = 0.0f;
        slots[3].width = 0.0f;
        slots[0].x = AppMain::GetGame()->config.startPrefabOffsetX;
        player->data.position.y = 0.0f;
        slots[0].width = slots[0].prefab->width;
        slots[0].prefab->ResetProps();
        slots[0].newTheme = false;
        prefabsLoaded = 0;
        LoadPrefabSlot(1, false);
        sequence.Next();
        LoadPrefabSlot(2, false);
        sequence.Next();
        LoadPrefabSlot(3, false);
        sequence.Next();
    } else {
        Prefab* start = new Prefab("Prefabs/Gardens/Jumping/prefab_start.pfb", 0.0f,
                                   g_prefabQueueData.themes[theme].alternative, false, false);
        slots[0].name = "Default start";
        slots[0].prefab = start;
        float playerX = player->data.position.x;
        prefabsLoaded = 0;
        LoadPrefabSlot(1, true);
        sequence.Next();
        LoadPrefabSlot(2, true);
        sequence.Next();
        LoadPrefabSlot(3, true);
        sequence.Next();
        for (int i = 0; i < 4; i++) {
            if (slots[i].x + slots[i].width > playerX) {
                slots[i].x = x;
                slots[i].width = slots[i].prefab->width;
                x += slots[i].width;
            }
        }
    }
    AppMain::GetGame()->isTutorialRun = tutorial;
    AppMain::GetGame()->canHeadStart = !tutorial;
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
        slots[i].x = AppMain::GetGame()->config.startPrefabOffsetX;
        slots[i].width = 0.0f;
    }
    LoadPrefabSlot(0, false);
    LoadPrefabSlot(1, true);
    LoadPrefabSlot(2, true);
    LoadPrefabSlot(3, true);
    currentSlot = 0;
    player->data.warmUp = player->sackboy.warmUpScalar;
}

/** Changes to another theme: its ground, background and music. After a head start the background is not loaded yet. */
void World::LoadTheme(int newTheme, bool headStart) {
    if (theme == newTheme)
        return;
    if (groundModel) {
        delete groundModel;
        groundModel = 0;
    }
    if (parallax) {
        delete parallax;
        parallax = 0;
    }
    if (!headStart) {
        parallax = nextParallax;
        nextParallax = 0;
    }
    theme = newTheme;
    game->AddStat(58, 1);
    game->AddStat(59, 1);
    game->AddStat(60, 1);
    const char* name = g_prefabQueueData.Text(g_prefabQueueData.themes[theme].name);
    int kind;
    if (strcmp(name, "Avalonia") == 0)
        kind = 1;
    else if (strcmp(name, "Canyons") == 0)
        kind = 2;
    else
        kind = 0;
    game->SetStat(-4, kind);
    game->SetStat(-5, g_prefabQueueData.themes[theme].alternative ? kind + 3 : kind);
    scroll[0] = 0.0f;
    scroll[1] = 0.0f;
    scroll[2] = 0.0f;
    scroll[3] = 0.0f;
    char path[128];
    if (g_prefabQueueData.themes[theme].alternative)
        sprintf(path, "Models/Ground/%sAlt/model", g_prefabQueueData.Text(g_prefabQueueData.themes[theme].name));
    else
        sprintf(path, "Models/Ground/%s/model", g_prefabQueueData.Text(g_prefabQueueData.themes[theme].name));
    groundModel = Resource::LoadModel(path, false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_2);
    if (!parallax)
        parallax = new Parallax(g_prefabQueueData.Text(g_prefabQueueData.themes[theme].name),
                                g_prefabQueueData.themes[theme].alternative);
    if (!AppMain::GetGame()->introScreenActive)
        BeginThemeMusic();
    player->ResetNegativitron(true);
    AudioFX::Play((AudioFX::ID)44, 1.0f, 1.0f, false, true);
}

/** For the Double Bubble upgrade. */
void World::UpgradeAllBubbles() {
    slots[0].prefab->UpgradeAllBubbles();
    slots[1].prefab->UpgradeAllBubbles();
    slots[2].prefab->UpgradeAllBubbles();
    slots[3].prefab->UpgradeAllBubbles();
}

/** The player has found a jetpack: loads the prefabs ahead again, as ones that are for flying. */
void World::InitJetpack() {
    slots[currentSlot].prefab->CreateJetpackProps(true);
    int ahead = 0;
    for (int i = 0; i < 4; i++)
        if (slots[i].x > slots[currentSlot].x)
            ahead++;
    for (int i = 0; i < ahead; i++) {
        if (queueGroup <= 0) {
            queueTheme--;
            if (queueTheme < 0)
                queueTheme = 0;
            queueGroup = g_prefabQueueData.themes[queueTheme].groupCount;
        }
        queueGroup--;
        prefabsLoaded--;
    }
    int slot = (currentSlot + 1) % 4;
    LoadPrefabSlot(slot, true);
    slot = (slot + 1) % 4;
    LoadPrefabSlot(slot, true);
    slot = (slot + 1) % 4;
    LoadPrefabSlot(slot, true);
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

void World::RenderConfetti() {
    glDisable(GL_CULL_FACE);
    int frameCount = confettiModel->meshes->frameCount;
    for (int i = 0; i < 4; i++) {
        int ticks = confettiFrames[i];
        if (ticks >= 0) {
            int frame = ticks >> 2;
            int next = 1 + (ticks >> 2);
            if (frame < frameCount && next < frameCount) {
                AppMain::SetModelMatrix(Matrix44::Translation(confettiPositions[i]), 1.0f / 16.0f);
                confettiModel->RenderModelBlend(PROGRAM_OF_MESH, 0xff, 0, frame, next, (float)(ticks & 3) * 0.25f,
                                                0xffffffff);
            }
        }
    }
    glEnable(GL_CULL_FACE);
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
    if (tutorialTriggerCount >= AppMain::GetGame()->GetTutorialMenu()->tickNum[0]) {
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
void World::SetGameStartCamera(const FVec3& position, const FVec3& focus) {
    gameStartCameraPos = position;
    gameStartCameraFocus = focus;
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

/** Moves the props, and counts the bubbles that the player collects. The sound gets louder with each one in a row. */
void World::UpdateProps(float deltaTime, float a, float b, float c, float d, u32& outBubbles, u32& outScore) {
    Game* currentGame = AppMain::GetGame();
    ticksSinceBubble++;
    player->data.unknownE0f = false;
    for (int i = 0; i < 4; i++) {
        FVec2 velocity(player->data.velocity.x * 0.5f, player->data.velocity.y * 0.5f);
        slots[i].prefab->UpdateProps(deltaTime, velocity, a, b, c, d, outBubbles, outScore);
        if (outBubbles) {
            if (ticksSinceBubble < currentGame->config.bubbleSequenceTicks) {
                if (bubbleSoundGain > 3.0f) {
                    bubbleSoundGain += VeryRandom::GetRange(-0.2f, 0.2f);
                    VeryRandom::Get();
                } else {
                    bubbleSoundGain += 0.1f;
                }
                bubblesInRow += outBubbles;
            } else {
                bubbleSoundGain = 1.0f;
                bubblesInRow = outBubbles;
            }
            AudioFX::Play((AudioFX::ID)29, bubbleSoundGain * 0.5f, 1.0f, false, false);
            AudioFX::Play((AudioFX::ID)(31 + (VeryRandom::Get() & 3)), 1.0f, 0.6f, false, false);
            if ((bubblesInRow & 3) == 3)
                AudioFX::Play((AudioFX::ID)30, VeryRandom::GetRange(0.6f, 1.6f), 1.0f, false, false);
            ticksSinceBubble = 0;
            game->AddBubbles(outBubbles);
            if (bubblesInRow >= (u32)currentGame->config.bubbleSequenceCount ||
                ((AppMain::GetPlayerState()->progress & PROGRESS_DOUBLE_BUBBLE) &&
                 bubblesInRow * 2 >= (u32)currentGame->config.bubbleSequenceCount))
                bubbleSequencePending = true;
        } else if (ticksSinceBubble >= currentGame->config.bubbleSequenceTicks) {
            if (bubbleSequencePending) {
                VeryRandom::Get();
                AudioFX::Play((AudioFX::ID)35, 1.5f, 1.0f, false, false);
                bubbleSequencePending = false;
                StartBubbleSequence(bubblesInRow);
            }
        }
    }
}

void World::StopPropAudio() {
    slots[0].prefab->StopAudio();
    slots[1].prefab->StopAudio();
    slots[2].prefab->StopAudio();
    slots[3].prefab->StopAudio();
}

/** The player has collected enough bubbles in a row: shows how many, and then adds them to those for the shield. */
void World::StartBubbleSequence(int bubbles) {
    bubbleSequence.blend = 0.0f;
    bubbleSequence.growing = true;
    bubbleSequence.time = 0.0f;
    bubbleSequence.shrinkTime = 0.0f;
    bubbleSequence.added = false;
    bubbleSequence.iconGrowing = false;
    bubbleSequence.bubbles = bubbles << (int)((AppMain::GetPlayerState()->progress & PROGRESS_DOUBLE_BUBBLE) != 0);
    bubbleSequence.side = VeryRandom::GetRange(-1.0f, 1.0f) > 0.0f ? 1.0f : -1.0f;
    bubbleSequence.active = true;
    bubbleSequence.halfTime = AppMain::GetGame()->config.bubbleSequenceTimeSecs * 0.5f;
    game->SetStat(-10, bubbleSequence.bubbles);
}

/** Shows the bubbles of the last sequence, adds them to those for the shield, and shows when that is ready. */
void World::UpdateBubbleSequence(float deltaTime) {
    if (bubbleSequence.active && AppMain::GetGameRunning() == true) {
        bubbleSequence.time += deltaTime;
        if (bubbleSequence.growing && bubbleSequence.blend < bubbleSequence.halfTime) {
            bubbleSequence.blend += deltaTime * 2.0f;
        } else {
            bubbleSequence.shrinkTime += deltaTime;
            bubbleSequence.blend -= deltaTime * 2.0f;
            bubbleSequence.growing = false;
        }
        if (!bubbleSequence.added && bubbleSequence.shrinkTime > 0.5f && player->data.shieldTime == 0.0f) {
            bubbleSequence.added = true;
            game->AddShieldBubbles(bubbleSequence.bubbles);
        }
        if (!bubbleSequence.growing) {
            if (bubbleSequence.blend < 0.5f) {
                if (!bubbleSequence.iconGrowing && game->shieldBubbles < game->shieldBubblesNeeded && player->data.shieldTime == 0.0f) {
                    bubbleSequence.iconActive = true;
                    bubbleSequence.iconGrowing = true;
                    bubbleSequence.iconBlend = 0.0f;
                }
            }
            if (bubbleSequence.blend < 0.0f) {
                if (player->data.shieldTime == 0.0f)
                    bubbleSequence.active = false;
            }
        }
    } else {
        bubbleSequence.blend = 0.0f;
    }
    if (bubbleSequence.iconActive) {
        if (bubbleSequence.iconGrowing) {
            bubbleSequence.iconBlend += deltaTime * 2.0f;
            if (bubbleSequence.iconBlend > 1.0f) {
                bubbleSequence.iconBlend = 1.0f;
                bubbleSequence.iconGrowing = false;
            }
        } else {
            bubbleSequence.iconBlend -= deltaTime * 2.0f;
            if (bubbleSequence.iconBlend < 0.0f) {
                bubbleSequence.iconBlend = 0.0f;
                bubbleSequence.iconActive = false;
            }
        }
    }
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
    negativitronTutorial.step = 0;
    negativitronTutorial.time = 0.0f;
    negativitronTutorial.blend = 0.0f;
}

/** Gives the bubbles of a sequence that is still being shown. */
void World::CleanUpBubbleSequence() {
    if (bubbleSequence.active) {
        if (!bubbleSequence.added && player->data.shieldTime == 0.0f)
            game->AddShieldBubbles(bubbleSequence.bubbles);
        bubbleSequence.active = false;
    }
}

void World::CheckParallaxTextures() {
    if (parallax)
        parallax->CheckInitTextures();
}

World::~World() {
    for (int i = 0; i < 4; i++)
        SafeDelete(slots[i].prefab);
    SafeDelete(groundModel);
    SafeDelete(bounceBeamModel);
    SafeDelete(pickupStarModel);
    SafeDelete(missileNoseModel);
    SafeDelete(gardensBoardModel);
    SafeDelete(facebookBoardModel);
    SafeDelete(buffer25fc);
    SafeDelete(confettiModel);
    SafeDelete(unknownModel25e4);
    SafeDelete(player);
    SafeDelete(parallax);
    SafeDelete(nextParallax);
    SafeDelete(buffer25f8);
    SafeDelete(buffer2604);
    SafeDelete(buffer2608);
    SafeDelete(buffer2600);
}

/** Moves the camera: over the start position, behind Sackboy, or closer to him for a moment when he picks something up. */
void World::UpdateCamera(float deltaTime) {
    if (unknown2574 >= 1.0f) {
        static float sway;
        sway += deltaTime * 20.0f;
        float x = game->config.cameraPos.x + sinf(sway * (3.14159f / 180.0f)) * 0.4f;
        float y = game->config.cameraPos.y + cosf(sway * (3.14159f / 180.0f) * 1.6f) * 0.2f;
        game->camera.position = FVec3(x, y, game->config.cameraPos.z);
        game->camera.focus = game->config.cameraFocus;
        game->camera.fovY = game->config.cameraFovY;
        AppMain::SetShadowSize(10.0f, 8.0f);
        AppMain::SetLightDirection(FVec3(0.25f, 1.0f, 0.5f), game->config.cameraFocus);
    } else {
        FVec3 focus;
        FVec3 position;
        if (AppMain::GetGame()->introScreenActive || AppMain::GetGame()->gameStart) {
            static float sway;
            sway += deltaTime * 20.0f;
            float x = sinf(sway * (3.14159f / 180.0f));
            float y = cosf(sway * (3.14159f / 180.0f) * 1.6f);
            focus = FVec3(-4.0f, 2.0f, 0.0f);
            position = focus + FVec3(x * 0.4f, y * 0.2f, 6.0f);
            game->camera.fovY = game->config.cameraFovY;
        } else {
            float blend = player->data.unknownE08 ? 1.0f : themeBlend;
            float speed = player->data.velocity.x;
            float distanceMax = game->config.cameraDistRunMax;
            float distanceFly = game->config.cameraDistFly;
            float increment = game->config.cameraDistFrameIncrement;
            if (!AppMain::GetGame()->introScreenActive && !AppMain::GetTutorialActive() && !AppMain::GetCreditsActive())
                cameraDistanceTarget += increment;
            if (cameraDistanceTarget > distanceMax)
                cameraDistanceTarget = distanceMax;
            float distance = cameraDistanceTarget;
            if (player->data.pickupTime[PICKUP_JETPACK] > 0.0f)
                distance = distanceFly;
            if (player->data.spawnTime > 0.0f)
                distance = Lerp(cameraDistance, distance, 0.02f);
            else
                distance = Lerp(cameraDistance, distance, 0.05f);
            float lead = blend * speed * 20.0f + 0.0f;
            cameraDistance = distance;

            float climb = cameraHeightTarget - cameraHeight;
            float rate = Abs(climb / 1.5f);
            if (rate > 1.0f)
                rate = 1.0f;
            rate = rate * rate;
            if (rate < 0.0f)
                rate = 0.0f;
            cameraHeight += climb * rate * 0.2f;

            if (lead > 1.4f)
                lead = 1.4f;
            if (lead < -1.4f)
                lead = -1.4f;
            lead = AppMain::GetGame()->introScreenActive ? 2.0f : lead;
            cameraLead += (lead - cameraLead) * 0.02f;
            focus = FVec3(cameraLead + 1.25f, cameraHeight * 0.25f + cameraHeightTarget * 0.75f, 0.0f);
            position = FVec3(cameraLead * -0.5f + 1.25f, focus.y, distance - 5.0f + 5.0f);

            if (pickupPauseTime > 0.0f) {
                pickupPauseBlend += game->config.cameraPickupPauseSpeed;
                if (pickupPauseBlend > 1.0f)
                    pickupPauseBlend = 1.0f;
            } else {
                pickupPauseBlend -= game->config.cameraPickupPauseSpeed;
                if (pickupPauseBlend < 0.0f)
                    pickupPauseBlend = 0.0f;
            }
            position = Lerp(position, FVec3(cameraLead * 0.45f, cameraHeightTarget, game->config.cameraPickupPauseDist),
                            pickupPauseBlend);
            focus = Lerp(focus, FVec3(cameraLead * 0.25f, cameraHeightTarget, 0.0f), pickupPauseBlend);
        }
        if (AppMain::GetGame()->gameStart) {
            gameStartBlend += deltaTime;
            if (gameStartBlend > 1.0f)
                gameStartBlend = 1.0f;
        } else {
            gameStartBlend -= deltaTime;
            if (gameStartBlend < 0.0f)
                gameStartBlend = 0.0f;
        }
        position = position + (gameStartCameraPos - position) * gameStartBlend;
        focus = focus + (gameStartCameraFocus - focus) * gameStartBlend;
        game->camera.position = position;
        game->camera.focus = focus;
        AppMain::SetShadowSize(15.0f, 10.0f);
        AppMain::SetLightDirection(FVec3(0.25f, 1.0f, 0.5f), focus);
    }
}

/** Fills one of the four slots with the next prefab: one of a fixed sequence, one for the jetpack, one of the tutorial
 *  or a random one from the current group of the theme. */
void World::LoadPrefabSlot(int slot, bool async) {
    int previous = slot - 1;
    if (slot < 1)
        previous = 3;
    PrefabSlot& into = slots[slot];
    const PrefabTheme* current = &g_prefabQueueData.themes[queueTheme];
    const PrefabGroup* group = &g_prefabQueueData.groups[g_prefabQueueData.indices[current->firstGroup + queueGroup]];
    u32 prefabCount = group->prefabCount;
    float jetpackTime = player->data.pickupTime[PICKUP_JETPACK];
    bool jetpack = false;
    bool newTheme = false;
    if (queueGroup >= current->groupCount - 1 && !AppMain::GetCreditsActive() && queueTheme < g_pPrefabQueue->themeCount - 1)
        newTheme = true;
    into.groupIndex = queueGroup;
    into.prefabIndex = VeryRandom::Get() % prefabCount;
    into.x = slots[previous].x + slots[previous].width;
    if (jetpackTime > 0.0f) {
        jetpack = true;
        if (player->data.pickupTime[PICKUP_JETPACK] * 60.0f * player->jetpack.maxIncreasingSpeed < into.x)
            jetpack = false;
    }
    player->UnloadPrefab(into.prefab);
    SafeDelete(into.prefab);

    char path[128];
    if (sequence.names.size() != 0) {
        sprintf(path, "Prefabs/%s/%s.pfb", g_prefabQueueData.Text(g_prefabQueueData.themes[sequence.theme].name),
                sequence.names[sequence.current].c_str());
        sequence.current++;
        sequence.current %= (int)sequence.names.size();
        into.prefab = new Prefab(path, into.x, false, false, false);
        into.name = sequence.names[sequence.current].c_str();
        into.prefabIndex = -1;
        into.newTheme = false;
    } else if (jetpack == true) {
        into.name = "jetpack";
        int number = VeryRandom::Get() % 5 + 1;
        sprintf(path, "Prefabs/%s/Jumping/jetpack%d.pfb",
                g_prefabQueueData.Text(g_prefabQueueData.themes[queueTheme].name), number);
        into.prefab =
            new Prefab(path, into.x, g_prefabQueueData.themes[queueTheme].alternative, async, false);
        into.prefab->width = 25.4f;
        into.prefab->diffuse = g_prefabQueueData.themes[queueTheme].diffuse;
        into.prefab->ambient = g_prefabQueueData.themes[queueTheme].ambient;
    } else if (tutorialActive && tutorialPrefabs) {
        into.groupIndex = -1;
        into.prefabIndex = tutorialStage;
        into.name = "Tutorial";
        int stage = tutorialStage;
        if (stage > 3)
            stage = 3;
        char tutorialPath[128];
        sprintf(tutorialPath, "Prefabs/Gardens/Jumping/prefab_tutorial_%d.pfb", stage);
        into.prefab =
            new Prefab(tutorialPath, into.x, g_prefabQueueData.themes[queueTheme].alternative, async, true);
        into.prefab->width = g_tutorialPrefabWidth[stage];
        into.prefab->diffuse = g_prefabQueueData.themes[queueTheme].diffuse;
        into.prefab->ambient = g_prefabQueueData.themes[queueTheme].ambient;
        switch (tutorialStage) {
        case 0:
            tutorialStage = 1;
            break;
        case 2:
            tutorialPrefabCount++;
            if (tutorialPrefabCount >= AppMain::GetGame()->GetTutorialMenu()->tickNum[4]) {
                tutorialPrefabCount = 0;
                tutorialStage++;
            }
            break;
        case 3:
            tutorialPrefabs = false;
            queueGroup = -1;
            break;
        }
    } else {
        into.newTheme = newTheme;
        const int* prefabs = &g_prefabQueueData.indices[group->firstPrefab];
        into.name = g_prefabQueueData.Text(g_prefabQueueData.prefabs[prefabs[into.prefabIndex]].name);
        sprintf(path, "Prefabs/%s.pfb", into.name);
        into.prefab =
            new Prefab(path, into.x, g_prefabQueueData.themes[queueTheme].alternative, async, false);
        into.prefab->width = g_prefabQueueData.prefabs[prefabs[into.prefabIndex]].width;
        into.prefab->diffuse = g_prefabQueueData.themes[queueTheme].diffuse;
        into.prefab->ambient = g_prefabQueueData.themes[queueTheme].ambient;
    }

    into.width = into.prefab->width;
    into.prefab->ResetProps();
    into.theme = queueTheme;
    into.unknownTheme10 = queueTheme;
    if (sequence.names.size() == 0 && !(tutorialActive && tutorialPrefabs) && !jetpack) {
        prefabsLoaded++;
        queueGroup++;
        if (queueGroup >= current->groupCount) {
            queueTheme++;
            if (queueTheme < g_pPrefabQueue->themeCount) {
                queueGroup = 0;
                if (newTheme == true)
                    into.theme = queueTheme;
                if (!nextParallax)
                    nextParallax = new Parallax(g_prefabQueueData.Text(g_prefabQueueData.themes[queueTheme].name),
                                                g_prefabQueueData.themes[queueTheme].alternative);
            } else if (AppMain::GetCreditsActive() == true) {
                queueTheme = 0;
                queueGroup = 0;
            } else {
                queueTheme--;
                queueGroup--;
            }
        }
    }
}
