#include "common.h"
#include "shared.h"

/* One value of the scratchpad block at 0x70000000 (the effect work area). */
#define SEF_SCRATCHPAD(type, offset) (*(type *) (0x70000000 + (offset)))

/* Doubleword constants read by followSlotTagsDraw (asm). */
const unsigned long D_00530E90 = 0x61447C0CUL;

const unsigned long D_00530E98 = 0x6030A00CUL;

typedef int s32;

typedef signed char s8;

typedef float f32;

typedef unsigned char u8;

typedef unsigned int u32;

typedef struct { unsigned char bytes[8]; } Doubleword;

/* The animated object a slot follows. Only the fields these functions touch are named. */
typedef struct FollowedObject {
    u8 unk_00[0x34];
    f32 progress;            /* 0x34: below 1.0 the slot is only released */
    u8 unk_38[0x18];
    u32 startTime;           /* 0x50 */
    u8 unk_54[4];
    u32 endTime;             /* 0x58 */
    s32 handle;              /* 0x5C: passed to rgDispModelSetAuxVector */
    u8 unk_60[0x10];
    f32 position[4];         /* 0x70 */
    f32 scaleX;              /* 0x80 */
    f32 scaleY;              /* 0x84 */
} FollowedObject;

typedef union FollowOffset {
    Doubleword bytes;
    struct { f32 x; f32 y; } xy;
} FollowOffset;

/* One entry of the 8-slot table gFollowSlots (0x40 bytes each). */
typedef struct FollowSlot {
    u32 bindTime;                /* 0x00: nonzero while the slot is in use */
    FollowedObject *owner;        /* 0x04 */
    u8 unk_08[8];
    Doubleword source[2];    /* 0x10: 16 bytes copied from the caller */
    FollowOffset anchorOffset;       /* 0x20 */
    s8 active;               /* 0x28 */
    u8 unk_29[3];
    f32 blend;               /* 0x2C: 1.0 when the slot is set up */
    f32 screenPosition[4];           /* 0x30: written by the VU0 add */
} FollowSlot;

extern FollowSlot gFollowSlots[];
void *memset(void *dest, s32 value, u32 size);
FollowSlot *followSlotFindByBindTime(s32 key);
void blendWeightSetFull(f32 *value);

void followSlotsClear(void) {
    memset(gFollowSlots, 0, 0x200);
}

s32 rgDispModelSetAuxVector(s32 key, AlignedVector4 *src);
void xglStudioCameraPlaneOffset(f32 *point, f32 x, f32 y);
void followBlendStep(f32 *blendWeight);

void followSlotsUpdate(void) {
    f32 scaledOffset[4];
    FollowSlot *followSlot;
    s32 followSlotNumber;
    FollowedObject *followedObject;
    f32 *screenPosition;

    followSlot = gFollowSlots;
    for (followSlotNumber = 0; followSlotNumber < 8; followSlotNumber++) {
        if ((followSlot->bindTime != 0) && (followSlot->active != 0)) {
            followedObject = followSlot->owner;
            followBlendStep(&followSlot->blend);
            if (followedObject->progress < 1.0f) {
                rgDispModelSetAuxVector(followedObject->handle, 0);
            } else {
                xglStudioCameraPlaneOffset(&scaledOffset[0], followedObject->scaleX * followSlot->anchorOffset.xy.x, -(followedObject->scaleY * followSlot->anchorOffset.xy.y));
                screenPosition = followSlot->screenPosition;
                __asm__ __volatile__("lqc2 vf20, 0(%0)" : : "r"(followedObject->position) : "memory");
                __asm__ __volatile__("lqc2 vf21, 0(%0)" : : "r"(scaledOffset) : "memory");
                __asm__ __volatile__("vadd.xyzw vf20, vf20, vf21" : : : "memory");
                __asm__ __volatile__("sqc2 vf20, 0(%0)" : : "r"(screenPosition) : "memory");
                /* the original call passes f32 *; the definition is src/main/tu103.c:84 */
                rgDispModelSetAuxVector(followedObject->handle, (AlignedVector4 *) screenPosition);
            }
        }
        followSlot++;
    }
}

typedef struct {
    u8 bytes[4];
} UnalignedWord;

typedef struct {
    u8 bytes[3];
} UnalignedTriple;

extern s32 D_005508B0[];
extern s32 D_005508B8[];
extern unsigned char D_0055B220[16];
extern unsigned char D_0055B230[32];
s32 movieGetCurrentIndex(void);
s32 fractionSquareTo30(f32 *value);
u8 fractionInvSquareTo128(f32 *value);
u8 followBlendPulse(f32 *value);
void textCopyTagValue(u8 *dst, FollowSlot *followSlot);
void xglFontPrintExtFunc(s32 unused, void *callback, s32 *buffer);
void xglFontPrint(s32 x, s32 y, s32 color, u8 *pad);
void scratchBatchQueueCallback(void (*callback)(void), s32 queuedArg);
extern void singletonBackdropPacketSend();
extern void textTagQueueAlphaTest();

