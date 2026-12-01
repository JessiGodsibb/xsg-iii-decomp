/*
 * OV02 original TU 44: 0x00a8fb00..0x00a914d0 (36 functions)
 */
#include "common.h"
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
#include "ov02/tu006.h"
#include "ov02/tu061.h"


/* An actor of the monster set; the sef handle sits at +0x2B4, bit 0x200 of the word at +0x0C
 * records that monsQueueReaction ran. */
typedef struct MonsActor {
    u8 unmodeled_00[0x0C];
    s32 unk_0C;                      /* +0x0C */
    u8 unmodeled_10[0x2B4 - 0x10];
    union {
        s32 sefActorHandle;          /* +0x2B4 */
        XenoActor *sefActor;
    };
} MonsActor;

/* Template data of a monster slot (the pointer at +0x2B0 of MonsActorSlot). */
typedef struct MonsTemplate {
    u8 unk_00[0x1A];
    u8 field_1A;
    u8 unk_1B[0x46 - 0x1B];
    s16 templateId;
    u8 unk_48[0x4E - 0x48];
    s16 field_4E;
} MonsTemplate;

/* Catalogue entry returned by ov02TemplateEntryGet (u8 at +0x1A). */
typedef struct MonsCatalogEntry {
    u8 unk_00[0x1A];
    s8 field_1A;
} MonsCatalogEntry;

/* A monster slot record: its actor, its template and its actor handle. */
typedef struct MonsActorSlot {
    MonsActor *actor;                 /* 0x00 */
    u8 unk_04[4];
    s32 unk_08;                       /* 0x08 */
    u8 unk_0C[0x2B0 - 0x0C];
    MonsTemplate *templateData;       /* 0x2B0 */
    u8 unk_2B4[0x2C4 - 0x2B4];
    s32 actorHandle;                 /* 0x2C4 */
} MonsActorSlot;

/* Argument of monsActorTickCallback: the unit at +0x04 and the command it is given at +0x08. */
typedef struct MonsActorTickArg {
    u8 unk_00[4];
    BattleUnit *battleUnit;
    BattleUnitCommand command;
} MonsActorTickArg;

/* Command argument built by monsSecondaryAddCommand: the handle at +0x00 and a vector at +0x04. */
typedef struct MonsCommandArg {
    s32 actorHandle;        /* +0x00 */
    Vector4 vec;            /* +0x04 */
} MonsCommandArg;

/* One 0x18-byte entry of the table at monsCommandSlots (indexed by the queue slot). */
typedef struct MonsCommandSlot {
    Vector4 vector;                    /* +0x00 */
    float x;                           /* +0x10 */
    float y;                           /* +0x14 */
} MonsCommandSlot;

/* Payload of a secondary command: the vector at +0x00 and the value at +0x10. */
typedef struct MonsSecondaryCommandPayload {
    Vector4 vector;                   /* +0x00 */
    s32 value;                        /* +0x10 */
} MonsSecondaryCommandPayload;

/* One 0x1C-byte entry of the table at monsSecondaryCommandSlots (indexed by the queue slot). */
typedef struct MonsSecondaryCommandSlot {
    s32 command;                      /* +0x00 */
    s32 argument;                     /* +0x04 */
    MonsSecondaryCommandPayload payload; /* +0x08 */
} MonsSecondaryCommandSlot;

extern CommandQueue monsCommandQueueCursor;
extern s32 monsCommandQueueStorage;
extern CommandQueue monsSecondaryCommandQueueCursor;
extern s32 monsSecondaryCommandQueueStorage;
s32 memset(void *dest, s32 value, s32 size);
void monsCommandQueuesInit(void) {
    extern MonsCommandSlot monsCommandSlots[];
    extern MonsSecondaryCommandSlot monsSecondaryCommandSlots[];
    memset(&monsCommandQueueCursor, 0, 0x20);
    memset(&monsCommandQueueStorage, 0, 0x500);
    memset(&monsCommandSlots, 0, 0x600);
    commandQueueInit(&monsCommandQueueCursor, &monsCommandQueueStorage, 0x40);
    memset(&monsSecondaryCommandQueueCursor, 0, 0x20);
    memset(&monsSecondaryCommandQueueStorage, 0, 0x3C0);
    memset(&monsSecondaryCommandSlots, 0, 0x540);
    commandQueueInit(&monsSecondaryCommandQueueCursor, &monsSecondaryCommandQueueStorage, 0x30);
}

