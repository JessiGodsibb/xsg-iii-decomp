/*
 * Battle overlay original TU 33: 0x00a8d018..0x00a8d0f8 (3 functions)
 */
#include "common.h"
#include "ov02/scene_layout_text.h"

struct SbThread;
int vmArgGet(struct SbThread *thread, int argIndex);
int vmKeyedEntryGet(struct SbThread *thread, int key);

/* VM native: sets the event flag whose text is the keyed entry named by argument 1. */
int sbNativeFlagSetByKey(struct SbThread *call)
{
    battleSetEventFlag((char *) vmKeyedEntryGet(call, vmArgGet(call, 1)));
    return 1;
}

typedef int s32;

/* VM native: resets all event flags at once and returns 1. */
s32 sbNativeFlagReset(void) {
    battleResetEventFlagsNow();
    return 1;
}

s32 seVoiceTextStart(s32, s32, s32);
s32 seVoiceEnable();

/* VM native: starts a voice text at (argument 1, argument 2) for the keyed entry named by argument 3, then enables the voice. */
s32 sbNativeSeVoicePlay(struct SbThread *thread) {
    s32 textX;
    s32 textY;
    int entryKey;
    int textSource;

    textX = vmArgGet(thread, 1);
    textY = vmArgGet(thread, 2);
    entryKey = vmArgGet(thread, 3);
    textSource = vmKeyedEntryGet(thread, entryKey);
    seVoiceTextStart(textX, textY, textSource);
    seVoiceEnable();
    return 1;
}
