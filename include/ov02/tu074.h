/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_TU074_H
#define INCLUDE_OV02_TU074_H

/* The motion dispatcher of ov02/tu074. */

#include "ov02/tu071.h"

void unitSetStatusBits(BattleActor *actor, int mask);
void battleActorUpdateMoveScript(BattleActor *actor);
/* Starts the actor's motion of the given kind; callerFile and callerLine are handed to the motion start. Declared
 * void: no caller reads a result, and with an int return func_00AA8210 (ov02/tu078) differs by 4 words. */
void func_00AA5B20(BattleActor *actor, int motion, const char *callerFile, int callerLine);

#endif /* INCLUDE_OV02_TU074_H */
