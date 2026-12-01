#include "common.h"

typedef int s32;

s32 planeSlotSubmit(s32, s32, s32, s32);

void blockSubmitPlain(s32 submitHandle, s32 blockId, s32 submitValue) {
    planeSlotSubmit(submitHandle, blockId, 0, submitValue);
}

/* Submits blockId to planeSlotSubmit with submitValue clamped to a byte: a value of zero or
 * less becomes 2. submitFlags goes in the fourth argument. */
void blockSubmitWithLevel(s32 submitHandle, s32 blockId, s32 submitFlags, s32 submitValue) {
    if (submitValue <= 0) {
        submitValue = 2;
    }
    planeSlotSubmit(submitHandle, blockId, (signed char) submitValue, submitFlags);
}

s32 digitDisplaySetValue(s32, s32, s32, s32);

void listSubmitPlain(s32 submitHandle, s32 listId, s32 submitValue) {
    digitDisplaySetValue(submitHandle, listId, 0, submitValue);
}