typedef union {
    UnalignedWord word;
    UnalignedTriple triple;
} ScratchBytes;

/* Draws the text tag of every bound follow slot whose bind time lies in [firstTime, lastTime]: the tag text
 * at the slot's position and, for the owner of the current movie, its own tag. */
void followSlotTagsDraw(u32 firstTime, u32 lastTime) {
    FollowSlot *followSlot;
    s32 followSlotNumber;
    s32 squareValue;

    followSlot = gFollowSlots;
    for (followSlotNumber = 7; followSlotNumber >= 0; followSlotNumber--, followSlot++) {
        if ((followSlot->bindTime == 0) || (followSlot->bindTime < firstTime) ||
            (lastTime < followSlot->bindTime) || (followSlot->active == 0)) {
            continue;
        }
        {
            f32 *scaledPosition = (f32 *) D_0055B220;
            s32 *gsPosition = (s32 *) D_0055B230;
            u8 *scratch;
            u8 *scratchTriple = &SEF_SCRATCHPAD(u8, 0x4);
            f32 *ownerFloats;
            UnalignedTriple *tripleSource = (UnalignedTriple *) D_005508B0;
            f32 *blend = &followSlot->blend;
            scratch = &SEF_SCRATCHPAD(u8, 0x0);

            ownerFloats = (f32 *) followSlot->owner;
            scaledPosition[0] = (f32) (s32) (((f32 *) followSlot->source)[0] * ownerFloats[4]);
            gsPosition[0] = (s32) scaledPosition[0];
            scaledPosition[1] = (f32) (s32) (((f32 *) followSlot->source)[1] * ownerFloats[5]);
            gsPosition[1] = (s32) scaledPosition[1];
            squareValue = fractionSquareTo30(blend);
            scratch = &SEF_SCRATCHPAD(u8, 0x0);
            gsPosition[0] = gsPosition[0] + squareValue;
            scaledPosition[1] = scaledPosition[1] + 4.0f;
            ((ScratchBytes *) scratch)->word = *(UnalignedWord *) &D_00530E90;
            ((&SEF_SCRATCHPAD(ScratchBytes, 0x4)))->triple = *tripleSource;
            scratch[7] = fractionInvSquareTo128(blend);
            textCopyTagValue(scratch + 8, followSlot);
            if (followSlot->owner->handle == movieGetCurrentIndex()) {
                xglFontPrintExtFunc(0, singletonBackdropPacketSend, gsPosition);
            }
            xglFontPrint(gsPosition[0] + 19, gsPosition[1], 0xFFFFFF, scratch);
            scratchBatchQueueCallback(textTagQueueAlphaTest, scaledPosition);
            if (followSlot->owner->handle != movieGetCurrentIndex()) {
                continue;
            }
            {
                u8 *scratch = &SEF_SCRATCHPAD(u8, 0x0);
                u8 *scratchTriple = &SEF_SCRATCHPAD(u8, 0x4);

                *(UnalignedWord *) scratch = *(UnalignedWord *) &D_00530E98;
                ((ScratchBytes *) scratchTriple)->triple = *(UnalignedTriple *) D_005508B8;
                scratch[7] = followBlendPulse(blend);
                xglFontPrint(gsPosition[0] + 19, gsPosition[1], 0xFFFFFF, scratch);
            }
            gsPosition[0] = (gsPosition[0] << 4) + 0x7130;
            gsPosition[1] = (gsPosition[1] << 4) + 0x7200;
            gsPosition[4] =
                ((s32) (((f32 *) followSlot->source)[2] * ((f32 *) followSlot->owner)[4]) << 4) + 0x7000;
            gsPosition[5] =
                ((s32) (((f32 *) followSlot->source)[3] * ((f32 *) followSlot->owner)[5]) << 4) + 0x7200;
        }
    }
}

void slotBindOwner(FollowedObject *owner, u32 bindTime) {
    FollowSlot *followSlot;

    followSlot = followSlotFindByBindTime(0);
    if (followSlot != 0) {
        memset(followSlot, 0, 0x40);
        followSlot->owner = owner;
        followSlot->bindTime = bindTime;
    }
}

void slotActivate(s32 key, Doubleword *anchorOffset, Doubleword *source) {
    FollowSlot *followSlot;

    followSlot = followSlotFindByBindTime(key);
    if (followSlot != 0) {
        followSlot->source[0] = source[0];
        followSlot->source[1] = source[1];
        followSlot->anchorOffset.bytes = *anchorOffset;
        followSlot->active = 1;
        blendWeightSetFull(&followSlot->blend);
    }
}

