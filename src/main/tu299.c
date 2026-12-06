#include "common.h"
#include "shared.h"
#include "vu0_macro.h"
#include "main/tu306.h"

typedef unsigned short u16;

typedef struct StreamLoadRequest {
    unsigned char unk_00[0xE];
    u16 readyFlag;                              /* +0x0E: 1 when the entry is ready */
} StreamLoadRequest;

typedef float f32;

typedef struct StreamTypeInfo {
    unsigned char unk_00[0x1C];
    f32 scale; /* +0x1C */
} StreamTypeInfo;

typedef int s32;

typedef short s16;

typedef union StreamRecordHead {
    f32 vector[4];
    unsigned long long words[2];
} StreamRecordHead;

typedef struct StreamSubBlock {
    s16 limit; /* +0x00 */
    s16 index; /* +0x02 */
    unsigned char unk_04[0x4];
    s32 mode08; /* +0x08 */
    unsigned char unk_0C[0x4];
} StreamSubBlock;

typedef struct StreamRecord {
    StreamRecordHead head; /* +0x00 */
    s32 value10;           /* +0x10 */
    s32 value14;           /* +0x14 */
    f32 value18;           /* +0x18 */
    unsigned char unk_1C[0x4];
} StreamRecord;

typedef struct StreamFlagBlock {
    s32 flags; /* +0x00 */
    unsigned char unk_04[0xA];
    u16 readyFlag; /* +0x0E: 1 when the entry is ready */
} StreamFlagBlock;

typedef struct StreamBounds {
    unsigned char unk_00[0x4];
    s32 value04;                                /* +0x04 */
    unsigned char unk_08[0xE - 0x8];
    u16 state;                                  /* +0x0E: state of the record machine */
    union {
        DoublewordAlignedVector4 vector10;      /* +0x10: copied to the stack by ld/sd and read by lqc2 */
        unsigned char anchor[0x10];             /* +0x10: reference point of the XZ distance test */
        StreamRecordHead headBlock;             /* +0x10: record head copied into the subject */
    };
    f32 value20;                                /* +0x20 */
    f32 value24;                                /* +0x24 */
    unsigned char unk_28[0x4];
    f32 radius;                                 /* +0x2C */
    f32 value30;                                /* +0x30 */
    f32 value34;                                /* +0x34 */
    f32 position[3];                            /* +0x38 */
    s16 value44;                                /* +0x44 */
    s16 stepLimit;                              /* +0x46 */
    s16 value48;                                /* +0x48 */
    unsigned char unk_4A[0x2];
    s16 stepCount;                              /* +0x4C */
    unsigned char unk_4E[0x2];
    union {
        unsigned char subBlock[0x10];           /* +0x50: its address goes to streamAppendSubBlock */
        struct {
            f32 value50; /* +0x50 */
            f32 value54; /* +0x54 */
            s32 value58; /* +0x58 */
            s16 value5C; /* +0x5C */
            s16 value5E; /* +0x5E */
        };
    };
    union {
        f32 value60;                            /* +0x60 */
        s16 value60Half;
    };
    union {
        s32 value64;                            /* +0x64 */
        f32 value64Float;
    };
} StreamBounds;

typedef struct StreamLoader {
    unsigned char unk_00[0x1C];
    union {
        StreamLoadRequest *queuedLoad; /* +0x1C */
        StreamTypeInfo *typeInfo;      /* +0x1C: StreamLoader */
    };
    unsigned char unk_20[0x4];
    StreamLoadRequest *activeLoad; /* +0x24 */
    unsigned char unk_28[0x3C - 0x28];
    StreamLoadRequest *pendingLoad; /* +0x3C */
    unsigned char unk_40[0x5C - 0x40];
    s32 hitSlot; /* +0x5C: slot index + 1 of the last collision */
} StreamLoader;

typedef struct StreamActorState {
    unsigned char unk_00[0x10];
    f32 value10;                                /* +0x10 */
    f32 value14;                                /* +0x14 */
    unsigned char unk_18[0x20 - 0x18];
    unsigned char positionBlock[0x6A0 - 0x20];  /* +0x20: vector used by isOutsideRadius3D */
    unsigned char collision[0x1C];              /* +0x6A0: collision object */
    s32 value6BC;                               /* +0x6BC */
} StreamActorState;

typedef struct StreamActorRequest {
    unsigned char unk_00[0xE];
    u16 state; /* +0x0E */
} StreamActorRequest;

typedef struct StreamSubject {
    union {
        StreamRecordHead head; /* +0x00: record head copied by the state machine */
        struct {
            unsigned char unk_00[0x4];
            f32 value04; /* +0x04 */
            s32 *table;  /* +0x08: word table of the slot record builder */
            f32 value0C; /* +0x0C */
        };
    };
    unsigned char unk_10[0x20 - 0x10];
    AlignedVector4 vector20; /* +0x20: destination of the VU0 subtract in streamProbeAndWriteRecord */
    unsigned char unk_30[0x50 - 0x30];
    f32 value50;                            /* +0x50 */
    unsigned char unk_54[0x8];
    f32 value5C;                            /* +0x5C */
    f32 value60;                            /* +0x60 */
    s32 recordFormat;                               /* +0x64: 1 and 0x3E8 select the record variants */
    unsigned char unk_68[0x4];
    s32 rangeEnd;                            /* +0x6C */
    s32 rangeStart;                            /* +0x70 */
    unsigned char unk_74[0x80 - 0x74];
    StreamBounds *bounds;                     /* +0x80 */
    StreamSubBlock *subBlock;    /* +0x84: bounds+0x50 */
    StreamActorRequest *request; /* +0x88: the request this actor serves */
    StreamLoadRequest *cachedLoadRequest;                     /* +0x8C: cached by streamCacheEntryReady */
    unsigned char unk_90[0xC];
    StreamActorState *targetActor;                    /* +0x9C */
    StreamActorState *actorState;                     /* +0xA0 */
    unsigned char unk_a4[0x4];
    StreamFlagBlock *streamFlags;                 /* +0xA8 */
    StreamLoader *loader;                   /* +0xAC */
    s32 packetHandle;                             /* +0xB0: packet handle of the record builder */
    StreamRecord *records;                        /* +0xB4: record table */
    unsigned char unk_B8[0xC0 - 0xB8];
    s32 probeState; /* +0xC0: first word of the block passed to UnduCheck */
    unsigned char unk_C4[0xDC - 0xC4];
    s32 actorValue6BC; /* +0xDC: copy of actorState->value6BC */
} StreamSubject;

s32 accumulateTableBytes(s32 summedLength);

typedef struct StreamEvent {
    unsigned char unk_00[0xC];
    u16 kind; /* +0xC */
} StreamEvent;

typedef void (*StreamHandler)(void);

typedef struct StreamSlot {
    unsigned char unk_00[0x50];
    StreamHandler handler; /* +0x50 */
    void *arg;             /* +0x54 */
} StreamSlot;

typedef struct StreamSlotOwner {
    unsigned char unk_00[0x8];
    StreamSlot *slot; /* +0x8 */
} StreamSlotOwner;

void streamSlotHandlerInstall(StreamSlotOwner *owner, StreamEvent *event);
void func_0027D188();
void func_0027D1E8();
void func_0027D2B0();
void actorSteerTowardTarget();
void func_0027D4B8();
void func_0027D590();
void func_0027D770();
void func_0027D818();
void slotProximityAction();
void func_0027C130();
void func_0027C1C0();
void func_0027C380();
void func_0027C6A8();
void func_0027C928();
void func_0027CB60();
void func_0027CCB0();
void func_0027CF30();
extern u8 actorStepRate[];
extern u8 actorStepParams[];

static inline void slotPutWord(u8 *base, s32 byteOffset, s32 wordValue) {
    *(s32 *) (base + byteOffset) = wordValue;
}

static inline s32 *slotWordAt(u8 *base, s32 byteOffset) {
    return (s32 *) (base + byteOffset);
}

/* Writes a handler address at table+8 and an entry word at table+12, both at byteOffset. */
static inline void setSlotHandler(u8 *table, s32 byteOffset, s32 handlerAddress, s32 entryWord) {
    s32 *handlerWord = slotWordAt(table + 8, byteOffset);

    slotPutWord(table + 12, byteOffset, entryWord);
    *handlerWord = handlerAddress;
}

/* Fills the handler table of a stream subject: nine slots, each set from the record kind (11..29)
 * of its entry. Slot 6 calls streamSlotHandlerInstall instead. */
void streamSubjectBuildHandlers(StreamSubject *subject) {
    u32 handlerIndex;
    s32 recordEntry;

    for (handlerIndex = 0; handlerIndex < 9; handlerIndex++) {
        /* kept: byte-offset form, the indexed spelling changes the address code */
        recordEntry = *(s32 *) ((u8 *) subject->table + (subject->table[22] << 2) + 8) +
                accumulateTableBytes(handlerIndex + 1);
        if (handlerIndex == 6) {
            ((void (*)(StreamSubject *subject)) streamSlotHandlerInstall)(subject);
            continue;
        }
        switch (((StreamEvent *) recordEntry)->kind) {
        case 11:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) func_0027D188, recordEntry);
            break;
        case 12:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) func_0027D1E8, recordEntry);
            break;
        case 13:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) func_0027D2B0, recordEntry);
            break;
        case 14:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) actorStepRate, recordEntry);
            break;
        case 15:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) actorSteerTowardTarget, recordEntry);
            break;
        case 16:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) func_0027D4B8, recordEntry);
            break;
        case 17:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) actorStepParams, recordEntry);
            break;
        case 19:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) func_0027D590, recordEntry);
            break;
        case 20:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) func_0027D770, recordEntry);
            break;
        case 21:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) func_0027D818, recordEntry);
            break;
        case 22:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) func_0027C130, recordEntry);
            break;
        case 23:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) func_0027C1C0, recordEntry);
            break;
        case 24:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) func_0027C380, recordEntry);
            break;
        case 25:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) func_0027C6A8, recordEntry);
            break;
        case 26:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) func_0027C928, recordEntry);
            break;
        case 27:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) func_0027CB60, recordEntry);
            break;
        case 28:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) func_0027CCB0, recordEntry);
            break;
        case 18:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) func_0027CF30, recordEntry);
            break;
        case 29:
            setSlotHandler((u8 *) subject->table, handlerIndex * 8 + 16, (s32) slotProximityAction, recordEntry);
            break;
        }
    }
}

typedef struct SlotBinding {
    s32 bindingBits;
    s32 unk_04;
    void *runtime;
    short channelHandle;
} SlotBinding;

SlotBinding *slotBindingFetch(s32 slotNumber);

/* Finds the next active binding of kind 1 from *slotCursor (not flagged 0x10000): writes its kind to
 * *bindingKind, moves the cursor past it and returns its unk_04 value; 0 when no binding is left. */
s32 slotBindingScanNext(s32 *slotCursor, s32 *bindingKind) {
    SlotBinding *binding;
    unsigned int slotIndex;
    s32 bindingFlags;
    s32 bindingValue;

    binding = slotBindingFetch(*slotCursor);
    for (slotIndex = *slotCursor; slotIndex < 128; slotIndex++, binding++) {
        bindingFlags = binding->bindingBits;
        if ((bindingFlags & 0x10000000) == 0) {
            continue;
        }
        if ((bindingFlags & 0xf) != 1) {
            continue;
        }
        if ((bindingFlags & 0x10000) != 0) {
            continue;
        }
        if ((bindingFlags & 0x20000000) != 0) {
            *bindingKind = 0;
        } else if ((bindingFlags & 0x500000) != 0) {
            *bindingKind = 0;
        } else if ((bindingFlags & 0x40000000) != 0) {
            if ((bindingFlags & 0x80000000) != 0) {
                *bindingKind = (bindingFlags & 0xff00) != 0 ? (bindingFlags & 0xf) : 3;
            } else {
                *bindingKind = bindingFlags & 0xf;
            }
        } else {
            *bindingKind = 2;
        }
        bindingValue = binding->unk_04;
        *slotCursor = slotIndex + 1;
        return bindingValue;
    }
    return 0;
}

typedef struct ScanEntry {
    unsigned char unk_00[0x4];
    int kind; /* +0x04 */
    unsigned char unk_08[0x8];
    float radius;   /* +0x10 */
    float value14;  /* +0x14 */
    float value18;  /* +0x18 */
    float value1C;  /* +0x1C */
    Vector4 center; /* +0x20: quadword */
    unsigned char unk_30[0x54 - 0x30];
    float value54; /* +0x54 */
    unsigned char unk_58[0x6A0 - 0x58];
    unsigned char collision[0x10]; /* +0x6A0 */
} ScanEntry;

typedef struct SlotBindingView {
    int bindingBits;  /* +0x00 */
    ScanEntry *entry; /* +0x04 */
    unsigned char unk_08[0x8];
} SlotBindingView;

int isOutsideRadiusXZ(void *targetPosition, void *objectPosition, float radius);
int isOtherCenterInRotatedBox(void *, void *, void *);
float UnduCheck(void *, s32, void *);

/* Returns the ground height under probe: the top of the first solid slot entry it overlaps, otherwise the
 * collision ray of UnduCheck (probe->center.y when the ray misses). */
