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
#include "main/runtime.h"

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

/* The records of enemyRecordTableGet that are listed; entryId is 0 if the slot is unused. The table has
 * ENEMY_RECORD_COUNT (6) records, but a formation holds at most five enemies (BlockEntry.ids[5]): formationPickEntry
 * clears records 0..4 and formationBuild places five (formationPlaceRecords(..., 5)), so the sixth record is never
 * filled and the list stops at five. */
#define ENEMY_RECORD_SLOTS 5
/* The type of its definition in main/xgl_2.c; not declared in xgl_2.h: that header redefines the struct XglCamera of
 * main/tu237.h (included above), and main/filter.c needs a u32 declaration (1 byte differs with this one). */
unsigned short xglSRand(void);

/* Collects the enemy ids of the enemy record table, then adds copies of randomly chosen ones as formationPickEntry asks. */
void roboEnemyListBuild(void) {
    s32 i;
    s32 pending = 0;
    s32 count;
    FormationRecord *records;

    memset(&gRoboEnemyList, 0, sizeof(gRoboEnemyList));
    /* Empty delay loops (unk_04 here, one per listed enemy at the end). */
    for (i = 0; i < gSbThreadBlock.unk_04; i++) {
    }
    if (gSbThreadBlock.unk_00 != 0) {
        pending = formationPickEntry();
    }
    records = enemyRecordTableGet();
    /* Pointer walk: compiled with the table indexed by i, 4 words differ. */
    for (i = 0; i < ENEMY_RECORD_SLOTS; i++, records++) {
        if (records->entryId != 0) {
            gRoboEnemyList.ids[gRoboEnemyList.count++] = records->entryId;
        }
    }
    count = gRoboEnemyList.count;
    for (i = 0; i < pending; i++) {
        gRoboEnemyList.ids[gRoboEnemyList.count++] = gRoboEnemyList.ids[xglSRand() % count];
    }
    for (i = 0; i < gRoboEnemyList.count; i++) {
    }
}

/* Starts the turn order, resets the flow, the attack sequence and every actor, and enters flow state 1. */
void roboBattleRoundStart(void) {
    s32 index;
    s32 flag;
    s32 counter;
    BattleActor *actor;

    roboOrderStart(gRoboBattleTable.secondaryCounter);
    func_00AB1100();
    /* unk_2840 is cleared first: with resumeRequested first, 4 words differ. */
    gRoboBattleTable.unk_2840 = 0;
    gRoboBattleTable.resumeRequested = 0;
    roboBattleFlowInit();
    func_00AAD5B8();
    roboAttackSeqClear();
    for (index = 0; index < ROBO_BATTLE_UNIT_COUNT; index++) {
        actor = roboBattleUnitGet(index, gRoboBattleSourceFile, 0x1BF);
        if (battleActorHasUnitHandle(actor) != 0) {
            func_00AA2D88(actor);
        }
    }
    for (index = 0; index < ROBO_BATTLE_UNIT_COUNT; index++) {
        actor = roboBattleUnitGet(index, gRoboBattleSourceFile, 0x1CA);
        if (battleActorHasUnitHandle(actor) != 0 && roboParamPointsAreFixed(actor) != 0) {
            ROBO_ACTOR_STATS(actor)->currentPoints = 0;
        }
    }
    flag = roboOrderGetFlag();
    counter = roboOrderGetCounter();
    if (flag >= counter) {
        assertFailed(gRoboOrderPosAssert, gRoboBattleSourceFile, 0x1D3);
    }
    roboBattleFlowSetState(1, gRoboBattleSourceFile, 0x1D5);
}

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

/* Brings in the reserve actor if it is flagged: takes a dead unit of its side out of the registered units
   (players also swap roster entries) and appends the actor to the order. */
void roboBattleReserveReplace(BattleActor *actor) {
    BattleActor *dead;
    BattleActor *candidate;
    struct XenoActor *motion;
    s32 deadRosterIndex;
    s32 actorRosterIndex;
    s32 i;

    if (actor->actorFlags & ROBO_ACTOR_FLAG_RESERVE_REPLACE) {
        func_001936F0(gRoboBattleSourceFile, 0x2D5, gRoboReserveReplaceMessage, actor->messageParam);
        func_00AA2698(actor);
        dead = 0;
        if (!curActorModeIsOneOrTwo(roboBattleStateBlockGet())) {
            motion = actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0;
            motion->shadowKind = 2;
        }
        battleActorStateSet(actor, 1, 0, 0);
        if (roboCurrentIsPlayer(actor)) {
            for (i = 0; i < gRoboBattleTable.battleUnitCount; i++) {
                candidate = gRoboBattleTable.battleUnits[i];
                if (candidate != 0 && roboCurrentIsPlayer(candidate)) {
                    gRoboBattleTable.battleUnits[i] = 0;
                    dead = candidate;
                    break;
                }
            }
            if (dead == 0) {
                assertFailed(gRoboDeadAssert, gRoboBattleSourceFile, 0x2EA);
            }
            deadRosterIndex = battleRosterEntryIdIndexGet(dead->battle_key);
            actorRosterIndex = battleRosterEntryIdIndexGet(actor->battle_key);
            battleRosterEntrySwap(deadRosterIndex, actorRosterIndex, 1);
        } else {
            for (i = 0; i < gRoboBattleTable.battleUnitCount; i++) {
                candidate = gRoboBattleTable.battleUnits[i];
                if (candidate != 0 && roboCurrentIsEnemy(candidate)) {
                    gRoboBattleTable.battleUnits[i] = 0;
                    dead = candidate;
                    break;
                }
            }
        }
        if (dead == 0) {
            assertFailed(gRoboDeadAssert, gRoboBattleSourceFile, 0x2FB);
        }
        roboOrderAppend(roboBattleUnitSlot(actor));
        battleClearEntryFlags();
        actor->actorFlags &= ~ROBO_ACTOR_FLAG_RESERVE_REPLACE;
    }
}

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
    s32 slot = roboBattleUnitSlot(actor);

    return slot >= 0 && slot < ROBO_BATTLE_PLAYER_COUNT;
}

s32 roboCurrentIsEnemy(BattleActor *actor) {
    s32 slot = roboBattleUnitSlot(actor);

    return slot >= ROBO_BATTLE_PLAYER_COUNT && slot < ROBO_BATTLE_PLAYER_COUNT + ROBO_ENEMY_SLOT_COUNT;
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
