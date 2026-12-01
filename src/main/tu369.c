#include "common.h"

#include "shared.h"
#include "main/njPlane.h"
#include "quadword.h"
#include "vu0_macro.h"
#include "main/xgl_2.h"
typedef int s32;

s32 memset();

/* Clears the 0x110-byte plane slot at planeSlot. */
void blockClear110(void *planeSlot) {
    memset(planeSlot, 0, 0x110);
}

/* One plane slot, 0x110 bytes. gPlaneSlotTable holds 5 groups of 32 slots, one group per owner actor. */
typedef struct PlaneSlot {
    void *actor;                            /* 0x00: owner actor key, 0 when free */
    u8 unk_04[0xC];
    NjPlane plane;                          /* 0x10 */
    u8 unk_90[0x40];
    DoublewordAlignedVector4 worldPosition; /* 0xD0 */
    f32 screenPos[2];                       /* 0xE0: cursor x and y */
    f32 level;                              /* 0xE8: plane level, 0..128 */
    f32 digitY[3];                          /* 0xEC: vertical offset of each digit */
    s32 onScreen;                           /* 0xF8 */
    s32 amount;                             /* 0xFC: the number shown */
    s32 lifeFrames;                         /* 0x100: 30 at submit, counts down */
    s8 digitSteps[3];                       /* 0x104 */
    s8 digitMask;                           /* 0x107: bit 2 shows digit 0, bit 1 digit 1, bit 0 digit 2 */
    s8 style;                               /* 0x108: 0..5, selects the tint and the offset */
    s8 liveState;                           /* 0x109: 0 free, 1 active, 2 emphasised */
    s8 animFrame;                           /* 0x10A */
    u8 unk_10b[5];
} PlaneSlot;

typedef struct PlaneSlotTable {
    PlaneSlot planeBank[5][32];
} PlaneSlotTable;

unsigned char gPlaneSlotTable[0x5D0380 - 0x5C5980]; /* PlaneSlotTable gPlaneSlots */

#define gPlaneSlots (*(PlaneSlotTable *) ((unsigned char *)&gPlaneSlotTable))

void blockClear110(void *planeSlot);
void njPlaneInit(NjPlane *plane);

/* Clears every plane slot and resets its plane record. */
void planeSlotsReset(void) {
    s32 groupNumber;
    s32 slotNumber;

    for (groupNumber = 0; groupNumber < 5; groupNumber++) {
        for (slotNumber = 0; slotNumber < 32; slotNumber++) {
            blockClear110(&gPlaneSlots.planeBank[groupNumber][slotNumber]);
            njPlaneInit(&gPlaneSlots.planeBank[groupNumber][slotNumber].plane);
            gPlaneSlots.planeBank[groupNumber][slotNumber].actor = 0;
        }
    }
}

/* The tail of a plane slot (0x100..0x10F), addressed as its own record: kept, the field offsets decide the emitted loads. */
typedef struct PlaneSlotTail {
    s32 lifeFrames;
    s8 digitSteps[3];
    s8 digitMask;
    s8 style;
    s8 liveState;
    s8 animFrame;
    u8 unk_10b[5];
} PlaneSlotTail;

/* Group world position (4 floats) of each group, read by planeGroupPositionGet. */
extern f32 D_005D0600[5][4];

typedef union PlaneKey {
    s32 key;
    void *actor;
} PlaneKey;

extern PlaneKey D_005D0650[5];
void xenoActorJointPointTransform(s32 actor, Vector4 *vector, s8 mode);
s32 XenoActorMulVector(s32 actor, s32 value, Vector4 *out, s32 count);
float MMathCalcDist(const Vector4 *first, const Vector4 *second);
float MMathMakeRandom2PI(void);
float xglSin(float angle);
float xglCos(float angle);

/*
 * Submits one plane marker for an actor: reuses the actor's group or takes a free one, then fills the first
 * free slot and starts its life at 30 frames. The scanned slots take the actor key too (kept: the store order).
 */
