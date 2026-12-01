/*
 * OV02 original TU 75: 0x00aa6348..0x00aa6518 (4 functions)
 */
#include "common.h"
#include "ov02/tu071.h"

typedef int s32;

float xglCameraGetDefaultScale(void);

void func_00AA6348(BattleActor *actor) {
    BattleUnitSide *owner;

    owner = actor->battleUnit;
    if (owner == 0) {
        return;
    }
    if (owner->motionActor == 0) {
        return;
    }
    moveScriptAdvance(&actor->moveScript, xglCameraGetDefaultScale());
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
    afterAddStats->hp = beforeAddStats->hp + delta;
    if (owner != 0) {
        clampCheck = owner->stats;
    }
    if (clampCheck->hp < 0) {
        clampTarget = 0;
        if (owner != 0) {
            clampTarget = owner->stats;
        }
        clampTarget->hp = 0;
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
    if (capCompareStats->maxHp < amountStats->hp) {
        clampedStats = 0;
        if (owner != 0) {
            clampedStats = owner->stats;
        }
        capValueStats = 0;
        if (owner != 0) {
            capValueStats = owner->stats;
        }
        clampedStats->hp = capValueStats->maxHp;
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
    afterAddStats->ep = beforeAddStats->ep + delta;
    if (owner != 0) {
        clampCheck = owner->stats;
    }
    if (clampCheck->ep < 0) {
        clampTarget = 0;
        if (owner != 0) {
            clampTarget = owner->stats;
        }
        clampTarget->ep = 0;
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
    if (capCompareStats->maxEp < amountStats->ep) {
        clampedStats = 0;
        if (owner != 0) {
            clampedStats = owner->stats;
        }
        capValueStats = 0;
        if (owner != 0) {
            capValueStats = owner->stats;
        }
        clampedStats->ep = capValueStats->maxEp;
    }
}
