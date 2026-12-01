/* header_harvest: hand-maintained (the functions of ov02/tu015). */
#ifndef INCLUDE_OV02_TU015_H
#define INCLUDE_OV02_TU015_H

#include "main/xenoActor.h"
#include "ov02/tu071.h"
#include "shared.h"

XenoActor **unitActorTableBuild(void);
BattleStats *unitGetValueById(s32 unitId);

#endif /* INCLUDE_OV02_TU015_H */
