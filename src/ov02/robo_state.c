/*
 * Original TU 95: 0x00ab4ab8..0x00ab6298 (28 functions)
 */
#include "common.h"
#include "main/assert_fail.h"
#include "main/tu007.h"
#include "ov02/kaogura.h"
#include "ov02/robo.h"
#include "ov02/robo_cmd.h"
#include "ov02/robo_state.h"
#include "ov02/robo_attackseq.h"

typedef signed char s8;
typedef int s32;
typedef unsigned char u8;

/* Battle flow block at gRoboBattleFlowState (0xB0 bytes). */
typedef struct RoboBattleFlowState {
    u8 unk_00[0x14];
    s32 flowPhase;                  /* 0x14 */
    s32 flowSlots[3];                   /* 0x18 */
    s32 active;                     /* 0x24 */
    u8 unk_28[0x88];
} RoboBattleFlowState;

extern char gRoboBattleFlowSourceFile[];
extern RoboBattleFlowState gRoboBattleFlowState;

/* Clears the battle flow block, activates it and sets the state to 0. */
void roboBattleFlowInit(void) {
    extern void roboBattleFlowSetState(s32 level, const char *file, s32 line);
    extern void *memset(void *dest, s32 value, s32 size);

    memset(&gRoboBattleFlowState, 0, sizeof(RoboBattleFlowState));
    gRoboBattleFlowState.active = 1;
    roboBattleFlowSetState(0, gRoboBattleFlowSourceFile, 0x78);
    gRoboBattleFlowState.flowPhase = 0;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_state", func_00AB4B10);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_state", func_00AB4CD0);

/* Does nothing. */
void roboBattleFlowStubEnter(void) {

}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_state", func_00AB4D98);

s32 roboAttackSeqIsActive();

/* Sets the state to 0 while no attack sequence is active. */
void roboBattleFlowTraceAttackIdle(void) {
    extern void roboBattleFlowSetState(s32 level, const char *file, s32 line);

    if (roboAttackSeqIsActive() == 0) {
        roboBattleFlowSetState(0, gRoboBattleFlowSourceFile, 0x14D);
    }
}

extern char gUnitHandleAssertMessage[];
#include "ov02/robo_battle.h"
s32 func_00AA1928();
s32 battleActorIsStateActive(BattleActor *actor);
s32 func_00AAD490(BattleActor *currentBattleUnit);

/* Finishes the current unit: clears its commands, runs func_00AAD490 and sets the state to 0. */
void roboBattleFlowFinishUnit(void) {
    extern void roboBattleFlowSetState(s32 level, const char *file, s32 line);
    BattleActor *currentBattleUnit;
    s32 currentUnitId;

    currentUnitId = func_00AA1928();
    currentBattleUnit = roboBattleUnitGet(currentUnitId, gRoboBattleFlowSourceFile, 0x155);
    if (battleActorHasUnitHandle(currentBattleUnit) == 0) {
        assertFailed(gUnitHandleAssertMessage, gRoboBattleFlowSourceFile, 0x157);
    }
    if (battleActorIsStateActive(currentBattleUnit) == 0) {
        return;
    }
    queueClearCommands(currentBattleUnit);
    func_00AAD490(currentBattleUnit);
    roboBattleFlowSetState(0, gRoboBattleFlowSourceFile, 0x15F);
}

/* Does nothing. */
void roboBattleFlowStubLeave(void) {

}

extern s32 gMovieScriptState;

