#pragma once
#include <string>
#include <vector>

#include "AnimBlend.h"
#include "Audio.h"
#include "BoxIntersection.h"
#include "types.h"

class GenericModel;
class LeaderboardManager;
class Parallax;
class Player;
class Prop;
class PrimitiveBuffer;
class Texture;
class Game;
struct Prefab;

/** A theme of the run (Gardens, Avalonia, Canyons...) in Config/PrefabQueue. All names are offsets into its text. */
struct PrefabTheme {
    u32 name;               /* 0x0 */
    int groupCount;         /* 0x4 */
    int firstGroup;         /* 0x8: where its list of group numbers starts, see Indices */
    FVec3 diffuse;          /* 0xc */
    FVec3 ambient;          /* 0x18 */
    bool alternative;       /* 0x24: uses the "Alt" ground and tiles */
    u8 rain;                /* 0x25: drops per frame */
    UNKNOWN(0x26, 0x28);
};

/** Prefabs of about the same difficulty; the run picks one of them at random. */
struct PrefabGroup {
    int prefabCount;        /* 0x0 */
    int firstPrefab;        /* 0x4: where its list of prefab numbers starts, see Indices */
};

struct PrefabInfo {
    u32 name;               /* 0x0 */
    float width;            /* 0x4 */
};

/** The parts of the prefab queue file. */
struct PrefabQueueData {
    PrefabTheme* themes;    /* 0x0 */
    PrefabGroup* groups;    /* 0x4 */
    PrefabInfo* prefabs;    /* 0x8 */
    char* text;             /* 0xc */
    int* indices;           /* 0x10 */

    const char* Text(u32 offset) const { return (const char*)offset + (u32)text; }
    /** A list of numbers. The offset is in bytes. */
    const int* Indices(u32 offset) const { return (const int*)((const char*)offset + (u32)indices); }
};

/** Start of the prefab queue file. */
struct PrefabQueue {
    int themeCount;         /* 0x0 */
    int groupCount;         /* 0x4 */
    int prefabCount;        /* 0x8 */
    int unknownC;
    int indexSize;          /* 0x10, in bytes */
    UNKNOWN(0x14, 0x20);
};

struct CreditsLine {
    u16 style;              /* 0x0: 1 and 2 are headings */
    u8 flags;               /* 0x2: bit 0 when text is the hash of a translated string */
    UNKNOWN(0x3, 0x4);
    int text;               /* 0x4: offset in Credits::text, or the hash, later the number, of a translated string */
};

/** The credits file. */
struct Credits {
    u32* file;              /* 0x0: starts with the number of lines */
    CreditsLine* lines;     /* 0x4 */
    const char* text;       /* 0x8 */

    Credits() : file(0) {}
    ~Credits() { delete[] file; }
};

/** A fixed list of prefabs to play instead of the queue, probably for testing. Empty in the finished game. */
struct PrefabSequence {
    int theme;                       /* 0x0 */
    int current;                     /* 0x4 */
    std::vector<std::string> names;  /* 0x8 */

    bool Load(const char* path);
    void Next() {
        int next = current + 1;
        if (names.size() != 0) {
            current = next;
            current %= (int)names.size();
        }
    }
};

/** A position without a constructor. */
struct FloatPair {
    float x, y;
};

/** One of the four pieces of level that are loaded at a time; they are used in turn. */
struct PrefabSlot {
    bool newTheme;          /* 0x0: the next theme starts after it */
    float x;                /* 0x4 */
    float width;            /* 0x8 */
    int theme;              /* 0xc */
    int unknownTheme10;     /* 0x10, the same theme; meaning unknown */
    int groupIndex;         /* 0x14, -1 if it is not from the queue */
    int prefabIndex;        /* 0x18 */
    const char* name;       /* 0x1c */
    Prefab* prefab;         /* 0x20 */

    PrefabSlot() {
        groupIndex = -1;
        prefabIndex = -1;
        prefab = 0;
        theme = 0;
        unknownTheme10 = 0;
        name = 0;
        newTheme = false;
    }
};

/** What is shown when enough bubbles were collected in a row: the number, and then the icon of the shield. The offsets are
 *  those in World. */
struct BubbleSequence {
    int bubbles;            /* 0x2614: bubbles for the shield, added when the sequence is shown */
    FVec2 position;         /* 0x2618, on the screen */
    bool active;            /* 0x2620 */
    float blend;            /* 0x2624 */
    bool growing;           /* 0x2628 */
    float side;             /* 0x262c: 1 or -1, at random */
    float halfTime;         /* 0x2630 */
    float time;             /* 0x2634 */
    float shrinkTime;       /* 0x2638 */
    bool added;             /* 0x263c: the bubbles have been given */
    bool iconActive;        /* 0x263d */
    float iconBlend;        /* 0x2640 */
    bool iconGrowing;       /* 0x2644 */
};

