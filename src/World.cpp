#include "World.h"

#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "AppMain.h"
#include "Engine.h"
#include "Game.h"
#include "Hud.h"
#include "Leaderboard.h"
#include "Player.h"
#include "PlayerState.h"
#include "Prefab.h"
#include "Poppit.h"
#include "PrimitiveBuffer.h"
#include "Tether.h"

void PrintNumber(int number, char* text);
namespace AppMain {
void FormatKNumberString(int number, char* out);
bool TouchTestRect(const FVec2& position, const FVec2& size, FVec2* outPosition, bool allowHeld);
void EndRun();
void ShowNag(int nag);
FVec2 GetLogicalScreenSize();
FVec2 TouchGetDragDelta(bool allowRear);
}

float g_clipFactorX = 1.25f;
float g_clipFactorY = 0.8f;
/** The part of the level that is on the screen. */
FVec2 g_clipMin;
FVec2 g_clipMax;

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
    credits.text = (char*)file + 8 + *file * sizeof(CreditsLine);
    for (u32 i = 0; i < *credits.file; i++) {
        CreditsLine* line = &credits.lines[i];
        if (line->flags & 1)
            line->text = (int)FindString(line->text);
    }
    return true;
}

void World::SetCreditsScoreboard(Prop* scoreboard) { creditsScoreboard = scoreboard; }

