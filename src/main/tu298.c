#include "common.h"
#include "shared.h"
#include "vu0_macro.h"
#include "main/tu307.h"
#include "main/tu350.h"
#include "main/undulate.h"

/* One value of the scratchpad block at 0x70000000 (the effect work area). */
#define SEF_SCRATCHPAD(type, offset) (*(type *) (0x70000000 + (offset)))

typedef signed char s8;

typedef int s32;

typedef short s16;

typedef float f32;

typedef unsigned char u8;

typedef unsigned int u32;

typedef unsigned short u16;

/* Stream writer state (global gStreamWriter). */
/* Address of a byte at a runtime offset from a base pointer. */
#define BYTE_OFFSET(base, offset) ((u8 *) (base) + (offset))
/* The s32 entry at byte offset 8 + index * 4 of a SlotRuntime (indexed by index). */
#define SLOT_TABLE_VALUE(state, index) (*(s32 *) BYTE_OFFSET(state, ((index) << 2) + 8))

typedef struct StreamWriter {
    u8 *memoryBase;
    s32 callbackArg;
    s32 memorySize;
    u32 slotCount;
    s32 cursor;
    u8 *sectionBuffer;
    s32 channelId;
    s16 channelHandle;
    u16 subRecordIndex;
    void *unk_20;
    u8 *indexTable;
    s32 streamBits;
    struct ActorRuntime *actorRuntime;
    s32 unk_30;
    s32 flags34;
} StreamWriter;

typedef struct StreamWriterInstanceView {
    u8 unk_00[0x10];
    s32 cursor;
    u8 *sectionBuffer;
    s32 channelId;
    s16 channelHandle;
    s16 unk_1E;
    struct SlotInstance *slotInstance;
    u8 unk_24[4];
    s32 streamBits;
    u8 unk_2C[8];
    s32 flags34;
} StreamWriterInstanceView;

extern StreamWriter gStreamWriter[];

typedef struct SlotSavedValue {
    s32 storedValue;
    s32 unk_04;
} SlotSavedValue;

typedef struct SlotRecord {
    u8 unk_00[0xE];
    u16 pendingFlag;
    u16 slotOffset;
    u16 used;
    u16 limit;
} SlotRecord;

typedef struct SlotRuntime {
    u8 unk_00[0xC];
    void *callback;
    s32 unk_10;
    void *boundRequest;
    SlotSavedValue savedValues[8];
    s32 valueSelector;
    s32 unk_5C;
} SlotRuntime;

typedef struct SlotBinding {
    s32 bindingBits;
    struct ActorSlot *actorSlot;
    SlotRuntime *runtime;
    s16 channelHandle;
} SlotBinding;

typedef struct SlotInstance {
    u8 unk_00[2];
    s16 initialValue;
    s16 unk_04;
    s16 unk_06;
    s16 unk_08;
    u8 unk_0A[0x26];
    f32 scale;
} SlotInstance;

static SlotBinding ** gSlotBindingTable;

typedef struct ActorCommand {
    u8 unk_00[0xE];
    u16 issuedBits;
    DoublewordVector4 vec10;
    f32 unk_20;
    s16 slotNumber;
    s16 rotationAngle;
    s16 rotationStep;
    s16 setFlag800;
    f32 unk_2C;
    f32 unk_30;
    u8 unk_34[8];
    f32 speed;
} ActorCommand;

typedef union ActorRefFlags {
    u32 word;
    s32 signedWord;
} ActorRefFlags;

typedef struct ActorRef {
    u32 flags;
    u8 unk_04[8];
    s16 slotId;
} ActorRef;

typedef struct ActorLink {
    u8 unk_00[0x3C];
    f32 speed;
} ActorLink;

typedef struct ActorParams {
    u8 unk_00[0x10];
    f32 unk_10;
    f32 unk_14;
} ActorParams;

typedef struct ActorSlot {
    u8 unk_00[0x10];
    f32 radius;
    f32 height;
    u8 unk_18[8];
    DoublewordAlignedVector4 position;
    u8 unk_30[0x24];
    f32 motionValue;
    u8 unk_58[0x648];
    u8 probe
        [0xC]; /* kept: the probe calls read this block as MapProbeTransform (tu350.c) or as MapCollisionObject (undulate.c); the casts sit at each call */
    s32 probeCount;
} ActorSlot;

typedef struct ActorBinding {
    u8 unk_00[0x1C];
    ActorLink *motionLink;
    u8 unk_20[0xC];
    ActorParams *motionParams;
    u8 unk_30[0x2C];
    s32 unk_5C;
} ActorBinding;

typedef struct ActorRuntime {
    AlignedVector4 offset;
    u8 unk_10[0x20];
    f32 unk_30;
    u8 unk_34[4];
    f32 unk_38;
    u8 unk_3C[0x1C];
    f32 stepRate;
    u8 unk_5C[8];
    s32 targetId;
    u8 unk_68[0x14];
    ActorCommand *effectCommand;
    u8 unk_80[8];
    void *unk_88;
    u8 unk_8C[4];
    ActorLink *activeMotionLink;
    u8 unk_94[8];
    s32 unk_9C;
    ActorSlot *actorSlot;
    void *subRecord;
    ActorRef *actorRef;
    ActorBinding *binding_AC;
    u8 unk_B0[8];
    void *unk_B8;
    s16 subRecordIndex;
    u8 unk_BE[2];
    u8 unk_C0[0xA];
    s16 unk_CA;
} ActorRuntime;

extern ActorRuntime *gActorRuntime[];
extern ActorCommand *gActorCommand[];
extern s32 gSysHandle[];

void sysHandleSetOrCreate(s32 requestedHandle) {
    MapRecordGroup *createdHandle;

    if (requestedHandle != 0) {
        gSysHandle[0] = requestedHandle;
        return;
    }
    createdHandle = func_002A6FA8(0x100, -1);
    gSysHandle[0] = (s32) createdHandle; /* kept: the handle word stores the record address */
}

void slotBindNoop(s16 slotId) {

}

void slotUnbindNoop(void) {

}

void slotStateReset(SlotBinding *slotBinding)
{
  SlotSavedValue *recordCursor;
  s32 i;
  SlotRuntime *slotRuntime;
  slotRuntime = slotBinding->runtime;
  if (slotRuntime != 0)
  {
    recordCursor = &slotRuntime->savedValues[7];
    slotRuntime->unk_10 = 0;
    slotRuntime->callback = 0;
    for (i = 0; i < 8; i++)
    {
      recordCursor->storedValue = 0;
      recordCursor--;
    }

  }
}

void slotSavedValuesClear(SlotBinding *slotBinding) {
    SlotSavedValue *recordCursor;
    s32 i;
    SlotRuntime *slotRuntime;

    slotRuntime = slotBinding->runtime;
    if (slotRuntime != 0) {
        slotRuntime->unk_10 = 0;
        recordCursor = &slotRuntime->savedValues[7];
        for (i = 0; i < 8; i++) {
            recordCursor->storedValue = 0;
            recordCursor--;
        }
    }
}

extern unsigned char gSectionOffsetBytes[];

typedef union RecordHalfword {
    s16 value;
} RecordHalfword;

void slotSectionRecordsReset();

typedef struct SlotBindingChannel {
    s32 bindingBits;
    s32 channelId;
    SlotRuntime *runtime;
    s16 channelHandle;
    u16 stateFlags;
} SlotBindingChannel;

/*
 * Resets the section records of one slot binding: for each of the 10 sections
 * (sizes in gSectionOffsetBytes) clears two halfwords of the record and, for
 * section 1, fills 32 bytes counting down from 31. Then clears the slot's
 * value selector and its unk_5C word.
 */
void slotSectionRecordsReset(SlotBindingChannel *slotBinding) {
    SlotRuntime *runtime;
    s32 sectionIndex;
    s32 sectionOffset;
    u8 *record;
    u8 *fillAddress;
    s32 fillValue;

    runtime = slotBinding->runtime;
    if (runtime != 0) {
        sectionOffset = 0;
        for (sectionIndex = 0; sectionIndex < 10; sectionIndex++) {
            sectionOffset += gSectionOffsetBytes[sectionIndex];
            record = BYTE_OFFSET(SLOT_TABLE_VALUE(runtime, 0), sectionOffset);
            ((RecordHalfword *) (record + 12))->value = 0;
            ((RecordHalfword *) (record + 14))->value = 0;
            if (sectionIndex == 1) {
                fillAddress = BYTE_OFFSET(SLOT_TABLE_VALUE(runtime, 0), sectionOffset + 55);
                fillValue = 31;
                do {
                    *fillAddress-- = fillValue;
                    fillValue--;
                } while (fillValue >= 0);
                runtime = slotBinding->runtime;
            }
        }
        runtime->valueSelector = 0;
        runtime->unk_5C = 0;
    }
    slotBinding->stateFlags = 0;
}

extern s32 streamChannelClaim();
s32 channelEntryClearActive();

void streamHandleRecreate(void)
{
  if (gStreamWriter[0].channelHandle != -1)
  {
    channelEntryClearActive(gStreamWriter[0].channelHandle);
  }
  gStreamWriter[0].channelHandle = streamChannelClaim(gStreamWriter[0].channelId, 0x3260);
}

void slotSetValueSelector(s32 slotNumber, s32 valueSelector);
void func_0027AB00(s32 slotNumber);

/* Ends the pending value-selector update of a slot (flag bit 1) and clears its state flags. */
void func_0027A220(s32 slotNumber) {
    SlotBindingChannel *slotBinding;

    slotBinding = ((SlotBindingChannel **) gSlotBindingTable)[slotNumber];
    if (slotBinding->stateFlags != 0) {
        if (slotBinding->stateFlags & 1) {
            slotSetValueSelector(slotNumber, slotBinding->runtime->valueSelector);
            func_0027AB00(slotNumber);
        }
    }
    ((SlotBindingChannel **) gSlotBindingTable)[slotNumber]->stateFlags = 0;
    ((SlotBindingChannel **) gSlotBindingTable)[slotNumber]->runtime->unk_5C = 0;
}

/* kept apart: it reads up to +0x38 (unk_38), one word past the 0x38-byte StreamWriter; a 0x3C struct was NOTSTRICT when merged. */
typedef struct StreamWriterExtendedView {
    u8 unk_00[0xC];
    u32 slotCount;
    s32 cursor;
    u8 *sectionBuffer;
    s32 channelId;
    s16 channelHandle;
    u16 subRecordIndex;
    s32 unk_20;
    u8 unk_24[4];
    s32 streamBits;
    struct ActorRuntime *actorRuntime;
    s32 unk_30;
    s32 flags34;
    s32 unk_38;
} StreamWriterExtendedView;

/* Per-frame stream writer update: recreates the channel when stream bit 1 is set, mirrors stream bit 2 into flags34 bit 3 and clears the per-frame stream words. */
s32 streamWriterFrameUpdate(void) {
    if (gStreamWriter[0].streamBits & 1) {
        streamHandleRecreate();
    }
    if (gStreamWriter[0].streamBits & 2) {
        gStreamWriter[0].flags34 |= 8;
    } else {
        gStreamWriter[0].flags34 &= ~8;
    }
    if (((StreamWriterExtendedView *) &gStreamWriter)->unk_38 != 0) {
        ((StreamWriterExtendedView *) &gStreamWriter)->unk_38--;
    }
    gStreamWriter[0].streamBits = 0;
    gStreamWriter->unk_30 = 0;
    return 1;
}

typedef struct StreamDevice {
    u8 unk_000[0x6BC];
    s32 requestedHandle;
} StreamDevice;

void pointSegmentsTick(void);

/* Binds the stream writer to the actor runtime block: sets the system handle from the channel, then records the channel id and the 2051 status word. */
void func_0027A328(void) {
    ActorRuntime *runtime;

    runtime = gStreamWriter[0].actorRuntime;
    sysHandleSetOrCreate(
        ((StreamDevice *) gStreamWriter[0].channelId)->requestedHandle);
    pointSegmentsTick();
    runtime->unk_9C = gStreamWriter[0].channelId;
    func_002A70E8((MapCollisionObject *) &runtime->unk_C0); /* kept: unk_C0 is the head of the collision object */
    runtime->unk_CA = 2051;
}

typedef struct SlotCache {
    u8 unk_00[0x60];
    f32 stepThreshold;
    u8 unk_64[0x18];
    SlotInstance *instance0;
    SlotInstance *instance7;
    u8 unk_84[0x14];
    SlotInstance *instance2;
    s32 unk_9C;
    s32 bindingWord;
    s32 subRecord;
    SlotBindingChannel *binding;
    SlotRuntime *runtime;
    s32 slotNumber;
    SlotInstance *instance9;
    SlotInstance *instance8;
} SlotCache;

SlotBinding *slotBindingFetch(s32 slotNumber);
SlotInstance *slotInstanceFetch(s32 slotNumber, s32 valueSelector, s32 summedLength);
s32 pointSegmentGetSubRecord();

/* Caches the binding and the slot instances of slotNumber in the actor runtime's SlotCache view. */
void slotCacheFill(s32 slotNumber) {
    SlotCache *cache;

    cache = (SlotCache *) gActorRuntime[0];
    cache->binding = ((SlotBindingChannel * (*) (s32 slotNumber)) slotBindingFetch)(slotNumber);
    cache->subRecord = pointSegmentGetSubRecord(cache->binding->channelHandle);
    cache->runtime = cache->binding->runtime;
    cache->bindingWord = cache->binding->channelId;
    cache->slotNumber = slotNumber;
    cache->instance9 = slotInstanceFetch(slotNumber, 0, 9);
    cache->instance8 = slotInstanceFetch(cache->slotNumber, 0, 8);
    cache->stepThreshold = 0.1f;
    cache->instance0 = slotInstanceFetch(cache->slotNumber, 0, 0);
    cache->instance7 = slotInstanceFetch(cache->slotNumber, 0, 7);
    cache->instance2 = slotInstanceFetch(cache->slotNumber, 0, 2);
    cache->instance0->scale = -1000.0f;
}

void actorPathAdvanceNoOrigin(void);

/* While stream flag 2 is set, copies the sub-record index, channel and buffer into the actor runtime, then calls actorPathAdvanceNoOrigin. */
void func_0027A460(void) {
    ActorRuntime *runtime;
    s32 subRecordIndex;

    if ((gStreamWriter[0].flags34 & 2) == 0) {
        return;
    }
    runtime = gStreamWriter[0].actorRuntime;
    subRecordIndex = gStreamWriter[0].subRecordIndex;
    runtime->subRecordIndex = subRecordIndex;
    runtime->actorSlot = (ActorSlot *) gStreamWriter[0].channelId;
    runtime->unk_B8 = gStreamWriter[0].unk_20;
    runtime->subRecord = ((void *(*) (s16 index)) pointSegmentGetSubRecord)((s16) subRecordIndex);
    actorPathAdvanceNoOrigin();
}

typedef struct SlotBufferView {
    s32 bufferSize;
    u8 *bufferStart;
    u8 *bufferCursor;
} SlotBufferView;

typedef struct {
    SlotBinding **table;
} SlotTableViewA;

static s32 gPendingLoadCount[];
static unsigned char gSlotMemoryBlock[];

