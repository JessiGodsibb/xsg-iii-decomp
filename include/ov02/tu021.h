/* header_harvest: hand-maintained (the functions of ov02/tu021). */
#ifndef INCLUDE_OV02_TU021_H
#define INCLUDE_OV02_TU021_H

#include "ov02/tu071.h"
#include "ov02/tu060.h"
#include "shared.h"

void sceneEnableBlockFlags(void);
void sceneDisableBlockFlags(void);
void sceneActorResetFlags(BattleUnit *sceneUnit);
void sceneResetBlockFlags(void);
void sceneRunDefault(BattleUnit *unit);
void sceneResetAndRun(BattleUnit *unit);

#endif /* INCLUDE_OV02_TU021_H */
