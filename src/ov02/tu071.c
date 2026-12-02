/*
 * OV02 original TU 71: 0x00aa2268..0x00aa4a50 (50 functions)
 */
#include "common.h"
#include "quadword.h"
#include "shared.h"
#include "main/assert_fail.h"
#include "main/runtime.h"
#include "main/game_over_059.h"
#include "main/xgl_camera.h"
#include "ov02/tu071.h"
#include "ov02/tu003.h"
#include "ov02/tu074.h"
#include "ov02/tu081.h"
#include "ov02/robo_battle.h"
#include "ov02/robo_battle_table.h"
#include "ov02/tu061.h"
#include "main/xc_decode.h"
#include "main/tu118.h"
#include "vu0_macro.h"
#include "ov02/boost_gauge.h"
#include "ov02/tu050.h"
#include "ov02/unit_side_table.h"
#include "ov02/unit_tbl.h"
#include "ov02/calc.h"
#include "ov02/tu048.h"
#include "ov02/tu085.h"
#include "ov02/tu089.h"
#include "ov02/tu090.h"
#include "main/xgl_matrix_stack.h"
#include "main/xeno_actor_motion.h"
#include "ov02/tu009.h"
#include "ov02/robo_deadseq.h"
#include "ov02/robo_param.h"

typedef signed char s8;
typedef int s32;
typedef short s16;
typedef long long s64;
typedef unsigned long long u64;
typedef unsigned int u32;
typedef float f32;
typedef unsigned char u8;

s32 battleActorHasUnitHandle(BattleActor *actor) {
    s32 hasUnitActor;
    BattleUnitSide *unitSide;

    hasUnitActor = 0;
    if (actor != 0) {
        unitSide = actor->battleUnit;
        if (unitSide != 0) {
            hasUnitActor = unitSide->motionActor != 0;
        }
    }
    return hasUnitActor;
}

extern const char gBattleSourceFile[];

s32 battleSlotHasUnitHandle(s32 battleSlotIndex) {
    /* One combined guard: an early return for -1 followed by returning the comparison differs by 7 words, nested ifs by 1. */
    if (battleSlotIndex == -1 || battleActorHasUnitHandle(roboBattleUnitGet(battleSlotIndex, gBattleSourceFile, 0x31)) == 0) {
        return 0;
    }
    return 1;
}

extern const char gBattleBicInfoAssert[];  /* "pBICInfo" */
extern const char gBattleBicIndexAssertFormat[];  /* the assert's format: the BIC key */

/* Initialises the battle actor of the given key from its table entry. */
void battleActorInit(BattleActor *actor, s32 battleKey) {
    GameOverTableEntry *entry;

    entry = func_001B5C68(battleKey);
    if (entry == 0) {
        func_001936A8(gBattleBicInfoAssert, gBattleSourceFile, 0x3F, gBattleBicIndexAssertFormat, battleKey);
    }
    memset(actor, 0, sizeof(BattleActor));
    actor->battle_key = battleKey;
    actor->entryKey = entry->key;
    actor->secondRecordKey = entry->secondRecordKey;
    actor->messageParam = battleKeyNameGet(battleKey);
    actor->gauge = 1;
    queueReset(actor);
    actor->actorState = 0;
    actor->endAction = 0;
    actor->motionEndMargin = 0;
    actor->chainMotion = 0;
    actor->motionEnded = 1;
    QuadwordCopy(&actor->position, &gDefaultSpringOffset);
    QuadwordCopy(&actor->targetPosition, &gDefaultSpringOffset);
    QuadwordCopy(&actor->homePosition, &gDefaultSpringOffset);
    QuadwordCopy(&actor->rotation, &gDefaultSpringOffset);
    QuadwordCopy(&actor->targetRotation, &gDefaultSpringOffset);
    QuadwordCopy(&actor->homeRotation.vector, &gDefaultSpringOffset);
    actor->ratioShadow = 1.0f;
    actor->ratio = 1.0f;
    actor->distanceMargin = 15.0f;
    actor->updateFrameCount = 1;
    actor->unitIndex = 0;
    actor->actorFlags = 1;
    roboDeadseqSetFirstMotion(actor);
    vectorRowsZero(&actor->vectorRows);
}

/* Callees defined further down this file. */
void battleActorReleaseWeapon(BattleActor *actor, s32 index);
void battleActorReleaseUnit(BattleActor *actor);
void battleActorDetachUnitSide(BattleActor *actor);

