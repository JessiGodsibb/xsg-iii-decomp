/*
 * OV02 original TU 78: 0x00aa7890..0x00aab628 (43 functions)
 */
#include "common.h"
#include "quadword.h"
#include "ov02/tu002.h"
#include "ov02/tu009.h"
#include "ov02/tu067.h"
#include "ov02/tu071.h"
#include "ov02/tu081.h"
#include "ov02/robo_attackseq.h"
#include "ov02/robo_battle.h"

void scSampleEnableSet();
s32 roboParamTouchEntry();
s32 queueGetCurrent();
s32 queueIsAtStart();
s32 func_00AAC730();
void func_00AAC848();

extern const char gRoboSourceFile[];
void battleActorSetPosition(BattleActor *actor, const Vector4 *src);

/* Moves actor to its home position at its current height and the unit in the slot of actor->unitIndex to that unit's
 * own home position, then submits the queued command (type 0). */
void roboCommandSubmitFromHome(BattleActor *actor) {
    extern void func_00AAAAA0();
    extern void func_00AAAF48();
    s32 commandWords[8];
    Vector4 position;
    BattleActor *otherActor;
    s32 commandHandle;
    s32 commandIndex;
    s32 queueAtStart;

    otherActor = (BattleActor *) roboBattleUnitGet(actor->unitIndex, gRoboSourceFile, 0x88);
    commandHandle = func_00AAC730(actor, queueGetCurrent(actor));
    queueAtStart = queueIsAtStart(actor);
    commandIndex = roboParamTouchEntry(commandHandle);
    QuadwordCopy(&position, &actor->homePosition);
    position.y = actor->position.y;
    battleActorSetPosition(actor, &position);
    battleActorSetPosition(otherActor, &otherActor->homePosition);
    func_00AAC848(actor, queueGetCurrent(actor), &commandWords[0]);
    queueAdvance(actor);
    func_00AAAAA0(0, actor, otherActor, commandIndex, commandWords[3], 0, 0, queueAtStart, 1);
    scSampleEnableSet();
    func_00AAAF48();
}

typedef signed char s8;
typedef unsigned char u8;

/* The two words ahead of the pending command, cleared together. The do/while is a codegen device: written as plain
 * statements (or as a static inline function) the scheduler lets the restore of ra move ahead of the stores:
 * func_00AA8180 differs by 3 words and func_00AA8348 by 4. */
#define ROBO_ATTACK_SEQ_CLEAR_PENDING(seq) \
    do { \
        (seq)->pendingCount = 0; \
        (seq)->pendingHandle = 0; \
    } while (0)

/* Object returned by battleRecordBlockGet (fields at their original offsets). */
typedef struct RoboRecordEntry {
    BattleUnitSide *unit;               /* 0x00 */
    u8 pad_04[0x4];
    /* Pointer type: as s32 the load stays behind the actorCount store in roboRecordAddActor (4 words differ). */
    void *unk_08;                       /* 0x08 */
    s32 unk_0C;                         /* 0x0C */
    u8 pad_10[0x20];
} RoboRecordEntry;

typedef struct RoboActorSlot {
    BattleUnitSide *unit;               /* 0x00 */
    u8 pad_04[0xC];
    s32 flags;                          /* 0x10 */
    s32 unk_14;                         /* 0x14 */
    u8 pad_18[0x38];
} RoboActorSlot;

typedef struct RoboActorTable {
    s32 state;                          /* 0x00 */
    s32 entryCount;                     /* 0x04 */
    u8 pad_08[0x8];
    RoboRecordEntry entries[8];         /* 0x10: entries[0].unit is the main actor's unit */
    s32 actorCount;                     /* 0x190 */
    u8 pad_194[0xC];
    RoboActorSlot actors[0];               /* 0x1A0: stride 0x50, read through a pointer walk */
} RoboActorTable;

extern const char gRoboActionMissingMessage[];
extern const char gRoboStatMissingMessage[];
extern const char gRoboAttackTargetMessage[];

