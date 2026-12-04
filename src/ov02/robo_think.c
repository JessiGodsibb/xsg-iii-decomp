/*
 * Original TU 94: 0x00ab3200..0x00ab4ab8 (29 functions)
 */
#include "common.h"
#include "ov02/robo.h"
#include "ov02/battle_data_records.h"
#include "ov02/battle_inventory.h"
#include "ov02/battle_stat_flags.h"
#include "ov02/command_usable.h"
#include "main/assert_fail.h"
#include "ov02/kmisc.h"
#include "ov02/robo_battle.h"
#include "ov02/robo_cmd.h"

typedef int s32;
typedef unsigned char u8;
typedef float f32;
typedef unsigned int u32;
typedef short s16;

/* The hp percent scale: hp * 100 / maxHp (the hit threshold uses 100 - percent as the rest). */
#define ROBO_HP_PERCENT_FULL 0x64

s32 func_00AAB628();
extern s32 D_00AB81F8;
extern s32 D_00ABB9B0;
s32 sbNativeOwnerAdd(s32 *, s32 *);

/* Initializes the robo state table. */
void roboStateTableInit(void) {
    func_00AAB628();
}

/* Registers the robo native owner. */
void sbRegisterNativeOwner(void) {
    sbNativeOwnerAdd(&D_00ABB9B0, &D_00AB81F8);
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB3240);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB32C0);

/* Does nothing. */
void roboNoOp(void) {

}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB34E8);

s32 func_00AB34E8();

/* Starts a command with the flag set. */
s32 roboStartCommandFlagged(s32 actorId, s32 targetId, s32 commandValue) {
    return func_00AB34E8(actorId, 1, targetId, commandValue);
}

/* Starts a command with the flag clear. */
s32 roboStartCommandPlain(s32 actorId, s32 targetId, s32 commandValue) {
    return func_00AB34E8(actorId, 0, targetId, commandValue);
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB3618);

extern unsigned char gRoboThinkSourceFile[];

/* The hp of the left unit minus the hp of the right unit (a side without stats counts as 0 hp). */
s32 roboPairStatDelta(s32 *leftId, s32 *rightId) {
    BattleActor *leftUnit;
    BattleActor *rightUnit;
    BattleUnitSide *rightSide;
    BattleUnitSide *leftSide;
    BattleStats *leftStats;
    BattleStats *rightStats;

    leftUnit = roboBattleUnitGet(*leftId, gRoboThinkSourceFile, 0x15B);
    rightUnit = roboBattleUnitGet(*rightId, gRoboThinkSourceFile, 0x15C);
    rightStats = 0;
    leftSide = leftUnit->battleUnit;
    leftStats = 0;
    if (leftSide != 0) {
        leftStats = leftSide->stats;
    }
    rightSide = rightUnit->battleUnit;
    if (rightSide != 0) {
        rightStats = rightSide->stats;
    }
    return leftStats->hp - rightStats->hp;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB3780);

/* The combat command of statId when the unit can use that stat and the item count is positive, else 0. */
CombatCommand *roboUnitOwnedStat(BattleActor *roboActor, s32 statId) {
    s32 isUsable;
    CombatCommand *ownedStat;

    isUsable = unitStatUsable(roboActor->battleUnit, statId);
    ownedStat = battleSlotGet(statId);
    if ((isUsable != 0) && (battleItemCountGet(statId) > 0)) {
        return ownedStat;
    }
    return 0;
}

extern s32 gRoboStatIds[];

/* The OR of the stat ids (gRoboStatIds, six of them) that the unit's calcStatGet reports as set. */
s32 roboUnitOwnedStatMask(BattleActor *roboActor) {
    s32 statIdIndex;
    s32 ownedStatMask;
    s32 *statIdCursor;

    statIdCursor = gRoboStatIds;
    ownedStatMask = 0;
    for (statIdIndex = 0; statIdIndex < 6; statIdIndex++) {
        if (calcStatGet(roboActor->battleUnit, 0, *statIdCursor) != 0) {
            ownedStatMask |= *statIdCursor;
        }
        statIdCursor += 1;
    }
    return ownedStatMask;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB3948);

s32 func_00AB3A30();
s32 func_00AB3CC8();

/* Starts the action for actorId: modes 0 and 1 through func_00AB3A30, any other mode through func_00AB3CC8. */
void roboStartModeAction(s32 actorId, s32 actionMode) {
    if (actionMode == 0) {
        func_00AB3A30(actorId, actionMode);
        return;
    }
    if (actionMode == 1) {
        func_00AB3A30(actorId, actionMode);
        return;
    }
    func_00AB3CC8(actorId);
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB3A30);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB3BE0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB3CC8);

extern unsigned char gRoboHitThresholdMessage[];

/* Interpolates the hit threshold for the unit's hp percent (hp * 100 / maxHp) and writes the threshold
 * and the percent through the out parameters; a failed interpolation reports a message instead. */
void roboUnitCalcHitThreshold(BattleActor *roboActor, const ScalarKey *keys, s32 keyCount, s32 *thresholdOut,
                              s32 *percentOut) {
    f32 hitThreshold;
    BattleStats *ownerStats;
    BattleStats *ownerBase;
    s32 percent;
    s32 divisor;
    s32 scaledTotal;
    s32 hitThresholdInt;
    BattleUnitSide *owner;

    ownerStats = 0;
    owner = roboActor->battleUnit;
    if (owner != 0) {
        ownerStats = owner->stats;
    }
    ownerBase = 0;
    scaledTotal = ownerStats->hp * ROBO_HP_PERCENT_FULL;
    if (owner != 0) {
        ownerBase = owner->stats;
    }
    divisor = ownerBase->maxHp;
    percent = scaledTotal / divisor;
    if (scalarKeysInterpolate(keys, keyCount, &hitThreshold, (ROBO_HP_PERCENT_FULL - percent)) == 0) {
        func_001936F0(gRoboThinkSourceFile, 0x253, gRoboHitThresholdMessage, roboActor->messageParam);
        return;
    }
    hitThresholdInt = (s32) hitThreshold;
    *thresholdOut = hitThresholdInt;
    *percentOut = percent;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB3FE0);

