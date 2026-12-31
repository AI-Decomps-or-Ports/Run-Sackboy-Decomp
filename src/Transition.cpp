#include "AppMain.h"

namespace AppMain {

/** Fades the current screen out. */
void StartTransition() {
    if (!(g_bInTransition | g_bEnterTransition)) {
        g_transitionTicks = 0.0f;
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

}  // namespace AppMain