/** The hint on how to get away from the Negativitron: a finger (probably) that swipes to the right, again and again. The
 *  offsets are those in World. */
struct NegativitronTutorial {
    int step;               /* 0x2648: 0 waits, 1 the finger appears, 2 it swipes, 3 it goes away */
    float time;             /* 0x264c, in seconds, since the step began */
    bool fingerDown;        /* 0x2650 */
    FVec2 touchPosition;    /* 0x2654: of the mark that shows where the finger touches, probably */
    float touchScale;       /* 0x265c */
    u16 touchAlpha;         /* 0x2660 */
    FVec2 fingerPosition;   /* 0x2664 */
    float fingerScale;      /* 0x266c */
    u16 fingerAlpha;        /* 0x2670 */
    float swipe;            /* 0x2674: how far the finger is from the middle */
    float blend;            /* 0x2678: 0 to 1 while the hint appears */
};

/** The level while it is being played: the prefabs ahead, the player, the camera, the leaderboard boards and the credits. */
struct World {
    float nextScoreSize;         /* 0x0: of the picture of the next player to beat */
    float resultsPictureSize;    /* 0x4: of the pictures in the list of results */
    AnimBlend boardAnim;         /* 0x8, of the board that shows the next leaderboard score */
    bool missionConfettiActive;  /* 0x34 */
    FVec4 light38;               /* 0x38, probably the colour of the light */
    FVec4 light48;               /* 0x48, probably the ambient colour */
    FVec4 dimLight38;           /* 0x58: light38 * 0.6 */
    FVec4 dimLight48;           /* 0x68: light48 * 0.6 */
    float themeBlend;            /* 0x78, to 1 */
    float scroll[4];             /* 0x7c, how far each layer of the background has moved, probably */
    float pickupPauseTime;       /* 0x8c: seconds left of the zoom on a collected pickup */
    float pickupPauseBlend;      /* 0x90 */
    float cameraDistance;        /* 0x94 */
    float cameraDistanceTarget;  /* 0x98 */
    float cameraHeight;          /* 0x9c */
    float cameraHeightTarget;    /* 0xa0 */
    float cameraLead;            /* 0xa4: how far the camera looks ahead of the player */
    float gameStartBlend;        /* 0xa8 */
    FVec3 gameStartCameraPos;    /* 0xac */
    FVec3 gameStartCameraFocus;  /* 0xb8 */
    int currentSlot;             /* 0xc4: slot the player is in, or -1 */
    int theme;                   /* 0xc8: theme the player is in */
    int queueTheme;              /* 0xcc: theme of the next prefab to load */
    int queueGroup;              /* 0xd0: which group of that theme comes next */
    int prefabsLoaded;           /* 0xd4 */
    PrefabSlot slots[4];         /* 0xd8 */
    float pickupLastPosX;        /* 0x168 */
    float unknown16c;            /* 0x16c, stays between -10.8 and 10.8 */
    float nudge;                 /* 0x170: distance the player still has to be moved, probably */
    FloatPair markerPosition;    /* 0x174: of the number of metres that stands in the level every 250 metres */
    float markerRise;            /* 0x17c: it follows the height of Sackboy */
    int markerMetres;            /* 0x180 */
    int unknown184;              /* 0x184 */
    bool unknown188;             /* 0x188 */
    UNKNOWN(0x189, 0x18c);
    float unknown18c;            /* 0x18c */
    float boardY;                /* 0x190 */
    float boardRise;             /* 0x194: how far it has gone up while leaving */
    UNKNOWN(0x198, 0x19c);
    int boardScore;              /* 0x19c: the score to beat */
    char boardName[0x80];        /* 0x1a0 */
    Texture* boardAvatar;        /* 0x220 */
    int boardPosition;           /* 0x224 */
    float boardTimer;            /* 0x228 */
    u32 topScore;                /* 0x22c */
    u32 lastScore;               /* 0x230 */
    int boardMinDistance;        /* 0x234 */
    int boardState;              /* 0x238: 0 none, 1 coming, 3 leaving */
    AnimData boardData;          /* 0x23c */
    int boardBone;               /* 0x898: the bone "trSkel_body_board" */
    Matrix44 boardMatrix;        /* 0x89c: of that bone */
    bool boardReady;             /* 0x8dc: it has been chosen who is on the board */
    float boardTextHeight;       /* 0x8e0 */
    bool boardTopTried;          /* 0x8e4: it has been tried to show one of the best */
    bool boardShowsTop;          /* 0x8e5: ...and it is one; its sound is another */
    float boardWait;             /* 0x8e8: seconds since the last board */
    bool boardLeaveSoundPlayed;  /* 0x8ec */
    u32 boardCandidateScore;     /* 0x8f0 */
    Texture* nextScoreAvatar;    /* 0x8f4 */
    float resultsTime;           /* 0x8f8: seconds since the board with the results came */
    float unknown8fc;            /* 0x8fc */
    float creditsScroll;         /* 0x900: seconds of text that have gone by; 20 units each */
    float creditsTime;           /* 0x904: the same, but it goes on when the end is reached */
    float creditsEndTime;        /* 0x908 */
    bool creditsEnding;          /* 0x90c: the last line is on the screen */
    bool unknown90d;             /* 0x90d */
    UNKNOWN(0x90e, 0x914);
    bool unknown914;             /* 0x914 */
    int leaderboardEntries;      /* 0x918 */
    UNKNOWN(0x91c, 0x91d);
    bool resultsTouched;         /* 0x91d: a finger moves the list of results */
    float resultsLastScroll;     /* 0x920: the last one that was not too far */
    float resultsScroll;         /* 0x924 */
    float resultsTouchTime;      /* 0x928: when the list was last touched */
    bool resultsScrollBack;      /* 0x92c: the list moves by itself, to one end and back */
    float resultsStartTime;      /* 0x930: when the rows begin to appear */
    char nextScoreText[0x18];    /* 0x934: how much is missing; real length unknown */
    int unknown94c;              /* 0x94c */
    bool unknown950;             /* 0x950 */
    int resultsBestScore;        /* 0x954: of the player, before this run */
    bool facebookPermissions;    /* 0x958 */
    int unknown95c;              /* 0x95c */
    float unknown960;            /* 0x960 */
    UNKNOWN(0x964, 0x968);
    int unknown968;              /* 0x968 */
    UNKNOWN(0x96c, 0x2334);
    int unknown2334;             /* 0x2334: a place on the leaderboard */
    int leaderboardPosition;     /* 0x2338: of the next player to beat; below 0 when all are beaten */
    bool resultsNewBest;         /* 0x233c: the score is higher than any before */
    float resultsUpArrow;        /* 0x2340: how much the arrow above the list can be seen, 0 to 1 */
    float resultsDownArrow;      /* 0x2344: the same for the one below it */
    float resultsArrowPhase;     /* 0x2348 */
    UNKNOWN(0x234c, 0x2354);
    /* For each row of the list of results. The first ones also serve the board that shows the next score to beat. */
    float nameScroll[50];        /* 0x2354: a long name moves to the left and back */
    float scoreScroll[50];       /* 0x241c */
    bool nameScrollsLeft[50];    /* 0x24e4 */
    bool scoreScrollsLeft[50];   /* 0x2516 */
    float resultsScorePhase;     /* 0x2548 */
    int ticksSinceBubble;        /* 0x254c, from here: how many bubbles were collected without a pause */
    bool bubbleSequencePending;  /* 0x2550: enough of them; it is shown once the player stops collecting */
    u32 bubblesInRow;            /* 0x2554 */
    float bubbleSoundGain;       /* 0x2558 */
    bool unknown255c;            /* 0x255c, set until the first update */
    bool tutorialActive;         /* 0x255d */
    bool tutorialPrefabs;        /* 0x255e: tutorial prefabs are still being loaded */
    int tutorialStage;           /* 0x2560 */
    UNKNOWN(0x2564, 0x2568);
    bool unknown2568;            /* 0x2568 */
    int tutorialTriggerCount;    /* 0x256c */
    int tutorialPrefabCount;     /* 0x2570 */
    float unknown2574;           /* 0x2574: the ordinary camera is used while below 1 */
    bool tutorialDashAllowed;    /* 0x2578 */
    float unknown257c[3];        /* 0x257c */
    int confettiFrames[4];       /* 0x2588: -1 for one that is not shown */
    FVec3 confettiPositions[4];  /* 0x2598 */
    GenericModel* bounceBeamModel;     /* 0x25c8 */
    GenericModel* groundModel;         /* 0x25cc */
    GenericModel* pickupStarModel;     /* 0x25d0 */
    GenericModel* missileNoseModel;    /* 0x25d4 */
    GenericModel* facebookBoardModel;  /* 0x25d8 */
    GenericModel* gardensBoardModel;   /* 0x25dc */
    GenericModel* confettiModel;       /* 0x25e0 */
    GenericModel* unknownModel25e4;    /* 0x25e4 */
    Game* game;                  /* 0x25e8 */
    Player* player;              /* 0x25ec */
    Parallax* parallax;          /* 0x25f0 */
    Parallax* nextParallax;      /* 0x25f4 */
    PrimitiveBuffer* markerBuffer;  /* 0x25f8 */
    PrimitiveBuffer* boardBuffer;      /* 0x25fc */
    PrimitiveBuffer* creditsBuffer;    /* 0x2600 */
    PrimitiveBuffer* buffer2604;       /* 0x2604 */
    PrimitiveBuffer* buffer2608;       /* 0x2608 */
    UNKNOWN(0x260c, 0x2610);
    Prop* creditsScoreboard;     /* 0x2610 */
    BubbleSequence bubbleSequence;  /* 0x2614 */
    NegativitronTutorial negativitronTutorial;  /* 0x2648 */
    const AudioEffect* startTextEffect;  /* 0x267c: the sound that startTextSound plays for us */
    AudioSource* startTextSound; /* 0x2680: only ours while it plays startTextEffect */
    void* boardSound;            /* 0x2684, probably */
    Credits credits;             /* 0x2688 */
    bool creditsLoaded;          /* 0x2694 */
    int creditsLineCount;        /* 0x2698 */
    UNKNOWN(0x269c, 0x26a4);
    LeaderboardManager* leaderboards;  /* 0x26a4 */
    char markerText[0x14];  /* 0x26a8 */
    char boardScoreText[0x14];   /* 0x26bc */
    PrefabSequence sequence;     /* 0x26d0 */

