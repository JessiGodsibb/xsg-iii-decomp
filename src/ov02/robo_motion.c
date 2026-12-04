/*
 * OV02 original TU 74: 0x00aa52f8..0x00aa6348 (11 functions)
 */
#include "common.h"
#include "ov02/robo.h"
#include "ov02/robo_motion.h"
#include "ov02/robo_battle.h"
#include "main/assert_fail.h"
#include "main/xenoActor.h"
#include "main/xgl_matrix_stack.h"
#include "main/xeno_actor_motion.h"

typedef int s32;

extern const char gStatusBitsAssertFile[];
extern const char gStatusBitsAssertMessage[];
s32 battleActorStartMotionLoop(BattleActor *actor, s32 mode, float channelValue, const char *callerFile,
                               int callerLine);

/* The actor's motion actor, or 0 without a unit. */
static inline XenoActor *battleActorMotionActor(BattleActor *actor)
{
  return actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0;
}

/* When the current motion is done, does what endAction says: hold, change to chainMotion, or restart the motion. */
void battleActorHandleMotionEnd(BattleActor *actor)
{
  int slotStartFrame;
  int slotEndFrame;
  float doneFrame;

  XenoActorGetSlotRange(battleActorMotionActor(actor), battleActorMotionActor(actor)->currentMotionTable,
                        battleActorMotionActor(actor)->currentMotionSlot, &slotStartFrame, &slotEndFrame);
  doneFrame = (float)(slotEndFrame - actor->motionEndMargin);
  if (doneFrame <= battleActorMotionActor(actor)->frame || XenoActorIsDone(battleActorMotionActor(actor)))
  {
    if (actor->endAction & BATTLE_MOTION_END_HOLD)
    {
      unitSetStatusBits(actor, 1);
      actor->motionEnded = 1;
    }
    else if (actor->endAction & BATTLE_MOTION_END_CHAIN)
    {
      battleActorStateSet(actor, actor->chainMotion, 0, 0);
      actor->chainMotion = 0;
      actor->motionEnded = 1;
    }
    else
    {
      battleActorStartMotionLoop(actor, battleActorMotionActor(actor)->currentMotionSlot, 0.0f, gStatusBitsAssertFile,
                                 0x59);
      actor->motionEnded = 0;
    }
  }
}

/* Clears the bits of mask in the motion actor's resetFlags and in the resetFlags of every weapon in members. */
void unitClearStatusBits(BattleActor *actor, s32 mask)
{
  s32 memberIndex;
  XenoActor **memberSlot;
  BattleUnitSide *motionUnit;
  XenoActor *member;
  XenoActor *motionActorCopy;
  XenoActor *motionActor;
  if (actor == 0 || (motionUnit = actor->battleUnit) == 0 || (motionUnit->motionActor) == 0)
  {
    assertFailed(gStatusBitsAssertMessage, gStatusBitsAssertFile, 0x64);
  }
  motionActor = 0;
  if (actor->battleUnit != 0)
  {
    motionActor = actor->battleUnit->motionActor;
  }
  motionActorCopy = 0;
  if (actor->battleUnit != 0)
  {
    motionActorCopy = actor->battleUnit->motionActor;
  }
  memberSlot = actor->members;
  motionActor->resetFlags = motionActorCopy->resetFlags & mask;
  for (memberIndex = 0; memberIndex < WPN_EQU_MAX; memberIndex++)
  {
    member = *memberSlot;
    memberSlot = memberSlot + 1;
    if (member != 0)
    {
      member->resetFlags &= mask;
    }
  }

}

/* Sets the bits of mask in the motion actor's resetFlags and in the resetFlags of every weapon in members. */
void unitSetStatusBits(BattleActor *actor, s32 mask)
{
  s32 memberIndex;
  XenoActor **memberSlot;
  BattleUnitSide *motionUnit;
  XenoActor *member;
  XenoActor *motionActorCopy;
  XenoActor *motionActor;
  if (actor == 0 || (motionUnit = actor->battleUnit) == 0 || (motionUnit->motionActor) == 0)
  {
    assertFailed(gStatusBitsAssertMessage, gStatusBitsAssertFile, 0x73);
  }
  motionActor = 0;
  if (actor->battleUnit != 0)
  {
    motionActor = actor->battleUnit->motionActor;
  }
  motionActorCopy = 0;
  if (actor->battleUnit != 0)
  {
    motionActorCopy = actor->battleUnit->motionActor;
  }
  memberSlot = actor->members;
  motionActor->resetFlags = motionActorCopy->resetFlags | mask;
  for (memberIndex = 0; memberIndex < WPN_EQU_MAX; memberIndex++)
  {
    member = *memberSlot;
    memberSlot = memberSlot + 1;
    if (member != 0)
    {
      member->resetFlags |= mask;
    }
  }

}

