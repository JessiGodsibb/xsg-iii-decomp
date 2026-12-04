/*
 * OV02 original TU 69: 0x00aa00f8..0x00aa1908 (41 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/robo_battle_table.h"
#include "ov02/robo_battle.h"
#include "ov02/unit_tbl.h"
#include "main/assert_fail.h"
#include "ov02/robo.h"
#include "ov02/robo_state.h"
#include "ov02/robo_order.h"
#include "ov02/robo_script.h"
#include "ov02/robo_param.h"
#include "ov02/robo_attackseq.h"
#include "ov02/robo_motion.h"
#include "ov02/robo_map.h"
#include "main/tu176.h"
#include "main/xenoActor.h"
#include "ov02/formation_records.h"
#include "main/tu237.h"
#include "main/runtime.h"

typedef int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef short s16;
typedef float f32;

const char gRoboBattleAdrTag[8] = "adr";
const char gRoboBattleSourceFile[24] = "robo_battle.euc.c";
/* JP: バトルマップのメモリが確保されていません
 * EN: The battle map memory is not allocated. */
const char gRoboBattleMapMemoryMissingText[48] = "\245\320\245\310\245\353\245\336\245\303\245\327\244\316\245\341\245\342\245\352\244\254\263\316\312\335\244\265\244\354\244\306\244\244\244\336\244\273\244\363";
/* JP: リーダーを確認 %s
 * EN: Check the leader %s */
const char gRoboBattleCheckLeaderFormat[24] = "\245\352\241\274\245\300\241\274\244\362\263\316\307\247 %s";
const char gRoboBattleLeaderSettingName[16] = "bLeaderSetting";
/* JP: バトル突入時にリーダーが設定されていません
 * EN: The leader is not set when entering battle. */
const char gRoboBattleLeaderNotSetText[48] = "\245\320\245\310\245\353\306\315\306\376\273\376\244\313\245\352\241\274\245\300\241\274\244\254\300\337\304\352\244\265\244\354\244\306\244\244\244\336\244\273\244\363";
const char gRoboBattleMainLoopName[16] = "mainLoop";

void func_00A9DD70(void);
/* Unprototyped: it takes a unit index, which roboCurrentBattleUnitGet leaves in $a0 from its own caller. */
void sefResetEffectWorld();
void sefReleaseUnlistedOwnerRecords();
s32 func_00AAD5B8(void);
void func_00AB1100(void);
/* void here: declared s32 roboBattleTurnBegin differs by 2 words. */
void roboBattleFlowSetState(s32 kind, const char *file, s32 line);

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
    s32 listedCount;
    FormationRecord *enemyRecords;

    memset(&gRoboEnemyList, 0, sizeof(gRoboEnemyList));
    /* Empty delay loops (unk_04 here, one per listed enemy at the end). */
    for (i = 0; i < gSbThreadBlock.unk_04; i++) {
    }
    if (gSbThreadBlock.unk_00 != 0) {
        pending = formationPickEntry();
    }
    enemyRecords = enemyRecordTableGet();
    /* Pointer walk: compiled with the table indexed by i, 4 words differ. */
    for (i = 0; i < ENEMY_RECORD_SLOTS; i++, enemyRecords++) {
        if (enemyRecords->entryId != 0) {
            gRoboEnemyList.ids[gRoboEnemyList.count++] = enemyRecords->entryId;
        }
    }
    listedCount = gRoboEnemyList.count;
    for (i = 0; i < pending; i++) {
        gRoboEnemyList.ids[gRoboEnemyList.count++] = gRoboEnemyList.ids[xglSRand() % listedCount];
    }
    for (i = 0; i < gRoboEnemyList.count; i++) {
    }
}

