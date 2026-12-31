#pragma once
#include "Game.h"
#include "types.h"

class PrimitiveBuffer;

/** The messages that slide in at the top of the screen, for example for a finished mission. */
class ToolTipManager {
public:
    enum { MAX_TIPS = 8 };

    struct Tip {
        int icon;              /* 0x0, -1 for none */
        char text[0x80];       /* 0x4 */
        int sound;             /* 0x84, AudioFX::ID or -1 */
        bool twoLines;         /* 0x88 */
    };

    float time;                /* 0x0, probably: seconds the current tip has been shown */
    int unknown4;              /* 0x4 */
    Tip tips[MAX_TIPS];        /* 0x8 */
    int first;                 /* 0x468 */
    int count;                 /* 0x46c */

    void Flush();
    void AddTip(const char* text, int icon, AudioFX::ID sound);
    void Update(float deltaTime);
    void Render(PrimitiveBuffer* buffer);
};