void roboCommandSubmitQueued(BattleActor *commandUnit) {
    extern void func_00AAAAA0();
    extern void func_00AAAF48();
    s32 commandWords[8];
    s32 commandHandle;
    s32 commandIndex;
    s32 queueAtStart;
    s32 unitResource;
    s32 queueIndex;
    s32 queueIndexAgain;

    unitResource = (s32) roboBattleUnitGet(commandUnit->unitIndex, gRoboSourceFile, 0xA7);
    queueIndex = queueGetCurrent(commandUnit);
    commandHandle = func_00AAC730(commandUnit, queueIndex);
    queueAtStart = queueIsAtStart(commandUnit);
    commandIndex = roboParamTouchEntry(commandHandle);
    queueIndexAgain = queueGetCurrent(commandUnit);
    func_00AAC848(commandUnit, queueIndexAgain, &commandWords[0]);
    queueAdvance(commandUnit);
    func_00AAAAA0(1, commandUnit, unitResource, commandIndex, commandWords[3], 0, 0, queueAtStart, 0);
    scSampleEnableSet();
    func_00AAAF48();
}

void assertFailed(const char *message, const char *file, int line);
s32 ov02ActionEntryGet(s32);
s32 func_00A84B78(s32, s32);
s32 roboKeyRecordStat(BattleActor *, s32);

void roboCommandSubmitLookup(BattleActor *commandUnit, s32 paramIndex) {
    extern s32 func_00AAAAA0(s32, void *, s32, s32, s32, s32, s32, s32, s32);
    s32 submitExtra;
    s32 unitResource;
    s32 paramObject;
    s32 actionHandle;

    unitResource = (s32) roboBattleUnitGet(commandUnit->unitIndex, gRoboSourceFile, 0xBC);
    paramObject = roboKeyRecordStat(commandUnit, paramIndex);
    submitExtra = func_00A84B78(paramObject, 0);
    actionHandle = ov02ActionEntryGet(paramObject);
    if (actionHandle == 0) {
        assertFailed(gRoboActionMissingMessage, gRoboSourceFile, 0xC1);
    }
    queueAdvance(commandUnit);
    func_00AAAAA0(2, commandUnit, unitResource, actionHandle, submitExtra, 0, paramObject, 0, 0);
}

s32 func_00A84BF0(s32, s32);

void roboCommandSubmitSlot(BattleActor *commandUnit) {
    extern s32 func_00AAAAA0(s32, void *, s32, void *, s32, s32, s32, s32, s32);
    extern s32 func_00AAAF48();
    Ov02BattleSlot *statEntry;
    s32 submitExtra;
    s32 unitResource;

    unitResource = (s32) roboBattleUnitGet(commandUnit->secondarySlot, gRoboSourceFile, 0xCB);
    statEntry = ov02BattleSlotGet(commandUnit->commandTargetIndex);
    submitExtra = func_00A84BF0(commandUnit->commandTargetIndex, 0);
    if (statEntry == 0) {
        assertFailed(gRoboStatMissingMessage, gRoboSourceFile, 0xCF);
    }
    queueAdvance(commandUnit);
    func_00AAAAA0(3, commandUnit, unitResource, statEntry, submitExtra, commandUnit->commandTargetIndex, 0, 0, 0);
    func_00AAAF48();
}

void roboEmptyCallback(void) {
}

s32 roboStatusNone(void) {
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA7C28);

/* Appends the actor's battle unit to the record block's actor list unless it is already there, and points the unit's
 * stats at the block's first entry. */
void roboRecordAddActor(BattleActor *actor) {
    RoboActorTable *recordBlock;
    RoboRecordEntry *mainEntry;
    BattleStats *battleStats;
    RoboActorSlot *actorSlot;
    s32 i;

    recordBlock = (RoboActorTable *) battleRecordBlockGet();
    mainEntry = recordBlock->entries;
    roboBattleActorFindByUnit(mainEntry->unit);
    for (i = 0; i < recordBlock->actorCount; i++) {
        if (recordBlock->actors[i].unit == actor->battleUnit) {
            return;
        }
    }
    battleStats = actor->battleUnit->stats;
    battleStats->unk_D4 = mainEntry->unk_08;
    actorSlot = &recordBlock->actors[recordBlock->actorCount++];
    actorSlot->unit = actor->battleUnit;
    actorSlot->unk_14 = 0;
    battleStats->mainEntryUnit = mainEntry->unit;
}