/* Slot whose bindTime is the given key (slotActivate looks its slot up this way), or 0. */
FollowSlot *followSlotFindByBindTime(s32 bindTime) {
    FollowSlot *followSlot;
    s32 followSlotNumber;

    followSlot = gFollowSlots;
    for (followSlotNumber = 0; followSlotNumber < 8; followSlotNumber++) {
        if (followSlot->bindTime == bindTime) {
            return followSlot;
        }
        followSlot++;
    }
    return 0;
}

s32 xglStringCompareUntilEnd(signed char *leftName, signed char *rightName);
FollowSlot *followSlotFindByKeyText();
/* First bound slot whose bindTime + 2 matches the key under xglStringCompareUntilEnd (a text
 * compare, 0 when equal); returns the slot's address, or 0. slotAnyActive calls it
 * with no argument (K&R definition, kept). */
FollowSlot *followSlotFindByKeyText(key)
s32 key;

{
    FollowSlot *followSlot;
    s32 followSlotNumber;

    followSlot = gFollowSlots;
    for (followSlotNumber = 0; followSlotNumber < 8; followSlotNumber++) {
        if (followSlot->bindTime != 0) {
            /* the original call passes an integer (bindTime + 2) and key; the definition is src/main/gs_packet_setup.c:385 */
            if (xglStringCompareUntilEnd((signed char *) (followSlot->bindTime + 2), (signed char *) key) == 0) {
                return followSlot;
            }
        }
        followSlot++;
    }
    return 0;
}

/* Bound slot whose owner has the given handle, or 0. */
FollowSlot *followSlotFindByOwnerHandle(s32 ownerHandle) {
    FollowSlot *followSlot;
    s32 followSlotNumber;

    followSlot = gFollowSlots;
    for (followSlotNumber = 0; followSlotNumber < 8; followSlotNumber++) {
        if ((followSlot->bindTime != 0) && (followSlot->owner != 0)) {
            if (followSlot->owner->handle == ownerHandle) {
                return followSlot;
            }
        }
        followSlot++;
    }
    return 0;
}

void slotReleaseOwner(FollowedObject *owner) {
    s32 followSlotNumber;
    u32 startTime;
    u32 endTime;
    u32 bindTime;
    FollowSlot *followSlot;

    followSlot = gFollowSlots;
    for (followSlotNumber = 0; followSlotNumber < 8; followSlotNumber++) {
        if (followSlot->owner == owner) {
            bindTime = followSlot->bindTime;
            startTime = owner->startTime;
            if (bindTime >= startTime) {
                endTime = owner->endTime;
                if (endTime >= bindTime) {
                    if (followSlot->active != 0) {
                        rgDispModelSetAuxVector(owner->handle, 0);
                    }
                    memset(followSlot, 0, 0x40);
                }
            }
        }
        followSlot++;
    }
}

s32 slotAnyActive(void) {
    return followSlotFindByKeyText() != 0;
}

s32 textCopyKTag(s8 *tagBodyOut, s8 *tagSource);

/* Copies the key text of the active slot bound to the owner handle into keyText (tu277 movie
 * lookup); returns 1 when a key was copied. */
s32 followSlotKeyTextCopy(s8 *keyText, s32 ownerHandle) {
    FollowSlot *followSlot;

    followSlot = followSlotFindByOwnerHandle(ownerHandle);
    if (followSlot == 0) {
        return 0;
    }
    if (followSlot->bindTime == 0) {
        return 0;
    }
    if (followSlot->active == 0) {
        return 0;
    }
    /* the original call passes followSlot->bindTime (an integer); the definition is src/main/tu292.c:244 */
    return textCopyKTag(keyText, (s8 *) followSlot->bindTime);
}

void followSlotCornerPositionsSet(AlignedVector4 *cornerPositions, struct FollowSlotQuery *followQuery);

/* Computes the screen position of the slot's followed object into screenPosition when the
 * slot is bound and active (followSlotCornerPositionsSet, tu275); returns 1 when it did. */
s32 followSlotPositionGet(f32 *screenPosition, s32 ownerHandle) {
    FollowSlot *followSlot;

    followSlot = followSlotFindByOwnerHandle(ownerHandle);
    if (followSlot == 0) {
        return 0;
    }
    if ((followSlot->bindTime == 0) || (followSlot->active == 0)) {
        return 0;
    }
    /* the original call passes f32 * and FollowSlot *; the definition is src/main/tu275.c:71 */
    followSlotCornerPositionsSet((AlignedVector4 *) screenPosition, (struct FollowSlotQuery *) followSlot);
    return 1;
}

/* Items read by followSlotTagsDraw (asm) only. */
s32 D_005508B0[1] = { 0x1440F };

s32 D_005508B8[1] = { 0x1480F };

unsigned char D_0055B220[16];
unsigned char D_0055B230[32];

FollowSlot gFollowSlots[8] = { 0 };
