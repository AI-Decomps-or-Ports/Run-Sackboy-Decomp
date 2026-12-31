#pragma once
#include <stdio.h>

#include "Game.h"
#include "types.h"

class PrimitiveBuffer;

/** The messages that slide in at the top of the screen, for example for a finished mission. They wait for each other. */
class ToolTipManager {
public:
    enum { MAX_TIPS = 8, TEXT_SIZE = 0x80 };

    struct Tip {
        int sound;             /* 0x0, AudioFX::ID, or -1 for none or already played */
        char text[TEXT_SIZE];  /* 0x4 */
        int pictures;          /* 0x84: 1 to 3 small pictures beside the text, or -1; probably the finished missions */
        bool twoLines;         /* 0x88 */

        Tip(const char* newText = 0, int newPictures = -1, int newSound = -1) {
            pictures = newPictures;
            sound = newSound;
            text[0] = 0;
            if (newText)
                snprintf(text, TEXT_SIZE, "%s", newText);
            twoLines = false;
            u32 i = 0;
            while (i < TEXT_SIZE && text[i])
                if (text[i++] == '\n') {
                    twoLines = true;
                    break;
                }
        }
    };

    const char* text;          /* 0x0: of the tip on the screen, or null */
    float time;                /* 0x4: seconds that it has been shown */
    Tip tips[MAX_TIPS];        /* 0x8: used in turn */
    int first;                 /* 0x468: the tip on the screen */
    int next;                  /* 0x46c: where the next new one goes */

    ToolTipManager() : text(0), time(0.0f), first(0), next(0) {}
    void Flush();
    void AddTip(const char* text, int pictures, AudioFX::ID sound);
    void Update(float deltaTime);
    void Render(PrimitiveBuffer* buffer);
};
