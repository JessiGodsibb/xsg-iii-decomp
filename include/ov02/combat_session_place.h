/* header_harvest: hand-maintained (the functions of ov02/combat_session_place). */
#ifndef INCLUDE_OV02_COMBAT_SESSION_PLACE_H
#define INCLUDE_OV02_COMBAT_SESSION_PLACE_H

#include "ov02/calc_hit.h"
#include "shared.h"

void actorBlockUpdate(CombatSession *session);
void combatSessionPlaceUnits(CombatSession *actor, s32 variant);
void combatSessionPlaceNear(CombatSession *actor);
void combatSessionPlaceFar(CombatSession *self);
void battlePendingCommit(void);
void combatSessionStartEvent(CombatSession *state);

#endif /* INCLUDE_OV02_COMBAT_SESSION_PLACE_H */