void monsCommandPush(CommandQueue *cursor, MonsCommandSlot *commandData) {
    extern MonsCommandSlot monsCommandSlots[];

    commandQueuePush(cursor, 0);
    monsCommandSlots[cursor->limit] = *commandData;
}

MonsCommandSlot *monsCommandSlotFor(CommandQueue *cursor) {
    extern MonsCommandSlot monsCommandSlots[];
    MonsCommandSlot *commandSlot;

    commandSlot = commandQueueNext(cursor);
    if (commandSlot != 0) {
        commandSlot = &monsCommandSlots[cursor->cursor];
    }
    return commandSlot;
}

MonsCommandSlot *monsCommandPop(CommandQueue *cursor) {
    extern MonsCommandSlot monsCommandSlots[];
    MonsCommandSlot *commandSlot;

    commandSlot = commandQueueNext(cursor);
    if (commandSlot == 0) {
        return 0;
    }
    return &monsCommandSlots[cursor->cursor++];
}

void monsSecondaryCommandPush(CommandQueue *queue, MonsSecondaryCommandSlot *source) {
    extern MonsSecondaryCommandSlot monsSecondaryCommandSlots[];

    commandQueuePush(queue, 0);
    monsSecondaryCommandSlots[queue->limit] = *source;
}

MonsSecondaryCommandSlot *monsSecondaryEntryFor(CommandQueue *cursor) {
    extern MonsSecondaryCommandSlot monsSecondaryCommandSlots[];
    MonsSecondaryCommandSlot *secondaryCommandSlot;

    secondaryCommandSlot = commandQueueNext(cursor);
    if (secondaryCommandSlot != 0) {
        secondaryCommandSlot = &monsSecondaryCommandSlots[cursor->cursor];
    }
    return secondaryCommandSlot;
}

MonsSecondaryCommandSlot *monsSecondaryCommandPop(CommandQueue *cursor) {
    extern MonsSecondaryCommandSlot monsSecondaryCommandSlots[];

    if (commandQueueNext(cursor) == 0) {
        return 0;
    }
    return &monsSecondaryCommandSlots[cursor->cursor++];
}

/* Entry handed to monsCommandPush: the argument word and the payload. */
typedef struct MonsCommandEntry {
    s32 unk_00;                     /* 0x00 */
    MonsSecondaryCommandPayload data;           /* 0x04 */
} MonsCommandEntry;

void monsCommandQueueAdd(s32 arg0, MonsSecondaryCommandPayload *data) {
    MonsCommandEntry entry;

    entry.unk_00 = arg0;
    entry.data = *data;
    monsCommandPush(&monsCommandQueueCursor, (MonsCommandSlot *) &entry);
}

MonsCommandSlot *monsCommandSlotFor(CommandQueue *cursor);

s32 monsSlotQueueEmpty(void) {
    return monsCommandSlotFor(&monsCommandQueueCursor) == 0;
}

/* The actor members this unit copies. */
typedef struct MonsActorView {
    u8 unmodeled_000[0x20];
    CombatVector position;             /* +0x020 */
    u8 unmodeled_030[0x50 - 0x30];
    CombatVector rotation;              /* +0x050 */
    u8 unmodeled_060[0x504 - 0x60];
    void *resources[12];                /* +0x504 */
} MonsActorView;


/* A command request. */
typedef struct MonsRequest {
    s32 kind;                           /* +0x00 */
    s32 target;                         /* +0x04 */
    s32 unk_08;                         /* +0x08 */
    s32 unk_0C;                         /* +0x0C */
} MonsRequest;

void monsSecondaryAddRequest(s32 argument, MonsSecondaryCommandPayload *payload);

int unitTblGet(int side, BattleUnitSide ***table);

typedef struct MonsSwapEvent {
    s32 unk_00;                         /* +0x00 */
    s32 unk_04;                         /* +0x04 */
    float unk_08;                       /* +0x08 */
    float unk_0C;                       /* +0x0C */
} MonsSwapEvent;

s32 calcStatGet(BattleUnitSide *unit, s32 row, s32 statMask);

s32 unitRecordSlotUsable(BattleUnitSide *unit, s32 slot);

s32 stringTableGet(s32 index);

void ov02SetEventFlag(s32 value);

void monsSessionStart(BattleUnitSide *unit, MonsRequest *request);

s32 battleSetPendingFlag(s32);

