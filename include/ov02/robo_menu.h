/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_ROBO_MENU_H
#define INCLUDE_OV02_ROBO_MENU_H

#include "ov02/robo.h"

/* The actor as battleSourceRecordRelease and appendEntryRecord read it: its key (BattleActor.battleKey). */
typedef struct BattleSourceRecord {
    unsigned char unmodeled_00[0xAC];
    int sourceId;                       /* +0xAC */
} BattleSourceRecord;

void publishEntryRecords(void);
/* Removes the record from the active source table and clears its slot entry. */
void battleSourceRecordRelease(BattleSourceRecord *releasedRecord);
/* Starts the battle entry that shows text, without an actor. */
void battleEntryStartDefault(const char *text);
/* Starts the battle entry that shows text; actor (or 0) selects the side. */
void battleEntryStartWithMode(const char *text, BattleActor *actor, int actionFlags);

#endif /* INCLUDE_OV02_ROBO_MENU_H */
