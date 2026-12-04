/*
 * OV02 original TU 39: 0x00a8dee8..0x00a8e120 (9 functions)
 */
#include "common.h"
#include "shared.h"
#include "ov02/unit_tbl.h"
#include "ov02/kaogura.h"
#include "ov02/battle_advance.h"
#include "ov02/unit_motion.h"

struct SbThread;
struct BattleUnit;
int vmArgGet(struct SbThread *thread, int argIndex);

/* Script command: sets up the phase of unit argument 1 with argument 2 through unitSetupPhaseActor. */
int sbNativeUnitSetupPhase(struct SbThread *call)
{
    BattleUnit *battleUnit;

    battleUnit = unitTblEntryGet(vmArgGet(call, 1));
    unitSetupPhaseActor(battleUnit, vmArgGet(call, 2));
    return 1;
}

/* Returns the block entry number of the advance block, the entry that formationPickEntry chose. */
s32 battleContextTailGet(void) {
    return advanceBlockGet()->blockEntryNumber;
}

struct XenoActor;

#include "ov02/tu060.h"

int vmKeyedEntryGet(struct SbThread *thread, int value);
void XenoActorHidePart(struct XenoActor *actor, int value);

/* Script command: hides the part named by argument 2 of unit argument 1. */
int partsHide(struct SbThread *call)
{
    BattleUnit *battleUnit;
    struct XenoActor *actor;
    int partName;

    battleUnit = unitTblEntryGet(vmArgGet(call, 1));
    actor = battleUnit->motionActor;
    partName = vmKeyedEntryGet(call, vmArgGet(call, 2));
    XenoActorHidePart(actor, partName);
    return 1;
}

void XenoActorShowPart(struct XenoActor *actor, int value);

/* Script command: shows the part named by argument 2 of unit argument 1. */
int partsShow(struct SbThread *call)
{
    BattleUnit *battleUnit;
    struct XenoActor *actor;
    int partName;

    battleUnit = unitTblEntryGet(vmArgGet(call, 1));
    actor = battleUnit->motionActor;
    partName = vmKeyedEntryGet(call, vmArgGet(call, 2));
    XenoActorShowPart(actor, partName);
    return 1;
}

s32 sceneMaskSet(s32);
/* Script command: suspend entry; clears the scene mask and runs soundGroupOnClearFlag. */
s32 sbNativeSuspendEnter(void) {
    sceneMaskSet(0);
    soundGroupOnClearFlag();
    return 1;
}

/* Script command: suspend exit; runs soundGroupOffSetFlag and sets the scene mask. */
s32 sbNativeSuspendLeave(void) {
    soundGroupOffSetFlag();
    sceneMaskSet(1);
    return 1;
}

/* Script command: sets the motion phase of unit argument 1 to argument 2. */
s32 sbNativeUnitSetMode(struct SbThread *call) {
    BattleUnit *battleUnit;
    int battleUnitIndex;
    int battleUnitMode;

    battleUnitIndex = vmArgGet(call, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    battleUnitMode = vmArgGet(call, 2);
    unitSetMotionPhase(battleUnit, battleUnitMode);
    return 1;
}

/* Script command: advances the actor key of unit argument 1 (unitActorKeyNext). */
void sbNativeUnitRefreshPhase(struct SbThread *call) {
    int battleUnitIndex;
    BattleUnit *battleUnit;
    battleUnitIndex = vmArgGet(call, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    unitActorKeyNext(battleUnit);
}

/* Script command: reads the live number of unit argument 1; the result is not stored. */
void sbNativeUnitLiveNumRead(struct SbThread *call) {
    int battleUnitIndex;
    battleUnitIndex = vmArgGet(call, 1);
    unitLiveNumGet(battleUnitIndex);
}
