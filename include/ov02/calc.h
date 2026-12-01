/* header_harvest: hand-maintained (the functions of ov02/calc). */
#ifndef INCLUDE_OV02_CALC_H
#define INCLUDE_OV02_CALC_H

#include "main/battle_shared.h"

void battleEntryClearPools(void);
void calcPara2Org(void);

void battleEntryCopy(BattlePoolEntry *keySlot, BattlePoolEntry *ownerPoolEntry);

#endif /* INCLUDE_OV02_CALC_H */
