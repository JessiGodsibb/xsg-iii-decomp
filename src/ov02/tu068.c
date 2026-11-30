/*
 * OV02 original TU 68: 0x00a9ff28..0x00aa00f8 (3 functions)
 */
#include "common.h"
#include "ov02/robo_battle_table.h"
#include "main/xgl_render.h"

typedef int s32;
s32 func_001B60B8();
void xcBlockClear(void *block);
void func_001B70F0();
s32 sbBaseBlockIdGet();
void xglSleep();
/* Four-word command record filled in place and handed to xcBlockClear/func_001B70F0. */
typedef struct Ov02CommandRecord {
    s32 commandHandle;    /* 0x00: written by xcBlockClear, cleared before the send */
    s32 command;          /* 0x04: command word, 0x06020001 */
    s32 soundTableBase;   /* 0x08: result of sbBaseBlockIdGet */
    s32 reserved;         /* 0x0C: always zero */
} Ov02CommandRecord;

void ov02SendCommandAndWait(void) {
    Ov02CommandRecord commandRecord;
    /* The volatile pad keeps the frame layout of the original; it is not data. */
    volatile unsigned int stackPad;

    xcBlockClear(&commandRecord.commandHandle);
    commandRecord.commandHandle = 0;
    commandRecord.command = 0x06020001;
    commandRecord.reserved = 0;
    commandRecord.soundTableBase = sbBaseBlockIdGet();
    func_001B70F0(&commandRecord.commandHandle);
    while (func_001B60B8(0) != 0) {
        xglSleep();
    }
}

void battleResultReset();
void gifStateResetTimings();
void advanceInit();
void func_00A81558();
void ov02RecordQueueClear();
void ov02RecordNoOp();
void sceneStateReset();
void monsReadyCountReset();
void func_00A88B50();
void targetingSlotTablesReset();
void battleTablesReset();
void battleVPadReset();
void sbScriptImageInit();
void monsCommandQueuesInit();
void func_00A92CB0();
void soundToggleReset();
void battleEntryClearPools();
void soundSlotsInit();
void roboUnitTableSerialBump();
void roboOrderReset();
void roboAttackSeqClear();
void ov02ArmedTriggerReset();
void unitCommandSlotsReset();
void battleSourceTableInit();
void seInitFlagClearThunk();
void roboBattleFlowInit();
void *memset(void *dest, s32 value, unsigned int count);
void battleResetCallbacksAndTables();
void unitInit();

void ov02BattleStateReset(void) {
    memset(&gRoboBattleTable, 0, sizeof(RoboBattleTable));
    soundSlotsInit();
    battleResetCallbacksAndTables();
    monsReadyCountReset();
    battleVPadReset();
    func_00A92CB0();
    soundToggleReset();
    ov02RecordNoOp();
    func_00A81558();
    battleEntryClearPools();
    func_00A88B50();
    unitInit();
    battleTablesReset();
    sbScriptImageInit();
    advanceInit();
    monsCommandQueuesInit();
    ov02RecordQueueClear();
    targetingSlotTablesReset();
    sceneStateReset();
    seInitFlagClearThunk();
    roboBattleFlowInit();
    battleResultReset();
    roboAttackSeqClear();
    ov02ArmedTriggerReset();
    roboOrderReset();
    unitCommandSlotsReset();
    battleSourceTableInit();
    gifStateResetTimings();
    roboUnitTableSerialBump();
}

/* The final-packet callback slot this reset clears. */
#define RENDER_FINAL_CALLBACK_BATTLE 9
extern XglRenderStateBlock D_004C8390;      /* main render state block */
void roboScriptReleaseThreads(void);
void calcPara2Org(void);
void soundSlotsShutdown(void);
void func_00AA2420(BattleActor *actor, s32 flag);
void monsRecordDestroy(RoboBattleState *state);
void battleSourceTableInitWithCallback(void);

void ov02BattleShutdown(void) {
    s32 i;

    roboScriptReleaseThreads();
    D_004C8390.finalPacketCallbacks[RENDER_FINAL_CALLBACK_BATTLE] = 0;
    calcPara2Org();
    for (i = 0; i < ROBO_BATTLE_UNIT_COUNT; i++) {
        func_00AA2420(&gRoboBattleTable.units[i], 0);
    }
    monsRecordDestroy(&gRoboBattleTable.state);
    battleSourceTableInitWithCallback();
    soundSlotsShutdown();
}
