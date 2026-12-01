/* header_harvest: hand-maintained (the functions of ov02/battle_task). */
#ifndef INCLUDE_OV02_BATTLE_TASK_H
#define INCLUDE_OV02_BATTLE_TASK_H

#include "shared.h"

void *battleTaskClaim(void);
void battleTaskClearAll(void);
void battleTaskRunDraw(void);
void battleTaskRunUpdate(void);

#endif /* INCLUDE_OV02_BATTLE_TASK_H */
