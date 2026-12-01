/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_TU071_H
#define INCLUDE_OV02_TU071_H

/* The battle actor of ov02/tu071, its battle unit and the unit's stats record, shared by the robo battle TUs of ov02
 * (tu003, tu069, tu071, tu074..tu078, tu081, tu082, tu084 and tu093). */

#include "shared.h"
#include "main/xenoActor.h"
#include "ov02/tu006.h"
#include "ov02/tu063.h"
#include "ov02/tu067.h"

typedef struct BattleUnitSide BattleUnitSide;

/* BattleUnitSide.targetingFlags bit: a half turn of the actor is still to be applied (battleActorApplyPendingHalfTurn). */
#define BATTLE_UNIT_PENDING_HALF_TURN 0x400

/* The effect category of the battle actor effects (battleActorSpawnEvent, battleActorPostEvent). */
#define ROBO_EFFECT_CATEGORY 0x136
/* Entries of BattleActor.members, the actor's weapons (the name is from the "nActorIndex < WPN_EQU_MAX" assert). */
#define WPN_EQU_MAX 4

/* The record at BattleUnitSide.stats (+0x2B0). */
typedef struct BattleStats {
    int currentCap;                     /* +0x00: the upper clamp of currentAmount (calcHp) */
    short secondaryCap;                 /* +0x04: the upper clamp of secondaryAmount (calcEp) */
    short physAttack;                   /* +0x06: this and the next five are named after X2's StatBlock */
    short physDefence;                  /* +0x08 */
    short magAttack;                    /* +0x0A */
    short magDefence;                   /* +0x0C */
    short maxBreak;                     /* +0x0E: the cap of breakAmount */
    signed char hitRate;                /* +0x10 */
    signed char evadeRate;              /* +0x11 */
    signed char rollBias;               /* +0x12: also the rank roboActorCompareRank sorts by */
    signed char critRate;               /* +0x13: calcCrit adds it to its roll */
    signed char expLevel;               /* +0x14 */
    signed char unk_15;                 /* +0x15 */
    unsigned char unmodeled_16[0x18 - 0x16];
    short percent;                      /* +0x18: roboCurrentPercentRatio divides it by 100 */
    unsigned short motionFlags;         /* +0x1A: bit 0x80 read by roboDeadseqStart */
    short actionKind;                   /* +0x1C */
    signed char resist[6];              /* +0x1E: indexed by the first set bit of an element mask */
    int unk_24;                         /* +0x24 */
    int unk_28;                         /* +0x28 */
    unsigned char extraEntries[3];      /* +0x2C */
    unsigned char entryNumbers[5];      /* +0x2F: entry numbers handed to ov02SlotEntryGet */
    unsigned char fallbackValue;        /* +0x34 */
    unsigned char unk_35[0x38 - 0x35];
    int currentAmount;                  /* +0x38: the HP; calcHp adds to it and clamps */
    short secondaryAmount;              /* +0x3C: the EP; calcEp adds to it and clamps */
    short lookupKey;                    /* +0x3E: below 0x12 a party unit, else a monster */
    short parameterValues[4];           /* +0x40: indexed through queueSlotValueIndices (queueGetSlotValue) */
    unsigned char unmodeled_48[0x50 - 0x48];
    short unk_50;                       /* +0x50 */
    short targetEntries[3];             /* +0x52 */
    short unk_58;                       /* +0x58 */
    short unk_5A;                       /* +0x5A */
    short unk_5C;                       /* +0x5C */
    short motionEntries[10];            /* +0x5E */
    short targetId;                     /* +0x72 */
    short turnPriority;                 /* +0x74: calcWct */
    short unk_76;                       /* +0x76: set to 1 when the unit is attached */
    float unk_78;                       /* +0x78 */
    float unk_7C;                       /* +0x7C */
    short breakAmount;                  /* +0x80: calcBreak adds to it; the unit breaks at maxBreak */
    short skillPoints;                  /* +0x82: 0..999; ov02LevelFromPoints turns it into a level */
    short linkedUnit;                   /* +0x84: the unit index targetPickLinked looks up */
    short unk_86;                       /* +0x86 */
    short currentPoints;                /* +0x88 */
    short modeNumber;                   /* +0x8A: the mode roboParamCurrentModeCost prices */
    short activeMode;                   /* +0x8C: 1..3, positive while a mode runs */
    short unk_8E;                       /* +0x8E: func_00AA6F08 compares it with 3 */
    signed char byBit[2][32];           /* +0x90 */
    int mainEntryUnit;                  /* +0xD0: the BattleUnitSide of the last hit, stored as an int: a pointer differs in calcHitDmg */
    int mainEntryLink;                  /* +0xD4: its CombatCommand, stored as an int */
    short unk_D8;                       /* +0xD8 */
    short soundSlot;                    /* +0xDA: -1 when the unit is attached */
    unsigned char unmodeled_DC[0xE0 - 0xDC];
    int lastDamage;                     /* +0xE0: the damage total of its last action */
} BattleStats;

