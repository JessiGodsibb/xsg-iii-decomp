/* header_harvest: hand-maintained (the functions of ov02/tu044). */
#ifndef INCLUDE_OV02_TU044_H
#define INCLUDE_OV02_TU044_H

#include "ov02/tu003.h"
#include "shared.h"

void monsCommandQueuesInit(void);
s32 monsSlotQueueEmpty(void);
s32 monsCommandQueueRun(void);
void monsLinkActorToTarget(s32 actorEntryId, s32 targetActorHandle);
void monsSessionBegin(void);
s32 monsSessionTryEnd(void);
void monsSessionSetOutcomes(void);
void monsSessionSetMisses(void);
s32 monsSessionStep(s32 *entry, s32 value);
void monsSessionSavePositions(void);
void monsSessionEnd(void);
void battleUnitsFaceFront(void);
void monsApplyHits(Combatant *attacker);
s32 combatHitStateGet(Combatant *arg0, CombatTarget *arg1);
void monsQueueReaction(Combatant *attacker, CombatTarget *target);
void monsApplyActorFlags(Combatant *attacker);
void monsApplySefFlags(Combatant *attacker, CombatTarget *target);
s32 monsActorHasSefFlagOne(Combatant *attacker, CombatTarget *target);
s32 monsActorSefFlagBit28(Combatant *attacker, CombatTarget *target);
void monsSecondaryAddCommand(s32 arg0, Vector4 *arg1);
void monsSecondaryAddVector(s32 id, Vector4 *vector);
s32 monsSecondaryQueueRun(void);

#endif /* INCLUDE_OV02_TU044_H */