/* Walks the stat id list and applies the first stat the unit owns to the target: queues the pair and
 * restarts the queue with command value 0x12 (the original's id). */
void roboUnitApplyFirstOwned(BattleActor *roboActor, s32 targetId, s32 *statIdList, s32 statIdCount) {
    s32 *statIdCursor;
    s32 statIdIndex;
    s32 hasMore;
    s32 statId;
    s32 targetSlot;

    statIdCursor = statIdList;
    statIdIndex = 0;
    for (;;) {
        hasMore = statIdIndex < statIdCount;
        statIdIndex += 1;
        if (hasMore == 0) {
            break;
        }
        statId = *statIdCursor;
        statIdCursor += 1;
        if (roboUnitOwnedStat(roboActor, statId) != 0) {
            targetSlot = roboBattleUnitSlot((BattleActor *) targetId);
            queueSetPair(roboActor, statId, targetSlot);
            queueRestartWithValue(roboActor, 0x12);
            break;
        }
    }
}

extern s32 gRoboOwnedStatIdsA[];
extern s32 gRoboOwnedStatIdsB[];
extern unsigned char gRoboRollMessage[];
s32 func_00AB3240();
s32 func_00AB3FE0();
u32 xglSRand();

/* Hit roll: when the roll under the threshold hits, applies stat set A if hpPercent >= limit, else set B.
 * limit is 0x2D plus a roll of 0 to 9 (kept: the 0x2D base is the original's). The condition below keeps the
 * original's evaluation order, which decides the emitted code. */
void roboUnitRollAction(BattleActor *roboActor, s32 targetId, s32 actionMode) {
    s32 hitThreshold;
    s32 hpPercent;
    s32 isHit;
    s32 limit;
    u32 hitRoll;
    u32 limitRoll;
    u32 hitRollPercent;

    if ((queueIsEmpty(roboActor) != 0) && (func_00AB3FE0(roboActor, targetId, actionMode, &hitThreshold, &hpPercent) >= 2) && (func_00AB3240(gRoboThinkSourceFile, 0x299, gRoboRollMessage, hitThreshold, hpPercent), hitRoll = xglSRand(), hitRollPercent = hitRoll % 100U, isHit = (s32) hitRollPercent < hitThreshold, (isHit != 0))) {
        limitRoll = xglSRand();
        limit = (limitRoll % 10U) + 0x2D;
        if (hpPercent >= limit) {
            roboUnitApplyFirstOwned(roboActor, (s32) roboActor, gRoboOwnedStatIdsA, 2);
            return;
        }
        roboUnitApplyFirstOwned(roboActor, (s32) roboActor, gRoboOwnedStatIdsB, 2);
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB42C0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB44D8);

s32 roboParamCanStartMode(BattleActor *actor, s32 modeNumber);
s32 roboModeIsActive(void *, s16);

/* Despite the name, this reads the unit's mode fields (BattleStats modeNumber and activeMode): while activeMode is 0 it
 * may queue command modeNumber + 0xB (chance percent), otherwise, if roboModeIsActive accepts activeMode, activeMode + 0xE. */
void roboUnitTickStatusEffects(BattleActor *roboActor, s32 chance)
{
    BattleUnitSide *startSide;
    BattleUnitSide *activeSide;
    BattleUnitSide *unitSide;
    BattleStats *modeStats;
    BattleStats *activeCheckStats;
    BattleStats *modeCheckStats;
    BattleStats *activeStats;
    BattleStats *startEntryStats;
    BattleStats *activeEntryStats;

    if (!(queueIsEmpty(roboActor) != 0))
    {
        return;
    }
    unitSide = roboActor->battleUnit;
    modeStats = 0;
    if (unitSide != 0)
    {
        modeStats = unitSide->stats;
    }
    if ((modeStats->modeNumber) != 0)
    {
        activeCheckStats = 0;
        if (unitSide != 0)
        {
            activeCheckStats = unitSide->stats;
        }
        if ((activeCheckStats->activeMode) == 0)
        {
            modeCheckStats = 0;
            if (unitSide != 0)
            {
                modeCheckStats = unitSide->stats;
            }
            if ((roboParamCanStartMode(roboActor, modeCheckStats->modeNumber) != 0) && (((s32) (xglSRand() % 100U)) < chance))
            {
                startSide = roboActor->battleUnit;
                startEntryStats = 0;
                if (startSide != 0)
                {
                    startEntryStats = startSide->stats;
                }
                queueRestartWithValue(roboActor, (startEntryStats->modeNumber) + 0xB);
            }
        }
        else
        {
            activeStats = 0;
            if (unitSide != 0)
            {
                activeStats = unitSide->stats;
            }
            if (roboModeIsActive(roboActor, activeStats->activeMode) != 0)
            {
                activeSide = roboActor->battleUnit;
                activeEntryStats = 0;
                if (activeSide != 0)
                {
                    activeEntryStats = activeSide->stats;
                }
                queueRestartWithValue(roboActor, (activeEntryStats->activeMode) + 0xE);
            }
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB4738);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB47E8);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB48D0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB49A0);