// Lays out the stream-writer slot state in the scratchpad-backed block at gSlotMemoryBlock: the binding table, 128 binding
// records, one runtime record and 0x900-byte channel area per slot, then the per-slot 1280-byte buffers.
void func_0027A4D0(s32 slotCount) {
    u8 *memoryCursor;
    u8 *runtimeBuffer;
    s32 bufferSize;
    SlotBinding *nextRecord;
    s32 i;
    u8 *buffer = gSlotMemoryBlock;
    SlotBinding **bindingTable;

    if (slotCount < 33) {
        buffer = pointSegmentSystemInitBuffer(buffer);
        gStreamWriter[0].memoryBase = buffer;
        gStreamWriter[0].slotCount = slotCount;
        bindingTable = (SlotBinding **) buffer;
        ((SlotTableViewA *) &gSlotBindingTable)->table = bindingTable;
        buffer = (u8 *) bindingTable + 512;
        nextRecord = (SlotBinding *) buffer;
        for (i = 0; i < 128; i++) {
            bindingTable[i] = nextRecord;
            nextRecord->bindingBits = 0;
            nextRecord->runtime = 0;
            nextRecord++;
        }
        for (i = 0; i < slotCount; i++) {
            bindingTable[i]->runtime = (SlotRuntime *) nextRecord;
            nextRecord = (SlotBinding *) ((u8 *) nextRecord + 0x60);
        }
        memoryCursor = (u8 *) (((s32) nextRecord + 15) & ~15);
        for (i = 0; i < slotCount; i++) {
            gSlotBindingTable[i]->channelHandle = pointSegmentAllocate(memoryCursor, 128);
            memoryCursor += 0x900;
        }
        gStreamWriter[0].subRecordIndex = pointSegmentAllocate(memoryCursor, 128);
        memoryCursor += 0x900;
        gStreamWriter[0].unk_20 = memoryCursor;
        memoryCursor = memoryCursor + 128;
        gStreamWriter[0].indexTable = memoryCursor;
        memoryCursor += 32;
        for (i = 0; i < 32; i++) {
            gStreamWriter[0].indexTable[i] = i;
        }
        memoryCursor = (u8 *) (((s32) memoryCursor + 15) & ~15);
        for (i = slotCount; i < 128; i++) {
            bindingTable = gSlotBindingTable;
            bindingTable[i]->channelHandle = -1;
        }
        bufferSize = 1280;
        for (i = 0; i < slotCount; i++) {
            SlotBinding *binding = gSlotBindingTable[i];

            runtimeBuffer = memoryCursor + i * bufferSize;
            ((SlotBufferView *) binding->runtime)->bufferCursor = runtimeBuffer;
            ((SlotBufferView *) binding->runtime)->bufferStart = runtimeBuffer;
            ((SlotBufferView *) binding->runtime)->bufferSize = bufferSize;
            slotStateReset(binding);
            slotSectionRecordsReset((SlotBindingChannel *) gSlotBindingTable[i]);
        }
        gStreamWriter[0].actorRuntime = &SEF_SCRATCHPAD(struct ActorRuntime, 0x3F10);
        gStreamWriter[0].channelHandle = -1;
        gStreamWriter[0].memorySize = memoryCursor + bufferSize * i - gSlotMemoryBlock;
        gStreamWriter[0].streamBits = 0;
        gStreamWriter[0].flags34 = 0;
        ((s32 *) gStreamWriter)[14] = 0;
        gStreamWriter[0].channelId = 0;
    }
}

void pointSegmentReset();
void slotStateReset(SlotBinding *slotBinding);

/* Claims the first slot binding below the stream's slot count that is free, marks it with 0x10000000 and returns its index, or -1. */
s32 slotBindingClaimFirst(s32 channelId) {
    s32 i;
    SlotBindingChannel *slotBinding;

    for (i = 0; i < gStreamWriter[0].slotCount; i++) {
        slotBinding = ((SlotBindingChannel **) gSlotBindingTable)[i];
        if (slotBinding->bindingBits == 0) {
            pointSegmentReset(slotBinding->channelHandle);
            {
                SlotBindingChannel *record = ((SlotBindingChannel **) gSlotBindingTable)[i];
                record->bindingBits = 0x10000000;
                record->channelId = channelId;
                slotStateReset((SlotBinding *) record); /* kept: record is the SlotBindingChannel view of this binding */
            }
            slotSectionRecordsReset(((SlotBindingChannel **) gSlotBindingTable)[i]);
            return i;
        }
    }
    return -1;
}

/* Claims a free slot binding (marked 0x30000000): first from the stream's slot count up to 128, then from 0 up to that count. Returns its index, or -1. */
s32 slotBindingClaim(s32 channelId) {
    s32 i;
    SlotBindingChannel *slotBinding;

    for (i = gStreamWriter[0].slotCount; i < 128; i++) {
        slotBinding = ((SlotBindingChannel **) gSlotBindingTable)[i];
        if (slotBinding->bindingBits == 0) {
            slotBinding->bindingBits = 0x30000000;
            slotBinding->channelId = channelId;
            slotSectionRecordsReset(slotBinding);
            return i;
        }
    }
    for (i = 0; i < gStreamWriter[0].slotCount; i++) {
        slotBinding = ((SlotBindingChannel **) gSlotBindingTable)[i];
        if (slotBinding->bindingBits == 0) {
            slotBinding->bindingBits = 0x30000000;
            slotBinding->channelId = channelId;
            slotSectionRecordsReset(slotBinding);
            return i;
        }
    }
    return -1;
}

// Per-frame slot callback pass: for each active slot (bindingBits 0x10000000 set, 0x20000000 clear, state 1) it
// runs the slot callback, or else the stored primary and saved callbacks; then func_0027A220 for slots still bound.
void slotRunCallbacks(void) {
    /* kept apart: the primary slot is a SlotSavedValue view of runtime unk_10/boundRequest; the field types decide the emitted order. */
    typedef struct SlotRuntimeDispatch {
        u8 unk_00[0xC];
        void *callback;
        SlotSavedValue primary[1];
        SlotSavedValue savedValues[8];
    } SlotRuntimeDispatch;
    SlotBinding *slotBinding;
    s32 slotIndex;
    s32 savedIndex;
    void (*callback)(void);

    if (streamWriterFrameUpdate() == 0) {
        return;
    }
    func_0027A328();
    slotBinding = gSlotBindingTable[0];
    for (slotIndex = 0; slotIndex < gStreamWriter[0].slotCount; slotIndex++, slotBinding++) {
        if (!(slotBinding->bindingBits & 0x10000000)) {
            continue;
        }
        if (slotBinding->bindingBits & 0x20000000) {
            continue;
        }
        if ((slotBinding->bindingBits & 0xF) != 1) {
            continue;
        }
        slotCacheFill(slotIndex);
        callback = (void (*)(void)) slotBinding->runtime->callback;
        if (callback != 0) {
            callback();
        } else {
            for (savedIndex = 0; savedIndex < 1; savedIndex++) {
                SlotRuntimeDispatch *runtime = (SlotRuntimeDispatch *) slotBinding->runtime;
                void (*primaryCallback)(void) = (void (*)(void)) runtime->primary[savedIndex].storedValue;

                if (primaryCallback != 0) {
                    gStreamWriter[0].callbackArg = runtime->primary[savedIndex].unk_04;
                    primaryCallback();
                }
            }
            for (savedIndex = 0; savedIndex < 8; savedIndex++) {
                SlotRuntime *runtime = slotBinding->runtime;
                void (*savedCallback)(void) = (void (*)(void)) runtime->savedValues[savedIndex].storedValue;

                if (savedCallback != 0) {
                    gStreamWriter[0].callbackArg = runtime->savedValues[savedIndex].unk_04;
                    savedCallback();
                }
            }
        }
    }
    for (slotIndex = 0; slotIndex < gStreamWriter[0].slotCount; slotIndex++) {
        if (gSlotBindingTable[slotIndex]->bindingBits & 0x10000000) {
            func_0027A220(slotIndex);
        }
    }
    func_0027A460();
}

void slotFlagsNotify(s32 slotNumber) {
    extern void slotStateReset();
    s32 flag_bit;
    SlotBinding *slotBinding;

    slotBinding = gSlotBindingTable[slotNumber];
    flag_bit = slotBinding->bindingBits & 0x10000000;
    if (flag_bit != 0) {
        slotBinding->bindingBits = flag_bit;
        if (slotBinding->runtime != 0) {
            pointSegmentReset(slotBinding->channelHandle);
            slotStateReset(gSlotBindingTable[slotNumber]);
            slotSectionRecordsReset((SlotBindingChannel *) gSlotBindingTable[slotNumber]); /* kept: the SlotBindingChannel view, as in slotSectionRecordsReset's definition */
        }
    }
}

/* Applies the pending flags of a slot: when bit 0x10000000 is set the low nibble becomes 1, and bit 0x20000000 re-acquires the channel handle. */
void func_0027AB00(s32 slotNumber) {
    SlotBindingChannel *slotBinding;

    slotBinding = ((SlotBindingChannel **) gSlotBindingTable)[slotNumber];
    if (slotBinding->bindingBits & 0x10000000) {
        slotBinding->bindingBits = (slotBinding->bindingBits & ~0xF) | 1;
        if (slotBinding->bindingBits & 0x20000000) {
            if (slotBinding->channelHandle != -1) {
                channelEntryClearActive(slotBinding->channelHandle);
            }
            ((SlotBindingChannel **) gSlotBindingTable)[slotNumber]->channelHandle =
                streamChannelClaim(((SlotBindingChannel **) gSlotBindingTable)[slotNumber]->channelId, 0x3260);
        }
    }
}

/* Applies the pending flags of every slot below the stream's slot count. */
void slotBindingApplyAll(void) {
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < gStreamWriter[0].slotCount; slotIndex++) {
        func_0027AB00(slotIndex);
    }
}

void slotStateSetReady(s32 slotNumber) {
    SlotBinding *slotBinding;
    s32 bindingBits;

    slotBinding = gSlotBindingTable[slotNumber];
    bindingBits = slotBinding->bindingBits;
    if (bindingBits & 0x10000000) {
        slotBinding->bindingBits = (bindingBits & ~0xF) | 2;
    }
}

/* Moves every pending slot (bit 0x10000000) below the stream's slot count to state 2. */
void func_0027AC30(void) {
    s32 slotIndex;
    SlotBindingChannel *slotBinding;

    for (slotIndex = 0; slotIndex < gStreamWriter[0].slotCount; slotIndex++) {
        slotBinding = ((SlotBindingChannel **) gSlotBindingTable)[slotIndex];
        if (slotBinding->bindingBits & 0x10000000) {
            slotBinding->bindingBits = (slotBinding->bindingBits & ~0xF) | 2;
        }
    }
}

/* Releases a slot binding: with bit 0x20000000 set, clears its channel handle, otherwise calls pointSegmentReset; then zeroes bindingBits. */
void func_0027AC90(s32 slotNumber) {
    SlotBinding *slotBinding;
    SlotBinding **table;

    table = gSlotBindingTable;
    slotBinding = table[slotNumber];
    if (slotBinding->bindingBits & 0x20000000) {
        if (slotBinding->channelHandle != -1) {
            channelEntryClearActive(slotBinding->channelHandle);
            table = gSlotBindingTable;
            table[slotNumber]->channelHandle = -1;
        }
    } else {
        pointSegmentReset(slotBinding->channelHandle);
        table = gSlotBindingTable;
    }
    table[slotNumber]->bindingBits = 0;
}

f32 slotGetScale(s32 slotNumber) {
    return slotInstanceFetch(slotNumber, 0, 0)->scale;
}

void slotSetScale(s32 slotNumber, f32 scale) {
    slotInstanceFetch(slotNumber, 0, 0)->scale = scale;
}

void slotSavedValuesClear(SlotBinding *slotBinding);
void slotSelectActorRequest();
void streamSubjectBuildHandlers();

void slotSetValueSelector(s32 slotNumber, s32 valueSelector) {
    extern void slotSavedValuesClear();
    SlotBinding *slotBinding;
    SlotBinding *refreshedBinding;

    slotBinding = gSlotBindingTable[slotNumber];
    if (slotBinding->runtime != 0) {
        slotSavedValuesClear(slotBinding);
        refreshedBinding = gSlotBindingTable[slotNumber];
        refreshedBinding->runtime->valueSelector = valueSelector;
        slotSelectActorRequest(refreshedBinding);
        streamSubjectBuildHandlers(gSlotBindingTable[slotNumber]);
    }
}

extern unsigned char actorSlotBindingUpdate[];

/* Arms a slot with its callback (actorSlotBindingUpdate), sets stream flag 1 and bindingBits 0x100000, and sets the instance to 1000 with zero unk_04 and unk_06. */
void func_0027AE00(s32 slotNumber) {
    SlotInstance *slotInstance;
    SlotBinding *slotBinding;
    s32 bindingBits;

    slotInstance = slotInstanceFetch(slotNumber, 0, 8);
    gStreamWriter[0].flags34 |= 1;
    slotBinding = gSlotBindingTable[slotNumber];
    slotBinding->runtime->callback = actorSlotBindingUpdate;
    bindingBits = slotBinding->bindingBits;
    slotBinding->bindingBits = bindingBits | 0x100000;
    slotInstance->initialValue = 1000;
    slotInstance->unk_06 = 0;
    slotInstance->unk_04 = 0;
}

void slotInstanceInit(s32 slotNumber, s32 initialValue)
{
  SlotInstance *slotInstance;
  SlotBinding *slotBinding;
  slotInstance = slotInstanceFetch(slotNumber, 0, 8);
  slotInstance->initialValue = initialValue;
  slotBinding = gSlotBindingTable[slotNumber];
  slotInstance->unk_06 = -1;
  slotBinding->runtime->callback = actorSlotBindingUpdate;
  slotBinding->bindingBits = slotBinding->bindingBits | 0x100000;
  slotInstance->unk_04 = 0;
}

void slotDisarmClearFlag(s32 slotNumber)
{
  SlotBinding *slotBinding;
  s32 bindingBits;
  s32 flags34;
  slotBinding = gSlotBindingTable[slotNumber];
  bindingBits = slotBinding->bindingBits & 0xFFEFFFFF;
  slotBinding->bindingBits = bindingBits;
  slotBinding->runtime->callback = 0;
  flags34 = gStreamWriter[0].flags34 & (~1);
  gStreamWriter[0].flags34 = flags34;
}

extern unsigned char actorChaseRuleApply[];

void slotArmWithCallback(s32 slotNumber)
{
  s32 bindingBits;
  SlotBinding *slotBinding;
  slotBinding = gSlotBindingTable[slotNumber];
  slotBinding->runtime->callback = actorChaseRuleApply;
  bindingBits = slotBinding->bindingBits | 0x100000;
  slotBinding->bindingBits = bindingBits;
}

void slotDisarm(s32 slotNumber) {
    SlotBinding *slotBinding;

    slotBinding = gSlotBindingTable[slotNumber];
    slotBinding->bindingBits &= 0xFFEFFFFF;
    slotBinding->runtime->callback = 0;
}

extern unsigned char slotRecordClearVector[];

typedef struct ChannelRuntime {
    u8 unk_00[0xC];
    union {
        void *callback;
        s32 callbackWord;
    };
} ChannelRuntime;

typedef struct ChannelBinding {
    s32 bindingBits;
    u8 unk_04[4];
    ChannelRuntime *runtime;
} ChannelBinding;

static inline ChannelBinding *slotBindingAt(s32 slotNumber) {
    return (ChannelBinding *) gSlotBindingTable[slotNumber];
}

void xenoActorSetResetFlags(ChannelBinding *slotBinding);

/* Arms the reset path of a slot with callback slotRecordClearVector and bit 0x200000, unless bit 0x100000 is already set, then sets its reset flags. */
void func_0027AFA8(s32 slotNumber) {
    SlotInstance *slotInstance;
    ChannelBinding *slotBinding;
    s32 bindingBits;

    slotInstance = ((SlotInstance * (*) (s32 slotNumber, s32 valueSelector, s32 summedLength))
                        slotInstanceFetch)(slotNumber, 0, 8);
    slotBinding = slotBindingAt(slotNumber);
    bindingBits = slotBinding->bindingBits;
    slotBinding->runtime->callback = slotRecordClearVector;
    if (!(bindingBits & 0x100000)) {
        slotBinding->bindingBits = bindingBits | 0x200000;
        slotInstance->unk_04 = 0;
    }
    xenoActorSetResetFlags(slotBindingAt(slotNumber));
}

