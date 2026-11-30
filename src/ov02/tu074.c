/*
 * OV02 original TU 74: 0x00aa52f8..0x00aa6348 (11 functions)
 */
#include "common.h"
#include "ov02/tu071.h"

INCLUDE_ASM("asm/nonmatchings/ov02/tu074", func_00AA52F8);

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

INCLUDE_ASM("asm/nonmatchings/ov02/tu074", func_00AA5598);

INCLUDE_ASM("asm/nonmatchings/ov02/tu074", func_00AA5788);

INCLUDE_ASM("asm/nonmatchings/ov02/tu074", func_00AA5918);

INCLUDE_ASM("asm/nonmatchings/ov02/tu074", func_00AA59C0);

INCLUDE_ASM("asm/nonmatchings/ov02/tu074", func_00AA5A68);

INCLUDE_ASM("asm/nonmatchings/ov02/tu074", func_00AA5B20);

s32 soundRecordReset(void *);

void battleActorStateReset(BattleActor *actor, s32 actorStateValue)
{
  soundRecordReset(actor->stateBlock);
  actor->unk_220 = 0;
  actor->stateValue = actorStateValue;
  actor->unk_224 = 0;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu074", func_00AA6148);