float streamGroundHeightGet(ScanEntry *probe) {
    ScanEntry *candidate;
    SlotBindingView *bindingView;
    int slotIndex;
    int bindingFlags;
    float probeMargin;
    float groundY;
    float radiusFactor;
    DoublewordAlignedVector4 box;
    DoublewordAlignedVector4 extents;

    radiusFactor = 0.9f;
    if (probe->kind == 0) {
        probeMargin = probe->radius * radiusFactor;
    } else {
        probeMargin = 0.0f;
    }
    slotIndex = 0;
    do {
        bindingView = (SlotBindingView *) slotBindingFetch(slotIndex);
        candidate = bindingView->entry;
        if (candidate == probe) {
            continue;
        }
        bindingFlags = bindingView->bindingBits;
        if ((bindingFlags & 0x10000) != 0) {
            continue;
        }
        if ((bindingFlags & 0x10000000) == 0) {
            continue;
        }
        if ((bindingFlags & 0xf) != 1) {
            continue;
        }
        if (candidate->center.y + candidate->value14 < probe->center.y) {
            continue;
        }
        if (probe->center.y < candidate->center.y) {
            continue;
        }
        if (candidate->kind == 0) {
            if (isOutsideRadiusXZ(&probe->center, &candidate->center, candidate->radius * radiusFactor + probeMargin) != 0) {
                continue;
            }
            if (candidate->radius == 0.0f) {
                continue;
            }
            groundY = candidate->center.y + candidate->value14;
            return groundY;
        } else {
            if (candidate->kind != 1) {
                continue;
            }
            extents.x = candidate->radius + (probeMargin + probeMargin);
            extents.y = candidate->value54;
            extents.z = candidate->value18 + (probeMargin + probeMargin);
            extents.w = candidate->value1C + probeMargin;
            box = extents;
            if (isOtherCenterInRotatedBox(&probe->center, &candidate->center, &box) == 0) {
                continue;
            }
            if (candidate->radius == 0.0f) {
                continue;
            }
            if (candidate->value18 == 0.0f) {
                continue;
            }
            groundY = candidate->center.y + candidate->value14;
            return groundY;
        }
    } while (++slotIndex < 128);
    groundY = UnduCheck(&probe->center, 0, probe->collision);
    if (groundY == -1000.0f) {
        return probe->center.y;
    }
    return groundY;
}

typedef struct SlotPushTarget {
    unsigned char unk_00[0x10];
    Vector4 push; /* +0x10 */
} SlotPushTarget;

typedef struct SlotOwner {
    unsigned char unk_00[0x1C];
    SlotPushTarget *target; /* +0x1C */
    unsigned char unk_20[0x5C - 0x20];
    s32 hitHandle; /* +0x5C */
} SlotOwner;

typedef struct SlotEntry {
    u32 flags;        /* +0x00 */
    ScanEntry *shape; /* +0x04 */
    SlotOwner *owner; /* +0x08 */
    unsigned char unk_0C[0x4];
} SlotEntry;

void *memset(void *destination, int value, unsigned int count);
s32 xzSegmentRangeTest(Vector4 *, Vector4 *, Vector4 *, Vector4 *);
s32 xzBoxSegmentPush(Vector4 *segment, Vector4 *point, f32 *box, Vector4 *start, Vector4 *center, f32 radius);
s32 actorIdGet(void);
void actorIdSet(s32 actorId);

static inline void sefAddVector(Vector4 *outputVector, const Vector4 *leftVector,
                                const Vector4 *rightVector) {
    __asm__ __volatile__("lqc2 vf1, 0(%5)\n"
                         "lqc2 vf2, 0(%6)\n"
                         "vadd.xyz vf1, vf1, vf2\n"
                         "sqc2 vf1, 0(%4)\n"
                         : "=m"(outputVector->x), "=m"(outputVector->y), "=m"(outputVector->z),
                           "=m"(outputVector->w)
                         : "r"(outputVector), "r"(leftVector), "r"(rightVector)
                         : "memory");
}

static inline void sefSubVector(Vector4 *outputVector, const Vector4 *minuend, const Vector4 *subtrahend) {
    __asm__ __volatile__("lqc2 vf1, 0(%5)\n"
                         "lqc2 vf2, 0(%6)\n"
                         "vsub.xyz vf1, vf1, vf2\n"
                         "sqc2 vf1, 0(%4)\n"
                         : "=m"(outputVector->x), "=m"(outputVector->y), "=m"(outputVector->z),
                           "=m"(outputVector->w)
                         : "r"(outputVector), "r"(minuend), "r"(subtrahend)
                         : "memory");
}

static inline void sefScaleVector(Vector4 *outputVector, const Vector4 *vector, float scale) {
    __asm__ __volatile__("lqc2 vf1, 0(%5)\n"
                         "mfc1 $8, %6\n"
                         "qmtc2.ni $8, vf2\n"
                         "vmulx.xyz vf1, vf1, vf2x\n"
                         "sqc2 vf1, 0(%4)\n"
                         : "=m"(outputVector->x), "=m"(outputVector->y), "=m"(outputVector->z),
                           "=m"(outputVector->w)
                         : "r"(outputVector), "r"(vector), "f"(scale), "m"(*vector)
                         : "$8", "memory");
}

static inline void sefAccumulateVector(Vector4 *outputVector, const Vector4 *addend) {
    __asm__ __volatile__("lqc2 vf1, 0(%4)\n"
                         "lqc2 vf2, 0(%5)\n"
                         "vadd.xyz vf1, vf1, vf2\n"
                         "sqc2 vf1, 0(%4)\n"
                         : "=m"(outputVector->x), "=m"(outputVector->y), "=m"(outputVector->z),
                           "=m"(outputVector->w)
                         : "r"(outputVector), "r"(addend)
                         : "memory");
}

// outputVector.xyz += addend.xyz (VU0 vadd.xyz); the w component is stored back unchanged.
static inline void sefAddAssignVector(Vector4 *outputVector, const Vector4 *addend) {
    __asm__ __volatile__("lqc2 vf1, 0(%4)\n"
                         "lqc2 vf2, 0(%5)\n"
                         "vadd.xyz vf1, vf1, vf2\n"
                         "sqc2 vf1, 0(%4)\n"
                         : "+m"(outputVector->x), "+m"(outputVector->y), "+m"(outputVector->z),
                           "+m"(outputVector->w)
                         : "r"(outputVector), "r"(addend)
                         : "memory");
}

// target->push.xyz -= subtrahend.xyz (VU0 vsub.xyz).
static inline void sefSubPushVector(SlotPushTarget *target, const Vector4 *subtrahend) {
    __asm__ __volatile__("lqc2 vf1, 0(%4)\n"
                         "lqc2 vf2, 0(%5)\n"
                         "vsub.xyz vf1, vf1, vf2\n"
                         "sqc2 vf1, 0(%4)\n"
                         : "=m"(target->push.x), "=m"(target->push.y), "=m"(target->push.z),
                           "=m"(target->push.w)
                         : "r"(&target->push), "r"(subtrahend)
                         : "memory");
}

// Slide query for a stream subject: tests the slot shapes (kind 0 segment, kind 1 box) that the subject moves
// through and accumulates their push into pushSum; when any slot hit, out = dir + pushSum.
void slideSweepSlotPush(Vector4 *out, StreamSubject *subject, Vector4 *dir) {
    AlignedVector4 slidePosition;
    union {
        AlignedVector4 vector;
        s32 words[4];
    } segmentView;
    AlignedVector4 scaledPush;
    AlignedVector4 hitPoint;
    AlignedVector4 pushSum;
    f32 boxParams[4];
    SlotEntry *slot;
    ScanEntry *shape;
    s32 slotIndex;
    s32 hitCount;
    s32 actorId;
    s32 ignoredSlotIndex;
    StreamTypeInfo *subjectTypeInfo;
    u32 subjectFlags;
    f32 hitScale;
    f32 radius;
    f32 height;
    SlotOwner *targetOwner;
    SlotPushTarget *pushTarget;
    AlignedVector4 *pushSumPtr;
    AlignedVector4 *scaledPtr;

    hitCount = 0;
    pushSumPtr = &pushSum;
    memset(pushSumPtr, 0, 16);
    height = subject->actorState->value14;
    radius = subject->actorState->value10;
    ignoredSlotIndex = -1;
    actorId = actorIdGet();
    subjectFlags = subject->streamFlags->flags;
    subjectTypeInfo = subject->loader->typeInfo;
    if ((subjectFlags & 0x40010000) != 0x40000000) {
        return;
    }
    if (subjectFlags & 0x80000000) {
        ignoredSlotIndex = ((subjectFlags & 0xFF00) >> 8) - 1;
    }
    sefAddVector(&slidePosition, (Vector4 *) subject->actorState->positionBlock, dir);
    hitScale = 1.0f;
    slot = (SlotEntry *) slotBindingFetch(0);
    scaledPtr = &scaledPush;
    for (slotIndex = 0; slotIndex < 128; slotIndex++, slot++) {
        if ((slot->flags & 0x10000000) == 0) {
            continue;
        }
        if ((slot->flags & 0xF) != 1) {
            continue;
        }
        if ((slot->flags & 0x10000) != 0) {
            continue;
        }
        if ((slot->flags & 0x40000000) != 0) {
            if (slotIndex < actorId) {
                if ((slot->flags & 0x500000) == 0) {
                    if ((slot->flags & 0x300000) == 0) {
                        continue;
                    }
                }
            }
            if (slotIndex == ignoredSlotIndex) {
                continue;
            }
        }
        if (slotIndex == subject->packetHandle) {
            continue;
        }
        shape = slot->shape;
        if (shape->center.y + shape->value14 < slidePosition.y) {
            continue;
        }
        if (slidePosition.y + height < shape->center.y) {
            continue;
        }
        if (shape->kind == 0) {
            segmentView.vector.z = radius + shape->radius;
            if (xzSegmentRangeTest(&segmentView.vector, &hitPoint, &slidePosition, &shape->center) == 0) {
                continue;
            }
        } else if (shape->kind == 1) {
            boxParams[0] = shape->radius;
            boxParams[1] = shape->value54;
            boxParams[2] = shape->value18;
            boxParams[3] = radius + shape->value1C;
            if (xzBoxSegmentPush(&segmentView.vector, &hitPoint, boxParams, &slidePosition, &shape->center, radius) == 0) {
                continue;
            }
        } else {
            continue;
        }
        subject->loader->hitSlot = slotIndex + 1;
        if ((slot->flags & 0x40300000) != 0x40000000) {
            segmentView.words[1] = 0;
            sefAccumulateVector(pushSumPtr, &segmentView.vector);
            sefAccumulateVector(&slidePosition, &segmentView.vector);
            hitCount++;
        } else {
            targetOwner = slot->owner;
            pushTarget = targetOwner->target;
            segmentView.words[1] = 0;
            if ((slot->flags & 0x500000) != 0) {
                sefScaleVector(scaledPtr, &segmentView.vector, hitScale);
                sefAccumulateVector(pushSumPtr, scaledPtr);
                sefAccumulateVector(&slidePosition, scaledPtr);
                hitCount++;
            } else {
                if ((slot->flags & 0x80000000) != 0 &&
                    ((slot->flags & 0xFF00) >> 8) - 1 == subject->packetHandle) {
                    sefScaleVector(scaledPtr, &segmentView.vector, hitScale);
                } else {
                    targetOwner->hitHandle = subject->packetHandle;
                    sefScaleVector(scaledPtr, &segmentView.vector, subjectTypeInfo->scale);
                    sefAccumulateVector(pushSumPtr, scaledPtr);
                    hitCount++;
                    sefScaleVector(scaledPtr, &segmentView.vector, pushTarget->push.w);
                }
                sefSubPushVector(pushTarget, scaledPtr);
            }
        }
    }
    if (hitCount != 0) {
        sefAddVector(out, dir, pushSumPtr);
    }
    actorIdSet(subject->packetHandle);
}

typedef struct RadiusEntry {
    unsigned char unk_00[0x4];
    s32 kind; /* +0x04 */
    unsigned char unk_08[0x8];
    float radius; /* +0x10 */
    unsigned char unk_14[0x8];
    float altRadius; /* +0x1C */
    Vector4 center;  /* +0x20: quadword */
} RadiusEntry;

typedef struct RadiusPair {
    unsigned char unk_00[0x9C];
    RadiusEntry *first;  /* +0x9C */
    RadiusEntry *second; /* +0xA0 */
} RadiusPair;

/* Returns 0 when position lies inside the first radius of radiusPair or inside the radius of an active
 * slot binding (kind 0: radius, kind 1: altRadius); 1 when no such overlap exists. */
s32 streamPositionClear(Vector4 *position, RadiusPair *radiusPair) {
    SlotBinding *slotBinding;
    RadiusEntry *runtimeEntry;
    float secondRadius;
    s32 slotIndex;

    secondRadius = radiusPair->second->radius;
    if (isOutsideRadiusXZ(&radiusPair->first->center, position, radiusPair->first->radius + secondRadius) == 0) {
        return 0;
    }
    slotBinding = slotBindingFetch(0);
    for (slotIndex = 0; slotIndex < 128; slotIndex++, slotBinding++) {
        if ((slotBinding->bindingBits & 0x10000000) == 0) {
            continue;
        }
        if ((slotBinding->bindingBits & 0xf) != 1) {
            continue;
        }
        runtimeEntry = (RadiusEntry *) slotBinding->unk_04;
        if (runtimeEntry->kind == 0) {
            if (isOutsideRadiusXZ(&runtimeEntry->center, position, runtimeEntry->radius + secondRadius) == 0) {
                return 0;
            }
        } else if (runtimeEntry->kind == 1) {
            if (isOutsideRadiusXZ(&runtimeEntry->center, position, runtimeEntry->altRadius + secondRadius) == 0) {
                return 0;
            }
        }
    }
    return 1;
}

typedef struct SweepSource {
    unsigned char unk_00[0x10];
    Vector4 vector10; /* +0x10: quadword */
    unsigned char unk_20[0x4];
    float extent; /* +0x24 */
} SweepSource;

