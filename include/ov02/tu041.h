/* header_harvest: hand-maintained (the functions of ov02/tu041). */
#ifndef INCLUDE_OV02_TU041_H
#define INCLUDE_OV02_TU041_H

#include "ov02/tu003.h"
#include "shared.h"

void actorBlockUpdate(CombatSession *session);
void combatSessionPlaceUnits(CombatSession *actor, s32 variant);
void combatSessionPlaceNear(CombatSession *actor);
void combatSessionPlaceFar(CombatSession *self);
void ov02PendingCommit(void);
void combatSessionStartEvent(CombatSession *state);

#endif /* INCLUDE_OV02_TU041_H */