void planeSlotSubmit(s32 actor, s32 amount, s8 style, s32 digitMask) {
    s32 slotNumber;
    s32 planeGroup;
    AlignedVector4 snapshot;
    AlignedVector4 actorPointA;
    AlignedVector4 actorPointB;
    float markScale;
    float jitterX;
    float jitterY;
    float jitterZ;
    s32 planeSlotOffset;
    PlaneSlot *planeSlot;
    PlaneSlotTail *tail;
    s32 posOffsetX;
    s32 posOffsetY;
    s32 posOffsetZ;
    u8 *planeTableBytes;
    u8 *planeTableBase;
    s32 tailOffset;

    slotNumber = 0;
    if (amount < 0) {
        amount = 0;
    }
    planeGroup = 0;
    for (; slotNumber < 5; slotNumber++) {
        if (gPlaneSlots.planeBank[slotNumber][0].actor == (void *) actor) {
            planeGroup = slotNumber;
            break;
        }
    }
    if (slotNumber == 5) {
        for (slotNumber = 0; slotNumber < 5; slotNumber++) {
            if (gPlaneSlots.planeBank[slotNumber][0].actor == 0) {
                planeGroup = slotNumber;
                break;
            }
        }
    }
    for (slotNumber = 0; slotNumber < 32; slotNumber++) {
        tailOffset = (((((slotNumber << 4) + slotNumber) << 4) + (((planeGroup << 4) + planeGroup) << 9)) + 256);
        /* kept: the slot is addressed through the table at each store; a slot pointer changes the emitted order. */
        planeSlot = &gPlaneSlots.planeBank[planeGroup][slotNumber];
        /* kept: the tail record is table base plus tailOffset; the field-address form emits other code. */
        planeTableBase = (u8 *) &gPlaneSlotTable;
        tail = (PlaneSlotTail *) (planeTableBase + tailOffset);
        planeSlot->actor = (void *) actor;
        if (tail->liveState <= 0) {
            tail->digitMask = 0;
            gPlaneSlots.planeBank[planeGroup][slotNumber].amount = amount;
            gPlaneSlots.planeBank[planeGroup][slotNumber].actor = (void *) actor;
            tail->style = style;
            tail->liveState = 1;
            tail->digitMask = digitMask;
            tail->lifeFrames = 30;
            xenoActorJointPointTransform((s32) planeSlot->actor, &gPlaneSlots.planeBank[planeGroup][slotNumber].worldPosition, 1);
            QuadwordCopyT0(&snapshot, &gPlaneSlots.planeBank[planeGroup][slotNumber].worldPosition);
            XenoActorMulVector((s32) planeSlot->actor, 2, &actorPointA, 0);
            XenoActorMulVector((s32) planeSlot->actor, 3, &actorPointB, 0);
            markScale = (MMathCalcDist(&actorPointA, &actorPointB) * 2) / 3.0f;
            switch (tail->style) {
            case 3:
                jitterX = 0.0f;
                jitterY = -0.2f;
                jitterZ = 0.0f;
                break;
            case 1:
                jitterX = 0.0f;
                jitterY = 0.2f;
                jitterZ = 0.0f;
                break;
            case 4:
                jitterX = 0.0f;
                jitterY = 0.2f;
                jitterZ = 0.0f;
                break;
            case 2:
                jitterX = 0.0f;
                jitterY = 0.0f;
                jitterZ = 0.0f;
                break;
            case 5:
                jitterX = 0.0f;
                jitterY = 0.0f;
                jitterZ = 0.0f;
                break;
            default:
                jitterX = xglSin(MMathMakeRandom2PI()) * markScale;
                jitterY = xglCos(MMathMakeRandom2PI()) * markScale;
                jitterZ = xglSin(MMathMakeRandom2PI()) * markScale;
                break;
            }
            /* kept: the position is written through byte offsets; field stores change the emitted order. */
            planeTableBytes = (u8 *) &gPlaneSlotTable;
            planeSlotOffset = (((slotNumber << 4) + slotNumber) << 4) + (((planeGroup << 4) + planeGroup) << 9);
            posOffsetX = planeSlotOffset + 208;
            posOffsetY = planeSlotOffset + 212;
            posOffsetZ = planeSlotOffset + 216;
            *(f32 *) &planeTableBytes[posOffsetX] += jitterX;
            *(f32 *) &planeTableBytes[posOffsetY] += jitterY;
            *(f32 *) &planeTableBytes[posOffsetZ] += jitterZ;
            D_005D0650[planeGroup].key = actor;
            D_005D0600[planeGroup][0] = *(f32 *) &planeTableBytes[posOffsetX];
            D_005D0600[planeGroup][1] = *(f32 *) &planeTableBytes[posOffsetY];
            D_005D0600[planeGroup][2] = *(f32 *) &planeTableBytes[posOffsetZ];
            D_005D0600[planeGroup][3] = 1.0f;
            __asm__ __volatile__("lqc2 vf1, 0(%1)\n"
                                 "lqc2 vf2, 0(%2)\n"
                                 "vsub.xyz vf1, vf1, vf2\n"
                                 "sqc2 vf1, 0(%3)\n"
                                 : "+m"(*(Vector4 *) D_005D0600[planeGroup])
                                 : "r"((Vector4 *) D_005D0600[planeGroup]), "r"(&snapshot),
                                   "r"((Vector4 *) D_005D0600[planeGroup])
                                 : "memory");
            gPlaneSlots.planeBank[planeGroup][slotNumber].level = 128.0f;
            gPlaneSlots.planeBank[planeGroup][slotNumber].animFrame = 34;
            if (gPlaneSlots.planeBank[planeGroup][slotNumber].digitMask & 4) {
                gPlaneSlots.planeBank[planeGroup][slotNumber].digitY[0] = 128.0f;
            }
            if (gPlaneSlots.planeBank[planeGroup][slotNumber].digitMask & 2) {
                gPlaneSlots.planeBank[planeGroup][slotNumber].digitY[1] = 128.0f;
            }
            if (gPlaneSlots.planeBank[planeGroup][slotNumber].digitMask & 1) {
                gPlaneSlots.planeBank[planeGroup][slotNumber].digitY[2] = 128.0f;
            }
            return;
        }
    }
}