/* The unit of a battle actor (+0xA0). The same object as ov02/tu060's BattleUnit, kept as its own type: with
 * BattleUnit, whose +0x2B0 word is a union, battleActorAttachUnitSide (ov02/tu071) differs by 14 words. */
struct BattleUnitSide {
    unsigned char unk_00[0x0C];
    int targetingFlags;                 /* +0x0C */
    CommandQueue commandQueue;          /* +0x10 */
    unsigned char unmodeled_28[0x30 - 0x28];
    unsigned char commandQueueStorage[0x20]; /* +0x30 */
    unsigned char unk_50[0x2B0 - 0x50];
    BattleStats *stats;                 /* +0x2B0 */
    struct XenoActor *motionActor;      /* +0x2B4: zero when the unit has no motion actor */
    struct XenoActor *children[4];      /* +0x2B8 */
};

/* The slot range of one side in gRoboBattleTable.units. */
typedef struct RoboSlotRange {
    int firstSlot;
    int endSlot;                        /* one past the last */
} RoboSlotRange;

/* One battle actor, 0x2F0 bytes: the element of gRoboBattleTable.units. +0x260..+0x2DC is its command queue, cleared as one
 * block by queueReset. */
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
    VectorRows vectorRows;              /* +0x60: cleared by vectorRowsZero */
    struct XenoActor *members[WPN_EQU_MAX]; /* +0x90 */
    BattleUnitSide *battleUnit;         /* +0xA0 */
    int unitSefHandle;                  /* +0xA4 */
    unsigned char unk_A8[0x04];
    int battle_key;                     /* +0xAC: the actor key */
    unsigned char unk_B0[0x08];
    int messageParam;                   /* +0xB8: printed with the actor's log and assert messages */
    int actorFlags;                     /* +0xBC */
    float ratio;                        /* +0xC0 */
    float ratioShadow;                  /* +0xC4: written together with ratio */
    unsigned char unk_C8[0x10];
    int actorState;                     /* +0xD8 */
    int active;                         /* +0xDC: set and cleared by roboParamSetActive */
    int gauge;                          /* +0xE0: 0..100 (roboParamAddGauge); set to 1 by battleActorBeginEntry */
    int unitIndex;                      /* +0xE4: slot handed to roboBattleUnitGet; also written by battleActorStoreAndRefresh */
    int updateFrameCount;               /* +0xE8 */
    unsigned char unk_EC[0x04];
    MoveScriptPlayer moveScript;        /* +0xF0 */
    int unk_220;
    int unk_224;
    const Vector4 *stateTarget;         /* +0x228: the position battleActorStateReset stores, or 0 */
    unsigned char unk_22C[0x04];
    int unk_230[4];                     /* +0x230: roboRecordApplyActors clears all four */
    unsigned char unk_240[0x04];
    int modeWaitCount;                  /* +0x244: frames left of the running mode (battleActorUpdate) */
    int modeSefHandle;                  /* +0x248 */
    int modeActive;                     /* +0x24C */
    int sequencePhase;                  /* +0x250: the dead sequence: 0 idle, 1..3 running, 3 done */
    int unk_254;
    int unk_258;
    void (*callback)(struct BattleActor *); /* +0x25C: set by roboDeadseqSetMotion */
    int commandCount;                   /* +0x260 */
    int commandIndex;                   /* +0x264: the next command of commands */
    int notEmptyAsserted;               /* +0x268 */
    int unk_26C;                        /* +0x26C: cleared by queueClearCommands */
    int unk_270;                        /* +0x270: set to -1 by queueClearCommands */
    int commands[20];                   /* +0x274 */
    int commandTargetIndex;             /* +0x2C4 */
    int secondarySlot;                  /* +0x2C8 */
    int linkedIndex;                    /* +0x2CC */
    int selectedCommandIndex;           /* +0x2D0 */
    int commandArgA;                    /* +0x2D4 */
    int commandArgB;                    /* +0x2D8 */
    int unk_2DC;                        /* +0x2DC: copied into the motion actor by battleActorFinishEntry */
    int resultCode;                     /* +0x2E0 */
    unsigned char unk_2E4[0x2F0 - 0x2E4];
} BattleActor;

/* Stats of the actor's battle unit, null without a unit. A macro because the same expression written as a static
 * inline function leaves roboAttackSeqSaveStats 6 words short. */
#define ROBO_ACTOR_STATS(actor) ((actor)->battleUnit != 0 ? (actor)->battleUnit->stats : 0)

void battleActorStateReset(BattleActor *actor, const Vector4 *stateTarget);
/* Spawns effect `event` of `category` on the actor's motion actor, aimed at `target` (or none); returns the handle. */
int battleActorSpawnEvent(BattleActor *actor, BattleActor *target, int category, int event);
/* Starts the status effects of the actor's unit. */
void battleActorSpawnStatusEffects(BattleActor *actor);

#endif /* INCLUDE_OV02_TU071_H */
