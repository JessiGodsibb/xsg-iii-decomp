/*
 * OV02 original TU 44: 0x00a8fb00..0x00a914d0 (36 functions)
 */
#include "common.h"
#include "main/tu361.h"
#include "main/battle_shared.h"
#include "ov02/tu006.h"
#include "ov02/tu061.h"
#include "ov02/tu009.h"
#include "ov02/tu044.h"
#include "ov02/tu030.h"
#include "ov02/tu011.h"
#include "ov02/tu041.h"
#include "ov02/tu048.h"
#include "ov02/boost_gauge.h"
#include "ov02/tu000.h"
#include "ov02/tu003.h"
#include "main/tu176.h"
#include "ov02/tu060.h"
#include "ov02/tu071.h"
#include "ov02/tu050.h"
#include "ov02/tu052.h"
#include "ov02/tu053.h"
#include "ov02/tu024.h"
#include "ov02/tu042.h"
#include "ov02/mons_slot.h"
#include "ov02/tu023.h"
#include "ov02/tu010.h"
#include "ov02/tu004.h"
#include "ov02/unit_tbl.h"
#include "ov02/tu045.h"

extern MonsQueuedCommand monsCommandSlots[];
extern MonsStep monsSecondaryCommandSlots[];
extern CommandQueue monsCommandQueueCursor;
extern s32 monsCommandQueueStorage;
extern CommandQueue monsSecondaryCommandQueueCursor;
extern s32 monsSecondaryCommandQueueStorage;
void *memset(void *destination, int value, unsigned int count);
void monsCommandQueuesInit(void) {
    memset(&monsCommandQueueCursor, 0, 0x20);
    memset(&monsCommandQueueStorage, 0, 0x500);
    memset(&monsCommandSlots, 0, 0x600);
    commandQueueInit(&monsCommandQueueCursor, &monsCommandQueueStorage, 0x40);
    memset(&monsSecondaryCommandQueueCursor, 0, 0x20);
    memset(&monsSecondaryCommandQueueStorage, 0, 0x3C0);
    memset(&monsSecondaryCommandSlots, 0, 0x540);
    commandQueueInit(&monsSecondaryCommandQueueCursor, &monsSecondaryCommandQueueStorage, 0x30);
}

void monsCommandPush(CommandQueue *cursor, MonsQueuedCommand *commandData) {
    commandQueuePush(cursor, 0);
    monsCommandSlots[cursor->limit] = *commandData;
}

MonsQueuedCommand *monsCommandSlotFor(CommandQueue *cursor) {
    MonsQueuedCommand *commandSlot;

    commandSlot = commandQueueNext(cursor);
    if (commandSlot != 0) {
        commandSlot = &monsCommandSlots[cursor->cursor];
    }
    return commandSlot;
}

MonsQueuedCommand *monsCommandPop(CommandQueue *cursor) {
    MonsQueuedCommand *commandSlot;

    commandSlot = commandQueueNext(cursor);
    if (commandSlot == 0) {
        return 0;
    }
    return &monsCommandSlots[cursor->cursor++];
}

void monsSecondaryCommandPush(CommandQueue *queue, MonsStep *source) {
    commandQueuePush(queue, 0);
    monsSecondaryCommandSlots[queue->limit] = *source;
}

MonsStep *monsSecondaryEntryFor(CommandQueue *cursor) {
    MonsStep *secondaryCommandSlot;

    secondaryCommandSlot = commandQueueNext(cursor);
    if (secondaryCommandSlot != 0) {
        secondaryCommandSlot = &monsSecondaryCommandSlots[cursor->cursor];
    }
    return secondaryCommandSlot;
}

MonsStep *monsSecondaryCommandPop(CommandQueue *cursor) {
    if (commandQueueNext(cursor) == 0) {
        return 0;
    }
    return &monsSecondaryCommandSlots[cursor->cursor++];
}

void monsCommandQueueAdd(BattleUnit *unit, BattleCommand *command) {
    MonsQueuedCommand entry;

    /* Stored as an int: a pointer store changes the order of the copy. */
    *(s32 *) &entry.unit = (s32) unit;
    entry.command = *command;
    monsCommandPush(&monsCommandQueueCursor, &entry);
}

