#include "AppMain.h"

namespace AppMain {

/* The group of special stickers that the player last found one of, and the one last finished. */
static int s_latestGroupCollected;
static int s_latestGroupCompleted;

void SetLatestSpecialStickerGroupCollected(int group) { s_latestGroupCollected = group; }
int GetLatestSpecialStickerGroupCollected() { return s_latestGroupCollected; }
void SetLatestSpecialStickerGroupCompleted(int group) { s_latestGroupCompleted = group; }
int GetLatestSpecialStickerGroupCompleted() { return s_latestGroupCompleted; }

}  // namespace AppMain
