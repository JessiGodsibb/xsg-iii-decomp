/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU067_H
#define INCLUDE_MAIN_TU067_H

/* Types owned by main/tu067 (the game state block) and shared with other TUs. */

#include "shared.h"
#include "main/tu059.h"

/* Header of the scene data (entry 0 of the 0xCF080000 archive): record counts and offsets of two record tables. */
typedef struct SceneData {
    u8 unmodeled_00[0x34];
    int recordCount;
    u8 unmodeled_38[0x34];
    int recordTableOffset;
    u8 unmodeled_70[0x60];
    int subSceneOffset;
} SceneData;

/* The stage model allocated by func_0028D670 (an actor record, cf. XenoActor in include/main/xenoActor.h). Kept as a
 * local view: the published type changes the emitted order. */
typedef struct StageModel {
    u8 unmodeled_00[0x20];
    Vector4 position;
    u8 unmodeled_30[0x20];
    Vector4 rotation;
    u8 unmodeled_60[0x20];
    Vector4 scale;
    int drawFlags;
    u8 unmodeled_94[0x25c];
    u8 visibility[0x20];
    u8 subVisibility[0x20];
    u8 unmodeled_330[0x20];
    u8 partAlpha[0x100];
    u8 unmodeled_450[0xB4];
    int sceneData; /* kept as int: a pointer-typed field changes the emitted order of stageSetup */
    int extraData;
} StageModel;

typedef struct VecEntry {
    f32 x;
    f32 y;
    f32 z;
    s16 value;
    u16 id;
} VecEntry;

typedef struct PointSlot {
    int key;
    f32 x;
    f32 y;
    f32 z;
} PointSlot;

typedef struct GameStateBlock {
    int headValue;
    s16 pendingValue;
    u8 unk_06[0x2];
    EffectLookupLists pendingRecord;
    s16 committedValue;
    u8 unk_30E[0x2];
    EffectLookupLists committedRecord;
    int slotIds[2];
    int slotFlags[2];
    int currentSlot;
    u8 unmodeled_628[0x208];
    StageModel *stageModel;
    f32 cameraFovParam;
    f32 cameraNear;
    f32 cameraFar;
    f32 cameraClipFar;
    u8 unmodeled_844[12];
    Vector4 vector850;
    u8 light[0x180];
    int activeEntryKey;
    PointSlot pointSlots[16];
    u8 stageName[0x190];
    f32 fadeScale;
    SceneData *sceneData;
    void *extraData;
    void *collisionData;
    u8 *markerTable;
    VecEntry *markerEntries;
    int sceneRecordCount;
    u8 *sceneRecords;
    int subSceneRecordCount;
    u8 *subSceneRecords;
    SceneData *subSceneData;
    u8 partFlags[0x100];
    f32 partWeights[256];
} GameStateBlock;

/* Returns the game state block. Some TUs that do not include this header declare it returning their own views of the
 * block. */
GameStateBlock *stateBlockGet(void);

#endif /* INCLUDE_MAIN_TU067_H */