/** Loads the level and everything in it that does not belong to a prefab. */
World::World(Game* owner) {
    PlayerState* state = AppMain::GetPlayerState();
    creditsLoaded = false;
    VeryRandom::Initialise();
    InitTutorialPrefabWidths();
    if (owner->creditsActive) {
        LoadThemes("Config/PrefabQueueCredits");
        creditsLoaded = LoadCredits("Config/credits", credits);
        creditsLineCount = *credits.file;
    } else if (state->progress & PROGRESS_REACHED_THEMES) {
        LoadThemes("Config/PrefabQueue");
        g_bHardMode = true;
    } else {
        LoadThemes("Config/PrefabQueueEasy");
    }
    memset(&missionConfettiActive, 0, (char*)&credits - (char*)&missionConfettiActive);
    game = owner;
    owner->world = this;
    owner->SetCurrentMultiplier();
    light48 = FVec4(0.55f, 0.55f, 0.65f, 0.0f);
    light38 = FVec4(1.2f, 1.1f, 1.0f, 0.0f);
    dimLight48 = light48 * 0.6f;
    dimLight38 = light38 * 0.6f;
    theme = 0;
    unknown16c = 0.0f;
    nudge = 0.0f;
    themeBlend = 0.0f;
    scroll[0] = 0.0f;
    scroll[1] = 0.0f;
    scroll[2] = 0.0f;
    scroll[3] = 0.0f;
    unknown255c = true;

    char path[256];
    if (g_prefabQueueData.themes[0].alternative)
        sprintf(path, "Models/Ground/%sAlt/model", g_prefabQueueData.Text(g_prefabQueueData.themes[0].name));
    else
        sprintf(path, "Models/Ground/%s/model", g_prefabQueueData.Text(g_prefabQueueData.themes[0].name));
    groundModel = Resource::LoadModel(path, false, true, AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
    bounceBeamModel = Resource::LoadModel("Models/Misc/BounceBeam/model", false, true, AppMain::GetEnableOffscreenRender(),
                                          AsyncFile::PRIORITY_0);
    missileNoseModel = Resource::LoadModel("Models/Misc/Missile_Nose/model", false, true, AppMain::GetEnableOffscreenRender(),
                                           AsyncFile::PRIORITY_0);
    pickupStarModel = Resource::LoadModel("Models/Misc/PickupStar/model", false, true, AppMain::GetEnableOffscreenRender(),
                                          AsyncFile::PRIORITY_0);
    pickupStarModel->SetTextureWrap(false);
    gardensBoardModel = Resource::LoadModel("Models/Board_Gardens/gameplay/costume0/body/model", false, true,
                                            AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
    markerPosition.x = -20.0f;
    markerMetres = 250;
    unknown184 = 0;
    facebookBoardModel = Resource::LoadModel("Models/Board_Facebook/gameplay/costume0/body/model", false, true,
                                             AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
    LoadAnimClip(boardData, "Models/Board_Facebook/gameplay/costume0/body/model", AsyncFile::PRIORITY_0);
    unknown18c = 0.0f;
    boardY = 0.0f;
    boardRise = 0.0f;
    boardScore = 250;
    boardAvatar = 0;
    boardTimer = 5.0f;
    topScore = 0;
    lastScore = 0;
    boardMinDistance = 35;
    boardState = 0;
    boardAnim.from.clip = 99;
    boardAnim.to.clip = 99;
    boardBone = boardData.FindBone(StringCrc32("trSkel_body_board"));
    boardReady = false;
    boardTopTried = false;
    boardShowsTop = false;
    boardWait = 0.0f;
    boardLeaveSoundPlayed = false;
    boardPosition = 0;
    unknown968 = 0;
    tutorialActive = true;
    tutorialPrefabs = true;
    tutorialStage = 0;
    tutorialTriggerCount = 0;
    tutorialPrefabCount = 0;
    unknown2568 = true;
    tutorialDashAllowed = false;
    unknown90d = false;
    if (state->progress & PROGRESS_TUTORIAL_DONE) {
        tutorialActive = false;
        tutorialPrefabs = false;
    }
    confettiModel = Resource::LoadModel("Models/confetti/gameplay/costume0/body/model", false, true,
                                        AppMain::GetEnableOffscreenRender(), AsyncFile::PRIORITY_0);
    for (u32 i = 0; i < (u32)confettiModel->meshCount; i++)
        confettiModel->meshes[i].blendMode = 1;
    unknownModel25e4 = 0;
    player = new Player(this);
    parallax = new Parallax(g_prefabQueueData.Text(g_prefabQueueData.themes[theme].name),
                            g_prefabQueueData.themes[theme].alternative);
    nextParallax = 0;

    // Two kinds of bubbles that are needed all the time.
    sprintf(path, "Models/Props/prop%u/model", 0);
    PropManager::g_propManager.Add(path, true);
    sprintf(path, "Models/Props/prop%u/model", 9);
    PropManager::g_propManager.Add(path, true);

    queueTheme = theme;
    queueGroup = 0;
    slots[0].theme = theme;
    slots[0].unknownTheme10 = theme;
    if (sequence.names.size() != 0) {
        sprintf(path, "Prefabs/%s/%s.pfb", g_prefabQueueData.Text(g_prefabQueueData.themes[theme].name),
                sequence.names[sequence.current].c_str());
        slots[0].prefab = new Prefab(path, 0.0f, false, false, false);
        slots[0].name = sequence.names[sequence.current].c_str();
        sequence.Next();
    } else if (owner->creditsActive) {
        Prefab* start = new Prefab("Prefabs/Credits/Jumping/credits_01.pfb", 0.0f, g_prefabQueueData.themes[theme].alternative,
                                   false, false);
        slots[0].name = "Credits start";
        slots[0].prefab = start;
        queueGroup = 1;
    } else {
        if (tutorialActive) {
            Prefab* start = new Prefab("Prefabs/Gardens/Jumping/prefab_start_fast.pfb", 0.0f,
                                       g_prefabQueueData.themes[theme].alternative, false, false);
            slots[0].name = "Tutorial start";
            slots[0].prefab = start;
        } else {
            Prefab* start = new Prefab("Prefabs/Gardens/Jumping/prefab_start.pfb", 0.0f,
                                       g_prefabQueueData.themes[theme].alternative, false, false);
            slots[0].name = "Default start";
            slots[0].prefab = start;
        }
    }
    slots[0].x = AppMain::GetGame()->config.startPrefabOffsetX;
    player->data.position.y = 0.0f;
    slots[0].width = slots[0].prefab->width;
    slots[0].prefab->ResetProps();
    slots[0].newTheme = false;
    prefabsLoaded = 0;
    // The tutorial and the credits begin at once, so everything has to be there.
    if (owner->creditsActive || (tutorialActive & !AppMain::GetCreditsActive()))
        LoadPrefabSlot(1, false);
    else
        LoadPrefabSlot(1, true);
    sequence.Next();
    if (owner->creditsActive || (tutorialActive & !AppMain::GetCreditsActive()))
        LoadPrefabSlot(2, false);
    else
        LoadPrefabSlot(2, true);
    sequence.Next();
    if (owner->creditsActive || (tutorialActive & !AppMain::GetCreditsActive()))
        LoadPrefabSlot(3, false);
    else
        LoadPrefabSlot(3, true);
    sequence.Next();

    unknown257c[0] = 3.0f;
    unknown257c[1] = 10.0f;
    unknown257c[2] = 17.0f;
    currentSlot = -1;
    float distance = game->config.cameraDistRunStart;
    if (owner->creditsActive)
        distance = (game->config.cameraDistRunStart + game->config.cameraDistRunMax) * 0.5f;
    cameraDistance = distance;
    cameraDistanceTarget = distance;
    pickupPauseTime = 0.0f;

    markerBuffer = new PrimitiveBuffer(0x400, 3);
    boardBuffer = new PrimitiveBuffer(0x400, 3);
    boardBuffer->SetCoordinateSpace(2.0f, 2.0f, true, false);
    creditsBuffer = new PrimitiveBuffer(0x8000, 3);
    creditsBuffer->SetCoordinateSpace(2.0f, 2.0f, true, false);
    buffer2604 = new PrimitiveBuffer(0x8000, 3);
    buffer2604->SetCoordinateSpace(2.25f, 2.0f, true, false);
    buffer2608 = new PrimitiveBuffer(0x8000, 3);
    buffer2608->SetCoordinateSpace(2.25f, 2.0f, true, false);
    creditsBuffer->SetCoordinateSpaceUV(1.0f, -1.0f, 0.0f, 1.0f);
    buffer2604->SetCoordinateSpaceUV(1.0f, -1.0f, 0.0f, 1.0f);
    buffer2608->SetCoordinateSpaceUV(1.0f, -1.0f, 0.0f, 1.0f);
    boardBuffer->SetCoordinateSpaceUV(1.0f, -1.0f, 0.0f, 1.0f);
    facebookPermissions = false;
    unknown95c = 0;
    unknown960 = 1.0f;
    unknown2574 = 0.0f;
    cameraLead = 0.0f;
    gameStartBlend = 0.0f;
    resultsTime = 0;
    creditsScroll = 0.0f;
    creditsTime = 0.0f;
    creditsEndTime = 100000.0f;
    creditsEnding = false;
    unknown8fc = 0.0f;
    nextScoreSize = 64.0f;
    resultsPictureSize = 57.6f;

    leaderboards = LeaderboardManager::GetLeaderboardManager();
    leaderboardEntries = leaderboards->getLeaderboardNumEntries(0);
    // ORIGINAL BEHAVIOR: one behind the last entry, as in Update.
    boardScore = leaderboards->getLeaderboardScore(0, leaderboardEntries > 0 ? leaderboardEntries : 0);
    boardCandidateScore = leaderboards->getLeaderboardScore(0, leaderboardPosition);
    if (!topScore || !lastScore) {
        topScore = leaderboards->getLeaderboardScore(0, 0);
        lastScore = leaderboards->getLeaderboardScore(0, leaderboardPosition);
    }
    unknown914 = false;
    leaderboardPosition = leaderboardEntries - 1;
    resultsNewBest = true;
    resultsScrollBack = true;
    resultsScorePhase = 0;
    unknown94c = 0;
    unknown950 = false;
    memset(confettiFrames, -1, sizeof(confettiFrames));
    startTextSoundId = 0;
    startTextSound = 0;
    boardSound = 0;
    if (game->creditsActive)
        player->UseContinue(true);
    player->data.unknownE10 = false;
    resultsBestScore = state->bestStats[STAT_SCORE].i;
}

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
    if (bubbleSequence.active && !bubbleSequence.added && player->data.shieldTime == 0.0f)
        game->AddShieldBubbles(bubbleSequence.bubbles);
    bubbleSequence.active = false;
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
    SafeDelete(boardBuffer);
    SafeDelete(confettiModel);
    SafeDelete(unknownModel25e4);
    SafeDelete(player);
    SafeDelete(parallax);
    SafeDelete(nextParallax);
    SafeDelete(markerBuffer);
    SafeDelete(buffer2604);
    SafeDelete(buffer2608);
    SafeDelete(creditsBuffer);
}

/** Puts somebody on the board. ORIGINAL BEHAVIOR: the picture is that of the one who was on it before. */
inline void World::ChooseBoard(int index) {
    snprintf(boardName, 64, "%s", leaderboards->getLeaderboardName(0, index));
    if (leaderboards->getLeaderboardEntryType(0, boardPosition) == 1)
        boardAvatar = leaderboards->getLeaderboardAvatar(0, boardPosition);
    else if (leaderboards->getLeaderboardEntryType(0, boardPosition) == 0)
        boardAvatar = 0;
    boardPosition = index;
    boardMinDistance = 35;
    boardScore = boardCandidateScore;
    boardReady = true;
}

/** Everything moves towards Sackboy, who stays where he is. Returns how far. */
float World::Update(float deltaTime) {
    // The number of metres that stands in the level.
    markerRise = (player->data.position.y + 2.0f - markerPosition.y) * 0.05f;
    markerPosition.y += markerRise;
    PlayerState* state = AppMain::GetPlayerState();
    markerPosition.x = ((float)markerMetres - state->RunStatFloat(STAT_DISTANCE)) * 0.5f;
    if (markerPosition.x < -30.0f || (markerPosition.x > 20.0f && markerPosition.x < 50.0f && boardState))
        markerMetres += 250;

    float distance = (player->data.bounced ? 1.0f : themeBlend) * player->data.velocity.x;
    float playerX = player->data.position.x;
    int current = GetMostSuitablePrefabByPos(playerX);
    if (!player->IsStopped()) {
        if (themeBlend < 1.0f)
            themeBlend += 0.0075f;
        if (themeBlend > 1.0f)
            themeBlend = 1.0f;
        currentSlot = current;
        pickupLastPosX -= distance;
        for (int i = 0, slot = current; i < 4; i++) {
            float x = slots[slot].x - distance;
            float width = slots[slot].width;
            slots[slot].x = x;
            if (slot == current && playerX - x > width * 0.5f && sequence.names.size() == 0) {
                if (slots[slot].theme > 0 && slots[slot].theme != theme) {
                    state->themesReached++;
                    if (state->themesReached >= 2) {
                        state->progress |= PROGRESS_REACHED_THEMES;
                        state->dirty = true;
                    }
                }
                LoadTheme(slots[slot].theme, false);
            }
            slot = (slot + 1) % 4;
        }
        for (int i = current; i < current + 4; i++) {
            int slot = i % 4;
            if (slots[slot].x + slots[slot].width < -8.0f)
                LoadPrefabSlot(slot, true);
        }
        unknown16c -= distance;
        scroll[0] += distance;
        if (scroll[0] > 444.4444f)
            scroll[0] -= 444.4444f;
        scroll[1] += distance;
        if (scroll[1] > 166.66666f)
            scroll[1] -= 166.66666f;
        scroll[2] += distance;
        if (scroll[2] > 33.333332f)
            scroll[2] -= 33.333332f;
        scroll[3] += distance;
        if (scroll[3] > 22.222221f)
            scroll[3] -= 22.222221f;
        if (unknown16c < -10.8f)
            unknown16c += 10.8f;
        if (unknown16c > 10.8f)
            unknown16c -= 10.8f;
    }

    // Moves the player on after he has come back, a little in every frame.
    if (nudge > 0.0f) {
        nudge -= 0.5f;
        if (nudge < 0.0f)
            nudge = 0.0f;
    }
    if (nudge < 0.0f) {
        nudge += 0.5f;
        if (nudge > 0.0f)
            nudge = 0.0f;
    }
    if (nudge == 0.0f)
        unknown188 = false;

    player->Update(deltaTime);

    float move = nudge;
    if (!player->IsStopped()) {
        if (move > 0.5f)
            move = 0.5f;
        if (move < -0.5f)
            move = -0.5f;
        if (!game->introScreenActive && !(tutorialActive & !AppMain::GetCreditsActive())) {
            game->AddDistance(distance + move);
            game->AddTime(deltaTime);
        }
        unknown16c -= move;
        scroll[0] += move;
        scroll[1] += move;
        scroll[2] += move;
        scroll[3] += move;
        for (int i = 0, slot = current; i < 4; i++) {
            slots[slot].x -= move;
            slots[slot].prefab->x = slots[slot].x;
            slot = (slot + 1) % 4;
        }
    }
    if (unknown255c)
        unknown255c = false;

    if (leaderboardEntries != leaderboards->getLeaderboardNumEntries(0)) {
        leaderboardEntries = leaderboards->getLeaderboardNumEntries(0);
        leaderboardPosition = leaderboardEntries - 1;
        // ORIGINAL BEHAVIOR: one behind the last entry, probably meant to be leaderboardPosition.
        if (leaderboardPosition >= 0)
            boardScore = leaderboards->getLeaderboardScore(0, leaderboardEntries);
        else
            boardScore = leaderboards->getLeaderboardScore(0, 0);
        boardCandidateScore = leaderboards->getLeaderboardScore(0, leaderboardPosition);
        if (!topScore || !lastScore) {
            topScore = leaderboards->getLeaderboardScore(0, 0);
            lastScore = leaderboards->getLeaderboardScore(0, leaderboardPosition);
        }
    }

    UpdateConfetti(player->IsStopped() ? 0.0f : -distance);
    UpdateCamera(deltaTime);
    UpdateBubbleSequence(deltaTime);
    Prefab::UpdatePropRipple();
    if (AppMain::GetPlayerState()->season == 1) {
        if (AppMain::GetGame()->introScreenActive && !(lrand48() & 7))
            AddIntroSnow(1);
    } else {
        AddRain(g_prefabQueueData.themes[theme].rain);
    }

    if (!AppMain::GetCreditsActive()) {
        if ((leaderboardPosition > 0 || boardState) && !AppMain::GetTutorialActive() &&
            AppMain::GetGame()->HasShownMissionDisplay() == true) {
            // The board that swings in from above when somebody on the leaderboard is about to be beaten.
            u32 score = game->score;
            boardWait += deltaTime;
            u32 metres = (boardScore - score) / game->GetCurrentMultiplier();
            if (metres < (u32)boardMinDistance && boardState == 0 && boardReady && player->data.deathTicks <= 0) {
                if ((markerPosition.x < 21.0f && markerPosition.x > -10.0f) || player->data.pickupTime[PICKUP_JETPACK] > 0.0f) {
                    // Something is in the way.
                    boardTimer = 3.0f;
                    boardReady = false;
                    boardTopTried = false;
                } else {
                    boardState = 1;
                    boardAnim.SetClip(99, true);
                    boardAnim.SetClip(99, true);
                    boardTimer = 10.0f;
                    boardReady = false;
                    boardTopTried = false;
                    boardY = game->camera.currentPosition.y + 10.0f;
                    boardRise = 0.0f;
                    boardLeaveSoundPlayed = false;
                }
            } else if (boardState == 0) {
                boardTimer -= deltaTime;
                if (!boardReady && boardTimer < 0.0f) {
                    // Somebody a little ahead.
                    if (leaderboardPosition >= 110)
                        leaderboardPosition = 108;
                    for (int i = leaderboardPosition; i > 0; i--) {
                        boardCandidateScore = leaderboards->getLeaderboardScore(0, i);
                        if (boardCandidateScore >= score) {
                            u32 ahead = (boardCandidateScore - score) / game->GetCurrentMultiplier();
                            u32 random = VeryRandom::Get();
                            if (ahead > (u32)boardMinDistance && (random % 5 < 3 || boardWait > 10.0f)) {
                                boardWait = 0.0f;
                                ChooseBoard(i);
                                boardShowsTop = false;
                                break;
                            }
                        }
                        if (i <= leaderboardPosition - 10)
                            break;
                    }
                } else if (!boardTopTried) {
                    if ((leaderboardPosition > unknown2334 - 2 &&
                         leaderboardPosition < leaderboards->getMyLeaderboardPositon(0) + 2) || leaderboardPosition <= 2) {
                        // The best one, or else another one.
                        int index = 0;
                        u32 candidate = leaderboards->getLeaderboardScore(0, 0);
                        boardCandidateScore = candidate;
                        int multiplier = game->GetCurrentMultiplier();
                        if (score >= boardCandidateScore || (candidate - score) / multiplier >= (u32)boardMinDistance * 3) {
                            candidate = leaderboards->getLeaderboardScore(0, unknown2334);
                            boardCandidateScore = candidate;
                            multiplier = game->GetCurrentMultiplier();
                            if (score >= boardCandidateScore || (candidate - score) / multiplier >= (u32)boardMinDistance * 3) {
                                boardTopTried = true;
                                goto done;
                            }
                            index = unknown2334;
                            boardWait = 0.0f;
                        }
                        boardTopTried = true;
                        ChooseBoard(index);
                        boardShowsTop = true;
                    }
                }
            } else if (boardState != 3) {
                boardY = game->camera.currentPosition.y - 3.1f;
                if ((u32)boardScore < score)
                    boardState = 3;
            }
            done:
            if (boardState == 3) {
                boardY = game->camera.currentPosition.y - 3.1f + boardRise;
                if (!boardLeaveSoundPlayed) {
                    if (boardAnim.to.ticks >> boardAnim.subFrameShift > 50 || boardAnim.to.clip != 99) {
                        boardLeaveSoundPlayed = true;
                        if (boardShowsTop)
                            boardSound = AudioFX::Play((AudioFX::ID)115, 1.0f, 1.0f, false, true);
                        else
                            boardSound = AudioFX::Play((AudioFX::ID)116, 1.0f, 1.0f, false, true);
                    }
                }
                if (boardLeaveSoundPlayed) {
                    boardRise += deltaTime * 8.0f;
                    if (boardY > 20.0f)
                        boardState = 0;
                }
            }
        }
    }

    int slot = currentSlot;
    static int lastSlot = -1;
    if (!(AppMain::GetGame()->introScreenActive || slot == 0 || slot == lastSlot))
        lastSlot = slot;
    return distance + move;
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
            float blend = player->data.bounced ? 1.0f : themeBlend;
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

/** Draws the props that can be seen through, on top of the rest of the level. */
void World::RenderAlpha(float deltaTime) {
    glDepthMask(GL_FALSE);
    glEnable(GL_DEPTH_TEST);
    if (game->creditsActive && creditsLoaded)
        RenderCredits(deltaTime);
    if (unknown2574 < 1.0f) {
        if (slots[0].x < g_clipMax.x)
            slots[0].prefab->RenderBlend(g_clipMin, g_clipMax);
        if (slots[1].x < g_clipMax.x)
            slots[1].prefab->RenderBlend(g_clipMin, g_clipMax);
        if (slots[2].x < g_clipMax.x)
            slots[2].prefab->RenderBlend(g_clipMin, g_clipMax);
        if (slots[3].x < g_clipMax.x)
            slots[3].prefab->RenderBlend(g_clipMin, g_clipMax);
    } else {
        AppMain::SetModelMatrix(Matrix44::Translation(FVec3(1.0f, 0.0f, -1.0f)), 1.0f);
        unknownModel25e4->RenderBlended(PROGRAM_OF_MESH);
        RenderResults(deltaTime);
    }
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

inline void LimitSize(float& size, float& height) {
    if (size > 1.0f) {
        size = 1.0f;
        height = 1.0f;
    }
}

/** What the player gets for collecting many bubbles in a row, first over Sackboy, then flying to the shield. */
void World::RenderBubbleSequence() {
    BubbleSequence& sequence = bubbleSequence;
    if (sequence.active && AppMain::GetGameRunning() == true) {
        float height;
        float size = sequence.blend;
        if (sequence.growing) {
            height = size;
            LimitSize(size, height);
        } else {
            if (size < 0.0f) {
                sequence.blend = 0.0f;
                size = 0.0f;
                height = 1.0f;
            } else {
                height = 1.0f;
                LimitSize(size, height);
            }
        }
        float x = player->data.position.x;
        float y = player->data.position.y;
        float moveX = AppMain::GetLogicalWidth() / 400.0f;
        float moveY = AppMain::GetLogicalHeight() / 100.0f;
        if (!sequence.growing && game->shieldBubbles < game->shieldBubblesNeeded && player->data.shieldTime == 0.0f &&
            !player->data.unknownE0a && player->data.deathTicks <= 0) {
            x -= moveX * sequence.shrinkTime;
            y -= moveY * sequence.shrinkTime;
        }
        AppMain::Project(FVec3(x, y + 1.0f + height * 1.3f, 0.0f), sequence.position);
        PrimitiveBuffer* buffer = AppMain::GetPrimitiveBuffer();
        buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
        Hud::AddScaledSprite((Hud::Image)354, buffer, sequence.position.x, sequence.position.y, size * 1.3f,
                             size * 1.3f, true, 0xeeffffff);
        // The number, with its shadow.
        sequence.position.x -= 5.0f;
        int alpha = (int)(size * 127.0f);
        if (alpha > 127)
            alpha = 127;
        if (alpha < 0)
            alpha = 0;
        buffer->PrintRotate(AppMain::GetTrueTypeFont((AppMain::FontStyle)1), sequence.position, 140, size,
                            sequence.side * (45.0f - sequence.time * 50.0f), alpha << 24,
                            TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE, "%d", sequence.bubbles);
        sequence.position.x += 5.0f;
        alpha = (int)(size * 255.0f);
        if (alpha > 255)
            alpha = 255;
        if (alpha < 0)
            alpha = 0;
        buffer->PrintRotate(AppMain::GetTrueTypeFont((AppMain::FontStyle)1), sequence.position, 140, size,
                            sequence.side * (45.0f - sequence.time * 50.0f), alpha << 24 | 0xb7e200,
                            TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE, "%d", sequence.bubbles);
    }
    if (sequence.iconActive && !player->data.unknownE0a && player->data.deathTicks <= 0 && !game->paused) {
        PrimitiveBuffer* buffer = AppMain::GetPrimitiveBuffer();
        buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
        float y = AppMain::GetLogicalHeight() - 60.0f;
        float grow = sequence.bubbles / 100.0f;
        if (grow > 0.6f)
            grow = 0.6f;
        float scale = grow + 1.0f;
        Hud::AddScaledSprite((Hud::Image)156, buffer, 60.0f, y, scale, scale, true, (int)(sequence.iconBlend * 255.0f) << 24 | 0xb7e200);
    }
}

/** Draws everything that throws a shadow. */
void World::RenderShadowBuffer() {
    float focusX = AppMain::GetGame()->camera.currentFocus.x;
    float focusY = AppMain::GetGame()->camera.currentFocus.y;
    float distance = AppMain::GetGame()->camera.currentPosition.z;
    float aspect = (float)Resource::GetScreenWidth() / (float)Resource::GetScreenHeight();
    float halfWidth = distance * g_clipFactorX * (aspect / 1.775f);
    float halfHeight = distance * g_clipFactorY;
    g_clipMin = FVec2(focusX - halfWidth - 1.0f, focusY - halfHeight);
    g_clipMax = FVec2(focusX + halfWidth + 5.0f, focusY + halfHeight);
    if (AppMain::GetGame()->gameStart)
        g_clipMin.x -= 20.0f;
    Matrix44 matrix;
    if (unknown2574 < 1.0f) {
        if (slots[0].x < g_clipMax.x)
            slots[0].prefab->Render(g_clipMin, g_clipMax);
        if (slots[1].x < g_clipMax.x)
            slots[1].prefab->Render(g_clipMin, g_clipMax);
        if (slots[2].x < g_clipMax.x)
            slots[2].prefab->Render(g_clipMin, g_clipMax);
        if (slots[3].x < g_clipMax.x)
            slots[3].prefab->Render(g_clipMin, g_clipMax);
    } else {
        matrix = Matrix44::Translation(FVec3(1.0f, 0.0f, -1.0f));
        AppMain::SetModelMatrix(matrix, 1.0f);
        unknownModel25e4->RenderSolid(PROGRAM_OF_MESH);
    }
    if (!(unknown2574 >= 1.0f)) {
        matrix = Matrix44::Translation(FVec3(3.0f, boardY, 1.85f));
        AppMain::SetModelMatrix(matrix, 0.01935f);
        if (!game->paused && boardState && !player->data.unknownE0a)
            boardAnim.Render(facebookBoardModel, boardData, 255, 0xffffffff);
    }
    RenderConfetti();
    if (!player->data.unknownE0a || unknown2574 >= 1.0f)
        player->RenderShadow();
}

/** Two stars turn behind Sackboy while the camera looks at the pickup that he has collected. */
void World::RenderPickupEffect(float deltaTime) {
    static float angle;
    if (!AppMain::GetGame()->paused)
        angle += deltaTime * 2.0f;
    ParamTable* table = AppMain::GetParamTable();
    glDepthMask(GL_FALSE);
    glDisable(GL_DEPTH_TEST);
    FVec3 ambient(1.0f, 1.0f, 1.0f);
    FVec3 light(0.0f, 0.0f, 0.0f);
    table->Set(ParamTable::kLightCol, &light);
    table->Set(ParamTable::kAmbientCol, &ambient);
    FVec3 position(player->data.position.x, player->data.position.y + player->sackboy.halfHeight, 0.0f);
    {
        Matrix44 rotation = Matrix44::RotationZ(angle);
        AppMain::SetModelMatrix(rotation * Matrix44::Translation(position), pickupPauseBlend * 0.05f * 3.0f);
        pickupStarModel->RenderAll(PROGRAM_OF_MESH);
    }
    {
        Matrix44 rotation = Matrix44::RotationZ(angle * -2.0f);
        AppMain::SetModelMatrix(rotation * Matrix44::Translation(position), pickupPauseBlend * 0.05f * 2.0f);
        pickupStarModel->RenderAll(PROGRAM_OF_MESH);
    }
    AppMain::SetDefaultLights();
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

inline void World::StopStartTextSound() {
    if (startTextSound && startTextSound->playId == startTextSoundId)
        startTextSound->Stop();
    startTextSound = 0;
}

/** Draws the level: first everything solid, then the background, and at last what can be seen through. */
void World::Render(float deltaTime) {
    float focusX = AppMain::GetGame()->camera.currentFocus.x;
    float focusY = AppMain::GetGame()->camera.currentFocus.y;
    float distance = AppMain::GetGame()->camera.currentPosition.z;
    float aspect = (float)Resource::GetScreenWidth() / (float)Resource::GetScreenHeight();
    float halfWidth = distance * g_clipFactorX * (aspect / 1.775f);
    float halfHeight = distance * g_clipFactorY;
    g_clipMin = FVec2(focusX - halfWidth - 1.0f, focusY - halfHeight);
    g_clipMax = FVec2(focusX + halfWidth + 5.0f, focusY + halfHeight);
    if (AppMain::GetGame()->gameStart)
        g_clipMin.x -= 20.0f;
    AppMain::SetModelMatrix(Matrix44::Identity(), 1.0f);

    /* The string between Sackboy and the menu: it ends where the line from the camera through the menu's left edge
       meets the plane that he runs in. */
    FVec2 menuCentre, menuSize;
    AppMain::GetPoppit()->GetPlace(menuCentre, menuSize);
    FVec3 menuPoint(menuCentre.x - menuSize.x * 0.5f + 1.0f, menuCentre.y, 0.99f);
    AppMain::Unproject(menuPoint, menuPoint);
    FVec3 eye = AppMain::GetEyePos();
    const FVec3& origin = AppMain::GetEyePos();
    float along = -eye.z / (menuPoint.z - origin.z);
    FVec3 tetherEnd = eye + (menuPoint - origin) * along;
    player->UpdateTether(1.0f / 60.0f);
    AppMain::GetTether()->SetEndPos(tetherEnd);

    if (game->gameStart) {
        /* It gets darker while Sackboy flies in, and lighter again. */
        AnimState state = game->world->player->anim.to;
        float frames = state.ticks * 0.0058f;
        float part = state.clip == 5 ? frames : 0.0f;
        if (part > 1.0f)
            part = 1.0f;
        float dark = 1.0f - Abs(0.5f - part) * 2.0f;
        float light = 1.0f - dark * dark;
        if (light < 0.4f)
            light = 0.4f;
        AppMain::SetAmbientColour(FVec3(light * 0.6f, light * 0.6f, light * 0.6f));
        AppMain::SetDiffuseColour(FVec3(light * 1.2f, light * 1.2f, light * 1.2f));
    }
    if (player->data.unknownE0a) {
        bubbleSequence.active = false;
        if (game->postRaceScreenActive) {
            /* A flash hides the change from the level to the board with the results. */
            unknown2574 += deltaTime * 3.0f;
            if (unknown2574 > 2.0f)
                unknown2574 = 2.0f;
            float away = Abs(1.0f - unknown2574);
            float width = AppMain::GetLogicalWidth();
            float height = AppMain::GetLogicalHeight();
            AppMain::GetPrimitiveBuffer()->SetBlendMode(PrimitiveBuffer::BLEND_ADD);
            u32 white = (u32)((1.0f - away) * 255.0f);
            u32 colour = white | white << 8 | white << 16 | 0xff000000;
            AppMain::GetPrimitiveBuffer()->AddQuad(FVec2(0.0f, 0.0f), FVec2(width, 0.0f), FVec2(width, height),
                                                   FVec2(0.0f, height), colour, colour, colour, colour);
        }
    }

    Matrix44 matrix;
    char path[0x100];
    if (unknown2574 < 1.0f) {
        if (slots[0].x < g_clipMax.x)
            slots[0].prefab->Render(g_clipMin, g_clipMax);
        if (slots[1].x < g_clipMax.x)
            slots[1].prefab->Render(g_clipMin, g_clipMax);
        if (slots[2].x < g_clipMax.x)
            slots[2].prefab->Render(g_clipMin, g_clipMax);
        if (slots[3].x < g_clipMax.x)
            slots[3].prefab->Render(g_clipMin, g_clipMax);
    } else {
        if (!unknownModel25e4) {
            sprintf(path, "Models/Misc/ScoreBoard_%s/model",
                    g_prefabQueueData.Text(g_prefabQueueData.themes[slots[currentSlot].unknownTheme10].name));
            unknownModel25e4 = Resource::LoadModel(path, false, true, AppMain::GetEnableOffscreenRender(),
                                                   AsyncFile::PRIORITY_0);
        }
        matrix = Matrix44::Translation(FVec3(1.0f, 0.0f, -1.0f));
        AppMain::SetModelMatrix(matrix, 1.0f);
        unknownModel25e4->RenderSolid(PROGRAM_OF_MESH);
    }
    float x = unknown16c - 15.0f;
    if (AppMain::GetGame()->gameStart)
        x -= 86.4f;
    for (; x < g_clipMax.x; x += 10.8f) {
        matrix = Matrix44::Translation(FVec3(x, 0.0f, 0.0f));
        AppMain::SetModelMatrix(matrix, 1.0f);
        groundModel->RenderSolid(PROGRAM_OF_MESH);
    }
    AppMain::SetDefaultLights();
    player->RenderNegativitron();

    if (!(unknown2574 >= 1.0f)) {
        /* The figure of the theme next to the text at the start; it is louder the nearer it is. */
        if (markerPosition.x < 20.0f && markerPosition.x > -10.0f) {
            if (player->data.unknownE0a || game->paused) {
                StopStartTextSound();
            } else {
                if (startTextSound && (startTextSound->playId != startTextSoundId || !startTextSound->IsPlaying()))
                    startTextSound = 0;
                if (!startTextSound) {
                    const char* name = g_prefabQueueData.Text(g_prefabQueueData.themes[theme].name);
                    if (strcmp(name, "Avalonia") == 0)
                        startTextSound = AudioFX::Play((AudioFX::ID)(VeryRandom::Get() % 4 + 101),
                                                        1.0f, 1.0f, false, true);
                    else if (strcmp(name, "Canyons") == 0)
                        startTextSound = AudioFX::Play((AudioFX::ID)(VeryRandom::Get() % 5 + 105),
                                                        1.0f, 1.0f, false, true);
                    else
                        startTextSound = AudioFX::Play((AudioFX::ID)(VeryRandom::Get() % 5 + 110),
                                                        1.0f, 1.0f, false, true);
                    if (startTextSound)
                        startTextSoundId = startTextSound->playId;
                }
                if (startTextSound) {
                    float gain;
                    if (markerPosition.x > 0.0f)
                        gain = (20.0f - markerPosition.x) / 20.0f;
                    else
                        gain = (-10.0f - markerPosition.x) / -10.0f;
                    startTextSound->SetGain(gain);
                }
            }
            matrix = Matrix44::Translation(FVec3(markerPosition.x, markerPosition.y, 2.0f));
            AppMain::SetModelMatrix(matrix, 0.01935f);
            static int ticks;
            int frameCount = gardensBoardModel->meshes->frameCount;
            if (!game->paused)
                ticks = (ticks + 1) % (frameCount * 4);
            gardensBoardModel->RenderModelBlend(PROGRAM_OF_MESH, 1, 0, ticks >> 2, (1 + (ticks >> 2)) % frameCount,
                                                (float)(ticks & 3) * 0.25f, 0xffffffff);
        } else {
            StopStartTextSound();
            if (unknown184 != theme) {
                SafeDelete(gardensBoardModel);
                sprintf(path, "Models/Board_%s/gameplay/costume0/body/model",
                        g_prefabQueueData.Text(g_prefabQueueData.themes[theme].name));
                gardensBoardModel = Resource::LoadModel(path, false, true, AppMain::GetEnableOffscreenRender(),
                                                        AsyncFile::PRIORITY_0);
                unknown184 = theme;
            }
        }
        matrix = Matrix44::Translation(FVec3(3.0f, boardY, 1.85f));
        AppMain::SetModelMatrix(matrix, 0.01935f);
        if (!player->data.unknownE0a) {
            if (!game->paused && boardAnim.to.clip == 99 && boardAnim.finished) {
                if (boardState != 3)
                    boardState = 2;
                boardAnim.SetClip(100, false);
            }
            if (boardState) {
                if (!game->paused)
                    boardAnim.Advance(boardData, deltaTime);
                boardAnim.Render(facebookBoardModel, boardData, 255, 0xffffffff);
                Matrix44 current = boardAnim.GetCurrentMatrix(boardData, boardBone);
                boardMatrix.Row(0) = current.Row(0);
                boardMatrix.Row(1) = current.Row(1);
                boardMatrix.Row(2) = current.Row(2);
                boardMatrix.Row(3) = current.Row(3);
                FVec3 position = boardMatrix.GetRow3(3) * 0.05f * boardTextHeight;
                boardMatrix.m[3][0] = position.x;
                boardMatrix.m[3][1] = position.y;
                boardMatrix.m[3][2] = position.z;
            }
        }
    }
    parallax->Render(AppMain::GetView(), AppMain::GetEyePos(), scroll[0], scroll[1], scroll[2], scroll[3]);
    RenderAlpha(deltaTime);
    RenderBubbleSequence();
    RenderConfetti();
}

inline float Clamp01(float value) {
    value = value > 1.0f ? 1.0f : value;
    return value < 0.0f ? 0.0f : value;
}

/** Grows from 0 to 1 while part goes from 0 to 2, and on the way a little further if amount is more than 1. */
inline float Overshoot(float part, float amount) {
    return part * 0.5f + (1.0f - (part - 1.0f) * (part - 1.0f)) * 0.5f * (2.0f / 3.0f) * amount;
}

/** Moves a text that is too long to one side and back. */
inline void ScrollBackAndForth(float& scroll, bool& back, float limit, float step) {
    if (back) {
        scroll -= step;
        if (scroll < 0.0f) {
            scroll = 0.0f;
            back = false;
        }
    } else {
        scroll += step;
        if (scroll > limit) {
            scroll = limit;
            back = true;
        }
    }
}

/** The board after the run: the list of the scores to beat, which a finger can move, and the score of this run. */
void World::RenderResults(float deltaTime) {
    float width = AppMain::GetLogicalWidth();
    PlayerState* state = AppMain::GetPlayerState();
    int bubbles = state->runStats[STAT_BUBBLES_COLLECTED];
    int multiplier = game->GetCurrentMultiplier();
    int score = state->runStats[STAT_SCORE];
    if (score > resultsBestScore) {
        /* Somebody who played at least six times and did much better than before is asked to connect to Facebook. */
        if (score > resultsBestScore + 2500 && state->stats[70] >= 6 && Resource::IsInternetAvailable() == true &&
            !Resource::FacebookHasConnection() && !facebookPermissions)
            AppMain::ShowNag(19);
        resultsBestScore = score;
        resultsNewBest = true;
    }
    FreeTypeFont* font = AppMain::GetTrueTypeFont((AppMain::FontStyle)11);
    FreeTypeFont* nameFont = AppMain::GetTrueTypeFont((AppMain::FontStyle)21);
    buffer2604->Print(font, FVec2(-260.0f, -450.0f), AppMain::GetTrueTypeFontSize((AppMain::FontStyle)12),
                      Overshoot(Clamp01((resultsTime - 0.25f) * 2.0f) * 2.0f, 1.5f), 0xffffffff, TEXT_ALIGN_MIDDLE,
                      GetLoc(16, Resource::GetLocale()));
    float lineScale = Overshoot(Clamp01((resultsTime - 0.5f) * 2.0f) * 2.0f, 1.0f);
    Hud::AddScaledSprite((Hud::Image)23, buffer2604, 0.0f, -420.0f, lineScale, lineScale, true, 0xffffffff);
    Hud::AddScaledSprite((Hud::Image)23, buffer2604, 0.0f, -88.0f, lineScale, lineScale, true, 0xffffffff);
    buffer2608->SetClip(FVec2(-250.0f, -420.0f), FVec2(350.0f, -90.0f));
    buffer2608->SetClip(FVec2(-260.0f, -420.0f), FVec2(250.0f, -90.0f));

    int position = leaderboards->getMyLeaderboardPositon(0);
    int count = leaderboards->getLeaderboardNumEntries(0);
    FVec2 screen = AppMain::GetLogicalScreenSize();
    if (!resultsTouched) {
        resultsTouched = AppMain::TouchTestRect(FVec2(screen.x / 9.0f, screen.y * 0.5f),
                                                FVec2(screen.x * 0.5f, screen.y / 3.5f), 0, false);
    } else {
        resultsTouched = AppMain::TouchTestRect(FVec2(0.0f, 0.0f), AppMain::GetLogicalScreenSize(), 0, false);
        FVec2 drag = AppMain::TouchGetDragDelta(false);
        resultsScroll += drag.y;
        resultsTouchTime = resultsTime;
        resultsScrollBack = true;
    }
    /* The list starts so that the player's own row is in the middle. */
    int firstRow = position + (position < count - 2 ? -1 : -3);
    float y = firstRow * -80.0f - 400.0f + resultsScroll - 40.0f;
    bool scrolling = false;
    if (resultsTouchTime + 3.0f < resultsTime - 0.25f) {
        /* Nobody touched it for three seconds: it moves slowly by itself. */
        if (resultsScrollBack) {
            if (y > -360.0f)
                resultsScrollBack = false;
            else
                resultsScroll += 0.15f;
        } else {
            if (y < (count - 4.5f) * -80.0f - 400.0f)
                resultsScrollBack = true;
            else
                resultsScroll -= 0.15f;
        }
        scrolling = true;
    }
    if (y > -320.0f) {
        resultsScroll = resultsLastScroll;
        y = -320.0f;
    } else if (y < (count - 3) * -80.0f - 400.0f) {
        resultsScroll = resultsLastScroll;
        y = (count - 3) * -80.0f - 400.0f;
    } else {
        resultsLastScroll = resultsScroll;
    }

    resultsArrowPhase += 0.1f;
    float arrowScale = Abs(sinf(resultsArrowPhase) * 0.25f) + 1.0f;
    if (y > -390.0f) {
        if (resultsUpArrow > 0.0f)
            resultsUpArrow -= deltaTime * 5.0f;
        if (resultsUpArrow < 0.0f)
            resultsUpArrow = 0.0f;
    } else {
        if (resultsUpArrow < 1.0f)
            resultsUpArrow += deltaTime * 5.0f;
    }
    if (resultsUpArrow > 1.0f)
        resultsUpArrow = 1.0f;
    Hud::AddRotatedSprite((Hud::Image)189, buffer2604, 220.0f, -440.0f, arrowScale, 180.0f * (3.14159f / 180.0f),
                          0xffffff | (int)(resultsUpArrow * 255.0f) << 24, 0);
    if (y < -400.0f - ((count - 5) * 80.0f + 20.0f)) {
        if (resultsDownArrow > 0.0f)
            resultsDownArrow -= deltaTime * 5.0f;
        if (resultsDownArrow < 0.0f)
            resultsDownArrow = 0.0f;
    } else {
        if (resultsDownArrow < 1.0f)
            resultsDownArrow += deltaTime * 5.0f;
    }
    if (resultsDownArrow > 1.0f)
        resultsDownArrow = 1.0f;
    Hud::AddRotatedSprite((Hud::Image)189, buffer2604, 220.0f, -80.0f, arrowScale, 0.0f,
                          0xffffff | (int)(resultsDownArrow * 255.0f) << 24, 0);
    if (!(resultsTouched || scrolling)) {
        if (y > -360.0f)
            resultsScroll -= 5.0f;
        else if (y < (count - 3.5f) * -80.0f - 400.0f)
            resultsScroll += 5.0f;
    }

    /* ORIGINAL BEHAVIOR: a list has up to 109 rows, but there is only room for the scrolling of 50. */
    for (int i = 0; i < count; i++) {
        float part = Clamp01((resultsTime - resultsStartTime) * 2.0f) * 2.0f;
        AppMain::FormatKNumberString(leaderboards->getLeaderboardScore(0, i), nextScoreText);
        FVec2 nameSize(0.0f, 0.0f);
        PrimitiveBuffer::PrintExtent(&nameSize, nameFont, AppMain::GetTrueTypeFontSize((AppMain::FontStyle)23),
                                     leaderboards->getLeaderboardName(0, i));
        float nameOffset = 0.0f;
        if (nameSize.x > 205.0f) {
            ScrollBackAndForth(nameScroll[i], nameScrollsLeft[i], nameSize.x - 205.0f * 0.95f, deltaTime * 10.0f);
            nameOffset = nameScroll[i];
        }
        float scoreX = 250.0f;
        u32 length = strlen(nextScoreText);
        if (length > 10) {
            ScrollBackAndForth(scoreScroll[i], scoreScrollsLeft[i], (length - 10) * 15.0f + 30.0f, deltaTime * 10.0f);
            scoreX = scoreScroll[i] + 250.0f;
        }
        if (!(y < -450.0f)) {
            if (y > -60.0f)
                break;
            float scale = Overshoot(part, 1.5f);
            buffer2608->SetClip(FVec2(-180.0f, -420.0f), FVec2(25.0f, -90.0f));
            if (i == position) {
                buffer2608->PrintClip(nameFont, FVec2(-180.0f - nameOffset, y),
                                      AppMain::GetTrueTypeFontSize((AppMain::FontStyle)23), scale, 0xffb7e200,
                                      TEXT_ALIGN_MIDDLE, "%s", leaderboards->getLeaderboardName(0, position));
                buffer2608->SetClip(FVec2(35.0f, -420.0f), FVec2(250.0f, -90.0f));
                buffer2608->PrintClip(nameFont, FVec2(scoreX, y), AppMain::GetTrueTypeFontSize((AppMain::FontStyle)23),
                                      scale, 0xffb7e200, TEXT_ALIGN_RIGHT | TEXT_ALIGN_MIDDLE, "%s", nextScoreText);
            } else {
                buffer2608->PrintClip(nameFont, FVec2(-180.0f - nameOffset, y),
                                      AppMain::GetTrueTypeFontSize((AppMain::FontStyle)23), scale, 0xffffffff,
                                      TEXT_ALIGN_MIDDLE, "%s", leaderboards->getLeaderboardName(0, i));
                buffer2608->SetClip(FVec2(35.0f, -420.0f), FVec2(250.0f, -90.0f));
                buffer2608->PrintClip(nameFont, FVec2(scoreX, y), AppMain::GetTrueTypeFontSize((AppMain::FontStyle)23),
                                      scale, 0xffffffff, TEXT_ALIGN_RIGHT | TEXT_ALIGN_MIDDLE, "%s", nextScoreText);
            }
            float pictureY = y + nextScoreSize * -0.6f;
            Texture* picture = leaderboards->getLeaderboardAvatar(0, i);
            buffer2608->SetClip(FVec2(-260.0f, -420.0f), FVec2(250.0f, -90.0f));
            if (picture) {
                buffer2608->SetTexture(picture);
                float size = scale * resultsPictureSize;
                buffer2608->AddQuadClipFast(FVec2(-250.0f, pictureY), FVec2(size - 250.0f, pictureY + size),
                                            FVec2(0.0f, 1.0f), FVec2(1.0f, 0.0f), 0xffffffff, 0xffffffff, 0xffffffff,
                                            0xffffffff);
                Hud::AddScaledSpriteClip((Hud::Image)71, buffer2608, -250.0f, pictureY, scale * 1.25f, scale * 1.25f,
                                         0xffffffff);
            } else if (leaderboards->getLeaderboardEntryType(0, i) == 0 &&
                       (int)leaderboards->getLeaderboardAvatarID(0, i) > 0 &&
                       (int)leaderboards->getLeaderboardAvatarID(0, i) < Hud::IMAGE_COUNT) {
                /* ORIGINAL BEHAVIOR: asks for the number once more and does not use it. */
                leaderboards->getLeaderboardAvatarID(0, i);
                Hud::AddScaledSpriteClip((Hud::Image)leaderboards->getLeaderboardAvatarID(0, i), buffer2608, -250.0f,
                                         pictureY, scale, scale, 0xffffffff);
                Hud::AddScaledSpriteClip((Hud::Image)71, buffer2608, -250.0f, pictureY, scale * 1.25f, scale * 1.25f,
                                         0xffffffff);
            } else {
                Hud::AddScaledSpriteClip((Hud::Image)73, buffer2608, -250.0f, pictureY, scale * 1.25f, scale * 1.25f,
                                         0xffffffff);
            }
            float rowScale = Overshoot(Clamp01((resultsTime - resultsStartTime) * 2.0f) * 2.0f, 1.0f);
            Hud::AddScaledSpriteClip((Hud::Image)25, buffer2608, -250.0f, y + 30.0f, rowScale, rowScale, 0xffffffff);
        }
        y += 80.0f;
    }

    AppMain::GetPrimitiveBuffer()->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
    if (state->runStats[STAT_SCORE] <= 999999) {
        /* A word goes around the score; there is no room for it when the score is too long. */
        static float angle = -68.0f;
        angle -= 1.0f;
        AppMain::GetPrimitiveBuffer()->PrintCircle(font, FVec2(width - 116.0f, 117.0f),
                                                   AppMain::GetTrueTypeFontSize((AppMain::FontStyle)4), 1.0f, angle,
                                                   66.0f, true, 0xffffffff, GetLoc(10, Resource::GetLocale()));
    }
    Hud::AddScaledSprite((Hud::Image)3, AppMain::GetPrimitiveBuffer(), width - 112.0f, 110.0f, 1.0f, 1.0f, true,
                         0xffffffff);
    float pulse = sinf(resultsScorePhase);
    resultsScorePhase += 0.125f;
    AppMain::FormatKNumberString(state->runStats[STAT_SCORE], nextScoreText);
    AppMain::GetPrimitiveBuffer()->PrintRotate(
        AppMain::GetTrueTypeFont((AppMain::FontStyle)11), FVec2(width - 120.0f, 120.0f),
        AppMain::GetTrueTypeFontSize((AppMain::FontStyle)2), Abs(pulse) * 0.2f + 1.0f, 10.0f, 0xffffffff,
        TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE, "%s", nextScoreText);
    AppMain::FormatKNumberString(bubbles, nextScoreText);
    float bubblesX = width - 60.0f;
    if (bubbles < 1000)
        AppMain::GetPrimitiveBuffer()->PrintRotate(
            AppMain::GetTrueTypeFont((AppMain::FontStyle)0), FVec2(bubblesX, 81.0f),
            AppMain::GetTrueTypeFontSize((AppMain::FontStyle)3), 1.0f, -7.0f, 0xff57321e,
            TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE, "%s", nextScoreText);
    else
        AppMain::GetPrimitiveBuffer()->PrintRotate(
            AppMain::GetTrueTypeFont((AppMain::FontStyle)0), FVec2(bubblesX + 37.0f, 73.0f),
            AppMain::GetTrueTypeFontSize((AppMain::FontStyle)4), 1.0f, -9.0f, 0xff57321e,
            TEXT_ALIGN_RIGHT | TEXT_ALIGN_MIDDLE, "%s", nextScoreText);
    AppMain::GetPrimitiveBuffer()->PrintRotate(
        AppMain::GetTrueTypeFont((AppMain::FontStyle)0), FVec2(width - 118.0f, 63.0f),
        AppMain::GetTrueTypeFontSize((AppMain::FontStyle)4), 1.0f, -8.0f, 0xffffffff,
        TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE, "x%d", multiplier);
    if (game->specialActive[0]) {
        Hud::AddScaledSprite((Hud::Image)42, AppMain::GetPrimitiveBuffer(), width - 166.0f, 53.0f, 1.0f, 1.0f, true,
                             0xffffffff);
        Hud::AddScaledSprite((Hud::Image)146, AppMain::GetPrimitiveBuffer(), width - 166.0f, 53.0f, 0.3f, 0.3f, true,
                             0xffffffff);
    }
    glDisable(GL_CULL_FACE);
    AppMain::SetModelMatrix(Matrix44::Translation(FVec3(1.0f, 0.5f, -0.9f)), 0.007437501f);
    buffer2604->Render(true, true);
    buffer2608->Render(true, true);
    glEnable(GL_CULL_FACE);

    /* Confetti for ten seconds: always, or, as long as the flash has not begun, after a mission. */
    static float confettiTime = 10.0f;
    if (!(unknown2574 >= 1.0f) && !missionConfettiActive) {
        confettiTime = 10.0f;
    } else if (resultsTime - 0.5f < 0.0f) {
        confettiTime = 10.0f;
    } else {
        if (confettiTime > 0.0f) {
            static u32 confettiCount;
            if (!(VeryRandom::Get() & 1))
                confettiCount++;
            if (confettiCount >= 20) {
                confettiCount = 0;
                float x = VeryRandom::GetRange(-4.0f, 4.0f);
                float y = cameraHeight + VeryRandom::GetRange(1.0f, 3.0f);
                AddConfetti(FVec3(x, y, 1.0f));
            }
        }
        confettiTime -= deltaTime;
    }
    resultsTime += deltaTime;
}

/** Shows how to dash away from the Negativitron. */
void World::RenderNegitivitronTutorial(float deltaTime) {
    PrimitiveBuffer* buffer = AppMain::GetPrimitiveBuffer();
    buffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    float panelWidth = (float)Hud::GetImageWidth((Hud::Image)208);
    float panelHeight = (float)Hud::GetImageHeight((Hud::Image)208);
    float middleWidth = (float)Hud::GetImageWidth((Hud::Image)209);
    float middleHeight = (float)Hud::GetImageHeight((Hud::Image)210);
    float x = width - (panelWidth * 2.0f + middleWidth) * 0.5f - 51.0f;
    float y = height - (panelHeight * 2.0f + middleHeight) * 0.5f;
    NegativitronTutorial& tutorial = negativitronTutorial;
    Hud::AddScaledSprite((Hud::Image)371, buffer, x, y, 1.0f, 1.0f, true,
                         (int)(tutorial.blend * 255.0f) << 24 | 0xffffff);
    buffer->Print(AppMain::GetTrueTypeFont((AppMain::FontStyle)21), FVec2(x, y),
                  AppMain::GetTrueTypeFontSize((AppMain::FontStyle)20), 1.0f,
                  (int)(tutorial.blend * 255.0f) << 24 | 0xffffff, TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE,
                  GetLoc(155, Resource::GetLocale()));
    if (tutorial.blend < 1.0f) {
        tutorial.blend += deltaTime * 2.0f;
        if (tutorial.blend > 1.0f)
            tutorial.blend = 1.0f;
    } else {
        tutorial.time += deltaTime;
    }
    tutorial.fingerPosition = FVec2(x + tutorial.swipe, y + (Hud::GetImageHeight((Hud::Image)212) * 0.5f +
                                                             Hud::GetImageHeight((Hud::Image)212) * 0.5f *
                                                                 (tutorial.fingerScale - 1.0f)));
    tutorial.touchPosition = FVec2(tutorial.fingerPosition.x + 0.0f, y + (Hud::GetImageHeight((Hud::Image)212) * 0.5f - 95.0f));
    switch (tutorial.step) {
    case 0:
        tutorial.fingerAlpha = 0;
        if (tutorial.time > 0.5f) {
            tutorial.swipe = -120.0f;
            tutorial.step = 1;
            tutorial.time = 0.0f;
        }
        break;
    case 1: {
        float blend = tutorial.time / 0.6f;
        if (blend >= 1.0f) {
            blend = 1.0f;
            tutorial.fingerDown = true;
            tutorial.touchScale = 1.0f;
            tutorial.touchAlpha = 255;
            tutorial.step = 2;
        }
        tutorial.fingerScale = 2.0f - blend;
        tutorial.fingerAlpha = (int)(blend * 255.0f);
        break;
    }
    case 2:
        tutorial.swipe += 30.0f;
        tutorial.touchScale = 1.0f;
        if (tutorial.swipe > 140.0f) {
            tutorial.swipe = 140.0f;
            tutorial.step = 3;
            tutorial.time = 0.0f;
        }
        break;
    case 3: {
        float blend = 1.0f - tutorial.time / 0.4f;
        if (blend <= 0.0f) {
            blend = 0.0f;
            tutorial.fingerDown = false;
            tutorial.step = 0;
            tutorial.time = 0.0f;
        }
        tutorial.fingerScale = 2.0f - blend;
        tutorial.touchScale = (1.0f - blend) * 0.75f * 4.0f + 1.0f;
        tutorial.fingerAlpha = (int)(blend * 255.0f / 3.0f);
        tutorial.touchAlpha = (int)(blend * 255.0f);
        break;
    }
    }
    Hud::AddScaledSprite((Hud::Image)212, buffer, tutorial.fingerPosition.x, tutorial.fingerPosition.y, tutorial.fingerScale,
                         tutorial.fingerScale, true, tutorial.fingerAlpha << 24 | 0xffffff);
    Hud::AddScaledSprite((Hud::Image)211, buffer, tutorial.touchPosition.x, tutorial.touchPosition.y, tutorial.touchScale,
                         tutorial.touchScale, true, tutorial.touchAlpha << 24 | 0xffffff);
}

/** Shows who is next on the leaderboard and how much is missing, or how much is missing to the player's own best. */
void World::RenderNextLeaderboardScore(float x, float y) {
    if (game->paused || game->introScreenActive || player->data.unknownE0a)
        return;
    int score = AppMain::GetPlayerState()->runStats[STAT_SCORE];
    if (leaderboards->getLeaderboardNumEntries(0) > 0) {
        if (leaderboardPosition >= 0) {
            if ((int)leaderboards->getLeaderboardScore(0, leaderboardPosition) < score) {
                leaderboardPosition--;
                nextScoreAvatar = leaderboards->getLeaderboardAvatar(0, leaderboardPosition);
            }
            AppMain::FormatKNumberString(leaderboards->getLeaderboardScore(0, leaderboardPosition) - score, nextScoreText);
            FreeTypeFont* font = AppMain::GetTrueTypeFont((AppMain::FontStyle)10);
            AppMain::GetPrimitiveBuffer()->PrintRotate(font, FVec2(x + nextScoreSize / 2.2f, y + (nextScoreSize + 20.0f)),
                                                       AppMain::GetTrueTypeFontSize((AppMain::FontStyle)0), 1.0f, 5.0f,
                                                       0xffffffff, TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE, "%s", nextScoreText);
            if (!nextScoreAvatar && leaderboards->getLeaderboardEntryType(0, leaderboardPosition) == 1)
                nextScoreAvatar = leaderboards->getLeaderboardAvatar(0, leaderboardPosition);
            else if (!leaderboards->hasAvatar(0, leaderboardPosition))
                nextScoreAvatar = 0;
            if (leaderboards->getLeaderboardEntryType(0, leaderboardPosition) == 0 &&
                (int)leaderboards->getLeaderboardAvatarID(0, leaderboardPosition) > 0 &&
                (int)leaderboards->getLeaderboardAvatarID(0, leaderboardPosition) < Hud::IMAGE_COUNT) {
                Hud::AddScaledSprite((Hud::Image)leaderboards->getLeaderboardAvatarID(0, leaderboardPosition),
                                     AppMain::GetPrimitiveBuffer(), x + 30.0f, y + 32.0f, 1.0f, 1.0f, true, 0xffffffff);
                Hud::AddScaledSprite((Hud::Image)70, AppMain::GetPrimitiveBuffer(), x + 30.0f, y + 32.0f, 1.0f, 1.0f, true,
                                     0xffffffff);
            } else if (nextScoreAvatar) {
                AppMain::GetPrimitiveBuffer()->SetTexture(nextScoreAvatar);
                AppMain::GetPrimitiveBuffer()->AddQuad(
                    FVec2(x, y), FVec2(x + nextScoreSize, y + 4.0f), FVec2(x + (nextScoreSize - 4.0f), y + nextScoreSize),
                    FVec2(x - 4.0f, y + (nextScoreSize - 4.0f)), FVec2(0.0f, 1.0f), FVec2(1.0f, 1.0f), FVec2(1.0f, 0.0f),
                    FVec2(0.0f, 0.0f), 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff);
                Hud::AddScaledSprite((Hud::Image)70, AppMain::GetPrimitiveBuffer(), x + 30.0f, y + 32.0f, 1.0f, 1.0f, true,
                                     0xffffffff);
            } else {
                Hud::AddScaledSprite((Hud::Image)72, AppMain::GetPrimitiveBuffer(), x + 30.0f, y + 32.0f, 1.0f, 1.0f, true,
                                     0xffffffff);
            }
        } else if (AppMain::GetPlayerState()->bestStats[STAT_SCORE].i > AppMain::GetPlayerState()->runStats[STAT_SCORE]) {
            AppMain::FormatKNumberString(AppMain::GetPlayerState()->bestStats[STAT_SCORE].i - score, nextScoreText);
            FreeTypeFont* font = AppMain::GetTrueTypeFont((AppMain::FontStyle)10);
            AppMain::GetPrimitiveBuffer()->PrintRotate(font, FVec2(x + nextScoreSize / 2.2f, y + (nextScoreSize + 20.0f)),
                                                       AppMain::GetTrueTypeFontSize((AppMain::FontStyle)0), 1.0f, -5.0f,
                                                       0xffffffff, TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE, "%s", nextScoreText);
            Hud::AddScaledSprite((Hud::Image)72, AppMain::GetPrimitiveBuffer(), x + 30.0f, y + 35.0f, 1.1f, 1.1f, true,
                                 0xffffffff);
        }
    } else if (AppMain::GetPlayerState()->bestStats[STAT_SCORE].i > AppMain::GetPlayerState()->runStats[STAT_SCORE]) {
        AppMain::FormatKNumberString(AppMain::GetPlayerState()->bestStats[STAT_SCORE].i - score, nextScoreText);
        FreeTypeFont* font = AppMain::GetTrueTypeFont((AppMain::FontStyle)10);
        AppMain::GetPrimitiveBuffer()->PrintRotate(font, FVec2(x + nextScoreSize / 2.2f, y + (nextScoreSize + 20.0f)),
                                                   AppMain::GetTrueTypeFontSize((AppMain::FontStyle)0), 1.0f, -5.0f,
                                                   0xffffffff, TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE, "%s", nextScoreText);
        Hud::AddScaledSprite((Hud::Image)72, AppMain::GetPrimitiveBuffer(), x + 30.0f, y + 35.0f, 1.1f, 1.1f, true,
                             0xffffffff);
    }
}

/** Rolls the credits over a board in the level. Touching the screen makes them faster. */
void World::RenderCredits(float deltaTime) {
    float width = AppMain::GetLogicalWidth();
    float height = AppMain::GetLogicalHeight();
    creditsBuffer->SetClip(-400.0f, -350.0f, 400.0f, 300.0f);
    FreeTypeFont* font = AppMain::GetTrueTypeFont((AppMain::FontStyle)28);
    FreeTypeFont* headingFont = AppMain::GetTrueTypeFont((AppMain::FontStyle)27);
    creditsBuffer->SetBlendMode(PrimitiveBuffer::BLEND_ALPHA);
    Hud::AddScaledSpriteClip((Hud::Image)38, creditsBuffer, -125.0f, creditsScroll * -20.0f - 50.0f, 1.0f, 1.0f, 0xffffffff);
    for (int i = 0; i < creditsLineCount; i++) {
        CreditsLine* line = &credits.lines[i];
        const char* text;
        if (line->flags & 1)
            text = GetLoc(line->text, Resource::GetLocale());
        else
            text = credits.text + line->text;
        float y = (float)i * 35.0f + 300.0f + creditsScroll * -20.0f;
        if (y > -350.0f && y < 300.0f) {
            if (i == creditsLineCount - 1 && !creditsEnding) {
                creditsEndTime = creditsScroll + 45.0f;
                creditsEnding = true;
            }
            if (credits.lines[i].style == 2)
                creditsBuffer->PrintClip(headingFont, FVec2(0.0f, y), AppMain::GetTrueTypeFontSize((AppMain::FontStyle)6), 1.0f,
                                         0xfffda633, TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE, text);
            else if (credits.lines[i].style == 1)
                creditsBuffer->PrintClip(headingFont, FVec2(0.0f, y), AppMain::GetTrueTypeFontSize((AppMain::FontStyle)7), 1.0f,
                                         0xff00e2b7, TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE, text);
            else
                creditsBuffer->PrintClip(font, FVec2(0.0f, y), AppMain::GetTrueTypeFontSize((AppMain::FontStyle)20), 1.0f,
                                         0xffffffff, TEXT_ALIGN_CENTRE | TEXT_ALIGN_MIDDLE, text);
        }
    }
    Hud::AddScaledSpriteClip((Hud::Image)38, creditsBuffer, -125.0f,
                             (float)creditsLineCount * 35.0f + 600.0f + creditsScroll * -20.0f, 1.0f, 1.0f, 0xffffffff);
    FVec3 position = creditsScoreboard->GetPosWorldSpace();
    if (!AppMain::GetPaused()) {
        if (!player->data.unknownE10) {
            // The board has come to the middle of the screen: stop there.
            FVec2 screen(0.0f, 0.0f);
            AppMain::Project(position, screen);
            if (screen.x <= AppMain::GetLogicalWidth() * 0.5f) {
                player->data.unknownE10 = true;
                float random = VeryRandom::GetRange(0.0f, 1.0f);
                AddConfetti(FVec3(position.x - random, position.y - random, position.z - random));
            }
        } else {
            float step;
            if (AppMain::TouchTestRect(FVec2(0.0f, 0.0f), FVec2(width, height), 0, false) == true)
                step = deltaTime * 12.0f;
            else
                step = deltaTime * 2.0f;
            creditsTime += step;
            if (creditsEnding && creditsTime > creditsEndTime)
                AppMain::EndRun();
            else if (creditsTime < creditsEndTime - 10.0f)
                creditsScroll = creditsTime;
            static u32 confettiCount;
            if (!(VeryRandom::Get() & 1))
                confettiCount++;
            if (confettiCount >= 40) {
                confettiCount = 0;
                float x = VeryRandom::GetRange(-4.0f, 4.0f);
                float y = cameraHeight + VeryRandom::GetRange(1.0f, 3.0f);
                AddConfetti(FVec3(x, y, 1.0f));
            }
        }
    }
    glDisable(GL_CULL_FACE);
    AppMain::SetModelMatrix(Matrix44::Translation(position), 0.007437501f);
    creditsBuffer->Render(true, true);
    glEnable(GL_CULL_FACE);
}

/** Draws what comes after the picture behind has been copied: what bends it, the numbers in the level and Sackboy. */
void World::RenderAfterCopy(float deltaTime) {
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    if (unknown2574 < 1.0f) {
        if (slots[0].x < g_clipMax.x)
            slots[0].prefab->RenderRefract(g_clipMin, g_clipMax);
        if (slots[1].x < g_clipMax.x)
            slots[1].prefab->RenderRefract(g_clipMin, g_clipMax);
        if (slots[2].x < g_clipMax.x)
            slots[2].prefab->RenderRefract(g_clipMin, g_clipMax);
        if (slots[3].x < g_clipMax.x)
            slots[3].prefab->RenderRefract(g_clipMin, g_clipMax);
    }
    player->RenderAlpha(deltaTime);

    AppMain::SetModelMatrix(Matrix44::Translation(FVec3(markerPosition.x, markerPosition.y, 2.1f)), 0.1f * 0.1f);
    PrintNumber(markerMetres, markerText);
    markerBuffer->Print(AppMain::GetTrueTypeFont((AppMain::FontStyle)11), FVec2(-5.0f, 0.0f),
                           AppMain::GetTrueTypeFontSize((AppMain::FontStyle)10), 1.0f, 0xffffffff, TEXT_ALIGN_CENTRE, "%s",
                           markerText);
    markerBuffer->Print(AppMain::GetTrueTypeFont((AppMain::FontStyle)11), FVec2(-5.0f, -25.0f),
                           AppMain::GetTrueTypeFontSize((AppMain::FontStyle)0), 1.0f, 0xffffffff, TEXT_ALIGN_CENTRE,
                           GetLoc(463, Resource::GetLocale()));
    glDisable(GL_CULL_FACE);
    markerBuffer->Render(true, !(unknown2574 >= 1.0f));

    if (boardState && !player->data.unknownE0a) {
        boardTextHeight = 0.384f;
        AppMain::SetModelMatrix(boardMatrix * Matrix44::Translation(FVec3(2.9376001f, boardY + boardTextHeight * 0.4f, 1.86f)),
                                0.009675f);
        // Names that are too long for the board move from side to side.
        FVec2 size(0.0f, 0.0f);
        PrimitiveBuffer::PrintExtent(&size, AppMain::GetTrueTypeFont((AppMain::FontStyle)21),
                                     AppMain::GetTrueTypeFontSize((AppMain::FontStyle)21), boardName);
        float nameX;
        if (size.x > 126.0f) {
            float tooLong = size.x - 126.0f;
            nameX = tooLong * 0.5f;
            if (nameScrollsLeft[0]) {
                nameScroll[0] -= deltaTime * 40.0f;
                if (nameScroll[0] < -tooLong) {
                    nameScroll[0] = -tooLong;
                    nameScrollsLeft[0] = false;
                }
            } else {
                nameScroll[0] += deltaTime * 40.0f;
                if (nameScroll[0] > 0.0f) {
                    nameScroll[0] = 0.0f;
                    nameScrollsLeft[0] = true;
                }
            }
        } else {
            nameX = 0.0f;
        }
        boardBuffer->SetClip(-70.0f, -70.0f, 70.0f, 70.0f);
        PrintNumber(boardScore, boardScoreText);
        boardBuffer->PrintClip(AppMain::GetTrueTypeFont((AppMain::FontStyle)21), FVec2(0.0f, -26.0f),
                               AppMain::GetTrueTypeFontSize((AppMain::FontStyle)20), 1.0f, 0xffffffff, TEXT_ALIGN_CENTRE, "%s",
                               boardScoreText);
        boardBuffer->PrintClip(AppMain::GetTrueTypeFont((AppMain::FontStyle)21), FVec2(nameX + nameScroll[0], -3.0f),
                               AppMain::GetTrueTypeFontSize((AppMain::FontStyle)21), 1.0f, 0xffffffff, TEXT_ALIGN_CENTRE,
                               boardName);
        if (!boardAvatar && leaderboards->getLeaderboardEntryType(0, boardPosition) == 1)
            boardAvatar = leaderboards->getLeaderboardAvatar(0, boardPosition);
        else if (!leaderboards->hasAvatar(0, boardPosition))
            boardAvatar = 0;
        if (leaderboards->getLeaderboardEntryType(0, boardPosition) == 0 &&
            (int)leaderboards->getLeaderboardAvatarID(0, boardPosition) > 0 &&
            (int)leaderboards->getLeaderboardAvatarID(0, boardPosition) < Hud::IMAGE_COUNT) {
            Hud::AddScaledSprite((Hud::Image)leaderboards->getLeaderboardAvatarID(0, boardPosition), boardBuffer, -31.5f, -120.0f,
                                 0.8f, 0.8f, false, 0xffffffff);
            Hud::AddScaledSprite((Hud::Image)71, boardBuffer, -31.5f, -120.0f, 1.0f, 1.0f, false, 0xffffffff);
        } else if (boardAvatar) {
            boardBuffer->SetTexture(boardAvatar);
            boardBuffer->AddQuad(FVec2(-23.5f, -112.0f), FVec2(-23.5f, -64.0f), FVec2(24.5f, -64.0f), FVec2(24.5f, -112.0f),
                                 FVec2(0.0f, 1.0f), FVec2(0.0f, 0.0f), FVec2(1.0f, 0.0f), FVec2(1.0f, 1.0f), 0xffffffff,
                                 0xffffffff, 0xffffffff, 0xffffffff);
            Hud::AddScaledSprite((Hud::Image)71, boardBuffer, -31.5f, -120.0f, 1.0f, 1.0f, false, 0xffffffff);
        } else {
            Hud::AddScaledSprite((Hud::Image)73, boardBuffer, -31.5f, -120.0f, 1.0f, 1.0f, false, 0xffffffff);
        }
        boardBuffer->Render(true, !(unknown2574 >= 1.0f));
    }
    glEnable(GL_CULL_FACE);
    if (pickupPauseBlend > 0.0f || (player->data.shieldFlash > 0.0f && player->data.shieldFlash < 1.0f))
        RenderPickupEffect(deltaTime);
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    player->Render(deltaTime);
    glDepthMask(GL_FALSE);
    player->RenderAlphaNegativitron();
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

/** Numbers for the makers of the game, and the prefabs that are loaded. Without all, only the name of the current one. */
void World::RenderDebug(PrimitiveBuffer* buffer, bool all) {
    float height = AppMain::GetLogicalHeight();
    if (all == true) {
        float distance = AppMain::GetPlayerState()->RunStatFloat(STAT_DISTANCE);
        float speed = player->data.velocity.x;
        buffer->Print(AppMain::GetFont((AppMain::FontStyle)0), FVec2(150.0f, 100.0f), 0.5f, 0xffffffff,
                      "%.2f\n%d\n%.2f\n%.3f\n\n%.2f\n\n%.1f\n%d", AppMain::GetGame()->runTime,
                      AppMain::GetGame()->frameCount, distance, speed,
                      AppMain::GetUpgradeProbBubble(), pickupLastPosX, prefabsLoaded);
        buffer->Print(AppMain::GetFont((AppMain::FontStyle)0), FVec2(100.0f, 100.0f), 0.5f, 0xffffffff, 2,
                      "Game time:\nUpdate ticks:\nDistance:\nSpeed:\n\nYellow->Blue:\n\nLastPickupX:\nLoadPrefabs:");
        float y = height - 300.0f;
        buffer->Print(AppMain::GetFont((AppMain::FontStyle)0), FVec2(0.0f, y), 0.75f, 0xffffffff, "JumpQueue:");
        int current = currentSlot;
        for (int i = 0; i < 4; i++) {
            y += 30.0f;
            // Clearer once it is behind Sackboy; green, blue and orange for the themes.
            u32 colour = slots[i].x + slots[i].width < 0.0f ? 0x40000000 : 0xff000000;
            if (slots[i].theme == 0)
                colour |= 0x00ff00;
            if (slots[i].theme == 1)
                colour |= 0xff8000;
            if (slots[i].theme == 2)
                colour |= 0x0080ff;
            buffer->Print(AppMain::GetFont((AppMain::FontStyle)0), FVec2(50.0f, y), 0.5f, colour, "%.2f", slots[i].x);
            buffer->Print(AppMain::GetFont((AppMain::FontStyle)0), FVec2(150.0f, y), 0.5f, colour, "%s", slots[i].name);
            if (i == current)
                buffer->Print(AppMain::GetFont((AppMain::FontStyle)0), FVec2(0.0f, y), 0.5f, 0xff0000ff, ">>>>>>");
        }
    } else {
        int slot = currentSlot;
        if ((u32)slot > 3)
            slot = 0;
        if (slots[slot].groupIndex == -1)
            buffer->Print(AppMain::GetFont((AppMain::FontStyle)0), FVec2(0.0f, 0.0f), 0.75f, 0xff8080ff, "Tutorial %d", slots[slot].prefabIndex);
        else
            buffer->Print(AppMain::GetFont((AppMain::FontStyle)0), FVec2(0.0f, 0.0f), 0.75f, 0xff8080ff, "%s", slots[slot].name);
    }
}