typedef struct SweepTarget {
    unsigned char unk_00[0x10];
    float radius; /* +0x10 */
    unsigned char unk_14[0xC];
    Vector4 positionBlock; /* +0x20: quadword */
} SweepTarget;

typedef struct SweepBlock {
    Vector4 position; /* +0x00: written on every path */
    unsigned char unk_10[0x20];
    Vector4 offset; /* +0x30 */
    unsigned char unk_40[0x40];
    SweepSource *source; /* +0x80 */
    unsigned char unk_84[0x1C];
    SweepTarget *target; /* +0xA0 */
} SweepBlock;

/* Writes sweepBlock->position from the source and target vectors and sweepBlock->offset (VU0 blocks). When
 * the radius gap is not positive it copies sweepBlock->offset itself. */
void streamSweepPosition(SweepBlock *sweepBlock) {
    AlignedVector4 scratch;
    SweepSource *source;
    SweepTarget *target;
    Vector4 *offset;
    Vector4 *sourceVector;
    Vector4 *targetVector;
    Vector4 *copySource;
    float distance;

    source = sweepBlock->source;
    target = sweepBlock->target;
    offset = &sweepBlock->offset;
    sourceVector = &source->vector10;
    targetVector = &target->positionBlock;
    copySource = &sweepBlock->offset;
    distance = source->extent - target->radius;
    scratch.z = distance;
    if (distance <= 0.0f) {
        __asm__ __volatile__("lqc2 vf1, 0(%0)"
                             :
                             : "r"(copySource), "m"(copySource->x), "m"(copySource->y), "m"(copySource->z),
                               "m"(copySource->w)
                             : "memory");
        __asm__ __volatile__("sqc2 vf1, 0(%0)" : : "r"(&sweepBlock->position) : "memory");
    } else {
        __asm__ __volatile__("lqc2 vf20, 0(%0)" : : "r"(&scratch) : "memory");
        __asm__ __volatile__("lqc2 vf1, 0(%0)" : : "r"(targetVector) : "memory");
        __asm__ __volatile__("lqc2 vf2, 0(%0)" : : "r"(offset) : "memory");
        __asm__ __volatile__("lqc2 vf3, 0(%0)" : : "r"(sourceVector) : "memory");
        __asm__ __volatile__("vadd.xyzw vf11, vf1, vf2" : : : "memory");
        __asm__ __volatile__("vmul.xyz vf21, vf20, vf20" : : : "memory");
        __asm__ __volatile__("vsub.xyz vf12, vf11, vf3" : : : "memory");
        __asm__ __volatile__("vmul.xyz vf13, vf12, vf12" : : : "memory");
        __asm__ __volatile__("vaddz.x vf13, vf13, vf13z" : : : "memory");
        __asm__ __volatile__("vaddx.x vf20, vf0, vf13x" : : : "memory");
        __asm__ __volatile__("vaddz.y vf20, vf0, vf21z" : : : "memory");
        __asm__ __volatile__("sqc2 vf20, 0(%0)" : : "r"(&scratch) : "memory");
        if (scratch.y < scratch.x) {
            __asm__ __volatile__("vsqrt Q, vf13x" : : : "memory");
            __asm__ __volatile__("vwaitq" : : : "memory");
            __asm__ __volatile__("vaddq.z vf13, vf0, Q" : : : "memory");
            __asm__ __volatile__("vdiv Q, vf0w, vf13z" : : : "memory");
            __asm__ __volatile__("vwaitq" : : : "memory");
            __asm__ __volatile__("vmulq.xyz vf3, vf12, Q" : : : "memory");
            __asm__ __volatile__("vsub.xyz vf14, vf20, vf13" : : : "memory");
            __asm__ __volatile__("vmulz.xyz vf4, vf3, vf14z" : : : "memory");
            __asm__ __volatile__("vadd.xyz vf4, vf4, vf2" : : : "memory");
            __asm__ __volatile__("sqc2 vf4, 0(%0)" : : "r"(&sweepBlock->position) : "memory");
        } else {
            __asm__ __volatile__("sqc2 vf2, 0(%0)" : : "r"(&sweepBlock->position) : "memory");
        }
    }
}

f32 MMathCalcLength(const Vector4 *vector);
void MMathNormalizeVector2(Vector4 *destination, const Vector4 *source);
float dptofp(double value);

/* Writes slideDisplacement only when the dot product of the unit direction with offset (x and z) is
 * negative. The scale is |dot| - 0.2 through dptofp, clamped to [0.2, 0.8]. */
void streamSlideDisplacementGet(Vector4 *slideDisplacement, const Vector4 *direction, const Vector4 *offset) {
    Vector4 unitDirection;
    Vector4 scaledOffset;
    f32 directionLength;
    double dotMagnitude;
    f32 dot;
    f32 productX;
    f32 productZ;
    f32 unitX;

    directionLength = MMathCalcLength(direction);
    MMathNormalizeVector2(&unitDirection, direction);
    unitX = unitDirection.x;
    productX = unitX * offset->x;
    productZ = unitDirection.z * offset->z;
    dot = productX + productZ;
    if (dot < 0.0f) {
        dotMagnitude = dot;
        if (dotMagnitude < 0.0) {
            dotMagnitude = 0.0 - dotMagnitude;
        }
        dot = dptofp(dotMagnitude - 0.2f);
        if (0.8f < dot) {
            dot = 0.8f;
        }
        if (dot < 0.2f) {
            dot = 0.2f;
        }
        __asm__ __volatile__("lqc2 vf1, 0(%1)\n\t"
                             "mfc1 $8, %3\n\t"
                             "qmtc2 $8, vf2\n\t"
                             "vmulx.xyz vf1, vf1, vf2x\n\t"
                             "sqc2 vf1, 0(%2)\n\t"
                             "lqc2 vf1, 0(%2)\n\t"
                             "lqc2 vf2, 0(%0)\n\t"
                             "vadd.xyz vf1, vf1, vf2\n\t"
                             "sqc2 vf1, 0(%0)\n\t"
                             :
                             : "r"(&unitDirection), "r"(offset), "r"(&scaledOffset), "f"(dot)
                             : "$8", "memory");
        MMathNormalizeVector2(&unitDirection, &unitDirection);
        __asm__ __volatile__("lqc2 vf1, 0(%5)\n\t"
                             "mfc1 $8, %6\n\t"
                             "qmtc2 $8, vf2\n\t"
                             "vmulx.xyz vf1, vf1, vf2x\n\t"
                             "sqc2 vf1, 0(%4)\n\t"
                             : "=m"(slideDisplacement->x), "=m"(slideDisplacement->y), "=m"(slideDisplacement->z), "=m"(slideDisplacement->w)
                             : "r"(slideDisplacement), "r"(&unitDirection), "f"(directionLength)
                             : "$8", "memory");
    }
}

typedef struct ActorColliderTable {
    unsigned char unmodeled_00[0x4];
    Vector4 *points; /* +0x04 */
} ActorColliderTable;

typedef struct ActorSlideState {
    unsigned char unmodeled_00[0x10];
    f32 radius; /* +0x10 */
    f32 height; /* +0x14 */
    unsigned char unmodeled_18[0x20 - 0x18];
    Vector4 position; /* +0x20 */
    unsigned char unmodeled_30[0x54 - 0x30];
    f32 yaw; /* +0x54 */
    unsigned char unmodeled_58[0x6AC - 0x58];
    u32 slideSegments; /* +0x6AC: high half and low half index the collider points */
    unsigned char unmodeled_6B0[0x6BC - 0x6B0];
    ActorColliderTable *colliderTable; /* +0x6BC */
    unsigned char unmodeled_6C0[0x4];
    u32 mapFlags; /* +0x6C4 */
} ActorSlideState;

typedef struct SlideProbeHit {
    ScanEntry *entry; /* +0x00 */
    f32 localX;       /* +0x04 */
    f32 localZ;       /* +0x08 */
} SlideProbeHit;

void projectPointOntoSegment(Vector4 *projected, Vector4 *segmentEndpointA, Vector4 *segmentEndpointB, Vector4 *point);
s32 sceneBit1Get(void);
s32 mapFlagTestBit3(s32 mapFlagIndex);
void func_002A5D40(s32, Vector4 *, Vector4 *, ActorSlideState *);
float xglSin(float angle);
float xglCos(float angle);

// outputVector.xyz += addend.xyz (VU0 vadd.xyz), same operation as sefAddAssignVector with a separate output spelling.
static inline void sefAddSlideSumVector(Vector4 *outputVector, const Vector4 *addend) {
    __asm__ __volatile__("lqc2 vf1, 0(%4)\n"
                         "lqc2 vf2, 0(%5)\n"
                         "vadd.xyz vf1, vf1, vf2\n"
                         "sqc2 vf1, 0(%6)\n"
                         : "=m"(outputVector->x), "=m"(outputVector->y), "=m"(outputVector->z),
                           "=m"(outputVector->w)
                         : "r"(outputVector), "r"(addend), "r"(outputVector)
                         : "memory");
}

/* Resolves actor movement dir against active slot bindings: accumulates slide and push displacements,
 * pushes slot targets back, records the first non-slide hit, clamps out to the length of dir, and applies
 * map-flag adjustment (func_002A5D40). Returns 1 when at least one collision occurred. */
s32 actorSlideMove(Vector4 *out, ActorSlideState *actor, Vector4 *dir, SlideProbeHit *hit) {
    AlignedVector4 slidePosition;
    union {
        AlignedVector4 vector;
        s32 words[4];
    } segment;
    AlignedVector4 scaledPush;
    AlignedVector4 hitPoint;
    AlignedVector4 pushSum;
    AlignedVector4 slideSum;
    union {
        AlignedVector4 vector;
        s32 words[4];
    } slideDir;
    f32 boxParams[4];
    union {
        s32 value;
        f32 floatValue;
    } scanCursor;
    union {
        s32 value;
        f32 floatValue;
    } scanKind;
    s32 hitCount;
    s32 hasSlide;
    ScanEntry *hitEntry;
    SlotOwner *owner;
    SlotPushTarget *target;
    SlotOwner *slideOwner;
    SlotPushTarget *slideTarget;
    u32 slidePointPair;
    f32 scale;
    f32 radius;
    f32 height;
    f32 pushDot;
    f32 dirLength;
    f32 outLength;
    u32 mapFlags;
    s32 mapFlagIndex;

    memset(&pushSum, 0, 16);
    /* kept: the self store decides the sched1 order around the memset. */
    {
        f32 pushKeep = pushSum.x;
        pushSum.x = pushKeep;
    }
    memset(&slideSum, 0, 16);
    scanCursor.value = 0;
    hitCount = 0;
    scanKind.value = 0;
    hasSlide = 0;
    height = actor->height;
    radius = actor->radius;
    sefAddVector(&slidePosition, &actor->position, dir);
    hit->entry = 0;
    slidePointPair = actor->slideSegments;
    if (slidePointPair != 0) {
        if (actor->colliderTable != 0) {
            projectPointOntoSegment(&slideDir.vector, &actor->colliderTable->points[slidePointPair & 0xFFFF],
                                    &actor->colliderTable->points[slidePointPair >> 16], &actor->position);
            slideDir.words[1] = 0;
            sefSubVector(&slideDir.vector, &actor->position, &slideDir.vector);
            hasSlide = 1;
            MMathNormalizeVector2(&slideDir.vector, &slideDir.vector);
        }
    }
    scale = 1.0f;
    while ((hitEntry = (ScanEntry *) slotBindingScanNext(&scanCursor.value, &scanKind.value)) != 0) {
        if (hitEntry->center.y + hitEntry->value14 < slidePosition.y) {
            continue;
        }
        if (slidePosition.y + height < hitEntry->center.y) {
            continue;
        }
        if (hitEntry->kind == 0) {
            segment.vector.z = radius + hitEntry->radius;
            if (xzSegmentRangeTest(&segment.vector, &hitPoint, &slidePosition, &hitEntry->center) == 0) {
                continue;
            }
        } else if (hitEntry->kind == 1) {
            boxParams[0] = hitEntry->radius;
            boxParams[1] = hitEntry->value54;
            boxParams[2] = hitEntry->value18;
            boxParams[3] = radius + hitEntry->value1C;
            if (xzBoxSegmentPush(&segment.vector, &hitPoint, boxParams, &slidePosition, &hitEntry->center, radius) == 0) {
                continue;
            }
        } else {
            continue;
        }
        if (scanKind.value == 0) {
            segment.words[1] = 0;
            if (hasSlide != 0) {
                streamSlideDisplacementGet(&segment.vector, &segment.vector, &slideDir.vector);
            }
            sefAddSlideSumVector(&slideSum, &segment.vector);
            sefAddAssignVector(&slidePosition, &segment.vector);
            hitCount++;
        } else if (scanKind.value == 2) {
            slideOwner = (SlotOwner *) slotBindingFetch(scanCursor.value - 1)->runtime;
            slideTarget = slideOwner->target;
            if (slideTarget != 0) {
                segment.words[1] = 0;
                if (hasSlide != 0) {
                    streamSlideDisplacementGet(&segment.vector, &segment.vector, &slideDir.vector);
                }
                sefAddSlideSumVector(&slideSum, &segment.vector);
                sefAddAssignVector(&slidePosition, &segment.vector);
                hitCount++;
            }
        } else {
            owner = (SlotOwner *) slotBindingFetch(scanCursor.value - 1)->runtime;
            target = owner->target;
            if (target != 0) {
                segment.words[1] = 0;
                if (scanKind.value == 3) {
                    sefScaleVector(&scaledPush, &segment.vector, scale);
                    sefSubPushVector(target, &scaledPush);
                } else {
                    if (sceneBit1Get() == 0) {
                        sefScaleVector(&scaledPush, &segment.vector, target->push.w);
                        sefAddAssignVector(&pushSum, &scaledPush);
                        sefAddAssignVector(&slidePosition, &scaledPush);
                        hitCount++;
                    }
                    sefScaleVector(&scaledPush, &segment.vector, scale - target->push.w);
                    sefSubPushVector(target, &scaledPush);
                }
                owner->hitHandle = 1000;
            }
        }
        if (hit->entry == 0) {
            if (scanKind.value != 0) {
                hit->entry = hitEntry;
                hit->localX = -hitPoint.x * xglSin(actor->yaw) + -hitPoint.z * xglCos(actor->yaw);
                hit->localZ = hitPoint.x * xglSin(hitEntry->value54) + hitPoint.z * xglCos(hitEntry->value54);
            }
        }
    }
    if (hitCount != 0) {
        pushDot = dir->x * pushSum.x + dir->z * pushSum.z;
        dirLength = MMathCalcLength(dir);
        if (pushDot < 0.0f) {
            Vu0SefAddVectorXYZ(out, dir, &pushSum);
            sefAddAssignVector(out, &slideSum);
        } else {
            Vu0SefAddVectorXYZ(out, dir, &slideSum);
        }
        outLength = MMathCalcLength(out);
        if (dirLength != 0.0f) {
            if (dirLength < outLength) {
                MMathNormalizeVector2(&segment.vector, out);
                sefScaleVector(out, &segment.vector, dirLength);
            }
        }
    }
    mapFlags = actor->mapFlags;
    if ((mapFlags & 0xFFFFFF00) == 0x200) {
        mapFlagIndex = mapFlags & 0xF;
        if (mapFlagTestBit3(mapFlagIndex) != 0) {
            func_002A5D40(mapFlagIndex, out, out, actor);
        }
    }
    return hitCount != 0;
}