void sbNativeChildClearStateBits(SlotBinding *slotBinding);

typedef struct SlotTableRef {
    SlotBinding **entries;
} SlotTableRef;

/* Clears the callback and bit 0x200000 of a slot, then its state bits. */
void func_0027B020(s32 slotNumber) {
    SlotBinding *slotBinding;
    s32 bindingBits;

    slotBinding = ((SlotTableRef *) &gSlotBindingTable)->entries[slotNumber];
    bindingBits = slotBinding->bindingBits;
    slotBinding->runtime->callback = 0;
    slotBinding->bindingBits = bindingBits & 0xFFDFFFFF;
    sbNativeChildClearStateBits(slotBinding);
}

extern unsigned char actorPathAdvance[];
void xenoActorActivateChannel(ChannelBinding *slotBinding);

/* Activates the channel path of a slot: callback actorPathAdvance and bit 0x400000 (instance counters cleared on the first activation). */
void func_0027B068(s32 slotNumber) {
    SlotInstance *slotInstance;
    ChannelBinding *slotBinding;
    s32 bindingBits;

    slotInstance = ((SlotInstance * (*) (s32 slotNumber, s32 valueSelector, s32 summedLength))
                        slotInstanceFetch)(slotNumber, 0, 8);
    slotBinding = slotBindingAt(slotNumber);
    bindingBits = slotBinding->bindingBits;
    slotBinding->runtime->callback = actorPathAdvance;
    if (!(bindingBits & 0x400000)) {
        slotBinding->bindingBits = bindingBits | 0x400000;
        slotInstance->unk_04 = 0;
        slotInstance->unk_08 = 0;
    }
    xenoActorActivateChannel(slotBindingAt(slotNumber));
}

void xenoActorClearResetFlags(SlotBinding *slotBinding);

/* Clears the callback and bit 0x400000 of a slot, then its channel reset flags. */
void func_0027B0E0(s32 slotNumber) {
    SlotBinding *slotBinding;
    s32 bindingBits;

    slotBinding = ((SlotTableRef *) &gSlotBindingTable)->entries[slotNumber];
    bindingBits = slotBinding->bindingBits;
    slotBinding->runtime->callback = 0;
    slotBinding->bindingBits = bindingBits & 0xFFBFFFFF;
    xenoActorClearResetFlags(slotBinding);
}

typedef struct {
    SlotBindingChannel **table;
} SlotTableView;

// Slot binding record for index, through the table in gSlotBindingTable.
static inline SlotBindingChannel *bindingAt(s32 index) {
    return ((SlotTableView *) &gSlotBindingTable)->table[index];
}

// Re-claims the stream channel of slot slotNumber when its 0x20000000 flag is set; clears 0x10000 afterwards.
void slotReclaimChannel(s32 slotNumber) {
    SlotBindingChannel *slotBinding;
    s16 channelHandle;

    slotBinding = bindingAt(slotNumber);
    if (slotBinding->bindingBits & 0x20000000) {
        if (slotBinding->channelHandle != -1) {
            channelEntryClearActive(slotBinding->channelHandle);
        }
        channelHandle = streamChannelClaim(bindingAt(slotNumber)->channelId, 0x3260);
        bindingAt(slotNumber)->channelHandle = channelHandle;
    }
    bindingAt(slotNumber)->bindingBits &= ~0x10000;
}

/* Marks a slot pending with bit 0x10000; when bit 0x20000000 is set, its channel handle is released first. */
void func_0027B1C8(s32 slotNumber) {
    SlotBinding **table;
    s32 channelHandle;

    table = gSlotBindingTable;
    if ((table[slotNumber]->bindingBits & 0x20000000) != 0) {
        channelHandle = table[slotNumber]->channelHandle;
        if (channelHandle != -1) {
            channelEntryClearActive(channelHandle);
            table = gSlotBindingTable;
            table[slotNumber]->channelHandle = -1;
        }
    }
    table[slotNumber]->bindingBits |= 0x10000;
}

/* kept apart: the word at +0x20 is a SlotInstance pointer here but a void pointer or s32 in StreamWriter, and +0x1E is unk_1E[2]. */
/* While stream flag 2 is clear, sets it, releases the stream channel and clears the slot instance's unk_04 and unk_08. */
void func_0027B250(void) {
    s32 channelHandle;
    SlotInstance *slotInstance;

    if ((gStreamWriter[0].flags34 & 2) == 0) {
        channelHandle = gStreamWriter[0].channelHandle;
        gStreamWriter[0].flags34 |= 2;
        slotInstance = ((StreamWriterInstanceView *) &gStreamWriter)->slotInstance;
        if (channelHandle != -1) {
            channelEntryClearActive(channelHandle);
        }
        slotInstance->unk_04 = 0;
        slotInstance->unk_08 = 0;
    }
}

/* kept apart: the word at +0x20 is a SlotInstance pointer here and +0x1E a signed halfword, not the StreamWriter subRecordIndex. */
/* Clears stream flag 2, releases the channel of unk_1E and creates the stream channel again with the 0x3260 request. */
void func_0027B2B0(void) {
    gStreamWriter[0].flags34 &= ~2;
    pointSegmentReset(((StreamWriterInstanceView *) &gStreamWriter)->unk_1E);
    if (gStreamWriter[0].channelHandle != -1) {
        channelEntryClearActive(gStreamWriter[0].channelHandle);
    }
    gStreamWriter[0].channelHandle =
        streamChannelClaim(gStreamWriter[0].channelId, 0x3260);
}

s32 streamSetValueFlag(s32 channelId)
{
  s32 streamBits;
  streamBits = gStreamWriter[0].streamBits | 1;
  gStreamWriter[0].channelId = channelId;
  gStreamWriter[0].streamBits = streamBits;
  return streamBits;
}

static s32 gPendingLoadCount[2];

void pendingCountSet(s32 pendingCount) {
    gPendingLoadCount[0] = pendingCount;
}

s32 pendingCountGet(void) {
    return gPendingLoadCount[0];
}

s32 accumulateTableBytes(s32 summedLength)
{
  s32 runningSum;
  u32 summedIndex;
  int zero;
  u8 *summedByte;
  runningSum = 0;
  summedIndex = 0;
  zero = 0;
  if (summedLength != zero)
  {
    loop_2:
    summedByte = &gSectionOffsetBytes[summedIndex];

    summedIndex += 1;
    runningSum += *summedByte;
    if (summedIndex < 0xAU)
    {
      if (summedIndex != summedLength)
      {
        goto loop_2;
      }
    }
  }
  return runningSum;

}

s32 accumulateTableBytes(s32 count);

void streamBeginSection(SlotBinding *slotBinding, s32 valueSelector, s32 summedLength)
{
    extern s32 accumulateTableBytes();
  s32 sectionAddress;
  sectionAddress = SLOT_TABLE_VALUE(slotBinding->runtime, valueSelector) + accumulateTableBytes(summedLength);
  gStreamWriter[0].sectionBuffer = (u8 *) sectionAddress;
  gStreamWriter[0].cursor = 0;
}

void streamBeginSection(SlotBinding *owner, s32 index, s32 count);

/* The 0x10-byte header written at the start of each stream record. */
typedef struct StreamRecordHeader {
    u8 unk_00[4];
    s32 unk_04;
    u8 unk_08[4];
    s16 recordId;
    s16 unk_0E;
} StreamRecordHeader;

void streamBeginRecord(s32 slotNumber, s32 valueSelector, s32 summedLength, s32 recordId)
{
  s32 cursor;
  StreamRecordHeader *streamRecordHeader;
  streamBeginSection(gSlotBindingTable[slotNumber], valueSelector, summedLength);
  streamRecordHeader = (StreamRecordHeader *) gStreamWriter[0].sectionBuffer;
  streamRecordHeader->unk_04 = 0;
  streamRecordHeader->recordId = recordId;
  cursor = gStreamWriter[0].cursor + 0x10;
  streamRecordHeader->unk_0E = 0;
  gStreamWriter[0].cursor = cursor;
}

void streamBeginSection(SlotBinding *slotBinding, s32 valueSelector, s32 summedLength);

/* Begins a stream record: opens a section for the slot and writes the 0x10-byte record header with recordId. */
void func_0027B450(s32 slotNumber, s32 valueSelector, s32 summedLength, s32 recordId) {
    s32 cursor;
    StreamRecordHeader *streamRecordHeader;
    streamBeginSection(gSlotBindingTable[slotNumber], valueSelector, summedLength);
    streamRecordHeader = (StreamRecordHeader *) gStreamWriter[0].sectionBuffer;
    streamRecordHeader->unk_04 = 0;
    streamRecordHeader->recordId = recordId;
    cursor = gStreamWriter[0].cursor + 0x10;
    streamRecordHeader->unk_0E = 0;
    gStreamWriter[0].cursor = cursor;
}

/* Appends a 0x10-byte record header at the stream cursor and advances the cursor by 0x10. */
void streamAppendRecordHeader(StreamRecordHeader *header) {
    *(StreamRecordHeader *) (gStreamWriter[0].sectionBuffer + gStreamWriter[0].cursor) = *header;
    gStreamWriter[0].cursor = gStreamWriter[0].cursor + 0x10;
}

s8 *streamPutByte(s32 streamByte)
{
  s8 *writeAddress;
  s32 cursor;
  writeAddress = (s8 *) (gStreamWriter[0].sectionBuffer + gStreamWriter[0].cursor);
  *writeAddress = streamByte;
  cursor = gStreamWriter[0].cursor + 1;
  gStreamWriter[0].cursor = cursor;
  return writeAddress;
}

void streamPutHalfword(s32 streamHalfword)
{
  s32 cursor;
  s16 *writeAddress;
  cursor = gStreamWriter[0].cursor + 2;
  writeAddress = (s16 *) (gStreamWriter[0].sectionBuffer + gStreamWriter[0].cursor);
  gStreamWriter[0].cursor = cursor;
  *writeAddress = streamHalfword;
}

s32 *streamPutWord(s32 streamWord)
{
  s32 *writeAddress;
  s32 cursor;
  writeAddress = (s32 *) (gStreamWriter[0].sectionBuffer + gStreamWriter[0].cursor);
  *writeAddress = streamWord;
  cursor = gStreamWriter[0].cursor + 4;
  gStreamWriter[0].cursor = cursor;
  return writeAddress;
}

void streamPutFloat(f32 streamFloat)
{
  s32 cursor;
  f32 *writeAddress;
  cursor = gStreamWriter[0].cursor + 4;
  writeAddress = (f32 *) (gStreamWriter[0].sectionBuffer + gStreamWriter[0].cursor);
  gStreamWriter[0].cursor = cursor;
  *writeAddress = streamFloat;
}

/* Copies a 16-byte sub-block (when given) to the stream cursor and advances the cursor by 16. */
void streamAppendSubBlock(void *subBlock) {
    s32 cursor;
    u8 *dst;
    dst = gStreamWriter[0].sectionBuffer + gStreamWriter[0].cursor;
    if (subBlock != 0) {
        __builtin_memcpy(dst, subBlock, 16);
    }
    cursor = gStreamWriter[0].cursor + 16;
    gStreamWriter[0].cursor = cursor;
}

void streamFlushNoop(void) {

}

SlotInstance *slotInstanceFetch(s32 slotNumber, s32 valueSelector, s32 summedLength)
{
    extern s32 accumulateTableBytes();
  return (SlotInstance *) (SLOT_TABLE_VALUE(gSlotBindingTable[slotNumber]->runtime, valueSelector) + accumulateTableBytes(summedLength));
}

/* kept apart: the word at 0x04 is actorId here, but the channel id or actor slot pointer in the other binding views */
typedef struct SlotBindingActorView {
    s32 bindingBits;
    s32 actorId;
    SlotRuntime *runtime;
    s16 channelHandle;
} SlotBindingActorView;

/* Returns the index of the first of the 128 slot bindings in use whose actorId is the given one, or -1. */
s32 slotFindActorBinding(s32 actorId) {
    s32 i;
    SlotBindingActorView *slotBinding;

    for (i = 0; i < 128; i++) {
        slotBinding = ((SlotBindingActorView **) gSlotBindingTable)[i];
        if (slotBinding->bindingBits != 0) {
            if (slotBinding->actorId == actorId) {
                return i;
            }
        }
    }
    return -1;
}

SlotBinding *slotBindingFetch(s32 slotNumber) {
    return gSlotBindingTable[slotNumber];
}

s32 slotSelectedTableValueGet(SlotBinding *slotBinding)
{
  SlotRuntime *slotRuntime;
  slotRuntime = slotBinding->runtime;
  return SLOT_TABLE_VALUE(slotRuntime, slotRuntime->valueSelector);
}

s32 slotRecordValueGet(SlotBinding *slotBinding, s32 savedValueIndex) {
    return slotBinding->runtime->savedValues[savedValueIndex].unk_04;
}

ActorCommand *actorRequestGet(void) {
    return gActorCommand[0];
}

ActorRuntime *actorStateGet(void) {
    return gActorRuntime[0];
}

extern s32 gActorId[];

s32 actorIdGet(void) {
    return gActorId[0];
}

void actorIdSet(s32 actorId) {
    gActorId[0] = actorId;
}

extern s32 D_005A8198[];

s32 sceneWordGet(void) {
    return D_005A8198[0];
}

extern s32 D_005A81A0[];

s32 sceneCountGet(void) {
    return D_005A81A0[0];
}

extern s32 D_005A81A4[];

s32 sceneFlagWordGet(void) {
    return D_005A81A4[0];
}

extern s32 D_005A81B4[];

s32 sceneBit1Get(void) {
    return D_005A81B4[0] & 1;
}

s32 sceneBit8Get(void) {
    return D_005A81B4[0] & 8;
}

void streamSetFlagTwo(void)
{
  gStreamWriter[0].streamBits = gStreamWriter[0].streamBits | 2;
}

static unsigned char gSlotMemoryBlock[32918];

u8 *auxBufferGet(void) {
    return gSlotMemoryBlock;
}

void auxBufferNoop(void) {

}

ActorCommand *actorRequestGet(void);
ActorRuntime *actorStateGet(void);

void actorRequestBindPrimary(void) {
    extern s32 pointSegmentInit(s16, ActorSlot *, s32, s32, f32);
    u16 issuedBits;
    ActorRuntime *actorRuntime;
    ActorCommand *actorCommand;

    actorRuntime = actorStateGet();
    actorCommand = actorRequestGet();
    issuedBits = actorCommand->issuedBits;
    actorRuntime->unk_88 = actorCommand;
    if (!(issuedBits & 1 & 0xFFFF)) {
        actorCommand->issuedBits = issuedBits | 1;
        pointSegmentInit(actorRuntime->actorRef->slotId, actorRuntime->actorSlot, 0, 0x1021, 0.0f);
    }
}

void actorRequestBindSecondary(void) {
    extern s32 pointSegmentInit(s16, ActorSlot *, s32, s32, f32);
    u16 issuedBits;
    ActorRuntime *actorRuntime;
    ActorCommand *actorCommand;

    actorRuntime = actorStateGet();
    actorCommand = actorRequestGet();
    issuedBits = actorCommand->issuedBits;
    actorRuntime->unk_88 = actorCommand;
    if (!(issuedBits & 1 & 0xFFFF)) {
        actorCommand->issuedBits = issuedBits | 1;
        pointSegmentInit(actorRuntime->actorRef->slotId, actorRuntime->actorSlot, 0, 0x1021, 0.0f);
    }
}

