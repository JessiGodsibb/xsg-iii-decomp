/*
 * OV02 original TU 78: 0x00aa7890..0x00aab628 (43 functions)
 */
#include "common.h"
#include "quadword.h"
#include "main/assert_fail.h"
#include "ov02/robo_param.h"
#include "ov02/calc_hit.h"
#include "ov02/battle_data_records.h"
#include "ov02/movescript.h"
#include "ov02/robo.h"
#include "ov02/robo_motion.h"
#include "ov02/robo_cmd.h"
#include "ov02/robo_menu.h"
#include "ov02/robo_res.h"
#include "ov02/sound_effect.h"
#include "ov02/robo_attackseq.h"
#include "ov02/robo_battle.h"
#include "ov02/battle_text.h"
#include "main/tu118.h"
#include "main/xgl_matrix_stack.h"
#include "main/tu007.h"
#include "ov02/kaogura.h"
#include "ov02/robo_order.h"
#include "main/runtime.h"

/* The type of its definition in main/xgl_2.c; not declared in xgl_2.h: that header redefines the struct XglCamera of
 * main/tu237.h, and main/filter.c needs a u32 declaration (1 byte differs with this one). */
unsigned short xglSRand(void);

void scSampleEnableSet();
extern const char gRoboSourceFile[];
const char gRoboSourceFile[32] = "robo_attackseq_state.euc.c";
void roboRecordShowActors(void);

/* Moves actor to its home position at its current height and the unit in the slot of actor->unitIndex to that unit's
 * own home position, then submits the queued command (type 0). */
void roboCommandSubmitFromHome(BattleActor *actor) {
    extern void roboCommandSubmit();
    RoboCommandInfo commandInfo;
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
    queueGetCommandInfo(actor, queueGetCurrent(actor), &commandInfo);
    queueAdvance(actor);
    roboCommandSubmit(0, actor, otherActor, tech, commandInfo.name, 0, 0, queueAtStart, 1);
    scSampleEnableSet();
    roboRecordShowActors();
}

/* The two words ahead of the pending command, cleared together. The do/while is a codegen device: written as plain
 * statements (or as a static inline function) the scheduler lets the restore of ra move ahead of the stores:
 * roboAttackSeqBeginTargetScript differs by 3 words and roboAttackSeqBeginAttackStart by 4. */
#define ROBO_ATTACK_SEQ_CLEAR_PENDING(seq) \
    do { \
        (seq)->pendingCount = 0; \
        (seq)->pendingHandle = 0; \
    } while (0)


/* Submits the queued command of commandUnit as kind 1: its current queue entry is looked up, advanced and sent to
 * roboCommandSubmit with the unit handle of the unit at its unitIndex. */
void roboCommandSubmitQueued(BattleActor *commandUnit) {
    extern void roboCommandSubmit();
    RoboCommandInfo commandInfo;
    s32 techNumber;
    CombatCommand *tech;
    s32 queueAtStart;
    void *unitHandle;
    s32 queueIndex;
    s32 queueIndexAgain;

    unitHandle = roboBattleUnitGet(commandUnit->unitIndex, gRoboSourceFile, 0xA7);
    queueIndex = queueGetCurrent(commandUnit);
    techNumber = queueGetTechNumber(commandUnit, queueIndex);
    queueAtStart = queueIsAtStart(commandUnit);
    tech = roboParamTouchEntry(techNumber);
    queueIndexAgain = queueGetCurrent(commandUnit);
    queueGetCommandInfo(commandUnit, queueIndexAgain, &commandInfo);
    queueAdvance(commandUnit);
    roboCommandSubmit(1, commandUnit, unitHandle, tech, commandInfo.name, 0, 0, queueAtStart, 0);
    scSampleEnableSet();
    roboRecordShowActors();
}

s32 roboKeyRecordStat(BattleActor *, s32);

/* Submits the action of paramIndex (kind 2) through its action entry; a missing entry is an assert. */
void roboCommandSubmitLookup(BattleActor *commandUnit, s32 paramIndex) {
    extern s32 roboCommandSubmit(s32, void *, s32, s32, char *, s32, s32, s32, s32);
    char *submitExtra;
    void *unitHandle;
    s32 keyRecord;
    void *actionHandle;

    unitHandle = roboBattleUnitGet(commandUnit->unitIndex, gRoboSourceFile, 0xBC);
    keyRecord = roboKeyRecordStat(commandUnit, paramIndex);
    submitExtra = battleActionEntryTextGet(keyRecord, 0);
    actionHandle = battleActionEntryGet(keyRecord);
    if (actionHandle == 0) {
        assertFailed("pSpec", gRoboSourceFile, 0xC1);
    }
    queueAdvance(commandUnit);
    roboCommandSubmit(2, commandUnit, unitHandle, actionHandle, submitExtra, 0, keyRecord, 0, 0);
}