s32 pendingCountGet();

/* Reports the state of loader->pendingLoad: 0 when there is none, 2 or 4 when it is ready, 1 or 3 while it
 * still loads (flag 0x02000000 selects the 1/2 pair). */
s32 streamPendingLoadState(StreamSubject *subject) {
    StreamLoadRequest *pendingLoad;

    if ((subject->streamFlags->flags & 0x02000000) != 0) {
        if (pendingCountGet() == 0) {
            pendingLoad = subject->loader->pendingLoad;
            subject->cachedLoadRequest = pendingLoad;
            if (pendingLoad == 0) {
                return 0;
            }
            if (pendingLoad->readyFlag == 1) {
                return 2;
            }
        }
        return 1;
    }
    pendingLoad = subject->loader->pendingLoad;
    subject->cachedLoadRequest = pendingLoad;
    if (pendingLoad == 0) {
        return 0;
    }
    if (pendingLoad->readyFlag == 1) {
        return 4;
    }
    return 3;
}

s32 streamCacheEntryReady(StreamSubject *subject) {
    StreamLoadRequest *activeLoad;

    activeLoad = subject->loader->activeLoad;
    subject->cachedLoadRequest = activeLoad;
    return activeLoad->readyFlag == 1;
}

u32 xglSRand(void);

/* Sets the range of subject: with flag 0x02000000 a random pick (start 4 with end bounds->value48, or
 * start 0 with end bounds->value44); otherwise start 0 with end bounds->value48. An end of -1 is resolved by
 * slotPlaybackRangeEnd. */
void streamSubjectPickRange(StreamSubject *subject) {
    if ((subject->streamFlags->flags & 0x02000000) != 0) {
        if ((u16) (xglSRand() & 1) != 0) {
            subject->rangeStart = 4;
            subject->rangeEnd = subject->bounds->value48;
        } else {
            subject->rangeStart = 0;
            subject->rangeEnd = subject->bounds->value44;
        }
    } else {
        subject->rangeStart = 0;
        subject->rangeEnd = subject->bounds->value48;
    }
    if (subject->rangeEnd == -1) {
        subject->rangeEnd = slotPlaybackRangeEnd((struct SlotPlayback *) subject->actorState, subject->rangeStart);
    }
}

s32 isOutsideRadius3D(void *, void *, f32);

s32 streamNeedsUpdate(StreamSubject *subject) {
    s32 needsUpdate;

    if ((isOutsideRadius3D(subject->targetActor->positionBlock, subject->actorState->positionBlock, subject->bounds->radius) != 0) || (needsUpdate = pendingCountGet(), (needsUpdate != 0))) {
        needsUpdate = 1;
    }
    return needsUpdate;
}

void streamBeginRecord();
void streamPutFloat(f32);
void streamFlushNoop();
void vectorRandomOffsetXZ(void *, f32, void *);

static inline void subtractVectorXYZ(AlignedVector4 *difference, const AlignedVector4 *minuend,
                                     const DoublewordAlignedVector4 *subtrahend) {
    __asm__ __volatile__("lqc2 vf1, 0(%4)\n"
                         "lqc2 vf2, 0(%5)\n"
                         "vsub.xyz vf1, vf1, vf2\n"
                         "sqc2 vf1, 0(%6)\n"
                         : "=m"(difference->x), "=m"(difference->y), "=m"(difference->z),
                           "=m"(difference->w)
                         : "r"(minuend), "r"(subtrahend), "r"(difference));
}

void func_0027B450();
void streamAppendSubBlock(void *);

/* Steps a probe point up to 10 times toward the block bounds (UnduCheck, streamPositionClear checks), then
 * writes the subject record through func_0027B450 and streamPutFloat. */
void streamProbeAndWriteRecord(StreamSubject *subject) {
    AlignedVector4 probePosition;
    StreamBounds *bounds;
    s32 savedProbeState;
    s32 probeCount;
    s32 probeResult;
    StreamFlagBlock *streamFlags;
    s32 flagWord;

    subject->value50 = (subject->bounds->value24 - subject->actorState->value10) * 0.99f;
    subject->actorValue6BC = subject->actorState->value6BC;
    subject->probeState = 0;
    UnduCheck(&subject->bounds->vector10, 0, &subject->probeState);
    probeCount = 0;
    do {
        savedProbeState = subject->probeState;
        vectorRandomOffsetXZ(&probePosition, subject->value50, &subject->bounds->vector10);
        bounds = subject->bounds;
        subtractVectorXYZ(&subject->vector20, &probePosition, &bounds->vector10);
        probePosition = bounds->vector10;
        probeCount++;
        UnduCheck(&probePosition, (s32) &subject->vector20, &subject->probeState);
        subject->probeState = savedProbeState;
        probeResult = streamPositionClear(&probePosition, subject);
        if (probeResult != 0) {
            break;
        }
    } while (probeCount < 10);

    streamBeginRecord(subject->packetHandle, 0, 0, 2);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 1, 26);
    streamAppendSubBlock(0);
    streamAppendSubBlock(&probePosition);
    streamPutFloat(subject->value5C);
    streamFlushNoop();

    streamFlags = subject->streamFlags;
    flagWord = (streamFlags->flags & 0x7fffffff) | 0x40000000;
    streamFlags->flags = flagWord;
    if (flagWord & 0x02000000) {
        func_0027B450(subject->packetHandle, 0, 5, 18);
        streamPutFloat(subject->bounds->position[0]);
        streamPutFloat(subject->bounds->position[1]);
        streamPutFloat(subject->bounds->position[2]);
        streamFlushNoop();
    } else {
        func_0027B450(subject->packetHandle, 0, 5, 0);
        streamFlushNoop();
    }
    func_0027B450(subject->packetHandle, 0, 3, 14);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 4, 0);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 2, 19);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 6, 29);
    streamFlushNoop();
}

void streamPutWord();

void streamWriteBlockRecord(StreamSubject *subject) {
    StreamFlagBlock *streamFlagWord;
    s32 updatedFlags;

    streamBeginRecord(subject->packetHandle, 0, 0, 2);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 1, 0x1C);
    streamAppendSubBlock(0);
    streamAppendSubBlock(subject->bounds->subBlock);
    streamPutFloat(subject->value5C);
    streamPutFloat(subject->bounds->value60);
    streamPutWord(subject->bounds->value64);
    streamFlushNoop();
    streamFlagWord = subject->streamFlags;
    updatedFlags = (streamFlagWord->flags & 0x7FFFFFFF) | 0x40000000;
    streamFlagWord->flags = updatedFlags;
    if (updatedFlags & 0x02000000) {
        func_0027B450(subject->packetHandle, 0, 5, 0x12);
        streamPutFloat(subject->bounds->position[0]);
        streamPutFloat(subject->bounds->position[1]);
        streamPutFloat(subject->bounds->position[2]);
        streamFlushNoop();
    } else {
        func_0027B450(subject->packetHandle, 0, 5, 0);
        streamFlushNoop();
    }
    func_0027B450(subject->packetHandle, 0, 3, 0xE);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 4, 0);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 2, 0x13);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 6, 0x1D);
    streamFlushNoop();
}

void streamPutHalfword(s16);

void streamWriteStateRecord(StreamSubject *subject) {
    StreamFlagBlock *streamFlagWord;
    s32 updatedFlags;
    s32 packetHandle;

    packetHandle = subject->packetHandle;
    if (subject->recordFormat == 0x3E8) {
        streamBeginRecord(packetHandle, 0, 0, 6);
        streamAppendSubBlock(0);
        streamPutFloat(subject->actorState->value10);
        streamFlushNoop();
    } else {
        streamBeginRecord(packetHandle, 0, 0, 5);
        streamAppendSubBlock(0);
        streamPutFloat(subject->actorState->value10);
        streamPutHalfword(subject->recordFormat);
        streamFlushNoop();
    }
    func_0027B450(subject->packetHandle, 0, 1, 0x18);
    streamAppendSubBlock(0);
    streamAppendSubBlock(0);
    streamPutFloat(subject->value5C);
    streamFlushNoop();
    streamFlagWord = subject->streamFlags;
    updatedFlags = (streamFlagWord->flags & 0x7FFFFFFF) | 0x40000000;
    streamFlagWord->flags = updatedFlags;
    func_0027B450(subject->packetHandle, 0, 3, 0xE);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 4, 0xC);
    streamPutWord(subject->recordFormat);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 2, 0x13);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 5, 0);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 6, 0x1D);
    streamFlushNoop();
}

void streamWriteRangeRecord(StreamSubject *subject) {
    StreamFlagBlock *streamFlagWord;
    s32 updatedFlags;
    StreamActorState *actorState;

    streamBeginRecord(subject->packetHandle, 0, 0, 1);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 1, 0x16);
    streamFlushNoop();
    streamFlagWord = subject->streamFlags;
    updatedFlags = streamFlagWord->flags & 0x3FFFFFFF;
    streamFlagWord->flags = updatedFlags;
    if (updatedFlags & 0x02000000) {
        func_0027B450(subject->packetHandle, 0, 5, 0x12);
        streamPutFloat(subject->bounds->position[0]);
        streamPutFloat(subject->bounds->position[1]);
        streamPutFloat(subject->bounds->position[2]);
        streamFlushNoop();
    } else {
        func_0027B450(subject->packetHandle, 0, 5, 0);
        streamFlushNoop();
    }
    func_0027B450(subject->packetHandle, 0, 3, 0);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 4, 0);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 2, 0x14);
    streamPutHalfword(subject->rangeStart);
    streamPutHalfword(subject->rangeEnd);
    streamPutHalfword(0);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 6, 0x1D);
    streamFlushNoop();
    actorState = subject->actorState;
    UnduCheck(actorState->positionBlock, 0, actorState->collision);
}

void streamWriteModeRecord(StreamSubject *subject) {
    StreamFlagBlock *streamFlagWord;
    s32 updatedFlags;
    s32 packetHandle;
    StreamActorState *actorState;

    streamBeginRecord(subject->packetHandle, 0, 0, 1);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 1, 0x16);
    streamFlushNoop();
    streamFlagWord = subject->streamFlags;
    updatedFlags = streamFlagWord->flags & 0x3FFFFFFF;
    streamFlagWord->flags = updatedFlags;
    if (updatedFlags & 0x02000000) {
        func_0027B450(subject->packetHandle, 0, 5, 0x12);
        streamPutFloat(subject->bounds->position[0]);
        streamPutFloat(subject->bounds->position[1]);
        streamPutFloat(subject->bounds->position[2]);
        streamFlushNoop();
    } else {
        func_0027B450(subject->packetHandle, 0, 5, 0);
        streamFlushNoop();
    }
    packetHandle = subject->packetHandle;
    if (subject->recordFormat == 1) {
        func_0027B450(packetHandle, 0, 3, 0xF);
        streamPutFloat(subject->value60);
        streamPutWord(0x3E8);
        streamFlushNoop();
    } else {
        func_0027B450(packetHandle, 0, 3, 0x11);
        streamPutFloat(subject->value50);
        streamPutFloat(subject->value60);
        streamFlushNoop();
    }
    func_0027B450(subject->packetHandle, 0, 4, 0);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 2, 0x14);
    streamPutHalfword(subject->rangeStart);
    streamPutHalfword(subject->rangeEnd);
    streamPutHalfword(0);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 6, 0x1D);
    streamFlushNoop();
    actorState = subject->actorState;
    UnduCheck(actorState->positionBlock, 0, actorState->collision);
}

