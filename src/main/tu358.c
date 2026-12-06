#include "common.h"

typedef float f32;

typedef signed char s8;

typedef unsigned char u8;

typedef struct NjPlaneBuffer {
    u8 planeAndMatrix[0xC0];
} NjPlaneBuffer;

typedef int s32;

typedef struct ScenePlaneRecord {
    f32 anchorX;
    f32 anchorY;
    u8 unmodeled_0008[0x138 - 0x8];
    s32 gaugeCurrent;
    s32 gaugeMaximum;
    u8 unmodeled_0140[0xCE0 - 0x140];
    s8 displayMode;
} ScenePlaneRecord;

f32 xglSin(f32);
void njPlaneInit(void *plane);
void njPlaneSetTint(void *plane, f32 r, f32 g, f32 b);
void njPlaneSetLevel(void *plane, f32 level);
void njPlaneSetMode(void *plane, s32 mode);
void njPlaneSetOrigin(void *plane, f32 x, f32 y);
void njPlaneSetOffset(void *plane, f32 x, f32 y);
void njPlaneSubmitGsRecords(void *plane);
ScenePlaneRecord *slotRecordFetch(s32 index);
extern f32 sceneTimer;
static f32 menuWepSpPanelRingLevel;

/* Draws the eight-plane glow ring around scene plane record `panelIndex`.
 * Slots 0..2 use the left anchor (+48, +13); the others use (-30, -40) and
 * draw the ring only in display mode 2 and up. The ring pulses with sceneTimer
 * and is red when the gauge is full, grey at 80 percent or more. */
void menuWepSpPanelGlowDraw(s32 panelIndex) {
    NjPlaneBuffer ringPlanes[8];
    ScenePlaneRecord *panel;
    s32 isLeftSide;
    s32 i;

    isLeftSide = panelIndex < 3;
    menuWepSpPanelRingLevel = (xglSin(sceneTimer) + 2.0f) * 4.0f;
    for (i = 0; i < 8; i++) {
        njPlaneInit(&ringPlanes[i]);
        njPlaneSetTint(&ringPlanes[i], 128.0f, 0.0f, 0.0f);
        njPlaneSetLevel(&ringPlanes[i], menuWepSpPanelRingLevel);
        njPlaneSetMode(&ringPlanes[i], 0x20);
        if (isLeftSide) {
            njPlaneSetOrigin(&ringPlanes[i], 54.0f, 8.0f);
        } else {
            njPlaneSetOrigin(&ringPlanes[i], 60.0f, 8.0f);
        }
    }
    panel = slotRecordFetch(panelIndex);
    if (isLeftSide) {
        njPlaneSetOffset(&ringPlanes[0], panel->anchorX + 48.0f - 2.0f, panel->anchorY + 13.0f);
        njPlaneSetOffset(&ringPlanes[1], panel->anchorX + 48.0f, panel->anchorY + 13.0f - 2.0f);
        njPlaneSetOffset(&ringPlanes[2], panel->anchorX + 48.0f + 2.0f, panel->anchorY + 13.0f);
        njPlaneSetOffset(&ringPlanes[3], panel->anchorX + 48.0f, panel->anchorY + 13.0f + 2.0f);
        njPlaneSetOffset(&ringPlanes[4], panel->anchorX + 48.0f - 1.0f, panel->anchorY + 13.0f - 1.0f);
        njPlaneSetOffset(&ringPlanes[5], panel->anchorX + 48.0f + 1.0f, panel->anchorY + 13.0f - 1.0f);
        njPlaneSetOffset(&ringPlanes[6], panel->anchorX + 48.0f + 1.0f, panel->anchorY + 13.0f + 1.0f);
        njPlaneSetOffset(&ringPlanes[7], panel->anchorX + 48.0f - 1.0f, panel->anchorY + 13.0f + 1.0f);
        /* kept: the int-to-float conversions compare the gauge as float */
        if (panel->gaugeCurrent == panel->gaugeMaximum) {
            for (i = 0; i < 8; i++) {
                njPlaneSetTint(&ringPlanes[i], 128.0f, 0.0f, 0.0f);
                njPlaneSubmitGsRecords(&ringPlanes[i]);
            }
        } else if ((f32) panel->gaugeMaximum * 0.8f <= (f32) panel->gaugeCurrent) {
            for (i = 0; i < 8; i++) {
                njPlaneSetTint(&ringPlanes[i], 64.0f, 64.0f, 64.0f);
                njPlaneSubmitGsRecords(&ringPlanes[i]);
            }
        }
    } else {
        njPlaneSetOffset(&ringPlanes[0], panel->anchorX - 30.0f - 2.0f, panel->anchorY - 40.0f);
        njPlaneSetOffset(&ringPlanes[1], panel->anchorX - 30.0f, panel->anchorY - 40.0f - 2.0f);
        njPlaneSetOffset(&ringPlanes[2], panel->anchorX - 30.0f + 2.0f, panel->anchorY - 40.0f);
        njPlaneSetOffset(&ringPlanes[3], panel->anchorX - 30.0f, panel->anchorY - 40.0f + 2.0f);
        njPlaneSetOffset(&ringPlanes[4], panel->anchorX - 30.0f - 1.0f, panel->anchorY - 40.0f - 1.0f);
        njPlaneSetOffset(&ringPlanes[5], panel->anchorX - 30.0f + 1.0f, panel->anchorY - 40.0f - 1.0f);
        njPlaneSetOffset(&ringPlanes[6], panel->anchorX - 30.0f + 1.0f, panel->anchorY - 40.0f + 1.0f);
        njPlaneSetOffset(&ringPlanes[7], panel->anchorX - 30.0f - 1.0f, panel->anchorY - 40.0f + 1.0f);
        if (panel->displayMode >= 2) {
            if (panel->gaugeCurrent == panel->gaugeMaximum) {
                for (i = 0; i < 8; i++) {
                    njPlaneSetTint(&ringPlanes[i], 128.0f, 0.0f, 0.0f);
                    njPlaneSubmitGsRecords(&ringPlanes[i]);
                }
            } else if ((f32) panel->gaugeMaximum * 0.8f <= (f32) panel->gaugeCurrent) {
                for (i = 0; i < 8; i++) {
                    njPlaneSetTint(&ringPlanes[i], 64.0f, 64.0f, 64.0f);
                    njPlaneSubmitGsRecords(&ringPlanes[i]);
                }
            }
        }
    }
}

