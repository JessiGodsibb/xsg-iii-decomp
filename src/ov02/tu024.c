/*
 * OV02 original TU 24: 0x00a8ac10..0x00a8b2d0 (11 functions)
 */
#include "common.h"
#include "ov02/tu048.h"
#include "ov02/tu003.h"
#include "ov02/tu071.h"
#include "ov02/tu060.h"
#include "main/xenoActor.h"

/* Views of the unmodeled parts of the unit's actor and its stats record. */
typedef struct ActorCurveView {
    unsigned char unmodeled_00[8];
    float min;                              /* +0x08 */
    float max;                              /* +0x0C */
} ActorCurveView;

typedef struct ActorStateView {
    unsigned char unmodeled_000[0x4F0];
    float value;                            /* +0x4F0 */
    unsigned char unmodeled_4F4[0x570 - 0x4F4];
    unsigned char solverState[0xB0];        /* +0x570: passed to tiMRStateSetPosition */
    ActorCurveView *curve;                  /* +0x620 */
} ActorStateView;

s32 XenoActorSetChannelValue(struct XenoActor *, f32);

void XenoActorResetSolverBodies(struct XenoActor *actor);
s32 XenoActorSetFirstWord(struct XenoActor *, s32);

void tiMRStateSetPosition(void *, s16, f32);

void unitResetMotion(struct BattleUnit *battleUnit)
{
    extern int XenoActorRebuildBuffers(XenoActor *actor);
    extern void XenoActorSetMode(XenoActor *actor, int motionSlot);
    struct XenoActor *actor;
    ActorStateView *state;
    ActorCurveView *curve;
    s16 index;
    float value;

    actor = battleUnit->motionActor;
    state = (ActorStateView *) actor;
    XenoActorRebuildBuffers(actor);
    XenoActorSetChannelValue(actor, 0.0f);
    XenoActorSetMode(actor, 0);
    XenoActorResetSolverBodies(actor);
    if (!(battleUnit->targetingFlags & 0x1000)) {
        XenoActorSetFirstWord(battleUnit->motionActor, 0x14);
        index = battleUnit->stats->targetId;
        curve = state->curve;
        value = curve->min + (float) index * ((curve->max - curve->min) * 0.125f);
        state->value = value;
        tiMRStateSetPosition(state->solverState, index, value);
    }
}

s32 unitActorKeyNext(struct BattleUnit *battleUnit) {
    return battleUnit->motionActor->currentMotionSlot + 1;
}

void XenoActorSetMode(XenoActor *actor, int motionSlot);
int XenoActorRebuildBuffers(XenoActor *actor);

void unitResetActor(struct XenoActor *actor) {
    extern s32 XenoActorSetChannelValue(struct XenoActor *, f32);
    XenoActorRebuildBuffers(actor);
    XenoActorSetChannelValue(actor, 0.0f);
    XenoActorSetMode(actor, 0);
}

void unitSetMotionPhase(struct BattleUnit *battleUnit, s32 phase)
{
    extern void XenoActorEnableChannel(XenoActor *actor);
    extern s32 XenoActorSetChannelValue(struct XenoActor *, f32);
    struct XenoActor *actor;
    f32 channelValue;
    s32 i;

    if (phase == 0) {
        return;
    }
    actor = battleUnit->motionActor;
    if (actor->currentMotionTable == 0 && actor->currentMotionSlot == phase - 1) {
        if ((u32) (phase - 12) >= 3 && (u32) (phase - 21) >= 7) {
            return;
        }
    }
    if ((phase >= 1 && phase <= 3) || phase == 37) {
        actor->resetFlags &= ~2;
    } else {
        actor->resetFlags |= 2;
    }
    if (actor->currentMotionTable == 0 && unitActorKeyNext(battleUnit) != 6 && !(unitActorKeyNext(battleUnit) >= 21 && unitActorKeyNext(battleUnit) < 28) && phase != 10 && phase != 11
        && (unitActorKeyNext(battleUnit) == 2 || unitActorKeyNext(battleUnit) == 3 || unitActorKeyNext(battleUnit) == 18 || phase == 2 || phase == 3)) {
        channelValue = 8.0f;
    } else {
        channelValue = 0.0f;
    }
    XenoActorSetChannelValue(actor, channelValue);
    XenoActorEnableChannel(actor);
    XenoActorSetMode(actor, phase - 1);
    for (i = 0; i < 4; i++) {
        actor = battleUnit->children[i];
        if (actor != 0 && actor->rsrc[4] != 0) {
            actor->resetFlags |= 2;
            XenoActorSetChannelValue(actor, 0.0f);
            XenoActorEnableChannel(actor);
            XenoActorSetMode(actor, phase - 1);
        }
    }
}

/* Partial battle unit: the stats record at +0x2B0 and the actor at +0x2B4. */

void XenoActorSetChannelValueB(struct XenoActor *actor, float scale);
void XenoActorEnableChannelB(struct XenoActor *actor);
int XenoActorSetSelector(struct XenoActor *actor, int arg);

/* Sets the unit's actor up for the phase: unless its flag word has bit 0x200, it is set to scale 7.0 and
 * updated, then the phase call returns the XenoActorSetSelector result. */
