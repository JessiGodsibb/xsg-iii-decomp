/* header_harvest: hand-maintained (no TU of the harvest generates it; the sources include it directly). */
#ifndef INCLUDE_OV04_EFFECT_RECORD_H
#define INCLUDE_OV04_EFFECT_RECORD_H

#include "shared.h"

typedef struct EffectRecordPair {
    u8 effectByteA;
    u8 effectByteB;
} EffectRecordPair;

/* Loaded from the resource table by loadingScreenRun. Not sure what the unused header bytes hold. */
typedef struct EffectRecordTable {
    unsigned char unmodeled_00[2];
    s16 pairCount;                       /* 0x02: also set to the number of displayed stage groups */
    unsigned char unmodeled_04[0xC];
    s16 groupCounts[10];                 /* 0x10: number of stages in each group */
    EffectRecordPair pairs[10];          /* 0x24: not sure how the pairs relate to the stage groups */
    unsigned char groupTexts[10][0x20];   /* 0x38: group names, including the extra group at +0x138 */
} EffectRecordTable;

extern EffectRecordTable *gEffectRecordBase;

#endif