s32 func_00A81B48(RoboActorTable *);

s32 roboStateIsPrimaryReady(void) {
    RoboActorTable *battleRecordBlock;
    battleRecordBlock = (RoboActorTable *) battleRecordBlockGet();
    return func_00A81B48(battleRecordBlock) != 0;
}

s32 func_00A81E40(RoboActorTable *);

s32 roboStateIsSecondaryReady(void) {
    RoboActorTable *battleRecordBlock;
    battleRecordBlock = (RoboActorTable *) battleRecordBlockGet();
    return func_00A81E40(battleRecordBlock) != 0;
}

void *memset(void *destination, s32 value, u32 size);
void func_00AA8180(void);
struct BattleUnit;
void battleUnitSetValueByKind(struct BattleUnit *battleUnit, s32 value);
s32 battleActorHasUnitHandle(BattleActor *actor);

/* Clears the 0x10 bytes at +0x230 of every record actor that has a unit handle, hands the record entries and each actor
 * slot to battleUnitSetValueByKind, and posts the next record state once the primary one is ready. */
void roboRecordApplyActors(void) {
    RoboActorTable *recordBlock;
    RoboRecordEntry *entries;
    BattleActor *actor;
    s32 i;

    roboAttackSeqGetState();
    recordBlock = (RoboActorTable *) battleRecordBlockGet();
    /* Held in a local from here: recordBlock->entries at the call differs by 15 words. */
    entries = recordBlock->entries;
    for (i = 0; i < recordBlock->actorCount; i++) {
        actor = roboBattleActorFindByUnit(recordBlock->actors[i].unit);
        if (battleActorHasUnitHandle(actor) != 0) {
            memset(actor->unk_230, 0, sizeof(actor->unk_230));
        }
    }
    for (i = 0; i < recordBlock->actorCount; i++) {
        battleUnitSetValueByKind((struct BattleUnit *) entries, (s32) &recordBlock->actors[i]);
    }
    if (roboStateIsPrimaryReady() != 0) {
        func_00AA8180();
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA7ED0);

/* Gap below which two actors are near. */
#define ROBO_NEAR_DISTANCE 30.0f
/* roboActorsHaveHeightGap: the first actor must be below this height, and the second at least this much above it. */
#define ROBO_GROUND_HEIGHT 4.0f
#define ROBO_ABOVE_HEIGHT 10.0f

/* Unprototyped: the definition takes no parameter, but the call here passes the state block. */
s32 curActorModeIsOneOrTwo();
s32 roboActorsHaveHeightGap(BattleActor *first, BattleActor *second) {
    if (curActorModeIsOneOrTwo(roboBattleStateBlockGet()) != 0) {
        return 0;
    }
    if (first->position.y >= ROBO_GROUND_HEIGHT) {
        return 0;
    }
    if (second->position.y - first->position.y < ROBO_ABOVE_HEIGHT) {
        return 0;
    }
    return 1;
}

void func_00AA8180(void) {
    RoboAttackSeq *attackSeq;
    RoboActorTable *recordBlock;
    s32 slotFlags;

    attackSeq = roboAttackSeqGetState();
    recordBlock = (RoboActorTable *) battleRecordBlockGet();
    slotFlags = recordBlock->actors[0].flags;
    attackSeq->unk_2C = 1;
    recordBlock->state = 3;
    recordBlock->actors[0].flags = slotFlags & 0xFF00;
    attackSeq->unk_18 = 1;
    ROBO_ATTACK_SEQ_CLEAR_PENDING(attackSeq);
}

s32 moveScriptCategoryGet(s32);
void roboAttackSeqStartMoveScript(BattleActor *targetActor, s32 playbackMode);

void roboAttackSeqApplyParams(void) {
    RoboAttackSeq *attackSeq;
    BattleActor *requestTarget;
    s32 playbackMode;

    attackSeq = roboAttackSeqGetState();
    requestTarget = attackSeq->requestTarget;
    playbackMode = moveScriptCategoryGet(attackSeq->categoryBit);
    roboAttackSeqStartMoveScript(requestTarget, playbackMode);
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA8210);

void func_00AA8348(void) {
    RoboAttackSeq *attackSeq;
    RoboActorTable *recordBlock;

    attackSeq = roboAttackSeqGetState();
    recordBlock = (RoboActorTable *) battleRecordBlockGet();
    recordBlock->state = 2;
    attackSeq->unk_18 = 1;
    attackSeq->unk_30 = 1;
    ROBO_ATTACK_SEQ_CLEAR_PENDING(attackSeq);
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA8390);

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA84C8);

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA8620);

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA88C0);