/* Returns the world position record of the group owned by actor, or 0 when no group is owned by it. */
unsigned char *planeGroupPositionGet(s32 actor) {
    s32 groupNumber;

    for (groupNumber = 0; groupNumber < 5; groupNumber++) {
        if (actor == ((s32 *) &D_005D0650)[groupNumber]) {
            return &((unsigned char *) &D_005D0600)[groupNumber * 16];
        }
    }
    return 0;
}

extern const char gPlaneSlotDebugFormat[24];

void xglFontDebugPrintf(s32 x, s32 y, const char *format, ...);

/* Debug view: prints "[group][slot]" at the screen position of every slot whose state is not 0. */
void planeSlotsDebugPrint(void) {
    s32 groupNumber;
    s32 slotNumber;

    for (groupNumber = 0; groupNumber < 5; groupNumber++) {
        for (slotNumber = 0; slotNumber < 32; slotNumber++) {
            if (gPlaneSlots.planeBank[groupNumber][slotNumber].liveState != 0) {
                xglFontDebugPrintf(50 * groupNumber + 10, 10 * slotNumber + 10, gPlaneSlotDebugFormat, groupNumber,
                                   slotNumber);
            }
        }
    }
}

void njPlaneSetLevel(NjPlane *plane, f32 level);
void planeGroupSortByLife(s32 planeGroup);
void _CurMatrixSet(Matrix4 *matrix);
void _CurSetViewScaleTrans(Vector4 *scale, Vector4 *translation);
int _CurRotTransPersClipScreen(ScreenVector4 *screenOut, const Vector4 *point);
XglCamera *xglStudioGetActiveCamera(void);

/*
 * Steps every slot: counts its life down, moves its digits, projects the marker to the screen and places its
 * cursor. With drawFrame 0 an off-screen slot is skipped from the rest of its step.
 */
