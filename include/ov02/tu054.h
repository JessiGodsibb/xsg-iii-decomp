/* header_harvest: hand-maintained (the functions of ov02/tu054). */
#ifndef INCLUDE_OV02_TU054_H
#define INCLUDE_OV02_TU054_H

#include "ov02/tu003.h"
#include "ov02/tu071.h"
#include "shared.h"
#include "ov02/tu060.h"

s32 unitPickHealSlot(BattleUnit *unit, BattleCommand *result);
void listOwnerPickState(BattleUnit *owner, BattleCommand *pickedState);
void targetPickLinked(BattleUnit *unit, BattleCommand *choice);
void unitPickActionAscending(BattleUnit *unit, BattleCommand *result);
void unitPickActionDescending(BattleUnit *unit, BattleCommand *result);

#endif /* INCLUDE_OV02_TU054_H */
