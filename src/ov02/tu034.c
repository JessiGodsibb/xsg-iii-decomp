/*
 * OV02 original TU 34: 0x00a8d0f8..0x00a8d218 (5 functions)
 */
#include "common.h"
#include "main/battle_shared.h"

#include "main/tu007.h"

extern PadRecord gPadPortRecords[2];
int seVoiceIsEnabled(void);

int sbNativeVoiceBusy(int thread, int *busyFlag)
{
    if (seVoiceIsEnabled() != 0 && !(gPadPortRecords[0].directionPressed & 0x20)) {
        *busyFlag = 1;
    }
    return 1;
}

typedef int s32;
void seVoiceDisable(void);

s32 sbNativeSeVoiceStop(void) {
    seVoiceDisable();
    return 1;
}

s32 sbSavedThreadSlotGet(void) {
    if (!(gSbThreadBlock.threadFlags & SB_THREAD_SLOT_SAVED)) {
        return -1;
    }
    return gSbThreadBlock.currentThreadSlot;
}

typedef union VoicePosition {
    float floats[4];
    unsigned long long doublewords[2];
} VoicePosition;
/* Takes the SeVoicePoint of main/tu374 by value. Passed as the doubleword here: with the struct type the load is not in
 * the delay slot of the call (11 words differ). */
void seVoiceBankSetOrigin(unsigned long long position);

int vmArgGet(int thread, int index);
s32 seVoiceSetCurrent(s32);

int sbNativeVoicePosition(int thread)
{
    VoicePosition position;
    int x = vmArgGet(thread, 1);
    int y = vmArgGet(thread, 2);

    position.floats[1] = y;
    position.floats[0] = x;
    seVoiceBankSetOrigin(position.doublewords[0]);
    seVoiceSetCurrent(1);
    return 1;
}

void seVoiceClearCurrent(void) {
    seVoiceSetCurrent(0);
}
