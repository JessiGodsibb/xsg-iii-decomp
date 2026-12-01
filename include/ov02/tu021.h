/* header_harvest: hand-maintained (the functions of ov02/tu021). */
#ifndef INCLUDE_OV02_TU021_H
#define INCLUDE_OV02_TU021_H

#include "ov02/tu071.h"

void sceneEnableBlockFlags(void);
void sceneDisableBlockFlags(void);
void sceneActorResetFlags(BattleUnitSide *sceneUnit);
void sceneResetBlockFlags(void);
void sceneRunDefault(BattleUnitSide *unit);

#endif /* INCLUDE_OV02_TU021_H */
