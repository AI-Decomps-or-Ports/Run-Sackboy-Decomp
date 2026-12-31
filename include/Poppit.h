#pragma once
#include "types.h"

class PrimitiveBuffer;

namespace Menu {
/** The panel ("Poppit") behind the shop and the confirmation pages. It glides from place to place. */
struct Poppit {
    int image;                   /* 0x0: 4 the normal one, 14 a golden one */
    bool visible;                /* 0x4 */
    float moveTime;              /* 0x8 */
    float fade;                  /* 0xc */
    float shown;                 /* 0x10: 0 hidden, 1 at its place */
    FVec2 position, size;        /* 0x14 */
    FVec2 targetPosition, targetSize;   /* 0x24 */
    FVec2 hiddenPosition, hiddenSize;   /* 0x34: where it comes from */
    FVec2 movePosition, moveSize;       /* 0x44: what is left to go */

    Poppit(FVec2 position, FVec2 size, FVec2 targetPosition, FVec2 targetSize)
        : visible(false), moveTime(0), fade(1.0f), shown(0), position(position), size(size),
          targetPosition(targetPosition), targetSize(targetSize), hiddenPosition(0, 0), hiddenSize(0, 0) {
        SetMove();
        image = 4;
    }
    void SetMove() {
        movePosition = targetPosition - position;
        moveSize = targetSize - size;
    }
    void Render(PrimitiveBuffer* buffer);
    /** Glides on for 0.2 seconds, and comes or goes in 0.6. */
    void Update(float deltaTime) {
        moveTime += deltaTime;
        fade += deltaTime;
        if (moveTime > 0.2f)
            moveTime = 0.2f;
        if (fade > 0.6f)
            fade = 0.6f;
        float left = 1.0f - moveTime / 0.2f;
        position = targetPosition - movePosition * left;
        size = targetSize - moveSize * left;
        shown = fade / 0.6f;
        if (!visible) {
            shown = 1.0f - shown;
            if (shown <= 0.0f)
                image = 4;
        }
    }
    /** Where it is while it comes or goes. */
    void GetPlace(FVec2& outCentre, FVec2& outSize) const {
        float hidden = 1.0f - shown;
        FVec2 place = position + (hiddenPosition - position) * hidden;
        FVec2 extent = size + (hiddenSize - size) * hidden;
        outCentre = FVec2(place.x + extent.x * 0.5f, place.y + extent.y * 0.5f);
        outSize = extent;
    }
    void SetVisible(bool show) {
        if (visible != show) {
            visible = show;
            fade = 1.0f - fade;
        }
    }
    /** Puts it somewhere at once, and lets it go back there when it is hidden. */
    void Place(const FVec2& newPosition, const FVec2& newSize) {
        position = newPosition;
        size = newSize;
        hiddenPosition = newPosition;
        hiddenSize = newSize;
    }
    void MoveTo(const FVec2& newPosition, const FVec2& newSize) {
        moveTime = 0;
        targetPosition = newPosition;
        targetSize = newSize;
        movePosition = targetPosition - position;
        moveSize = targetSize - size;
    }
};
}
