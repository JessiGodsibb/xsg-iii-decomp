/*
 * OV02 original TU 75: 0x00aa6348..0x00aa6518 (4 functions)
 */
#include "common.h"
#include "ov02/tu071.h"

typedef int s32;

typedef struct BattleStats BattleStats;

float xglCameraGetDefaultScale(void);
void func_00A9F6D0(void *record, float scale);

void func_00AA6348(BattleActor *actor) {
    BattleUnitSide *owner;

    owner = actor->battleUnit;
    if (owner == 0) {
        return;
    }
    if (owner->motionActor == 0) {
        return;
    }
    func_00A9F6D0(actor->stateBlock, xglCameraGetDefaultScale());
}

void unitSetCommandUnitIndex();

void battleActorStoreAndRefresh(BattleActor *actor, s32 storedValue) {
    actor->unitIndex = storedValue;
    unitSetCommandUnitIndex(actor, storedValue);
}

void battleStatsAddClamped38(BattleActor *actor, s32 delta) {
    BattleUnitSide *owner;
    BattleStats *afterAddStats;
    BattleStats *beforeAddStats;
    BattleStats *capCompareStats;
    BattleStats *clampCheck;
    BattleStats *amountStats;
    BattleStats *clampedStats;
    BattleStats *capValueStats;
    BattleStats *clampTarget;

    owner = actor->battleUnit;
    afterAddStats = 0;
    if (owner != 0) {
        afterAddStats = owner->stats;
    }
    beforeAddStats = 0;
    if (owner != 0) {
        beforeAddStats = owner->stats;
    }
    clampCheck = 0;
    afterAddStats->currentAmount = beforeAddStats->currentAmount + delta;
    if (owner != 0) {
        clampCheck = owner->stats;
    }
    if (clampCheck->currentAmount < 0) {
        clampTarget = 0;
        if (owner != 0) {
            clampTarget = owner->stats;
        }
        clampTarget->currentAmount = 0;
        return;
    }
    capCompareStats = 0;
    if (owner != 0) {
        capCompareStats = owner->stats;
    }
    amountStats = 0;
    if (owner != 0) {
        amountStats = owner->stats;
    }
    if (capCompareStats->currentCap < amountStats->currentAmount) {
        clampedStats = 0;
        if (owner != 0) {
            clampedStats = owner->stats;
        }
        capValueStats = 0;
        if (owner != 0) {
            capValueStats = owner->stats;
        }
        clampedStats->currentAmount = capValueStats->currentCap;
    }
}

void battleSecondaryAddClamped(BattleActor *actor, s32 delta) {
    BattleUnitSide *owner;
    BattleStats *afterAddStats;
    BattleStats *beforeAddStats;
    BattleStats *capCompareStats;
    BattleStats *clampCheck;
    BattleStats *amountStats;
    BattleStats *clampedStats;
    BattleStats *capValueStats;
    BattleStats *clampTarget;

    owner = actor->battleUnit;
    afterAddStats = 0;
    if (owner != 0) {
        afterAddStats = owner->stats;
    }
    beforeAddStats = 0;
    if (owner != 0) {
        beforeAddStats = owner->stats;
    }
    clampCheck = 0;
    afterAddStats->secondaryAmount = beforeAddStats->secondaryAmount + delta;
    if (owner != 0) {
        clampCheck = owner->stats;
    }
    if (clampCheck->secondaryAmount < 0) {
        clampTarget = 0;
        if (owner != 0) {
            clampTarget = owner->stats;
        }
        clampTarget->secondaryAmount = 0;
        return;
    }
    capCompareStats = 0;
    if (owner != 0) {
        capCompareStats = owner->stats;
    }
    amountStats = 0;
    if (owner != 0) {
        amountStats = owner->stats;
    }
    if (capCompareStats->secondaryCap < amountStats->secondaryAmount) {
        clampedStats = 0;
        if (owner != 0) {
            clampedStats = owner->stats;
        }
        capValueStats = 0;
        if (owner != 0) {
            capValueStats = owner->stats;
        }
        clampedStats->secondaryAmount = capValueStats->secondaryCap;
    }
}
