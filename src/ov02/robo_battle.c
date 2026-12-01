/*
 * OV02 original TU 69: 0x00aa00f8..0x00aa1908 (41 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/robo_battle_table.h"
#include "ov02/robo_battle.h"
#include "ov02/unit_tbl.h"
#include "main/assert_fail.h"
#include "ov02/tu071.h"
#include "ov02/tu095.h"
#include "ov02/robo_order.h"
#include "ov02/robo_script.h"
#include "ov02/robo_param.h"
#include "ov02/robo_attackseq.h"
#include "ov02/tu074.h"
#include "ov02/tu083.h"
#include "main/tu176.h"
#include "main/xenoActor.h"
#include "ov02/tu040.h"
#include "main/tu237.h"

typedef int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef short s16;
typedef float f32;

extern const char gRoboBattleSourceFile[];
extern const char gRoboUnitListFullMessage[];
extern const char gRoboUnitAddMessage[];
extern const char gRoboUnitIndexAssert[];
extern const char gRoboUnitIndexAssertFormat[];

void func_00A9DD70(void);
/* Unprototyped: it takes a unit index, which roboCurrentBattleUnitGet leaves in $a0 from its own caller. */
void sefResetEffectWorld();
void sefReleaseUnlistedOwnerRecords();
s32 func_00AAD5B8(void);
void func_00AB1100(void);
/* void here: declared s32 roboBattleTurnBegin differs by 2 words. */
void roboBattleFlowSetState(s32 kind, const char *file, s32 line);
extern const char gRoboOrderPosAssert[];

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", func_00AA00F8);

/* enemyRecordTableGet: records of 4 words, word 0 the enemy id (0 if the slot is unused). */
#define ENEMY_RECORD_SLOTS 5
#define ENEMY_RECORD_STRIDE_WORDS 4
void *memset(void *destination, s32 value, u32 size);
s32 xglSRand(void);
s32 formationPickEntry(void);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", roboEnemyListBuild);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", roboBattleRoundStart);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", func_00AA0910);

void roboSceneHookCall(void) {
    func_00A9DD70();
}

s32 roboRemainingEnemiesGet(void) {
    return gRoboBattleTable.remainingEnemies;
}

void roboRemainingEnemiesSet(s32 remainingEnemies) {
    gRoboBattleTable.remainingEnemies = remainingEnemies;
    if (remainingEnemies < 0) {
        gRoboBattleTable.remainingEnemies = 0;
    }
}

s32 roboSecondaryCounterGet(void) {
    return gRoboBattleTable.secondaryCounter;
}

/* Requests the exit that func_00AA0910 carries out once battleEnded is set. No caller found. */
void roboBattleExitRequest(void) {
    gRoboBattleTable.exitRequested = 1;
}

void roboBattleEndedSet(void) {
    gRoboBattleTable.battleEnded = 1;
}

void roboBattleEndedClear(void) {
    gRoboBattleTable.battleEnded = 0;
}

extern const char gRoboThinkName[];         /* "think" */

void func_00AADE80(void);
void roboParamEnsureActive(void);
void roboSetActive(s32 active);
void pxyObjectResetWord1B4(RoboBattleState *object);
void entryTeardown(void);
s32 func_00AA1928(void);
void battleActorBeginEntry(BattleActor *actor);
s32 func_00AAD490(BattleActor *actor);

/* Resets every battle actor, begins the entry of the order's current unit and sets battle flow state 0. */
void roboBattleTurnBegin(void) {
    s32 slot;
    BattleActor *actor;

    if (roboOrderGetFlag() == 0) {
        func_00AADE80();
    }
    roboParamEnsureActive();
    roboSetActive(0);
    roboAttackSeqClear();
    pxyObjectResetWord1B4(roboBattleStateBlockGet());
    entryTeardown();
    for (slot = 0; slot < ROBO_BATTLE_UNIT_COUNT; slot++) {
        battleActorResetForTurn(roboBattleUnitGet(slot, gRoboBattleSourceFile, 0x2B2));
    }
    actor = roboBattleUnitGet(func_00AA1928(), gRoboBattleSourceFile, 0x2B5);
    battleActorBeginEntry(actor);
    func_00AB1AE8(gRoboThinkName, 4, actor, 0, 0);
    func_00AAD490(actor);
    roboBattleFlowSetState(0, gRoboBattleSourceFile, 0x2BE);
    gRoboBattleTable.battleUnitCount = 0;
}

