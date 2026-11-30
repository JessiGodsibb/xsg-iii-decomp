/*
 * OV02 original TU 94: 0x00ab3200..0x00ab4ab8 (29 functions)
 */
#include "common.h"
#include "ov02/tu071.h"
#include "ov02/tu009.h"

typedef int s32;
typedef unsigned char u8;
typedef float f32;
typedef unsigned int u32;
typedef short s16;

s32 func_00AAB628();
extern s32 D_00AB81F8;
extern s32 D_00ABB9B0;
s32 sbNativeOwnerAdd(s32 *, s32 *);

void roboStateTableInit(void) {
    func_00AAB628();
}

void sbRegisterNativeOwner(void) {
    sbNativeOwnerAdd(&D_00ABB9B0, &D_00AB81F8);
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu094", func_00AB3240);

INCLUDE_ASM("asm/nonmatchings/ov02/tu094", func_00AB32C0);

void roboNoOp(void) {

}

INCLUDE_ASM("asm/nonmatchings/ov02/tu094", func_00AB34E8);

s32 func_00AB34E8();

s32 roboStartCommandFlagged(s32 actorId, s32 targetId, s32 commandValue) {
    return func_00AB34E8(actorId, 1, targetId, commandValue);
}

s32 roboStartCommandPlain(s32 actorId, s32 targetId, s32 commandValue) {
    return func_00AB34E8(actorId, 0, targetId, commandValue);
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu094", func_00AB3618);

extern unsigned char D_00ABBBE0[];
void *roboBattleUnitGet(u32 battleSlotIndex, const char *caller_file, s32 caller_line);

s32 roboPairStatDelta(s32 *leftId, s32 *rightId) {
    BattleActor *left_unit;
    BattleActor *right_unit;
    BattleUnitSide *right_battle;
    BattleUnitSide *left_battle;
    BattleStats *left_stats;
    BattleStats *right_stats;

    left_unit = roboBattleUnitGet(*leftId, D_00ABBBE0, 0x15B);
    right_unit = roboBattleUnitGet(*rightId, D_00ABBBE0, 0x15C);
    right_stats = 0;
    left_battle = left_unit->battleUnit;
    left_stats = 0;
    if (left_battle != 0) {
        left_stats = left_battle->stats;
    }
    right_battle = right_unit->battleUnit;
    if (right_battle != 0) {
        right_stats = right_battle->stats;
    }
    return left_stats->currentAmount - right_stats->currentAmount;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu094", func_00AB3780);

s32 unitStatUsable(BattleUnitSide *);
s32 func_00A86530(s32);

Ov02BattleSlot *roboUnitOwnedStat(BattleActor *roboActor, s32 statId) {
    s32 owner_ok;
    Ov02BattleSlot *ownedStat;

    owner_ok = unitStatUsable(roboActor->battleUnit);
    ownedStat = ov02BattleSlotGet(statId);
    if ((owner_ok != 0) && (func_00A86530(statId) > 0)) {
        return ownedStat;
    }
    return 0;
}

extern s32 gRoboStatIds[];
s32 calcStatGet();

s32 roboUnitOwnedStatMask(BattleActor *roboActor) {
    s32 statIdIndex;
    s32 ownedStatFlags;
    s32 *statIdCursor;

    statIdCursor = gRoboStatIds;
    ownedStatFlags = 0;
    for (statIdIndex = 0; statIdIndex < 6; statIdIndex++) {
        if (calcStatGet(roboActor->battleUnit, 0, *statIdCursor) != 0) {
            ownedStatFlags |= *statIdCursor;
        }
        statIdCursor += 1;
    }
    return ownedStatFlags;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu094", func_00AB3948);

s32 func_00AB3A30();
s32 func_00AB3CC8();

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

INCLUDE_ASM("asm/nonmatchings/ov02/tu094", func_00AB3A30);

INCLUDE_ASM("asm/nonmatchings/ov02/tu094", func_00AB3BE0);

INCLUDE_ASM("asm/nonmatchings/ov02/tu094", func_00AB3CC8);

extern unsigned char gRoboHitThresholdMessage[];
s32 func_001936F0();
s32 func_00A9B8D8(s32, s32, f32 *, f32);

void roboUnitCalcHitThreshold(BattleActor *roboActor, s32 id, s32 actionMode, s32 *thresholdOut, s32 *percentOut) {
    f32 hitThreshold;
    BattleStats *owner_stats;
    BattleStats *owner_base;
    s32 percent;
    s32 divisor;
    s32 scaled_total;
    s32 hitThresholdInt;
    BattleUnitSide *owner;

    owner_stats = 0;
    owner = roboActor->battleUnit;
    if (owner != 0) {
        owner_stats = owner->stats;
    }
    owner_base = 0;
    scaled_total = owner_stats->currentAmount * 0x64;
    if (owner != 0) {
        owner_base = owner->stats;
    }
    divisor = owner_base->currentCap;
    percent = scaled_total / divisor;
    if (func_00A9B8D8(id, actionMode, &hitThreshold, (0x64 - percent)) == 0) {
        func_001936F0(D_00ABBBE0, 0x253, gRoboHitThresholdMessage, roboActor->messageParam);
        return;
    }
    hitThresholdInt = (s32) hitThreshold;
    *thresholdOut = hitThresholdInt;
    *percentOut = percent;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu094", func_00AB3FE0);

s32 func_00AA1300(s32);
s32 queueRestartWithValue(BattleActor *, s32);
s32 queueSetPair(BattleActor *, s32, s32);
Ov02BattleSlot *roboUnitOwnedStat();

s32 roboUnitApplyFirstOwned(BattleActor *roboActor, s32 targetId, s32 *statIdList, s32 statIdCount) {
    s32 *statIdCursor;
    s32 statIdIndex;
    s32 restartResult;
    s32 statId;
    s32 converted;

    statIdCursor = statIdList;
    statIdIndex = 0;
    for (;;) {
        restartResult = statIdIndex < statIdCount;
        statIdIndex += 1;
        if (restartResult == 0) {
            break;
        }
        statId = *statIdCursor;
        statIdCursor += 1;
        if (roboUnitOwnedStat(roboActor, statId) != 0) {
            converted = func_00AA1300(targetId);
            queueSetPair(roboActor, statId, converted);
            restartResult = queueRestartWithValue(roboActor, 0x12);
            break;
        }
    }
    return restartResult;
}

extern s32 gRoboOwnedStatIdsA[];
extern s32 gRoboOwnedStatIdsB[];
extern unsigned char gRoboRollMessage[];
s32 queueIsEmpty();
s32 func_00AB3240();
s32 func_00AB3FE0();
s32 roboUnitApplyFirstOwned();
u32 xglSRand();

void roboUnitRollAction(BattleActor *roboActor, s32 targetId, s32 actionMode) {
    s32 hitThreshold;
    s32 percent;
    s32 hit;
    s32 limit;
    u32 firstRoll;
    u32 secondRoll;
    u32 firstPercent;

    if ((queueIsEmpty(roboActor) != 0) && (func_00AB3FE0(roboActor, targetId, actionMode, &hitThreshold, &percent) >= 2) && (func_00AB3240(D_00ABBBE0, 0x299, gRoboRollMessage, hitThreshold, percent), firstRoll = xglSRand(), firstPercent = firstRoll % 100U, hit = (s32) firstPercent < hitThreshold, (hit != 0))) {
        secondRoll = xglSRand();
        limit = (secondRoll % 10U) + 0x2D;
        if (percent >= limit) {
            roboUnitApplyFirstOwned(roboActor, (s32) roboActor, gRoboOwnedStatIdsA, 2);
            return;
        }
        roboUnitApplyFirstOwned(roboActor, (s32) roboActor, gRoboOwnedStatIdsB, 2);
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu094", func_00AB42C0);

INCLUDE_ASM("asm/nonmatchings/ov02/tu094", func_00AB44D8);

s32 roboParamCanStartMode(BattleActor *actor, s32 modeNumber);
s32 roboModeIsActive(void *, s16);

/* Despite the name, this reads the unit's mode fields (BattleStats unk_8A and activeMode): while activeMode is 0 it
 * may queue command unk_8A + 0xB (chance percent), otherwise, if roboModeIsActive accepts activeMode, activeMode + 0xE. */
void roboUnitTickStatusEffects(BattleActor *roboActor, s32 chance)
{
    BattleUnitSide *startSide;
    BattleUnitSide *runningSide;
    BattleUnitSide *unitSide;
    BattleStats *modeStats;
    BattleStats *runningCheckStats;
    BattleStats *startCheckStats;
    BattleStats *runningStats;
    BattleStats *startStats;
    BattleStats *runningRestartStats;

    if (!(queueIsEmpty() != 0))
    {
        return;
    }
    unitSide = roboActor->battleUnit;
    modeStats = 0;
    if (unitSide != 0)
    {
        modeStats = unitSide->stats;
    }
    if ((modeStats->unk_8A) != 0)
    {
        runningCheckStats = 0;
        if (unitSide != 0)
        {
            runningCheckStats = unitSide->stats;
        }
        if ((runningCheckStats->activeMode) == 0)
        {
            startCheckStats = 0;
            if (unitSide != 0)
            {
                startCheckStats = unitSide->stats;
            }
            if ((roboParamCanStartMode(roboActor, startCheckStats->unk_8A) != 0) && (((s32) (xglSRand() % 100U)) < chance))
            {
                startSide = roboActor->battleUnit;
                startStats = 0;
                if (startSide != 0)
                {
                    startStats = startSide->stats;
                }
                queueRestartWithValue(roboActor, (startStats->unk_8A) + 0xB);
            }
        }
        else
        {
            runningStats = 0;
            if (unitSide != 0)
            {
                runningStats = unitSide->stats;
            }
            if (roboModeIsActive(roboActor, runningStats->activeMode) != 0)
            {
                runningSide = roboActor->battleUnit;
                runningRestartStats = 0;
                if (runningSide != 0)
                {
                    runningRestartStats = runningSide->stats;
                }
                queueRestartWithValue(roboActor, (runningRestartStats->activeMode) + 0xE);
            }
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu094", func_00AB4738);

INCLUDE_ASM("asm/nonmatchings/ov02/tu094", func_00AB47E8);

INCLUDE_ASM("asm/nonmatchings/ov02/tu094", func_00AB48D0);

INCLUDE_ASM("asm/nonmatchings/ov02/tu094", func_00AB49A0);