extern const char gRactorNullAssert[];                   /* "RACTOR(pRobo)" */
extern const char gCallerLocationFormat[];                   /* "%s:%d" */
extern const char gStatusBitsXhrAssert[];
extern const char gStatusBitsXhrAssertFormat[];
extern const char gStatusBitsWeaponXhrAssert[];
extern const char gStatusBitsWeaponXhrAssertFormat[];
extern const char gStatusBitsXapAssert[];
extern const char gStatusBitsXapAssertFormat[];

/* Starts the motion on the actor's motion actor and on those weapons in members that have
 * rsrc[XAct_Rsrc_XAP], then sets the end action and the chain motion. The float must be the third parameter: with it
 * last the wrappers below swap two saved registers (12 words). Codegen device: motionEndMargin is cleared before
 * motionEnded; the other order differed by 2 words. */
s32 battleActorStartMotion(BattleActor *actor, s32 mode, float channelValue, s32 chainMotion, s32 endAction,
                           const char *callerFile, int callerLine)
{
  int memberIndex;

  if (actor->battleUnit == 0 || actor->battleUnit->motionActor == 0)
  {
    func_001936A8(gRactorNullAssert, gStatusBitsAssertFile, 0x82, gCallerLocationFormat, callerFile, callerLine);
  }
  unitClearStatusBits(actor, -2);
  unitSetStatusBits(actor, 2);
  if (battleActorMotionActor(actor)->rsrc[XAct_Rsrc_XHR] == 0)
  {
    func_001936A8(gStatusBitsXhrAssert, gStatusBitsAssertFile, 0x8C, gStatusBitsXhrAssertFormat,
                  roboBattleUnitSlot(actor), actor->battleKey, actor->messageParam);
  }
  XenoActorSetChannelValue(battleActorMotionActor(actor), channelValue);
  XenoActorEnableChannel(battleActorMotionActor(actor));
  XenoActorSetMode(battleActorMotionActor(actor), mode);
  for (memberIndex = 0; memberIndex < WPN_EQU_MAX; memberIndex++)
  {
    if (actor->members[memberIndex] != 0 && actor->members[memberIndex]->rsrc[XAct_Rsrc_XAP] != 0)
    {
      if (actor->members[memberIndex]->rsrc[XAct_Rsrc_XHR] == 0)
      {
        func_001936A8(gStatusBitsWeaponXhrAssert, gStatusBitsAssertFile, 0x94, gStatusBitsWeaponXhrAssertFormat,
                      roboBattleUnitSlot(actor), actor->battleKey, actor->messageParam);
      }
      XenoActorSetMode(actor->members[memberIndex], mode);
    }
  }
  actor->endAction = endAction;
  actor->chainMotion = chainMotion;
  actor->motionEndMargin = 0;
  actor->motionEnded = 0;
  return 1;
}

/* Sets the channel value and enables the channels of the motion actor and of the weapon in members[3], then ends the
 * motion as HOLD. Codegen device: the store order (motionEnded, motionEndMargin, chainMotion, then endAction) is the one that
 * matches; the plain order (endAction first) differed by 2 rows. */
