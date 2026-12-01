/*
 * OV02 original TU 74: 0x00aa52f8..0x00aa6348 (11 functions)
 */
#include "common.h"
#include "ov02/tu071.h"

INCLUDE_ASM("asm/nonmatchings/ov02/tu074", battleActorHandleMotionEnd);

typedef int s32;

extern const char gStatusBitsAssertFile[];
extern const char gStatusBitsAssertMessage[];
void assertFailed(const char *message, const char *file, int line);

void unitClearStatusBits(BattleActor *actor, s32 mask)
{
  s32 memberIndex;
  XenoActor **memberSlot;
  BattleUnitSide *sideUnit;
  XenoActor *member;
  XenoActor *ownerCopy;
  XenoActor *owner;
  if (actor == 0 || (sideUnit = actor->battleUnit) == 0 || (sideUnit->motionActor) == 0)
  {
    assertFailed(gStatusBitsAssertMessage, gStatusBitsAssertFile, 0x64);
  }
  owner = 0;
  if (actor->battleUnit != 0)
  {
    owner = actor->battleUnit->motionActor;
  }
  ownerCopy = 0;
  if (actor->battleUnit != 0)
  {
    ownerCopy = actor->battleUnit->motionActor;
  }
  memberSlot = actor->members;
  owner->resetFlags = ownerCopy->resetFlags & mask;
  for (memberIndex = 0; memberIndex < 4; memberIndex++)
  {
    member = *memberSlot;
    memberSlot = memberSlot + 1;
    if (member != 0)
    {
      member->resetFlags &= mask;
    }
  }

}

void unitSetStatusBits(BattleActor *actor, s32 mask)
{
  s32 memberIndex;
  XenoActor **memberSlot;
  BattleUnitSide *sideUnit;
  XenoActor *member;
  XenoActor *ownerCopy;
  XenoActor *owner;
  if (actor == 0 || (sideUnit = actor->battleUnit) == 0 || (sideUnit->motionActor) == 0)
  {
    assertFailed(gStatusBitsAssertMessage, gStatusBitsAssertFile, 0x73);
  }
  owner = 0;
  if (actor->battleUnit != 0)
  {
    owner = actor->battleUnit->motionActor;
  }
  ownerCopy = 0;
  if (actor->battleUnit != 0)
  {
    ownerCopy = actor->battleUnit->motionActor;
  }
  memberSlot = actor->members;
  owner->resetFlags = ownerCopy->resetFlags | mask;
  for (memberIndex = 0; memberIndex < 4; memberIndex++)
  {
    member = *memberSlot;
    memberSlot = memberSlot + 1;
    if (member != 0)
    {
      member->resetFlags |= mask;
    }
  }

}

INCLUDE_ASM("asm/nonmatchings/ov02/tu074", battleActorStartMotion);

INCLUDE_ASM("asm/nonmatchings/ov02/tu074", battleActorStartExtMotion);

void func_001936A8(const char *condition, const char *file, int line, const char *format, ...);
extern const char gRactorNullAssert[];                   /* "RACTOR(pRobo)" */
extern const char gCallerLocationFormat[];                   /* "%s:%d" */
/* battleActorStartMotion's endAction: what battleActorHandleMotionEnd does when the motion is done. */
#define BATTLE_MOTION_END_LOOP 0        /* restarts it */
#define BATTLE_MOTION_END_HOLD 1        /* holds it (status bit 1) */
#define BATTLE_MOTION_END_CHAIN 2       /* changes to chainMotion */

/* The float must be the third parameter: with it last the wrappers below swap two saved registers (12 words). */
s32 battleActorStartMotion(BattleActor *actor, s32 mode, float channelValue, s32 chainMotion, s32 endAction,
                  const char *callerFile, int callerLine);

/* The three wrappers differ in endAction (stored at BattleActor +0xC8; chainMotion at +0xD4). */
s32 battleActorStartMotionLoop(BattleActor *actor, s32 mode, float channelValue, const char *callerFile, int callerLine)
{
  if (actor->battleUnit == 0 || actor->battleUnit->motionActor == 0)
  {
    func_001936A8(gRactorNullAssert, gStatusBitsAssertFile, 0xCA, gCallerLocationFormat, callerFile, callerLine);
  }
  return battleActorStartMotion(actor, mode, channelValue, 0, BATTLE_MOTION_END_LOOP, callerFile, callerLine);
}

s32 battleActorStartMotionHold(BattleActor *actor, s32 mode, float channelValue, const char *callerFile, int callerLine)
{
  if (actor->battleUnit == 0 || actor->battleUnit->motionActor == 0)
  {
    func_001936A8(gRactorNullAssert, gStatusBitsAssertFile, 0xD2, gCallerLocationFormat, callerFile, callerLine);
  }
  return battleActorStartMotion(actor, mode, channelValue, 0, BATTLE_MOTION_END_HOLD, callerFile, callerLine);
}

s32 battleActorStartMotionChain(BattleActor *actor, s32 mode, float channelValue, s32 chainMotion, const char *callerFile,
                                int callerLine)
{
  if (actor->battleUnit == 0 || actor->battleUnit->motionActor == 0)
  {
    func_001936A8(gRactorNullAssert, gStatusBitsAssertFile, 0xDA, gCallerLocationFormat, callerFile, callerLine);
  }
  return battleActorStartMotion(actor, mode, channelValue, chainMotion, BATTLE_MOTION_END_CHAIN, callerFile, callerLine);
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu074", func_00AA5B20);

void battleActorStateReset(BattleActor *actor, const Vector4 *stateTarget)
{
  moveScriptPlayerReset(&actor->moveScript);
  actor->unk_220 = 0;
  actor->stateTarget = stateTarget;
  actor->unk_224 = 0;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu074", battleActorUpdateMoveScript);
