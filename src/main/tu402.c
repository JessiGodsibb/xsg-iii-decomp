#include "common.h"

typedef int s32;

s32 func_002BB450(s32);

s32 effectPoolSetTails(s32);

void stateApplyEnableLevel(s32 ownerHandle, s32 level) {
    effectPoolSetTails(level);
    func_002BB450(ownerHandle);
}

s32 func_002B9050();

s32 planeSlotsReset();

void stateResetSystems(void) {
    func_002B9050();
    planeSlotsReset();
}

s32 sceneCounterLimitReset();

void effectPoolResetCounters(void) {
    sceneCounterLimitReset();
}

INCLUDE_ASM("asm/main/nonmatchings/tu402", func_002E63B0);

extern s32 gPendingCounterValue[];

s32 counterSet(void);

void pendingValueCommit(s32 pendingCounterValue) {
    gPendingCounterValue[0] = pendingCounterValue;
    counterSet();
}

s32 valueTableSet(void);

void slotEntryClear(void) {
    valueTableSet();
}

s32 sceneRecordsFill();

void recordListFlush(void) {
    sceneRecordsFill();
}

s32 digitDisplayStartPhase();

void recordQueueSetup(void) {
    digitDisplayStartPhase();
}

s32 planeSlotSubmit();

void recordSubmitPlain(s32 id, s32 submitValue, s32 submitFlags) {
    planeSlotSubmit(id, submitValue, 0, submitFlags);
}

void recordSubmitRelease(s32 id, s32 submitValue, s32 submitFlags) {
    planeSlotSubmit(id, submitValue, 2, submitFlags);
}

s32 digitDisplayCountDigits();

void recordQueueService(void) {
    digitDisplayCountDigits();
}

s32 digitDisplaySetValue();

void recordSubmitQueued(s32 id, s32 submitValue, s32 submitFlags) {
    digitDisplaySetValue(id, submitValue, 1, submitFlags);
}

s32 stateTailReset();

void seVoiceStateReset(void) {
    stateTailReset();
}

s32 auxSlotRegisterActor();

void ownerModeRequest(void) {
    auxSlotRegisterActor();
}
