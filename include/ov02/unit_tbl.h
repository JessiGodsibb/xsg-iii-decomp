/* header_harvest: hand-maintained (the functions of ov02/unit_tbl). */
#ifndef INCLUDE_OV02_UNIT_TBL_H
#define INCLUDE_OV02_UNIT_TBL_H

#include "shared.h"
#include "ov02/tu060.h"

void unitInit(void);
int unitLiveNumGet(int side);
int unitCountCommandActive(int side);
s32 unitPlNumGet(void);
s32 unitEnNumGet(void);
int unitTblRemove(BattleUnit *battleUnit);
int unitTblSet(int side, BattleUnit *battleUnit);
BattleUnit *unitTblEntryGet(int combinedUnitIndex);
int unitTblGet(int side, BattleUnit ***sideUnitTable);

/* Child actors of a battle unit. */
#define UNIT_CHILD_COUNT 3

#endif /* INCLUDE_OV02_UNIT_TBL_H */