/* Submits the battle slot of commandTargetIndex (kind 3); a missing slot is an assert. */
void roboCommandSubmitSlot(BattleActor *commandUnit) {
    extern s32 roboCommandSubmit(s32, void *, s32, void *, char *, s32, s32, s32, s32);
    CombatCommand *battleSlot;
    char *submitExtra;
    void *unitHandle;

    unitHandle = roboBattleUnitGet(commandUnit->secondarySlot, gRoboSourceFile, 0xCB);
    battleSlot = battleSlotGet(commandUnit->commandTargetIndex);
    submitExtra = battleSlotTextGet(commandUnit->commandTargetIndex, 0);
    if (battleSlot == 0) {
        assertFailed("pItem", gRoboSourceFile, 0xCF);
    }
    queueAdvance(commandUnit);
    roboCommandSubmit(3, commandUnit, unitHandle, battleSlot, submitExtra, commandUnit->commandTargetIndex, 0, 0, 0);
    roboRecordShowActors();
}

/* Handler that does nothing. */
void roboEmptyCallback(void) {
}

/* Status callback that reports no status. */
s32 roboStatusNone(void) {
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq_state", func_00AA7C28);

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

void roboAttackSeqBeginTargetScript(void);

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
        roboAttackSeqBeginTargetScript();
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
    BattleActor *battleActor;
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
                    battleActor = roboBattleUnitGet(i, gRoboSourceFile, 0x1E3);
                    if (battleActorHasUnitHandle(battleActor) != 0) {
                        if (i >= 0 && i < ROBO_BATTLE_PLAYER_COUNT) {
                            ROBO_ACTOR_STATS(battleActor)->hitRate = 99;
                        } else {
                            ROBO_ACTOR_STATS(battleActor)->evadeRate = 0;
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
/* Frames the idle counter runs before the start buttons (circle, cross) are polled. */
#define ROBO_IDLE_INPUT_FRAMES 0x14
/* roboActorsHaveHeightGap: the low actor must be below ROBO_GROUND_HEIGHT, and the high actor at least
 * ROBO_ABOVE_HEIGHT above it. */
#define ROBO_GROUND_HEIGHT 4.0f
#define ROBO_ABOVE_HEIGHT 10.0f

s32 roboActorsHaveHeightGap(BattleActor *lowActor, BattleActor *highActor) {
    if (curActorModeIsOneOrTwo(roboBattleStateBlockGet()) != 0) {
        return 0;
    }
    if (lowActor->position.y >= ROBO_GROUND_HEIGHT) {
        return 0;
    }
    if (highActor->position.y - lowActor->position.y < ROBO_ABOVE_HEIGHT) {
        return 0;
    }
    return 1;
}

void roboAttackSeqBeginTargetScript(void) {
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
void roboAttackSeqSetupFlags(BattleActor *firstActor, BattleActor *secondActor, CombatCommand *slotCommand);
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
    RoboCommandInfo commandInfo;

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
    queueGetCommandInfo(requestTarget, commandId, &commandInfo);
    attackSeq->attackActor = requestTarget;
    attackSeq->tech = tech;
    attackSeq->attackName = commandInfo.name;
    attackSeq->requestTarget = previousActor;
    attackSeq->unk_20 = 0;
    attackSeq->moveDistance = 0.0f;
    battleActorStateSet(requestTarget, 1, 0, 0);
    battleActorStateSet(previousActor, 1, 0, 0);
    roboAttackSeqSetupFlags(attackSeq->attackActor, attackSeq->requestTarget, attackSeq->tech);
    func_00AA8E30(1);
    seStartDefaultVoice(0x23);
    battleEntryStartWithMode(commandInfo.name, attackSeq->attackActor, actionFlags);
}

void roboAttackSeqStartSwappedFlagsOne(void) {
    roboAttackSeqStartSwapped(1);
}

void roboAttackSeqBeginAttackStart(void) {
    RoboAttackSeq *attackSeq;
    CombatSession *recordBlock;

    attackSeq = roboAttackSeqGetState();
    recordBlock = battleRecordBlockGet();
    recordBlock->phase = 2;
    attackSeq->bonusState = 1;
    attackSeq->attackStartPending = 1;
    ROBO_ATTACK_SEQ_CLEAR_PENDING(attackSeq);
}

void roboAttackSeqStartSwappedFlagsTwo(void) {
    roboAttackSeqStartSwapped(2);
}

void sefObjectSetStateIdle(SefSpawnRequest *request);
s32 sefSpawnEffectFromRequest(SefSpawnRequest *request);
s32 func_00AA6E88(BattleActor *actor, CombatCommand *tech);

/* Spawns the effect of an attack from actor to target: the request takes both motion actors, the attack's effect
 * group, the actor's members and the target's percent. targetSlot->kindWord (+0x10) selects the request flags. */
void roboAttackSpawnEffect(BattleActor *actor, BattleActor *targetActor, CombatCommand *tech, CombatTarget *targetSlot) {
    SefSpawnRequest spawnRequest;

    if (targetActor == 0) {
        assertFailed("pDefender", gRoboSourceFile, 0x29F);
    }
    sefObjectSetStateIdle(&spawnRequest);
    spawnRequest.actor = actor->battleUnit != 0 ? (s32) actor->battleUnit->motionActor : 0;
    spawnRequest.target = targetActor->battleUnit != 0 ? (s32) targetActor->battleUnit->motionActor : 0;
    spawnRequest.groupId = (func_00AA6E88(actor, tech) << 0xC) | tech->eventId;
    spawnRequest.children[0] = (s32) actor->members[0];
    spawnRequest.children[1] = (s32) actor->members[1];
    spawnRequest.children[2] = (s32) actor->members[3];
    spawnRequest.spawnCounter = ROBO_ACTOR_STATS(targetActor)->percent / 2;
    if ((targetSlot->kindWord & 0xFF) == 0) {
        spawnRequest.unk_3A &= 0xFF00;
    } else {
        /* Plain form: spawnRequest.unk_3A & 0xFF00 written into both unk_3A stores; the original keeps that value in one
         * register, so the masked high byte is a named local (the plain form differed by 3 words). */
        unsigned short upper = spawnRequest.unk_3A & 0xFF00;
        spawnRequest.unk_3A = upper | 1;
        spawnRequest.unk_3C = (spawnRequest.unk_3C & 0xF000) | (tech->element & 0xFFFE);
        if (((targetSlot->kindWord >> 8) & 2) != 0) {
            spawnRequest.unk_3A = upper | 0x201;
        }
    }
    targetActor->unk_230[1] = sefSpawnEffectFromRequest(&spawnRequest);
}

const char gRoboAttackSeqTecAssertText[16] = "pAS->pTec";

const char gRoboAttackSeqZeroText[8] = "0";

/* JP: %s 未対応アトリビュート pDef->hitAtr 0x%X
 * EN: %s: unsupported attribute pDef->hitAtr 0x%X */
const char gRoboAttackSeqUnsupportedAtrFormat[48] = "%s \xcc" "\xa4" "\xc2" "\xd0" "\xb1" "\xfe" "\xa5" "\xa2" "\xa5" "\xc8" "\xa5" "\xea" "\xa5" "\xd3" "\xa5" "\xe5" "\xa1" "\xbc" "\xa5" "\xc8" " pDef->hitAtr 0x%X";

/* JP: %s スーパーノックバック scale:%f
 * EN: %s: super knockback scale:%f */
const char gRoboAttackSeqSuperKnockbackFormat[40] = "%s \xa5" "\xb9" "\xa1" "\xbc" "\xa5" "\xd1" "\xa1" "\xbc" "\xa5" "\xce" "\xa5" "\xc3" "\xa5" "\xaf" "\xa5" "\xd0" "\xa5" "\xc3" "\xa5" "\xaf" " scale:%f";

const char gRoboAttackSeqThinkName[8] = "think";

/* JP: %s ノックバック禁止技 scale:%f
 * EN: %s: knockback-prohibited move scale:%f */
const char gRoboAttackSeqNoKnockbackFormat[32] = "%s \xa5" "\xce" "\xa5" "\xc3" "\xa5" "\xaf" "\xa5" "\xd0" "\xa5" "\xc3" "\xa5" "\xaf" "\xb6" "\xd8" "\xbb" "\xdf" "\xb5" "\xbb" " scale:%f";

const f32 gRoboLookKeys[3][2] = {
    { 0.0f, 0.0f },
    { 5.0f, 3.5f },
    { 10.0f, 5.0f },
};

const f32 gRoboAttackSeqOffsetVector[4] = {
    0.0f, 0.0f, -40.0f, 1.0f,
};

const char gRoboAttackSeqAttackerCountAssertText[48] = "pAS->nAttackerCurrent + 1 < pAS->nAttackerNum";

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq_state", func_00AA8620);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq_state", func_00AA88C0);

float func_00197168(float angle);

/* Three (time, value) key pairs handed to vectorRowsInit. */
extern const f32 gRoboLookKeys[3][2];

/* Starts the vector rows of target along the attacker-to-target look direction and turns target to the reverse of it,
 * flipped back when it already faces within a quarter turn of it. */
void roboTargetStartVectorRows(BattleActor *attacker, BattleActor *targetActor, f32 scale) {
    Vector4 look;
    Vector4 rotation;

    xglVectorLookRotation(&look, &attacker->position, &targetActor->position);
    vectorRowsInit(&targetActor->vectorRows, gRoboLookKeys, 3, &look, scale);
    rotation.x = 0.0f;
    rotation.y = look.y + PI_F;
    rotation.z = 0.0f;
    rotation.w = 1.0f;
    if (__builtin_fabsf(func_00197168(targetActor->targetRotation.y - look.y)) < HALF_PI_F) {
        rotation.y += PI_F;
    }
    battleActorSetRotation(targetActor, &rotation);
}

s32 roboSetActive(s32);

void roboBattleClearMode(void) {
    roboSetActive(0);
}

float xglPointLengthXZ(Vector4 *from, Vector4 *to);

/* Returns whether the gap between the two actors, less both radii (percent / 100), is below ROBO_NEAR_DISTANCE. */
s32 roboActorsAreNear(BattleActor *firstActor, BattleActor *secondActor) {
    f32 distance;

    distance = xglPointLengthXZ(&firstActor->position, &secondActor->position);
    return distance
        - (ROBO_ACTOR_STATS(firstActor)->percent / 100.0f
           + ROBO_ACTOR_STATS(secondActor)->percent / 100.0f)
        < ROBO_NEAR_DISTANCE;
}

void roboAttackSeqResetPending(void) {
    RoboAttackSeq *attackSeq;

    attackSeq = roboAttackSeqGetState();
    queueClearCommands(attackSeq->targetActor);
    attackSeq->pendingCount = 0;
    attackSeq->pendingHandle = 0;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq_state", func_00AA8E30);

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

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq_state", func_00AA9608);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq_state", func_00AA98D8);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq_state", func_00AA9BF0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq_state", func_00AAA0F8);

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
    } else if (idleFrame < ROBO_IDLE_INPUT_FRAMES) {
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

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq_state", func_00AAA690);

/* The states of the attack sequence, indexed by stateIndex. */
/* Selects the handler of stateIndex, falling back to entry 0; file and line are unused. The entries are copied member
 * by member: a struct assignment compiles to unaligned doubleword moves (46 words instead of 39). */
void roboAttackSeqSelectState(s32 stateIndex, s32 idleFrameValue, const char *file, s32 line) {
    extern RoboAttackSeqHandler gRoboAttackSeqStates[ROBO_ATTACK_SEQ_STATE_COUNT];
    RoboAttackSeq *attackSeq;
    s32 i;

    attackSeq = roboAttackSeqGetState();
    roboEmptyCallback();
    attackSeq->idleFrames = idleFrameValue;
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

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq_state", roboCommandSubmit);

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


void roboAttackSeqPoll(void);
void func_00AA9608(void);
void func_00AA98D8(void);
void func_00AA9BF0(void);
void func_00AAA0F8(void);
void func_00AAA690(void);
void roboAttackSeqUpdateIdle(void);

extern const char gRoboAttackSeqStateDeactiveName[];
extern const char gRoboAttackSeqStateSpecialLoadingName[];
extern const char gRoboAttackSeqStateItemLoadingName[];
extern const char gRoboAttackSeqStateAttackStartName[];
extern const char gRoboAttackSeqStateAttackHitName[];
extern const char gRoboAttackSeqStateCombinationStartName[];
extern const char gRoboAttackSeqStateAnalyzeName[];

const RoboAttackSeqHandler gRoboAttackSeqStates[ROBO_ATTACK_SEQ_STATE_COUNT] = {
    { roboAttackSeqPoll, gRoboAttackSeqStateDeactiveName },
    { func_00AA9608, gRoboAttackSeqStateSpecialLoadingName },
    { func_00AA98D8, gRoboAttackSeqStateItemLoadingName },
    { func_00AA9BF0, gRoboAttackSeqStateAttackStartName },
    { func_00AAA0F8, gRoboAttackSeqStateAttackHitName },
    { func_00AAA690, gRoboAttackSeqStateCombinationStartName },
    { roboAttackSeqUpdateIdle, gRoboAttackSeqStateAnalyzeName },
};

const char gRoboAttackSeqStateAnalyzeName[24] = "as_state_analyze";

const char gRoboAttackSeqStateCombinationStartName[32] = "as_state_combination_start";

const char gRoboAttackSeqStateAttackHitName[24] = "as_state_attack_hit";

const char gRoboAttackSeqStateAttackStartName[24] = "as_state_attack_start";

const char gRoboAttackSeqStateItemLoadingName[24] = "as_state_item_loading";

const char gRoboAttackSeqStateSpecialLoadingName[32] = "as_state_special_loading";

const char gRoboAttackSeqStateDeactiveName[24] = "as_state_deactive";

const char gRoboAttackSeqTrgInfoFormat[16] = "trgInfo 0x%X";


/* Starts the attack actor's move script towards the request target, over the attack's move distance plus the actor's
 * stats percent / 100 less its distanceMargin; a failed start is reported with the assert printer. */
void roboAttackSeqStartAttackerScript(void) {
    RoboAttackSeq *attackSeq;
    MoveScriptParam moveParam;
    s32 selectFlags;
    s32 oddUnit;

    attackSeq = roboAttackSeqGetState();
    if (attackSeq->attackActor == 0) {
        assertFailed("pAS->pAttacker", gRoboSourceFile, 0x817);
    }
    if (attackSeq->requestTarget == 0) {
        assertFailed("pAS->pDefender", gRoboSourceFile, 0x818);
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
    moveScriptParamInit(&moveParam, moveScriptCategoryGet(attackSeq->attackFlags), selectFlags,
                        &attackSeq->attackActor->position, &attackSeq->requestTarget->position,
                        ROBO_ACTOR_STATS(attackSeq->attackActor)->percent / 100.0f + attackSeq->moveDistance
                            - attackSeq->attackActor->distanceMargin);
    if (moveScriptStart(&attackSeq->attackActor->moveScript, &moveParam) == 0) {
        /* JP: bSuccess攻撃行動の検索に失敗 %s cate:%d flag:0x%X
         * EN: bSuccess: attack action search failed %s cate:%d flag:0x%X */
        func_001936A8("bSuccess", gRoboSourceFile, 0x830, "\271\266\267\342\271\324\306\260\244\316\270\241\272\367\244\313\274\272\307\324 %s cate:%d flag:0x%X",
                      attackSeq->attackName, moveParam.category, attackSeq->attackFlags);
    }
}

/* Builds the move script parameters for the attack on targetActor (from the target's position to the attacking
 * actor's) and starts the target's move script; a failed start is reported with the assert printer. */
void roboAttackSeqStartMoveScript(BattleActor *targetActor, s32 category) {
    RoboAttackSeq *attackSeq;
    MoveScriptParam moveParam;

    attackSeq = roboAttackSeqGetState();
    if (attackSeq->attackActor == 0) {
        assertFailed("pAS->pAttacker", gRoboSourceFile, 0x83B);
    }
    if (targetActor == 0) {
        assertFailed("pDefender", gRoboSourceFile, 0x83C);
    }
    battleActorStateReset(targetActor, &attackSeq->attackActor->position);
    moveScriptParamInit(&moveParam, category, roboOrderGetCurrentUnit() & 1, &targetActor->position,
                    &attackSeq->attackActor->position, attackSeq->moveDistance);
    if (moveScriptStart(&targetActor->moveScript, &moveParam) == 0) {
        /* JP: bSuccess回避行動の検索に失敗 %s cate:%d flag:0x%X
         * EN: bSuccess: evasion action search failed %s cate:%d flag:0x%X */
        func_00193730("bSuccess", gRoboSourceFile, 0x850, "\262\363\310\362\271\324\306\260\244\316\270\241\272\367\244\313\274\272\307\324 %s cate:%d flag:0x%X", attackSeq->attackName, moveParam.category,
                      attackSeq->categoryBit);
    }
}

void roboAttackSeqStart(BattleActor *targetActor) {
    if (targetActor == 0) {
        assertFailed("pOld", gRoboSourceFile, 0x856);
    }
    battleActorReset(targetActor);
    battleActorStateReset(targetActor, 0);
}

/* Sets up the attack flags from the two actors (range, which is higher) and the slot record, and from them the move distance: 0 for a near attack with REFRESH_ON_DONE, or near and level without it, else ROBO_ATTACK_MOVE_DISTANCE. categoryBit gets 3 or 2.
 * The early returns are a codegen device: one combined condition with an if/else around the distance differs by 13
 * words. */
void roboAttackSeqSetupFlags(BattleActor *firstActor, BattleActor *secondActor, CombatCommand *slotCommand) {
    RoboAttackSeq *attackSeq;
    s32 attackFlags;
    s32 categoryBit;

    attackSeq = roboAttackSeqGetState();
    attackFlags = roboActorsAreNear(firstActor, secondActor) != 0 ? ROBO_ATTACK_FLAG_NEAR : 0;
    categoryBit = 2;
    switch (moveScriptDiffHeightGet(secondActor->position.y - firstActor->position.y)) {
    case MVS_DIFFHEIGHT_DOWN:
        attackFlags |= ROBO_ATTACK_FLAG_TARGET_BELOW;
        break;
    case MVS_DIFFHEIGHT_UP:
        attackFlags |= ROBO_ATTACK_FLAG_TARGET_ABOVE;
        break;
    }
    if ((slotCommand->flags & BATTLE_SLOT_REFRESH_ON_DONE) != 0) {
        attackFlags |= ROBO_ATTACK_FLAG_REFRESH_ON_DONE;
        categoryBit = 3;
    }
    attackSeq->categoryBit = categoryBit;
    attackSeq->attackFlags = attackFlags;
    if ((attackFlags & ROBO_ATTACK_FLAG_REFRESH_ON_DONE) != 0) {
        if ((attackFlags & ROBO_ATTACK_FLAG_NEAR) != 0) {
            attackSeq->moveDistance = 0.0f;
            return;
        }
    } else if ((attackFlags & (ROBO_ATTACK_FLAG_NEAR | ROBO_ATTACK_FLAG_TARGET_ABOVE | ROBO_ATTACK_FLAG_TARGET_BELOW)) == ROBO_ATTACK_FLAG_NEAR) {
        attackSeq->moveDistance = 0.0f;
        return;
    }
    attackSeq->moveDistance = ROBO_ATTACK_MOVE_DISTANCE;
}

/* JP: 自分より遅い敵を発見
 * EN: Found an enemy slower than self */
const char gRoboAttackSeqSlowerEnemyFoundText[24] = "\xbc" "\xab" "\xca" "\xac" "\xa4" "\xe8" "\xa4" "\xea" "\xc3" "\xd9" "\xa4" "\xa4" "\xc5" "\xa8" "\xa4" "\xf2" "\xc8" "\xaf" "\xb8" "\xab" "";

/* JP: 自分より遅い敵がいないので若い順に決定
 * EN: No enemy slower than self, so chosen in youngest-first order */
const char gRoboAttackSeqYoungestOrderText[40] = "\xbc" "\xab" "\xca" "\xac" "\xa4" "\xe8" "\xa4" "\xea" "\xc3" "\xd9" "\xa4" "\xa4" "\xc5" "\xa8" "\xa4" "\xac" "\xa4" "\xa4" "\xa4" "\xca" "\xa4" "\xa4" "\xa4" "\xce" "\xa4" "\xc7" "\xbc" "\xe3" "\xa4" "\xa4" "\xbd" "\xe7" "\xa4" "\xcb" "\xb7" "\xe8" "\xc4" "\xea" "";

/* JP: %s 攻撃対象変更 next:%d
 * EN: %s attack target changed, next:%d */
const char gRoboAttackSeqTargetChangeFormat[24] = "%s \xb9" "\xb6" "\xb7" "\xe2" "\xc2" "\xd0" "\xbe" "\xdd" "\xca" "\xd1" "\xb9" "\xb9" " next:%d";

INCLUDE_ASM("asm/nonmatchings/ov02/robo_attackseq_state", func_00AAB400);
