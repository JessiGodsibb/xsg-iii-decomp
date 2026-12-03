/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_TU074_H
#define INCLUDE_OV02_TU074_H

/* The motion dispatcher of ov02/tu074. */

#include "ov02/tu071.h"

void unitSetStatusBits(BattleActor *actor, int mask);
void battleActorUpdateMoveScript(BattleActor *actor);
/* Sets the actor state (actorState, +0xD8) and starts the motion that belongs to it (hold, chain or loop; the dispatch
 * is a jump table over the state). callerFile and callerLine are handed to the motion start. Declared
 * void: no caller reads a result, and with an int return func_00AA8210 (ov02/tu078) differs by 4 words. */
void battleActorStateSet(BattleActor *actor, int state, const char *callerFile, int callerLine);

#endif /* INCLUDE_OV02_TU074_H */
