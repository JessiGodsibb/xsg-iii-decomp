#include "common.h"
#include "ov02/mons_slot_run.h"
#include "ov02/unit_side_table.h"
#include "ov02/battle_actor_light.h"
#include "ov02/scene_load.h"
#include "ov02/mons_slot.h"
#include "shared.h"
#include "main/tu065.h"
#include "main/control_entry.h"

unsigned short xglSRand(void);
#include "main/tu352.h"
#include "main/xenoActor.h"
#include "main/xgl_2.h"
#include "ov02/tu018.h"

struct XenoActor;

struct XenoActor *XenoActorAlloc(void);

struct MonsActorRecord;

/*
 * gMonsActiveSlot is the one-entry table of MonsActorRecord pointers and gMonsActiveSlotCount its count:
 * monsActiveInsert fills the entry and bumps the count, monsActiveRemove clears it and drops the count.
 */
static struct MonsActorRecord * gMonsActiveSlot;
static int gMonsActiveSlotCount;
struct MonsActorRecord *monsterClaimInit(void *initArgument);
void monsSlotEmptyUpdate(void);
int monsActiveInsert(struct MonsActorRecord *monster);

static s32 gMonsReadyCount;

void monsReadyCountReset(void) {
    gMonsReadyCount = 0;
}

static s32 gBattleSceneLoopState;
void pxySetHeaderScanEnabled(s32 enabled);
void pxyEnableFlag8(void);
void sbRunThreads(void);
void slotSetAllEnableBits(s32 enabled);
void XenoActorDoit(void);
void sefFrameUpdate(void);
void battleUpdateStep(void);
void XenoActorDisp(void);
void sceneFrameUpdate(void);

/* The battle scene loop: runs the per-frame updates until the soft reset is pressed or battleSceneIsDone says the
 * scene is over. Each frame that is not a null update counts into gMonsReadyCount. */
void battleSceneLoop(void)
{
    gBattleSceneLoopState = 0;
    while (battleSoftResetPressed() == 0) {
        pxySetHeaderScanEnabled(1);
        pxyEnableFlag8();
        monsColorApply();
        if (monsSlotNullUpdate() == 0) {
            sbRunThreads();
            battleRunUpdateAll();
            slotSetAllEnableBits(0);
            XenoActorDoit();
            sefFrameUpdate();
            battleUpdateStep();
            XenoActorDisp();
            sceneFrameUpdate();
            if (battleSceneIsDone() != 0) {
                break;
            }
            gMonsReadyCount++;
        }
        xglSleep();
    }
}

#include "main/pad_data.h"

/* 1 when START is pressed and every bit of PAD_SOFT_RESET_HELD is held (this also sets gSoftResetPressed and the
 * sefFlagSetBit26 flag); 0 otherwise. */
extern s32 gSoftResetPressed;
s32 battleSoftResetPressed(void)
{
    s32 mask;

    if (PadData[0].pressed & PAD_START) {
        mask = PAD_SOFT_RESET_HELD;
        if ((PadData[0].directionHeld & mask) == mask) {
            sefFlagSetBit26();
            gSoftResetPressed = 1;
            return 1;
        }
    }
    return 0;
}

/* Always returns 0, so battleSceneLoop runs its frame updates on every pass. */
s32 monsSlotNullUpdate(void) {
    return 0;
}

s32 monsReadyCountGet(void) {
    return gMonsReadyCount;
}

static DoublewordVector4 gMonsColor;

/* Resets the monster colour to white (1.0 in all four components) and empties the active record table. */
void monsSlotsReset(void)
{
    gMonsColor.vector.x = gMonsColor.vector.y = gMonsColor.vector.z = gMonsColor.vector.w = 1.0f;
    gMonsActiveSlot = 0;
    gMonsActiveSlotCount = 0;
}

/* Stores the two doublewords of color as the monster colour. */
void monsColorStore(DoublewordVector4 *color) {
    gMonsColor.words[0] = color->words[0];
    gMonsColor.words[1] = color->words[1];
}

void pxySetColorScale(void *);

/* Applies the monster colour as the colour scale of the draw path. */
void monsColorApply(void) {
    pxySetColorScale(&gMonsColor);
}

/*
 * monsterSpawn: makes a new MonsActorRecord with
 * monsterClaimInit and inserts it with monsActiveInsert. Returns the record, or 0
 * when monsterClaimInit fails. Callers: battleStreamOpen, battleStepOpenHandles.
 */
struct MonsActorRecord *monsterSpawn(void *initArgument) {
    struct MonsActorRecord *monster;

    monster = monsterClaimInit(initArgument);
    if (monster != 0) {
        monsActiveInsert(monster);
    }
    return monster;
}