void battleActorRemove(BattleActor *actor, s32 flag) {
    s32 slot;
    s32 i;
    BattleActor *unit;
    BattleStats *stats;

    if (battleActorHasUnitHandle(actor) == 0) {
        return;
    }
    roboActorModeEnd(actor);
    battleActorHide(actor);
    for (i = 0; i < WPN_EQU_MAX; i++) {
        battleActorReleaseWeapon(actor, i);
    }
    battleActorReleaseUnit(actor);
    if (flag != 0) {
        actor->actorFlags |= 0x400;
        if (actor->active != 0) {
            slot = roboBattleUnitSlot(actor) + 1;
            for (i = 0; i < ROBO_BATTLE_PLAYER_COUNT; i++) {
                if (slot >= ROBO_BATTLE_PLAYER_COUNT) {
                    slot -= ROBO_BATTLE_PLAYER_COUNT;
                }
                unit = roboBattleUnitGet(slot, gBattleSourceFile, 0x9B);
                if (battleActorHasUnitHandle(unit) != 0) {
                    stats = ROBO_ACTOR_STATS(unit);
                    if (stats->hp > 0) {
                        roboParamSetActive(unit, 1);
                        break;
                    }
                }
            }
        }
    }
    roboParamSetActive(actor, 0);
    battleActorDetachUnitSide(actor);
}

extern const char gBattleAssertUnitSideNull[];
extern const char gBattleAssertEntryNull[];
s32 roboActorModeClear(void *, void *);

void battleActorAttachUnitSide(BattleActor *actor) {
    BattleStats *entryForKey;
    BattleStats *acquiredEntry;
    BattleUnitSide *unitSide;
    BattleStats *resetBattleEntry;

    unitSide = unitSideClaim();
    actor->battleUnit = unitSide;
    if (unitSide == 0) {
        assertFailed(gBattleAssertUnitSideNull, gBattleSourceFile, 0xB5);
    }
    unitSide->targetingFlags = 0;
    commandQueueInit(&unitSide->commandQueue, unitSide->commandQueueStorage, 0x20);
    entryForKey = battleEntryFindByKey(actor->battle_key);
    acquiredEntry = battleEntryAcquire(actor->battleUnit, actor->battle_key);
    actor->battleUnit->stats = acquiredEntry;
    if (acquiredEntry == 0) {
        assertFailed(gBattleAssertEntryNull, gBattleSourceFile, 0xBD);
    }
    if (entryForKey == 0) {
        unitSideInitEntry(actor->battleUnit, actor->battle_key);
    }
    ROBO_ACTOR_STATS(actor)->waitWeight = 1;
    resetBattleEntry = ROBO_ACTOR_STATS(actor);
    resetBattleEntry->soundSlot = -1;
    roboActorModeClear(actor, resetBattleEntry);
}