/* Starts the turn order, resets the flow, the attack sequence and every actor, and enters flow state 1. */
void roboBattleRoundStart(void) {
    s32 battleSlot;
    s32 orderFlag;
    s32 orderCounter;
    BattleActor *actor;

    roboOrderStart(gRoboBattleTable.secondaryCounter);
    func_00AB1100();
    /* unk_2840 is cleared first: with resumeRequested first, 4 words differ. */
    gRoboBattleTable.unk_2840 = 0;
    gRoboBattleTable.resumeRequested = 0;
    roboBattleFlowInit();
    func_00AAD5B8();
    roboAttackSeqClear();
    for (battleSlot = 0; battleSlot < ROBO_BATTLE_UNIT_COUNT; battleSlot++) {
        actor = roboBattleUnitGet(battleSlot, gRoboBattleSourceFile, 0x1BF);
        if (battleActorHasUnitHandle(actor) != 0) {
            battleActorResetToStart(actor);
        }
    }
    for (battleSlot = 0; battleSlot < ROBO_BATTLE_UNIT_COUNT; battleSlot++) {
        actor = roboBattleUnitGet(battleSlot, gRoboBattleSourceFile, 0x1CA);
        if (battleActorHasUnitHandle(actor) != 0 && roboParamPointsAreFixed(actor) != 0) {
            ROBO_ACTOR_STATS(actor)->currentPoints = 0;
        }
    }
    orderFlag = roboOrderGetCursor();
    orderCounter = roboOrderGetCounter();
    if (orderFlag >= orderCounter) {
        assertFailed("RBOrderGetCurrentPos() < RBOrderGetNum()", gRoboBattleSourceFile, 0x1D3);
    }
    roboBattleFlowSetState(1, gRoboBattleSourceFile, 0x1D5);
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", func_00AA0910);

/* Calls the scene hook func_00A9DD70. */
void roboSceneHookCall(void) {
    func_00A9DD70();
}

/* Returns the number of enemies still standing. */
s32 roboRemainingEnemiesGet(void) {
    return gRoboBattleTable.remainingEnemies;
}

/* Stores the enemy count, clamped at zero. */
void roboRemainingEnemiesSet(s32 remainingEnemies) {
    gRoboBattleTable.remainingEnemies = remainingEnemies;
    if (remainingEnemies < 0) {
        gRoboBattleTable.remainingEnemies = 0;
    }
}

/* Returns the secondary counter of the robo battle table. */
s32 roboSecondaryCounterGet(void) {
    return gRoboBattleTable.secondaryCounter;
}

/* Requests the exit that func_00AA0910 carries out once battleEnded is set. No caller found. */
void roboBattleExitRequest(void) {
    gRoboBattleTable.exitRequested = 1;
}

/* Sets battleEnded. */
void roboBattleEndedSet(void) {
    gRoboBattleTable.battleEnded = 1;
}

/* Clears battleEnded. */
void roboBattleEndedClear(void) {
    gRoboBattleTable.battleEnded = 0;
}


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
    s32 actorBattleSlot;
    BattleActor *actor;

    if (roboOrderGetCursor() == 0) {
        func_00AADE80();
    }
    roboParamEnsureActive();
    roboSetActive(0);
    roboAttackSeqClear();
    pxyObjectResetWord1B4(roboBattleStateBlockGet());
    entryTeardown();
    for (actorBattleSlot = 0; actorBattleSlot < ROBO_BATTLE_UNIT_COUNT; actorBattleSlot++) {
        battleActorResetForTurn(roboBattleUnitGet(actorBattleSlot, gRoboBattleSourceFile, 0x2B2));
    }
    actor = roboBattleUnitGet(func_00AA1928(), gRoboBattleSourceFile, 0x2B5);
    battleActorBeginEntry(actor);
    func_00AB1AE8("think", 4, actor, 0, 0);
    func_00AAD490(actor);
    roboBattleFlowSetState(0, gRoboBattleSourceFile, 0x2BE);
    gRoboBattleTable.battleUnitCount = 0;
}

/* Appends a unit to battleUnits, after the assert that the list has room. */
void roboBattleUnitRegister(BattleActor *battleUnit) {
    RoboBattleTable *battleTable = &gRoboBattleTable;
    s32 *battleUnitCounter;

    if (battleTable->battleUnitCount >= ROBO_BATTLE_UNIT_COUNT) {
        assertFailed("s_RB.nDeadListNum < (int)NUM_OF(s_RB.apDeadList)", gRoboBattleSourceFile, 0x2C7);
    }
    func_001936F0(gRoboBattleSourceFile, 0x2C9, "DEAD LIST ADD %s", battleUnit->messageParam);
    battleUnitCounter = &battleTable->battleUnitCount;
    battleTable->battleUnits[*battleUnitCounter] = battleUnit;
    *battleUnitCounter += 1;
}

/* BattleActor.actorFlags: a reserve member is to take the place of a dead unit ("RESERVER REPLASE"). */
#define ROBO_ACTOR_FLAG_RESERVE_REPLACE 0x20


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
        func_001936F0(gRoboBattleSourceFile, 0x2D5, "RESERVER REPLASE new:%s", actor->messageParam);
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
                assertFailed("pDead", gRoboBattleSourceFile, 0x2EA);
            }
            deadRosterIndex = battleRosterEntryIdIndexGet(dead->battleKey);
            actorRosterIndex = battleRosterEntryIdIndexGet(actor->battleKey);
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
            assertFailed("pDead", gRoboBattleSourceFile, 0x2FB);
        }
        roboOrderAppend(roboBattleUnitSlot(actor));
        battleClearEntryFlags();
        actor->actorFlags &= ~ROBO_ACTOR_FLAG_RESERVE_REPLACE;
    }
}

