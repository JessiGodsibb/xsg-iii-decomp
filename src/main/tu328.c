#include "common.h"

#include "shared.h"
#include "main/TiMotionSolver.h"
typedef int s32;

/* Parts entry referenced from the owner at 0x50C; kind is compared against 0x1E by xrgObjectIsPartsKind1E. */
typedef struct XrgPartsEntry {
    unsigned char unk_00[0x10];
    s32 partsKindId;
} XrgPartsEntry;

/* Owner whose parts entry pointer sits at 0x50C. */
typedef struct XrgPartsOwner {
    unsigned char unk_000[0x50C];
    XrgPartsEntry *partsDef;
} XrgPartsOwner;

/* kept: TiPartsAnim.c:188 takes three parameters; this call sets a0 and a1 only (a2 is not set here), so the two-argument prototype stays. */
void XrgPartsSetFlags(s32, s32);

void xrgObjectSetPartsFlags(s32 self, s32 partsFlagMask) {
    XrgPartsSetFlags(partsFlagMask, self + 0x560);
}

void XrgPartsClearFlags(s32, s32);

void xrgObjectClearPartsFlags(s32 self, s32 partsFlagMask) {
    XrgPartsClearFlags(partsFlagMask, self + 0x560);
}

void XrgPartsResetFlags(s32, s32);

void xrgObjectResetPartsFlags(s32 self, s32 partsFlagMask) {
    XrgPartsResetFlags(partsFlagMask, self + 0x560);
}

void XrgPartsSetTime(s32, s32);

void xrgObjectSetPartsTime(s32 self, s32 partsTime) {
    XrgPartsSetTime(partsTime, self + 0x560);
}

void XrgPartsSetWeight(s32, s32);

void xrgObjectSetPartsWeight(s32 self, s32 partsWeight) {
    XrgPartsSetWeight(partsWeight, self + 0x560);
}

s32 xrgObjectIsPartsKind1E(XrgPartsOwner *self) {
    s32 matchesPartsKind;
    XrgPartsEntry *partsDef;

    matchesPartsKind = 0;
    if (self != 0) {
        partsDef = self->partsDef;
        if (partsDef != 0) {
            matchesPartsKind = partsDef->partsKindId == 0x1E;
        }
    }
    return matchesPartsKind;
}

typedef struct XrgPartsModel {
    unsigned char unmodeled_00[0x24];
    s32 partsDataOffset; /* +0x24: the cursor is the model plus this offset */
    s32 partsEnabled;    /* +0x28: nothing is evaluated while 0 */
    unsigned char unmodeled_2c[0x34 - 0x2C];
    s32 partsSelector; /* +0x34: nonzero selects the 15-entry block */
} XrgPartsModel;

typedef struct XrgPartsObject {
    unsigned char unmodeled_000[0x90];
    s32 partsFlags; /* +0x90 */
    f32 partsValue; /* +0x94 */
    unsigned char unmodeled_098[0x9C - 0x98];
    s16 partsCount; /* +0x9C */
    unsigned char unmodeled_09e[0xA0 - 0x9E];
    f32 partsScale; /* +0xA0 */
    unsigned char unmodeled_0a4[0xFC - 0xA4];
    f32 partsTail; /* +0xFC */
    unsigned char unmodeled_100[0x640 - 0x100];
    XrgPartsModel *partsModel; /* +0x640 */
    unsigned char unmodeled_644[0x648 - 0x644];
    s32 partsIndex; /* +0x648 */
} XrgPartsObject;

/* Refreshes the parts state of one object from its model: a 6-value block when partsSelector is 0, else a 15-value block.
   Each block read goes through tiMotionReadAnimatedValues at the object's partsIndex. */
void xrgObjectUpdateParts(XrgPartsObject *self) {
    XrgPartsModel *model;
    f32 sixEntryBlock[6];
    u8 *sixEntryCursor;
    f32 fifteenEntryBlock[15];
    u8 *fifteenEntryCursor;

    model = self->partsModel;
    if (model == 0) {
        return;
    }
    if (model->partsEnabled == 0) {
        return;
    }
    if (model->partsSelector == 0) {
        sixEntryCursor = (u8 *) model + model->partsDataOffset;
        tiMotionReadAnimatedValues(sixEntryBlock, &sixEntryCursor, self->partsIndex, 6);
        self->partsValue = sixEntryBlock[0];
        if (sixEntryBlock[0] < 0.999f) {
            self->partsFlags |= 0x10000;
        } else {
            self->partsFlags &= ~0x10000;
        }
        if (0.99999f < sixEntryBlock[1]) {
            self->partsFlags |= 0x1000;
        } else {
            self->partsFlags &= ~0x1000;
        }
        self->partsTail = 0.0f;
        self->partsCount = (s16) sixEntryBlock[3];
        if (self->partsCount < 0) {
            self->partsCount = 1;
        }
        self->partsScale = sixEntryBlock[4];
        return;
    }
    fifteenEntryCursor = (u8 *) model + model->partsDataOffset;
    tiMotionReadAnimatedValues(fifteenEntryBlock, &fifteenEntryCursor, self->partsIndex, 15);
    self->partsValue = fifteenEntryBlock[0];
    if (fifteenEntryBlock[0] < 0.999f) {
        self->partsFlags |= 0x10000;
    } else {
        self->partsFlags &= ~0x10000;
    }
    if (0.99999f < fifteenEntryBlock[1]) {
        self->partsFlags |= 0x1000;
    } else {
        self->partsFlags &= ~0x1000;
    }
    if (0.99999f < fifteenEntryBlock[6]) {
        self->partsFlags |= 0x2000;
    } else {
        self->partsFlags &= ~0x2000;
    }
    self->partsTail = fifteenEntryBlock[7];
    self->partsCount = (s16) fifteenEntryBlock[3];
    if (self->partsCount < 0) {
        self->partsCount = 1;
    }
    self->partsScale = fifteenEntryBlock[4];
    if (0.99999f < fifteenEntryBlock[8]) {
        self->partsFlags |= 0x04000000;
    } else {
        self->partsFlags &= ~0x04000000;
    }
}