/* Sets the movie script state to 1 and the flow state to 0 while the current unit's state is active. */
void roboBattleFlowSetScriptIfActive(void) {
    extern void roboBattleFlowSetState(s32 level, const char *file, s32 line);
    BattleActor *currentBattleUnit;
    s32 currentUnitId;

    currentUnitId = func_00AA1928();
    currentBattleUnit = roboBattleUnitGet(currentUnitId, gRoboBattleFlowSourceFile, 0x16D);
    if (battleActorHasUnitHandle(currentBattleUnit) == 0) {
        assertFailed(gUnitHandleAssertMessage, gRoboBattleFlowSourceFile, 0x16F);
    }
    if (battleActorIsStateActive(currentBattleUnit) != 0) {
        gMovieScriptState = 1;
        roboBattleFlowSetState(0, gRoboBattleFlowSourceFile, 0x173);
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_state", func_00AB5270);

s32 entryQueueHasItems();

/* Sets the movie script state to 1 and the flow state to 0 when the entry queue is empty. */
void roboBattleFlowSetScriptOnIdle(void) {
    extern void roboBattleFlowSetState(s32 level, const char *file, s32 line);

    if (entryQueueHasItems() == 0) {
        gMovieScriptState = 1;
        roboBattleFlowSetState(0, gRoboBattleFlowSourceFile, 0x1AF);
    }
}

/* Ends the attack sequence, sets the movie script state to 1 and the flow state to 0. */
void roboBattleFlowRunSeqSetScript(void) {
    extern void roboBattleFlowSetState(s32 level, const char *file, s32 line);

    roboAttackSeqEnd();
    gMovieScriptState = 1;
    roboBattleFlowSetState(0, gRoboBattleFlowSourceFile, 0x1BA);
}

/* Sets the movie script state to 1 and the flow state to 0 when no sound slot is busy. */
void roboBattleFlowSetScriptOnFlag(void) {
    extern void roboBattleFlowSetState(s32 level, const char *file, s32 line);

    if (soundSlotsAllFree() != 0) {
        gMovieScriptState = 1;
        roboBattleFlowSetState(0, gRoboBattleFlowSourceFile, 0x1C3);
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_state", func_00AB54C0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_state", func_00AB5708);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_state", func_00AB58D0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_state", func_00AB5A00);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_state", roboBattleFlowSetState);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_state", func_00AB5BA8);

s32 padPressedAll(PadRecord *padPortData, s32 mask);

/* 1 when circle, cross, select or start is pressed on pad 0 (the skip buttons), else 0. */
s32 roboBattleFlowSkipRequested(void) {
    PadRecord *padPortData;
    s32 skipRequested;

    padPortData = padGetPortData(0);
    if ((padPressedAll(padPortData, PAD_CIRCLE) != 0) || (padPressedAll(padPortData, PAD_CROSS) != 0) || (padPressedAll(padPortData, PAD_SELECT) != 0) || (skipRequested = padPressedAll(padPortData, PAD_START), (skipRequested != 0))) {
        skipRequested = 1;
    }
    return skipRequested;
}

/* Clears the three flow slots and sets the flow phase to 2. */
void roboBattleFlowResetSlots(void) {
    extern void *memset(void *dest, s32 value, s32 size);
    RoboBattleFlowState *flow = &gRoboBattleFlowState;

    memset(flow->flowSlots, 0, sizeof(flow->flowSlots));
    flow->flowPhase = 2;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_state", func_00AB5D10);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_state", func_00AB5DE0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_state", func_00AB5EA0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_state", func_00AB6010);

void roboBattleEndedSet();
s32 RgDispModelIsBusy();

/* Once the display model is idle, reserves every battle unit, marks the battle ended and sets the movie script
 * state to 7 (kept: the state value is the original's). */
void roboBattleFlowFinishAllUnits(void) {
    s32 unitId;
    BattleActor *battleUnit;

    if (RgDispModelIsBusy() == 0) {
        for (unitId = 0; unitId < ROBO_BATTLE_UNIT_COUNT; unitId++) {
            battleUnit = roboBattleUnitGet(unitId, gRoboBattleFlowSourceFile, 0x3D2);
            roboBattleReserveReplace(battleUnit);
        }
        roboBattleEndedSet();
        gMovieScriptState = 7;
    }
}

/* The movie script state. */
s32 scGetMovieScriptState(void) {
    return gMovieScriptState;
}

s32 scGetMovieScriptState(void);

/* 1 when the movie script state is 0 (the movie script is not waiting). */
s32 scWaitParseMovieScript(void) {
    return scGetMovieScriptState() == 0;
}