    static PrefabQueue* g_pPrefabQueue;
    static PrefabQueueData g_prefabQueueData;
    static bool g_bHardMode;

    World(Game* game);
    ~World();

    static void LoadThemes(const char* path);
    static bool LoadCredits(const char* path, Credits& credits);
    void LoadTheme(int newTheme, bool headStart);
    void LoadPrefabSlot(int slot, bool async);
    void BeginThemeMusic();

    void AddRain(int count);
    void AddSpark(int count, const FVec3& position);
    void AddIntroSnow(int count);
    void AddBubbleSmoke(int count, const FVec3& position, const FVec3& velocity);
    void AddBubbleSmokeMedium(int count, const FVec3& position, const FVec3& velocity);
    void AddBubbleSmokeLarge(int count, const FVec3& position, const FVec3& velocity);
    void AddJetpackSmoke(const FVec3& position, const FVec3& velocity);
    void AddExplode(int count, const FVec3& position, const FVec3& velocity);
    void AddVehicleExplode(int count, const FVec3& position, const FVec3& velocity);
    bool AddConfetti(FVec3 position);
    void UpdateConfetti(float distance);
    void RenderConfetti();

    void UseContinue(bool unused);
    void ResetWorldAfterDeath();
    int GetMostSuitablePrefabByPos(float x);
    void ResetWorldFromOptions();
    void InitHeadStart(int themes);
    void InitJetpack();
    void UpgradeAllBubbles();
    bool PropExistsInQueue(int type, bool visibleOnly);
    void SetElectricDisabled(bool disabled);
    bool IsElectricDisabled();
    PrefabSlot& GetCurrentSlot() { return slots[currentSlot]; }
    void DisableDangers();

