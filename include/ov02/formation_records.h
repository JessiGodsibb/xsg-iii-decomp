/* header_harvest: hand-maintained (the functions of ov02/formation_records). */
#ifndef INCLUDE_OV02_FORMATION_RECORDS_H
#define INCLUDE_OV02_FORMATION_RECORDS_H

#include "shared.h"
#include "main/battle_shared.h"

void bgmInitEntry(void);
void bgmResetState(void);
void formationTablesInit(void);
void formationBuild(void);
s32 formationEntryGap(s32 entryId);
/* Picks the formation entry of the next enemy of the roboEnemyListBuild loop. */
s32 formationPickEntry(void);
FormationRecord *enemyRecordTableGet(void);
FormationRecord *partyRecordTableGet(void);

#endif /* INCLUDE_OV02_FORMATION_RECORDS_H */