s32 monsCommandQueueRun(void)
{
    s32 info[4];
    BattleUnitCommand arguments;
    MonsSwapEvent event;
    BattleUnitSide *list[4];
    BattleUnitSide **units;
    Combatant *queued;
    s32 count;
    s32 i;
    BattleUnitSide *unit;

    queued = (Combatant *) monsCommandPop(&monsCommandQueueCursor);
    if (queued == 0) {
        return 0;
    }
    unit = queued->unit;
    if (!(unit->targetingFlags & 0x8000)) {
    switch (queued->commandKind) {
    case 3:
    case 4:
    case 5:
        if (queued->commandKind == 3) {
            if (calcStatGet(queued->unit, 0, 0x400) != 0) {
                ov02SetEventFlag(stringTableGet(0x3F));
                arguments.command = 0x14;
                unitCommandQueuePush((BattleUnit *) queued->unit, &arguments);
                break;
            }
            if (unitRecordSlotUsable(queued->unit, queued->commandId) == 0) {
                ov02SetEventFlag(stringTableGet(0x40));
                arguments.command = 0x14;
                unitCommandQueuePush((BattleUnit *) queued->unit, &arguments);
                break;
            }
        }
        info[0] = queued->commandKind;
        info[1] = queued->commandId;
        info[2] = (s32) queued->unit;
        monsSecondaryAddCommand(0xB, (Vector4 *) info);
        monsSecondaryAddCommand(0xA, 0);
        monsSecondaryAddCommand(0xC, (Vector4 *) info);
        monsSecondaryAddCommand(0xD, 0);
        unit = queued->unit;
        /* fall through */
    case 1:
    case 2:
        monsSessionStart(unit, (MonsRequest *) &queued->commandKind);
        break;
    case 6:
        monsSecondaryAddRequest((s32) queued->unit, (MonsSecondaryCommandPayload *) &queued->commandKind);
        list[0] = queued->unit;
        monsSecondaryAddCommand(2, (Vector4 *) list);
        event.unk_00 = queued->commandId;
        event.unk_04 = queued->unit->stats->targetId;
        event.unk_08 = queued->unit->stats->unk_78;
        event.unk_0C = queued->unit->stats->unk_7C;
        monsSecondaryAddVector(8, (Vector4 *) &event);
        monsSecondaryAddCommand(0xA, 0);
        monsSecondaryAddVector(9, (Vector4 *) &event);
        monsSecondaryAddCommand(0xD, 0);
        monsSecondaryAddVector(0xE, (Vector4 *) &event);
        arguments.command = 0xA;
        monsSecondaryAddRequest((s32) queued->unit, (MonsSecondaryCommandPayload *) &arguments);
        monsSecondaryAddVector(0xF, (Vector4 *) &event);
        monsLinkActorToTarget(event.unk_00, queued->unit->stats->lookupKey);
        battleSetPendingFlag(1);
        break;
    case 9:
        monsSecondaryAddRequest((s32) queued->unit, (MonsSecondaryCommandPayload *) &queued->commandKind);
        monsSecondaryAddCommand(6, 0);
        monsSecondaryAddCommand(5, 0);
        monsSecondaryAddCommand(7, 0);
        monsSecondaryAddCommand(4, 0);
        break;
    case 7:
        count = unitTblGet(queued->unit->stats->lookupKey >= 0x12, &units);
        for (i = 0; i < count; i++) {
            if (units[i] != 0 && !(units[i]->targetingFlags & 0x8000)) {
                monsSecondaryAddRequest((s32) units[i], (MonsSecondaryCommandPayload *) &queued->commandKind);
            }
        }
        ov02PendingCommit();
        ov02SetEventFlag(stringTableGet(0xD));
        break;
    default:
        monsSecondaryAddRequest((s32) queued->unit, (MonsSecondaryCommandPayload *) &queued->commandKind);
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
s32 seVoiceStartDefaultCall(s32);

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

void unitTargetApplySecondary(BattleUnitSide *unit);

void unitTargetApplyLatched(BattleUnitSide *unit);

void unitTargetApplyLatchedSecond(BattleUnitSide *unit);

void unitPayCommandCost(BattleUnitSide *unit, MonsRequest *request);

void monsSessionStart(BattleUnitSide *unit, MonsRequest *request)
{
    BattleUnitSide *units[4];
    BattleUnitCommand arguments;
    CombatSession *session;
    Combatant *entry;

    session = battleRecordBlockGet();
    units[0] = unit;
    monsSecondaryAddCommand(2, (Vector4 *) units);
    session->phase = 0;
    entry = &session->attackers[session->count++];
    entry->unit = unit;
    entry->commandKind = request->kind;
    entry->commandId = request->unk_08;
    entry->command = (CombatCommand *) request->target;
    if (monsSessionStep((s32 *) entry, (s32) request->unk_0C) == 0) {
        return;
    }
    switch (request->kind) {
    case 1:
        if (!(entry->command->flags & 0x20)) {
            arguments.command = 0x16;
            unitCommandQueuePush((BattleUnit *) unit, &arguments);
        }
        break;
    case 2:
        arguments.command = 0x13;
        unitCommandQueuePush((BattleUnit *) unit, &arguments);
        unitTargetApplySecondary(unit);
        break;
    case 3:
        arguments.command = 0x14;
        arguments.code = request->unk_08;
        unitCommandQueuePush((BattleUnit *) unit, &arguments);
        unitTargetApplyLatched(unit);
        break;
    case 4:
        arguments.command = 0x15;
        arguments.code = request->unk_08;
        arguments.arg.wait = (s32) request->unk_0C;
        unitCommandQueuePush((BattleUnit *) unit, &arguments);
        unitTargetApplyLatchedSecond(unit);
        break;
    }
    monsSecondaryAddRequest((s32) unit, (MonsSecondaryCommandPayload *) request);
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

s32 func_00A94C68(Combatant *record, BattleUnitSide *value);

s32 monsSessionStep(s32 *entry, s32 value) {
    return func_00A94C68((Combatant *) entry, (BattleUnitSide *) value);
}

void objectApplyLinkedValue(s32 handle, s32 value);

void objectApplyLinkedFlag(s32 handle, s32 flag);

void unitSetDrawFlagTree(BattleUnitSide *unit);

void monsSessionSavePositions(void)
{
    BattleUnitSide **units[1];
    CombatSession *session;
    CombatVector *position;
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
                    MonsActorView *actor;

                    found = 1;
                    position = &session->attackers[j].position;
                    actor = (MonsActorView *) units[0][i]->motionActor;
                    position->doublewords[0] = actor->position.doublewords[0];
                    position->doublewords[1] = actor->position.doublewords[1];
                    session->attackers[j].facing = units[0][i]->motionActor->rotation.y;
                    units[0][i]->stats->lastDamage = 0;
                    break;
                }
            }
            for (j = 0; j < session->targetCount; j++) {
                ((MonsActorView *) session->targets[j].unit->motionActor)->resources[6] = ((MonsActorView *) session->attackers[0].unit->motionActor)->resources[4];
                if (units[0][i] == session->targets[j].unit) {
                    MonsActorView *actor;

                    found = 1;
                    position = &session->targets[j].position;
                    actor = (MonsActorView *) units[0][i]->motionActor;
                    position->doublewords[0] = actor->position.doublewords[0];
                    position->doublewords[1] = actor->position.doublewords[1];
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

typedef struct MonsUnitFlagView {
    u8 unmodeled_00[0xC];
    s32 targetingFlags;                 /* +0x0C */
} __attribute__((aligned(8))) MonsUnitFlagView;

/* A target entry seen from a pointer that starts at the session: the loop steps that pointer, not one into targets. */
typedef struct MonsTargetSlot {
    u8 unmodeled_000[0x1A0];
    CombatTarget target;           /* +0x1A0 */
} MonsTargetSlot;

typedef struct MonsTargetEvent {
    BattleUnitSide *target;             /* +0x00 */
    BattleUnitSide *attacker;           /* +0x04 */
    void *command;                      /* +0x08 */
    s32 unk_0C;                         /* +0x0C */
} MonsTargetEvent;

void unitClearSlotCounters(BattleUnitSide *unit);

void XenoActorSetFirstWord(struct XenoActor *actor, s32 word);

void unitScriptEventSend(s32 kind, MonsTargetEvent *event);

void unitSnapActorToTarget(BattleUnitSide *unit);

void unitClearDrawFlagTree(BattleUnitSide *unit);

void func_002ACD50(s32 value);

void seVoiceEntriesReset(void);

void sefReleaseUnflaggedRecords(void);

void monsDetachActor(MonsActorSlot *monsterSlot);

void monsSessionEnd(void)
{
    BattleUnitCommand arguments;
    MonsTargetEvent event;
    BattleUnitCommand targetArguments;
    BattleUnitSide **units[1];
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
        BattleUnitSide *unit;
        MonsActorView *actor;
        CombatVector *position;

        unit = session->attackers[i].unit;
        position = &session->attackers[i].position;
        actor = (MonsActorView *) unit->motionActor;
        actor->position.doublewords[0] = position->doublewords[0];
        actor->position.doublewords[1] = position->doublewords[1];
        unit->motionActor->rotation.y = session->attackers[i].facing;
        unitCommandQueueReset((BattleUnit *) unit);
        arguments.command = 8;
        unitCommandQueuePush((BattleUnit *) unit, &arguments);
        unit->targetingFlags &= ~0x80;
        unitClearSlotCounters(unit);
        monsDetachActor((MonsActorSlot *) unit);
        soundSlotReleaseCurrent();
        XenoActorSetFirstWord(unit->motionActor, 0x14);
    }
    for (i = 0; i < session->targetCount; i++) {
        BattleUnitSide *unit;
        MonsActorView *actor;
        MonsTargetSlot *slot;

        slot = (MonsTargetSlot *) ((u8 *) session + i * sizeof(CombatTarget));
        unit = slot->target.unit;
        actor = (MonsActorView *) unit->motionActor;
        actor->position.doublewords[0] = slot->target.position.doublewords[0];
        actor->position.doublewords[1] = slot->target.position.doublewords[1];
        ((MonsActorView *) unit->motionActor)->rotation.vector.y = slot->target.facing;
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
        unitCommandQueuePush((BattleUnit *) unit, &targetArguments);
        XenoActorSetFirstWord(unit->motionActor, 0x14);
        unit->targetingFlags &= ~0x300;
        unitClearSlotCounters(unit);
        unitRestartAttackSefs(unit);
        if ((slot->target.kindWord & 0xFF) != 0) {
            event.target = unit;
            event.command = session->attackers[0].command;
            event.attacker = session->attackers[0].unit;
            event.unk_0C = session->attackers[0].commandId;
            unitScriptEventSend(2, &event);
        }
    }
    count = unitTblGet(2, units);
    for (k = 0; k < count; k++) {
        if (units[0][k] != 0) {
            unitSnapActorToTarget(units[0][k]);
            if ((((MonsUnitFlagView *) units[0][k])->targetingFlags & 2) && !(((MonsUnitFlagView *) units[0][k])->targetingFlags & 0x4000)) {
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

void unitSetFacing(BattleUnit *battleUnit, f32 rotationY);

void battleUnitsFaceFront(void)
{
    BattleUnit **records[1];
    s32 count;
    s32 i;
    f32 angle;

    if (battleTurnOrderIsDone() != 0 && advanceBlockGet()->unk_04 == 0) {
        count = unitTblGet(2, (BattleUnitSide ***) records);
        for (i = 0; i < count; i++) {
            if (records[0][i] != 0 && (records[0][i]->targetingFlags & 0x400) != 0) {
                if (records[0][i]->lookupKeyRecord->lookupKey < 0x12) {
                    angle = PI_F;
                } else {
                    angle = 0.0f;
                }
                unitSetFacing(records[0][i], angle);
                records[0][i]->targetingFlags &= ~0x400;
            }
        }
    }
}

#define HIT_ABS(value) (((value) < 0) ? -(value) : (value))

void sceneStateFlush(struct XenoActor *actor, s32 state);

void blockSubmitPlain(struct XenoActor *actor, s32 value, s32 style);

void blockSubmitWithLevel(struct XenoActor *actor, s32 value, s32 style, s32 level);

void listSubmitPlain(s32 value, s32 hits, s32 negative);

void sceneTableSettle(struct XenoActor *actor);

s32 unitIsBroken(BattleUnitSide *unit);

static inline s32 hitAbs(s32 value)
{
    if (value < 0) {
        return -value;
    }
    return value;
}

static inline s32 hitIsNegative(s32 value)
{
    if (value < 0) {
        return 1;
    }
    return 0;
}

struct MonsActor;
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
        sceneStateFlush(target->unit->motionActor, combatHitStateGet((Combatant *) attacker, (CombatTarget *) target));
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
            listSubmitPlain(HIT_ABS(session->total), session->hits, negative);
            func_002ACD50(1);
            if (monsActorSefFlagBit28(attacker, target) != 0 && attacker->unit->stats->lookupKey < 0x12 &&
                target->unit->stats->currentAmount == 0 && attacker->command->kind == 4) {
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

/* One queued command: the command kind at +0x00. */
typedef struct MonsTickEntry {
    s32 command;                /* +0x00 */
    u8 unmodeled_04[0x14];
} MonsTickEntry;


s32 unitActorKeyNext(BattleUnitSide *unit);

/* Command kinds 0xB and 0xD carry a payload word; the other queued kinds do not. */
void monsQueueReaction(Combatant *attacker, CombatTarget *target) {
    BattleUnitCommand argument;
    CommandQueue *queue;
    MonsTickEntry *entry;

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
    target->unit->targetingFlags |= 1;
    unitCommandQueuePush((BattleUnit *) target->unit, &argument);
}

s32 monsSlotShowActor();
s32 monsSlotHideActor();
void unitSoundPlayNamed(BattleUnit *battleUnit, CombatCommand *param);
s32 monsActiveSlotsGet(s32 **slots);

void monsApplyActorFlags(Combatant *attacker) {
    extern int sefActorFlagsGet(int entryId);
    s32 *activeSlots;
    s32 actorFlags;

    monsActiveSlotsGet(&activeSlots);
    actorFlags = sefActorFlagsGet((s32) attacker->unit->motionActor);
    if (actorFlags & 0x20) {
        unitSoundPlayNamed((BattleUnit *) attacker->unit, attacker->command);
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
    if (attacker->command->flags & 0x40) {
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
s32 monsActionReady(MonsActorSlot *monsterSlot) {
    extern int sefActorFlagsGet(int entryId);
    s32 sefFlagBits;
    CombatSession *sessionState;

    sefFlagBits = sefActorFlagsGet(monsterSlot->actor->sefActorHandle) & 0x08000000;
    if (sefFlagBits != 0) {
        return 1;
    }
    sessionState = battleRecordBlockGet();
    return sefGroupHasMatch(monsterSlot->actor->sefActorHandle, sessionState->unk_428) == 0;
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
MonsCatalogEntry *ov02TemplateEntryGet(s16);

void monsAttachActor(MonsActorSlot *monsterSlot, s32 spawnId) {
    s32 templateId;

    templateId = ov02ActionEntryGet(spawnId)->templateId;
    if (templateId != 0) {
        monsterSlot->actorHandle = (s32) func_0028D670();
        monsterSlot->templateData->templateId = templateId;
        monsterSlot->templateData->field_4E = ov02TemplateEntryGet(templateId)->field_1A;
    }
}

void XenoActorRelease(s32);

void monsDetachActor(MonsActorSlot *monsterSlot) {
    s32 actorHandle;

    actorHandle = monsterSlot->actorHandle;
    if (actorHandle != 0) {
        XenoActorRelease(actorHandle);
        monsterSlot->actorHandle = 0;
        monsterSlot->templateData->templateId = 0;
    }
}

void monsSecondaryAddRequest(s32 argument, MonsSecondaryCommandPayload *payload) {
    MonsSecondaryCommandSlot command;

    command.command = 1;
    command.argument = argument;
    command.payload = *payload;
    monsSecondaryCommandPush(&monsSecondaryCommandQueueCursor, &command);
}

void monsSecondaryAddCommand(s32 arg0, Vector4 *arg1) {
    MonsCommandArg commandArg;

    commandArg.actorHandle = arg0;
    if (arg1 != 0) {
        commandArg.vec = *arg1;
    }
    monsSecondaryCommandPush(&monsSecondaryCommandQueueCursor, (MonsSecondaryCommandSlot *) &commandArg);
}

/* The 0x14-byte command monsSecondaryCommandPush takes: an id word and a vector at +0x04. */
typedef struct MonsSecondaryCommand {
    s32 id;             /* +0x00 */
    Vector4 vector;     /* +0x04 */
} MonsSecondaryCommand;

void monsSecondaryAddVector(s32 id, Vector4 *vector) {
    MonsSecondaryCommand command;

    command.id = id;
    if (vector != 0) {
        command.vector = *vector;
    }
    monsSecondaryCommandPush(&monsSecondaryCommandQueueCursor, (MonsSecondaryCommandSlot *) &command);
}

typedef s32 (*MonsSecondaryStep)(CommandQueue *, MonsSecondaryCommandSlot *);

extern MonsSecondaryStep gMonsSecondarySteps[];

s32 monsSecondaryQueueRun(void) {
    CommandQueue *queue;
    MonsSecondaryCommandSlot *entry;
    s32 command;

    queue = &monsSecondaryCommandQueueCursor;
    while ((entry = monsSecondaryEntryFor(queue)) != 0) {
        command = entry->command;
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

s32 monsActorTickCallback(s32 unusedValue, MonsActorTickArg *actorTickArg) {
    unitCommandQueuePush(actorTickArg->battleUnit, &actorTickArg->command);
    return 1;
}