void battleActorDetachUnitSide(BattleActor *actor) {
    battleActorApplyPendingHalfTurn(actor);
    if (roboCurrentIsEnemy(actor) != 0) {
        battleEntryRelease(actor->battleUnit);
    }
    unitSideRelease(actor->battleUnit);
    actor->battleUnit = 0;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu071", func_00AA2698);

void XenoActorRelease(struct XenoActor *);
s32 func_00AB1880(s32);

void battleActorReleaseUnit(BattleActor *actor) {
    s32 releasedSefHandle;
    struct XenoActor *unitActor;
    BattleUnitSide *unitSide;

    if (roboCurrentIsPlayer(actor) != 0) {
        unitSoundSlotRelease(actor->battleUnit);
    }
    unitTblRemove(actor->battleUnit);
    releasedSefHandle = actor->unitSefHandle;
    if (releasedSefHandle != 0) {
        func_00AB1880(releasedSefHandle);
        actor->unitSefHandle = 0;
    }
    unitSide = actor->battleUnit;
    if (unitSide != 0) {
        unitActor = unitSide->motionActor;
        if (unitActor != 0) {
            XenoActorRelease(unitActor);
            actor->battleUnit->motionActor = 0;
        }
    }
    actor->actorFlags &= ~2;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu071", func_00AA2A30);

void func_00AA2D88(BattleActor *actor) {
    roboDeadseqSetFirstMotion(actor);
    vectorRowsZero(&actor->vectorRows);
    roboActorModeEnd(actor);
    queueClearCommands(actor);
    actor->updateFrameCount = 1;
    actor->ratioShadow = 1.0f;
    actor->ratio = 1.0f;
    battleActorStateSet(actor, 1, 0, 0);
    battleActorRequestSlotState(actor);
}

extern const char gBattleStatusSetArgument[];
extern const char gBattleStatusClearArgument[];
s64 sefActorFlagsGet(struct XenoActor *);
s32 unitClearStatusBits(void *, s32);

void battleActorApplyEntryFlags(BattleActor *actor)
{
  struct XenoActor *unitActor;
  u64 unitSefFlags;
  BattleUnitSide *unitSide;
  BattleUnitSide *unitSideAgain;
  unitSide = actor->battleUnit;
  unitActor = 0;
  if (unitSide != 0)
  {
    unitActor = unitSide->motionActor;
  }
  unitSefFlags = ((u64) (sefActorFlagsGet(unitActor) << 0x20)) >> 0x20;
  unitSideAgain = actor->battleUnit;
  if ((unitSideAgain != 0) && (unitSideAgain->motionActor != 0))
  {
    if (unitSefFlags & 0x10)
    {
      unitSetStatusBits(actor, 1);
      func_001936F0(gBattleSourceFile, 0x1D7, gBattleStatusSetArgument, actor->messageParam);
    }
    if (unitSefFlags & 8)
    {
      unitClearStatusBits(actor, -2);
      func_001936F0(gBattleSourceFile, 0x1DB, gBattleStatusClearArgument, actor->messageParam);
    }
    if (unitSefFlags & 0x10000000)
    {
      actor->unk_230[0] = 1;
    }
  }
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu071", func_00AA2EC8);

void battleActorRunCallback(BattleActor *actor) {
    if (actor->battleUnit != 0 && actor->battleUnit->motionActor != 0) {
        actor->callback(actor);
    }
}

void roboBattleUnitRegister(void *battleUnit);

void func_00AA3380(BattleActor *actor)
{
    if ((actor->actorFlags & 0x800) != 0) {
        battleActorRemove(actor, 1);
        roboBattleUnitRegister(actor);
        actor->actorFlags &= ~0x800;
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu071", func_00AA33D0);

extern const char gBattleActorLabelFormat[];
extern char gBattleMoviePlayer[];
char *battleActorPlayMovie(BattleActor *actor) {
    s32 movieId;
    movieId = roboBattleUnitSlot(actor);
    sprintf(gBattleMoviePlayer, gBattleActorLabelFormat, movieId, actor->battle_key);
    return gBattleMoviePlayer;
}

s32 XenoActorSetFirstWord(struct XenoActor *, s32);

void battleActorRequestSlotState(BattleActor *actor) {
    struct XenoActor *unitActor;
    BattleUnitSide *unitSide;

    unitSide = actor->battleUnit;
    unitActor = 0;
    if (unitSide != 0) {
        unitActor = unitSide->motionActor;
    }
    XenoActorSetFirstWord(unitActor, 0x1E);
}

void battleActorSetPosition(BattleActor *actor, const Vector4 *src) {
    QuadwordCopy(&actor->position, src);
    QuadwordCopy(&actor->targetPosition, src);
}

void battleActorSetTargetPosition(BattleActor *actor, const Vector4 *src) {
    QuadwordCopy(&actor->targetPosition, src);
}

void battleActorSetRotation(BattleActor *actor, const Vector4 *src) {
    QuadwordCopy(&actor->rotation, src);
    QuadwordCopy(&actor->targetRotation, src);
}

void battleActorSetTargetRotation(BattleActor *actor, const Vector4 *src) {
    QuadwordCopy(&actor->targetRotation, src);
}

void xglVectorLength(float *length, const Vector4 *vector);

void battleActorFaceTargetUnit(BattleActor *actor, s32 startFlag)
{
    Vector4 rotation;
    Vector4 vector;
    BattleActor *target;

    actor->actorFlags |= 4;
    if (startFlag != 0) {
        target = roboBattleUnitGet(actor->unitIndex, gBattleSourceFile, 0x2E2);
        xglVectorLookRotation(&rotation, &actor->position, &target->position);
        QuadwordCopy(&vector, &actor->targetRotation);
        vector.y = rotation.y;
        battleActorSetRotation(actor, &vector);
    }
}

void battleActorSetDispatchMode(BattleActor *actor, s32 isStarting) {
    actor->actorFlags &= ~4;
    if (isStarting != 0) {
        battleActorSetRotation(actor, &actor->homeRotation.vector);
        return;
    }
    battleActorSetTargetRotation(actor, &actor->homeRotation.vector);
}

float func_00197168(float angle);

/* Minimum length of a battle actor's offset vector, the xglVectorLength threshold. */
#define BATTLE_ACTOR_MOVE_EPSILON 0.1f

s32 battleActorIsMoving(BattleActor *actor) {
    Vector4 delta;
    float length;

    Vu0SubVectorXYZ(&delta, &actor->targetPosition, &actor->position);
    delta.w = 1.0f;
    xglVectorLength(&length, &delta);
    if (length > BATTLE_ACTOR_MOVE_EPSILON) {
        return 1;
    }
    Vu0SubVectorXYZ(&delta, &actor->targetRotation, &actor->rotation);
    delta.x = func_00197168(delta.x);
    delta.y = func_00197168(delta.y);
    delta.z = func_00197168(delta.z);
    delta.w = 1.0f;
    xglVectorLength(&length, &delta);
    if (length > BATTLE_ACTOR_MOVE_EPSILON) {
        return 1;
    }
    return 0;
}

s32 battleActorIsStateActive(BattleActor *actor) {
    return (u32) (actor->actorState - 1) < 2U;
}

/* Players first, then enemies. */
extern RoboSlotRange gRoboSideSlotRanges[];

void battleActorSideSlotRange(BattleActor *actor, s32 advance, s32 *firstSlot, s32 *endSlot) {
    s32 side;
    s32 index;

    side = roboCurrentIsEnemy(actor) != 0;
    if (advance) {
        side++;
    }
    /* Separate variable: masking side in place differs by 6 words. */
    index = side & 1;
    *firstSlot = gRoboSideSlotRanges[index].firstSlot;
    *endSlot = gRoboSideSlotRanges[index].endSlot;
}

s32 battleActorFirstOpponentSlot(BattleActor *actor) {
    s32 first;
    s32 second;
    s32 index;
    s32 found;

    found = -1;
    battleActorSideSlotRange(actor, 1, &first, &second);
    for (index = first; index < second; index++) {
        if (battleActorHasUnitHandle(roboBattleUnitGet(index, gBattleSourceFile, 0x338)) != 0) {
            found = index;
            break;
        }
    }
    return found;
}

/* Same as battleActorFirstOpponentSlot with advance 0 and the 0x34C source line. */
s32 battleActorFirstAllySlot(BattleActor *actor) {
    s32 first;
    s32 second;
    s32 index;
    s32 found;

    found = -1;
    battleActorSideSlotRange(actor, 0, &first, &second);
    for (index = first; index < second; index++) {
        if (battleActorHasUnitHandle(roboBattleUnitGet(index, gBattleSourceFile, 0x34C)) != 0) {
            found = index;
            break;
        }
    }
    return found;
}

/* The stagger of the enemies' start frames: the slot ring, the frames between two enemies and the share of the
 * motion's range they are spread over. */
#define ENEMY_STAGGER_SLOTS 5
#define ENEMY_STAGGER_FRAMES 4.0f
#define ENEMY_STAGGER_RANGE_SHARE 0.4f

void battleActorResetForTurn(BattleActor *actor) {
    struct XenoActor *motion;
    float span;
    float offset;

    roboBattleUnitSlot(actor);
    if (actor->battleUnit == 0 || actor->battleUnit->motionActor == 0) {
        return;
    }
    actor->unk_240 = 0;
    unitCommandQueueReset(actor->battleUnit);
    vectorRowsZero(&actor->vectorRows);
    battleActorStateReset(actor, 0);
    if (battleSlotHasUnitHandle(actor->unitIndex) == 0) {
        battleActorStoreAndRefresh(actor, battleActorFirstOpponentSlot(actor));
    }
    battleActorSetPosition(actor, &actor->homePosition);
    battleActorSetDispatchMode(actor, 1);
    battleActorStateSet(actor, 1, 0, 0);
    if (roboCurrentIsEnemy(actor) != 0) {
        motion = actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0;
        span = (motion->motionKeys[0]->rangeMax - motion->motionKeys[0]->rangeMin) * ENEMY_STAGGER_RANGE_SHARE;
        offset = (float) ((roboBattleUnitSlot(actor) - ROBO_BATTLE_PLAYER_COUNT) % ENEMY_STAGGER_SLOTS)
                 * ENEMY_STAGGER_FRAMES;
        if (offset < span) {
            motion->frame = motion->motionKeys[0]->rangeMin + offset;
            /* XenoActor.stateFlags is the start of motion state A, a TiMRState. */
            tiMRStateSetPosition((TiMRState *) &motion->stateFlags, motion->frame);
        }
    }
    actor->ratioShadow = 1.0f;
    actor->ratio = 1.0f;
    battleActorApplyModeFlags(actor, 3);
    battleActorRequestSlotState(actor);
    battleActorSetDispatchMode(actor, 0);
}

void battleActorApplyPendingHalfTurn(BattleActor *actor) {
    BattleUnitSide *unitSide;

    unitSide = actor->battleUnit;
    if (unitSide->targetingFlags & BATTLE_UNIT_FACING_AWAY) {
        actor->homeRotation.vector.y += PI_F;
        unitSide->targetingFlags &= ~BATTLE_UNIT_FACING_AWAY;
    }
}

void battleEpAddClamped(BattleActor *actor, s32 delta);
s32 func_00AADBA0();
s32 func_00AADFC8();
s32 func_00AAE040();

void battleActorBeginEntry(BattleActor *actor) {
    s32 unitFlagsCleared;
    BattleUnitSide *unitSide;
    BattleStats *battleEntry;

    battleActorFaceTargetUnit(actor, 0);
    unitSide = actor->battleUnit;
    actor->gauge = 1;
    unitFlagsCleared = unitSide->targetingFlags & ~0x2000;
    unitSide->targetingFlags = unitFlagsCleared;
    battleEntry = ROBO_ACTOR_STATS(actor);
    battleEpAddClamped(actor, battleEntry->maxEp);
    queueClearCommands(actor);
    publishEntryRecords();
    func_00AADBA0(actor);
    func_00AADFC8(actor);
    func_00AAE040(actor->unitIndex);
}

extern const char gBattleAssertActorNull[];
void func_00AAE158(void *);

void battleActorUpdate(BattleActor *actor) {
    s32 waitCount;
    struct XenoActor *childActorA;
    struct XenoActor *childActorB;

    if (actor == 0) {
        assertFailed(gBattleAssertActorNull, gBattleSourceFile, 0x3BF);
    }
    if (ROBO_ACTOR_STATS(actor)->activeMode > 0) {
        waitCount = actor->modeWaitCount;
        if (waitCount >= 2) {
            actor->modeWaitCount = waitCount - 1;
        } else if (waitCount == 1) {
            roboActorModeEnd(actor);
        }
    }
    soundSlotReleaseCurrent();
    battleActorReleaseWeapon(actor, 3);
    childActorA = actor->members[0];
    if (childActorA != 0) {
        childActorA->drawFlags &= ~ACTOR_STATE_HIDDEN;
    }
    childActorB = actor->members[1];
    if (childActorB != 0) {
        childActorB->drawFlags &= ~ACTOR_STATE_HIDDEN;
    }
    battleActorSetDispatchMode(actor, 0);
    func_00AAE158(actor);
    actor->actorFlags |= 0x8000;
    publishEntryRecords();
    actor->updateFrameCount += 1;
}

void battleActorPostStartEvent(BattleActor *actor);
s32 roboSetActive(s32);
s32 func_00AAB820(s32, void *, void *, const char *, s32);
s32 entryTeardown();
s32 battleUnitSubmitQueuedValue(void *, s32, s32);

s32 battleActorTryStart(BattleActor *actor) {
    BattleStats *battleEntry;
    s32 startAction;
    s32 scaledAmount;
    s32 started;
    BattleUnitSide *unitSide;
    void *targetRoboUnit;
    const char *startEntryText;

    started = 0;
    startAction = calcStatGet(actor->battleUnit, 0, 0x4000);
    if (startAction > 0) {
        entryTeardown();
        roboSetActive(1);
        battleActorApplyModeFlags(actor, 3);
        battleActorSetPosition(actor, &actor->homePosition);
        battleActorSetDispatchMode(actor, 1);
        targetRoboUnit = roboBattleUnitGet(actor->unitIndex, gBattleSourceFile, 0x3F6);
        func_00AAB820(0x10, actor, targetRoboUnit, gBattleSourceFile, 0x3F6);
        startEntryText = stringTableEntryGet(startAction + 0x32);
        battleEntryStartDefault(startEntryText);
        if (startAction == 1) {
            battleActorStateSet(actor, 0x1E, 0, 0);
            seStartDefaultVoice(0x29);
            battleActorSpawnEvent(actor, actor, ROBO_EFFECT_CATEGORY, 0xD);
            unitSide = actor->battleUnit;
            battleEntry = ROBO_ACTOR_STATS(actor);
            scaledAmount = (battleEntry->maxHp * 0x50) / 100;
            calcHp(unitSide, -scaledAmount);
            publishEntryRecords();
            battleUnitSubmitQueuedValue(actor, scaledAmount, 1);
            battleActorPostStartEvent(actor);
        } else {
            battleActorStateSet(actor, 1, 0, 0);
        }
        started = 1;
        battleActorRequestSlotState(actor);
    }
    calcStatTurn(actor->battleUnit);
    return started;
}

s32 battleActorIsReady(BattleActor *actor) {
    s32 isReady;
    RoboBattleState *activeRoboMode;

    activeRoboMode = roboBattleStateBlockGet();
    isReady = curActorModeIsOneOrTwo(activeRoboMode);
    if ((isReady != 0) || !(actor->position.y < 0.4f)) {
        isReady = 1;
    }
    return isReady;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu071", func_00AA3EF8);

/* The unit's motion actor, or 0 while the actor has no unit. */
static inline struct XenoActor *battleActorMotionActor(BattleActor *actor) {
    return actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0;
}

extern const char gBattleActorWeaponIndexAssert[];
int XenoActorReleaseChild(struct XenoActor *parent, struct XenoActor *child);
void roboModeEffectRelease(BattleActor *actor);
void battleActorPostResetEvents(BattleActor *actor);

void battleActorReleaseWeapon(BattleActor *actor, s32 index) {
    if (index < 0 || index >= WPN_EQU_MAX) {
        assertFailed(gBattleActorWeaponIndexAssert, gBattleSourceFile, 0x466);
    }
    if (actor->members[index] != 0) {
        XenoActorReleaseChild(battleActorMotionActor(actor), actor->members[index]);
        XenoActorRelease(actor->members[index]);
        actor->members[index] = 0;
    }
}

/* Ends the dispatch mode, hides the motion actor and resets the actor's events. The flags are
 * written as two accessor reads: `|= ACTOR_STATE_HIDDEN` evaluates the accessor once (29 words instead of 33). */
void battleActorHide(BattleActor *actor) {
    if (actor->battleUnit != 0 && actor->battleUnit->motionActor != 0) {
        battleActorSetDispatchMode(actor, 0);
        battleActorMotionActor(actor)->drawFlags = battleActorMotionActor(actor)->drawFlags | ACTOR_STATE_HIDDEN;
        roboModeEffectRelease(actor);
        battleActorPostResetEvents(actor);
    }
}

void battleActorApplyModeFlags(BattleActor *actor, s32 actionFlags)
{
    s32 modeLowBit;
    BattleUnitSide *unitSideAgain;
    BattleUnitSide *unitSide;
    struct XenoActor *unitActor;
    struct XenoActor *unitActorAgain;

    unitSide = actor->battleUnit;
    if ((unitSide != 0) && (unitSide->motionActor != 0))
    {
        modeLowBit = 1;
        modeLowBit = actionFlags & modeLowBit;
        if (actionFlags & 2)
        {
            if (unitSide->stats->activeMode > 0)
            {
                roboModeEffectRelease(actor);
                actor->modeSefHandle = battleActorSpawnEvent(actor, 0, ROBO_EFFECT_CATEGORY, 0x15);
            }
            ;
        }
        if ((actionFlags & 1) != 0)
        {
            battleActorSpawnStatusEffects(actor);
        }
        unitActorAgain = 0;
        unitSideAgain = actor->battleUnit;
        actor->ratioShadow = 1.0f;
        actor->ratio = 1.0f;
        if (unitSideAgain != 0)
        {
            unitActorAgain = unitSideAgain->motionActor;
        }
        unitActor = 0;
        if (unitSideAgain != 0)
        {
            unitActor = unitSideAgain->motionActor;
        }
        unitActorAgain->drawFlags = unitActor->drawFlags & ~ACTOR_STATE_HIDDEN;
    }
}

void battleActorReset(BattleActor *actor) {
    actor->ratioShadow = 0;
    roboModeEffectRelease(actor);
    battleActorPostResetEvents(actor);
}

extern const char gBattlePayloadAssert[];   /* "bSuccess" */
/* Not declared in main/xc_decode.h: the definition's envelope parameter type (XcBlockEnvelope) is private to xc_decode.c,
 * and each caller reads the payload through its own view (XcPayloadLinks here; PayloadBlock, XcPayloadSections and others
 * elsewhere), so the pointee types differ between TUs. */
int xcLocatePayload(XcPayloadLinks **payload, u8 *source);

/* Fixed address of the payload handed to xcLocatePayload. */
#define BATTLE_PAYLOAD_ADDRESS 0x00980000

extern const char gBattleRactorAssert[];  /* "RACTOR(pRobo)" */
extern const char gBattleRactorXhrAssert[];  /* "RACTOR(pRobo)->rsrc[XAct_Rsrc_XHR]" */
extern const char gBattleRactorXhrAssertFormat[];  /* the assert's format: no XHR, with the BIC key and name */
extern const char gBattleExtMotionAssert[];  /* "pRobo->pExtMotion" */
/* the assert's format: no extended motion, with the BIC key and name */
extern const char gBattleExtMotionAssertFormat[];
extern const char gBattleExtSoundCondition[];  /* "pExtSound" */
extern const char gBattleExtSoundMessage[];  /* the log message: sound not found */

/* Applies the action entry's weapon data to the actor and attaches the sections of the fixed payload: the first is
 * the extended motion, the second the result data, the third is the extended sound.
 * extMotion and resultData are pointers: stored as ints the function differs by 17 words, because the next section's
 * load cannot move above the store. */
void battleActorAttachActionPayload(BattleActor *actor, s32 actionNumber) {
    CombatCommand *entry;
    EquipRecord *weapon;
    s32 templateNo;
    XcPayloadLinks *payload;
    u8 *extSound;

    entry = ov02ActionEntryGet(actionNumber);
    templateNo = entry->templateId;
    if (templateNo != 0) {
        ROBO_ACTOR_STATS(actor)->weapons[3] = templateNo;
        weapon = ov02TemplateEntryGet(templateNo);
        ROBO_ACTOR_STATS(actor)->joints[3] = weapon->joint;
    }
    if (xcLocatePayload(&payload, (u8 *) BATTLE_PAYLOAD_ADDRESS) == 0) {
        assertFailed(gBattlePayloadAssert, gBattleSourceFile, 0x4B6);
    }
    actor->resultData = payload->secondPresent != 0 ? (u8 *) payload + payload->secondOffset : 0;
    actor->extMotion = payload->firstPresent != 0 ? (u8 *) payload + payload->firstOffset : 0;
    extSound = payload->thirdPresent != 0 ? (u8 *) payload + payload->thirdOffset : 0;
    if (actor->battleUnit == 0 || actor->battleUnit->motionActor == 0) {
        assertFailed(gBattleRactorAssert, gBattleSourceFile, 0x4BC);
    }
    if (battleActorMotionActor(actor)->rsrc[XAct_Rsrc_XHR] == 0) {
        func_001936A8(gBattleRactorXhrAssert, gBattleSourceFile, 0x4BD, gBattleRactorXhrAssertFormat,
                      actor->battle_key, actor->messageParam);
    }
    if (actor->extMotion == 0) {
        func_001936A8(gBattleExtMotionAssert, gBattleSourceFile, 0x4BE, gBattleExtMotionAssertFormat,
                      actor->battle_key, actor->messageParam);
    }
    if (extSound == 0) {
        func_00193730(gBattleExtSoundCondition, gBattleSourceFile, 0x4C1, gBattleExtSoundMessage);
    } else {
        seSetSoundStateValue(extSound);
    }
}

extern const char gBattleResultEventOwner[];
extern const char gBattleResultEventArgument[];

void battleActorFinishEntry(BattleActor *actor) {
    BattleUnitSide *unitSide;
    struct XenoActor *childActorA;
    struct XenoActor *childActorB;
    struct XenoActor *unitActor;

    unitSide = actor->battleUnit;
    unitActor = 0;
    if (unitSide != 0) {
        unitActor = unitSide->motionActor;
    }
    childActorA = actor->members[0];
    unitActor->rsrc[5] = actor->extMotion;
    if (childActorA != 0) {
        childActorA->drawFlags |= ACTOR_STATE_HIDDEN;
    }
    childActorB = actor->members[1];
    if (childActorB != 0) {
        childActorB->drawFlags |= ACTOR_STATE_HIDDEN;
    }
    if (actor->resultData == 0) {
        func_00193730(gBattleResultEventOwner, gBattleSourceFile, 0x4DB, gBattleResultEventArgument, actor->messageParam);
    }
    battleResultActivate(actor->resultData);
}

/* Activates the second section of the fixed payload as the battle result and hands the third to the sound state. */
void battleResultPayloadActivate(void) {
    XcPayloadLinks *payload;
    u8 *second;
    u8 *third;

    if (xcLocatePayload(&payload, (u8 *) BATTLE_PAYLOAD_ADDRESS) == 0) {
        assertFailed(gBattlePayloadAssert, gBattleSourceFile, 0x4E9);
    }
    second = payload->secondPresent != 0 ? (u8 *) payload + payload->secondOffset : 0;
    third = payload->thirdPresent != 0 ? (u8 *) payload + payload->thirdOffset : 0;
    battleResultActivate(second);
    if (third != 0) {
        seSetSoundStateValue(third);
    }
}

void sefObjectSetStateIdle(SefSpawnRequest *request);
s32 sefSpawnEffectFromRequest(SefSpawnRequest *request);

s32 battleActorSpawnEvent(BattleActor *actor, BattleActor *target, s32 category, s32 event) {
    SefSpawnRequest request;
    struct XenoActor *motionActor;

    sefObjectSetStateIdle(&request);
    /* The motion actor is read into a local before groupId is stored: calling the accessor in the actor store
     * differs by 2 words, and by 13 with groupId stored first. */
    motionActor = battleActorMotionActor(actor);
    request.groupId = (category << 0xC) | event;
    request.actor = (s32) motionActor;
    request.children[0] = (s32) actor->members[0];
    request.children[1] = (s32) actor->members[1];
    request.children[2] = (s32) actor->members[3];
    if (target != 0) {
        request.target = (s32) battleActorMotionActor(target);
        request.spawnCounter = ROBO_ACTOR_STATS(target)->percent / 2;
    } else {
        request.target = 0;
        request.spawnCounter = 0;
    }
    return sefSpawnEffectFromRequest(&request);
}

s32 sefReleaseGroupMatches(struct XenoActor *, s32);

void battleActorPostEvent(BattleActor *actor, s32 category, s32 event) {
    struct XenoActor *unitActor;
    BattleUnitSide *unitSide;

    unitSide = actor->battleUnit;
    unitActor = 0;
    if (unitSide != 0) {
        unitActor = unitSide->motionActor;
    }
    sefReleaseGroupMatches(unitActor, (category << 0xC) | event);
}

#define STATUS_EFFECT_BITS0_COUNT 6
#define STATUS_EFFECT_BITS1_COUNT 5
extern const s32 gStatusEffectBits0[];         /* the status bits of stat group 0 that show effect 0x1C */
extern const s32 gStatusEffectBits1[];         /* the status bits of stat group 1 that show effect 0x1D */

/* Starts the status effects of the unit: one for the first set bit of each table, and one for bit 0x4000. */
void battleActorSpawnStatusEffects(BattleActor *actor) {
    s32 i;

    for (i = 0; i < STATUS_EFFECT_BITS0_COUNT; i++) {
        if (calcStatGet(actor->battleUnit, 0, gStatusEffectBits0[i]) != 0) {
            battleActorSpawnEvent(actor, actor, ROBO_EFFECT_CATEGORY, 0x1C);
            break;
        }
    }
    if (calcStatGet(actor->battleUnit, 0, 0x4000) != 0) {
        battleActorSpawnEvent(actor, actor, ROBO_EFFECT_CATEGORY, 0x1A);
    }
    for (i = 0; i < STATUS_EFFECT_BITS1_COUNT; i++) {
        if (calcStatGet(actor->battleUnit, 1, gStatusEffectBits1[i]) != 0) {
            battleActorSpawnEvent(actor, actor, ROBO_EFFECT_CATEGORY, 0x1D);
            break;
        }
    }
}

void battleActorPostEvent(BattleActor *actor, s32 category, s32 event);

void battleActorPostResetEvents(BattleActor *actor) {
    battleActorPostEvent(actor, ROBO_EFFECT_CATEGORY, 0x1C);
    battleActorPostEvent(actor, ROBO_EFFECT_CATEGORY, 0x1D);
    battleActorPostEvent(actor, ROBO_EFFECT_CATEGORY, 0x1A);
}

void battleActorPostStartEvent(BattleActor *actor) {
    battleActorPostEvent(actor, ROBO_EFFECT_CATEGORY, 0x1A);
}

void battleActorPostEndEvent(BattleActor *actor) {
    battleActorPostEvent(actor, ROBO_EFFECT_CATEGORY, 0x1C);
}

void battleActorSoundStart(BattleActor *actor, s32 number) {
    unitSoundSlotStart(actor->battleUnit, number);
}

void battleActorHandleCommand(BattleActor *actor, CombatCommand *command) {
    if (command->soundCode == 0x62) {
        seStartDefaultVoice(0x25);
        return;
    }
    unitSoundStartRecord(actor->battleUnit, command);
}