void streamWriteSimpleRecord(StreamSubject *subject) {
    StreamFlagBlock *streamFlagWord;
    s32 updatedFlags;

    streamBeginRecord(subject->packetHandle, 0, 0, 1);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 1, 0x17);
    streamAppendSubBlock(0);
    streamAppendSubBlock(0);
    streamPutFloat(subject->value5C);
    streamFlushNoop();
    streamFlagWord = subject->streamFlags;
    updatedFlags = (streamFlagWord->flags & 0x7FFFFFFF) | 0x40000000;
    streamFlagWord->flags = updatedFlags;
    if (updatedFlags & 0x02000000) {
        func_0027B450(subject->packetHandle, 0, 5, 0x12);
        streamPutFloat(subject->bounds->position[0]);
        streamPutFloat(subject->bounds->position[1]);
        streamPutFloat(subject->bounds->position[2]);
        streamFlushNoop();
    } else {
        func_0027B450(subject->packetHandle, 0, 5, 0);
        streamFlushNoop();
    }
    func_0027B450(subject->packetHandle, 0, 3, 0xE);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 4, 0);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 2, 0x15);
    streamPutHalfword(subject->rangeStart);
    streamPutHalfword(subject->rangeEnd);
    streamPutHalfword(0);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 6, 0x1D);
    streamFlushNoop();
}

void streamWriteMinimalRecord(StreamSubject *subject) {
    StreamFlagBlock *streamFlagWord;

    streamBeginRecord(subject->packetHandle, 0, 0, 2);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 1, 0x1B);
    streamAppendSubBlock(0);
    streamAppendSubBlock(subject);
    streamPutFloat(subject->value5C);
    streamFlushNoop();
    streamFlagWord = subject->streamFlags;
    streamFlagWord->flags &= 0x3FFFFFFF;
    func_0027B450(subject->packetHandle, 0, 5, 0x12);
    streamPutFloat(subject->bounds->position[0]);
    streamPutFloat(subject->bounds->position[1]);
    streamPutFloat(subject->bounds->position[2]);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 3, 0xE);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 4, 0);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 2, 0x13);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 6, 0x1D);
    streamFlushNoop();
}

/* Writes the record of a stream subject (second variant). Its flag word gets bit 30 set and bit 31 cleared. */
void func_0027FAA0(StreamSubject *subject) {
    StreamFlagBlock *streamFlagWord;
    s32 updatedFlags;

    streamBeginRecord(subject->packetHandle, 0, 0, 4);
    streamAppendSubBlock(subject);
    streamPutFloat(subject->actorState->value10);
    streamPutWord(0);
    streamPutWord(0);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 1, 0x18);
    streamAppendSubBlock(0);
    streamAppendSubBlock(0);
    streamPutFloat(subject->value5C);
    streamFlushNoop();
    streamFlagWord = subject->streamFlags;
    updatedFlags = (streamFlagWord->flags & 0x7FFFFFFF) | 0x40000000;
    streamFlagWord->flags = updatedFlags;
    if (updatedFlags & 0x02000000) {
        func_0027B450(subject->packetHandle, 0, 5, 0x12);
        streamPutFloat(subject->bounds->position[0]);
        streamPutFloat(subject->bounds->position[1]);
        streamPutFloat(subject->bounds->position[2]);
        streamFlushNoop();
    } else {
        func_0027B450(subject->packetHandle, 0, 5, 0);
        streamFlushNoop();
    }
    func_0027B450(subject->packetHandle, 0, 3, 0xE);
    streamFlushNoop();
    subject->value04 = subject->value04 + subject->actorState->value14;
    subject->value0C = 1.0f;
    func_0027B450(subject->packetHandle, 0, 4, 0xB);
    streamAppendSubBlock(subject);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 2, 0x13);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 6, 0x1D);
    streamFlushNoop();
}

typedef struct StreamHalfwordView {
    s16 value;
} StreamHalfwordView;

/* Writes the record of a stream subject (third variant). bounds->value58 == 1000 selects the first record header;
 * both paths share the tail that sets flag bit 30 and clears bit 31. */
void func_0027FC58(StreamSubject *subject) {
    StreamFlagBlock *streamFlagWord;
    s32 updatedFlags;

    if (subject->bounds->value58 == 1000) {
        streamBeginRecord(subject->packetHandle, 0, 0, 6);
        streamAppendSubBlock(0);
        streamPutFloat(subject->actorState->value10);
        streamPutWord(0);
        streamPutWord(0);
        streamFlushNoop();
    } else {
        streamBeginRecord(subject->packetHandle, 0, 0, 5);
        streamAppendSubBlock(0);
        streamPutFloat(subject->actorState->value10);
        streamPutHalfword(((StreamHalfwordView *) &subject->bounds->value58)->value);
        streamFlushNoop();
    }
    func_0027B450(subject->packetHandle, 0, 1, 0x19);
    streamAppendSubBlock(0);
    streamAppendSubBlock(0);
    streamPutFloat(subject->value5C);
    streamPutFloat(subject->bounds->value50);
    streamPutFloat(subject->bounds->value54);
    streamFlushNoop();
    streamFlagWord = subject->streamFlags;
    updatedFlags = (streamFlagWord->flags & 0x7FFFFFFF) | 0x40000000;
    streamFlagWord->flags = updatedFlags;
    func_0027B450(subject->packetHandle, 0, 3, 0x10);
    streamPutFloat(0.1f);
    streamPutWord(subject->bounds->value58);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 4, 0xC);
    streamPutWord(subject->bounds->value58);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 2, 0x13);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 5, 0);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 6, 0x1D);
    streamFlushNoop();
}

/* Writes the record of a stream subject (fourth variant). Its flag word gets bits 30 and 31 set and its record
 * counter (bits 8..15) advanced; bounds->value58 == 1000 resets the counter to 0. */
void func_0027FE20(StreamSubject *subject) {
    StreamFlagBlock *streamFlagWord;
    s32 recordCounter;

    if (subject->bounds->value58 == 1000) {
        streamBeginRecord(subject->packetHandle, 0, 0, 9);
        streamAppendSubBlock(0);
        streamPutFloat(subject->actorState->value10);
        streamPutHalfword(0);
        streamPutHalfword(subject->bounds->value5C);
        streamPutHalfword(subject->bounds->value5E);
        streamPutHalfword(subject->bounds->value60Half);
        streamPutFloat(subject->bounds->value64Float);
        streamFlushNoop();
    } else {
        streamBeginRecord(subject->packetHandle, 0, 0, 8);
        streamAppendSubBlock(0);
        streamPutFloat(subject->actorState->value10);
        streamPutHalfword(subject->bounds->value58);
        streamPutHalfword(subject->bounds->value5C);
        streamPutHalfword(subject->bounds->value5E);
        streamPutHalfword(subject->bounds->value60Half);
        streamPutFloat(subject->bounds->value64Float);
        streamFlushNoop();
    }
    func_0027B450(subject->packetHandle, 0, 1, 25);
    streamAppendSubBlock(0);
    streamAppendSubBlock(0);
    streamPutFloat(subject->value5C);
    streamPutFloat(subject->bounds->value50);
    streamPutFloat(subject->bounds->value54);
    streamFlushNoop();
    streamFlagWord = subject->streamFlags;
    streamFlagWord->flags |= 0xC0000000;
    recordCounter = subject->bounds->value58;
    if (recordCounter == 1000) {
        streamFlagWord->flags = streamFlagWord->flags & 0xFFFF00FF;
    } else {
        recordCounter = recordCounter + 1;
        streamFlagWord->flags = (streamFlagWord->flags & 0xFFFF00FF) + ((recordCounter & 0xFF) << 8);
    }
    func_0027B450(subject->packetHandle, 0, 3, 14);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 4, 12);
    streamPutWord(subject->bounds->value58);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 2, 19);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 5, 0);
    streamFlushNoop();
    func_0027B450(subject->packetHandle, 0, 6, 29);
    streamFlushNoop();
}

StreamSubject *actorStateGet(void);
StreamActorRequest *actorRequestGet(void);
void sampleRowRandomAverage(void *, void *);

/* Request handler: a four-state machine on request->state: 0 writes the first record and moves to 1; 1 waits
 * for loader->queuedLoad to be ready, then moves to 2; 2 writes the second record and moves to 3; 3 waits for
 * the load again and returns to 0. */
void func_00280060(void) {
    StreamSubject *subject;
    StreamActorRequest *request;

    subject = actorStateGet();
    request = actorRequestGet();
    subject->request = request;
    if (request->state == 0) {
        DoublewordAlignedVector4 recordBlock = {-18.71f, 0.0f, 0.29f, 1.0f};

        request->state = 1;
        sampleRowRandomAverage(&recordBlock, subject->actorState->value6BC);
        streamBeginRecord(subject->packetHandle, 0, 0, 4);
        streamAppendSubBlock(&recordBlock);
        streamPutFloat(1.8f);
        streamPutWord(0);
        streamPutWord(0);
        streamFlushNoop();
        func_0027B450(subject->packetHandle, 0, 1, 0x18);
        streamAppendSubBlock(0);
        streamAppendSubBlock(0);
        streamPutFloat(0.03f);
        streamFlushNoop();
        subject->streamFlags->flags = (subject->streamFlags->flags & 0x7FFFFFFF) | 0x40000000;
        func_0027B450(subject->packetHandle, 0, 3, 0xE);
        streamFlushNoop();
        func_0027B450(subject->packetHandle, 0, 4, 0xB);
        streamAppendSubBlock(&recordBlock);
        streamFlushNoop();
        func_0027B450(subject->packetHandle, 0, 2, 0x13);
        streamFlushNoop();
        func_0027B450(subject->packetHandle, 0, 5, 0);
        streamFlushNoop();
        func_0027B450(subject->packetHandle, 0, 6, 0x1D);
        streamFlushNoop();
        (subject->streamFlags)->readyFlag |= 1;
    } else if (request->state == 1) {
        subject->cachedLoadRequest = subject->loader->queuedLoad;
        if (subject->cachedLoadRequest->readyFlag == 1) {
            request->state = 2;
        }
        return;
    } else if (request->state == 2) {
        request->state = 3;
        streamBeginRecord(subject->packetHandle, 0, 0, 6);
        streamAppendSubBlock(0);
        streamPutFloat(1.8f);
        streamPutWord(0);
        streamPutWord(0);
        streamFlushNoop();
        func_0027B450(subject->packetHandle, 0, 1, 0x18);
        streamAppendSubBlock(0);
        streamAppendSubBlock(0);
        streamPutFloat(0.03f);
        streamFlushNoop();
        subject->streamFlags->flags = (subject->streamFlags->flags & 0x7FFFFFFF) | 0x40000000;
        func_0027B450(subject->packetHandle, 0, 3, 0xE);
        streamFlushNoop();
        func_0027B450(subject->packetHandle, 0, 4, 0xC);
        streamPutWord(0x3E8);
        streamFlushNoop();
        func_0027B450(subject->packetHandle, 0, 2, 0x13);
        streamFlushNoop();
        func_0027B450(subject->packetHandle, 0, 5, 0);
        streamFlushNoop();
        func_0027B450(subject->packetHandle, 0, 6, 0x1D);
        streamFlushNoop();
        (subject->streamFlags)->readyFlag |= 1;
    } else if (request->state == 3) {
        subject->cachedLoadRequest = subject->loader->queuedLoad;
        if (subject->cachedLoadRequest->readyFlag == 1) {
            request->state = 0;
        }
        return;
    }
}

void streamSetFlagTwo(StreamBounds *bounds);

/* Stream subject handler: a state machine on subject->bounds->state (0..4) that writes stream records and
 * sets the readyFlag bit of the flag word; state 4 waits for the cached load and returns to 0. */
void func_00280348(void) {
    StreamSubject *subject;
    s32 loadStatus;

    subject = actorStateGet();
    switch (subject->bounds->state) {
    case 0:
        subject->value5C = subject->bounds->value30;
        streamProbeAndWriteRecord(subject);
        subject->bounds->state = 1;
        subject->bounds->stepCount = 0;
        (subject->streamFlags)->readyFlag |= 1;
        return;
    case 1:
        loadStatus = streamPendingLoadState(subject);
        if (loadStatus == 2) {
            subject->rangeStart = 3;
            subject->rangeEnd = slotPlaybackRangeEnd((struct SlotPlayback *) subject->actorState, 3);
            subject->recordFormat = 1;
            streamWriteModeRecord(subject);
            (subject->streamFlags)->readyFlag |= 1;
            subject->bounds->state = loadStatus;
            return;
        }
        subject->cachedLoadRequest = subject->loader->queuedLoad;
        if (subject->cachedLoadRequest->readyFlag != 1) {
            return;
        }
        subject->bounds->stepCount = subject->bounds->stepCount + 1;
        if (subject->bounds->stepCount >= subject->bounds->stepLimit) {
            streamSubjectPickRange(subject);
            subject->value5C = subject->bounds->value34;
            streamWriteSimpleRecord(subject);
            (subject->streamFlags)->readyFlag |= 1;
            subject->bounds->state = 4;
            subject->bounds->stepCount = 0;
            return;
        }
        subject->value5C = subject->bounds->value30;
        streamProbeAndWriteRecord(subject);
        (subject->streamFlags)->readyFlag |= 1;
        return;
    case 2:
        if (streamCacheEntryReady(subject) == 0) {
            return;
        }
        subject->recordFormat = 1000;
        subject->value5C = subject->bounds->value34;
        streamWriteStateRecord(subject);
        (subject->streamFlags)->readyFlag |= 1;
        subject->bounds->state = 3;
        return;
    case 3:
        streamSetFlagTwo(subject->bounds);
        if (streamNeedsUpdate(subject) == 0) {
            return;
        }
        subject->rangeStart = 0;
        subject->rangeEnd = subject->bounds->value44;
        streamWriteRangeRecord(subject);
        (subject->streamFlags)->readyFlag |= 1;
        subject->bounds->state = 4;
        return;
    case 4:
        if (streamCacheEntryReady(subject) == 0) {
            return;
        }
        subject->bounds->state = 0;
        subject->bounds->stepCount = 0;
        return;
    default:
        return;
    }
}