    void ChooseBoard(int index);
    float Update(float deltaTime);
    void UpdateCamera(float deltaTime);
    void UpdateCameraPickupPause(float deltaTime);
    void UpdateBubbleSequence(float deltaTime);
    void UpdateProps(float deltaTime, float a, float b, float c, float d, u32& outBubbles, u32& outScore);
    float CollideVertical(float x, float top, float bottom, int& outSurface, float& outSlope);
    float CollideHorizontal(float fromX, float toX, float y, int& outSurface);
    float CollideProps(const FVec2& from, const FVec2& to, Prop*& outProp, BoxIntersection* outIntersection, bool unknown,
                       u32 flags);
    void StopPropAudio();
    /** Moves the level, and with it Sackboy, who is always in the same place. */
    void Nudge(float distance) { nudge += distance; }
    void StartBubbleSequence(int bubbles);
    void CleanUpBubbleSequence();
    void CheckParallaxTextures();

    void SetCreditsScoreboard(Prop* scoreboard);
    void SetTutorialActive(bool active);
    void TutorialTrigger();
    void ResetTutorialTrigger();
    void SetTutorialDashAllowed(bool allowed);
    bool GetTutorialDashAllowed();
    void ResetTutorial();
    void ResetNegitivitronTutorial();
    void SetGameStartCamera(const FVec3& position, const FVec3& focus);

    void SetLeaderboardNeedsUpdating();
    void FacebookLogout();
    bool FacebookHasConnection();
    bool FacebookHasPermissions();
    int GetCurrentLeaderboardPosition();

    void StopStartTextSound();
    void Render(float deltaTime);
    void RenderAlpha(float deltaTime);
    void RenderAfterCopy(float deltaTime);
    void RenderBubbleSequence();
    void RenderCredits(float deltaTime);
    void RenderDebug(PrimitiveBuffer* buffer, bool all);
    void RenderNegitivitronTutorial(float deltaTime);
    void RenderNextLeaderboardScore(float x, float y);
    void RenderPickupEffect(float deltaTime);
    void RenderResults(float deltaTime);
    void RenderShadowBuffer();
};