/* Empty step: does nothing. */
void roboNoopStep(void) {
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", func_00AA0FC0);

/* Address of the unit slot battleSlotIndex, with an assert on the index and the caller's file and line. */
void *roboBattleUnitGet(u32 battleSlotIndex, const char *callerFile, s32 callerLine) {
    if (battleSlotIndex >= ROBO_BATTLE_UNIT_COUNT) {
        /* JP: 何を指定した？ %s:%d index:%d
         * EN: What was specified? %s:%d index:%d */
        func_001936A8("0 <= nIndex && nIndex < RINST_NUM", gRoboBattleSourceFile, 0x393, "\262\277\244\362\273\330\304\352\244\267\244\277\241\251 %s:%d index:%d", callerFile, callerLine, battleSlotIndex);
    }
    return &gRoboBattleTable.units[battleSlotIndex];
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", roboBattleUnitSlot);

/* The battle actor whose battleUnit is unitSide, or 0. */
BattleActor *roboBattleActorFindByUnit(BattleUnitSide *unitSide) {
    s32 battleSlot;
    BattleActor *actor;

    for (battleSlot = 0; battleSlot < ROBO_BATTLE_UNIT_COUNT; battleSlot++) {
        actor = roboBattleUnitGet(battleSlot, gRoboBattleSourceFile, 0x3A8);
        if (battleActorHasUnitHandle(actor) != 0 && actor->battleUnit == unitSide) {
            return actor;
        }
    }
    return 0;
}

/* The battle actor of the unit at index of the unit table. */
void *roboCurrentBattleUnitGet(s32 battleSlot) {
    BattleUnitSide *unitSide;

    unitSide = unitTblEntryGet(battleSlot);
    return roboBattleActorFindByUnit(unitSide);
}

/* Index of the unit's battle unit in the unit table 2, or -1. */
s32 roboUnitTblIndexFind(BattleActor *actor) {
    BattleUnit **battleUnitPtrs;
    s32 battleUnitPtrCount;
    s32 battleSlot;

    if (actor != 0) {
        battleUnitPtrCount = unitTblGet(2, &battleUnitPtrs);
        for (battleSlot = 0; battleSlot < battleUnitPtrCount; battleSlot++) {
            if (battleUnitPtrs[battleSlot] == actor->battleUnit) {
                return battleSlot;
            }
        }
    }
    return -1;
}

/* The state block of the robo battle table. */
RoboBattleState *roboBattleStateBlockGet(void) {
    return &gRoboBattleTable.state;
}

/* Whether the unit's slot is one of the player slots. */
s32 roboCurrentIsPlayer(BattleActor *actor) {
    s32 actorBattleSlot = roboBattleUnitSlot(actor);

    return actorBattleSlot >= 0 && actorBattleSlot < ROBO_BATTLE_PLAYER_COUNT;
}

/* Whether the unit's slot is one of the enemy slots. */
s32 roboCurrentIsEnemy(BattleActor *actor) {
    s32 actorBattleSlot = roboBattleUnitSlot(actor);

    return actorBattleSlot >= ROBO_BATTLE_PLAYER_COUNT && actorBattleSlot < ROBO_BATTLE_PLAYER_COUNT + ROBO_ENEMY_SLOT_COUNT;
}

/* First unit slot of a side: the player slots start at 0, the enemy slots after them. */
s32 roboFirstSlotForSide(s32 isPlayer) {
    return (isPlayer != 0) ? 0 : ROBO_BATTLE_PLAYER_COUNT;
}

/* Slot after the last unit slot of a side. */
s32 roboEndSlotForSide(s32 isPlayer) {
    return (isPlayer != 0) ? ROBO_BATTLE_PLAYER_COUNT : ROBO_BATTLE_UNIT_COUNT;
}

/* Number of unit slots of a side: the player slots or the enemy slots. */
s32 roboSlotCountForSide(s32 isPlayer) {
    return (isPlayer != 0) ? ROBO_BATTLE_PLAYER_COUNT : ROBO_ENEMY_SLOT_COUNT;
}

/* Slot range of the side of actor, or of the other side when sameSide is 0. */
void roboGetSideRange(BattleActor *actor, s32 sameSide, s32 *sideFirstSlot, s32 *sideEndSlot) {
    if (roboCurrentIsPlayer(actor) != 0) {
        if (sameSide != 0) {
            *sideFirstSlot = 0;
            *sideEndSlot = ROBO_BATTLE_PLAYER_COUNT;
        } else {
            *sideFirstSlot = ROBO_BATTLE_PLAYER_COUNT;
            *sideEndSlot = ROBO_BATTLE_UNIT_COUNT;
        }
    } else if (sameSide != 0) {
        *sideFirstSlot = ROBO_BATTLE_PLAYER_COUNT;
        *sideEndSlot = ROBO_BATTLE_UNIT_COUNT;
    } else {
        *sideFirstSlot = 0;
        *sideEndSlot = ROBO_BATTLE_PLAYER_COUNT;
    }
}

/* Always reports that no query is pending. */
s32 roboQueryDisabled(void) {
    return 0;
}

/* Returns the flag word of the robo battle table. */
s32 roboFlagGet(void) {
    return gRoboBattleTable.flag;
}

/* Returns the serial of the robo battle table (see roboUnitTableSerialBump). */
s32 roboSerialGet(void) {
    return gRoboBattleTable.serial;
}

/* Increments the serial of the robo battle table. */
void roboUnitTableSerialBump(void) {
    RoboBattleTable *battleTable = &gRoboBattleTable;

    battleTable->serial += 1;
}

/* Counts the living player units into aliveCount and returns the player result. */
s32 roboPlayerAliveScan(s32 *aliveCount) {
    s32 playerIndex;
    void *battleUnit;

    if (aliveCount != 0) {
        *aliveCount = 0;
        for (playerIndex = 0; playerIndex < ROBO_BATTLE_PLAYER_COUNT; playerIndex++) {
            battleUnit = roboBattleUnitGet(playerIndex, gRoboBattleSourceFile, 0x427);
            if (battleActorHasUnitHandle(battleUnit) != 0) {
                *aliveCount += 1;
            }
        }
    }
    return gRoboBattleTable.playerResult;
}

/* Counts the living enemy units into aliveCount and returns the enemy result. */
s32 roboEnemyAliveScan(s32 *aliveCount) {
    s32 enemyIndex;
    void *battleUnit;

    if (aliveCount != 0) {
        *aliveCount = 0;
        for (enemyIndex = ROBO_BATTLE_PLAYER_COUNT; enemyIndex < ROBO_BATTLE_UNIT_COUNT; enemyIndex++) {
            battleUnit = roboBattleUnitGet(enemyIndex, gRoboBattleSourceFile, 0x438);
            if (battleActorHasUnitHandle(battleUnit) != 0) {
                *aliveCount += 1;
            }
        }
    }
    return gRoboBattleTable.enemyResult;
}

/* Motion actor of the current unit at index, or 0. */
void *roboCurrentMotionActorGet(s32 battleSlot) {
    BattleActor *currentBattleActor;

    currentBattleActor = roboCurrentBattleUnitGet(battleSlot);
    if (currentBattleActor != 0) {
        /* Ternary: nested ifs or a combined guard with separate returns differ by 6 words (13 words instead of 14). */
        return currentBattleActor->battleUnit != 0 ? currentBattleActor->battleUnit->motionActor : 0;
    }
    return 0;
}

/* Returns the battle key of the current unit at index; kept: the null path returns nothing, as in the original. */
s32 roboCurrentBattleKeyGet(s32 battleSlot) {
    BattleActor *currentBattleActor;

    currentBattleActor = roboCurrentBattleUnitGet(battleSlot);
    if (currentBattleActor != 0) {
        return currentBattleActor->battleKey;
    }
}

/* Percent of the current unit at index as a ratio, or 5.0 when it has no stats; limit is always 10.0. */
void roboCurrentPercentRatio(s32 battleSlot, f32 *ratio, f32 *limit) {
    BattleActor *currentBattleActor;
    BattleUnitSide *battleUnit;
    BattleStats *battleStats;

    currentBattleActor = roboCurrentBattleUnitGet(battleSlot);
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

/* Resets the effect world when active is set, otherwise releases the records of unlisted owners. */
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

/* Always reports that the robo battle is enabled. */
s32 roboIsEnabled(void) {
    return 1;
}

/* Activates the first player unit that is already active, or else the first one with a handle. */
void roboParamEnsureActive(void) {
    s32 battleSlot;
    s32 foundIndex;
    BattleActor *actor;

    foundIndex = -1;
    for (battleSlot = 0; battleSlot < ROBO_BATTLE_PLAYER_COUNT; battleSlot++) {
        actor = roboBattleUnitGet(battleSlot, gRoboBattleSourceFile, 0x4AD);
        if (battleActorHasUnitHandle(actor) != 0 && actor->active != 0) {
            foundIndex = battleSlot;
            break;
        }
    }
    if (foundIndex == -1) {
        for (battleSlot = 0; battleSlot < ROBO_BATTLE_PLAYER_COUNT; battleSlot++) {
            actor = roboBattleUnitGet(battleSlot, gRoboBattleSourceFile, 0x4B8);
            if (battleActorHasUnitHandle(actor) != 0) {
                roboParamSetActive(actor, 1);
                break;
            }
        }
    }
}

/* .bss: the uninitialized data of this file, in address order. */
RoboBattleTable gRoboBattleTable;
RoboEnemyList gRoboEnemyList;