s32 isPointInsideRotatedEllipse(unsigned char *positionBlock, void *subBlock, f32 value60);
void positionOnRotatedEllipse(StreamSubject *subject, unsigned char *positionBlock, void *subBlock, f32 value60);

/* Stream subject handler: a state machine on bounds->state (0..5) that writes one stream record per step
 * and returns to state 0 when the subject is done. */
void func_00280580(void) {
    StreamSubject *subject;
    StreamBounds *bounds;
    s32 loadStatus;
    subject = actorStateGet();
    bounds = subject->bounds;
    switch (bounds->state) {
    case 0:
        subject->value5C = bounds->value30;
        streamWriteBlockRecord(subject);
        (subject->streamFlags)->readyFlag |= 1;
        subject->bounds->state = 1;
        return;
    case 1:
        loadStatus = streamPendingLoadState(subject);
        if (loadStatus != 2) {
            return;
        }
        subject->rangeStart = 3;
        subject->rangeEnd = slotPlaybackRangeEnd((struct SlotPlayback *) subject->actorState, 3);
        subject->recordFormat = 1;
        streamWriteModeRecord(subject);
        (subject->streamFlags)->readyFlag |= 1;
        subject->bounds->state = loadStatus;
        return;
    case 2:
        if (streamCacheEntryReady(subject) == 0) {
            return;
        }
        subject->recordFormat = 0x3E8;
        subject->value5C = subject->bounds->value34;
        streamWriteStateRecord(subject);
        (subject->streamFlags)->readyFlag |= 1;
        subject->bounds->state = 3;
        return;
    case 3:
        streamSetFlagTwo(bounds);
        if (streamNeedsUpdate(subject) == 0) {
            return;
        }
        subject->rangeStart = 0;
        subject->rangeEnd = subject->bounds->value44;
        streamWriteRangeRecord(subject);
        (subject->streamFlags)->readyFlag |= 1;
        subject->bounds->state = 4;
        return;
    case 4:
        if (streamCacheEntryReady(subject) == 0) {
            return;
        }
        positionOnRotatedEllipse(subject, subject->actorState->positionBlock, &subject->bounds->value50,
                      subject->bounds->value60);
        subject->value5C = subject->bounds->value30;
        func_0027FAA0(subject);
        (subject->streamFlags)->readyFlag |= 1;
        subject->bounds->state = 5;
        return;
    case 5:
        if (streamPendingLoadState(subject) == 2) {
            subject->recordFormat = 0x3E8;
            subject->value5C = subject->bounds->value34;
            streamWriteStateRecord(subject);
            (subject->streamFlags)->readyFlag |= 1;
            subject->bounds->state = 3;
        } else {
            if (isPointInsideRotatedEllipse(subject->actorState->positionBlock, &subject->bounds->value50,
                              subject->bounds->value60) != 0 ||
                (subject->cachedLoadRequest = subject->loader->queuedLoad,
                 subject->cachedLoadRequest->readyFlag == 1)) {
                subject->bounds->state = 0;
            }
        }
        return;
    default:
        return;
    }
}

/* kept apart: +0x1C is pendingLoad here, queuedLoad in StreamLoader */
typedef struct StreamBindingLoader {
    unsigned char unk_00[0x1C];
    StreamLoadRequest *pendingLoad; /* +0x1C */
    unsigned char unk_20[0x4];
    StreamLoadRequest *activeLoad; /* +0x24 */
} StreamBindingLoader;

/* kept apart: record head (StreamRecordHead) at +0x10 and its record-machine fields differ from StreamBounds */
/* kept apart: record head at +0x00 and record table fields differ from StreamSubject */
/* Stream record state machine on bounds->state (0..8 and 12): writes the range, mode and state records as
 * the load and cache checks of each state allow. */
void func_00280790(void) {
    StreamSubject *subject;

    subject = actorStateGet();
    switch (subject->bounds->state) {
    case 0:
        subject->rangeStart = 0;
        subject->rangeEnd = subject->bounds->value44;
        streamWriteRangeRecord(subject);
        subject->streamFlags->readyFlag |= 1;
        subject->bounds->state = 1;
        break;
    case 1:
        if (subject->bounds->value04 != 0) {
            if (streamPendingLoadState(subject) == 2) {
                subject->rangeStart = 3;
                subject->rangeEnd = slotPlaybackRangeEnd((struct SlotPlayback *) subject->actorState, 3);
                subject->recordFormat = 1;
                streamWriteModeRecord(subject);
                subject->streamFlags->readyFlag |= 1;
                subject->bounds->state = 12;
            }
        } else {
            if (streamPendingLoadState(subject) == 2) {
                subject->recordFormat = 1;
                subject->rangeEnd = subject->bounds->value44;
                subject->rangeStart = 0;
                streamWriteModeRecord(subject);
                subject->streamFlags->readyFlag |= 1;
                subject->bounds->state = 5;
            }
        }
        break;
    case 12:
        if (streamCacheEntryReady(subject)) {
            subject->recordFormat = 1000;
            subject->value5C = subject->bounds->value34;
            streamWriteStateRecord(subject);
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 2;
        }
        break;
    case 2:
        ((void (*)(void)) streamSetFlagTwo)(); /* kept: no argument */
        if (streamNeedsUpdate(subject) != 0) {
            subject->rangeStart = 0;
            subject->rangeEnd = subject->bounds->value44;
            streamWriteRangeRecord(subject);
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 3;
        }
        break;
    case 3:
        if (streamCacheEntryReady(subject)) {
            subject->head = subject->bounds->headBlock;
            subject->value5C = subject->bounds->value30;
            func_0027FAA0(subject);
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 4;
        }
        break;
    case 4:
        if (streamPendingLoadState(subject) == 2) {
            subject->rangeStart = 3;
            subject->rangeEnd = slotPlaybackRangeEnd((struct SlotPlayback *) subject->actorState, 3);
            subject->recordFormat = 1;
            streamWriteModeRecord(subject);
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 12;
        } else if (isOutsideRadiusXZ(&subject->bounds->headBlock, subject->actorState->positionBlock,
                                     subject->actorState->value10) == 0) {
            subject->rangeStart = 0;
            subject->rangeEnd = subject->bounds->value44;
            subject->value50 = subject->bounds->value20;
            subject->recordFormat = 0;
            streamWriteModeRecord(subject);
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 1;
        }
        break;
    case 5:
        if (streamPendingLoadState(subject) == 1) {
            subject->rangeStart = 0;
            subject->rangeEnd = subject->bounds->value44;
            streamWriteRangeRecord(subject);
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 6;
        }
        break;
    case 6:
        if (streamCacheEntryReady(subject)) {
            subject->rangeStart = 0;
            subject->rangeEnd = subject->bounds->value44;
            subject->value50 = subject->bounds->value20;
            subject->recordFormat = 0;
            streamWriteModeRecord(subject);
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 1;
        } else if (subject->bounds->value04 == 0) {
            if (streamPendingLoadState(subject) == 2) {
                subject->recordFormat = 1;
                subject->rangeEnd = subject->bounds->value44;
                subject->rangeStart = 0;
                streamWriteModeRecord(subject);
                subject->streamFlags->readyFlag |= 1;
                subject->bounds->state = 5;
            }
        }
        break;
    case 7:
        subject->rangeEnd = subject->bounds->value44;
        subject->value50 = subject->bounds->value20;
        subject->rangeStart = 0;
        subject->recordFormat = 0;
        streamWriteModeRecord(subject);
        subject->streamFlags->readyFlag |= 1;
        subject->bounds->state = 8;
        break;
    case 8:
        if (streamCacheEntryReady(subject)) {
            subject->rangeStart = 0;
            subject->rangeEnd = subject->bounds->value44;
            streamWriteRangeRecord(subject);
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 1;
        }
        break;
    default:
        break;
    }
}

/* kept apart: +0x1C is pendingLoad here, queuedLoad in StreamLoader */
/* kept apart: StreamSubBlock at +0x50 and record fields differ from StreamBounds */
/* kept apart: record head at +0x00 and sub-block fields differ from StreamSubject */
typedef struct StreamWalkSubject {
    DoublewordAlignedVector4 head; /* +0x00: record head copied by the state machine */
    unsigned char unk_10[0x40];
    f32 value50; /* +0x50 */
    unsigned char unk_54[0x8];
    f32 value5C;      /* +0x5C */
    f32 value60;      /* +0x60 */
    s32 recordFormat; /* +0x64: 1 and 0x3E8 select the record variants */
    unsigned char unk_68[0x4];
    s32 rangeEnd;   /* +0x6C */
    s32 rangeStart; /* +0x70 */
    unsigned char unk_74[0x80 - 0x74];
    StreamBounds *bounds; /* +0x80 */
    StreamSubBlock *subBlock;    /* +0x84: bounds+0x50 */
    unsigned char unk_88[0x4];
    StreamLoadRequest *cachedLoadRequest; /* +0x8C: cached by streamCacheEntryReady */
    unsigned char unk_90[0xC];
    StreamActorState *targetActor; /* +0x9C */
    StreamActorState *actorState;  /* +0xA0 */
    unsigned char unk_a4[0x4];
    StreamFlagBlock *streamFlags; /* +0xA8 */
    StreamBindingLoader *loader;  /* +0xAC */
    s32 packetHandle;             /* +0xB0: packet handle of the record builder */
    Vector4 *records;             /* +0xB4: record table */
} StreamWalkSubject;

static inline void streamSubXYZ(StreamWalkSubject *destination, StreamActorState *right) {
    __asm__ __volatile__("lqc2 vf1,0(%0)\n\tlqc2 vf2,0(%1)\n\tvsub.xyz vf1,vf1,vf2\n\tsqc2 vf1,0(%2)"
                         :
                         : "r"(destination), "r"(&right->positionBlock), "r"(destination)
                         : "memory");
}

f32 atan2f(f32, f32);

/* Stream record walker: steps subBlock->index through the record table (limit 2 or more) on the state
 * machine bounds->state (0..6, 13) and writes the mode, minimal and range records of each step. */
void func_00280B28(void) {
    StreamWalkSubject *subject;

    subject = (StreamWalkSubject *) actorStateGet();
    subject->subBlock = &subject->bounds->subBlock;
    if (subject->subBlock->limit < 2) {
        return;
    }
    switch (subject->bounds->state) {
    case 0:
        subject->subBlock->index = 0;
        subject->bounds->stepCount = 0;
        subject->head = subject->records[subject->subBlock->index];
        subject->value5C = subject->bounds->value30;
        streamWriteMinimalRecord((StreamSubject *) subject);
        subject->streamFlags->readyFlag |= 1;
        subject->bounds->state = 1;
        break;
    case 1:
        subject->recordFormat = streamPendingLoadState((StreamSubject *) subject);
        if (subject->recordFormat == 2) {
            subject->rangeStart = 3;
            subject->rangeEnd = slotPlaybackRangeEnd((struct SlotPlayback *) subject->actorState, 3);
            subject->recordFormat = 1;
            streamWriteModeRecord((StreamSubject *) subject);
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 13;
        } else if (subject->recordFormat == 4) {
            if (subject->subBlock->index > 1000) {
                subject->recordFormat = subject->subBlock->index - 1000;
            } else {
                subject->recordFormat = subject->subBlock->index;
            }
            subject->head = subject->records[subject->recordFormat];
            streamSubXYZ(subject, subject->actorState);
            subject->rangeEnd = subject->bounds->value44;
            subject->rangeStart = 0;
            subject->value50 = atan2f(subject->head.x, subject->head.z);
            subject->recordFormat = 0;
            streamWriteModeRecord((StreamSubject *) subject);
            func_0027B450(subject->packetHandle, 0, 5, 18);
            streamPutFloat(subject->bounds->position[0]);
            streamPutFloat(subject->bounds->position[1]);
            streamPutFloat(subject->bounds->position[2]);
            streamFlushNoop();
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 6;
        } else {
            subject->cachedLoadRequest = subject->loader->pendingLoad;
            if (subject->cachedLoadRequest->readyFlag != 1) {
                break;
            }
            if (subject->bounds->value04 != 0) {
                if (subject->subBlock->index > 1000) {
                    subject->subBlock->index = subject->subBlock->index - 1;
                    if (subject->subBlock->index < 1001) {
                        subject->subBlock->index = 0;
                    }
                } else {
                    subject->subBlock->index = subject->subBlock->index + 1;
                    if (subject->subBlock->index >= subject->subBlock->limit) {
                        subject->subBlock->index = subject->subBlock->index + 998;
                        if (subject->subBlock->index < 1001) {
                            subject->subBlock->index = 0;
                        }
                    }
                }
                if (subject->subBlock->index > 1000) {
                    subject->recordFormat = subject->subBlock->index - 1000;
                } else {
                    subject->recordFormat = subject->subBlock->index;
                }
            } else {
                subject->subBlock->index = subject->subBlock->index + 1;
                if (subject->subBlock->index >= subject->subBlock->limit) {
                    subject->subBlock->index = 0;
                }
                subject->recordFormat = subject->subBlock->index;
            }
            subject->bounds->stepCount += 1;
            if ((s16) subject->bounds->stepCount >= subject->bounds->stepLimit) {
                streamSubjectPickRange((StreamSubject *) subject);
                streamWriteRangeRecord((StreamSubject *) subject);
                subject->bounds->stepCount = 0;
                subject->streamFlags->readyFlag |= 1;
                subject->bounds->state = 2;
            } else {
                subject->head = subject->records[subject->recordFormat];
                subject->value5C = subject->bounds->value30;
                streamWriteMinimalRecord((StreamSubject *) subject);
                subject->streamFlags->readyFlag |= 1;
                subject->bounds->state = 1;
            }
        }
        break;
    case 2:
        if (streamPendingLoadState((StreamSubject *) subject) == 2) {
            subject->rangeStart = 3;
            subject->rangeEnd = slotPlaybackRangeEnd((struct SlotPlayback *) subject->actorState, 3);
            subject->recordFormat = 1;
            streamWriteModeRecord((StreamSubject *) subject);
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 13;
        } else if (streamCacheEntryReady((StreamSubject *) subject)) {
            subject->bounds->stepCount = 0;
            if (subject->subBlock->index > 1000) {
                subject->recordFormat = subject->subBlock->index - 1000;
            } else {
                subject->recordFormat = subject->subBlock->index;
            }
            subject->head = subject->records[subject->recordFormat];
            subject->value5C = subject->bounds->value30;
            streamWriteMinimalRecord((StreamSubject *) subject);
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 1;
        }
        break;
    case 13:
        if (streamCacheEntryReady((StreamSubject *) subject)) {
            subject->recordFormat = 1000;
            subject->value5C = subject->bounds->value34;
            streamWriteStateRecord((StreamSubject *) subject);
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 3;
        }
        break;
    case 3:
        ((void (*)(void)) streamSetFlagTwo)();
        if (streamNeedsUpdate((StreamSubject *) subject) != 0) {
            subject->rangeStart = 0;
            subject->rangeEnd = subject->bounds->value44;
            streamWriteRangeRecord((StreamSubject *) subject);
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 4;
        }
        break;
    case 4:
        if (streamCacheEntryReady((StreamSubject *) subject)) {
            if (subject->subBlock->index > 1000) {
                subject->recordFormat = subject->subBlock->index - 1000;
            } else {
                subject->recordFormat = subject->subBlock->index;
            }
            subject->head = subject->records[subject->recordFormat];
            subject->value5C = subject->bounds->value30;
            func_0027FAA0((StreamSubject *) subject);
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 5;
        }
        break;
    case 5:
        if (streamPendingLoadState((StreamSubject *) subject) == 2) {
            subject->rangeStart = 3;
            subject->rangeEnd = slotPlaybackRangeEnd((struct SlotPlayback *) subject->actorState, 3);
            subject->recordFormat = 1;
            streamWriteModeRecord((StreamSubject *) subject);
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 13;
        } else {
            subject->cachedLoadRequest = subject->loader->pendingLoad;
            if (subject->cachedLoadRequest->readyFlag == 1) {
                subject->bounds->state = 1;
            }
        }
        break;
    case 6:
        if (streamPendingLoadState((StreamSubject *) subject) == 3) {
            if (subject->subBlock->index > 1000) {
                subject->recordFormat = subject->subBlock->index - 1000;
            } else {
                subject->recordFormat = subject->subBlock->index;
            }
            subject->head = subject->records[subject->recordFormat];
            subject->value5C = subject->bounds->value30;
            streamWriteMinimalRecord((StreamSubject *) subject);
            subject->streamFlags->readyFlag |= 1;
            subject->bounds->state = 1;
        }
        break;
    default:
        break;
    }
}

