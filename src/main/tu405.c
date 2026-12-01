#include "common.h"

INCLUDE_ASM("asm/main/nonmatchings/tu405", func_002E6580);

typedef int s32;
typedef signed char s8;
s32 drawPlaneBlockInit();
s32 drawSceneLayoutSetText();
s32 drawSetFlagA(s32);
s32 drawSetFlagB(s32);

void entryPrepareStart(s32 entryUnitId, s32 entryDrawFlagB, s32 entryDrawFlagA) {
    drawPlaneBlockInit();
    drawSetFlagA(entryDrawFlagA);
    drawSetFlagB(entryDrawFlagB);
    drawSceneLayoutSetText(entryUnitId);
}

void sceneEntryStopCurrent(void) {
    drawPlaneBlockInit();
    drawSceneLayoutSetText(0);
}

s32 seVoiceSlotBind();

void entrySyncStep(void) {
    seVoiceSlotBind();
}

s32 seVoiceSlotsReset();

void entryResetSeVoiceSlots(void) {
    seVoiceSlotsReset();
}

s32 sceneLinkStateSetEnabled();
s32 sceneLinkSetFlag44(s8);

void entrySetCodeAndFlush(s8 sceneLinkCode) {
    sceneLinkSetFlag44(sceneLinkCode);
    sceneLinkStateSetEnabled();
}

s32 sceneLinkStateClearCounters();

void entryCommitStep(void) {
    sceneLinkStateClearCounters();
}

INCLUDE_ASM("asm/main/nonmatchings/tu405", func_002E6880);
