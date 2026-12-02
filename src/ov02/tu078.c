/*
 * OV02 original TU 78: 0x00aa7890..0x00aab628 (43 functions)
 */
#include "common.h"
#include "quadword.h"
#include "main/assert_fail.h"
#include "ov02/robo_param.h"
#include "ov02/tu003.h"
#include "ov02/tu009.h"
#include "ov02/tu067.h"
#include "ov02/tu071.h"
#include "ov02/tu074.h"
#include "ov02/tu081.h"
#include "ov02/tu085.h"
#include "ov02/tu089.h"
#include "ov02/tu090.h"
#include "ov02/robo_attackseq.h"
#include "ov02/robo_battle.h"
#include "ov02/tu010.h"
#include "main/tu118.h"
#include "main/xgl_matrix_stack.h"
#include "main/tu007.h"
#include "ov02/tu065.h"
#include "ov02/robo_order.h"
#include "main/runtime.h"

/* The type of its definition in main/xgl_2.c; not declared in xgl_2.h: that header redefines the struct XglCamera of
 * main/tu237.h, and main/filter.c needs a u32 declaration (1 byte differs with this one). */
unsigned short xglSRand(void);

void scSampleEnableSet();
extern const char gRoboSourceFile[];
void roboRecordShowActors(void);

/* Moves actor to its home position at its current height and the unit in the slot of actor->unitIndex to that unit's
 * own home position, then submits the queued command (type 0). */
