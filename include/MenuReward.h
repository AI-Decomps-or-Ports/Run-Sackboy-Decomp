#pragma once
#include "MenuParts.h"

namespace Menu {

/** Shows what the player has won. Only the members that other pages set are known here. */
struct RewardPage : Page {
    UNKNOWN(0x44, 0xc8);
    int unknownC8;               /* 0xc8 */
    UNKNOWN(0xcc, 0x24c);
    int unknown24c;              /* 0x24c */
    int bubbles;                 /* 0x250 */
    UNKNOWN(0x254, 0x42c);

    RewardPage();
    virtual void OnBeginEnter();
    virtual void OnBeginExit();
    virtual void OnFinishExit();
    virtual int OnUpdate(float deltaTime);
    virtual void OnRelease(Widget* widget);
};

/** A picture that flickers between two images behind a prize. */
struct GlowAnim {
    Widget* widget;              /* 0x0 */
    int unknown4;                /* 0x4 */
    int unknown8;                /* 0x8 */
    float unknownC;              /* 0xc */
    int frame;                   /* 0x10 */
    Widget* shadeImage;          /* 0x14: darkens the page behind the dialog; only the last glow of a page has it */

    GlowAnim() : widget(0), unknown4(0), unknown8(0), unknownC(1.0f), frame(0) {}
};

}