void battleActorStartExtMotion(BattleActor *actor, const char *callerFile, int callerLine, float channelValue)
{
  XenoActor *weapon;

  if (actor->battleUnit == 0 || actor->battleUnit->motionActor == 0)
  {
    func_001936A8(gRactorNullAssert, gStatusBitsAssertFile, 0xA9, gCallerLocationFormat, callerFile, callerLine);
  }
  unitClearStatusBits(actor, -2);
  unitSetStatusBits(actor, 2);
  if (battleActorMotionActor(actor)->rsrc[XAct_Rsrc_XHR] == 0)
  {
    func_001936A8(gStatusBitsXhrAssert, gStatusBitsAssertFile, 0xB3, gStatusBitsXhrAssertFormat,
                  roboBattleUnitSlot(actor), actor->battleKey, actor->messageParam);
  }
  if (battleActorMotionActor(actor)->rsrc[XAct_Rsrc_5] == 0)
  {
    func_001936A8(gStatusBitsXapAssert, gStatusBitsAssertFile, 0xB4, gStatusBitsXapAssertFormat, actor->battleKey,
                  actor->messageParam);
  }
  XenoActorSetChannelValue(battleActorMotionActor(actor), channelValue);
  XenoActorEnableChannel(battleActorMotionActor(actor));
  XenoActorSetModeInSlot(battleActorMotionActor(actor), 1, 0);
  weapon = actor->members[3];
  if (weapon != 0 && weapon->rsrc[XAct_Rsrc_5] != 0)
  {
    XenoActorSetModeInSlot(weapon, 1, 4);
  }
  actor->motionEnded = 0;
  actor->motionEndMargin = 0;
  actor->chainMotion = 0;
  actor->endAction = BATTLE_MOTION_END_HOLD;
}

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

INCLUDE_ASM("asm/nonmatchings/ov02/robo_motion", battleActorStateSet);

/* Resets the move script player, clears the state event flag and sets the target the actor moves to. */
void battleActorStateReset(BattleActor *actor, const Vector4 *stateTarget)
{
  moveScriptPlayerReset(&actor->moveScript);
  actor->stateEventSpawned = 0;
  actor->stateTarget = stateTarget;
  actor->facesScriptTarget = 0;
}

extern int gMoveScriptActorStates[]; /* the actor state for each motion script motion, 0 for none */

/* Runs the actor's move script: moves and turns the actor by it, changes the actor state with the script's motion and
 * ends states 6..12 when the script has finished; while facesScriptTarget is set, keeps the actor facing the script's target.
 * Codegen device: the two nested ifs on actorState; one && of the two bounds is merged into a single compare (11 words). */
void battleActorUpdateMoveScript(BattleActor *actor)
{
  MoveScriptPlayer *player = &actor->moveScript;
  Vector4 scriptPosition;
  Vector4 lookRotation;
  int motionIndex;
  int scriptState;

  if (actor->battleUnit != 0 && actor->battleUnit->motionActor != 0)
  {
    if (moveScriptIsEnable(player) != 0 && actor->stateTarget != 0)
    {
      if (func_00A9EF60(player, &scriptPosition) != 0)
      {
        battleActorSetPosition(actor, &scriptPosition);
      }
      moveScriptUpdateVectors(player, &actor->position, &actor->rotation, actor->stateTarget);
      if (func_00A9F190(player, &scriptPosition) != 0)
      {
        scriptPosition.x = actor->rotation.x;
        battleActorSetRotation(actor, &scriptPosition);
      }
      if (moveScriptIsFinished(player) != 0)
      {
        if ((unsigned int)actor->actorState < 13)
        {
          if ((unsigned int)actor->actorState >= 6)
          {
            battleActorStateSet(actor, 2, 0, 0);
          }
        }
      }
      else if (moveScriptIsAttackEnded(player) == 0 && func_00A9F4F0(player, &motionIndex) != 0)
      {
        scriptState = gMoveScriptActorStates[motionIndex];
        if (scriptState != 0 && actor->actorState != scriptState)
        {
          if (actor->stateEventSpawned == 0 && scriptState < 13 && scriptState >= 7)
          {
            battleActorSoundStart(actor, 0x11);
            battleActorSpawnEvent(actor, actor, ROBO_ACTOR_STATS(actor)->sequenceIndex, 9);
            actor->stateEventSpawned = 1;
          }
          battleActorStateSet(actor, scriptState, 0, 0);
        }
      }
    }
    if (actor->facesScriptTarget != 0 && moveScriptIsEnable(player) != 0)
    {
      xglVectorLookRotation(&lookRotation, &actor->position, &actor->moveScript.targetPosition);
      lookRotation.y = actor->rotation.y;
      lookRotation.z = 0.0f;
      battleActorSetRotation(actor, &lookRotation);
    }
  }
}