void planeSlotsStep(s32 drawFrame) {
    s32 planeGroup;
    s32 slotNumber;
    s32 digitIndex;
    s32 firstDigit;
    ScreenVector4 screen;
    struct {
        s32 x;
        s32 y;
    } cursor;
    XglCamera *camera;

    for (planeGroup = 0; planeGroup < 5; planeGroup++) {
        for (slotNumber = 0; slotNumber < 32; slotNumber++) {
            if (gPlaneSlots.planeBank[planeGroup][slotNumber].actor == 0) {
                gPlaneSlots.planeBank[planeGroup][slotNumber].liveState = 0;
            }
            if (gPlaneSlots.planeBank[planeGroup][slotNumber].liveState != 0) {
                gPlaneSlots.planeBank[planeGroup][slotNumber].lifeFrames -= 1;
                firstDigit = 3;
                for (digitIndex = 2; digitIndex >= 0; digitIndex--) {
                    if (gPlaneSlots.planeBank[planeGroup][slotNumber].digitY[digitIndex] > 0.0f) {
                        firstDigit = digitIndex;
                    }
                }
                if (firstDigit == 2 && gPlaneSlots.planeBank[planeGroup][slotNumber].lifeFrames <= 0) {
                    blockClear110(&gPlaneSlots.planeBank[planeGroup][slotNumber]);
                    continue;
                }
                if (gPlaneSlots.planeBank[planeGroup][slotNumber].lifeFrames >= 21) {
                    gPlaneSlots.planeBank[planeGroup][slotNumber].animFrame -= 1;
                } else {
                    gPlaneSlots.planeBank[planeGroup][slotNumber].animFrame = 24;
                }
                if (gPlaneSlots.planeBank[planeGroup][slotNumber].lifeFrames < 20) {
                    gPlaneSlots.planeBank[planeGroup][slotNumber].level =
                        gPlaneSlots.planeBank[planeGroup][slotNumber].lifeFrames * 6.0f;
                }
                if (gPlaneSlots.planeBank[planeGroup][slotNumber].level >= 128.0f) {
                    gPlaneSlots.planeBank[planeGroup][slotNumber].level = 128.0f;
                }
                if (gPlaneSlots.planeBank[planeGroup][slotNumber].level < 0.0f) {
                    gPlaneSlots.planeBank[planeGroup][slotNumber].level = 0.0f;
                }
                njPlaneSetLevel(&gPlaneSlots.planeBank[planeGroup][slotNumber].plane,
                                gPlaneSlots.planeBank[planeGroup][slotNumber].level);
                for (digitIndex = 2; digitIndex >= 0; digitIndex--) {
                    if (gPlaneSlots.planeBank[planeGroup][slotNumber].digitY[digitIndex] != 0.0f) {
                        if (gPlaneSlots.planeBank[planeGroup][slotNumber].digitSteps[digitIndex] >= 4) {
                            gPlaneSlots.planeBank[planeGroup][slotNumber].digitY[digitIndex] -= 8.0f;
                        }
                        gPlaneSlots.planeBank[planeGroup][slotNumber].digitSteps[digitIndex] += 1;
                        if (gPlaneSlots.planeBank[planeGroup][slotNumber].digitY[digitIndex] < 0.0f) {
                            gPlaneSlots.planeBank[planeGroup][slotNumber].digitY[digitIndex] = 0.0f;
                        }
                        if (gPlaneSlots.planeBank[planeGroup][slotNumber].digitSteps[digitIndex] < 8) {
                            break;
                        }
                    }
                }
                camera = xglStudioGetActiveCamera();
                _CurMatrixSet(&camera->volume[0].viewMatrix);
                _CurSetViewScaleTrans(&camera->screen.screenScale, &camera->screen.screenOffset);
                if (_CurRotTransPersClipScreen(
                        &screen, (Vector4 *) ((s32) gPlaneSlots.planeBank[planeGroup][slotNumber].actor + 32)) != 0) {
                    gPlaneSlots.planeBank[planeGroup][slotNumber].onScreen = 0;
                    if (drawFrame == 0) {
                        continue;
                    }
                }
                if (_CurRotTransPersClipScreen(
                        &screen, &gPlaneSlots.planeBank[planeGroup][slotNumber].worldPosition) != 0) {
                    gPlaneSlots.planeBank[planeGroup][slotNumber].onScreen = 0;
                    if (drawFrame == 0) {
                        continue;
                    }
                }
                gPlaneSlots.planeBank[planeGroup][slotNumber].onScreen = 1;
                /* Screen values are in 1/16 pixel; 1792 and 1824 are subtracted as literal offsets. */
                cursor.x = screen.x / 16 - 1792;
                if ((f32) cursor.x < 60.0f) {
                    cursor.x = 60;
                } else if ((f32) cursor.x > 452.0f) {
                    cursor.x = 452;
                }
                cursor.y = screen.y / 16 - 1824;
                if (gPlaneSlots.planeBank[planeGroup][slotNumber].style == 0) {
                    if ((f32) cursor.y < 130.0f) {
                        cursor.y = 130;
                    } else if ((f32) cursor.y > 318.0f) {
                        cursor.y = 318;
                    }
                }
                gPlaneSlots.planeBank[planeGroup][slotNumber].screenPos[0] = cursor.x;
                gPlaneSlots.planeBank[planeGroup][slotNumber].screenPos[1] =
                    (f32) (cursor.y - 16) -
                    (f32) (30 - gPlaneSlots.planeBank[planeGroup][slotNumber].lifeFrames);
                if (gPlaneSlots.planeBank[planeGroup][slotNumber].lifeFrames < 0) {
                    gPlaneSlots.planeBank[planeGroup][slotNumber].liveState = 0;
                }
            } else {
                blockClear110(&gPlaneSlots.planeBank[planeGroup][slotNumber]);
            }
        }
        planeGroupSortByLife(planeGroup);
    }
}

