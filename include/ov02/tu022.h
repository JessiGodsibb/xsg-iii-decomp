/* header_harvest: hand-maintained (the functions of ov02/tu022). */
#ifndef INCLUDE_OV02_TU022_H
#define INCLUDE_OV02_TU022_H

#include "ov02/tu060.h"
#include "shared.h"
#include "ov02/tu003.h"

void battleFlagClearA(void);
void battleFlagClearB(void);
void battleFlagClearC(void);
void battleFlagClearD(void);
void battleFlagClearE(void);
void battleFlagClearF(void);
void buildActiveSlotTable(BattleUnit *battleUnit);
void buildSmallSlotTable(BattleUnit *battleUnit);
void unitShowCommandName(BattleUnit *battleUnit, s32 slotIndex, CombatCommand *action);
void vpadActionMenuBuild(BattleUnit *battleUnit);
void vpadBattleSlotMenuBuild(BattleUnit *battleUnit);
void vpadReservePanelsUpdate(BattleUnit *battleUnit);
void vpadSlotMenuBuild(BattleUnit *battleUnit);
s8 vpadSlotMenuSelect(BattleUnit *battleUnit);
s32 activeSlotGetNumber(BattleUnit *unit);
s32 activeSlotGetValue(BattleUnit *unit);
s8 vpadActionMenuSelect(BattleUnit *unit);
s8 vpadBattleSlotMenuSelect(BattleUnit *unit);
s8 vpadItemMenuSelect(BattleUnit *unit);

#endif /* INCLUDE_OV02_TU022_H */
