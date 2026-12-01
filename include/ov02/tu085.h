/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_TU085_H
#define INCLUDE_OV02_TU085_H

#include "ov02/tu071.h"

void publishEntryRecords(void);
void battleEntryStartDefault(int textHandle);
/* Starts the battle entry that shows text; actor (or 0) selects the side. */
void battleEntryStartWithMode(const char *text, BattleActor *actor, int actionFlags);

#endif /* INCLUDE_OV02_TU085_H */
