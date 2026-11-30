/*
 * OV02 original TU 34: 0x00a8d0f8..0x00a8d218 (5 functions)
 */
#include "common.h"
#include "main/battle_shared.h"

INCLUDE_ASM("asm/nonmatchings/ov02/tu034", func_00A8D0F8);

typedef int s32;
s32 seVoiceDisable();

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

INCLUDE_ASM("asm/nonmatchings/ov02/tu034", func_00A8D188);

s32 seVoiceSetCurrent(s32);

void seVoiceClearCurrent(void) {
    seVoiceSetCurrent(0);
}
