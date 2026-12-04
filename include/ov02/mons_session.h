/* header_harvest: hand-maintained (the functions of ov02/mons_session). */
#ifndef INCLUDE_OV02_MONS_SESSION_H
#define INCLUDE_OV02_MONS_SESSION_H

#include "ov02/calc_hit.h"
#include "shared.h"
#include "ov02/tu060.h"

/* A command queued for a unit. */
typedef struct MonsQueuedCommand {
    BattleUnit *unit;                   /* +0x00 */
    BattleCommand command;              /* +0x04 */
} MonsQueuedCommand;

/* Arguments of the steps unitStepSendPairB and unitActionApply. */
typedef struct MonsActionArgs {
    s32 kind;                           /* +0x00 */
    s32 id;                             /* +0x04 */
    s32 unit;                           /* +0x08: the BattleUnit, stored as an int */
} MonsActionArgs;

/* Arguments of the steps unitStepSendPairA, unitPlaceAt, unitActionInitFromTable and menuWepSpPanelSetUnits. */
typedef struct MonsSwapArgs {
    s32 entryId;                        /* +0x00 */
    s32 slot;                           /* +0x04 */
    float x;                            /* +0x08 */
    float z;                            /* +0x0C */
} MonsSwapArgs;

/* A queued step: the index into gMonsSecondarySteps and the arguments of that step. */
typedef struct MonsStep {
    s32 step;                           /* +0x00 */
    union {                             /* +0x04 */
        Vector4 args;                   /* what monsSecondaryAddCommand copies, whatever the arguments are */
        BattleUnit *unit;               /* battleTargetUnitStep */
        MonsActionArgs action;
        MonsSwapArgs swap;
        MonsQueuedCommand queued;       /* step 1 (monsActorTickCallback) */
    };
} MonsStep;

void monsCommandQueuesInit(void);
s32 monsSlotQueueEmpty(void);
s32 monsCommandQueueRun(void);
void monsLinkActorToTarget(s32 actorEntryId, s32 targetActorHandle);
void monsSessionBegin(void);
s32 monsSessionTryEnd(void);
void monsSessionSetOutcomes(void);
void monsSessionSetMisses(void);
void monsSessionStart(BattleUnit *unit, BattleCommand *request);
s32 monsSessionStep(Combatant *attacker, BattleUnit *target);
void monsSessionSavePositions(void);
void monsSessionEnd(void);
void battleUnitsFaceFront(void);
void monsApplyHits(Combatant *attacker);
s32 combatHitStateGet(Combatant *attacker, CombatTarget *target);
void monsQueueReaction(Combatant *attacker, CombatTarget *target);
void monsApplyActorFlags(Combatant *attacker);
void monsApplySefFlags(Combatant *attacker, CombatTarget *target);
s32 monsActorHasSefFlagOne(Combatant *attacker, CombatTarget *target);
s32 monsActorSefFlagBit28(Combatant *attacker, CombatTarget *target);
s32 monsActionReady(Combatant *attacker);
void monsAttachActor(BattleUnit *unit, s32 spawnId);
void monsDetachActor(BattleUnit *unit);
void monsCommandQueueAdd(BattleUnit *unit, BattleCommand *command);
void monsSecondaryAddRequest(BattleUnit *unit, BattleCommand *command);
void monsSecondaryAddCommand(s32 stepNumber, const void *args);
void monsSecondaryAddVector(s32 stepNumber, const void *args);
s32 monsSecondaryQueueRun(void);

#endif /* INCLUDE_OV02_MONS_SESSION_H */