s32 monsSlotQueueEmpty(void) {
    return monsCommandSlotFor(&monsCommandQueueCursor) == 0;
}

s32 battleSetPendingFlag(s32);

s32 monsCommandQueueRun(void)
{
    MonsActionArgs info;
    BattleUnitCommand arguments;
    MonsSwapArgs event;
    BattleUnit *list[4];
    BattleUnit **units;
    MonsQueuedCommand *queued;
    s32 count;
    s32 i;
    BattleUnit *unit;

    queued = monsCommandPop(&monsCommandQueueCursor);
    if (queued == 0) {
        return 0;
    }
    unit = queued->unit;
    if (!(unit->targetingFlags & BATTLE_UNIT_UNTARGETABLE)) {
        switch (queued->command.kind) {
        case 3:
        case 4:
        case 5:
            if (queued->command.kind == 3) {
                if (calcStatGet(queued->unit, 0, 0x400) != 0) {
                    ov02SetEventFlag(stringTableGet(0x3F));
                    arguments.command = 0x14;
                    unitCommandQueuePush(queued->unit, &arguments);
                    break;
                }
                if (unitRecordSlotUsable(queued->unit, queued->command.argument) == 0) {
                    ov02SetEventFlag(stringTableGet(0x40));
                    arguments.command = 0x14;
                    unitCommandQueuePush(queued->unit, &arguments);
                    break;
                }
            }
            info.kind = queued->command.kind;
            info.id = queued->command.argument;
            info.unit = (s32) queued->unit;
            monsSecondaryAddCommand(0xB, &info);
            monsSecondaryAddCommand(0xA, 0);
            monsSecondaryAddCommand(0xC, &info);
            monsSecondaryAddCommand(0xD, 0);
            unit = queued->unit;
            /* fall through */
        case 1:
        case 2:
            monsSessionStart(unit, &queued->command);
            break;
        case 6:
            monsSecondaryAddRequest(queued->unit, &queued->command);
            list[0] = queued->unit;
            monsSecondaryAddCommand(2, list);
            event.entryId = queued->command.argument;
            event.slot = queued->unit->stats->tblSlot;
            event.x = queued->unit->stats->targetX;
            event.z = queued->unit->stats->targetZ;
            monsSecondaryAddVector(8, &event);
            monsSecondaryAddCommand(0xA, 0);
            monsSecondaryAddVector(9, &event);
            monsSecondaryAddCommand(0xD, 0);
            monsSecondaryAddVector(0xE, &event);
            arguments.command = 0xA;
            monsSecondaryAddRequest(queued->unit, (BattleCommand *) &arguments);
            monsSecondaryAddVector(0xF, &event);
            monsLinkActorToTarget(event.entryId, queued->unit->stats->lookupKey);
            battleSetPendingFlag(1);
            break;
        case 9:
            monsSecondaryAddRequest(queued->unit, &queued->command);
            monsSecondaryAddCommand(6, 0);
            monsSecondaryAddCommand(5, 0);
            monsSecondaryAddCommand(7, 0);
            monsSecondaryAddCommand(4, 0);
            break;
        case 7:
            count = unitTblGet(queued->unit->stats->lookupKey >= BATTLE_UNIT_COUNT, &units);
            for (i = 0; i < count; i++) {
                if (units[i] != 0 && !(units[i]->targetingFlags & BATTLE_UNIT_UNTARGETABLE)) {
                    monsSecondaryAddRequest(units[i], &queued->command);
                }
            }
            ov02PendingCommit();
            ov02SetEventFlag(stringTableGet(0xD));
            break;
        default:
            monsSecondaryAddRequest(queued->unit, &queued->command);
            break;
        }
    }
    return 1;
}

void monsLinkActorToTarget(s32 actorEntryId, s32 targetActorHandle) {
    s32 actorSlotIndex;
    s32 targetActorSlotIndex;

    actorSlotIndex = battleRosterEntryIdIndexGet(actorEntryId);
    targetActorSlotIndex = battleRosterEntryIdIndexGet(targetActorHandle);
    if ((actorSlotIndex != -1) && (targetActorSlotIndex != -1)) {
        battleRosterEntrySwap(actorSlotIndex, targetActorSlotIndex, 0);
    }
}

