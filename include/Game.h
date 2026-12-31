#pragma once
#include "types.h"

class Prop;
struct CommerceConfig;
namespace AudioFX { enum ID { ID_0 }; }

struct World {
    UNKNOWN(0x0, 0x34);
    bool missionConfettiActive;  /* 0x34 */
    UNKNOWN(0x35, 0x2560);
    int tutorialStage;           /* 0x2560 */
    UNKNOWN(0x2564, 0x256c);
    int tutorialTriggerCount;    /* 0x256c */

    void SetCreditsScoreboard(Prop* scoreboard);
    void SetTutorialActive(bool active);
    void TutorialTrigger();
    void ResetTutorialTrigger();
    void SetTutorialDashAllowed(bool allowed);
    bool GetTutorialDashAllowed();
    void ResetWorldFromOptions();
};

struct Game {
    UNKNOWN(0x0, 0x25);
    bool creditsActive;          /* 0x25 */
    bool paused;                 /* 0x26 */
    UNKNOWN(0x27, 0x2d);
    bool specialActive[7];       /* 0x2d, boosts chosen for the next run; length probably 7 */
    bool canHeadStart;           /* 0x34 */
    UNKNOWN(0x35, 0x288);
    int allowSaveMeHeartAdverts; /* 0x288, from the game configuration */
    char commerceConfig[0x20];   /* 0x28c, a CommerceConfig; real size unknown */
    int specialPrice[1];         /* 0x2ac, real length unknown */
    UNKNOWN(0x2b0, 0x3b0);
    World* world;                /* 0x3b0 */
    UNKNOWN(0x3b4, 0x3f4);
    int continuesUsed;           /* 0x3f4, a continue costs one Save-Me Heart more than this */

    void SetPaused(bool pause, bool unknown);
    void EndRun();
    void AddSpecialStatThroughImage(int image);
    void SetSpecialActive(int special, bool active);
    void AddToolTip(const char* text, int icon, AudioFX::ID sound);
};