void xglVectorLookRotation(Vector4 *rotation, const Vector4 *from, const Vector4 *to);
void battleActorSetRotation(BattleActor *actor, const Vector4 *src);
float func_00197168(float angle);

/* Three (time, value) key pairs handed to vectorRowsInit. */
extern f32 gRoboLookKeys[3][2];

#define ROBO_PI 3.1415927f
#define ROBO_HALF_PI 1.5707964f

/* Starts the vector rows of target along the attacker-to-target look direction and turns target to the reverse of it,
 * flipped back when it already faces within a quarter turn of it. */
void roboTargetStartVectorRows(BattleActor *attacker, BattleActor *target, f32 scale) {
    Vector4 look;
    Vector4 rotation;

    xglVectorLookRotation(&look, &attacker->position, &target->position);
    vectorRowsInit(&target->vectorRows, gRoboLookKeys, 3, &look, scale);
    rotation.x = 0.0f;
    rotation.y = look.y + ROBO_PI;
    rotation.z = 0.0f;
    rotation.w = 1.0f;
    if (__builtin_fabsf(func_00197168(target->targetRotation.y - look.y)) < ROBO_HALF_PI) {
        rotation.y += ROBO_PI;
    }
    battleActorSetRotation(target, &rotation);
}

s32 roboSetActive(s32);

void roboBattleClearMode(void) {
    roboSetActive(0);
}

float xglPointLengthXZ(Vector4 *from, Vector4 *to);

/* Returns whether the gap between the two actors, less both radii (percent / 100), is below ROBO_NEAR_DISTANCE. */
s32 roboActorsAreNear(BattleActor *first, BattleActor *second) {
    f32 distance;

    distance = xglPointLengthXZ(&first->position, &second->position);
    return distance
        - ((first->battleUnit != 0 ? first->battleUnit->stats : 0)->percent / 100.0f
           + (second->battleUnit != 0 ? second->battleUnit->stats : 0)->percent / 100.0f)
        < ROBO_NEAR_DISTANCE;
}

void queueClearCommands();

void roboAttackSeqResetPending(void) {
    RoboAttackSeq *attackSeq;

    attackSeq = roboAttackSeqGetState();
    queueClearCommands(attackSeq->targetActor);
    attackSeq->pendingCount = 0;
    attackSeq->pendingHandle = 0;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA8E30);

void battleActorRequestSlotState();
s32 func_00AA5B20(void *, s32, s32, s32);

s32 roboActorTableRelease(void) {
    RoboActorTable *actorTable;
    BattleActor *mainActor;
    RoboActorSlot *actorSlot;
    BattleActor *actor;
    BattleUnitSide *slotUnit;
    s32 loopCount;
    s32 actorCount;

    loopCount = 0;
    actorTable = (RoboActorTable *) battleRecordBlockGet();
    mainActor = roboBattleActorFindByUnit(actorTable->entries[0].unit);
    func_00AA5B20(mainActor, 1, 0, 0);
    battleActorRequestSlotState(mainActor);
    actorCount = actorTable->actorCount;
    if (actorCount > 0) {
        actorSlot = actorTable->actors;
        do {
            slotUnit = actorSlot->unit;
            actorSlot += 1;
            loopCount += 1;
            actor = roboBattleActorFindByUnit(slotUnit);
            func_00AA5B20(actor, 1, 0, 0);
            battleActorRequestSlotState(actor);
            actorCount = actorTable->actorCount;
            actorCount = loopCount < actorCount;
        } while (actorCount != 0);
    }
    return actorCount;
}