void roboBattleUnitRegister(BattleActor *battleUnit)
{
    RoboBattleTable *battleTable = &gRoboBattleTable;
    s32 *battleUnitCounter;

    if (battleTable->battleUnitCount >= ROBO_BATTLE_UNIT_COUNT) {
        assertFailed(gRoboUnitListFullMessage, gRoboBattleSourceFile, 0x2C7);
    }
    func_001936F0(gRoboBattleSourceFile, 0x2C9, gRoboUnitAddMessage, battleUnit->messageParam);
    battleUnitCounter = &battleTable->battleUnitCount;
    battleTable->battleUnits[*battleUnitCounter] = battleUnit;
    *battleUnitCounter += 1;
}

/* BattleActor.actorFlags: a reserve member is to take the place of a dead unit ("RESERVER REPLASE"). */
#define ROBO_ACTOR_FLAG_RESERVE_REPLACE 0x20

extern const char gRoboReserveReplaceMessage[]; /* "RESERVER REPLASE new:%s" */
extern const char gRoboDeadAssert[]; /* "pDead" */

void func_00AA2698(BattleActor *actor);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", roboBattleReserveReplace);

void roboNoopStep(void) {

}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", func_00AA0FC0);

void *roboBattleUnitGet(u32 battleSlotIndex, const char *caller_file, s32 caller_line) {
    if (battleSlotIndex >= 0xDU) {
        func_001936A8(gRoboUnitIndexAssert, gRoboBattleSourceFile, 0x393, gRoboUnitIndexAssertFormat, caller_file, caller_line, battleSlotIndex);
    }
    return &gRoboBattleTable.units[battleSlotIndex];
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", roboBattleUnitSlot);

BattleActor *roboBattleActorFindByUnit(BattleUnitSide *entry) {
    s32 index;
    BattleActor *unit;

    for (index = 0; index < ROBO_BATTLE_UNIT_COUNT; index++) {
        unit = roboBattleUnitGet(index, gRoboBattleSourceFile, 0x3A8);
        if (battleActorHasUnitHandle(unit) != 0 && unit->battleUnit == entry) {
            return unit;
        }
    }
    return 0;
}

void *roboCurrentBattleUnitGet(s32 index) {
    BattleUnitSide *entry;

    entry = unitTblEntryGet(index);
    return roboBattleActorFindByUnit(entry);
}


s32 roboUnitTblIndexFind(BattleActor *unit) {
    BattleUnit **table;
    s32 count;
    s32 index;

    if (unit != 0) {
        count = unitTblGet(2, &table);
        for (index = 0; index < count; index++) {
            if (table[index] == unit->battleUnit) {
                return index;
            }
        }
    }
    return -1;
}

RoboBattleState *roboBattleStateBlockGet(void) {
    return &gRoboBattleTable.state;
}

s32 roboCurrentIsPlayer(BattleActor *actor) {
    return roboBattleUnitSlot(actor) < 4U;
}

s32 roboCurrentIsEnemy(BattleActor *actor) {
    return roboBattleUnitSlot(actor) - 4U < 9U;
}

s32 roboFirstSlotForSide(s32 isPlayer) {
    return (isPlayer != 0) ? 0 : 4;
}

s32 roboEndSlotForSide(s32 isPlayer) {
    return (isPlayer != 0) ? 4 : ROBO_BATTLE_UNIT_COUNT;
}

s32 roboSlotCountForSide(s32 isPlayer) {
    return (isPlayer != 0) ? 4 : 9;
}

void roboGetSideRange(BattleActor *actor, s32 sameSide, s32 *sideFirstSlot, s32 *sideEndSlot) {
    if (roboCurrentIsPlayer(actor) != 0) {
        if (sameSide != 0) {
            *sideFirstSlot = 0;
            *sideEndSlot = 4;
        } else {
            *sideFirstSlot = 4;
            *sideEndSlot = ROBO_BATTLE_UNIT_COUNT;
        }
    } else if (sameSide != 0) {
        *sideFirstSlot = 4;
        *sideEndSlot = ROBO_BATTLE_UNIT_COUNT;
    } else {
        *sideFirstSlot = 0;
        *sideEndSlot = 4;
    }
}

s32 roboQueryDisabled(void) {
    return 0;
}

s32 roboFlagGet(void) {
    return gRoboBattleTable.flag;
}

s32 roboModeGet(void) {
    return gRoboBattleTable.serial;
}

void roboUnitTableSerialBump(void)
{
    RoboBattleTable *battleTable = &gRoboBattleTable;

    battleTable->serial += 1;
}

s32 roboPlayerAliveScan(s32 *aliveCount) {
    s32 playerIndex;
    void *battleUnit;

    if (aliveCount != 0) {
        *aliveCount = 0;
        for (playerIndex = 0; playerIndex < 4; playerIndex++) {
            battleUnit = roboBattleUnitGet(playerIndex, gRoboBattleSourceFile, 0x427);
            if (battleActorHasUnitHandle(battleUnit) != 0) {
                *aliveCount += 1;
            }
        }
    }
    return gRoboBattleTable.playerResult;
}

s32 roboEnemyAliveScan(s32 *aliveCount) {
    s32 enemyIndex;
    void *battleUnit;

    if (aliveCount != 0) {
        *aliveCount = 0;
        for (enemyIndex = 4; enemyIndex < ROBO_BATTLE_UNIT_COUNT; enemyIndex++) {
            battleUnit = roboBattleUnitGet(enemyIndex, gRoboBattleSourceFile, 0x438);
            if (battleActorHasUnitHandle(battleUnit) != 0) {
                *aliveCount += 1;
            }
        }
    }
    return gRoboBattleTable.enemyResult;
}

void *roboCurrentMotionActorGet(s32 index) {
    BattleActor *currentBattleActor;

    currentBattleActor = roboCurrentBattleUnitGet(index);
    if (currentBattleActor != 0) {
        /* Ternary: nested ifs or a combined guard with separate returns differ by 6 words (13 words instead of 14). */
        return currentBattleActor->battleUnit != 0 ? currentBattleActor->battleUnit->motionActor : 0;
    }
    return 0;
}

s32 roboCurrentBattleKeyGet(s32 index)
{
    BattleActor *currentBattleActor;

    currentBattleActor = roboCurrentBattleUnitGet(index);
    if (currentBattleActor != 0) {
        return currentBattleActor->battle_key;
    }
}

void roboCurrentPercentRatio(s32 index, f32 *ratio, f32 *limit) {
    BattleActor *currentBattleActor;
    BattleUnitSide *battleUnit;
    BattleStats *battleStats;

    currentBattleActor = roboCurrentBattleUnitGet(index);
    if ((currentBattleActor != 0) && (battleUnit = currentBattleActor->battleUnit, (battleUnit != 0)) && (battleStats = battleUnit->stats, (battleStats != 0))) {
        if (ratio != 0) {
            *ratio = battleStats->percent / 100.0f;
        }
    } else if (ratio != 0) {
        *ratio = 5.0f;
    }
    if (limit != 0) {
        *limit = 10.0f;
    }
}

void roboSetActive(s32 active) {
    if (active != 0) {
        sefResetEffectWorld();
        return;
    }
    sefReleaseUnlistedOwnerRecords();
}

/* Stores the resume action of the thread block and sets resumeRequested. */
void roboResumeRequest(s32 resumeAction) {
    gSbThreadBlock.resumeAction = resumeAction;
    gRoboBattleTable.resumeRequested = 1;
}

s32 roboIsEnabled(void) {
    return 1;
}

void roboParamEnsureActive(void)
{
    s32 index;
    s32 foundIndex;
    BattleActor *unit;

    foundIndex = -1;
    for (index = 0; index < ROBO_BATTLE_PLAYER_COUNT; index++) {
        unit = roboBattleUnitGet(index, gRoboBattleSourceFile, 0x4AD);
        if (battleActorHasUnitHandle(unit) != 0 && unit->active != 0) {
            foundIndex = index;
            break;
        }
    }
    if (foundIndex == -1) {
        for (index = 0; index < ROBO_BATTLE_PLAYER_COUNT; index++) {
            unit = roboBattleUnitGet(index, gRoboBattleSourceFile, 0x4B8);
            if (battleActorHasUnitHandle(unit) != 0) {
                roboParamSetActive(unit, 1);
                break;
            }
        }
    }
}