void actorRequestBindTertiary(void) {
    extern s32 pointSegmentInit(s16, ActorSlot *, s32, s32, f32);
    u16 issuedBits;
    ActorRuntime *actorRuntime;
    ActorCommand *actorCommand;

    actorRuntime = actorStateGet();
    actorCommand = actorRequestGet();
    issuedBits = actorCommand->issuedBits;
    actorRuntime->unk_88 = actorCommand;
    if (!(issuedBits & 1 & 0xFFFF)) {
        actorCommand->issuedBits = issuedBits | 1;
        pointSegmentInit(actorRuntime->actorRef->slotId, actorRuntime->actorSlot, 0, 0x1021, 0.0f);
    }
}

void slotBindNoop(s16 slotId);
void slotRecordSetScale(s16, f32);

void actorEffectRequestBindA(void) {
    extern void pointSegmentInit(s16, ActorSlot *, Vector4 *, s32, f32);
    u16 issuedBits;
    ActorRuntime *actorRuntime;
    ActorCommand *actorCommand;

    actorRuntime = actorStateGet();
    actorCommand = actorRuntime->effectCommand;
    issuedBits = actorCommand->issuedBits;
    if (!(issuedBits & 1 & 0xFFFF)) {
        actorCommand->issuedBits = issuedBits | 1;
        pointSegmentInit(actorRuntime->actorRef->slotId, actorRuntime->actorSlot, &actorCommand->vec10.vector, 0x10105011, actorCommand->unk_20);
        slotRecordSetScale(actorRuntime->actorRef->slotId, 0.2f);
    }
    slotBindNoop(actorRuntime->actorRef->slotId);
}

/* Effect request of the actor: when the command bit 1 is clear, binds the channel of its slot number, sends effect 0x10105041 with scale 0.2 and sets bit 1. */
void func_0027B970(void) {
    extern void pointSegmentInit(s16, ActorSlot *, s32 *, s32, f32);
    ActorRuntime *actorRuntime;
    SlotBinding *slotBinding;
    s32 channelHandle;

    actorRuntime = ((ActorRuntime * (*) (void) ) actorStateGet)();
    if (!(actorRuntime->effectCommand->issuedBits & 1)) {
        slotBinding = slotBindingFetch(actorRuntime->effectCommand->slotNumber);
        channelHandle = slotBinding->channelHandle;
        actorRuntime->effectCommand->issuedBits |= 1;
        pointSegmentInit(actorRuntime->actorRef->slotId, actorRuntime->actorSlot, &channelHandle, 0x10105041,
                      actorRuntime->effectCommand->unk_20);
        slotRecordSetScale(actorRuntime->actorRef->slotId, 0.2f);
    }
    slotBindNoop(actorRuntime->actorRef->slotId);
}

void actorEffectRequestBindB(void) {
    extern void pointSegmentInit(s16, ActorSlot *, s32, s32, f32);
    u16 issuedBits;
    ActorRuntime *actorRuntime;
    ActorCommand *actorCommand;

    actorRuntime = actorStateGet();
    actorCommand = actorRuntime->effectCommand;
    issuedBits = actorCommand->issuedBits;
    if (!(issuedBits & 1 & 0xFFFF)) {
        actorCommand->issuedBits = issuedBits | 1;
        pointSegmentInit(actorRuntime->actorRef->slotId, actorRuntime->actorSlot, actorRuntime->unk_9C, 0x10105021, actorCommand->unk_20);
        slotRecordSetScale(actorRuntime->actorRef->slotId, 0.2f);
    }
    slotBindNoop(actorRuntime->actorRef->slotId);
}

extern void xglMatrixStackUnit(void);
extern void xglMatrixStackRotY(f32 angle);
extern void xglMatrixStackMulVector(Vector4 *destination, Vector4 *source);

/* The effect command of an actor runtime, read through its ActorCommand view. */
#define ACTOR_EFFECT_ALT(runtime) ((ActorCommand *) (runtime)->effectCommand)

/* Drives the rotating effect of the actor: the first call binds the channel and sets the start vector; later calls step rotationAngle by rotationStep. */
void func_0027BA90(void) {
    extern void pointSegmentInit(s16, ActorSlot *, void *, s32, f32);
    extern void func_00279DD8(s16, Vector4 *);
    extern void pointSegmentStorePending(s16, Vector4 *);
    extern void slotRecordSetFlag800(s16, s32);
    extern void xglMatrixStackUnit(void);
    extern void xglMatrixStackRotY(f32);
    extern void xglMatrixStackMulVector(Vector4 *, Vector4 *);
    ActorRuntime *actorRuntime;
    SlotBindingChannel *binding;
    s32 handle;
    s16 angle;
    DoublewordVector4 vectorA;
    DoublewordVector4 vectorB;

    actorRuntime = actorStateGet();
    if ((actorRuntime->effectCommand->issuedBits & 1) == 0) {
        binding = (SlotBindingChannel *) slotBindingFetch(ACTOR_EFFECT_ALT(actorRuntime)->slotNumber); /* kept: the SlotBindingChannel view of the binding */
        handle = binding->channelHandle;
        actorRuntime->effectCommand->issuedBits |= 1;
        pointSegmentInit(actorRuntime->actorRef->slotId, actorRuntime->actorSlot, &handle, 0x10105041,
                      actorRuntime->effectCommand->unk_20);
        slotRecordSetScale(actorRuntime->actorRef->slotId, 0.2f);
        vectorB.vector.x = 0.0f;
        vectorB.vector.y = 0.0f;
        vectorB.vector.z = ACTOR_EFFECT_ALT(actorRuntime)->unk_2C;
        vectorB.vector.w = 1.0f;
        vectorA = vectorB;
        xglMatrixStackUnit();
        xglMatrixStackRotY((f32) ACTOR_EFFECT_ALT(actorRuntime)->rotationAngle * 0.1f * 3.1415927f / 180.0f);
        xglMatrixStackMulVector(&vectorA.vector, &vectorA.vector);
        func_00279DD8(actorRuntime->actorRef->slotId, &vectorA.vector);
        if (ACTOR_EFFECT_ALT(actorRuntime)->setFlag800 != 0) {
            slotRecordSetFlag800(actorRuntime->actorRef->slotId, 1);
        } else {
            slotRecordSetFlag800(actorRuntime->actorRef->slotId, 0);
        }
    } else if (ACTOR_EFFECT_ALT(actorRuntime)->rotationStep != 0) {
        vectorA.vector.x = 0.0f;
        vectorA.vector.y = 0.0f;
        vectorA.vector.z = ACTOR_EFFECT_ALT(actorRuntime)->unk_2C;
        vectorA.vector.w = 1.0f;
        vectorB = vectorA;
        ACTOR_EFFECT_ALT(actorRuntime)->rotationAngle = (u16) ACTOR_EFFECT_ALT(actorRuntime)->rotationAngle + (u16) ACTOR_EFFECT_ALT(actorRuntime)->rotationStep;
        xglMatrixStackUnit();
        xglMatrixStackRotY((f32) ACTOR_EFFECT_ALT(actorRuntime)->rotationAngle * 0.1f * 3.1415927f / 180.0f);
        xglMatrixStackMulVector(&vectorB.vector, &vectorB.vector);
        pointSegmentStorePending(actorRuntime->actorRef->slotId, &vectorB.vector);
        angle = ACTOR_EFFECT_ALT(actorRuntime)->rotationAngle;
        if (angle >= 3600) {
            ACTOR_EFFECT_ALT(actorRuntime)->rotationAngle = (s16) (ACTOR_EFFECT_ALT(actorRuntime)->rotationAngle - 3600);
        } else if (angle < -3599) {
            ACTOR_EFFECT_ALT(actorRuntime)->rotationAngle = (u16) ACTOR_EFFECT_ALT(actorRuntime)->rotationAngle + 3600;
        }
    }
    slotBindNoop(actorRuntime->actorRef->slotId);
}

typedef union VectorWords {
    Vector4 vec;
    u64 words[2];
} VectorWords;

/* Effect request that rotates the start vector by the command rotation angle: the first call binds and sends the effect, later calls step the angle by the rotation step and wrap it at 0xE10. */
void func_0027BCE0(void) {
    extern void pointSegmentInit(s16, ActorSlot *, s32, s32, f32);
    extern void slotRecordSetFlag800(s16, s32);
    extern void func_00279DD8(s16, Vector4 *);
    extern void pointSegmentStorePending(s16, Vector4 *);
    extern void xglMatrixStackUnit(void);
    extern void xglMatrixStackRotY(f32);
    extern f32 D_0054F86C;
    extern f32 D_0054F870;
    extern f32 D_0054F874;
    extern f32 D_0054F878;
    extern f32 D_0054F87C;
    VectorWords start;
    VectorWords vector;
    u16 issuedBits;
    ActorRuntime *actorRuntime;

    actorRuntime = ((ActorRuntime * (*) (void) ) actorStateGet)();
    issuedBits = actorRuntime->effectCommand->issuedBits;
    if (!(issuedBits & 1 & 0xFFFF)) {
        actorRuntime->effectCommand->issuedBits = issuedBits | 1;
        pointSegmentInit(actorRuntime->actorRef->slotId, actorRuntime->actorSlot, actorRuntime->unk_9C,
                      0x10105021, actorRuntime->effectCommand->unk_20);
        slotRecordSetScale(actorRuntime->actorRef->slotId, D_0054F86C);
        vector.vec.x = 0.0f;
        vector.vec.y = 0.0f;
        vector.vec.z = actorRuntime->effectCommand->unk_2C;
        vector.vec.w = 1.0f;
        start = vector;
        xglMatrixStackUnit();
        xglMatrixStackRotY((actorRuntime->effectCommand->rotationAngle * D_0054F870 * D_0054F874) / 180.0f);
        xglMatrixStackMulVector((Vector4 *) &start.vec, (Vector4 *) &start.vec);
        func_00279DD8(actorRuntime->actorRef->slotId, &start.vec);
        if (actorRuntime->effectCommand->setFlag800 != 0) {
            slotRecordSetFlag800(actorRuntime->actorRef->slotId, 1);
        } else {
            slotRecordSetFlag800(actorRuntime->actorRef->slotId, 0);
        }
    } else if (actorRuntime->effectCommand->rotationStep != 0) {
        start.vec.x = 0.0f;
        start.vec.y = 0.0f;
        start.vec.z = actorRuntime->effectCommand->unk_2C;
        start.vec.w = 1.0f;
        vector = start;
        actorRuntime->effectCommand->rotationAngle += actorRuntime->effectCommand->rotationStep;
        xglMatrixStackUnit();
        xglMatrixStackRotY((actorRuntime->effectCommand->rotationAngle * D_0054F878 * D_0054F87C) / 180.0f);
        xglMatrixStackMulVector((Vector4 *) &vector.vec, (Vector4 *) &vector.vec);
        pointSegmentStorePending(actorRuntime->actorRef->slotId, &vector.vec);
        if (actorRuntime->effectCommand->rotationAngle >= 0xE10) {
            actorRuntime->effectCommand->rotationAngle -= 0xE10;
        } else if (actorRuntime->effectCommand->rotationAngle < -0xE0F) {
            actorRuntime->effectCommand->rotationAngle += 0xE10;
        }
    }
    slotBindNoop(actorRuntime->actorRef->slotId);
}

void actorEffectRequestBindC(void) {
    extern void pointSegmentInit(s16, ActorSlot *, Vector4 *, s32, f32);
    u16 issuedBits;
    ActorRuntime *actorRuntime;
    ActorCommand *actorCommand;

    actorRuntime = actorStateGet();
    actorCommand = actorRuntime->effectCommand;
    issuedBits = actorCommand->issuedBits;
    if (!(issuedBits & 1 & 0xFFFF)) {
        actorCommand->issuedBits = issuedBits | 1;
        /* kept: the raw +0x14 offset from vec10 is the command word at +0x24, not a vector field */
        pointSegmentInit(actorRuntime->actorRef->slotId, actorRuntime->actorSlot, (Vector4 *) ((u8 *) &actorCommand->vec10 + 0x14), 0x10105021, actorCommand->unk_20);
        slotRecordSetScale(actorRuntime->actorRef->slotId, 0.2f);
    }
    slotBindNoop(actorRuntime->actorRef->slotId);
}

typedef struct BindRequest {
    u8 unk_00[0xC];
    u16 bindState;
    u16 pendingBits;
} BindRequest;

/* Selects the actor request handler for the bind state of the slot's current request (states 1-9) and records it in the slot runtime. */
void slotSelectActorRequest(SlotBinding *slotBinding) {
    SlotRuntime *slotRuntime;
    BindRequest *request;

    slotRuntime = slotBinding->runtime;
    request = (BindRequest *) SLOT_TABLE_VALUE(slotRuntime, slotRuntime->valueSelector);
    request->pendingBits = 0;
    switch (request->bindState) {
    case 1:
        slotRuntime->boundRequest = request;
        slotRuntime->unk_10 = (s32) actorRequestBindPrimary;
        return;
    case 2:
        slotRuntime->boundRequest = request;
        slotRuntime->unk_10 = (s32) actorRequestBindSecondary;
        return;
    case 3:
        slotRuntime->boundRequest = request;
        slotRuntime->unk_10 = (s32) actorRequestBindTertiary;
        return;
    case 4:
        slotRuntime->boundRequest = request;
        slotRuntime->unk_10 = (s32) actorEffectRequestBindA;
        return;
    case 5:
        slotRuntime->boundRequest = request;
        slotRuntime->unk_10 = (s32) func_0027B970;
        return;
    case 6:
        slotRuntime->boundRequest = request;
        slotRuntime->unk_10 = (s32) actorEffectRequestBindB;
        return;
    case 8:
        slotRuntime->boundRequest = request;
        slotRuntime->unk_10 = (s32) func_0027BA90;
        return;
    case 9:
        slotRuntime->boundRequest = request;
        slotRuntime->unk_10 = (s32) func_0027BCE0;
        return;
    case 7:
        slotRuntime->boundRequest = request;
        slotRuntime->unk_10 = (s32) actorEffectRequestBindC;
        break;
    }
}

/* Moves a value down toward 0.4 (pending decrease) or up toward 0.9 by 0.02 steps, then clears the pending flag. */
void valueStepDownUp(f32 *value, s32 *pendingDecrease) {
    if (*pendingDecrease != 0) {
        *value = *value - 0.02f;
        if (*value < 0.4f) {
            *value = 0.4f;
        }
    } else {
        *value = *value + 0.02f;
        if (0.9f < *value) {
            *value = 0.9f;
        }
    }
    *pendingDecrease = 0;
}

/* Moves a value up by 0.02, clamped to 1.0, and clears the pending flag. */
void valueStepUpClamped(f32 *value, s32 *pendingFlag) {
    *value = *value + 0.02f;
    if (1.0f < *value) {
        *value = 1.0f;
    }
    *pendingFlag = 0;
}

extern f32 UnduCheck(Vector4 *position, const Vector4 *delta, MapCollisionObject *object);

