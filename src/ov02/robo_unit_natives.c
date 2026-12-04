/*
 * Original TU 93: 0x00ab2f40..0x00ab3200 (8 functions)
 */
#include "common.h"
#include "shared.h"
#include "main/battle_shared.h"
#include "ov02/robo.h"
#include "ov02/robo_map.h"
#include "ov02/robo_battle.h"

typedef int s32;
typedef float f32;
typedef unsigned char u8;

BattleActor *roboCurrentBattleUnitGet(s32 unitId);
void func_00AADDA0(void *battleUnit, s32 unitSetting);
s32 vmArgGet(s32 thread, s32 argIndex);

/* VM native: sets value on the battle unit named by the first argument. */
s32 roboUnitSetValue(s32 thread) {
    BattleActor *battleUnit;
    s32 unitId;
    s32 unitSetting;

    unitId = vmArgGet(thread, 1);
    battleUnit = roboCurrentBattleUnitGet(unitId);
    unitSetting = vmArgGet(thread, 2);
    func_00AADDA0(battleUnit, unitSetting);
    return 1;
}

/* The current thread slot of gSbThreadBlock, or -1 when the slot is not saved. */
s32 roboSavedThreadSlotGet(void) {
    if (!(gSbThreadBlock.threadFlags & SB_THREAD_SLOT_SAVED)) {
        return -1;
    }
    return gSbThreadBlock.currentThreadSlot;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_unit_natives", func_00AB2FC0);

void seVoiceSetCurrent(s32 newValue);

/* Clears the current se voice. */
void roboSeVoiceCurrentClear(void) {
    seVoiceSetCurrent(0);
}

void actorSetRotationXY(RoboBattleState *battleState, f32 rotationX, f32 rotationY);

/* VM native: sets the robo rotation (yaw, pitch) from two arguments given in hundredths of a degree. */
void roboSetAngles(s32 thread) {
    f32 yawArg;
    f32 pitchArg;
    float unitsPerDegree;
    RoboBattleState *battleState;

    yawArg = vmArgGet(thread, 1);
    pitchArg = vmArgGet(thread, 2);
    unitsPerDegree = 100.0f;
    battleState = roboBattleStateBlockGet();
    actorSetRotationXY(battleState, ((yawArg / unitsPerDegree) / 180.0f) * PI_F, ((pitchArg / 100.0f) / 180.0f) * PI_F);
}

void roboOrderSetCurrentUnit();

/* VM native: selects the unit named by the first argument as the current order unit. */
void roboVmSelectOrderUnit(s32 thread) {
    s32 unitId;

    unitId = vmArgGet(thread, 1);
    roboOrderSetCurrentUnit(unitId);
}

s32 roboActorIsSettled();

/* VM native: 1 when the unit named by the first argument is active, else 0. */
s32 roboUnitIsActive(s32 thread) {
    s32 unitId;
    BattleActor *battleUnit;

    unitId = vmArgGet(thread, 1);
    battleUnit = roboCurrentBattleUnitGet(unitId);
    return roboActorIsSettled(battleUnit) != 0;
}

/* VM native: sets the ratio of the unit named by the first argument from a percent (second argument). */
s32 roboUnitSetRatio(s32 thread) {
    f32 ratio;
    s32 unitId;
    s32 percent;
    BattleActor *actor;

    unitId = vmArgGet(thread, 1);
    percent = vmArgGet(thread, 2);
    actor = roboCurrentBattleUnitGet(unitId);
    if (battleActorHasUnitHandle(actor) != 0) {
        ratio = percent / 100.0f;
        actor->ratioShadow = ratio;
        actor->ratio = ratio;
    }
    return 1;
}
