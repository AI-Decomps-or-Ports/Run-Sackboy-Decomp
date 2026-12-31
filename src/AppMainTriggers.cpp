/* AppMain: what the menu asks the main menu's scene and the run to do. */
#include "AppMain.h"
#include "Player.h"

namespace AppMain {

void TriggerCostumeNewBody() {
    if (g_pFrontEnd)
        g_pFrontEnd->costumeNewBody = true;
}

void TriggerCostumeNewHead() {
    if (g_pFrontEnd)
        g_pFrontEnd->costumeNewHead = true;
}

void TriggerCostumeNewLegs() {
    if (g_pFrontEnd)
        g_pFrontEnd->costumeNewLegs = true;
}

void TriggerCostumeReset() {
    if (g_pFrontEnd)
        g_pFrontEnd->costumeReset = true;
}

void TriggerPurchaseSucceeded() {
    if (g_pFrontEnd)
        g_pFrontEnd->purchaseSucceeded = true;
}

void TriggerPurchaseNewCostume() {
    if (g_pFrontEnd)
        g_pFrontEnd->purchaseNewCostume = true;
}

void TriggerPurchaseFailed() {
    if (g_pFrontEnd)
        g_pFrontEnd->purchaseFailed = true;
}

void TriggerMoveToBubbles() {
    if (g_pFrontEnd)
        g_pFrontEnd->moveToBubbles = true;
}

void TriggerMoveToHearts() {
    if (g_pFrontEnd)
        g_pFrontEnd->moveToHearts = true;
}

void TriggerUpgradeMagnet() {
    if (g_pFrontEnd)
        g_pFrontEnd->upgradeMagnet = true;
}

void TriggerUpgradeGlider() {
    if (g_pFrontEnd)
        g_pFrontEnd->upgradeGlider = true;
}

void TriggerUpgradeJetpack() {
    if (g_pFrontEnd)
        g_pFrontEnd->upgradeJetpack = true;
}

void TriggerUpgradeOn(Upgradable upgrade, bool unknown) {
    if (g_pFrontEnd)
        g_pFrontEnd->TriggerUpgradeOn(upgrade, unknown);
}

int GetChestAnimState() {
    if (g_pFrontEnd)
        return g_pFrontEnd->chestAnimState;
    return -1;
}

void SetUsedContinue(bool used) { g_pGame->world->player->data.usedContinue = used; }

void SetPickupLastPosX(float x) {
    if (g_pGame)
        g_pGame->world->pickupLastPosX = x;
}

bool PropExistsInQueue(int prop, bool unknown) {
    if (g_pGame)
        return g_pGame->world->PropExistsInQueue(prop, unknown);
    return false;
}

float GetCameraY() {
    if (g_pGame && g_pGame->world)
        return g_pGame->world->cameraHeight;
    return 0.0f;
}

void AddConfetti(FVec3 position) {
    if (g_pGame && g_pGame->world)
        g_pGame->world->AddConfetti(position);
}

static inline float LimitToOne(float x) { return x > 1.0f ? 1.0f : x; }

/** Chance of a pickup at a place, from 0 to 1. It grows with the length of the run. */
float GetPickupProbBubble(float x) {
    if (!g_pGame || x - g_pGame->world->pickupLastPosX < g_pGame->config.pickupPromoteDistance)
        return 0.0f;
    float level = 0.0f;
    float probability = g_pGame->config.pickupPromoteDefault + g_pGame->config.pickupPromoteScalarPerLevel * level *
                        LimitToOne(g_pGame->runTime / g_pGame->config.pickupPromoteDuration);
    if (probability > 1.0f)
        probability = 1.0f;
    return probability;
}

/** Chance of a prize bubble, from 0 to 1. Those who own the Santa costume get twice as many. */
float GetGoodyProbBubble() {
    if (!g_pGame)
        return 0.0f;
    float level = g_pGame->specialActive[SPECIAL_MORE_PRIZES] ? 1.0f : 0.0f;
    float probability = g_pGame->config.goodyPromoteDefault + g_pGame->config.goodyPromoteScalarPerLevel * level *
                        LimitToOne(g_pGame->runTime / g_pGame->config.goodyPromoteDuration);
    if (g_playerState.purchases & PURCHASE_SANTA_COSTUME)
        probability += probability;
    if (probability > 1.0f)
        probability = 1.0f;
    return probability;
}

float GetUpgradeProbBubble() {
    if (!g_pGame)
        return 0.0f;
    return g_pGame->specialActive[SPECIAL_BLUE_BUBBLES] ? 1.0f : 0.0f;
}

float GetPickupTime(int pickup, int level) {
    if (g_pGame)
        return g_pGame->config.pickupTime[pickup][level];
    return 0.0f;
}

/* ORIGINAL BEHAVIOR: these two, and GetBoostUp, are leftovers of the developers' cheats. */
void SetMaxSpeed() {
    g_bMaxSpeed = true;
    g_bHalfSpeed = false;
}

void SetHalfSpeed() {
    g_bMaxSpeed = false;
    g_bHalfSpeed = true;
}

bool GetBoostUp() {
    if (g_bBoostUp) {
        g_bBoostUp = false;
        return true;
    }
    return false;
}

float GetCurrentPrefabPosX() { return g_pGame->world->slots[g_pGame->world->currentSlot].x; }
int GetCurrentPrefabGroupIdx() { return g_pGame->world->slots[g_pGame->world->currentSlot].groupIndex; }
int GetCurrentPrefabIdx() { return g_pGame->world->slots[g_pGame->world->currentSlot].prefabIndex; }
int GetNextPrefabGroupIdx() { return g_pGame->world->slots[(g_pGame->world->currentSlot + 1) % 4].groupIndex; }
int GetNextPrefabIdx() { return g_pGame->world->slots[(g_pGame->world->currentSlot + 1) % 4].prefabIndex; }

/** Whether the player has enough Save-Me Hearts: one for the first continue of a run, two for the second... */
bool CanContinue() { return g_playerState.hearts >= (u32)(g_pGame->continuesUsed + 1); }

int GetNumDigits(int number) {
    int digits = 1;
    while (number >= 10) {
        number /= 10;
        digits++;
    }
    return digits;
}

int GetNumStickersNotUnlocked() {
    int count = 0;
    for (int i = 0; i < 64; i++)
        if (!g_playerState.HasSticker(i))
            count++;
    return count;
}

void SetCostumeBragStatus(int costume) {
    g_playerState.costumeBragged[costume] = true;
    g_playerState.dirty = true;
    g_playerState.SaveState();
}

/** Bubbles to skip a mission; each skip makes the next one dearer. */
int CalcSkipCost() {
    if (!g_pGame)
        return 1000;
    u32 cost = g_pGame->commerce.skipCostInitial + g_playerState.skipCount * g_pGame->commerce.skipCostStep;
    if (cost > (u32)g_pGame->commerce.skipCostMax)
        cost = g_pGame->commerce.skipCostMax;
    return cost;
}

}  // namespace AppMain
