/* header_harvest: hand-maintained (the functions of ov02/battle_model_load). */
#ifndef INCLUDE_OV02_BATTLE_MODEL_LOAD_H
#define INCLUDE_OV02_BATTLE_MODEL_LOAD_H

#include "shared.h"
#include "ov02/tu018.h"
#include "ov02/tu060.h"

struct SbImageHeader;

void sbScriptImageInit(void);
void scriptImageBlocksAlloc(void);
s32 handleMakeType01(s32 battleHandleIndex);
void actionDispatchDefault(s32 kind, s32 value);
void unitModelLoad(s32 kind, s32 value);
void unitModelPreload(s32 actionKind, s32 actionValue);
s32 RgBxxGetTexNum(s32 kind);
s32 RgBxxGetAltTexBase(s32 id);
void actionModelLoad(s32 kind, s32 value);
s32 handleMakeType06(s32 battleHandleIndex);
void battleDataSectionsLoad(void);
s32 monsterModelBind(struct MonsActorRecord *monster);
struct SbImageHeader *sbScriptImageGet(void);
s32 unitModelBind(BattleUnit *unit, s32 key);
s32 RgBxxGetTexBase(s32 kind);
s32 actionModelBind(BattleUnit *unit, s32 kind, s32 id);

#endif /* INCLUDE_OV02_BATTLE_MODEL_LOAD_H */
