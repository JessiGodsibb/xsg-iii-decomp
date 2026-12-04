/*
 * OV02 original TU 90: 0x00ab1918..0x00ab1a40 (8 functions)
 */
#include "common.h"
#include "shared.h"
#include "ov02/tu090.h"
#include "ov02/tu048.h"
#include "main/sound_driver.h"

/* Sound object record; the bound unit pointer sits at 0xA0. */
typedef struct SeEmitter {
    unsigned char unk_00[0xA0];
    void *boundUnit;
} SeEmitter;

static s32 gSeInitialized = 0;

void seResetInitialized(void) {
    gSeInitialized = 0;
}

void seInitOnce(void) {
    if (gSeInitialized == 0) {
        soundSlotSystemInit();
        gSeInitialized = 1;
    }
}

void seBindObjectSound(SeEmitter *emitter, void *bank) {
    seInitOnce();
    unitSoundSlotAssign(emitter->boundUnit, bank);
}

void seSetSoundStateValue(void *bank) {
    seInitOnce();
    soundSlotStateSet(bank);
}

void seSetStateIndex(void *bank) {
    seInitOnce();
    soundSlotLoadEvent(bank);
}

s32 seReleaseIfReady(void) {
    s32 isReady;

    isReady = soundSlotLoadUpdate();
    if (isReady != 0) {
        seResetInitialized();
        isReady = 1;
    }
    return isReady;
}

void seStartDefaultVoice(s32 voice) {
    seVoiceStartDefault(voice);
}

void seNoOpCallback(void) {

}