void roboCommandSubmitFromHome(BattleActor *actor) {
    extern void func_00AAAAA0();
    RoboCommandInfo info;
    Vector4 position;
    BattleActor *otherActor;
    s32 techNumber;
    CombatCommand *tech;
    s32 queueAtStart;

    otherActor = (BattleActor *) roboBattleUnitGet(actor->unitIndex, gRoboSourceFile, 0x88);
    techNumber = queueGetTechNumber(actor, queueGetCurrent(actor));
    queueAtStart = queueIsAtStart(actor);
    tech = roboParamTouchEntry(techNumber);
    QuadwordCopy(&position, &actor->homePosition);
    position.y = actor->position.y;
    battleActorSetPosition(actor, &position);
    battleActorSetPosition(otherActor, &otherActor->homePosition);
    queueGetCommandInfo(actor, queueGetCurrent(actor), &info);
    queueAdvance(actor);
    func_00AAAAA0(0, actor, otherActor, tech, info.name, 0, 0, queueAtStart, 1);
    scSampleEnableSet();
    roboRecordShowActors();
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

extern const char gRoboActionMissingMessage[];
extern const char gRoboStatMissingMessage[];
extern const char gRoboAttackTargetMessage[];

void roboCommandSubmitQueued(BattleActor *commandUnit) {
    extern void func_00AAAAA0();
    RoboCommandInfo info;
    s32 techNumber;
    CombatCommand *tech;
    s32 queueAtStart;
    s32 unitResource;
    s32 queueIndex;
    s32 queueIndexAgain;

    unitResource = (s32) roboBattleUnitGet(commandUnit->unitIndex, gRoboSourceFile, 0xA7);
    queueIndex = queueGetCurrent(commandUnit);
    techNumber = queueGetTechNumber(commandUnit, queueIndex);
    queueAtStart = queueIsAtStart(commandUnit);
    tech = roboParamTouchEntry(techNumber);
    queueIndexAgain = queueGetCurrent(commandUnit);
    queueGetCommandInfo(commandUnit, queueIndexAgain, &info);
    queueAdvance(commandUnit);
    func_00AAAAA0(1, commandUnit, unitResource, tech, info.name, 0, 0, queueAtStart, 0);
    scSampleEnableSet();
    roboRecordShowActors();
}

s32 roboKeyRecordStat(BattleActor *, s32);

void roboCommandSubmitLookup(BattleActor *commandUnit, s32 paramIndex) {
    extern s32 func_00AAAAA0(s32, void *, s32, s32, char *, s32, s32, s32, s32);
    char *submitExtra;
    s32 unitResource;
    s32 paramObject;
    s32 actionHandle;

    unitResource = (s32) roboBattleUnitGet(commandUnit->unitIndex, gRoboSourceFile, 0xBC);
    paramObject = roboKeyRecordStat(commandUnit, paramIndex);
    submitExtra = ov02ActionEntryTextGet(paramObject, 0);
    actionHandle = (s32) ov02ActionEntryGet(paramObject);
    if (actionHandle == 0) {
        assertFailed(gRoboActionMissingMessage, gRoboSourceFile, 0xC1);
    }
    queueAdvance(commandUnit);
    func_00AAAAA0(2, commandUnit, unitResource, actionHandle, submitExtra, 0, paramObject, 0, 0);
}

void roboCommandSubmitSlot(BattleActor *commandUnit) {
    extern s32 func_00AAAAA0(s32, void *, s32, void *, char *, s32, s32, s32, s32);
    CombatCommand *statEntry;
    char *submitExtra;
    s32 unitResource;

    unitResource = (s32) roboBattleUnitGet(commandUnit->secondarySlot, gRoboSourceFile, 0xCB);
    statEntry = ov02BattleSlotGet(commandUnit->commandTargetIndex);
    submitExtra = ov02BattleSlotTextGet(commandUnit->commandTargetIndex, 0);
    if (statEntry == 0) {
        assertFailed(gRoboStatMissingMessage, gRoboSourceFile, 0xCF);
    }
    queueAdvance(commandUnit);
    func_00AAAAA0(3, commandUnit, unitResource, statEntry, submitExtra, commandUnit->commandTargetIndex, 0, 0, 0);
    roboRecordShowActors();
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
    CombatSession *recordBlock;
    Combatant *mainEntry;
    BattleStats *battleStats;
    CombatTarget *actorSlot;
    s32 i;

    recordBlock = battleRecordBlockGet();
    mainEntry = recordBlock->attackers;
    roboBattleActorFindByUnit(mainEntry->unit);
    for (i = 0; i < recordBlock->targetCount; i++) {
        if (recordBlock->targets[i].unit == actor->battleUnit) {
            return;
        }
    }
    battleStats = actor->battleUnit->stats;
    actorSlot = &recordBlock->targets[recordBlock->targetCount++];
    battleStats->mainEntryLink = (int) mainEntry->command;
    actorSlot->unit = actor->battleUnit;
    actorSlot->accumulated = 0;
    battleStats->mainEntryUnit = (int) mainEntry->unit;
}

s32 roboStateIsPrimaryReady(void) {
    CombatSession *battleRecordBlock;
    battleRecordBlock = battleRecordBlockGet();
    return combatSessionTargetEvades(battleRecordBlock) != 0;
}

s32 roboStateIsSecondaryReady(void) {
    CombatSession *battleRecordBlock;
    battleRecordBlock = battleRecordBlockGet();
    return combatSessionCanCounter(battleRecordBlock) != 0;
}

void func_00AA8180(void);

/* Clears the 0x10 bytes at +0x230 of every record actor that has a unit handle, hands the record entries and each actor
 * slot to battleUnitSetValueByKind, and posts the next record state once the primary one is ready. */
void roboRecordApplyActors(void) {
    CombatSession *recordBlock;
    Combatant *entries;
    BattleActor *actor;
    s32 i;

    roboAttackSeqGetState();
    recordBlock = battleRecordBlockGet();
    /* Held in a local from here: recordBlock->attackers at the call differs by 15 words. */
    entries = recordBlock->attackers;
    for (i = 0; i < recordBlock->targetCount; i++) {
        actor = roboBattleActorFindByUnit(recordBlock->targets[i].unit);
        if (battleActorHasUnitHandle(actor) != 0) {
            memset(actor->unk_230, 0, sizeof(actor->unk_230));
        }
    }
    for (i = 0; i < recordBlock->targetCount; i++) {
        battleUnitSetValueByKind(entries, &recordBlock->targets[i]);
    }
    if (roboStateIsPrimaryReady() != 0) {
        func_00AA8180();
    }
}

/* CombatCommand.flags bit: no bonus roll or bonus step for this tech. */
#define ROBO_TECH_FLAG_NO_BONUS 0x08
/* String table entries announcing one and two bonus attacks. */
#define ROBO_BONUS_TEXT_ONE 0x3D
#define ROBO_BONUS_TEXT_TWO 0x3E

void roboAttackSeqSaveStats(void);
void roboAttackSeqSelectState(s32, s32, const char *, s32);

/* Once the queue of the target is used up, rolls the bonus chance. A won roll announces one or two bonus attacks;
 * while some remain, the units' saved stats are overridden before the first and state 5 is selected. */
void roboAttackSeqUpdateBonus(void) {
    RoboAttackSeq *attackSeq;
    CombatSession *recordBlock;
    BattleActor *unit;
    s32 exhausted;
    s32 chance;
    s32 i;
    unsigned short roll;

    attackSeq = roboAttackSeqGetState();
    recordBlock = battleRecordBlockGet();
    exhausted = queueIsExhausted(attackSeq->targetActor);
    if (recordBlock->phase != 0 || exhausted == 0) {
        return;
    }
    /* Two ifs: one `||` condition merges the two byte loads into one halfword test (4 words shorter). */
    if (attackSeq->tech->kind != 0) {
        return;
    }
    if ((attackSeq->tech->flags & ROBO_TECH_FLAG_NO_BONUS) != 0) {
        return;
    }
    if (attackSeq->bonusState == 0) {
        roll = xglSRand() % 100;
        roboAttackBonusChanceGet(attackSeq->attackActor, &chance);
        if (roll < chance && attackSeq->bonusLevel >= 2) {
            /* The call is written in both branches: with the text index in a local and one call after them 10 words
             * differ. */
            if (ROBO_ACTOR_STATS(attackSeq->attackActor)->activeMode > 0 && attackSeq->bonusLevel == 3) {
                attackSeq->bonusState = 2;
                attackSeq->bonusRoundsGranted = 2;
                battleEntryStartDefault(stringTableEntryGet(ROBO_BONUS_TEXT_TWO));
            } else {
                attackSeq->bonusState = 2;
                attackSeq->bonusRoundsGranted = 1;
                battleEntryStartDefault(stringTableEntryGet(ROBO_BONUS_TEXT_ONE));
            }
        } else {
            attackSeq->bonusState = 1;
            attackSeq->startDelayFrames = 10;
        }
    }
    if (attackSeq->bonusState == 2) {
        if (attackSeq->roundsDone < attackSeq->bonusRoundsGranted) {
            if (attackSeq->roundsDone == 0) {
                roboAttackSeqSaveStats();
                for (i = 0; i < ROBO_BATTLE_UNIT_COUNT; i++) {
                    unit = roboBattleUnitGet(i, gRoboSourceFile, 0x1E3);
                    if (battleActorHasUnitHandle(unit) != 0) {
                        if (i >= 0 && i < ROBO_BATTLE_PLAYER_COUNT) {
                            ROBO_ACTOR_STATS(unit)->hitRate = 99;
                        } else {
                            ROBO_ACTOR_STATS(unit)->evadeRate = 0;
                        }
                    }
                }
            }
            roboAttackSeqSelectState(5, 0, gRoboSourceFile, 0x1F2);
        } else {
            attackSeq->startDelayFrames = 10;
        }
    }
}

/* Gap below which two actors are near. */
#define ROBO_NEAR_DISTANCE 30.0f
/* roboActorsHaveHeightGap: the first actor must be below this height, and the second at least this much above it. */
#define ROBO_GROUND_HEIGHT 4.0f
#define ROBO_ABOVE_HEIGHT 10.0f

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
    CombatSession *recordBlock;
    s32 slotFlags;

    attackSeq = roboAttackSeqGetState();
    recordBlock = battleRecordBlockGet();
    slotFlags = recordBlock->targets[0].kindWord;
    attackSeq->targetScriptPending = 1;
    recordBlock->phase = 3;
    recordBlock->targets[0].kindWord = slotFlags & 0xFF00;
    attackSeq->bonusState = 1;
    ROBO_ATTACK_SEQ_CLEAR_PENDING(attackSeq);
}

