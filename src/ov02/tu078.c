/*
 * OV02 original TU 78: 0x00aa7890..0x00aab628 (43 functions)
 */
#include "common.h"
#include "ov02/tu002.h"
#include "ov02/tu009.h"
#include "ov02/tu067.h"
#include "ov02/tu071.h"
#include "ov02/tu081.h"
#include "ov02/robo_attackseq.h"
#include "ov02/robo_battle.h"

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA7890);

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

void scSampleEnableSet();
s32 roboParamTouchEntry();
s32 queueGetCurrent();
s32 queueIsAtStart();
s32 func_00AAC730();
void func_00AAC848();

extern const char gRoboSourceFile[];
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

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", roboRecordAddActor);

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

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA7DC8);

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA7ED0);

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA80F0);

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
void func_00AAB1C0(BattleActor *targetActor, s32 playbackMode);

void roboAttackSeqApplyParams(void) {
    RoboAttackSeq *attackSeq;
    BattleActor *requestTarget;
    s32 playbackMode;

    attackSeq = roboAttackSeqGetState();
    requestTarget = attackSeq->requestTarget;
    playbackMode = moveScriptCategoryGet(attackSeq->categoryBit);
    func_00AAB1C0(requestTarget, playbackMode);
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

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA8C40);

s32 roboSetActive(s32);

void roboBattleClearMode(void) {
    roboSetActive(0);
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", roboActorsAreNear);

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

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", roboAttackSeqSelectState);

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AAAAA0);

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AAAF48);

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AAB060);

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AAB1C0);

s32 battleActorReset(BattleActor *);

void roboAttackSeqStart(BattleActor *targetActor) {
    if (targetActor == 0) {
        assertFailed(gRoboAttackTargetMessage, gRoboSourceFile, 0x856);
    }
    battleActorReset(targetActor);
    battleActorStateReset(targetActor, 0);
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", roboAttackSeqSetupFlags);

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AAB400);
