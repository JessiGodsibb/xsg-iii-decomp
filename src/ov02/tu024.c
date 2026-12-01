/*
 * OV02 original TU 24: 0x00a8ac10..0x00a8b2d0 (11 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/tu048.h"
#include "ov02/tu003.h"
#include "ov02/tu071.h"
#include "ov02/tu060.h"
#include "main/xenoActor.h"
#include "ov02/tu024.h"
#include "ov02/boost_gauge.h"

s32 XenoActorSetChannelValue(struct XenoActor *, f32);

void XenoActorResetSolverBodies(struct XenoActor *actor);
s32 XenoActorSetFirstWord(struct XenoActor *, s32);

void tiMRStateSetPosition(void *, s16, f32);

void unitResetMotion(BattleUnit *battleUnit)
{
    extern int XenoActorRebuildBuffers(XenoActor *actor);
    extern void XenoActorSetMode(XenoActor *actor, int motionSlot);
    struct XenoActor *actor;
    struct TiOffsetEntry *curve;
    s16 index;
    float value;

    actor = battleUnit->motionActor;
    XenoActorRebuildBuffers(actor);
    XenoActorSetChannelValue(actor, 0.0f);
    XenoActorSetMode(actor, 0);
    XenoActorResetSolverBodies(actor);
    if (!(battleUnit->targetingFlags & 0x1000)) {
        XenoActorSetFirstWord(battleUnit->motionActor, 0x14);
        index = battleUnit->stats->tblSlot;
        curve = actor->motionKeys[0];
        value = curve->rangeMin + (float) index * ((curve->rangeMax - curve->rangeMin) * 0.125f);
        actor->frame = value;
        tiMRStateSetPosition(&actor->stateFlags, index, value);
    }
}

s32 unitActorKeyNext(BattleUnit *battleUnit) {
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

void unitSetMotionPhase(BattleUnit *battleUnit, s32 phase)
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

void XenoActorSetChannelValueB(struct XenoActor *actor, float scale);
void XenoActorEnableChannelB(struct XenoActor *actor);
int XenoActorSetSelector(struct XenoActor *actor, int arg);

/* Sets the unit's actor up for the phase: unless its flag word has bit 0x200, it is set to scale 7.0 and
 * updated, then the phase call returns the XenoActorSetSelector result. */
int unitSetupPhaseActor(BattleUnit *battleUnit, int selector)
{
    struct XenoActor *actor;

    actor = battleUnit->motionActor;
    if ((actor->resetFlags & 0x200) == 0) {
        XenoActorSetChannelValueB(actor, 7.0f);
        XenoActorEnableChannelB(actor);
    }
    return XenoActorSetSelector(actor, selector);
}

/* Sets the unit and its child actors to mode slot 1: the unit to slot 0, child i to slot i + 1. */
void unitStartDeadMotion(BattleUnit *battleUnit) {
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
                actor->drawFlags &= ~ACTOR_STATE_HIDDEN;
            }
            actor->resetFlags |= 2;
            XenoActorSetModeInSlot(actor, 1, i + 1);
        }
    }
}

void unitClearSlotCounters(BattleUnit *battleUnit) {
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

void unitSetSlotMode(BattleUnit *battleUnit, s32 slotNumber) {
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

s32 unitIsActorDone(BattleUnit *battleUnit) {
    return XenoActorIsDone(battleUnit->motionActor);
}

void unitRefreshPhase(BattleUnit *battleUnit)
{
    s32 key;
    s32 command;
    s32 value;

    if (battleUnit->stats->hp == 0) {
        if ((u32) (unitActorKeyNext(battleUnit) - 0x1C) < 0xA) {
            unitSetMotionPhase(battleUnit, 0x13);
        }
        return;
    }
    key = battleUnit->stats->lookupKey;
    if (unitIsBroken(battleUnit) != 0) {
        command = 3;
        value = 5;
    } else if (unitIsAtQuarter(battleUnit) != 0 && (battleUnit->stats->lookupKey < BATTLE_UNIT_COUNT || (u32) (key - 0x98) < 0x23)) {
        command = 2;
        value = 5;
    } else {
        command = 1;
        value = 0;
    }
    unitSetMotionPhase(battleUnit, command);
    unitSetupPhaseActor(battleUnit, value);
}

void unitSetModeMotion(BattleUnit *battleUnit, CombatCommand *command, s32 mode, s32 flag)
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