/* Resets the actor's active motion link to the current request command (zero vector, motion value stepped to 1.0), copying the slot scale into the effect command when the slot has one. */
void func_0027C130(void) {
    ActorRuntime *actorRuntime;
    ActorCommand *actorCommand;
    f32 scale;
    f32 zero;
    ActorSlot *slot;
    /* kept apart: the actorSlot word is read through the union (alias set 0); a direct pointer read was NOTSTRICT. */
    typedef union {
        s32 bits;
        ActorSlot *slot;
    } ActorSlotWordUnion;

    actorRuntime = actorStateGet();
    actorCommand = actorRequestGet();
    zero = 0.0f;
    actorRuntime->activeMotionLink = (ActorLink *) actorCommand;
    *(f32 *) &actorCommand->vec10 = zero;
    actorCommand->vec10.vector.y = zero;
    actorCommand->vec10.vector.z = zero;
    slot = ((ActorSlotWordUnion *) &actorRuntime->actorSlot)->slot;
    scale = UnduCheck(&((ActorSlot *) slot)->position, 0, (MapCollisionObject *) ((ActorSlot *) slot)->probe);
    if (scale != -1000.0f) {
        ((ActorCommand *) actorRuntime->effectCommand)->unk_30 = scale;
    }
    valueStepUpClamped(&((ActorCommand *) actorRuntime->activeMotionLink)->vec10.vector.w, &actorRuntime->binding_AC->unk_5C);
}

typedef ActorCommand ActorLinkView;

/* kept apart: the head (+0x00..+0x2F) is a named vector and float layout that differs from ActorRuntime. */
typedef struct ActorProbeMotionRuntime {
    f32 unk_00;
    s32 unk_04;
    f32 unk_08;
    u8 unk_0C[4];
    DoublewordAlignedVector4 unk_10;
    u8 unk_20[0xC];
    f32 unk_2C;
    DoublewordVector4 vec30;
    u8 unk_40[0x10];
    f32 unk_50;
    f32 unk_54;
    f32 stepRate;
    u8 unk_5C[0x20];
    ActorCommand *effectCommand;
    u8 unk_80[8];
    void *unk_88;
    u8 unk_8C[4];
    ActorLinkView *activeMotionLink;
    u8 unk_94[8];
    ActorSlot *targetSlot;
    ActorSlot *actorSlot;
    u8 unk_A4[4];
    ActorRef *actorRef;
    ActorBinding *binding_AC;
} ActorProbeMotionRuntime;

extern f32 MMathCalcLength(f32 *vector);
float xglSin(float angle);
float xglCos(float angle);
void slideSweepSlotPush(f32 *position, ActorProbeMotionRuntime *state, f32 *vector);
void streamSweepPosition(ActorProbeMotionRuntime *state);

/* Updates the actor motion from the probe offset: with no pending motion offset the vector follows sin/cos of the slot motion value, otherwise the slot position; then stores the probe scale and speed and steps the link value. */
void func_0027C1C0(void) {
    ActorProbeMotionRuntime *state;
    ActorCommand *request;
    ActorSlot *slot;
    f32 zero;
    f32 probeScale;
    f32 length;

    state = ((ActorProbeMotionRuntime * (*) (void) ) actorStateGet)();
    state->activeMotionLink = ((ActorCommand * (*) (void) ) actorRequestGet)();
    zero = 0.0f;
    state->vec30.vector.x = state->vec30.vector.z = state->vec30.vector.w = zero;
    state->vec30.vector.y = zero;
    probeScale = zero;
    mapProbeFlagOff(&state->vec30.vector, &state->vec30.vector, (struct MapProbeTransform *) state->actorSlot->probe);
    state->vec30.vector.x += state->activeMotionLink->vec10.vector.x;
    state->vec30.vector.z += state->activeMotionLink->vec10.vector.z;
    slideSweepSlotPush(&state->vec30.vector.x, state, &state->vec30.vector.x);
    streamSweepPosition(state);
    if (state->unk_00 == probeScale && state->unk_08 == probeScale) {
        probeScale = UnduCheck(
            &state->actorSlot->position, 0, (MapCollisionObject *) state->actorSlot->probe);
        state->unk_08 = zero;
        state->unk_00 = zero;
        state->vec30.vector.x = xglSin(state->actorSlot->motionValue);
        state->vec30.vector.z = xglCos(state->actorSlot->motionValue);
    } else {
        slot = state->actorSlot;
        state->unk_10 = slot->position;
        probeScale = UnduCheck(
            &slot->position, (const Vector4 *) state, (MapCollisionObject *) slot->probe);
        Vu0SubVectorXYZ12(state, &state->unk_10, &state->actorSlot->position);
    }
    if (probeScale != -1000.0f) {
        state->effectCommand->unk_30 = probeScale;
    }
    state->unk_04 = 0;
    length = MMathCalcLength((f32 *) state);
    request = state->activeMotionLink;
    request->vec10.vector.x = request->vec10.vector.y = request->vec10.vector.z = 0.0f;
    request->speed = length;
    valueStepDownUp(&state->activeMotionLink->vec10.vector.w, &state->binding_AC->unk_5C);
}

typedef struct ActorMotionRequest {
    u8 unk_00[0xE];
    u16 issuedBits;
    f32 offset[4];
    f32 unk_20;
    u8 unk_24[0xC];
    f32 unk_30;
    u8 unk_34[8];
    f32 length;
} ActorMotionRequest;

typedef union ActorMotionVector {
    struct {
        f32 x;
        f32 y;
        f32 z;
        f32 w;
    } vector;
    long long words[2];
} ActorMotionVector;

/* kept apart: the head (+0x00..+0x2F) is a named float layout that differs from ActorRuntime. */
typedef struct ActorProbeFlagRuntime {
    f32 unk_00;
    s32 unk_04;
    f32 unk_08;
    f32 unk_0C;
    f32 unk_10[4];
    u8 unk_20[0xC];
    f32 unk_2C;
    f32 unk_30;
    s32 unk_34;
    f32 unk_38;
    f32 unk_3C;
    u8 unk_40[0x10];
    f32 unk_50;
    f32 unk_54;
    f32 stepRate;
    u8 unk_5C[0x20];
    ActorCommand *effectCommand;
    u8 unk_80[8];
    void *unk_88;
    u8 unk_8C[4];
    ActorLink *activeMotionLink;
    u8 unk_94[8];
    s32 unk_9C;
    ActorSlot *actorSlot;
    ActorBinding *binding_A4;
    ActorRef *actorRef;
    ActorBinding *binding_AC;
} ActorProbeFlagRuntime;

extern void xglVectorScaleXYZ(f32 *vector, f32 scale);
void func_00279FB8(s32 slotId, ActorBinding *binding);

/* Updates the actor motion from the probe offset for the motion-flag path (0x4A0000000000) and the plain path, stores the probe scale, and steps the link value. */
void func_0027C380(void) {
    ActorProbeFlagRuntime *state;
    ActorSlot *slot;
    ActorBinding *binding;
    f32 zero;
    f32 probeScale;
    f32 length;
    ActorMotionRequest *request;

    state = ((ActorProbeFlagRuntime * (*) (void) ) actorStateGet)();
    state->activeMotionLink = (ActorLink *) ((ActorCommand * (*) (void) ) actorRequestGet)();
    binding = state->binding_A4;
    if (*(s32 *) &binding->unk_00[0x14] & 0x800) {
        func_00279FB8(state->actorRef->slotId, binding);
        binding = state->binding_A4;
    }
    ((ActorMotionVector *) &state->unk_30)->vector.y = 0;
    if (*(long long *) &binding->unk_00[0x10] & 0x4A0000000000LL) {
        ((ActorMotionVector *) &state->unk_30)->vector.x = 0;
        ((ActorMotionVector *) &state->unk_30)->vector.z = 0;
        ((ActorMotionVector *) &state->unk_30)->vector.w = 0;
        mapProbeFlagOff((Vector4 *) &state->unk_30, (Vector4 *) &state->unk_30, (struct MapProbeTransform *) state->actorSlot->probe);
        ((ActorMotionVector *) &state->unk_30)->vector.x +=
            ((ActorMotionRequest *) state->activeMotionLink)->offset[0];
        ((ActorMotionVector *) &state->unk_30)->vector.z +=
            ((ActorMotionRequest *) state->activeMotionLink)->offset[2];
        slideSweepSlotPush(&state->unk_30, (ActorProbeMotionRuntime *) state, &state->unk_30);
        streamSweepPosition((ActorProbeMotionRuntime *) state);
        if (state->unk_00 == 0.0f && state->unk_08 == 0.0f) {
            probeScale = UnduCheck(
                &((ActorSlot *) state->actorSlot)->position, 0, (MapCollisionObject *) state->actorSlot->probe);
            state->unk_08 = 0;
            state->unk_00 = 0;
            ((ActorMotionVector *) &state->unk_30)->vector.x =
                xglSin(((ActorSlot *) state->actorSlot)->motionValue);
            ((ActorMotionVector *) &state->unk_30)->vector.z =
                xglCos(((ActorSlot *) state->actorSlot)->motionValue);
        } else {
            *(long long *) &state->unk_10[0] = *(long long *) &((ActorSlot *) state->actorSlot)->position;
            *(long long *) &state->unk_10[2] = *(long long *) &state->actorSlot->unk_00[0x28];
            probeScale = UnduCheck(
                &((ActorSlot *) state->actorSlot)->position, (const Vector4 *) state, (MapCollisionObject *) state->actorSlot->probe);
            __asm__ __volatile__("lqc2 vf1, 0(%0)\n\t"
                                 "lqc2 vf2, 0(%1)\n\t"
                                 "vsub.xyz vf1, vf1, vf2\n\t"
                                 "sqc2 vf1, 0(%2)"
                                 :
                                 : "r"(state->unk_10), "r"(&((ActorSlot *) state->actorSlot)->position), "r"(state)
                                 : "memory");
        }
        if (probeScale != -1000.0f) {
            state->effectCommand->unk_30 = probeScale;
        }
        if (*(s32 *) &state->binding_A4->unk_00[0x14] & 0x200) {
            ((ActorMotionRequest *) state->activeMotionLink)->issuedBits = 1;
        }
    } else {
        probeScale = ((ActorMotionRequest *) state->activeMotionLink)->unk_30;
        xglVectorScaleXYZ(&state->unk_30, probeScale);
        ((ActorMotionVector *) &state->unk_30)->vector.w = probeScale;
        mapProbeFlagOff((Vector4 *) &state->unk_30, (Vector4 *) &state->unk_30, (struct MapProbeTransform *) state->actorSlot->probe);
        if (sceneBit8Get()) {
            *(long long *) &state->unk_10[0] = ((ActorMotionVector *) &state->unk_30)->words[0];
            *(long long *) &state->unk_10[2] = ((ActorMotionVector *) &state->unk_30)->words[1];
        }
        ((ActorMotionVector *) &state->unk_30)->vector.x +=
            ((ActorMotionRequest *) state->activeMotionLink)->offset[0];
        ((ActorMotionVector *) &state->unk_30)->vector.z +=
            ((ActorMotionRequest *) state->activeMotionLink)->offset[2];
        slideSweepSlotPush(&state->unk_30, (ActorProbeMotionRuntime *) state, &state->unk_30);
        streamSweepPosition((ActorProbeMotionRuntime *) state);
        if (sceneBit8Get()) {
            ((ActorMotionVector *) &state->unk_30)->words[0] = *(long long *) &state->unk_10[0];
            ((ActorMotionVector *) &state->unk_30)->words[1] = *(long long *) &state->unk_10[2];
        }
        slot = state->actorSlot;
        *(long long *) &state->unk_10[0] = *(long long *) &((ActorSlot *) slot)->position;
        *(long long *) &state->unk_10[2] = *(long long *) &slot->unk_00[0x28];
        probeScale = UnduCheck(&((ActorSlot *) slot)->position,
                                                                                (const Vector4 *) state, (MapCollisionObject *) slot->probe);
        __asm__ __volatile__("lqc2 vf1, 0(%0)\n\t"
                             "lqc2 vf2, 0(%1)\n\t"
                             "vsub.xyz vf1, vf1, vf2\n\t"
                             "sqc2 vf1, 0(%2)"
                             :
                             : "r"(state->unk_10), "r"(&((ActorSlot *) state->actorSlot)->position), "r"(state)
                             : "memory");
        if (probeScale != -1000.0f) {
            state->effectCommand->unk_30 = probeScale;
        }
    }
    state->unk_04 = 0;
    length = MMathCalcLength((f32 *) state);
    request = (ActorMotionRequest *) state->activeMotionLink;
    zero = 0.0f;
    ((ActorMotionVector *) request->offset)->vector.z = zero;
    ((ActorMotionVector *) request->offset)->vector.y = zero;
    ((ActorMotionVector *) request->offset)->vector.x = zero;
    request->length = length;
    valueStepDownUp(&((ActorMotionRequest *) state->activeMotionLink)->offset[3], &state->binding_AC->unk_5C);
}

typedef struct ActorMotionRangeRequest {
    u8 unk_00[0xE];
    u16 issuedBits;
    f32 offset[4];
    f32 unk_20;
    u8 unk_24[0xC];
    f32 unk_30;
    f32 unk_34;
    f32 unk_38;
    f32 length;
} ActorMotionRangeRequest;

extern f32 slotRecordGetLength(s32 slotId);

// Wrapper over Vu0SubVectorXYZ12 (destination = minuend - subtrahend).
static inline void vu0SubVectorXYZ12Inline(void *destination, const void *minuend, const void *subtrahend) {
    Vu0SubVectorXYZ12(destination, minuend, subtrahend);
}

