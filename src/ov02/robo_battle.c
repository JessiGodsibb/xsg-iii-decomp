/*
 * OV02 original TU 69: 0x00aa00f8..0x00aa1908 (41 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/robo_battle_table.h"

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", func_00AA00F8);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", func_00AA0650);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", func_00AA07D8);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", func_00AA0910);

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

void assertFailed(const char *message, const char *file, int line);
void func_001936F0(const char *file, s32 line, const char *message, s32 value);
void func_001936A8();
void func_00A9DD70(void);
void *roboBattleActorFindByUnit(BattleUnitSide *entry);
/* Unprototyped: it takes a unit index, which roboCurrentBattleUnitGet leaves in $a0 from its own caller. */
BattleUnitSide *unitTblEntryGet();
u32 func_00AA1300(void);
s32 roboCurrentIsPlayer(void);
s32 battleActorHasUnitHandle(void *unit);
void sefResetEffectWorld();
void sefReleaseUnlistedOwnerRecords();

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

void func_00AA0C00(void) {
    gRoboBattleTable.unk_2858 = 1;
}

void roboBattleEndedSet(void) {
    gRoboBattleTable.battleEnded = 1;
}

void roboBattleEndedClear(void) {
    gRoboBattleTable.battleEnded = 0;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", func_00AA0C30);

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

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", func_00AA0DC8);

void roboNoopStep(void) {

}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", func_00AA0FC0);

void *roboBattleUnitGet(u32 battleSlotIndex, const char *caller_file, s32 caller_line) {
    if (battleSlotIndex >= 0xDU) {
        func_001936A8(gRoboUnitIndexAssert, gRoboBattleSourceFile, 0x393, gRoboUnitIndexAssertFormat, caller_file, caller_line, battleSlotIndex);
    }
    return &gRoboBattleTable.units[battleSlotIndex];
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", func_00AA1300);

void *roboBattleActorFindByUnit(BattleUnitSide *entry) {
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

void *roboCurrentBattleUnitGet(void) {
    BattleUnitSide *entry;
    entry = unitTblEntryGet();
    return roboBattleActorFindByUnit(entry);
}

s32 unitTblGet(s32 side, void ***table);

s32 roboUnitTblIndexFind(BattleActor *unit) {
    void **table;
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

s32 roboCurrentIsPlayer(void) {
    return func_00AA1300() < 4U;
}

s32 roboCurrentIsEnemy(void) {
    return func_00AA1300() - 4 < 9U;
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

void roboGetSideRange(s32 unused_arg0, s32 sameSide, s32 *sideFirstSlot, s32 *sideEndSlot) {
    if (roboCurrentIsPlayer() != 0) {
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

void *roboCurrentMotionActorGet(void) {
    BattleActor *currentBattleActor;

    currentBattleActor = roboCurrentBattleUnitGet();
    if (currentBattleActor != 0) {
        /* Ternary: nested ifs or a combined guard with separate returns differ by 6 words (13 words instead of 14). */
        return currentBattleActor->battleUnit != 0 ? currentBattleActor->battleUnit->motionActor : 0;
    }
    return 0;
}

s32 roboCurrentBattleKeyGet(void)
{
    BattleActor *currentBattleActor;

    currentBattleActor = roboCurrentBattleUnitGet();
    if (currentBattleActor != 0) {
        return currentBattleActor->battle_key;
    }
}

void roboCurrentPercentRatio(s32 unused_arg0, f32 *ratio, f32 *limit) {
    BattleActor *currentBattleActor;
    BattleUnitSide *battleUnit;
    BattleStats *battleStats;

    currentBattleActor = roboCurrentBattleUnitGet();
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

void roboResumeRequest(s32 resumeAction) {
    gSbThreadBlock.resumeAction = resumeAction;
    gRoboBattleTable.resumeRequested = 1;
}

s32 roboIsEnabled(void) {
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_battle", roboParamEnsureActive);