void roboAttackSeqStartMoveScript(BattleActor *targetActor, s32 category);

void roboAttackSeqApplyParams(void) {
    RoboAttackSeq *attackSeq;
    BattleActor *requestTarget;
    s32 category;

    attackSeq = roboAttackSeqGetState();
    requestTarget = attackSeq->requestTarget;
    category = moveScriptCategoryGet(attackSeq->categoryBit);
    roboAttackSeqStartMoveScript(requestTarget, category);
}

void func_00AA7C28(BattleActor *actor, CombatCommand *tech, s32 value);
void roboBattleClearMode(void);
void roboAttackSeqSetupFlags(BattleActor *first, BattleActor *second, CombatCommand *slotRecord);
void func_00AA8E30(s32);

/* Starts the queued attack with the roles exchanged: the request target becomes the attack actor and the previous
 * attack actor the new request target; both are reset and sent the attack start, and the battle entry is started with
 * actionFlags. */
static inline void roboAttackSeqStartSwapped(s32 actionFlags) {
    RoboAttackSeq *attackSeq;
    BattleActor *requestTarget;
    BattleActor *previousActor;
    s32 commandId;
    s32 techNumber;
    CombatCommand *tech;
    RoboCommandInfo info;

    attackSeq = roboAttackSeqGetState();
    commandId = roboCommandWeaponFirstGet(attackSeq->requestTarget);
    techNumber = queueGetTechNumber(attackSeq->requestTarget, commandId);
    tech = roboParamTouchEntry(techNumber);
    requestTarget = attackSeq->requestTarget;
    previousActor = attackSeq->attackActor;
    roboBattleClearMode();
    func_00AA7C28(requestTarget, tech, 0);
    roboRecordAddActor(previousActor);
    battleActorStateReset(requestTarget, &previousActor->position);
    battleActorStateReset(previousActor, &requestTarget->position);
    roboRecordApplyActors();
    queueGetCommandInfo(requestTarget, commandId, &info);
    attackSeq->attackActor = requestTarget;
    attackSeq->tech = tech;
    attackSeq->attackName = info.name;
    attackSeq->requestTarget = previousActor;
    attackSeq->unk_20 = 0;
    attackSeq->moveDistance = 0.0f;
    battleActorStateSet(requestTarget, 1, 0, 0);
    battleActorStateSet(previousActor, 1, 0, 0);
    roboAttackSeqSetupFlags(attackSeq->attackActor, attackSeq->requestTarget, attackSeq->tech);
    func_00AA8E30(1);
    seStartDefaultVoice(0x23);
    battleEntryStartWithMode(info.name, attackSeq->attackActor, actionFlags);
}