void scratchpadClearSendCmd29(void);

void monsSessionBegin(void) {
    scratchpadClearSendCmd29();
    seVoiceStartDefaultCall(0x23);
    battleSetPendingFlag(1);
}

s32 slotStateActive(void);
s32 slotStateInactive(void);

s32 monsSessionTryEnd(void) {
    if ((slotStateActive() == 0) && (slotStateInactive() != 0)) {
        battleSetPendingFlag(0);
        return 1;
    }
    return 0;
}

void monsSessionStart(BattleUnit *unit, BattleCommand *request)
{
    BattleUnit *units[4];
    BattleUnitCommand arguments;
    CombatSession *session;
    Combatant *entry;

    session = battleRecordBlockGet();
    units[0] = unit;
    monsSecondaryAddCommand(2, units);
    session->phase = 0;
    entry = &session->attackers[session->count++];
    entry->unit = unit;
    entry->commandKind = request->kind;
    entry->commandId = request->argument;
    entry->command = (CombatCommand *) request->command;
    if (monsSessionStep(entry, (BattleUnit *) request->target) == 0) {
        return;
    }
    switch (request->kind) {
    case 1:
        if (!(entry->command->flags & 0x20)) {
            arguments.command = 0x16;
            unitCommandQueuePush(unit, &arguments);
        }
        break;
    case 2:
        arguments.command = 0x13;
        unitCommandQueuePush(unit, &arguments);
        unitTargetApplySecondary(unit);
        break;
    case 3:
        arguments.command = 0x14;
        arguments.code = request->argument;
        unitCommandQueuePush(unit, &arguments);
        unitTargetApplyLatched(unit);
        break;
    case 4:
        arguments.command = 0x15;
        arguments.code = request->argument;
        arguments.arg.wait = request->target;
        unitCommandQueuePush(unit, &arguments);
        unitTargetApplyLatchedSecond(unit);
        break;
    }
    monsSecondaryAddRequest(unit, request);
    if (combatSessionTargetEvades(session) != 0) {
        session->unk_42C = 1;
        monsSessionSetMisses();
    } else {
        monsSessionSetOutcomes();
    }
    monsSecondaryAddCommand(3, 0);
    unitPayCommandCost(unit, request);
}

void monsSessionSetOutcomes(void)
{
    CombatSession *record;
    Combatant *unit;
    s32 i;

    i = 0;
    record = battleRecordBlockGet();
    unit = record->attackers;
    for (; i < record->targetCount; i++) {
        battleUnitSetValueByKind(unit, &record->targets[i]);
    }
}

void monsSessionSetMisses(void) {
    CombatSession *block;
    CombatTarget *entry;
    s32 value;
    s32 i;

    block = battleRecordBlockGet();
    i = 0;
    if (block->targetCount > 0) {
        value = 0xC;
        entry = block->targets;
        do {
            entry->kindWord = 0;
            entry->flags = (u8) entry->flags;
            entry->outcome = value;
            i++;
            entry++;
        } while (i < block->targetCount);
    }
}

s32 monsSessionStep(Combatant *attacker, BattleUnit *target) {
    return combatSessionPickTargets(attacker, target);
}

void objectApplyLinkedValue(s32 handle, s32 value);

void objectApplyLinkedFlag(s32 handle, s32 flag);

void monsSessionSavePositions(void)
{
    BattleUnit **units[1];
    CombatSession *session;
    DoublewordVector4 *position;
    s32 count;
    s32 found;
    s32 i;
    s32 j;

    session = battleRecordBlockGet();
    objectApplyLinkedValue(-1, 0);
    objectApplyLinkedFlag(-1, 0);
    count = unitTblGet(2, units);
    for (i = 0; i < count; i++) {
        if (units[0][i] != 0) {
            found = 0;
            for (j = 0; j < session->count; j++) {
                if (units[0][i] == session->attackers[j].unit) {
                    XenoActor *actor;

                    found = 1;
                    position = &session->attackers[j].position;
                    actor = units[0][i]->motionActor;
                    position->words[0] = ((DoublewordVector4 *) &actor->position)->words[0];
                    position->words[1] = ((DoublewordVector4 *) &actor->position)->words[1];
                    session->attackers[j].facing = units[0][i]->motionActor->rotation.y;
                    units[0][i]->stats->lastDamage = 0;
                    break;
                }
            }
            for (j = 0; j < session->targetCount; j++) {
                session->targets[j].unit->motionActor->rsrc[6] = session->attackers[0].unit->motionActor->rsrc[4];
                if (units[0][i] == session->targets[j].unit) {
                    XenoActor *actor;

                    found = 1;
                    position = &session->targets[j].position;
                    actor = units[0][i]->motionActor;
                    position->words[0] = ((DoublewordVector4 *) &actor->position)->words[0];
                    position->words[1] = ((DoublewordVector4 *) &actor->position)->words[1];
                    session->targets[j].facing = units[0][i]->motionActor->rotation.y;
                    break;
                }
            }
            if (found == 0) {
                unitSetDrawFlagTree(units[0][i]);
            }
        }
    }
}

