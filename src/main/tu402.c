#include "common.h"

typedef int s32;

s32 effectPoolModeSet(s32);
s32 effectPoolSetTails(s32);

void stateApplyEnableLevel(s32 ownerHandle, s32 level) {
    effectPoolSetTails(level);
    effectPoolModeSet(ownerHandle);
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

void sceneWordTableStore();
s32 valueTableSet();

/* Stores the leading run of non-zero slot values and clears every slot from the first zero slot on. */
void valueTableStorePrefix(s32 *slotLevels) {
    s32 i;
    s32 runEnded;

    runEnded = 0;
    for (i = 0; i < 12; i++) {
        if (slotLevels[i] != 0 && runEnded == 0) {
            sceneWordTableStore(i, slotLevels[i], 1);
            /* kept: the re-test of the stored slot decides the emitted order. */
            if (slotLevels[i] == 0) {
                valueTableSet(i, 0);
            } else {
                valueTableSet(i, 1);
            }
        } else {
            sceneWordTableStore(i, 0, 1);
            runEnded = 1;
            valueTableSet(i, 0);
        }
    }
}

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

/* .bss: one 32-byte block. Word 0 is the pending counter value; tu401's asm reads word 1 as gPublishMaskStorage and
   words 3..7 as gPublishedCountStorage (inner labels of this block). */
s32 gPendingCounterValue[8];