/* Updates the actor motion along the probe flag path (0xA0000000000) or scales by slot record length ramp, then sweeps and steps the link value. */
void func_0027C6A8(void) {
    ActorProbeFlagRuntime *probeState;
    ActorMotionVector *motionVector;
    ActorCommand *linkCommand;
    f32 scale;
    f32 gain;
    f32 span;
    f32 probeScale;
    f32 length;
    f32 zeroValue;

    probeState = ((ActorProbeFlagRuntime * (*) (void) ) actorStateGet)();
    probeState->activeMotionLink = (ActorLink *) ((ActorCommand * (*) (void) ) actorRequestGet)();
    scale = 0.0f;
    if (*(s32 *) &probeState->binding_A4->unk_00[0x14] & 0x800) {
        func_00279FB8(probeState->actorRef->slotId, probeState->binding_A4);
    }
    ((ActorMotionVector *) &probeState->unk_30)->vector.y = scale;
    if (*(long long *) &probeState->binding_A4->unk_00[0x10] & 0xA0000000000LL) {
        probeState->unk_30 = scale;
        probeState->unk_38 = scale;
        probeState->unk_3C = scale;
        motionVector = (ActorMotionVector *) &probeState->unk_30;
        mapProbeFlagOff((Vector4 *) motionVector, (Vector4 *) motionVector,
                        (struct MapProbeTransform *) probeState->actorSlot->probe);
        motionVector->vector.x += ((ActorMotionRangeRequest *) probeState->activeMotionLink)->offset[0];
        probeState->unk_38 += ((ActorMotionRangeRequest *) probeState->activeMotionLink)->offset[2];
        slideSweepSlotPush((f32 *) motionVector, (ActorProbeMotionRuntime *) probeState, (f32 *) motionVector);
        streamSweepPosition((ActorProbeMotionRuntime *) probeState);
        *(DoublewordAlignedVector4 *) probeState->unk_10 = probeState->actorSlot->position;
        probeScale = UnduCheck(&probeState->actorSlot->position, (const Vector4 *) probeState,
                               (MapCollisionObject *) probeState->actorSlot->probe);
        vu0SubVectorXYZ12Inline(probeState, probeState->unk_10, &probeState->actorSlot->position);
        if (probeScale != -1000.0f) {
            probeState->effectCommand->unk_30 = probeScale;
        }
        probeState->unk_04 = 0;
    } else {
        if (((ActorMotionRangeRequest *) probeState->activeMotionLink)->issuedBits == 0) {
            scale = slotRecordGetLength(probeState->actorRef->slotId);
            if (scale < ((ActorMotionRangeRequest *) probeState->activeMotionLink)->unk_34) {
                ((ActorMotionRangeRequest *) probeState->activeMotionLink)->issuedBits = 1;
                scale = 0.0f;
            } else if (scale < ((ActorMotionRangeRequest *) probeState->activeMotionLink)->unk_38) {
                gain = ((ActorMotionRangeRequest *) probeState->activeMotionLink)->unk_34 * 0.9f;
                probeState->unk_54 = gain;
                span = ((ActorMotionRangeRequest *) probeState->activeMotionLink)->unk_38 - gain;
                if (span == 0.0f) {
                    scale = 0.0f;
                } else {
                    scale = ((ActorMotionRangeRequest *) probeState->activeMotionLink)->unk_30 *
                            ((scale - gain) / span);
                }
            } else {
                scale = ((ActorMotionRangeRequest *) probeState->activeMotionLink)->unk_30;
            }
        } else if (((ActorMotionRangeRequest *) probeState->activeMotionLink)->issuedBits == 1) {
            scale = slotRecordGetLength(probeState->actorRef->slotId);
            if (((ActorMotionRangeRequest *) probeState->activeMotionLink)->unk_38 < scale) {
                ((ActorMotionRangeRequest *) probeState->activeMotionLink)->issuedBits = 0;
            }
            scale = 0.0f;
        }
        ((void (*)(Vector4 *destination, const Vector4 *source, f32 scale)) xglVectorScaleXYZ)(
            (Vector4 *) &probeState->unk_30, (Vector4 *) probeState->binding_A4, scale);
        probeState->unk_3C = scale;
        motionVector = (ActorMotionVector *) &probeState->unk_30;
        mapProbeFlagOff((Vector4 *) motionVector, (Vector4 *) motionVector,
                        (struct MapProbeTransform *) probeState->actorSlot->probe);
        motionVector->vector.x += ((ActorMotionRangeRequest *) probeState->activeMotionLink)->offset[0];
        probeState->unk_38 += ((ActorMotionRangeRequest *) probeState->activeMotionLink)->offset[2];
        slideSweepSlotPush((f32 *) motionVector, (ActorProbeMotionRuntime *) probeState, (f32 *) motionVector);
        streamSweepPosition((ActorProbeMotionRuntime *) probeState);
        *(DoublewordAlignedVector4 *) probeState->unk_10 = probeState->actorSlot->position;
        probeScale = UnduCheck(&probeState->actorSlot->position, (const Vector4 *) probeState,
                               (MapCollisionObject *) probeState->actorSlot->probe);
        vu0SubVectorXYZ12Inline(probeState, probeState->unk_10, &probeState->actorSlot->position);
        if (probeScale != -1000.0f) {
            probeState->effectCommand->unk_30 = probeScale;
        }
        probeState->unk_04 = 0;
    }
    length = MMathCalcLength((f32 *) probeState);
    linkCommand = (ActorCommand *) probeState->activeMotionLink;
    zeroValue = 0.0f;
    linkCommand->vec10.vector.x = linkCommand->vec10.vector.y = linkCommand->vec10.vector.z = zeroValue;
    linkCommand->speed = length;
    valueStepDownUp(&((ActorCommand *) probeState->activeMotionLink)->vec10.vector.w, &probeState->binding_AC->unk_5C);
}

s32 isOutsideRadiusXZ(f32 *target, f32 *origin, f32 radius);

/* Normalizes the vector toward the request position, scales and sweeps the motion vector, checks probe and target radius bounds, and updates link speed and step probeMotion. */
void func_0027C928(void) {
    ActorProbeMotionRuntime *probeMotion;
    ActorCommand *request;
    ActorSlot *slot;
    ActorSlot *probeSlot;
    ActorCommand *link;
    /* kept apart: the union store (alias set 0) keeps sched1 before the actorSlot load. */
    typedef union {
        s32 bits;
        ActorLinkView *link;
    } ActorLinkWordUnion;
    f32 probeScale;
    f32 length;
    f32 zeroValue;
    Vector4 *previousPosition;

    probeMotion = ((ActorProbeMotionRuntime * (*) (void) ) actorStateGet)();
    request = actorRequestGet();
    probeMotion->unk_50 = request->unk_30;
    ((ActorLinkWordUnion *) &probeMotion->activeMotionLink)->link = request;
    probeMotion->unk_54 = probeMotion->actorSlot->radius * 0.5f;
    __asm__ __volatile__("lqc2 vf1, 0(%0)\n"
                         "lqc2 vf2, 0(%1)\n"
                         "vsub.xyzw vf11, vf1, vf2\n"
                         "vmul.xyz vf12, vf11, vf11\n"
                         "vaddz.x vf12, vf12, vf12z\n"
                         "vrsqrt Q, vf0w, vf12x\n"
                         "vwaitq\n"
                         "vmulq.xyzw vf13, vf11, Q\n"
                         "vaddw.x vf14, vf0, vf0w\n"
                         "vaddx.w vf13, vf14, vf12x\n"
                         "sqc2 vf13, 0(%2)\n"
                         :
                         : "r"(&request->unk_20), "r"(&probeMotion->actorSlot->position), "r"(&probeMotion->unk_20)
                         : "memory");
    probeMotion->vec30.vector.y = 0.0f;
    ((void (*)(Vector4 *destination, const Vector4 *source, f32 scale)) xglVectorScaleXYZ)(
        (Vector4 *) &probeMotion->vec30.vector, (const Vector4 *) &probeMotion->unk_20, probeMotion->unk_50);
    probeMotion->vec30.vector.w = probeMotion->unk_50;
    mapProbeFlagOff(&probeMotion->vec30.vector, &probeMotion->vec30.vector,
                    (struct MapProbeTransform *) probeMotion->actorSlot->probe);
    probeMotion->vec30.vector.x += probeMotion->activeMotionLink->vec10.vector.x;
    probeMotion->vec30.vector.z += probeMotion->activeMotionLink->vec10.vector.z;
    slideSweepSlotPush(&probeMotion->vec30.vector.x, probeMotion, &probeMotion->vec30.vector.x);
    streamSweepPosition(probeMotion);
    slot = probeMotion->actorSlot;
    probeMotion->unk_10 = slot->position;
    probeScale = UnduCheck(&slot->position, (const Vector4 *) probeMotion, (MapCollisionObject *) slot->probe);
    previousPosition = &probeMotion->unk_10;
    probeSlot = probeMotion->actorSlot;
    Vu0SubVectorXYZ12(probeMotion, previousPosition, &probeSlot->position);
    if (probeScale != -1000.0f) {
        probeMotion->effectCommand->unk_30 = probeScale;
    }
    if (!(probeMotion->unk_54 * probeMotion->unk_54 < probeMotion->unk_2C) || probeSlot->probeCount != 0) {
        probeMotion->activeMotionLink->issuedBits = 1;
    } else if (probeMotion->binding_AC->unk_5C == 1000) {
        if (!isOutsideRadiusXZ(&probeMotion->targetSlot->position.x, &probeMotion->activeMotionLink->unk_20,
                               probeMotion->targetSlot->radius)) {
            probeMotion->activeMotionLink->issuedBits = 1;
        }
    } else if (probeMotion->binding_AC->unk_5C != 0) {
        if (!isOutsideRadiusXZ(&slotBindingFetch(probeMotion->binding_AC->unk_5C - 1)->actorSlot->position.x,
                               &probeMotion->activeMotionLink->unk_20, probeMotion->targetSlot->radius)) {
            probeMotion->activeMotionLink->issuedBits = 1;
        }
    }
    probeMotion->unk_04 = 0;
    length = MMathCalcLength((f32 *) probeMotion);
    link = probeMotion->activeMotionLink;
    zeroValue = 0.0f;
    link->vec10.vector.x = link->vec10.vector.y = link->vec10.vector.z = zeroValue;
    link->speed = length;
    valueStepDownUp(&probeMotion->activeMotionLink->vec10.vector.w, &probeMotion->binding_AC->unk_5C);
}

typedef ActorCommand ActorLinkAlt;

/* kept apart: the head (+0x00..+0x2F) is a named vector layout that differs from ActorRuntime. */
typedef struct ActorTargetSteerRuntime {
    f32 unk_00;
    s32 unk_04;
    f32 unk_08;
    u8 unk_0C[4];
    DoublewordAlignedVector4 unk_10;
    DoublewordVector4 direction;
    DoublewordVector4 vec30;
    u8 unk_40[0x10];
    f32 unk_50;
    u8 unk_54[4];
    f32 stepRate;
    u8 unk_5C[0x20];
    ActorCommand *effectCommand;
    u8 unk_80[8];
    void *unk_88;
    u8 unk_8C[4];
    ActorLinkAlt *activeMotionLink;
    u8 unk_94[8];
    s32 unk_9C;
    ActorSlot *actorSlot;
    u8 unk_A4[4];
    ActorRef *actorRef;
    ActorBinding *binding_AC;
} ActorTargetSteerRuntime;

/* Steers the actor toward its target: the VU0 block normalizes (position - target) into the direction, the probe scale is stored, and the link is marked done when the actor is close to the target. */
void func_0027CB60(void) {
    ActorTargetSteerRuntime *state;
    ActorCommand *request;
    f32 length;
    DoublewordVector4 *linkVector;
    f32 probeScale;

    state = ((ActorTargetSteerRuntime * (*) (void) ) actorStateGet)();
    state->activeMotionLink = ((ActorCommand * (*) (void) ) actorRequestGet)();
    state->unk_50 = state->activeMotionLink->unk_30;
    request = state->activeMotionLink;
    linkVector = (DoublewordVector4 *) &request->unk_20;
    __asm__ __volatile__("lqc2 vf1, 0(%0)\n\t"
                         "lqc2 vf2, 0(%1)\n\t"
                         "vsub.xyzw vf11, vf1, vf2\n\t"
                         "vmul.xyz vf12, vf11, vf11\n\t"
                         "vaddz.x vf12, vf12, vf12z\n\t"
                         "vrsqrt Q, vf0w, vf12x\n\t"
                         "vwaitq\n\t"
                         "vmulq.xyzw vf13, vf11, Q\n\t"
                         "vaddw.x vf14, vf0, vf0w\n\t"
                         "vaddx.w vf13, vf14, vf12x\n\t"
                         "sqc2 vf13, 0(%2)"
                         :
                         : "r"(linkVector), "r"(&state->actorSlot->position), "r"(&state->direction),
                           "m"(*linkVector)
                         : "memory");
    state->vec30.vector.y = 0;
    xglVectorScaleXYZ(&state->vec30.vector.x, state->unk_50);
    state->vec30.vector.w = state->unk_50;
    mapProbeFlagOff(&state->vec30.vector, &state->vec30.vector, (struct MapProbeTransform *) state->actorSlot->probe);
    probeScale = UnduCheck(
        &state->actorSlot->position, &state->vec30.vector, (MapCollisionObject *) state->actorSlot->probe);
    if (probeScale != -1000.0f) {
        state->effectCommand->unk_30 = probeScale;
    }
    if (!(state->unk_50 * state->unk_50 < state->direction.vector.w) || state->actorSlot->probeCount != 0) {
        state->activeMotionLink->issuedBits = 1;
    }
    state->vec30.vector.y = 0;
    length = MMathCalcLength(&state->vec30.vector.x);
    request = state->activeMotionLink;
    request->vec10.vector.x = request->vec10.vector.y = request->vec10.vector.z = 0.0f;
    request->speed = length;
    valueStepDownUp(&state->activeMotionLink->vec10.vector.w, &state->binding_AC->unk_5C);
}

typedef struct ActorRefFlagsView {
    ActorRefFlags flags;
    u8 unk_04[8];
    s16 slotId;
} ActorRefFlagsView;

typedef struct ActorMoveRequest {
    u8 unk_00[0x10];
    f32 unk_10;
    f32 unk_14;
    f32 unk_18;
    f32 unk_1C;
    f32 unk_20;
    f32 unk_24;
    f32 unk_28;
    f32 unk_2C;
    f32 unk_30;
    f32 unk_34;
    s32 unk_38;
    f32 unk_3C;
} ActorMoveRequest;

/* kept apart: the head (+0x00..+0x2F) is the pos, toTarget and direction vectors, not the ActorRuntime padding. */
typedef struct ActorMoveRequestRuntime {
    DoublewordAlignedVector4 pos;
    Vector4 toTarget;
    Vector4 direction;
    f32 unk_30;
    f32 unk_34;
    f32 unk_38;
    f32 unk_3C;
    u8 unk_40[0x10];
    f32 angle;
    f32 unk_54;
    f32 stepRate;
    u8 unk_5C[0x20];
    ActorCommand *effectCommand;
    u8 unk_80[8];
    void *unk_88;
    u8 unk_8C[4];
    ActorLink *activeMotionLink;
    struct ActorMoveRequest *request;
    u8 unk_98[4];
    s32 unk_9C;
    ActorSlot *actorSlot;
    u8 unk_A4[4];
    ActorRefFlagsView *actorRef;
    ActorBinding *binding_AC;
    s32 slotNumber;
} ActorMoveRequestRuntime;

typedef union ActorFloatWord {
    f32 value;
    s32 bits;
} ActorFloatWord;

f32 atan2f(f32, f32);

