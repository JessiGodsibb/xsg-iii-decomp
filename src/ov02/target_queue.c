/*
 * Battle target queues (the "record" queues of the battle command). Original TU 8 of the battle
 * overlay, 0x00a83d10..0x00a84170 (8 functions).
 */
#include "common.h"
#include "main/battle_shared.h"
#include "shared.h"
#include "main/tu007.h"
#include "ov02/battle_target.h"
#include "ov02/battle_turn_order.h"
#include "ov02/battle_unit_panel.h"
#include "ov02/target_queue.h"
#include "ov02/calc_hit.h"
#include "ov02/battle_data_records.h"
#include "ov02/robo.h"
#include "ov02/battle_sound_slots.h"

/* One queue of targets per side. Flag 0x02 of the command selects the last target chosen through lastTargetA
 * instead of lastTargetB. */
typedef struct RecordQueue {
    BattleUnit *queuedTargets[9];
    s32 queuedCount;
    s32 targetCursor;
    s32 flags;                          /* +0x2C: the command flags of the queued command */
    BattleUnit *lastTargetA;            /* +0x30 */
    BattleUnit *lastTargetB;            /* +0x34 */
} RecordQueue;

static RecordQueue gRecordQueueTable[2];

void *memset(void *destination, int value, unsigned int count);

/* Clears the queues. The original clears record 0 twice and never record 1; the second clear is kept. */
void battleRecordQueueClear(void) {
    memset(&gRecordQueueTable[0], 0, sizeof(RecordQueue));
    memset(&gRecordQueueTable[0], 0, sizeof(RecordQueue));
}

/* The queue of the side the unit belongs to: side 0 for units below BATTLE_UNIT_COUNT. */
RecordQueue *recordQueueForUnit(BattleUnit *unit)
{
    if (unit->stats->lookupKey < BATTLE_UNIT_COUNT) {
        return &gRecordQueueTable[0];
    }
    return &gRecordQueueTable[1];
}

/* Fills the unit's queue with the targets the command collects, then runs the scene of the first target. */
void recordQueueBuildTargets(BattleUnit *unit, CombatCommand *command)
{
    Combatant combatant;
    CombatSession *session = battleRecordBlockGet();
    RecordQueue *queue = recordQueueForUnit(unit);
    s32 targetCount;
    BattleUnit *cursorTarget;
    s32 i;

    combatant.unit = unit;
    combatant.command = command;
    targetCount = combatSessionCollectTargets(&combatant, 0);
    queue->queuedCount = 0;
    for (i = 0; i < targetCount; i++) {
        queue->queuedTargets[queue->queuedCount++] = session->targets[i].unit;
    }
    queue->targetCursor = 0;
    queue->flags = command->flags;
    if (queue->flags & 0x80) {
        queue->queuedCount--;
        sceneResetBlockFlags();
        sceneRunDefault(queue->queuedTargets[0]);
        sceneRunDefault(queue->queuedTargets[1]);
        sceneEnableBlockFlags();
    } else if (queue->flags & 8) {
        for (i = 0; i < queue->queuedCount; i++) {
            sceneActorResetFlags(queue->queuedTargets[i]);
        }
        sceneEnableBlockFlags();
    } else {
        cursorTarget = (queue->flags & BATTLE_SLOT_TARGETS_ARG_A) ? queue->lastTargetA : queue->lastTargetB;
        for (i = 0; i < queue->queuedCount; i++) {
            if (queue->queuedTargets[i] == cursorTarget) {
                queue->targetCursor = i;
                break;
            }
        }
        cursorTarget = recordQueueCursorValue(unit);
        if (cursorTarget != 0) {
            sceneResetAndRun(cursorTarget);
            sceneEnableBlockFlags();
        }
    }
}

/* Shows the queue after a key press: moves the cursor, then runs the scene of the target under it and, for the
 * 0x80 commands, of the next one. */
void recordQueueMoveCursor(BattleUnit *unit, RecordQueue *queue);
void recordQueueShowTargets(BattleUnit *unit)
{
    RecordQueue *queue = recordQueueForUnit(unit);
    s32 i;

    if (queue->flags & 0x80) {
        recordQueueMoveCursor(unit, queue);
        sceneResetBlockFlags();
        sceneRunDefault(recordQueueCursorValue(unit));
        sceneRunDefault(battleRecordPeekNext(unit));
    } else if (queue->flags & 8) {
        for (i = 0; i < queue->queuedCount; i++) {
            sceneActorResetFlags(queue->queuedTargets[i]);
        }
    } else {
        recordQueueMoveCursor(unit, queue);
        sceneResetAndRun(recordQueueCursorValue(unit));
        if (queue->flags & BATTLE_SLOT_TARGETS_ARG_A) {
            queue->lastTargetA = recordQueueCursorValue(unit);
        } else {
            queue->lastTargetB = recordQueueCursorValue(unit);
        }
    }
}

/* Moves the cursor one target left or right with the pad (wrapping at both ends) and plays the cursor sound
 * when it moved. */
void recordQueueMoveCursor(BattleUnit *unit, RecordQueue *queue)
{
    s32 buttons = dataVPadReadButtons(1);
    s32 previousCursor = queue->targetCursor;

    if (buttons & PAD_LEFT) {
        if (--queue->targetCursor < 0) {
            queue->targetCursor = queue->queuedCount - 1;
        }
    } else if (buttons & PAD_RIGHT) {
        if (++queue->targetCursor >= queue->queuedCount) {
            queue->targetCursor = 0;
        }
    }
    if (queue->targetCursor != previousCursor) {
        seVoiceStartDefaultCall(1);
    }
}

/* The target under the cursor of the unit's queue, or 0 when the queue is empty. */
BattleUnit *recordQueueCursorValue(BattleUnit *unit) {
    RecordQueue *queue;

    queue = recordQueueForUnit(unit);
    if (!(queue->queuedCount > 0)) {
        return 0;
    }
    return queue->queuedTargets[queue->targetCursor];
}

/* The target after the cursor (the original reads one past it without a wrap, which is kept). */
BattleUnit *battleRecordPeekNext(BattleUnit *unit) {
    RecordQueue *queue;

    queue = recordQueueForUnit(unit);
    if (!(queue->queuedCount > 0)) {
        return 0;
    }
    return queue->queuedTargets[queue->targetCursor + 1];
}

/* An empty callback, used where the queue needs a function and nothing has to happen. */
void battleRecordNoOp(void) {
}

/* .bss: the uninitialized data of this file, in address order. */
static RecordQueue gRecordQueueTable[2];
