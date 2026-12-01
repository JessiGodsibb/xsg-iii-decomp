/*
 * OV02 original TU 23: 0x00a8abb0..0x00a8ac10 (3 functions)
 */
#include "common.h"
#include "main/tu361.h"
#include "ov02/tu023.h"

typedef int s32;

void ov02ResetEventFlags(void) {
    sceneStateClear();
}

void ov02SetEventFlag(char *text) {
    if (text != 0) {
        sceneStateSetup(text, 0, 0);
    }
}

void ov02ResetEventFlagsNow(void) {
    sceneStateClear();
}