/* Moves the actor along its move request: turns the direction to the target by the request angle, places it on the arc around the slot, steps the position by the request increments and stores the probe scale. */
/* kept: angle carries the heading and then the probe scale in one variable; splitting it changes the register allocation. */
void func_0027CCB0(void) {
    ActorMoveRequestRuntime *actorRuntime;
    ActorMoveRequest *request;
    f32 angle;
    f32 cosValue;
    f32 sinValue;
    f32 length;
    f32 zero;
    ActorMoveRequest *moveRequest;

    actorRuntime = ((ActorMoveRequestRuntime * (*) (void) ) actorStateGet)();
    request = (ActorMoveRequest *) ((ActorCommand * (*) (void) ) actorRequestGet)();
    actorRuntime->angle = request->unk_30;
    actorRuntime->unk_54 = 0.0f;
    actorRuntime->pos.x = request->unk_20;
    actorRuntime->pos.z = request->unk_24;
    actorRuntime->request = request;
    Vu0SubVectorXYZ12(&actorRuntime->toTarget, &actorRuntime->actorSlot->position, &actorRuntime->pos);
    xglMatrixStackUnit();
    xglMatrixStackRotY(-actorRuntime->request->unk_34);
    xglMatrixStackMulVector(&actorRuntime->toTarget, &actorRuntime->toTarget);
    actorRuntime->toTarget.x = actorRuntime->toTarget.x * actorRuntime->request->unk_2C;
    angle = atan2f(actorRuntime->toTarget.z, actorRuntime->toTarget.x);
    actorRuntime->angle = angle;
    if (actorRuntime->request->unk_38 == 0) {
        actorRuntime->angle = actorRuntime->angle + 0.1f;
    } else {
        actorRuntime->angle = actorRuntime->angle - 0.1f;
    }
    cosValue = xglCos(actorRuntime->angle);
    actorRuntime->pos.x = actorRuntime->request->unk_28 * cosValue;
    sinValue = xglSin(actorRuntime->angle);
    actorRuntime->pos.z = actorRuntime->request->unk_2C * actorRuntime->request->unk_28 * sinValue;
    actorRuntime->pos.y = 0;
    xglMatrixStackUnit();
    xglMatrixStackRotY(actorRuntime->request->unk_34);
    xglMatrixStackMulVector(&actorRuntime->pos, &actorRuntime->pos);
    actorRuntime->pos.x = actorRuntime->pos.x + actorRuntime->request->unk_20;
    actorRuntime->pos.z = actorRuntime->pos.z + actorRuntime->request->unk_24;
    __asm__ __volatile__("lqc2 vf1, 0(%0)\n"
                         "lqc2 vf2, 0(%1)\n"
                         "vsub.xyzw vf11, vf1, vf2\n"
                         "vmul.xyz vf12, vf11, vf11\n"
                         "vaddz.x vf12, vf12, vf12z\n"
                         "vrsqrt Q, vf0w, vf12x\n"
                         "vwaitq\n"
                         "vmulq.xyzw vf13, vf11, Q\n"
                         "vaddw.x vf14, vf0, vf0w\n"
                         "vaddx.w vf13, vf14, vf12x\n"
                         "sqc2 vf13, 0(%2)\n"
                         :
                         : "r"(&actorRuntime->pos), "r"(&actorRuntime->actorSlot->position),
                           "r"(&actorRuntime->direction)
                         : "memory");
    actorRuntime->unk_34 = 0.0f;
    ((void (*)(Vector4 *destination, const Vector4 *source, f32 scale)) xglVectorScaleXYZ)(
        (Vector4 *) &actorRuntime->unk_30, &actorRuntime->direction, actorRuntime->request->unk_30);
    actorRuntime->unk_3C = actorRuntime->request->unk_30;
    mapProbeFlagOff((Vector4 *) &actorRuntime->unk_30, (Vector4 *) &actorRuntime->unk_30, (struct MapProbeTransform *) actorRuntime->actorSlot->probe);
    ((ActorFloatWord *) &actorRuntime->unk_30)->value = actorRuntime->unk_30 + actorRuntime->request->unk_10;
    actorRuntime->unk_38 = actorRuntime->unk_38 + actorRuntime->request->unk_18;
    slideSweepSlotPush(&actorRuntime->unk_30, (ActorProbeMotionRuntime *) actorRuntime, &actorRuntime->unk_30);
    streamSweepPosition((ActorProbeMotionRuntime *) actorRuntime);
    angle = UnduCheck(
        &actorRuntime->actorSlot->position, (Vector4 *) &actorRuntime->unk_30, (MapCollisionObject *) actorRuntime->actorSlot->probe);
    if (angle != -1000.0f) {
        actorRuntime->effectCommand->unk_30 = angle;
    }
    actorRuntime->unk_34 = 0.0f;
    length = MMathCalcLength(&actorRuntime->unk_30);
    moveRequest = actorRuntime->request;
    zero = 0.0f;
    ((ActorFloatWord *) &moveRequest->unk_18)->value = zero;
    ((ActorFloatWord *) &moveRequest->unk_14)->value = zero;
    ((ActorFloatWord *) &moveRequest->unk_10)->value = zero;
    moveRequest->unk_3C = length;
    valueStepDownUp(&actorRuntime->request->unk_1C, &actorRuntime->binding_AC->unk_5C);
}

/* kept apart: the position is a union of Vector4 and two words here (func_002861C8 reads the vector), a plain Vector4 in ActorSlot */
typedef struct ActorSlotPositionUnion {
    u8 unk_00[0x14];
    f32 height;
    u8 unk_18[8];
    union {
        Vector4 vector;
        u64 words[2];
    } position;
    u8 unk_30[0x24];
    f32 motionValue;
    u8 unk_58[0x648];
    u8 unk_6A0[0x10];
} ActorSlotPositionUnion;

typedef struct XzPoint {
    f32 x;
    f32 unk_04;
    f32 z;
} XzPoint;

typedef struct ProximityRequest {
    u8 unk_00[0xE];
    u16 issuedBits;
    f32 facingAngle;
    f32 radius;
    f32 limit;
} ProximityRequest;

typedef struct DispModel {
    u32 flags;
} DispModel;

/* The display-model word at +8 that the level functions set (0x10000). */
typedef struct DispModelRecord {
    u8 unk_00[8];
    u32 flags08;
} DispModelRecord;

typedef struct ActorTargetRuntime {
    XzPoint direction;
    u8 unk_0C[4];
    XzPoint facing;
    u8 unk_1C[0x14];
    f32 unk_30;
    u8 unk_34[4];
    f32 unk_38;
    u8 unk_3C[4];
    f32 distance;
    f32 deltaX;
    u8 unk_48[4];
    f32 deltaZ;
    u8 unk_50[8];
    f32 stepRate;
    u8 unk_5C[0x20];
    ActorCommand *effectCommand;
    u8 unk_80[8];
    void *unk_88;
    u8 unk_8C[4];
    ActorLink *activeMotionLink;
    u8 unk_94[8];
    s32 unk_9C;
    ActorSlotPositionUnion *actorSlot;
    u8 unk_A4[4];
    ActorRef *actorRef;
    ActorBinding *binding_AC;
} ActorTargetRuntime;

static inline ActorSlotPositionUnion *targetSlot(ActorTargetRuntime *runtime) {
    return (ActorSlotPositionUnion *) runtime->unk_9C;
}

static inline ProximityRequest *proximityRequest(ActorTargetRuntime *runtime) {
    return runtime->unk_88;
}

/* Proximity check of the actor against its target slot: inside the request radius and facing angle (and the model flags allow it) the request issuedBits is set to 1, and cleared when the actor model disagrees with the key model. */
void func_0027CF30(void) {
    extern s32 xzDotWithinLimit(XzPoint *, XzPoint *, f32);
    extern s32 func_002861C8(Vector4 *, Vector4 *, u8 *, u8 *);
    extern DispModel *RgDispModelFindByKey(s32);
    extern DispModel *RgDispModelFindByActor(ActorSlotPositionUnion *);
    extern f32 xglSin(f32);
    extern f32 xglCos(f32);
    ActorTargetRuntime *actorRuntime;
    DispModel *keyModel;
    DispModel *actorModel;
    f32 distance;

    actorRuntime = ((ActorTargetRuntime * (*) (void) ) actorStateGet)();
    keyModel = RgDispModelFindByKey(0);
    if (pendingCountGet() != 0) {
        return;
    }
    actorRuntime->unk_88 = ((ActorCommand * (*) (void) ) actorRequestGet)();
    proximityRequest(actorRuntime)->issuedBits = 0;
    if (actorRuntime->actorSlot->position.vector.y >
        targetSlot(actorRuntime)->position.vector.y + targetSlot(actorRuntime)->height) {
        return;
    }
    if (actorRuntime->actorSlot->position.vector.y + actorRuntime->actorSlot->height <
        targetSlot(actorRuntime)->position.vector.y) {
        return;
    }
    actorRuntime->deltaX =
        targetSlot(actorRuntime)->position.vector.x - actorRuntime->actorSlot->position.vector.x;
    actorRuntime->deltaZ =
        targetSlot(actorRuntime)->position.vector.z - actorRuntime->actorSlot->position.vector.z;
    actorRuntime->distance =
        actorRuntime->deltaX * actorRuntime->deltaX + actorRuntime->deltaZ * actorRuntime->deltaZ;
    if (actorRuntime->distance <=
        proximityRequest(actorRuntime)->radius * proximityRequest(actorRuntime)->radius) {
        distance = __builtin_sqrtf(actorRuntime->distance);
        actorRuntime->distance = 1.0f / distance;
        actorRuntime->direction.x = actorRuntime->deltaX * actorRuntime->distance;
        actorRuntime->direction.z = actorRuntime->deltaZ * actorRuntime->distance;
        actorRuntime->facing.x = xglSin(actorRuntime->actorSlot->motionValue);
        actorRuntime->facing.z = xglCos(actorRuntime->actorSlot->motionValue);
        if (xzDotWithinLimit(&actorRuntime->facing, &actorRuntime->direction,
                             xglCos(proximityRequest(actorRuntime)->facingAngle) + 1.0f)) {
            if (func_002861C8(&targetSlot(actorRuntime)->position.vector,
                              &actorRuntime->actorSlot->position.vector, targetSlot(actorRuntime)->unk_6A0,
                              actorRuntime->actorSlot->unk_6A0)) {
                proximityRequest(actorRuntime)->issuedBits = 1;
            }
        }
    }
    if (actorRuntime->actorRef->flags & 0x2000000) {
        if (actorRuntime->distance <= proximityRequest(actorRuntime)->limit) {
            if (keyModel->flags & 0x8000) {
                proximityRequest(actorRuntime)->issuedBits = 1;
            }
        }
    }
    if (proximityRequest(actorRuntime)->issuedBits == 0) {
        return;
    }
    actorModel = RgDispModelFindByActor(actorRuntime->actorSlot);
    if (actorModel != 0) {
        if (keyModel->flags & 0x100) {
            if (!(actorModel->flags & 0x100)) {
                proximityRequest(actorRuntime)->issuedBits = 0;
            }
        } else if (actorModel->flags & 0x100) {
            proximityRequest(actorRuntime)->issuedBits = 0;
        }
    }
}

void XenoActorSetFocusTarget(void *, void *);

/* Points the actor focus at the request command unless the actorRef flag 0x02000000 is set. */
void func_0027D188(void) {
    ActorRuntime *actorRuntime;
    ActorCommand *actorCommand;

    actorRuntime = actorStateGet();
    actorCommand = actorRequestGet();
    actorRuntime->unk_88 = actorCommand;
    if (!(*(s32 *) actorRuntime->actorRef & 0x02000000)) {
        XenoActorSetFocusTarget(actorRuntime->actorSlot, (u8 *) &actorCommand->vec10);
    }
}

typedef struct ActorFocusSource {
    u8 unk_00[0x14];
    f32 unk_14;
    u8 unk_18[0x8];
    DoublewordAlignedVector4 unk_20;
} ActorFocusSource;

typedef struct ActorEaseRuntime {
    DoublewordAlignedVector4 focusVector;
    u8 unk_10[0x20];
    f32 unk_30;
    u8 unk_34[4];
    f32 unk_38;
    u8 unk_3C[0x1C];
    f32 stepRate;
    u8 unk_5C[8];
    s32 unk_64;
    u8 unk_68[0x14];
    ActorCommand *effectCommand;
    u8 unk_80[8];
    void *unk_88;
    u8 unk_8C[4];
    ActorLink *activeMotionLink;
    u8 unk_94[8];
    s32 unk_9C;
    ActorSlot *actorSlot;
    u8 unk_A4[4];
    ActorRef *actorRef;
    ActorBinding *binding_AC;
} ActorEaseRuntime;

/* Sets the focus vector from the slot named by the request mode (1000 = the runtime own slot) and then points the focus target at the actor. */
void func_0027D1E8(void) {
    ActorEaseRuntime *runtime;
    ActorCommand *command;
    s32 mode;

    runtime = ((ActorEaseRuntime * (*) (void) ) actorStateGet)();
    command = actorRequestGet();
    *(s32 *) &runtime->unk_88 = (s32) command;
    mode = *(s32 *) &command->vec10;
    runtime->unk_64 = mode;
    if (mode == 1000) {
        ActorFocusSource *source = (ActorFocusSource *) runtime->unk_9C;
        runtime->focusVector = source->unk_20;
        runtime->focusVector.y = runtime->focusVector.y + source->unk_14;
    } else {
        ActorFocusSource *first;
        ActorFocusSource *second;
        first = (ActorFocusSource *) slotBindingFetch(mode)->actorSlot;
        runtime->focusVector = first->unk_20;
        second = (ActorFocusSource *) slotBindingFetch(runtime->unk_64)->actorSlot;
        runtime->focusVector.y = runtime->focusVector.y + second->unk_14;
    }
    if (runtime->actorRef->flags & 0x2000000) {
        return;
    }
    XenoActorSetFocusTarget(runtime->actorSlot, runtime);
}

f32 angleTurnTowardHeading(f32, f32, f32, f32);

/* Eases the actor motion value toward a rate taken from the magnitude of the request float (computed in double math by dptofp), through angleTurnTowardHeading. */
void func_0027D2B0(void) {
    extern double fptodp(f32);
    extern double dpsub(double, double);
    extern s32 dpcmp(double, double);
    extern f32 dptofp(double);
    extern f32 angleTurnTowardHeading(f32, f32, f32, f32);
    ActorEaseRuntime *runtime;
    ActorCommand *command;
    double value;
    f32 smoothedValue;

    runtime = ((ActorEaseRuntime * (*) (void) ) actorStateGet)();
    command = actorRequestGet();
    ((union { s32 i; } *) &runtime->unk_88)->i = (s32) command;
    value = fptodp(*(f32 *) &command->vec10);
    if (dpcmp(value, 0.0) < 0) {
        double negated = dpsub(0.0, value);
        value = negated;
    }
    runtime->stepRate = dptofp(value);
    smoothedValue =
        angleTurnTowardHeading(runtime->unk_30, runtime->unk_38, runtime->actorSlot->motionValue, runtime->stepRate);
    runtime->actorSlot->motionValue = smoothedValue;
}

typedef struct ActorRequest {
    u8 unk_00[0x10];
    union {
        f32 value;
        s32 bits;
    } stepRate;
    union {
        s32 value;
        f32 f;
    } targetId;
} ActorRequest;

// destination.xyz = minuend.xyz - subtrahend.xyz (VU0 vsub.xyz), the asm is inline.
static inline void actorVectorSub(Vector4 *destination, void *minuend, void *subtrahend) {
    __asm__("lqc2 vf1, 0(%4)\n"
            "lqc2 vf2, 0(%5)\n"
            "vsub.xyz vf1, vf1, vf2\n"
            "sqc2 vf1, 0(%6)\n"
            : "=m"(destination->x), "=m"(destination->y), "=m"(destination->z), "=m"(destination->w)
            : "r"(minuend), "r"(subtrahend), "r"(destination));
}

// Actor steering: offset = target position - actor position, the target being the slot in unk_9C when targetId is
// 1000, else the slot bound to targetId; then turns the actor motionValue toward offset at stepRate.
void actorSteerTowardTarget(void) {
    ActorRuntime *actorRuntime;
    ActorRequest *actorRequest;
    SlotBinding *binding;
    ActorSlot *targetSlot;
    ActorSlot *actorSlot;
    s32 targetId;

    actorRuntime = actorStateGet();
    actorRequest = (ActorRequest *) actorRequestGet();
    actorRuntime->unk_88 = actorRequest;
    actorRuntime->stepRate = actorRequest->stepRate.value;
    targetId = actorRequest->targetId.value;
    actorRuntime->targetId = targetId;
    if (targetId == 1000) {
        /* kept: the do/while(0) spelling decides the emitted order of the unk_9C load. */
        do {
            targetSlot = (ActorSlot *) actorRuntime->unk_9C;
        } while (0);
        actorSlot = actorRuntime->actorSlot;
        actorVectorSub(&actorRuntime->offset, &targetSlot->position, &actorSlot->position);
    } else {
        binding = slotBindingFetch(targetId);
        actorSlot = actorRuntime->actorSlot;
        actorVectorSub(&actorRuntime->offset, &binding->actorSlot->position, &actorSlot->position);
    }
    actorRuntime->actorSlot->motionValue = angleTurnTowardHeading(
        actorRuntime->offset.x, actorRuntime->offset.z, actorSlot->motionValue, actorRuntime->stepRate);
}