typedef struct StreamSubBlockAlt {
    s16 count; /* +0x00 */
    s16 index; /* +0x02 */
    unsigned char unk_04[0xC];
} StreamSubBlockAlt;

/* kept apart: StreamSubBlockAlt at +0x50 differs from StreamBounds subBlock */
typedef struct StreamEntry {
    DoublewordAlignedVector4 head; /* +0x00 */
    s32 rangeEnd;                  /* +0x10 */
    s32 rangeStart;                /* +0x14 */
    f32 value18;                   /* +0x18 */
    unsigned char unk_1C[0x4];
} StreamEntry;

/* kept apart: record head at +0x00 and entry fields differ from StreamSubject */
typedef struct StreamScanSubject {
    DoublewordAlignedVector4 head00; /* +0x00: entry head copied by the state machine */
    unsigned char unk_10[0x40];
    f32 value50; /* +0x50 */
    unsigned char unk_54[0x8];
    f32 value5C;      /* +0x5C */
    f32 value60;      /* +0x60 */
    s32 recordFormat; /* +0x64: 1 and 0x3E8 select the record variants */
    unsigned char unk_68[0x4];
    s32 rangeEnd;   /* +0x6C */
    s32 rangeStart; /* +0x70 */
    unsigned char unk_74[0x80 - 0x74];
    StreamBounds *bounds;          /* +0x80 */
    StreamSubBlockAlt *subBlockPtr;   /* +0x84 */
    StreamActorRequest *request;          /* +0x88 */
    StreamLoadRequest *cachedLoadRequest; /* +0x8C: cached by streamCacheEntryReady */
    unsigned char unk_90[0xC];
    StreamActorState *targetActor; /* +0x9C */
    StreamActorState *actorState;  /* +0xA0 */
    unsigned char unk_a4[0x4];
    StreamFlagBlock *streamFlags;            /* +0xA8: flag word, bit 30 and bit 31 are set/cleared by the writers */
    StreamLoader *loader; /* +0xAC */
    s32 packetHandle;            /* +0xB0: packet handle of the record builder */
    StreamEntry *entries;        /* +0xB4 */
} StreamScanSubject;

/* Stream entry handler: a state machine on bounds->state (0..5, 14) that copies entries[index].head into the
 * subject and writes the mode, state and range records. */
void func_002810F0(void) {
    StreamSubject *subject;
    StreamScanSubject *view;
    StreamEntry *entry;

    subject = (StreamSubject *) actorStateGet();
    view = (StreamScanSubject *) subject;
    view->subBlockPtr = &view->bounds->subBlock;
    switch (view->bounds->state) {
    case 0:
        view->subBlockPtr->index = 0;
        view->head00 = view->entries[0].head;
        view->value5C = view->bounds->value30;
        func_0027FAA0(subject);
        (view->streamFlags)->readyFlag |= 1;
        view->bounds->state = 1;
        break;
    case 1:
        if (streamPendingLoadState(subject) == 2) {
            view->rangeStart = 3;
            view->rangeEnd = slotPlaybackRangeEnd((struct SlotPlayback *) view->actorState, 3);
            view->recordFormat = 1;
            streamWriteModeRecord(subject);
            (view->streamFlags)->readyFlag |= 1;
            view->bounds->state = 14;
            break;
        }
        view->cachedLoadRequest = view->loader->queuedLoad;
        if (view->cachedLoadRequest->readyFlag != 1) {
            break;
        }
        entry = view->entries;
        entry += view->subBlockPtr->index;
        if (entry->rangeEnd != 0) {
            view->value50 = entry->value18;
            view->rangeStart = entry->rangeStart;
            view->rangeEnd = entry->rangeEnd;
            view->recordFormat = 0;
            view->value60 = view->bounds->value30 + view->bounds->value30;
            streamWriteModeRecord(subject);
            (view->streamFlags)->readyFlag |= 1;
            view->bounds->state = 2;
        } else {
            view->bounds->state = 3;
        }
        view->subBlockPtr->index = view->subBlockPtr->index + 1;
        if (view->subBlockPtr->index >= view->subBlockPtr->count) {
            view->subBlockPtr->index = 0;
        }
        break;
    case 2:
        if (streamPendingLoadState(subject) == 2) {
            view->rangeStart = 3;
            view->rangeEnd = slotPlaybackRangeEnd((struct SlotPlayback *) view->actorState, 3);
            view->recordFormat = 1;
            streamWriteModeRecord(subject);
            (view->streamFlags)->readyFlag |= 1;
            view->bounds->state = 14;
            break;
        }
        if (streamCacheEntryReady(subject) != 0) {
            view->bounds->state = 3;
        }
        break;
    case 3:
        view->head00 = view->entries[view->subBlockPtr->index].head;
        view->value5C = view->bounds->value30;
        func_0027FAA0(subject);
        (view->streamFlags)->readyFlag |= 1;
        view->bounds->state = 1;
        break;
    case 14:
        if (streamCacheEntryReady(subject) != 0) {
            view->recordFormat = 1000;
            view->value5C = view->bounds->value34;
            streamWriteStateRecord(subject);
            (view->streamFlags)->readyFlag |= 1;
            view->bounds->state = 4;
        }
        break;
    case 4:
        ((void (*)(void)) streamSetFlagTwo)();
        if (streamNeedsUpdate(subject) != 0) {
            view->rangeStart = 0;
            view->rangeEnd = view->bounds->value44;
            streamWriteRangeRecord(subject);
            (view->streamFlags)->readyFlag |= 1;
            view->bounds->state = 5;
        }
        break;
    case 5:
        if (streamCacheEntryReady(subject) != 0) {
            view->head00 = view->entries[view->subBlockPtr->index].head;
            view->value5C = view->bounds->value30;
            func_0027FAA0(subject);
            (view->streamFlags)->readyFlag |= 1;
            view->bounds->state = 1;
        }
        break;
    }
}

/* kept apart: +0x1C is pendingLoad here, queuedLoad in StreamLoader */

/* kept apart: StreamSubBlock at +0x50 and record fields differ from StreamBounds */
typedef struct StreamBindingBounds {
    unsigned char unk_00[0x4];
    s32 value04; /* +0x04 */
    unsigned char unk_08[0x6];
    u16 state;                          /* +0x0E: state of the record machine, 15 cases */
    DoublewordAlignedVector4 headBlock; /* +0x10: record head copied into the subject */
    f32 value20;                        /* +0x20 */
    f32 value24;                        /* +0x24 */
    unsigned char unk_28[0x4];
    f32 radius;      /* +0x2C */
    f32 value30;     /* +0x30 */
    f32 value34;     /* +0x34 */
    f32 position[3]; /* +0x38 */
    s16 value44;     /* +0x44 */
    s16 stepLimit;     /* +0x46 */
    unsigned char unk_48[0x4];
    u16 stepCount; /* +0x4C */
    unsigned char unk_4E[0x2];
    StreamSubBlock subBlock; /* +0x50: its address goes to streamAppendSubBlock */
    f32 value60;             /* +0x60 */
    s32 value64;             /* +0x64 */
} StreamBindingBounds;

/* kept apart: record head at +0x00 and sub-block fields differ from StreamSubject */
typedef struct StreamBindingSubject {
    DoublewordAlignedVector4 head; /* +0x00: record head copied by the state machine */
    unsigned char unk_10[0x40];
    f32 value50; /* +0x50 */
    unsigned char unk_54[0x8];
    f32 value5C;      /* +0x5C */
    f32 value60;      /* +0x60 */
    s32 recordFormat; /* +0x64: 1 and 0x3E8 select the record variants */
    unsigned char unk_68[0x4];
    s32 rangeEnd;   /* +0x6C */
    s32 rangeStart; /* +0x70 */
    unsigned char unk_74[0x80 - 0x74];
    StreamBindingBounds *bounds; /* +0x80 */
    StreamSubBlock *subBlock;    /* +0x84: bounds+0x50 */
    unsigned char unk_88[0x4];
    StreamLoadRequest *cachedLoadRequest; /* +0x8C: cached by streamCacheEntryReady */
    unsigned char unk_90[0xC];
    StreamActorState *targetActor; /* +0x9C */
    StreamActorState *actorState;  /* +0xA0 */
    unsigned char unk_a4[0x4];
    StreamFlagBlock *streamFlags; /* +0xA8 */
    StreamBindingLoader *loader;  /* +0xAC */
    s32 packetHandle;             /* +0xB0: packet handle of the record builder */
    Vector4 *records;             /* +0xB4: record table */
} StreamBindingSubject;

typedef struct StreamSlotBinding {
    unsigned char unk_00[0x4];
    StreamActorState *actor; /* +0x04 */
} StreamSlotBinding;

/* Stream binding handler: position is the target actor position for mode08 1000, otherwise the position of
 * the slot binding named by mode08; state machine on bounds->state. */