/* A target entry seen from a pointer that starts at the session: the loop steps that pointer, not one into targets. */
typedef struct MonsTargetSlot {
    u8 unmodeled_000[0x1A0];
    CombatTarget target;           /* +0x1A0 */
} MonsTargetSlot;

void XenoActorSetFirstWord(struct XenoActor *actor, s32 word);

void func_002ACD50(s32 value);

void sefReleaseUnflaggedRecords(void);

void monsSessionEnd(void)
{
    BattleUnitCommand arguments;
    ScriptEvent event;
    BattleUnitCommand targetArguments;
    BattleUnit **units[1];
    CombatSession *session;
    Combatant *attacker;
    CommandQueue *queue;
    s32 *next;
    s32 before;
    s32 count;
    s32 i;
    s32 k;

    session = battleRecordBlockGet();
    for (i = 0; i < session->count; i++) {
        BattleUnit *unit;
        XenoActor *actor;
        DoublewordVector4 *position;

        unit = session->attackers[i].unit;
        position = &session->attackers[i].position;
        actor = unit->motionActor;
        ((DoublewordVector4 *) &actor->position)->words[0] = position->words[0];
        ((DoublewordVector4 *) &actor->position)->words[1] = position->words[1];
        unit->motionActor->rotation.y = session->attackers[i].facing;
        unitCommandQueueReset(unit);
        arguments.command = 8;
        unitCommandQueuePush(unit, &arguments);
        unit->targetingFlags &= ~0x80;
        unitClearSlotCounters(unit);
        monsDetachActor(unit);
        soundSlotReleaseCurrent();
        XenoActorSetFirstWord(unit->motionActor, 0x14);
    }
    for (i = 0; i < session->targetCount; i++) {
        BattleUnit *unit;
        XenoActor *actor;
        MonsTargetSlot *slot;

        slot = (MonsTargetSlot *) ((u8 *) session + i * sizeof(CombatTarget));
        unit = slot->target.unit;
        actor = unit->motionActor;
        ((DoublewordVector4 *) &actor->position)->words[0] = slot->target.position.words[0];
        ((DoublewordVector4 *) &actor->position)->words[1] = slot->target.position.words[1];
        ((DoublewordVector4 *) &unit->motionActor->rotation)->vector.y = slot->target.facing;
        before = boostGaugeGet(session->attackers[0].unit)->stock;
        attacker = &session->attackers[0];
        calcBoostGain(attacker, &slot->target);
        if (before < boostGaugeGet(attacker->unit)->stock) {
            seVoiceStartDefaultCall((boostGaugeGet(attacker->unit)->stock >= boostGaugeGet(attacker->unit)->maxStock) ? 0x22 : 0x21);
        }
        queue = &unit->commandQueue;
        next = commandQueueNext(queue);
        if (next != 0 && *next == 0xC) {
            queue->commandWaitFrames = 0;
            queue->commandSteps = 0;
            commandQueueAdvance(queue);
        }
        targetArguments.command = 8;
        unitCommandQueuePush(unit, &targetArguments);
        XenoActorSetFirstWord(unit->motionActor, 0x14);
        unit->targetingFlags &= ~0x300;
        unitClearSlotCounters(unit);
        unitRestartAttackSefs(unit);
        if ((slot->target.kindWord & 0xFF) != 0) {
            event.unit = unit;
            event.command = session->attackers[0].command;
            event.attacker = session->attackers[0].unit;
            event.commandId = session->attackers[0].commandId;
            unitScriptEventSend(2, &event);
        }
    }
    count = unitTblGet(2, units);
    for (k = 0; k < count; k++) {
        if (units[0][k] != 0) {
            unitSnapActorToTarget(units[0][k]);
            if ((units[0][k]->targetingFlags & 2) && !(units[0][k]->targetingFlags & 0x4000)) {
                unitClearDrawFlagTree(units[0][k]);
            }
        }
    }
    func_002ACD50(0);
    seVoiceEntriesReset();
    sefReleaseUnflaggedRecords();
    objectApplyLinkedValue(-1, 1);
    objectApplyLinkedFlag(-1, 1);
}

