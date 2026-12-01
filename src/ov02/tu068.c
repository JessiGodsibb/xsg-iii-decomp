/*
 * OV02 original TU 68: 0x00a9ff28..0x00aa00f8 (3 functions)
 */
#include "common.h"
#include "ov02/robo_battle_table.h"
#include "main/xgl_render.h"
#include "ov02/tu000.h"
#include "ov02/calc.h"
#include "ov02/unit_side_table.h"
#include "ov02/tu030.h"
#include "ov02/boost_gauge.h"
#include "ov02/tu044.h"
#include "ov02/mons_slot.h"
#include "ov02/tu008.h"
#include "ov02/tu043.h"
#include "ov02/tu016.h"
#include "ov02/tu048.h"
#include "ov02/tu019.h"
#include "ov02/unit_tbl.h"
#include "ov02/tu065.h"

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
void roboUnitTableSerialBump();
void roboOrderReset();
void roboAttackSeqClear();
void ov02ArmedTriggerReset();
void unitCommandSlotsReset();
void battleSourceTableInit();
void seInitFlagClearThunk();
void roboBattleFlowInit();
void *memset(void *dest, s32 value, unsigned int count);

void ov02BattleStateReset(void) {
    memset(&gRoboBattleTable, 0, sizeof(RoboBattleTable));
    soundSlotsInit();
    battleResetCallbacksAndTables();
    monsReadyCountReset();
    battleVPadReset();
    soundSlotSystemReset();
    soundToggleReset();
    ov02RecordNoOp();
    boostGaugeTableInit();
    battleEntryClearPools();
    monsSlotsReset();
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

extern XglRenderStateBlock D_004C8390;      /* main render state block */
void roboScriptReleaseThreads(void);
void soundSlotsShutdown(void);
void battleActorRemove(BattleActor *actor, s32 flag);
void monsRecordDestroy(RoboBattleState *state);
void battleSourceTableInitWithCallback(void);

void ov02BattleShutdown(void) {
    s32 i;

    roboScriptReleaseThreads();
    D_004C8390.finalPacketCallbacks[RENDER_FINAL_CALLBACK_BATTLE] = 0;
    calcPara2Org();
    for (i = 0; i < ROBO_BATTLE_UNIT_COUNT; i++) {
        battleActorRemove(&gRoboBattleTable.units[i], 0);
    }
    monsRecordDestroy(&gRoboBattleTable.state);
    battleSourceTableInitWithCallback();
    soundSlotsShutdown();
}
