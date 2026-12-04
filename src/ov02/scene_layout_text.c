/*
 * OV02 original TU 23: 0x00a8abb0..0x00a8ac10 (3 functions)
 */
#include "common.h"
#include "main/tu361.h"
#include "ov02/scene_layout_text.h"

/* Clears the scene layout text (sceneStateClear). Called by the battle sequence (tu045, tu000) and scene_load. */
void battleResetEventFlags(void) {
    sceneStateClear();
}

/* Shows a string-table text as the scene layout text (sceneStateSetup with both draw flags 0). Used by sbNativeFlagSetByKey and scene_load. */
void battleSetEventFlag(char *text) {
    if (text != 0) {
        sceneStateSetup(text, 0, 0);
    }
}

/* Same body as battleResetEventFlags: clears the scene layout text at once; called from tu000 and scene_load. */
void battleResetEventFlagsNow(void) {
    sceneStateClear();
}
