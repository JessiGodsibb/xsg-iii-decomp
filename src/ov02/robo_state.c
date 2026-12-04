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

static RoboBattleFlowState gRoboBattleFlowState;

const s32 gRoboBonusLevelThresholds[4] = { 80, 95, 100, 0 };
const char gRoboBattleFlowSourceFile[24] = "robo_state.euc.c";
const char gRoboBonusLevelAssertMessage[24] = "1 <= nBonusLevel";
const char gRoboAnimaBonusFormat[24] = "%s ANIMA BONUS point:%d";
/* JP: 演出スキップ
 * EN: Effect skip */
const char gRoboEffectSkipText[16] = "\261\351\275\320\245\271\245\255\245\303\245\327";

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
        assertFailed("RoboIsEnable(pRobo)", gRoboBattleFlowSourceFile, 0x157);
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

/* Forward declarations for the flow state table below (functions defined later in this file, or asm). */
void func_00AB4D98(void);
void func_00AB5270(void);
void func_00AB54C0(void);
void func_00AB5708(void);
void func_00AB58D0(void);
void roboBattleFlowSetScriptIfActive(void);
void roboBattleFlowSetScriptOnIdle(void);
void roboBattleFlowRunSeqSetScript(void);
void roboBattleFlowSetScriptOnFlag(void);
extern const char gRoboStateNameInput[];
extern const char gRoboStateNameBattleStart[];
extern const char gRoboStateNameAttackWait[];
extern const char gRoboStateNameMotionStandWait[];
extern const char gRoboStateNameWait[];
extern const char gRoboStateNameMotionStandNext[];
extern const char gRoboStateNameChargeNext[];
extern const char gRoboStateNameFadeCompleteNext[];
extern const char gRoboStateNameAttackFinalNext[];
extern const char gRoboStateNameKaoguraCompleteNext[];
extern const char gRoboStateNamePlayerWin[];
extern const char gRoboStateNamePlayerLose[];
extern const char gRoboStateNamePlayerEscape[];

/* JP: イベントにつなぐため演出スキップ
 * EN: Effect skip to connect to the next event */
const char gRoboEventEffectSkipText[40] = "\245\244\245\331\245\363\245\310\244\313\244\304\244\312\244\260\244\277\244\341\261\351\275\320\245\271\245\255\245\303\245\327";
/* JP: ユーザー入力による演出スキップ
 * EN: Effect skip by user input */
const char gRoboUserEffectSkipText[32] = "\245\346\241\274\245\266\241\274\306\376\316\317\244\313\244\350\244\353\261\351\275\320\245\271\245\255\245\303\245\327";
const float gRoboFlowPositionDeltas[4] = { 0.0f, 0.0f, 50.0f, -75.0f };
const float gRoboFlowPositionLimits[4] = { 0.0f, 0.0f, 75.0f, 75.0f };
const void *const gRoboBattleFlowStateTable[40] = {
    roboBattleFlowStubEnter, roboBattleFlowStubLeave, gRoboStateNameInput,
    func_00AB4D98, roboBattleFlowStubLeave, gRoboStateNameBattleStart,
    roboBattleFlowTraceAttackIdle, roboBattleFlowStubLeave, gRoboStateNameAttackWait,
    roboBattleFlowFinishUnit, roboBattleFlowStubLeave, gRoboStateNameMotionStandWait,
    roboBattleFlowStubLeave, roboBattleFlowStubLeave, gRoboStateNameWait,
    roboBattleFlowSetScriptIfActive, roboBattleFlowStubLeave, gRoboStateNameMotionStandNext,
    func_00AB5270, roboBattleFlowStubLeave, gRoboStateNameChargeNext,
    roboBattleFlowSetScriptOnIdle, roboBattleFlowStubLeave, gRoboStateNameFadeCompleteNext,
    roboBattleFlowRunSeqSetScript, roboBattleFlowStubLeave, gRoboStateNameAttackFinalNext,
    roboBattleFlowSetScriptOnFlag, roboBattleFlowStubLeave, gRoboStateNameKaoguraCompleteNext,
    roboBattleFlowStubLeave, func_00AB54C0, gRoboStateNamePlayerWin,
    roboBattleFlowStubLeave, func_00AB5708, gRoboStateNamePlayerLose,
    roboBattleFlowStubLeave, func_00AB58D0, gRoboStateNamePlayerEscape,
    0
};
const char gRoboStateNamePlayerEscape[24] = "state_player_escape";
const char gRoboStateNamePlayerLose[24] = "state_player_lose";
const char gRoboStateNamePlayerWin[24] = "state_player_win";
const char gRoboStateNameKaoguraCompleteNext[32] = "state_kaogura_complete_next";
const char gRoboStateNameAttackFinalNext[24] = "state_attack_final_next";
const char gRoboStateNameFadeCompleteNext[32] = "state_fade_complete_next";
const char gRoboStateNameChargeNext[24] = "state_charge_next";
const char gRoboStateNameMotionStandNext[24] = "state_motion_stand_next";
const char gRoboStateNameWait[16] = "state_wait";
const char gRoboStateNameMotionStandWait[24] = "state_motion_stand_wait";
const char gRoboStateNameAttackWait[24] = "state_attack_wait";
const char gRoboStateNameBattleStart[24] = "state_battle_start";
const char gRoboStateNameInput[16] = "state_input";
const char gRoboStateAssertMessage[24] = "eState < RSTATE_NUM";
/* JP: 全員行動終了。リスト更新
 * EN: All units have finished acting. Updating the list. */
const char gRoboAllUnitsDoneText[32] = "\301\264\260\367\271\324\306\260\275\252\316\273\241\243\245\352\245\271\245\310\271\271\277\267";
const char gRoboReserveRequestFormat[16] = "reserver req %d";

extern s32 gMovieScriptState;

/* Sets the movie script state to 1 and the flow state to 0 while the current unit's state is active. */
void roboBattleFlowSetScriptIfActive(void) {
    extern void roboBattleFlowSetState(s32 level, const char *file, s32 line);
    BattleActor *currentBattleUnit;
    s32 currentUnitId;

    currentUnitId = func_00AA1928();
    currentBattleUnit = roboBattleUnitGet(currentUnitId, gRoboBattleFlowSourceFile, 0x16D);
    if (battleActorHasUnitHandle(currentBattleUnit) == 0) {
        assertFailed("RoboIsEnable(pRobo)", gRoboBattleFlowSourceFile, 0x16F);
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

/* .bss: the uninitialized data of this file, in address order. */
static RoboBattleFlowState gRoboBattleFlowState;
