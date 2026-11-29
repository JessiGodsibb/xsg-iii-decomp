/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_TU071_H
#define INCLUDE_OV02_TU071_H

/* The battle actor of ov02/tu071 (also used by tu074, tu075 and tu084) and the stats record of its battle unit. */

#include "shared.h"
#include "main/xenoActor.h"

/* The record at BattleUnit.stats (+0x2B0). */
struct BattleStats {
    int currentCap;                     /* +0x00: the upper clamp of currentAmount (battleStatsAddClamped38) */
    short secondaryCap;                 /* +0x04: the upper clamp of secondaryAmount (battleSecondaryAddClamped) */
    unsigned char unk_06[0x38 - 0x06];
    int currentAmount;                  /* +0x38: the value battleStatsAddClamped38 adds to and clamps */
    short secondaryAmount;              /* +0x3C: the value battleSecondaryAddClamped adds to and clamps */
    unsigned char unk_3E[0x76 - 0x3E];
    short unk_76;                       /* +0x76: set to 1 when the unit is attached */
    unsigned char unk_78[0x8C - 0x78];
    short activeMode;                   /* +0x8C: 1..3, positive while a mode runs */
    unsigned char unk_8E[0xDA - 0x8E];
    short unk_DA;                       /* +0xDA: set to -1 when the unit is attached */
};

/* The unit of a battle actor (+0xA0). The same object as ov02/tu060's BattleUnit, kept as its own type: with
 * BattleUnit, whose +0x2B0 word is a union, battleActorAttachUnitSide (ov02/tu071) differs by 14 words. */
typedef struct BattleUnitSide {
    unsigned char unk_00[0x0C];
    int targetingFlags;                 /* +0x0C */
    unsigned char commandQueueHeader[0x20];  /* +0x10 */
    unsigned char commandQueueStorage[0x20]; /* +0x30 */
    unsigned char unk_50[0x2B0 - 0x50];
    struct BattleStats *stats;          /* +0x2B0 */
    struct XenoActor *motionActor;      /* +0x2B4 */
} BattleUnitSide;

typedef struct BattleActor {
    Vector4 rotation;                   /* +0x00: y is the facing angle */
    Vector4 targetRotation;             /* +0x10 */
    Vector4 position;                   /* +0x20 */
    Vector4 targetPosition;             /* +0x30 */
    Vector4 homePosition;               /* +0x40: battleActorTryStart moves the actor back to it */
    /* +0x50: the union is a codegen device: with a plain Vector4 member, battleActorApplyPendingHalfTurn (ov02/tu071)
       differs by 9 words (14 words instead of 16). */
    union {
        Vector4 vector;
        unsigned char bytes[0x10];
    } homeRotation;
    unsigned char vectorRows[0x30];     /* +0x60: cleared by vectorRowsZero */
    struct XenoActor *members[4];       /* +0x90 */
    BattleUnitSide *battleUnit;         /* +0xA0 */
    int unitSefHandle;                  /* +0xA4 */
    unsigned char unk_A8[0x04];
    int battle_key;                     /* +0xAC */
    unsigned char unk_B0[0x08];
    int messageParam;                   /* +0xB8 */
    int actorFlags;                     /* +0xBC */
    float unk_C0;
    float unk_C4;
    unsigned char unk_C8[0x10];
    int actorState;                     /* +0xD8 */
    unsigned char unk_DC[0x04];
    int unk_E0;                         /* +0xE0: set to 1 by battleActorBeginEntry */
    int unitIndex;                      /* +0xE4: also written by battleActorStoreAndRefresh */
    int updateFrameCount;               /* +0xE8 */
    unsigned char unk_EC[0x04];
    unsigned char stateBlock[0x130];    /* +0xF0: passed to soundRecordReset and func_00A9F6D0 */
    int unk_220;
    int unk_224;
    int stateValue;                     /* +0x228 */
    unsigned char unk_22C[0x04];
    int unk_230;
    unsigned char unk_234[0x10];
    int modeWaitCount;                  /* +0x244 */
    int modeSefHandle;                  /* +0x248 */
    unsigned char unk_24C[0x10];
    void (*callback)(struct BattleActor *); /* +0x25C */
    unsigned char unk_260[0x7C];
    int unk_2DC;                        /* +0x2DC: copied into the motion actor by battleActorFinishEntry */
    int resultCode;                     /* +0x2E0 */
} BattleActor;

#endif /* INCLUDE_OV02_TU071_H */