void monsSlotAllocActor(struct MonsActorRecord *monsterRecord);

/* Claims a free monster record, stores initArgument and clears its callback and init words, then allocates its actor.
 * Returns 0 when no record is free. */
struct MonsActorRecord *monsterClaimInit(void *initArgument)
{
    struct MonsActorRecord *monster;

    monster = (MonsActorRecord *) monsSlotClaim();
    if (monster == 0) {
        return monster;
    }
    monster->initArgument = initArgument;
    monster->callback = 0;
    monster->initWord08 = 0;
    monster->initWord0C = 0;
    monsSlotAllocActor(monster);
    return monster;
}

struct XenoActor *XenoActorAlloc(void);

/* Allocates the actor of a monster record, starts it hidden, puts it at the origin and sets its rotation.y from
 * unitTblGetCachedFloat. */
void monsSlotAllocActor(struct MonsActorRecord *monsterRecord)
{
    struct XenoActor *actor = XenoActorAlloc();

    monsterRecord->actor = actor;
    actor->drawFlags |= ACTOR_STATE_HIDDEN;
    actor->position.x = actor->position.y = actor->position.z = 0.0f;
    actor->rotation.y = unitTblGetCachedFloat();
}

void XenoActorRelease(struct XenoActor *actor);
int monsActiveRemove(struct MonsActorRecord *slot);

/* Releases the record's slot and its actor, then removes the record from the active table (returns that result). */
int monsterRelease(struct MonsActorRecord *monster)
{
    monsSlotReleaseRecord();
    XenoActorRelease(monster->actor);
    return monsActiveRemove(monster);
}

/* Clears ACTOR_STATE_HIDDEN in the actor's draw flags. */
void monsSlotShowActor(struct MonsActorRecord *monster) {
    struct XenoActor *actor;

    actor = monster->actor;
    actor->drawFlags &= ~ACTOR_STATE_HIDDEN;
}

/* Sets ACTOR_STATE_HIDDEN in the actor's draw flags. */
void monsSlotHideActor(struct MonsActorRecord *monster) {
    struct XenoActor *actor;

    actor = monster->actor;
    actor->drawFlags |= ACTOR_STATE_HIDDEN;
}

/* gMonsSlotValue: set and read only by monsValueSet and monsValueGet in this TU; its meaning is not yet known. */
extern s32 gMonsSlotValue;

void monsValueSet(s32 newMonsValue) {
    gMonsSlotValue = newMonsValue;
}

s32 monsValueGet(void) {
    return gMonsSlotValue;
}

/* Stores the address of gMonsActiveSlot in activeSlotsOut and returns 1. */
int monsActiveSlotsGet(struct MonsActorRecord ***activeSlotsOut)
{
    *activeSlotsOut = &gMonsActiveSlot;
    return 1;
}

/* Stores monster in the active table when its entry is free; returns 1 when it did, 0 when the entry is taken. */
int monsActiveInsert(struct MonsActorRecord *monster)
{
    /* kept: the pointer locals decide the emitted order (the direct global form is NOTSTRICT). */
    struct MonsActorRecord **activeSlot = &gMonsActiveSlot;
    int *activeSlotCount = &gMonsActiveSlotCount;

    if (*activeSlot == 0) {
        *activeSlot = monster;
        *activeSlotCount = *activeSlotCount + 1;
        return 1;
    }
    return 0;
}

/* Empties the active table entry when it holds monster; returns 1 when it did, 0 otherwise. */
int monsActiveRemove(struct MonsActorRecord *monster)
{
    struct MonsActorRecord **activeSlot = &gMonsActiveSlot;
    int *activeSlotCount = &gMonsActiveSlotCount;

    if (*activeSlot == monster) {
        *activeSlot = 0;
        *activeSlotCount = *activeSlotCount - 1;
        return 1;
    }
    return 0;
}

/* rnd: uniform integer in 0..upperBound. The same name and signature are extern in the other battle-overlay TUs and in X1. */
int rnd(int upperBound)
{
    return xglSRand() % (upperBound + 1);
}

/* battleRollPercent: 1 with probability percent/100 (rnd(99) + 1 is 1..100). */
int battleRollPercent(int percent)
{
    if (percent < rnd(99) + 1) {
        return 0;
    }
    return 1;
}

/* .data: gMonsSlotValue, the only initialized object of this file. */
s32 gMonsSlotValue = 1;

/* .bss: the uninitialized data of this file, in address order. */
static s32 gMonsReadyCount;
static s32 gBattleSceneLoopState;
static struct MonsActorRecord * gMonsActiveSlot;
static int gMonsActiveSlotCount;
static DoublewordVector4 gMonsColor;