void roboAttackSeqPoll(void) {
    roboAttackSeqGetState();
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA9608);

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA98D8);

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA9BF0);

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AAA0F8);

s32 soundSlotsAllFree(void);

s32 roboAttackSeqIsStartReady(void) {
    RoboAttackSeq *attackSeq;
    attackSeq = roboAttackSeqGetState();
    if (attackSeq->startRequested != 0 && attackSeq->unk_28 <= 0 && soundSlotsAllFree() != 0) {
        return 1;
    }
    return 0;
}

s32 padGetPortData(s32);
s32 padPressedAll(s32, s32);
s32 sefActorFlagsGet(struct XenoActor *);
void seVoiceCursorSetEnable(s32);
void roboAttackSeqSetState(BattleActor *, s32);
void roboAttackSeqSelectState(s32, s32, const char *, s32);

void roboAttackSeqUpdateIdle(void) {
    s32 padPort;
    s32 idleFrame;
    struct XenoActor *motionActor;
    RoboAttackSeq *attackSeq;
    BattleUnitSide *attackUnit;

    attackSeq = roboAttackSeqGetState();
    idleFrame = attackSeq->idleFrames;
    if (idleFrame == 0) {
        attackUnit = attackSeq->attackActor->battleUnit;
        motionActor = 0;
        if (attackUnit != 0) {
            motionActor = attackUnit->motionActor;
        }
        if (sefActorFlagsGet(motionActor) & 2) {
            seVoiceCursorSetEnable(1);
            attackSeq->idleFrames += 1;
        }
    } else if (idleFrame < 0x14) {
        attackSeq->idleFrames = idleFrame + 1;
    } else {
        padPort = padGetPortData(0);
        if ((padPressedAll(padPort, 0x20) != 0) || (padPressedAll(padPort, 0x40) != 0)) {
            attackSeq->startRequested = 1;
        }
    }
    if (attackSeq->startRequested == 0) {
        return;
    }
    seVoiceCursorSetEnable(0);
    roboAttackSeqSetState(attackSeq->targetActor, 1);
    roboAttackSeqSelectState(0, 0, gRoboSourceFile, 0x6E4);
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AAA690);

/* The states of the attack sequence, indexed by stateIndex. */
extern RoboAttackSeqHandler gRoboAttackSeqStates[ROBO_ATTACK_SEQ_STATE_COUNT];

/* Selects the handler of stateIndex, falling back to entry 0; file and line are unused. The entries are copied member
 * by member: a struct assignment compiles to unaligned doubleword moves (46 words instead of 39). */
void roboAttackSeqSelectState(s32 stateIndex, s32 value, const char *file, s32 line) {
    RoboAttackSeq *attackSeq;
    s32 i;

    attackSeq = roboAttackSeqGetState();
    roboEmptyCallback();
    attackSeq->idleFrames = value;
    attackSeq->handler.callback = gRoboAttackSeqStates[0].callback;
    attackSeq->handler.name = gRoboAttackSeqStates[0].name;
    for (i = 1; i < ROBO_ATTACK_SEQ_STATE_COUNT; i++) {
        if (gRoboAttackSeqStates[i].callback == gRoboAttackSeqStates[stateIndex].callback) {
            attackSeq->handler.callback = gRoboAttackSeqStates[i].callback;
            attackSeq->handler.name = gRoboAttackSeqStates[i].name;
            break;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AAAAA0);

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AAAF48);

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AAB060);