int unitSetupPhaseActor(struct BattleUnit *battleUnit, int selector)
{
    struct XenoActor *actor;

    actor = battleUnit->motionActor;
    if ((actor->resetFlags & 0x200) == 0) {
        XenoActorSetChannelValueB(actor, 7.0f);
        XenoActorEnableChannelB(actor);
    }
    return XenoActorSetSelector(actor, selector);
}

/* View of a XenoActor word at +0x90: bit 2 is cleared for the fourth child. */
struct XenoActorSlotFlags {
    unsigned char unmodeled_00[0x90];
    int flags90;
};

/* Sets the unit and its child actors to mode slot 1: the unit to slot 0, child i to slot i + 1. */
void unitStartDeadMotion(struct BattleUnit *battleUnit) {
    extern void XenoActorEnableChannel(XenoActor *actor);
    extern void XenoActorSetModeInSlot(XenoActor *actor, u32 motionTableIndex, int motionSlot);
    struct XenoActor *actor;
    s32 i;

    actor = battleUnit->motionActor;
    actor->resetFlags |= 2;
    XenoActorEnableChannel(actor);
    XenoActorSetModeInSlot(actor, 1, 0);
    for (i = 0; i < 4; i++) {
        actor = battleUnit->children[i];
        if ((actor != 0) && (actor->rsrc[5] != 0)) {
            if (i == 3) {
                ((struct XenoActorSlotFlags *)actor)->flags90 &= ~4;
            }
            actor->resetFlags |= 2;
            XenoActorSetModeInSlot(actor, 1, i + 1);
        }
    }
}

void unitClearSlotCounters(struct BattleUnit *battleUnit) {
    s32 childIndex;
    struct XenoActor **childSlot;
    struct XenoActor *actor;
    struct XenoActor *slotActor;

    actor = battleUnit->motionActor;
    childSlot = battleUnit->children;
    actor->rsrc[5] = 0;             /* +0x518 */
    actor->rsrc[6] = 0;             /* +0x51C */
    for (childIndex = 0; childIndex < 4; childIndex++) {
        slotActor = *childSlot;
        childSlot += 1;
        if (slotActor != 0) {
            slotActor->rsrc[5] = 0; /* +0x518 */
        }
    }
}

void XenoActorEnableChannel(XenoActor *actor);
void XenoActorSetModeInSlot(XenoActor *actor, u32 motionTableIndex, int motionSlot);

void unitSetSlotMode(struct BattleUnit *battleUnit, s32 slotNumber) {
    extern s32 XenoActorSetChannelValue(struct XenoActor *, f32);
    s32 updatedResetFlags;
    struct XenoActor *actor;

    actor = battleUnit->motionActor;
    if (actor->rsrc[6] != 0) {
        updatedResetFlags = actor->resetFlags | 2;
        actor->resetFlags = updatedResetFlags;
        XenoActorSetChannelValue(actor, 0.0f);
        XenoActorEnableChannel(actor);
        XenoActorSetModeInSlot(actor, 2, slotNumber - 1);
    }
}

s32 XenoActorIsDone(struct XenoActor *actor);

void unitIsActorDone(struct BattleUnit *battleUnit) {
    XenoActorIsDone(battleUnit->motionActor);
}

s32 unitIsAtQuarter(struct BattleUnit *battleUnit);

s32 unitIsBroken(struct BattleUnit *battleUnit);

void unitRefreshPhase(struct BattleUnit *battleUnit)
{
    s32 key;
    s32 command;
    s32 value;

    if (battleUnit->stats->currentAmount == 0) {
        if ((u32) (unitActorKeyNext(battleUnit) - 0x1C) < 0xA) {
            unitSetMotionPhase(battleUnit, 0x13);
        }
        return;
    }
    key = battleUnit->stats->lookupKey;
    if (unitIsBroken(battleUnit) != 0) {
        command = 3;
        value = 5;
    } else if (unitIsAtQuarter(battleUnit) != 0 && (battleUnit->stats->lookupKey < 0x12 || (u32) (key - 0x98) < 0x23)) {
        command = 2;
        value = 5;
    } else {
        command = 1;
        value = 0;
    }
    unitSetMotionPhase(battleUnit, command);
    unitSetupPhaseActor(battleUnit, value);
}

void unitSetModeMotion(struct BattleUnit *battleUnit, CombatCommand *command, s32 mode, s32 flag)
{
    s32 kind;
    s32 sound;

    if (command != 0) {
        s8 slot;

        slot = (s8) command->unk_1F;
        if (slot != 0) {
            unitSetSlotMode(battleUnit, slot);
            return;
        }
    }

    switch (mode) {
    case 0:
        kind = 0xC;
        sound = 4;
        break;
    case 1:
    kind = (flag == 0) ? 0xD : 0xE;
    sound = 5;
        break;
    case 2:
        if (flag == 0) {
                    kind = 0xF;
                    sound = 6;
                } else {
                    kind = 0x10;
                    sound = 7;
                }
        break;
    default:
        kind = 1;
        sound = 4;
        break;
    }
    unitSetMotionPhase(battleUnit, kind);
    unitSoundSlotStart(battleUnit, sound);
}
