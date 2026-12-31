#include <GLES2/gl2.h>

#include "AppMain.h"
#include "PrimitiveBuffer.h"

namespace AppMain {
bool g_bEnterTransition, g_bInTransition;
float g_transitionPos;
int g_transitionTicks;

/** Fades the current screen out. */
void StartTransition() {
    if (!(g_bInTransition | g_bEnterTransition)) {
        g_transitionTicks = 0;
        g_bEnterTransition = true;
        g_bInTransition = false;
    }
}

void EndTransition() {
    g_bEnterTransition = false;
    g_bInTransition = false;
}

/** Jumps to one end of the transition: covered or not. */
void ForceTransition(bool covered) {
    g_bEnterTransition = false;
    g_bInTransition = covered;
    g_transitionPos = covered ? 1.0f : 0.0f;
}

bool TransitionFinished() { return !(g_bEnterTransition | g_bInTransition) && !(g_transitionPos > 0.0f); }

bool IsEnteringTransition() { return g_bEnterTransition; }
bool IsInTransition() { return g_bInTransition; }
int GetTransitionTicks() { return g_transitionTicks; }

/** Moves the transition on by a frame. */
void UpdateTransition() {
    if (g_bEnterTransition) {
        g_transitionPos += 0.05f;
        if (g_transitionPos > 1.0f) {
            g_transitionPos = 1.0f;
            g_bEnterTransition = false;
            g_bInTransition = true;
        }
    } else if (g_bInTransition) {
        g_transitionTicks++;
    } else {
        g_transitionPos -= 0.05f;
        if (g_transitionPos < 0.0f)
            g_transitionPos = 0.0f;
    }
}

/** Makes the screen lighter, up to white. */
void RenderTransition(PrimitiveBuffer* buffer) {
    if (g_transitionPos <= 0.0f)
        return;
    glDisable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    buffer->SetTexture(0);
    buffer->SetBlendMode(PrimitiveBuffer::BLEND_ADD);
    u32 light = (u32)(g_transitionPos * 255.0f);
    if (light > 255)
        light = 255;
    u32 colour = light | light << 8 | light << 16 | 0xff000000;
    buffer->AddQuad(FVec2(GetLogicalWidth(), GetLogicalHeight()), FVec2(0.0f, GetLogicalHeight()), FVec2(0.0f, 0.0f),
                    FVec2(GetLogicalWidth(), 0.0f), colour, colour, colour, colour);
}

}  // namespace AppMain