void func_002813E8(void) {
    StreamSubject *subject;
    StreamBindingSubject *view;
    unsigned char *position;

    subject = (StreamSubject *) actorStateGet();
    view = (StreamBindingSubject *) subject;
    if (view->bounds->subBlock.mode08 == 1000) {
        position = view->targetActor->positionBlock;
    } else {
        position = ((StreamSlotBinding *) slotBindingFetch(view->bounds->subBlock.mode08))->actor->positionBlock;
    }

    switch (view->bounds->state) {
    case 0:
        view->value5C = view->bounds->value30;
        streamProbeAndWriteRecord(subject);
        view->bounds->state = 1;
        view->bounds->stepCount = 0;
        view->streamFlags->readyFlag |= 1;
        break;
    case 1:
        if (streamPendingLoadState(subject) == 2) {
            view->rangeStart = 3;
            view->rangeEnd = slotPlaybackRangeEnd((struct SlotPlayback *) view->actorState, 3);
            view->recordFormat = 1;
            streamWriteModeRecord(subject);
            view->streamFlags->readyFlag |= 1;
            view->bounds->state = 14;
        } else if (isOutsideRadiusXZ(&view->bounds->headBlock, position,
                                     view->bounds->value24 - view->targetActor->value10) == 0) {
            view->value5C = view->bounds->value34;
            if (view->bounds->value04 != 0) {
                func_0027FE20(subject);
            } else {
                func_0027FC58(subject);
            }
            view->streamFlags->readyFlag |= 1;
            view->bounds->state = 3;
        } else {
            view->cachedLoadRequest = view->loader->pendingLoad;
            if (view->cachedLoadRequest->readyFlag != 1) {
                break;
            }
            view->bounds->stepCount += 1;
            if ((s16) view->bounds->stepCount >= view->bounds->stepLimit) {
                view->rangeStart = 0;
                view->rangeEnd = view->bounds->value44;
                streamWriteRangeRecord(subject);
                view->streamFlags->readyFlag |= 1;
                view->bounds->state = 2;
                view->bounds->stepCount = 0;
            } else {
                view->value5C = view->bounds->value30;
                streamProbeAndWriteRecord(subject);
                view->streamFlags->readyFlag |= 1;
            }
        }
        break;
    case 2:
        if (streamPendingLoadState(subject) == 2) {
            view->rangeStart = 3;
            view->rangeEnd = slotPlaybackRangeEnd((struct SlotPlayback *) view->actorState, 3);
            view->recordFormat = 1;
            streamWriteModeRecord(subject);
            view->streamFlags->readyFlag |= 1;
            view->bounds->state = 14;
        } else if (isOutsideRadiusXZ(&view->bounds->headBlock, position,
                                     view->bounds->value24 - view->targetActor->value10) == 0) {
            view->value5C = view->bounds->value34;
            if (view->bounds->value04 != 0) {
                func_0027FE20(subject);
            } else {
                func_0027FC58(subject);
            }
            view->streamFlags->readyFlag |= 1;
            view->bounds->state = 3;
        } else {
            goto outsideReady;
        }
        break;
    notOutside:
        view->value5C = view->bounds->value34;
        if (view->bounds->value04 != 0) {
            func_0027FE20(subject);
        } else {
            func_0027FC58(subject);
        }
        view->streamFlags->readyFlag |= 1;
        view->bounds->state = 3;
        break;
    outsideReady:
        if (streamCacheEntryReady(subject)) {
            view->bounds->state = 0;
            view->bounds->stepCount = 0;
        }
        break;
    case 3:
        if (streamPendingLoadState(subject) == 2) {
            view->rangeStart = 3;
            view->rangeEnd = slotPlaybackRangeEnd((struct SlotPlayback *) view->actorState, 3);
            view->recordFormat = 1;
            streamWriteModeRecord(subject);
            view->streamFlags->readyFlag |= 1;
            view->bounds->state = 14;
        } else if (isOutsideRadiusXZ(&view->bounds->headBlock, position,
                                     view->bounds->value24 - view->targetActor->value10) != 0) {
            view->bounds->state = 0;
            view->bounds->stepCount = 0;
        }
        break;
    case 14:
        if (streamCacheEntryReady(subject)) {
            view->recordFormat = 1000;
            view->value5C = view->bounds->value34;
            streamWriteStateRecord(subject);
            view->streamFlags->readyFlag |= 1;
            view->bounds->state = 4;
        }
        break;
    case 4:
        ((void (*)(void)) streamSetFlagTwo)();
        if (streamNeedsUpdate(subject) != 0) {
            view->rangeStart = 0;
            view->rangeEnd = view->bounds->value44;
            streamWriteRangeRecord(subject);
            view->streamFlags->readyFlag |= 1;
            view->bounds->state = 5;
        }
        break;
    case 5:
        if (streamCacheEntryReady(subject)) {
            view->bounds->state = 0;
        }
        break;
    default:
        break;
    }
}

void streamNoOpA(void) {

}

typedef struct StreamRecordHeader {
    unsigned long long word0;
    unsigned long long word1;
} StreamRecordHeader;

typedef struct StreamFlagRecord {
    s32 flags;
    unsigned char unk_04[0xA];
    u16 state; /* +0xE */
} StreamFlagRecord;

/* kept apart: record header at +0x00 and probe fields differ from StreamSubject */
typedef struct StreamProbeSubject {
    StreamRecordHeader header; /* +0x00 */
    unsigned char unk_10[0x40];
    f32 value50; /* +0x50 */
    unsigned char unk_54[0x8];
    f32 value5C;      /* +0x5C */
    f32 value60;      /* +0x60 */
    s32 recordFormat; /* +0x64: 1 and 0x3E8 select the record variants */
    unsigned char unk_68[0x4];
    s32 rangeEnd;   /* +0x6C */
    s32 rangeStart; /* +0x70 */
    unsigned char unk_74[0x80 - 0x74];
    StreamBounds *bounds; /* +0x80 */
    unsigned char unk_84[0x8];
    StreamLoadRequest *cachedLoadRequest; /* +0x8C: cached by streamCacheEntryReady */
    unsigned char unk_90[0xC];
    StreamActorState *targetActor; /* +0x9C */
    StreamActorState *actorState;  /* +0xA0 */
    unsigned char unk_a4[0x4];
    StreamFlagBlock *streamFlags;                 /* +0xA8: flag word, bit 30 and bit 31 are set/cleared by the writers */
    StreamLoader *loader;             /* +0xAC */
    s32 packetHandle;                 /* +0xB0: packet handle of the record builder */
    StreamRecordHeader *recordBuffer; /* +0xB4 */
} StreamProbeSubject;

s32 func_002861C8(void *, void *, void *, void *);
s32 pathGridFindExitCentroid(void *, void *, void *, void *, f32);

/* Stream probe handler on bounds->state (0..3): state 0 writes the mode record; state 1 waits for
 * func_002861C8, state 2 for pathGridFindExitCentroid (then writes the header record); state 3 returns to 1 when the
 * recorded position is outside isOutsideRadiusXZ. */
void func_002817E8(void *actor) {
    StreamProbeSubject *subject;
    s32 state;

    subject = ((StreamProbeSubject * (*) (void *) ) actorStateGet)(actor); /* kept: this handler passes actor */
    state = subject->bounds->state;
    switch (state) {
    case 0: {
        StreamFlagRecord *flags;
        subject->rangeStart = 0;
        subject->rangeEnd = subject->bounds->value44;
        subject->recordFormat = 1;
        streamWriteModeRecord((StreamSubject *) subject);
        subject->bounds->stepCount = 0;
        flags = (StreamFlagRecord *) subject->streamFlags;
        flags->state |= 1;
        subject->bounds->state = 1;
        break;
    }
    case 1: {
        StreamFlagRecord *flags;
        if (func_002861C8(subject->targetActor->positionBlock, subject->actorState->positionBlock,
                          subject->targetActor->collision, subject->actorState->collision) != 0) {
            subject->bounds->state = 2;
        }
        break;
    }
    case 2: {
        StreamFlagRecord *flags;
        StreamActorState *targetState = subject->targetActor;
        StreamActorState *actorState = subject->actorState;
        if (pathGridFindExitCentroid(subject, targetState->positionBlock, actorState->positionBlock, actorState->collision, 2.0f) !=
            0) {
            StreamRecordHeader *record;

            subject->value5C = subject->bounds->value34;
            record = subject->recordBuffer;
            func_0027FAA0((StreamSubject *) subject);
            *record = subject->header;
            flags = (StreamFlagRecord *) subject->streamFlags;
            flags->state |= 1;
            subject->bounds->state = 3;
        }
        break;
    }
    case 3: {
        StreamFlagRecord *flags;
        if (isOutsideRadiusXZ(subject->recordBuffer, subject->actorState->positionBlock,
                              subject->actorState->value10 * 1.4f) == 0) {
            subject->rangeStart = 0;
            subject->recordFormat = 1;
            subject->rangeEnd = subject->bounds->value44;
            streamWriteModeRecord((StreamSubject *) subject);
            flags = (StreamFlagRecord *) subject->streamFlags;
            flags->state |= 1;
            subject->bounds->state = 1;
        }
        break;
    }
    }
}

void streamNoOpB(void) {

}

/* kept apart: record head at +0x00 and scan fields differ from StreamSubject */

typedef struct StreamSlotCursor {
    s16 slot;         /* +0x00 */
    s16 previousSlot; /* +0x02 */
    s16 scanIndex;    /* +0x04 */
} StreamSlotCursor;

typedef struct StreamSlotScan {
    s32 index;
    s32 value;
} StreamSlotScan;

typedef struct StreamBindingRef {
    unsigned char unk_00[0x4];
    StreamActorState *target; /* +0x4 */
} StreamBindingRef;

void slotInstanceInit(s32 slotNumber, s32 initialValue);
void slotDisarmClearFlag(s32 slotNumber);

/* Slot scanner on bounds->state (0..3): state 0 resets the cursor and writes the range record; state 1 scans
 * the slot bindings for the next candidate (slotBindingScanNext); state 2 binds the found slot and writes its
 * records; state 3 waits for the cache and disarms the slot. */
void func_00281980(void) {
    StreamSubject *subject;
    StreamScanSubject *view;
    StreamBounds *bounds;
    StreamSlotCursor *cursor;
    StreamActorState *scanTarget;
    StreamActorState *boundTarget;
    StreamBindingRef *binding;
    StreamSlotScan scan;

    subject = (StreamSubject *) actorStateGet();
    view = (StreamScanSubject *) subject;
    bounds = view->bounds;
    cursor = bounds->subBlock;
    switch (bounds->state) {
    case 0:
        cursor->slot = -1;
        cursor->previousSlot = -1;
        cursor->scanIndex = 0;
        view->rangeStart = 0;
        view->rangeEnd = bounds->value44;
        streamWriteRangeRecord(subject);
        (view->streamFlags)->readyFlag |= 1;
        view->bounds->state = 1;
        break;
    case 1:
        scan.index = cursor->scanIndex;
        scanTarget = slotBindingScanNext(&scan.index, &scan.value);
        if (scanTarget != 0) {
            cursor->scanIndex = scan.index;
            scan.index = scan.index - 1;
            if (scan.value == 0) {
                break;
            }
            if (view->packetHandle == scan.index || scan.index == cursor->slot) {
                break;
            }
            if (isOutsideRadiusXZ(scanTarget->positionBlock, view->actorState->positionBlock,
                                  view->bounds->value24) != 0) {
                break;
            }
            view->value5C = view->bounds->value34;
            view->recordFormat = scan.index;
            streamWriteStateRecord(subject);
            (view->streamFlags)->readyFlag |= 1;
            cursor->slot = scan.index;
            view->bounds->state = 2;
        } else {
            cursor->scanIndex = 0;
        }
        break;
    case 2:
        binding = slotBindingFetch(cursor->slot);
        boundTarget = binding->target;
        if (isOutsideRadiusXZ(boundTarget->positionBlock, view->actorState->positionBlock,
                              (view->actorState->value10 + boundTarget->value10) * 1.1f) == 0) {
            __asm__ __volatile__(
                "lqc2 $vf1,0(%4)\n\tlqc2 $vf2,0(%5)\n\tvsub.xyz $vf1,$vf1,$vf2\n\tsqc2 $vf1,0(%6)"
                : "=m"(view->head00.x), "=m"(view->head00.y), "=m"(view->head00.z),
                  "=m"(view->head00.w)
                : "r"(boundTarget->positionBlock), "r"(view->actorState->positionBlock), "r"(subject));
            view->rangeEnd = view->bounds->value44;
            view->rangeStart = 0;
            view->value50 = atan2f(view->head00.x, view->head00.z);
            view->recordFormat = 0;
            streamWriteModeRecord(subject);
            (view->streamFlags)->readyFlag |= 1;
            view->bounds->state = 3;
            slotInstanceInit(cursor->slot, view->packetHandle);
        } else if (isOutsideRadiusXZ(boundTarget->positionBlock, view->bounds->anchor,
                                     view->bounds->value24) != 0) {
            view->rangeStart = 0;
            view->rangeEnd = view->bounds->value44;
            streamWriteRangeRecord(subject);
            (view->streamFlags)->readyFlag |= 1;
            view->bounds->state = 3;
        }
        break;
    case 3:
        if (streamCacheEntryReady(subject) != 0) {
            view->bounds->state = 1;
            slotDisarmClearFlag(cursor->slot);
        }
        break;
    }
}

/* Installs the stream handler for an event kind (0x1E..0x28) into owner->slot and stores the event as its
 * argument; other kinds leave the slot unchanged. */
void streamSlotHandlerInstall(StreamSlotOwner *owner, StreamEvent *event) {
    switch (event->kind) {
    case 0x28: {
        StreamSlot *slot = owner->slot;
        slot->handler = func_00280060;
        slot->arg = event;
        break;
    }
    case 0x1E: {
        StreamSlot *slot = owner->slot;
        slot->handler = func_00280348;
        slot->arg = event;
        break;
    }
    case 0x1F: {
        StreamSlot *slot = owner->slot;
        slot->handler = func_00280580;
        slot->arg = event;
        break;
    }
    case 0x20: {
        StreamSlot *slot = owner->slot;
        slot->handler = func_00280790;
        slot->arg = event;
        break;
    }
    case 0x21: {
        StreamSlot *slot = owner->slot;
        slot->handler = func_00280B28;
        slot->arg = event;
        break;
    }
    case 0x22: {
        StreamSlot *slot = owner->slot;
        slot->handler = func_002810F0;
        slot->arg = event;
        break;
    }
    case 0x23: {
        StreamSlot *slot = owner->slot;
        slot->handler = func_002813E8;
        slot->arg = event;
        break;
    }
    case 0x24: {
        StreamSlot *slot = owner->slot;
        slot->handler = streamNoOpA;
        slot->arg = event;
        break;
    }
    case 0x25: {
        StreamSlot *slot = owner->slot;
        slot->handler = func_002817E8;
        slot->arg = event;
        break;
    }
    case 0x26: {
        StreamSlot *slot = owner->slot;
        slot->handler = streamNoOpB;
        slot->arg = event;
        break;
    }
    case 0x27: {
        StreamSlot *slot = owner->slot;
        slot->handler = func_00281980;
        slot->arg = event;
        break;
    }
    default:
        return;
    }
}
