/* header_harvest: hand-maintained (the functions of ov02/unit_side_table). */
#ifndef INCLUDE_OV02_UNIT_SIDE_TABLE_H
#define INCLUDE_OV02_UNIT_SIDE_TABLE_H

#include "shared.h"
#include "ov02/tu060.h"

void monsSlotReleaseRecord(void);
void battleClearTaskAndSlotTables(void);
void battleResetCallbacksAndTables(void);
void menuSceneUnloadAssets(void);
void unitSideRelease(struct BattleUnit *battleUnit);
BattleUnit *unitSideClaim(void);

#endif /* INCLUDE_OV02_UNIT_SIDE_TABLE_H */
