/* header_harvest: hand-maintained (the functions of ov02/battle_noop_callbacks). */
#ifndef INCLUDE_OV02_BATTLE_NOOP_CALLBACKS_H
#define INCLUDE_OV02_BATTLE_NOOP_CALLBACKS_H

#include "shared.h"

void sceneScriptNoOp(void);
void battleCallbackNoOp(void);
s32 battleAlwaysTrue(void);
s32 battleAlwaysReady(void);

#endif /* INCLUDE_OV02_BATTLE_NOOP_CALLBACKS_H */