/* Sorts one group's 32 slots by lifeFrames (ascending selection sort); the slot with the most life is state 2. */
void planeGroupSortByLife(s32 planeGroup) {
    s32 i;
    s32 j;
    PlaneSlot swapSlot;

    for (i = 0; i < 31; i++) {
        for (j = i + 1; j < 32; j++) {
            if (gPlaneSlots.planeBank[planeGroup][i].lifeFrames > gPlaneSlots.planeBank[planeGroup][j].lifeFrames) {
                swapSlot = gPlaneSlots.planeBank[planeGroup][i];
                gPlaneSlots.planeBank[planeGroup][i] = gPlaneSlots.planeBank[planeGroup][j];
                gPlaneSlots.planeBank[planeGroup][j] = swapSlot;
            }
        }
    }
    if (gPlaneSlots.planeBank[planeGroup][31].liveState != 0) {
        gPlaneSlots.planeBank[planeGroup][31].liveState = 2;
    }
    for (i = 0; i < 31; i++) {
        if (gPlaneSlots.planeBank[planeGroup][i].liveState != 0) {
            gPlaneSlots.planeBank[planeGroup][i].liveState = 1;
        }
    }
}

typedef struct PlaneMark {
    s32 x;
    s32 y;
    s32 unk_08;
    s32 unk_0c;
    u8 unk_10[0x10];
    f32 markValue;
    s32 markKind;
} PlaneMark;

void njPlaneSetOffset(NjPlane *plane, f32 x, f32 y);
void njPlaneDrawNumberCentred(NjPlane *plane, s32 value, s32 mode);
void seVoiceLabelDraw(PlaneMark *mark);

const char gPlaneSlotDebugFormat[24] = "[%d][%02d]";

