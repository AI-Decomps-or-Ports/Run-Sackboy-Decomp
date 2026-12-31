#pragma once
#include "MenuParts.h"

namespace Menu {

/** A question or an announcement over any page: rate the game, Facebook, restore purchases and the like. */
struct NagPage : Page {
    UNKNOWN(0x44, 0x70);
    bool active;                 /* 0x70 */

    NagPage();
    virtual void OnBeginEnter();
    virtual int OnUpdate(float deltaTime);
    virtual void OnRelease(Widget* widget);
    void Setup(int kind, int titleId, int textId, int buttonCount, bool unknown5, int firstButtonId, Hud::Image firstImage,
               int secondButtonId, Hud::Image secondImage, float delay);
};

}