void func_00AA8210(void) {
    roboAttackSeqStartSwapped(1);
}

void func_00AA8348(void) {
    RoboAttackSeq *attackSeq;
    CombatSession *recordBlock;

    attackSeq = roboAttackSeqGetState();
    recordBlock = battleRecordBlockGet();
    recordBlock->phase = 2;
    attackSeq->bonusState = 1;
    attackSeq->attackStartPending = 1;
    ROBO_ATTACK_SEQ_CLEAR_PENDING(attackSeq);
}

void func_00AA8390(void) {
    roboAttackSeqStartSwapped(2);
}

void sefObjectSetStateIdle(SefSpawnRequest *request);
s32 sefSpawnEffectFromRequest(SefSpawnRequest *request);
s32 func_00AA6E88(BattleActor *actor, CombatCommand *tech);
extern const char gRoboDefenderAssert[];

/* Spawns the effect of an attack from actor to target: the request takes both motion actors, the attack's effect
 * group, the actor's members and the target's percent. targetRecord->kindWord (+0x10) selects the request flags. */
void roboAttackSpawnEffect(BattleActor *actor, BattleActor *target, CombatCommand *tech, CombatTarget *targetRecord) {
    SefSpawnRequest request;

    if (target == 0) {
        assertFailed(gRoboDefenderAssert, gRoboSourceFile, 0x29F);
    }
    sefObjectSetStateIdle(&request);
    request.actor = actor->battleUnit != 0 ? (s32) actor->battleUnit->motionActor : 0;
    request.target = target->battleUnit != 0 ? (s32) target->battleUnit->motionActor : 0;
    request.groupId = (func_00AA6E88(actor, tech) << 0xC) | tech->eventId;
    request.children[0] = (s32) actor->members[0];
    request.children[1] = (s32) actor->members[1];
    request.children[2] = (s32) actor->members[3];
    request.spawnCounter = ROBO_ACTOR_STATS(target)->percent / 2;
    if ((targetRecord->kindWord & 0xFF) == 0) {
        request.unk_3A &= 0xFF00;
    } else {
        /* Plain form: request.unk_3A & 0xFF00 written into both unk_3A stores; the original keeps that value in one
         * register, so the masked high byte is a named local (the plain form differed by 3 words). */
        unsigned short upper = request.unk_3A & 0xFF00;
        request.unk_3A = upper | 1;
        request.unk_3C = (request.unk_3C & 0xF000) | (tech->element & 0xFFFE);
        if (((targetRecord->kindWord >> 8) & 2) != 0) {
            request.unk_3A = upper | 0x201;
        }
    }
    target->unk_230[1] = sefSpawnEffectFromRequest(&request);
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA8620);

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA88C0);