/* Draws one group's live slots: tint by style, offset the plane, then one mark per shown digit. */
void planeGroupDraw(s32 planeGroup) {
    s32 slotNumber;
    s32 screenX;
    s32 screenY;
    s32 amount;
    PlaneMark mark;

    for (slotNumber = 0; slotNumber < 32; slotNumber++) {
        if (gPlaneSlots.planeBank[planeGroup][slotNumber].liveState > 0) {
            screenX = gPlaneSlots.planeBank[planeGroup][slotNumber].screenPos[0];
            screenY = gPlaneSlots.planeBank[planeGroup][slotNumber].screenPos[1];
            amount = gPlaneSlots.planeBank[planeGroup][slotNumber].amount;
            if (gPlaneSlots.planeBank[planeGroup][slotNumber].onScreen != 0) {
                switch (gPlaneSlots.planeBank[planeGroup][slotNumber].style) {
                case 1:
                    njPlaneSetTint(&gPlaneSlots.planeBank[planeGroup][slotNumber].plane, 68.0f, 203.0f, 68.0f);
                    break;
                case 2:
                    njPlaneSetTint(&gPlaneSlots.planeBank[planeGroup][slotNumber].plane, 68.0f, 203.0f, 183.0f);
                    break;
                case 3:
                    njPlaneSetTint(&gPlaneSlots.planeBank[planeGroup][slotNumber].plane, 169.0f, 108.0f, 120.0f);
                    break;
                case 4:
                    njPlaneSetTint(&gPlaneSlots.planeBank[planeGroup][slotNumber].plane, 248.0f, 122.0f, 0.0f);
                    break;
                case 5:
                    njPlaneSetTint(&gPlaneSlots.planeBank[planeGroup][slotNumber].plane, 148.0f, 117.0f, 167.0f);
                    break;
                default:
                    if (gPlaneSlots.planeBank[planeGroup][slotNumber].liveState == 2) {
                        njPlaneSetTint(&gPlaneSlots.planeBank[planeGroup][slotNumber].plane, 196.0f, 196.0f, 196.0f);
                    } else {
                        njPlaneSetTint(&gPlaneSlots.planeBank[planeGroup][slotNumber].plane, 101.0f, 101.0f, 101.0f);
                    }
                    break;
                }
                njPlaneSetOffset(&gPlaneSlots.planeBank[planeGroup][slotNumber].plane, screenX, screenY);
                njPlaneDrawNumberCentred(&gPlaneSlots.planeBank[planeGroup][slotNumber].plane, amount,
                              gPlaneSlots.planeBank[planeGroup][slotNumber].animFrame);
                if ((gPlaneSlots.planeBank[planeGroup][slotNumber].digitMask & 4) &&
                    gPlaneSlots.planeBank[planeGroup][slotNumber].digitSteps[0] != 0) {
                    mark.x = screenX;
                    mark.y = screenY - gPlaneSlots.planeBank[planeGroup][slotNumber].digitSteps[0] * 2 - 16;
                    mark.unk_08 = 0;
                    mark.markValue = gPlaneSlots.planeBank[planeGroup][slotNumber].digitY[0];
                    mark.unk_0c = 18;
                    mark.markKind = 5;
                    seVoiceLabelDraw(&mark);
                }
                if ((gPlaneSlots.planeBank[planeGroup][slotNumber].digitMask & 2) &&
                    gPlaneSlots.planeBank[planeGroup][slotNumber].digitSteps[1] != 0) {
                    mark.x = screenX;
                    mark.y = screenY - gPlaneSlots.planeBank[planeGroup][slotNumber].digitSteps[1] * 2 - 16;
                    mark.unk_08 = 0;
                    mark.markValue = gPlaneSlots.planeBank[planeGroup][slotNumber].digitY[1];
                    mark.unk_0c = 18;
                    mark.markKind = 2;
                    seVoiceLabelDraw(&mark);
                }
                if ((gPlaneSlots.planeBank[planeGroup][slotNumber].digitMask & 1) &&
                    gPlaneSlots.planeBank[planeGroup][slotNumber].digitSteps[2] != 0) {
                    mark.x = screenX;
                    mark.y = screenY - gPlaneSlots.planeBank[planeGroup][slotNumber].digitSteps[2] * 2 - 16;
                    mark.unk_08 = 0;
                    mark.markValue = gPlaneSlots.planeBank[planeGroup][slotNumber].digitY[2];
                    mark.unk_0c = 18;
                    mark.markKind = 1;
                    seVoiceLabelDraw(&mark);
                }
            }
        }
    }
}

/* Draws the five plane-slot groups. */
void planeSlotsDraw(void) {
    s32 groupNumber;

    for (groupNumber = 0; groupNumber < 5; groupNumber++) {
        planeGroupDraw(groupNumber);
    }
}

s32 fontQueueColorState(s32);
s32 xglFontSetColorIndex(s32);
s32 xglFontGetColorIndex();
s32 xglFontGetStateMask();
s32 sheetDrawFrame(s32);

/* Saves the two state words, sets state 0xFFFF01 and mask 0x80808080, runs the body, restores. */
void xglFontDrawMaskedDefault(void) {
    s32 savedStateMask;
    s32 savedColorIndex;

    savedColorIndex = xglFontGetColorIndex();
    savedStateMask = xglFontGetStateMask();
    xglFontSetColorIndex(0xFFFF01);
    fontQueueColorState(0x80808080);
    sheetDrawFrame(0x19F);
    fontQueueColorState(savedStateMask);
    xglFontSetColorIndex(savedColorIndex);
}

s32 mcStateSeekEntry(s32);

/* Same save/restore as xglFontDrawMaskedDefault, with mcStateSeekEntry(value) as the body. */
void xglFontDrawMaskedWith(s32 seekMode) {
    s32 savedStateMask;
    s32 savedColorIndex;

    savedColorIndex = xglFontGetColorIndex();
    savedStateMask = xglFontGetStateMask();
    xglFontSetColorIndex(0xFFFF01);
    fontQueueColorState(0x80808080);
    mcStateSeekEntry(seekMode);
    fontQueueColorState(savedStateMask);
    xglFontSetColorIndex(savedColorIndex);
}
