/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_ROBO_BATTLE_H
#define INCLUDE_OV02_ROBO_BATTLE_H

#include "shared.h"

typedef unsigned int u32;

#include "ov02/tu083.h"

struct BattleActor;
struct BattleUnitSide;

void *roboBattleUnitGet(u32 battleSlotIndex, const char *caller_file, s32 caller_line);
/* The battle actor of the unit, or 0. */
struct BattleActor *roboBattleActorFindByUnit(struct BattleUnitSide *entry);
RoboBattleState *roboBattleStateBlockGet(void);

s32 roboFlagGet(void);
s32 roboModeGet(void);

#endif /* INCLUDE_OV02_ROBO_BATTLE_H */