f32 actorStepRate(void) {
    ActorRuntime *actorRuntime;
    ActorLink *actorLink;
    f32 linkSpeed;
    f32 maxSpeed;
    f32 minSpeed;
    f32 outputRate;
    f32 scaled;
    f32 clamped;
    f32 stepped;

    actorRuntime = actorStateGet();
    outputRate = 0.0001f;
    minSpeed = 0.15f;
    actorLink = actorRuntime->binding_AC->motionLink;
    maxSpeed = 0.35f;
    linkSpeed = actorLink->speed;
    actorRuntime->activeMotionLink = actorLink;
    actorRuntime->stepRate = linkSpeed;
    if (!(linkSpeed < outputRate)) {
        scaled = linkSpeed * 3.0f;
        actorRuntime->stepRate = scaled;
        if (maxSpeed <= scaled) {
            actorRuntime->stepRate = maxSpeed;
        }
        clamped = actorRuntime->stepRate;
        if (clamped <= minSpeed) {
            actorRuntime->stepRate = minSpeed;
            clamped = minSpeed;
        }
        stepped = angleTurnTowardHeading(actorRuntime->unk_30, actorRuntime->unk_38, actorRuntime->actorSlot->motionValue, clamped);
        outputRate = stepped;
        actorRuntime->actorSlot->motionValue = outputRate;
    }
    return outputRate;
}

void actorSteerTowardTarget(void);

/* Eases the actor motion value with the link speed: below 0.0001 it first calls actorSteerTowardTarget, then steps the value by three times the rate. */
void func_0027D4B8(void) {
    ActorRuntime *actorRuntime;
    ActorLink *motionLink;
    f32 linkSpeed;

    actorRuntime = actorStateGet();
    motionLink = actorRuntime->binding_AC->motionLink;
    linkSpeed = motionLink->speed;
    actorRuntime->activeMotionLink = motionLink;
    actorRuntime->stepRate = linkSpeed;
    if (linkSpeed < 0.0001f) {
        actorSteerTowardTarget();
    }
    actorRuntime->stepRate = actorRuntime->stepRate * 3.0f;
    actorRuntime->actorSlot->motionValue =
        angleTurnTowardHeading(actorRuntime->unk_30, actorRuntime->unk_38, actorRuntime->actorSlot->motionValue,
                      actorRuntime->stepRate);
}

f32 angleStepTowardTarget(void *, f32, f32, f32);

void actorStepParams(void)
{
  ActorRuntime *actorRuntime;
  ActorParams *actorParams;
  ActorSlot *actorSlot;
  do {
    actorRuntime = actorStateGet();
    actorSlot = actorRuntime->actorSlot;
    actorParams = actorRuntime->binding_AC->motionParams;
    actorRuntime->unk_88 = actorParams;
  } while (0);
  actorRuntime->actorSlot->motionValue = angleStepTowardTarget(actorSlot, actorParams->unk_10, actorSlot->motionValue, actorParams->unk_14);
}

typedef struct ActorLevelRuntime {
    DoublewordAlignedVector4 focusVector;
    u8 unk_10[0x20];
    f32 unk_30;
    u8 unk_34[4];
    f32 unk_38;
    u8 unk_3C[0x14];
    f32 unk_50;
    f32 unk_54;
    f32 stepRate;
    f32 linkValue;
    u8 unk_60[4];
    s32 unk_64;
    u8 unk_68[0x14];
    ActorCommand *effectCommand;
    u8 unk_80[8];
    void *unk_88;
    u8 unk_8C[4];
    ActorLink *activeMotionLink;
    u8 unk_94[4];
    SlotRuntime *slot;
    s32 unk_9C;
    ActorSlot *actorSlot;
    u8 unk_A4[4];
    ActorRef *actorRef;
    ActorBinding *binding_AC;
} ActorLevelRuntime;

/* Per frame: samples the link value into unk_5C, sets the model flag 0x10000 unless the value is at or below 0.002, and picks one of three table entries (byte 24, 25 or 26 of the slot record) to set the level through slotPlaybackRangeEnd, capped at 10. */
void func_0027D590(void) {
    extern DispModelRecord *RgDispModelFindByActor(ActorSlot *);
    extern s32 slotPlaybackRangeEnd(ActorSlot *, s32);
    ActorLevelRuntime *runtime;
    DispModelRecord *actorModel;
    s32 entryIndex;
    s32 level;

    runtime = ((ActorLevelRuntime * (*) (void) ) actorStateGet)();
    actorModel = RgDispModelFindByActor(runtime->actorSlot);
    runtime->activeMotionLink = runtime->binding_AC->motionLink;
    runtime->linkValue = runtime->activeMotionLink->speed;
    if (runtime->actorRef->flags & 0x4000000) {
        runtime->unk_50 = 0.2f;
    } else {
        runtime->unk_50 = 0.06f;
    }
    if (runtime->linkValue <= 0.002f) {
        if (actorModel != 0) {
            actorModel->flags08 = actorModel->flags08 & ~0x10000;
        }
        entryIndex = ((u8 *) runtime->slot->savedValues)[0];
        runtime->unk_64 = entryIndex;
        level = slotPlaybackRangeEnd(runtime->actorSlot, entryIndex);
        runtime->unk_54 = (f32) level;
        if (10.0f < runtime->unk_54) {
            runtime->unk_54 = 10.0f;
        }
        XenoActorSetMotion((XenoActor *) runtime->actorSlot, runtime->unk_54, runtime->unk_64);
    } else if (runtime->linkValue <= runtime->unk_50) {
        if (actorModel != 0) {
            actorModel->flags08 = actorModel->flags08 | 0x10000;
        }
        entryIndex = ((u8 *) runtime->slot->savedValues)[1];
        runtime->unk_64 = entryIndex;
        level = slotPlaybackRangeEnd(runtime->actorSlot, entryIndex);
        runtime->unk_54 = (f32) level;
        if (10.0f < runtime->unk_54) {
            runtime->unk_54 = 10.0f;
        }
        XenoActorSetMotion((XenoActor *) runtime->actorSlot, runtime->unk_54, runtime->unk_64);
    } else {
        if (actorModel != 0) {
            actorModel->flags08 = actorModel->flags08 | 0x10000;
        }
        entryIndex = ((u8 *) runtime->slot->savedValues)[2];
        runtime->unk_64 = entryIndex;
        level = slotPlaybackRangeEnd(runtime->actorSlot, entryIndex);
        runtime->unk_54 = (f32) level;
        if (10.0f < runtime->unk_54) {
            runtime->unk_54 = 10.0f;
        }
        XenoActorSetMotion((XenoActor *) runtime->actorSlot, runtime->unk_54, runtime->unk_64);
    }
}

typedef struct ActorRecordRuntime {
    u8 unk_00[0x30];
    f32 unk_30;
    u8 unk_34[4];
    f32 unk_38;
    u8 unk_3C[0x1C];
    f32 stepRate;
    u8 unk_5C[8];
    s32 unk_64;
    u8 unk_68[0x14];
    ActorCommand *effectCommand;
    u8 unk_80[8];
    void *unk_88;
    u8 unk_8C[4];
    ActorLink *activeMotionLink;
    u8 unk_94[8];
    s32 unk_9C;
    ActorSlot *actorSlot;
    u8 unk_A4[4];
    ActorRef *actorRef;
    ActorBinding *binding_AC;
} ActorRecordRuntime;

/* Refreshes the actor level from the slot record entry (byte 24 at the record offset, capped at 10) and updates the record counters: below the limit it sets the u16 at +14, otherwise it raises the limit at +20. */
/* kept: afterSlot is reloaded after the level call, the register allocation depends on it. */
void func_0027D770(void) {
    extern s32 slotPlaybackRangeEnd(ActorSlot *, s32);
    ActorRecordRuntime *runtime;
    SlotRuntime *slot;
    SlotRuntime *afterSlot;
    u8 *entry;
    u16 offset;
    s32 levelValue;
    f32 level;
    u16 used;
    u16 limit;

    runtime = ((ActorRecordRuntime * (*) (void) ) actorStateGet)();
    slot = *(SlotRuntime **) &runtime->unk_94[4];
    offset = ((SlotRecord *) slot)->slotOffset;
    entry = (u8 *) ((u32) offset + (u32) slot);
    runtime->unk_64 = entry[24];
    levelValue = slotPlaybackRangeEnd(runtime->actorSlot, runtime->unk_64);
    level = (f32) levelValue;
    *(f32 *) &runtime->unk_3C[20] = level;
    if (level > 10.0f) {
        *(f32 *) &runtime->unk_3C[20] = 10.0f;
    }
    XenoActorSetMotion((XenoActor *) runtime->actorSlot, *(f32 *) &runtime->unk_3C[20], runtime->unk_64);
    afterSlot = *(SlotRuntime **) &runtime->unk_94[4];
    used = ((SlotRecord *) afterSlot)->used;
    limit = ((SlotRecord *) afterSlot)->limit;
    if (used < limit) {
        ((SlotRecord *) afterSlot)->pendingFlag = 1;
    } else {
        ((SlotRecord *) afterSlot)->limit = limit + 1;
    }
}

/* Per frame: like func_0027D590, with the level entry taken from the slot record at byte 24 (or 25 and 26), then the record counters are updated as in func_0027D770. */
/* kept: afterSlot is reloaded after the level calls, the register allocation depends on it. */
void func_0027D818(void) {
    extern DispModelRecord *RgDispModelFindByActor(ActorSlot *);
    extern s32 slotPlaybackRangeEnd(ActorSlot *, s32);
    ActorLevelRuntime *runtime;
    SlotRuntime *slot;
    SlotRuntime *afterSlot;
    u8 *entry;
    DispModelRecord *actorModel;
    s32 entryIndex;
    s32 level;
    u16 used;
    u16 limit;

    runtime = ((ActorLevelRuntime * (*) (void) ) actorStateGet)();
    actorModel = RgDispModelFindByActor(runtime->actorSlot);
    slot = runtime->slot;
    entry = (u8 *) ((u32) ((SlotRecord *) slot)->slotOffset + (u32) slot);
    runtime->unk_64 = entry[24];
    runtime->linkValue = runtime->activeMotionLink->speed;
    if (runtime->actorRef->flags & 0x4000000) {
        runtime->unk_50 = 0.2f;
    } else {
        runtime->unk_50 = 0.06f;
    }
    if (runtime->linkValue <= 0.002f) {
        if (actorModel != 0) {
            actorModel->flags08 = actorModel->flags08 & ~0x10000;
        }
        entry = (u8 *) ((u32) runtime->unk_64 + (u32) slot);
        entryIndex = entry[24];
        runtime->unk_64 = entryIndex;
        level = slotPlaybackRangeEnd(runtime->actorSlot, entryIndex);
        runtime->unk_54 = (f32) level;
        if (runtime->unk_54 > 10.0f) {
            runtime->unk_54 = 10.0f;
        }
        XenoActorSetMotion((XenoActor *) runtime->actorSlot, runtime->unk_54, runtime->unk_64);
    } else if (runtime->linkValue <= runtime->unk_50) {
        if (actorModel != 0) {
            actorModel->flags08 = actorModel->flags08 | 0x10000;
        }
        entryIndex = ((u8 *) slot->savedValues)[1];
        runtime->unk_64 = entryIndex;
        level = slotPlaybackRangeEnd(runtime->actorSlot, entryIndex);
        runtime->unk_54 = (f32) level;
        if (runtime->unk_54 > 10.0f) {
            runtime->unk_54 = 10.0f;
        }
        XenoActorSetMotion((XenoActor *) runtime->actorSlot, runtime->unk_54, runtime->unk_64);
    } else {
        if (actorModel != 0) {
            actorModel->flags08 = actorModel->flags08 | 0x10000;
        }
        entryIndex = ((u8 *) slot->savedValues)[2];
        runtime->unk_64 = entryIndex;
        level = slotPlaybackRangeEnd(runtime->actorSlot, entryIndex);
        runtime->unk_54 = (f32) level;
        if (runtime->unk_54 > 10.0f) {
            runtime->unk_54 = 10.0f;
        }
        XenoActorSetMotion((XenoActor *) runtime->actorSlot, runtime->unk_54, runtime->unk_64);
    }
    afterSlot = runtime->slot;
    limit = ((SlotRecord *) afterSlot)->limit;
    used = ((SlotRecord *) afterSlot)->used;
    if (used < limit) {
        ((SlotRecord *) afterSlot)->pendingFlag = 1;
    } else {
        ((SlotRecord *) afterSlot)->limit = limit + 1;
    }
}

typedef struct ProximitySlot {
    u8 unk_00[0x14];
    f32 height;
    u8 unk_18[8];
    DoublewordAlignedVector4 pos;
    u8 unk_30[0x24];
    f32 motionValue;
} ProximitySlot;

typedef struct ActorProximityRuntime {
    DoublewordAlignedVector4 pos;
    u8 unk_10[0x20];
    f32 unk_30;
    u8 unk_34[4];
    f32 unk_38;
    u8 unk_3C[0x1C];
    f32 stepRate;
    u8 unk_5C[0x20];
    ActorCommand *effectCommand;
    u8 unk_80[8];
    void *unk_88;
    u8 unk_8C[4];
    ActorLink *activeMotionLink;
    u8 unk_94[8];
    s32 unk_9C;
    ProximitySlot *actorSlot;
    u8 unk_A4[4];
    ActorRefFlagsView *actorRef;
    ActorBinding *binding_AC;
    s32 slotNumber;
} ActorProximityRuntime;

typedef struct SlotProximity {
    u8 unk_00[0x10];
    f32 thresholdSquared;
    s32 action;
    s16 counters[10];
    u8 slotNumbers[5];
    u8 count;
} SlotProximity;

extern f32 MMathCalcDistSquared(void *, void *);

/* For each slot of the proximity record (slot 0 is the actor own slot) closer than the threshold: action 1 moves the actor above that slot and sets its focus, action 2 arms the actor slot callback. The first hit returns. */
void slotProximityAction(void) {
    extern void slotArmWithCallback(s32 slotNumber);
    ActorProximityRuntime *actorRuntime;
    SlotProximity *proximity;
    ProximitySlot *sourceSlot;
    s32 count;
    s32 i;
    s32 slotNumber;

    actorRuntime = ((ActorProximityRuntime * (*) (void) ) actorStateGet)();
    proximity = (SlotProximity *) slotInstanceFetch(actorRuntime->slotNumber, 0, 6);
    if (proximity->action == 0) {
        return;
    }
    count = proximity->count;
    for (i = 0; i < count; i++) {
        slotNumber = proximity->slotNumbers[i];
        proximity->counters[i] = 0;
        if (slotNumber == 0) {
            sourceSlot = (ProximitySlot *) actorRuntime->unk_9C;
        } else {
            sourceSlot = (ProximitySlot *) slotBindingFetch(slotNumber)->actorSlot;
        }
        if (MMathCalcDistSquared(&sourceSlot->pos, &actorRuntime->actorSlot->pos) < proximity->thresholdSquared) {
            switch (proximity->action) {
            case 1:
                actorRuntime->pos = sourceSlot->pos;
                actorRuntime->pos.y += sourceSlot->height;
                if (!(actorRuntime->actorRef->flags.word & 0x2000000)) {
                    XenoActorSetFocusTarget(actorRuntime->actorSlot, actorRuntime);
                }
                break;
            case 2:
                slotArmWithCallback(actorRuntime->slotNumber);
                break;
            }
            return;
        }
    }
}

/* One 0x38-byte object: gActorCommand, D_005A8198, D_005A81A0, D_005A81A4, gActorRuntime, gActorId and D_005A81B4 are labels inside it. */
StreamWriter gStreamWriter[1];
u16 D_005B0256[725];
u32 D_005B0800[15893];
u8 D_005C0054[6];
static u8 D_005C005A[7];
static u8 D_005C0061[161];
static u16 D_005C0102[163];
static unsigned char D_005C0248[1464];
static unsigned char D_005C0800[2496];

/* .data: the section offset table read by accumulateTableBytes and slotSectionRecordsReset. */
unsigned char gSectionOffsetBytes[16] = {
    64, 80, 64, 64, 64, 64, 64, 112,
    64, 0, 0, 0, 0, 0, 0, 0
};