void battleUnitsFaceFront(void)
{
    BattleUnit **records[1];
    s32 count;
    s32 i;
    f32 angle;

    if (battleTurnOrderIsDone() != 0 && advanceBlockGet()->unk_04 == 0) {
        count = unitTblGet(2, records);
        for (i = 0; i < count; i++) {
            if (records[0][i] != 0 && (records[0][i]->targetingFlags & BATTLE_UNIT_FACING_AWAY) != 0) {
                if (records[0][i]->stats->lookupKey < BATTLE_UNIT_COUNT) {
                    angle = PI_F;
                } else {
                    angle = 0.0f;
                }
                unitSetFacing(records[0][i], angle);
                records[0][i]->targetingFlags &= ~BATTLE_UNIT_FACING_AWAY;
            }
        }
    }
}

void blockSubmitPlain(struct XenoActor *actor, s32 value, s32 style);

void blockSubmitWithLevel(struct XenoActor *actor, s32 value, s32 style, s32 level);

void listSubmitPlain(s32 value, s32 hits, s32 negative);

static inline s32 hitAbs(s32 value)
{
    if (value < 0) {
        return -value;
    }
    return value;
}

void monsApplyHits(Combatant *attacker)
{
    CombatSession *session;
    CombatTarget *target;
    s32 style;
    s32 level;
    s32 negative;
    s32 kind;
    s32 i;

    session = battleRecordBlockGet();
    monsApplyActorFlags(attacker);
    for (i = 0; i < session->targetCount; i++) {
        target = &session->targets[i];
        monsApplySefFlags(attacker, target);
        if (monsActorHasSefFlagOne(attacker, target) == 0) {
            continue;
        }
        if ((target->kindWord & 0xFF) == 0) {
            if (target->unit->targetingFlags & 0x100) {
                continue;
            }
            target->unit->targetingFlags |= 0x100;
        }
        battleUnitSetValueByKindSecondary(attacker, target);
        if (monsActorSefFlagBit28(attacker, target) != 0) {
            calcHitStateStep(attacker, target);
        }
        monsQueueReaction(attacker, target);
        level = 1;
        sceneStateFlush(target->unit->motionActor, combatHitStateGet(attacker, target));
        style = ((target->kindWord >> 8) & 1) << 1;
        if ((target->kindWord >> 8) & 0x10) {
            style |= 1;
        }
        if ((target->kindWord >> 8) & 2) {
            style |= 4;
        }
        switch (target->kindWord & 0xFF) {
        case 1:
        case 3:
        case 9:
            if (target->result >= 0) {
                blockSubmitPlain(target->unit->motionActor, target->result, style);
            } else {
                blockSubmitWithLevel(target->unit->motionActor, -target->result, style, 1);
            }
            session->total += target->result;
            session->hits++;
            attacker->unit->stats->lastDamage = session->total;
            negative = 0;
            if (session->total < 0) {
                negative = 1;
            }
            listSubmitPlain(hitAbs(session->total), session->hits, negative);
            func_002ACD50(1);
            if (monsActorSefFlagBit28(attacker, target) != 0 && attacker->unit->stats->lookupKey < BATTLE_UNIT_COUNT &&
                target->unit->stats->hp == 0 && attacker->command->kind == 4) {
                sceneTableSettle(target->unit->motionActor);
            }
            break;
        case 2:
        case 4:
        case 10:
            style &= ~1;
            if ((target->kindWord & 0xFF) == 10 && unitIsBroken(target->unit) != 0) {
                break;
            }
            kind = target->kindWord & 0xFF;
            if (kind == 4) {
                level = 2;
            } else if (kind == 10) {
                level = 3;
            }
            blockSubmitWithLevel(target->unit->motionActor, hitAbs(target->result), style, level);
            if ((target->altResult >= 0) ? (target->altResult > 0) : (-target->altResult > 0)) {
                blockSubmitWithLevel(target->unit->motionActor, hitAbs(target->altResult), style, 2);
            }
            func_002ACD50(1);
            break;
        case 7:
        case 8:
            level = ((target->kindWord & 0xFF) == 8) ? 5 : 4;
            blockSubmitPlain(target->unit->motionActor, hitAbs(target->result), style);
            blockSubmitWithLevel(attacker->unit->motionActor, target->altResult, 0, level);
            session->total += target->result;
            session->hits++;
            attacker->unit->stats->lastDamage = session->total;
            listSubmitPlain(hitAbs(session->total), session->hits, 0);
            func_002ACD50(1);
            break;
        case 5:
        case 6:
            func_002ACD50(1);
            break;
        case 0:
            func_002ACD50(1);
            break;
        }
    }
}

