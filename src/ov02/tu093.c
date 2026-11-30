/*
 * OV02 original TU 93: 0x00ab2f40..0x00ab3200 (8 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/tu071.h"
#include "ov02/tu083.h"

typedef int s32;
typedef float f32;
typedef unsigned char u8;

BattleActor *roboCurrentBattleUnitGet(s32 unitId);
void func_00AADDA0(void *battleUnit, s32 value);
s32 vmArgGet();

s32 roboUnitSetValue(s32 vm) {
    BattleActor *battleUnit;
    s32 unit_id;
    s32 value;

    unit_id = vmArgGet(vm, 1);
    battleUnit = roboCurrentBattleUnitGet(unit_id);
    value = vmArgGet(vm, 2);
    func_00AADDA0(battleUnit, value);
    return 1;
}

s32 roboSavedThreadSlotGet(void)
{
  if (!(gSbThreadBlock.threadFlags & SB_THREAD_SLOT_SAVED))
  {
    return -1;
  }
  return gSbThreadBlock.currentThreadSlot;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu093", func_00AB2FC0);

void seVoiceSetCurrent(s32 newValue);

void roboSeVoiceCurrentClear(void) {
    seVoiceSetCurrent(0);
}

RoboBattleState *roboBattleStateBlockGet(void);
void actorSetRotationXY(RoboBattleState *state, f32 rotationX, f32 rotationY);

void roboSetAngles(s32 vm)
{
  f32 yaw_degrees;
  f32 pitch_degrees;
  float scale;
  RoboBattleState *state;
  yaw_degrees = vmArgGet(vm, 1);
  pitch_degrees = vmArgGet(vm, 2);
  scale = 100.0f;
  state = roboBattleStateBlockGet();
  actorSetRotationXY(state, ((yaw_degrees / scale) / 180.0f) * 3.1415927f, ((pitch_degrees / 100.0f) / 180.0f) * 3.1415927f);
}

void roboOrderSetCurrentUnit();

void roboVmSelectOrderUnit(s32 vm) {
    s32 unit_id;
    unit_id = vmArgGet(vm, 1);
    roboOrderSetCurrentUnit(unit_id);
}

s32 func_00AA6F08();

s32 roboUnitIsActive(s32 vm) {
    s32 unit_id;
    BattleActor *battleUnit;
    unit_id = vmArgGet(vm, 1);
    battleUnit = roboCurrentBattleUnitGet(unit_id);
    return func_00AA6F08(battleUnit) != 0;
}

s32 battleActorHasUnitHandle();

s32 roboUnitSetRatio(s32 vm) {
    f32 level;
    s32 unit_id;
    s32 percent;
    BattleActor *actor;

    unit_id = vmArgGet(vm, 1);
    percent = vmArgGet(vm, 2);
    actor = roboCurrentBattleUnitGet(unit_id);
    if (battleActorHasUnitHandle(actor) != 0) {
        level = percent / 100.0f;
        actor->ratioShadow = level;
        actor->ratio = level;
    }
    return 1;
}