s32 battleActorReset(BattleActor *);
extern const char gRoboDefenderAssert[];
extern const char gRoboAttackerAssert[];
extern const char gRoboRequestAssert[];
extern const char gRoboRequestAssertFormat[];
s32 roboOrderGetCurrentUnit(void);
void func_00193730(const char *condition, const char *file, int line, const char *format, ...);

/* Builds the sound request for the attack on targetActor (from the attacking actor's position to the target's) and
 * hands it to the target's sound record; a failed request is reported with the assert printer. */
void roboAttackSeqStartMoveScript(BattleActor *targetActor, s32 playbackMode) {
    RoboAttackSeq *attackSeq;
    MoveScriptParam request;

    attackSeq = roboAttackSeqGetState();
    if (attackSeq->attackActor == 0) {
        assertFailed(gRoboAttackerAssert, gRoboSourceFile, 0x83B);
    }
    if (targetActor == 0) {
        assertFailed(gRoboDefenderAssert, gRoboSourceFile, 0x83C);
    }
    battleActorStateReset(targetActor, &attackSeq->attackActor->position);
    moveScriptParamInit(&request, playbackMode, roboOrderGetCurrentUnit() & 1, &targetActor->position,
                    &attackSeq->attackActor->position, attackSeq->requestVolume);
    if (moveScriptStart(&targetActor->stateBlock, &request) == 0) {
        func_00193730(gRoboRequestAssert, gRoboSourceFile, 0x850, gRoboRequestAssertFormat, attackSeq->unk_14, request.playbackMode,
                      attackSeq->categoryBit);
    }
}

void roboAttackSeqStart(BattleActor *targetActor) {
    if (targetActor == 0) {
        assertFailed(gRoboAttackTargetMessage, gRoboSourceFile, 0x856);
    }
    battleActorReset(targetActor);
    battleActorStateReset(targetActor, 0);
}

s32 moveScriptDiffHeightGet(f32 deviation);

/* Sets up the attack flags from the two actors (range, which is higher) and the slot record, and from them the request
 * volume: 0 for a near attack with REFRESH_ON_DONE, or near and level without it, else ROBO_ATTACK_REQUEST_VOLUME. categoryBit gets 3 or 2.
 * The early returns are a codegen device: one combined condition with an if/else around the volume differs by 13
 * words. */
void roboAttackSeqSetupFlags(BattleActor *first, BattleActor *second, Ov02BattleSlot *slotRecord) {
    RoboAttackSeq *attackSeq;
    s32 flags;
    s32 mode;

    attackSeq = roboAttackSeqGetState();
    flags = roboActorsAreNear(first, second) != 0 ? ROBO_ATTACK_FLAG_NEAR : 0;
    mode = 2;
    switch (moveScriptDiffHeightGet(second->position.y - first->position.y)) {
    case -1:
        flags |= ROBO_ATTACK_FLAG_TARGET_BELOW;
        break;
    case 1:
        flags |= ROBO_ATTACK_FLAG_TARGET_ABOVE;
        break;
    }
    if ((slotRecord->flags & OV02_SLOT_REFRESH_ON_DONE) != 0) {
        flags |= ROBO_ATTACK_FLAG_REFRESH_ON_DONE;
        mode = 3;
    }
    attackSeq->categoryBit = mode;
    attackSeq->attackFlags = flags;
    if ((flags & ROBO_ATTACK_FLAG_REFRESH_ON_DONE) != 0) {
        if ((flags & ROBO_ATTACK_FLAG_NEAR) != 0) {
            attackSeq->requestVolume = 0.0f;
            return;
        }
    } else if ((flags & (ROBO_ATTACK_FLAG_NEAR | ROBO_ATTACK_FLAG_TARGET_ABOVE | ROBO_ATTACK_FLAG_TARGET_BELOW)) == ROBO_ATTACK_FLAG_NEAR) {
        attackSeq->requestVolume = 0.0f;
        return;
    }
    attackSeq->requestVolume = ROBO_ATTACK_REQUEST_VOLUME;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AAB400);
