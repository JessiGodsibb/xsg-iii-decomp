/*
 * OV02 original TU 71: 0x00aa2268..0x00aa4a50 (50 functions)
 */
#include "common.h"
#include "quadword.h"
#include "shared.h"
#include "main/assert_fail.h"
#include "main/runtime.h"
#include "ov02/tu071.h"
#include "main/xc_decode.h"
#include "main/tu118.h"
#include "vu0_macro.h"

typedef signed char s8;
typedef int s32;
typedef short s16;
typedef long long s64;
typedef unsigned long long u64;
typedef unsigned int u32;
typedef float f32;
typedef unsigned char u8;

#define BATTLE_PI 3.1415927f

typedef struct BattleCommand {
    u8 unmodeled_00[0x1C];
    s8 unmodeled_1C;
} BattleCommand;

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
void *roboBattleUnitGet(u32 battleSlotIndex, const char *caller_file, s32 caller_line);

s32 battleSlotHasUnitHandle(s32 battleSlotIndex) {
    /* One combined guard: an early return for -1 followed by returning the comparison differs by 7 words, nested ifs by 1. */
    if (battleSlotIndex == -1 || battleActorHasUnitHandle(roboBattleUnitGet(battleSlotIndex, gBattleSourceFile, 0x31)) == 0) {
        return 0;
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu071", func_00AA22D0);

INCLUDE_ASM("asm/nonmatchings/ov02/tu071", func_00AA2420);

extern const char gBattleAssertUnitSideNull[];
extern const char gBattleAssertEntryNull[];
BattleStats *battleEntryAcquire(void *, s32);
s32 battleEntryFindByKey(s32);
s32 commandQueueInit(void *, void *, s32);
s32 unitSideInitEntry(void *, s32);
s32 roboActorModeClear(void *, void *);
void *unitSideClaim();

void battleActorAttachUnitSide(BattleActor *actor) {
    s32 hasEntryForKey;
    BattleStats *acquiredEntry;
    BattleUnitSide *unitSide;
    BattleStats *battleEntry;
    BattleStats *resetBattleEntry;

    unitSide = unitSideClaim();
    actor->battleUnit = unitSide;
    if (unitSide == 0) {
        assertFailed(gBattleAssertUnitSideNull, gBattleSourceFile, 0xB5);
    }
    unitSide->targetingFlags = 0;
    commandQueueInit(unitSide->commandQueueHeader, unitSide->commandQueueStorage, 0x20);
    hasEntryForKey = battleEntryFindByKey(actor->battle_key);
    acquiredEntry = battleEntryAcquire(actor->battleUnit, actor->battle_key);
    actor->battleUnit->stats = acquiredEntry;
    if (acquiredEntry == 0) {
        assertFailed(gBattleAssertEntryNull, gBattleSourceFile, 0xBD);
    }
    if (hasEntryForKey == 0) {
        unitSideInitEntry(actor->battleUnit, actor->battle_key);
    }
    battleEntry = 0;
    if (actor->battleUnit != 0) {
        battleEntry = actor->battleUnit->stats;
    }
    resetBattleEntry = 0;
    battleEntry->unk_76 = 1;
    if (actor->battleUnit != 0) {
        resetBattleEntry = actor->battleUnit->stats;
    }
    resetBattleEntry->unk_DA = -1;
    roboActorModeClear(actor, resetBattleEntry);
}

s32 battleEntryRelease(BattleUnitSide *);
s32 roboCurrentIsEnemy(void *);
void battleActorApplyPendingHalfTurn(BattleActor *actor);
s32 unitSideRelease(BattleUnitSide *);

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
s32 unitSoundSlotRelease(void *);
s32 roboCurrentIsPlayer();
s32 func_00AB1880(s32);
s32 unitTblRemove(void *);

void battleActorReleaseUnit(BattleActor *actor) {
    s32 releasedSefHandle;
    struct XenoActor *unitActor;
    BattleUnitSide *unitSide;

    if (roboCurrentIsPlayer() != 0) {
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

void roboDeadseqSetFirstMotion(void *robo);
void roboActorModeEnd(void *actor);
void queueClearCommands();
s32 func_00AA5B20(void *, s32, s32, s32);
void battleActorRequestSlotState(BattleActor *actor);

void func_00AA2D88(BattleActor *actor) {
    roboDeadseqSetFirstMotion(actor);
    vectorRowsZero(&actor->vectorRows);
    roboActorModeEnd(actor);
    queueClearCommands(actor);
    actor->updateFrameCount = 1;
    actor->ratioShadow = 1.0f;
    actor->ratio = 1.0f;
    func_00AA5B20(actor, 1, 0, 0);
    battleActorRequestSlotState(actor);
}

extern const char gBattleStatusSetArgument[];
extern const char gBattleStatusClearArgument[];
void func_001936F0(const char *file, s32 line, const char *message, s32 value);
s64 sefActorFlagsGet(struct XenoActor *);
s32 unitClearStatusBits(void *, s32);
s32 unitSetStatusBits(void *, s32);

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

void func_00AA2420(BattleActor *actor, s32 flag);
void roboBattleUnitRegister(void *battleUnit);

void func_00AA3380(BattleActor *actor)
{
    if ((actor->actorFlags & 0x800) != 0) {
        func_00AA2420(actor, 1);
        roboBattleUnitRegister(actor);
        actor->actorFlags &= ~0x800;
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu071", func_00AA33D0);

extern const char gBattleActorLabelFormat[];
extern char gBattleMoviePlayer[];
s32 func_00AA1300();

char *battleActorPlayMovie(BattleActor *actor) {
    s32 movieId;
    movieId = func_00AA1300();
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

void xglVectorLookRotation(Vector4 *rotation, const Vector4 *from, const Vector4 *to);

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

INCLUDE_ASM("asm/nonmatchings/ov02/tu071", func_00AA39A8);

void battleActorApplyPendingHalfTurn(BattleActor *actor) {
    BattleUnitSide *unitSide;

    unitSide = actor->battleUnit;
    if (unitSide->targetingFlags & BATTLE_UNIT_PENDING_HALF_TURN) {
        actor->homeRotation.vector.y += BATTLE_PI;
        unitSide->targetingFlags &= ~BATTLE_UNIT_PENDING_HALF_TURN;
    }
}

void battleSecondaryAddClamped();
s32 func_00AADBA0();
s32 func_00AADFC8();
s32 func_00AAE040();

void battleActorBeginEntry(BattleActor *actor) {
    extern s32 publishEntryRecords();
    s32 unitFlagsCleared;
    BattleUnitSide *unitSide;
    BattleStats *battleEntry;

    battleActorFaceTargetUnit(actor, 0);
    unitSide = actor->battleUnit;
    actor->gauge = 1;
    battleEntry = 0;
    unitFlagsCleared = unitSide->targetingFlags & ~0x2000;
    unitSide->targetingFlags = unitFlagsCleared;
    if (unitSide != 0) {
        battleEntry = unitSide->stats;
    }
    battleSecondaryAddClamped(actor, battleEntry->secondaryCap);
    queueClearCommands(actor);
    publishEntryRecords();
    func_00AADBA0(actor);
    func_00AADFC8(actor);
    func_00AAE040(actor->unitIndex);
}

void battleActorSetDispatchMode(BattleActor *actor, s32 mode);
extern const char gBattleAssertActorNull[];
void soundSlotReleaseCurrent();
void battleActorReleaseWeapon(BattleActor *actor, s32 index);
void roboActorModeEnd(void *);
void func_00AAE158(void *);

void battleActorUpdate(BattleActor *actor) {
    extern void battleActorSetDispatchMode();
    extern void publishEntryRecords();
    s32 waitCount;
    BattleUnitSide *unitSide;
    struct XenoActor *childActorA;
    struct XenoActor *childActorB;
    BattleStats *battleEntry;

    if (actor == 0) {
        assertFailed(gBattleAssertActorNull, gBattleSourceFile, 0x3BF);
    }
    unitSide = actor->battleUnit;
    battleEntry = 0;
    if (unitSide != 0) {
        battleEntry = unitSide->stats;
    }
    if (battleEntry->activeMode > 0) {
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
        childActorA->drawFlags &= ~4;
    }
    childActorB = actor->members[1];
    if (childActorB != 0) {
        childActorB->drawFlags &= ~4;
    }
    battleActorSetDispatchMode(actor, 0);
    func_00AAE158(actor);
    actor->actorFlags |= 0x8000;
    publishEntryRecords();
    actor->updateFrameCount += 1;
}

void battleActorApplyModeFlags(BattleActor *actor, s32 mode);
void battleActorPostStartEvent(BattleActor *actor);
s32 calcStatGet(void *, s32, s32);
s32 func_00A81868(void *, s32);
s32 func_00A94218(void *);
s32 roboSetActive(s32);
s32 func_00AAB820(s32, void *, void *, const char *, s32);
s32 entryTeardown();
s32 battleEntryStartDefault(s32);
s32 battleUnitSubmitQueuedValue(void *, s32, s32);
s32 stringTableEntryGet(s32);

s32 battleActorTryStart(BattleActor *actor) {
    extern s32 publishEntryRecords();
    extern s32 seStartDefaultVoice(s32);
    BattleStats *battleEntry;
    s32 startAction;
    s32 scaledAmount;
    s32 started;
    BattleUnitSide *unitSide;
    void *targetRoboUnit;
    s32 startEntryId;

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
        startEntryId = stringTableEntryGet(startAction + 0x32);
        battleEntryStartDefault(startEntryId);
        if (startAction == 1) {
            func_00AA5B20(actor, 0x1E, 0, 0);
            seStartDefaultVoice(0x29);
            battleActorSpawnEvent(actor, actor, ROBO_EFFECT_CATEGORY, 0xD);
            unitSide = actor->battleUnit;
            battleEntry = 0;
            if (unitSide != 0) {
                battleEntry = unitSide->stats;
            }
            scaledAmount = (battleEntry->currentCap * 0x50) / 100;
            func_00A81868(unitSide, -scaledAmount);
            publishEntryRecords();
            battleUnitSubmitQueuedValue(actor, scaledAmount, 1);
            battleActorPostStartEvent(actor);
        } else {
            func_00AA5B20(actor, 1, 0, 0);
        }
        started = 1;
        battleActorRequestSlotState(actor);
    }
    func_00A94218(actor->battleUnit);
    return started;
}

s32 roboBattleStateBlockGet();
s32 curActorModeIsOneOrTwo(s32);

s32 battleActorIsReady(BattleActor *actor) {
    s32 isReady;
    s32 activeRoboMode;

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

void battleActorPostResetEvents(BattleActor *actor);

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

s32 roboModeEffectRelease();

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
                roboModeEffectRelease();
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
        unitActorAgain->drawFlags = unitActor->drawFlags & (~4);
    }
}

void battleActorPostResetEvents(BattleActor *actor);

void battleActorReset(BattleActor *actor) {
    actor->ratioShadow = 0;
    roboModeEffectRelease();
    battleActorPostResetEvents(actor);
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu071", func_00AA4488);

extern const char gBattleResultEventOwner[];
extern const char gBattleResultEventArgument[];
s32 func_00193730(const char *, const char *, s32, const char *, s32);
s32 battleResultActivate(s32);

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
    unitActor->rsrc[5] = actor->unk_2DC;
    if (childActorA != 0) {
        childActorA->drawFlags |= 4;
    }
    childActorB = actor->members[1];
    if (childActorB != 0) {
        childActorB->drawFlags |= 4;
    }
    if (actor->resultCode == 0) {
        func_00193730(gBattleResultEventOwner, gBattleSourceFile, 0x4DB, gBattleResultEventArgument, actor->messageParam);
    }
    battleResultActivate(actor->resultCode);
}

extern const char gBattlePayloadAssert[];   /* "bSuccess" */
s32 xcLocatePayload(XcPayloadLinks **payload, void *source);
void seSetSoundStateValue(s32 soundStateValue);

/* Fixed address of the payload handed to xcLocatePayload. */
#define BATTLE_PAYLOAD_ADDRESS 0x00980000

/* Activates the second section of the fixed payload as the battle result and hands the third to the sound state. */
void battleResultPayloadActivate(void) {
    XcPayloadLinks *payload;
    u8 *second;
    u8 *third;

    if (xcLocatePayload(&payload, (void *) BATTLE_PAYLOAD_ADDRESS) == 0) {
        assertFailed(gBattlePayloadAssert, gBattleSourceFile, 0x4E9);
    }
    second = payload->secondPresent != 0 ? (u8 *) payload + payload->secondOffset : 0;
    third = payload->thirdPresent != 0 ? (u8 *) payload + payload->thirdOffset : 0;
    battleResultActivate((s32) second);
    if (third != 0) {
        seSetSoundStateValue((s32) third);
    }
}

void sefObjectSetStateIdle(SefSpawnRequest *request);
s32 sefSpawnEffectFromRequest(SefSpawnRequest *request);

s32 battleActorSpawnEvent(BattleActor *actor, BattleActor *target, s32 category, s32 event) {
    SefSpawnRequest request;
    struct XenoActor *motionActor;

    sefObjectSetStateIdle(&request);
    /* The motion actor is read into a local before groupId is stored: calling the accessor in the unk_00 store
     * differs by 2 words, and by 13 with groupId stored first. */
    motionActor = battleActorMotionActor(actor);
    request.groupId = (category << 0xC) | event;
    request.unk_00 = (s32) motionActor;
    request.unk_08 = (s32) actor->members[0];
    request.unk_0C = (s32) actor->members[1];
    request.unk_10 = (s32) actor->members[3];
    if (target != 0) {
        request.unk_04 = (s32) battleActorMotionActor(target);
        request.spawnCounter = (target->battleUnit != 0 ? target->battleUnit->stats : 0)->percent / 2;
    } else {
        request.unk_04 = 0;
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

s32 unitSoundSlotStart(BattleUnitSide *);

void battleActorClearSideRecord(BattleActor *actor) {
    unitSoundSlotStart(actor->battleUnit);
}

s32 unitSoundStartRecord(BattleUnitSide *, BattleCommand *);

void battleActorHandleCommand(BattleActor *actor, BattleCommand *command) {
    extern s32 seStartDefaultVoice();
    if (command->unmodeled_1C == 0x62) {
        seStartDefaultVoice(0x25);
        return;
    }
    unitSoundStartRecord(actor->battleUnit, command);
}