s32 func_002B9050();

void menuWepSpPanelReset(void) {
    func_002B9050();
}

void sceneWordTableStore();
s32 valueTableSet();
s32 sceneFlagRequestAcknowledge();

/* Applies a 32-panelIndex value table: the leading run of non-zero slots is set with
 * its value through sceneWordTableStore, and every panelIndex from the first clear one on is cleared. */
s32 menuWepSpPanelApplySlots(s32 *activeSlotLevels) {
    s32 i;
    s32 prefixEnded;

    prefixEnded = 0;
    for (i = 0; i < 32; i++) {
        if (activeSlotLevels[i] != 0 && prefixEnded == 0) {
            sceneWordTableStore(i, activeSlotLevels[i], 0);
            /* kept: activeSlotLevels[i] is read again after the call, the reload decides the branch */
            if (activeSlotLevels[i] == 0) {
                valueTableSet(i, 0);
            } else {
                valueTableSet(i, 1);
            }
        } else {
            sceneWordTableStore(i, 0, 1);
            prefixEnded = 1;
            valueTableSet(i, 0);
        }
    }
    return sceneFlagRequestAcknowledge();
}

void menuWepSpPanelResetTable(void) {
    valueTableSet();
}

s32 sceneSlotEnable();
s32 slotSetFlagPositive(s32, s32);

s32 menuWepSpPanelSetActive(s32 battleSlot, s32 unused_arg1, s32 active) {
    s32 result;

    result = sceneSlotEnable();
    slotSetFlagPositive(battleSlot, active);
    return result;
}

s32 slotActivityModeSet();
s32 sceneSlotQueuePop(s32);

void menuWepSpPanelSetLimitState(s32 limitReached) {
    s32 clamped;

    clamped = limitReached;
    if (clamped < 0) {
        clamped = 0;
    }
    if (clamped >= 2) {
        clamped = 1;
    }
    slotActivityModeSet(clamped, 3);
    sceneSlotQueuePop(clamped);
}

void menuWepSpPanelSetAltState(s32 requestedState) {
    s32 clamped;

    clamped = requestedState;
    if (requestedState < 0) {
        clamped = 0;
    }
    if (clamped >= 2) {
        clamped = 1;
    }
    slotActivityModeSet(clamped, 4);
}

s32 sceneSlotActivate();

void menuWepSpPanelSetLimitIndex(s32 limitReached) {
    s32 clamped;

    clamped = limitReached;
    if (limitReached < 0) {
        clamped = 0;
    }
    if (clamped >= 2) {
        clamped = 1;
    }
    sceneSlotActivate(clamped);
}

/* .sbss, autobss: the uninitialized data of this file, in address order. */
f32 sceneTimer;