s32 combatHitStateGet(Combatant *arg0, CombatTarget *arg1) {
    CombatCommand *sub;
    s32 mask;
    s32 result;

    result = 0;
    if ((u8) arg1->kindWord == 0) {
        result = 4;
    } else {
        sub = arg0->command;
        if (sub->handlerKind != 2 && sub->actionKind == 4) {
            mask = sub->statMask;
            if (mask != 0 && sub->statRow == 0) {
                result = (arg1->unit->stats->unk_24 & mask) != 0;
            }
        }
    }
    return result;
}

/* Command kinds 0xB and 0xD carry a payload word; the other queued kinds do not. */
void monsQueueReaction(Combatant *attacker, CombatTarget *target) {
    BattleUnitCommand argument;
    CommandQueue *queue;
    BattleUnitCommand *entry;

    if ((u32)(unitActorKeyNext(target->unit) - 0x1C) < 0xA) {
        return;
    }
    argument.command = target->outcome;
    if (attacker != 0) {
        argument.state = (s32) attacker->command;
        argument.code = (s32) attacker->unit;
    } else {
        argument.state = 0;
        argument.code = 0;
    }
    switch (target->outcome) {
    case 0xB:
    case 0xD:
        argument.faceTarget = (BattleUnit *) target->flags;
        break;
    case 0xC:
    case 0xE:
    case 0xF:
    case 0x10:
    case 0x11:
    case 0x12:
        break;
    }
    queue = &target->unit->commandQueue;
    entry = commandQueueNext(queue);
    if ((entry != 0) && ((entry->command == 0xB) || (entry->command == 0xD))
        && ((target->outcome == 0xB) || (target->outcome == 0xD))) {
        queue->commandWaitFrames = 0;
        queue->commandSteps = 0;
        commandQueueAdvance(queue);
    }
    target->unit->targetingFlags |= BATTLE_UNIT_COMMAND_ACTIVE;
    unitCommandQueuePush(target->unit, &argument);
}

void monsApplyActorFlags(Combatant *attacker) {
    extern int sefActorFlagsGet(int entryId);
    struct MonsActorRecord **activeSlots;
    s32 actorFlags;

    monsActiveSlotsGet(&activeSlots);
    actorFlags = sefActorFlagsGet((s32) attacker->unit->motionActor);
    if (actorFlags & 0x20) {
        unitSoundPlayNamed(attacker->unit, attacker->command);
    }
    if (actorFlags & 0x80) {
        monsSlotShowActor(activeSlots[0]);
    }
    if (actorFlags & 0x100) {
        monsSlotHideActor(activeSlots[0]);
    }
}

void monsApplySefFlags(Combatant *attacker, CombatTarget *target) {
    extern s32 sefActorFlagsGet(s32);
    s32 actorFlags;

    actorFlags = sefActorFlagsGet((s32) target->unit->motionActor);
    if (actorFlags & 0x20000000) {
        soundSlotAlternateStart();
    }
    if (attacker->command->flags & OV02_SLOT_SINGLE_REACTION) {
        if (!(target->unit->targetingFlags & 0x200)) {
            monsQueueReaction(attacker, target);
            target->unit->targetingFlags |= 0x200;
        }
    }
    if (actorFlags & 0x10) {
        target->unit->motionActor->resetFlags |= 1;
    }
    if (actorFlags & 8) {
        target->unit->motionActor->resetFlags &= ~1;
    }
}

