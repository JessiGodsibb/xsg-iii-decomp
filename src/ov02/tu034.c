/*
 * OV02 original TU 34: 0x00a8d0f8..0x00a8d218 (5 functions)
 */
#include "common.h"
#include "shared.h"
#include "main/battle_shared.h"

#include "main/pad_data.h"
#include "main/tu374.h"

int seVoiceIsEnabled(void);

int sbNativeVoiceBusy(int thread, int *busyFlag)
{
    if (seVoiceIsEnabled() != 0 && !(PadData[0].directionPressed & PAD_CIRCLE)) {
        *busyFlag = 1;
    }
    return 1;
}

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

int vmArgGet(int thread, int index);
s32 seVoiceSetCurrent(s32);

int sbNativeVoicePosition(int thread)
{
    SeVoiceOrigin position;
    int x = vmArgGet(thread, 1);
    int y = vmArgGet(thread, 2);

    position.y = y;
    position.x = x;
    seVoiceBankSetOrigin(position);
    seVoiceSetCurrent(1);
    return 1;
}

void seVoiceClearCurrent(void) {
    seVoiceSetCurrent(0);
}
