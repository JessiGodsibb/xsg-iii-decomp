/* header_harvest: hand-maintained (the battle session types shared by tu003, tu008, tu011, tu041, tu044, tu045, tu049, tu051 and tu052). */
#ifndef INCLUDE_OV02_TU003_H
#define INCLUDE_OV02_TU003_H

#include "shared.h"
#include "ov02/tu002.h"
#include "ov02/tu071.h"

/* A position the original copies as two doublewords. Copied through the union member (alias set 0), which keeps the copies of
 * combatSessionSetupCounter after the stores in front of them. */
typedef union CombatVector {
    DoublewordAlignedVector4 vector;
    u64 doublewords[2];
} CombatVector;

/* A command of a unit (0x20 bytes): what thinkDispatch, unitCommandQueuePush and the command list take. */
typedef struct BattleCommand {
    s32 kind;                           /* +0x00 */
    s32 value;                          /* +0x04 */
    s32 argument;                       /* +0x08 */
    s32 target;                         /* +0x0C: a unit index */
    s32 unk_10[4];
} BattleCommand;

/* A command record (Combatant.command). */
typedef struct CombatCommand {
    u8 unmodeled_00[4];
    u16 readyFlags;                     /* +0x04: not sure; tested by vpadMenuBuild and func_00A86F00 */
    u8 flags;                           /* +0x06: OV02_SLOT_* (ov02/tu009.h) */
    s8 kind;                            /* +0x07 */
    union {                             /* +0x08 */
        struct {
            s8 handlerKind;             /* +0x08: 0 and 1 take the two attack values, 2 is a slot action */
            s8 actionKind;              /* +0x09 */
        };
        struct {
            u8 unk_08;
            u8 classFlags;              /* +0x09: bits 1, 2, 4 and 8 */
        };
        u16 kindHalfword;               /* both bytes, tested together by calcHitDmgItem */
    };
    u16 moveFlags;                      /* +0x0A */
    u8 element;                         /* +0x0C */
    u8 power;                           /* +0x0D */
    u8 unk_0E;                          /* +0x0E: the high nibble plus one divides the result */
    s8 unk_0F;                          /* +0x0F */
    s16 unk_10;                         /* +0x10 */
    s8 unk_12;                          /* +0x12 */
    u8 unk_13;
    s8 chance;                          /* +0x14 */
    s8 statRow;                         /* +0x15 */
    s32 statMask __attribute__((packed)); /* +0x16 */
    s16 eventId;                        /* +0x1A */
    s8 soundCode;                       /* +0x1C: 0x62 plays the default voice instead of a record (battleActorHandleCommand) */
    s8 code;                            /* +0x1D: the command code passed to unitSetMotionPhase */
    u8 unk_1E;                          /* +0x1E: the low nibble is a slot number, 0 for none */
    u8 unk_1F;
    s8 values[4];                       /* +0x20 */
    union {                             /* +0x24: read signed and unsigned */
        u16 actionMask;
        s16 statBits;
    };
    s16 templateId;                     /* +0x26 */
} CombatCommand;

/* The unit that acts and its command. */
typedef struct Combatant {
    BattleUnitSide *unit;               /* +0x00 */
    s32 commandKind;                    /* +0x04 */
    CombatCommand *command;             /* +0x08 */
    s32 commandId;                      /* +0x0C */
    CombatVector position;              /* +0x10 */
    float facing;                       /* +0x20 */
    u8 unmodeled_24[0xC];
} Combatant;

/* One target of the command and what the command does to it. */
typedef struct CombatTarget {
    BattleUnitSide *unit;               /* +0x00 */
    s32 outcome;                        /* +0x04 */
    s32 result;                         /* +0x08 */
    s32 flags;                          /* +0x0C: the state in the low byte, the pair flag in the next one */
    s32 kindWord;                       /* +0x10: the kind in the low byte, flags above it */
    s32 accumulated;                    /* +0x14 */
    s32 stepCount;                      /* +0x18 */
    s32 unk_1C;                         /* +0x1C */
    s32 altResult;                      /* +0x20 */
    u8 unmodeled_24[0x30 - 0x24];
    CombatVector position;              /* +0x30 */
    float facing;                       /* +0x40 */
    u8 unmodeled_44[0xC];
} CombatTarget;

/* The session at gBattleSessionState. */
typedef struct CombatSession {
    s32 phase;                          /* +0x000 */
    s32 count;                          /* +0x004 */
    u8 unmodeled_008[8];
    Combatant attackers[8];             /* +0x010 */
    s32 targetCount;                    /* +0x190 */
    u8 unmodeled_194[0xC];
    CombatTarget targets[8];            /* +0x1A0 */
    s32 total;                          /* +0x420 */
    s32 hits;                           /* +0x424 */
    s32 unk_428;                        /* +0x428 */
    s32 unk_42C;                        /* +0x42C */
} CombatSession;

void battleEntryClearFlag2000(BattleUnitSide *unit);
void battleRecordBlockClear(void);
s32 combatSessionTargetEvades(CombatSession *session);
s32 combatSessionCanChain(CombatSession *session);
s32 combatSessionCanCounter(CombatSession *session);
void calcHit(Combatant *attacker, CombatTarget *target);
void calcHitItem(Combatant *attacker, CombatTarget *target);
void battleUnitSetValueByKind(Combatant *attacker, CombatTarget *target);
s32 calcHitRate(Combatant *attacker, CombatTarget *target);
s32 battleUnitPairFlagTest(Combatant *attacker, CombatTarget *target);
void calcHitDmg(Combatant *attacker, CombatTarget *target);
void calcHitDmgItem(Combatant *attacker, CombatTarget *target);
void battleUnitSetValueByKindSecondary(Combatant *attacker, CombatTarget *target);
void calcHitStateStep(Combatant *attacker, CombatTarget *target);
s32 calcActionPower(Combatant *attacker);
s32 battleUnitStatBonus(Combatant *attacker, CombatTarget *target);
s32 calcDmg(Combatant *attacker, CombatTarget *target);
s32 calcTypeFlags(Combatant *attacker, CombatTarget *target);
s8 calcElementResist(Combatant *attacker, CombatTarget *target);
s32 flagsFirstSetBit(s32 bitField);
s32 calcCrit(Combatant *attacker, CombatTarget *target, s32 flags);
s32 calcDrainAmount(BattleUnitSide *unit, s32 amount, s32 kind);
void calcHpDmg(Combatant *attacker, CombatTarget *target);
void calcBoostGain(Combatant *attacker, CombatTarget *target);

#endif /* INCLUDE_OV02_TU003_H */
