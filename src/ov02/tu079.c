/*
 * OV02 original TU 79: 0x00aab628..0x00aabbc8 (5 functions)
 */
#include "common.h"
#include "shared.h"

typedef int s32;
typedef struct Ov02ArmedTrigger {
    AlignedVector4 vectors[4];              /* +0x00: copies of gDefaultSpringOffset after arming is reset */
    float unk_40;
    float unk_44;
    s32 unk_48;                             /* +0x48: -1 after a reset */
    s32 unk_4C;                             /* +0x4C: -1 after a reset */
    s32 armed;
    s32 active;
    unsigned char unmodeled_58[0x60 - 0x58];  /* the reset clears 0x60 bytes */
} Ov02ArmedTrigger;

extern Ov02ArmedTrigger gOv02ArmedTrigger;
extern s32 D_00AB83D4;
void func_00AABC28(void);

INCLUDE_ASM("asm/nonmatchings/ov02/tu079", func_00AAB628);

INCLUDE_ASM("asm/nonmatchings/ov02/tu079", ov02ArmedTriggerReset);

void func_00AAB798(void)
{
    /* Held in a local so the address is formed ahead of the test: with direct member access the function is 13 words, not 16. */
    Ov02ArmedTrigger *trigger = &gOv02ArmedTrigger;

    if (D_00AB83D4 != 0) {
        func_00AABC28();
        trigger->active = 1;
    }
}

void battleUpdateStep();

void ov02FlagPoll(void) {
    s32 isArmed;

    if (gOv02ArmedTrigger.active != 0) {
        gOv02ArmedTrigger.active = 0;
    } else {
        isArmed = gOv02ArmedTrigger.armed != 0;
        /* The do/while(0) keeps the call out of tail position; plain if/else changes the frame. */
        do { if (isArmed) { battleUpdateStep(); } } while (0);
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu079", func_00AAB820);