s32 monsActorHasSefFlagOne(Combatant *attacker, CombatTarget *target)
{
    extern s32 sefActorFlagsGet(s32);

    if ((sefActorFlagsGet((s32) target->unit->motionActor) & 1) != 0) {
        return 1;
    }
    return 0;
}

s32 sefGroupHasMatch(s32 groupKey, s32 ownerKey);
s32 monsActionReady(Combatant *attacker) {
    extern int sefActorFlagsGet(int entryId);
    s32 sefFlagBits;
    CombatSession *sessionState;

    sefFlagBits = sefActorFlagsGet((s32) attacker->unit->motionActor) & 0x08000000;
    if (sefFlagBits != 0) {
        return 1;
    }
    sessionState = battleRecordBlockGet();
    return sefGroupHasMatch((s32) attacker->unit->motionActor, sessionState->unk_428) == 0;
}

s32 monsActorSefFlagBit28(Combatant *attacker, CombatTarget *target)
{
    extern s32 sefActorFlagsGet(s32);

    if ((sefActorFlagsGet((s32) target->unit->motionActor) & 0x10000000) != 0) {
        return 1;
    }
    return 0;
}

XenoActor *func_0028D670(void);

void monsAttachActor(BattleUnit *unit, s32 spawnId) {
    s32 templateId;

    templateId = ov02ActionEntryGet(spawnId)->templateId;
    if (templateId != 0) {
        unit->children[3] = func_0028D670();
        unit->stats->weapons[3] = templateId;
        unit->stats->joints[3] = ov02TemplateEntryGet(templateId)->joint;
    }
}

void XenoActorRelease(XenoActor *actor);

void monsDetachActor(BattleUnit *unit) {
    XenoActor *actor;

    actor = unit->children[3];
    if (actor != 0) {
        XenoActorRelease(actor);
        unit->children[3] = 0;
        unit->stats->weapons[3] = 0;
    }
}

void monsSecondaryAddRequest(BattleUnit *unit, BattleCommand *command) {
    MonsStep step;

    step.step = 1;
    step.queued.unit = unit;
    step.queued.command = *command;
    monsSecondaryCommandPush(&monsSecondaryCommandQueueCursor, &step);
}

void monsSecondaryAddCommand(s32 stepNumber, const void *args) {
    MonsStep step;

    step.step = stepNumber;
    if (args != 0) {
        step.args = *(const Vector4 *) args;
    }
    monsSecondaryCommandPush(&monsSecondaryCommandQueueCursor, &step);
}

void monsSecondaryAddVector(s32 stepNumber, const void *args) {
    MonsStep step;

    step.step = stepNumber;
    if (args != 0) {
        step.args = *(const Vector4 *) args;
    }
    monsSecondaryCommandPush(&monsSecondaryCommandQueueCursor, &step);
}

typedef s32 (*MonsSecondaryStep)(CommandQueue *, MonsStep *);

extern MonsSecondaryStep gMonsSecondarySteps[];

s32 monsSecondaryQueueRun(void) {
    CommandQueue *queue;
    MonsStep *entry;
    s32 command;

    queue = &monsSecondaryCommandQueueCursor;
    while ((entry = monsSecondaryEntryFor(queue)) != 0) {
        command = entry->step;
        if (command >= 0x10) {
            return 0;
        }
        if (gMonsSecondarySteps[command](queue, entry) == 0) {
            queue->commandWaitFrames++;
            return 1;
        }
        queue->commandWaitFrames = 0;
        queue->commandSteps = 0;
        monsSecondaryCommandPop(queue);
    }
    return 0;
}

s32 monsAlwaysReady(void) {
    return 1;
}

s32 monsActorTickCallback(CommandQueue *queue, MonsStep *step) {
    unitCommandQueuePush(step->queued.unit, (BattleUnitCommand *) &step->queued.command);
    return 1;
}
