/*
 * Battle overlay original TU 34: 0x00a8d0f8..0x00a8d218 (5 functions)
 */
#include "common.h"
#include "shared.h"
#include "main/battle_shared.h"

#include "main/pad_data.h"
#include "main/tu374.h"

int seVoiceIsEnabled(void);

/* VM native: marks the voice busy while the voice is enabled and circle is not pressed. */
int sbNativeVoiceBusy(int thread, int *busyFlag)
{
    if (seVoiceIsEnabled() != 0 && !(PadData[0].directionPressed & PAD_CIRCLE)) {
        *busyFlag = 1;
    }
    return 1;
}

void seVoiceDisable(void);

/* VM native: disables the voice and returns 1. */
s32 sbNativeSeVoiceStop(void) {
    seVoiceDisable();
    return 1;
}

/* Returns the thread slot saved by the scheduler, or -1 when no slot is saved. */
s32 sbSavedThreadSlotGet(void) {
    if (!(gSbThreadBlock.threadFlags & SB_THREAD_SLOT_SAVED)) {
        return -1;
    }
    return gSbThreadBlock.currentThreadSlot;
}

int vmArgGet(int thread, int index);
s32 seVoiceSetCurrent(s32);

/* VM native: sets the voice origin from arguments 1 (x) and 2 (y), then sets current voice 1. */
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

/* Clears the current voice (voice 0). */
void seVoiceClearCurrent(void) {
    seVoiceSetCurrent(0);
}
