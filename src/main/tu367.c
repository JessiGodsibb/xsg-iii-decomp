/* Data of the former main/tu367.c, whose functions were merged into main/tu362.c (TU merge 2026-11-30):
   its .data/.bss pieces do not lie next to tu362's in the original. */
#include "common.h"
typedef int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef signed char s8;

typedef struct SceneRecord {
    s32 sceneFlag;
    u8 unk_04[0x370 - 0x04];
} SceneRecord;

s32 gSlotUsedFlags[35];
SceneRecord gSceneRecords[3];
s32 D_005EB950[2656];
s32 D_005EE2D0[32];
s32 D_005EE350[32];
s32 D_005EE45C[12];