float func_00197168(float angle);

/* Three (time, value) key pairs handed to vectorRowsInit. */
extern f32 gRoboLookKeys[3][2];

/* Starts the vector rows of target along the attacker-to-target look direction and turns target to the reverse of it,
 * flipped back when it already faces within a quarter turn of it. */
void roboTargetStartVectorRows(BattleActor *attacker, BattleActor *target, f32 scale) {
    Vector4 look;
    Vector4 rotation;

    xglVectorLookRotation(&look, &attacker->position, &target->position);
    vectorRowsInit(&target->vectorRows, gRoboLookKeys, 3, &look, scale);
    rotation.x = 0.0f;
    rotation.y = look.y + PI_F;
    rotation.z = 0.0f;
    rotation.w = 1.0f;
    if (__builtin_fabsf(func_00197168(target->targetRotation.y - look.y)) < HALF_PI_F) {
        rotation.y += PI_F;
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
        - (ROBO_ACTOR_STATS(first)->percent / 100.0f
           + ROBO_ACTOR_STATS(second)->percent / 100.0f)
        < ROBO_NEAR_DISTANCE;
}

void roboAttackSeqResetPending(void) {
    RoboAttackSeq *attackSeq;

    attackSeq = roboAttackSeqGetState();
    queueClearCommands(attackSeq->targetActor);
    attackSeq->pendingCount = 0;
    attackSeq->pendingHandle = 0;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AA8E30);

s32 roboActorTableRelease(void) {
    CombatSession *actorTable;
    BattleActor *mainActor;
    CombatTarget *actorSlot;
    BattleActor *actor;
    BattleUnitSide *slotUnit;
    s32 loopCount;
    s32 actorCount;

    loopCount = 0;
    actorTable = battleRecordBlockGet();
    mainActor = roboBattleActorFindByUnit(actorTable->attackers[0].unit);
    battleActorStateSet(mainActor, 1, 0, 0);
    battleActorRequestSlotState(mainActor);
    actorCount = actorTable->targetCount;
    if (actorCount > 0) {
        actorSlot = actorTable->targets;
        do {
            slotUnit = actorSlot->unit;
            actorSlot += 1;
            loopCount += 1;
            actor = roboBattleActorFindByUnit(slotUnit);
            battleActorStateSet(actor, 1, 0, 0);
            battleActorRequestSlotState(actor);
            actorCount = actorTable->targetCount;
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

s32 roboAttackSeqIsStartReady(void) {
    RoboAttackSeq *attackSeq;
    attackSeq = roboAttackSeqGetState();
    if (attackSeq->startRequested != 0 && attackSeq->startDelayFrames <= 0 && soundSlotsAllFree() != 0) {
        return 1;
    }
    return 0;
}

s32 padPressedAll(PadRecord *, s32);
s32 sefActorFlagsGet(struct XenoActor *);
void seVoiceCursorSetEnable(s32);
void roboAttackSeqSetState(BattleActor *, s32);

void roboAttackSeqUpdateIdle(void) {
    PadRecord *padPort;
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
        if ((padPressedAll(padPort, PAD_CIRCLE) != 0) || (padPressedAll(padPort, PAD_CROSS) != 0)) {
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

void roboRecordShowActors(void) {
    RoboAttackSeq *attackSeq;
    CombatSession *recordBlock;
    BattleActor *mainActor;
    BattleActor *actor;
    s32 i;

    attackSeq = roboAttackSeqGetState();
    recordBlock = battleRecordBlockGet();
    mainActor = roboBattleActorFindByUnit(recordBlock->attackers[0].unit);
    for (i = 0; i < ROBO_BATTLE_UNIT_COUNT; i++) {
        actor = roboBattleUnitGet(i, gRoboSourceFile, 0x7FC);
        if (battleActorHasUnitHandle(actor) != 0) {
            battleActorHide(actor);
        }
    }
    battleActorApplyModeFlags(mainActor, 3);
    battleActorStateReset(mainActor, &attackSeq->requestTarget->position);
    for (i = 0; i < recordBlock->targetCount; i++) {
        actor = roboBattleActorFindByUnit(recordBlock->targets[i].unit);
        battleActorApplyModeFlags(actor, 3);
        battleActorStateReset(actor, &mainActor->position);
    }
}

extern const char gRoboAttackerAssert[];
extern const char gRoboRequestAssert[];
extern const char gRoboRequestAssertFormat[];
extern const char gRoboAttackSeqDefenderAssert[]; /* the assert message of a missing request target */
extern const char gRoboAttackSearchFailedFormat[]; /* the format of the failure report below */

/* Starts the attack actor's move script towards the request target, over the attack's move distance plus the actor's
 * stats percent / 100 less its distanceMargin; a failed start is reported with the assert printer. */
void roboAttackSeqStartAttackerScript(void) {
    RoboAttackSeq *attackSeq;
    MoveScriptParam param;
    s32 selectFlags;
    s32 oddUnit;

    attackSeq = roboAttackSeqGetState();
    if (attackSeq->attackActor == 0) {
        assertFailed(gRoboAttackerAssert, gRoboSourceFile, 0x817);
    }
    if (attackSeq->requestTarget == 0) {
        assertFailed(gRoboAttackSeqDefenderAssert, gRoboSourceFile, 0x818);
    }
    battleActorStateReset(attackSeq->attackActor, &attackSeq->requestTarget->position);
    /* The separate oddUnit local is a codegen device: selectFlags = (roboOrderGetCurrentUnit() & 1) != 0 loads
     * moveSelectBit1 and moveSelectBit3 later (6 words differ). */
    oddUnit = roboOrderGetCurrentUnit() & 1;
    selectFlags = oddUnit != 0;
    if (attackSeq->moveSelectBit1 != 0) {
        selectFlags |= MVS_SELECT_BIT_1;
    }
    if (attackSeq->moveSelectBit3 != 0) {
        selectFlags |= MVS_SELECT_BIT_3;
    }
    /* The category and distance are written as arguments: with both in locals 9 words differ. */
    moveScriptParamInit(&param, moveScriptCategoryGet(attackSeq->attackFlags), selectFlags,
                        &attackSeq->attackActor->position, &attackSeq->requestTarget->position,
                        ROBO_ACTOR_STATS(attackSeq->attackActor)->percent / 100.0f + attackSeq->moveDistance
                            - attackSeq->attackActor->distanceMargin);
    if (moveScriptStart(&attackSeq->attackActor->moveScript, &param) == 0) {
        func_001936A8(gRoboRequestAssert, gRoboSourceFile, 0x830, gRoboAttackSearchFailedFormat,
                      attackSeq->attackName, param.category, attackSeq->attackFlags);
    }
}

/* Builds the move script parameters for the attack on targetActor (from the target's position to the attacking
 * actor's) and starts the target's move script; a failed start is reported with the assert printer. */
void roboAttackSeqStartMoveScript(BattleActor *targetActor, s32 category) {
    RoboAttackSeq *attackSeq;
    MoveScriptParam param;

    attackSeq = roboAttackSeqGetState();
    if (attackSeq->attackActor == 0) {
        assertFailed(gRoboAttackerAssert, gRoboSourceFile, 0x83B);
    }
    if (targetActor == 0) {
        assertFailed(gRoboDefenderAssert, gRoboSourceFile, 0x83C);
    }
    battleActorStateReset(targetActor, &attackSeq->attackActor->position);
    moveScriptParamInit(&param, category, roboOrderGetCurrentUnit() & 1, &targetActor->position,
                    &attackSeq->attackActor->position, attackSeq->moveDistance);
    if (moveScriptStart(&targetActor->moveScript, &param) == 0) {
        func_00193730(gRoboRequestAssert, gRoboSourceFile, 0x850, gRoboRequestAssertFormat, attackSeq->attackName, param.category,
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

/* Sets up the attack flags from the two actors (range, which is higher) and the slot record, and from them the move distance: 0 for a near attack with REFRESH_ON_DONE, or near and level without it, else ROBO_ATTACK_MOVE_DISTANCE. categoryBit gets 3 or 2.
 * The early returns are a codegen device: one combined condition with an if/else around the distance differs by 13
 * words. */
void roboAttackSeqSetupFlags(BattleActor *first, BattleActor *second, CombatCommand *slotRecord) {
    RoboAttackSeq *attackSeq;
    s32 flags;
    s32 mode;

    attackSeq = roboAttackSeqGetState();
    flags = roboActorsAreNear(first, second) != 0 ? ROBO_ATTACK_FLAG_NEAR : 0;
    mode = 2;
    switch (moveScriptDiffHeightGet(second->position.y - first->position.y)) {
    case MVS_DIFFHEIGHT_DOWN:
        flags |= ROBO_ATTACK_FLAG_TARGET_BELOW;
        break;
    case MVS_DIFFHEIGHT_UP:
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
            attackSeq->moveDistance = 0.0f;
            return;
        }
    } else if ((flags & (ROBO_ATTACK_FLAG_NEAR | ROBO_ATTACK_FLAG_TARGET_ABOVE | ROBO_ATTACK_FLAG_TARGET_BELOW)) == ROBO_ATTACK_FLAG_NEAR) {
        attackSeq->moveDistance = 0.0f;
        return;
    }
    attackSeq->moveDistance = ROBO_ATTACK_MOVE_DISTANCE;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu078", func_00AAB400);
