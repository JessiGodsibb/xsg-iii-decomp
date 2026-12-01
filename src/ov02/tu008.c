/*
 * OV02 original TU 8: 0x00a83d10..0x00a84170 (8 functions)
 */
#include "common.h"
#include "main/tu007.h"
#include "ov02/tu052.h"
#include "ov02/tu030.h"
#include "ov02/tu021.h"
#include "ov02/tu008.h"
#include "ov02/tu003.h"
#include "ov02/tu071.h"

typedef int s32;

typedef struct RecordQueue {
    BattleUnitSide *queuedValues[9];
    s32 queuedCount;
    s32 valueCursor;
    s32 flags;                          /* +0x2C */
    BattleUnitSide *lastValueA;                     /* +0x30 */
    BattleUnitSide *lastValueB;                     /* +0x34 */
} RecordQueue;

extern RecordQueue gRecordQueueTable[2];

void *memset(void *, int, unsigned int);

void ov02RecordQueueClear(void) {
    memset(&gRecordQueueTable[0], 0, sizeof(RecordQueue));
    memset(&gRecordQueueTable[0], 0, sizeof(RecordQueue));
}

RecordQueue *recordQueueForUnit(BattleUnitSide *unit)
{
    if (unit->stats->lookupKey < 0x12) {
        return &gRecordQueueTable[0];
    }
    return &gRecordQueueTable[1];
}

struct QueueEntry {
    u8 unmodeled_00[6];
    u8 flags;                           /* +0x06 */
};

void sceneResetAndRun(BattleUnitSide *unit);
BattleUnitSide *ov02RecordQueueCursorValue(BattleUnitSide *unit);

void recordQueueBuildTargets(BattleUnitSide *unit, struct QueueEntry *entry)
{
    Combatant request;
    CombatSession *block = battleRecordBlockGet();
    RecordQueue *queue = recordQueueForUnit(unit);
    s32 count;
    BattleUnitSide *value;
    s32 i;

    request.unit = unit;
    request.command = (CombatCommand *) entry;
    count = func_00A94DC0(&request, 0);
    queue->queuedCount = 0;
    for (i = 0; i < count; i++) {
        queue->queuedValues[queue->queuedCount++] = block->targets[i].unit;
    }
    queue->valueCursor = 0;
    queue->flags = entry->flags;
    if (queue->flags & 0x80) {
        queue->queuedCount--;
        sceneResetBlockFlags();
        sceneRunDefault(queue->queuedValues[0]);
        sceneRunDefault(queue->queuedValues[1]);
        sceneEnableBlockFlags();
    } else if (queue->flags & 8) {
        for (i = 0; i < queue->queuedCount; i++) {
            sceneActorResetFlags(queue->queuedValues[i]);
        }
        sceneEnableBlockFlags();
    } else {
        value = (queue->flags & 2) ? queue->lastValueA : queue->lastValueB;
        for (i = 0; i < queue->queuedCount; i++) {
            if (queue->queuedValues[i] == value) {
                queue->valueCursor = i;
                break;
            }
        }
        value = ov02RecordQueueCursorValue(unit);
        if (value != 0) {
            sceneResetAndRun(value);
            sceneEnableBlockFlags();
        }
    }
}

void recordQueueMoveCursor(BattleUnitSide *unit, RecordQueue *queue);
void recordQueueShowTargets(BattleUnitSide *unit)
{
    RecordQueue *queue = recordQueueForUnit(unit);
    s32 i;

    if (queue->flags & 0x80) {
        recordQueueMoveCursor(unit, queue);
        sceneResetBlockFlags();
        sceneRunDefault(ov02RecordQueueCursorValue(unit));
        sceneRunDefault(ov02RecordPeekNext(unit));
    } else if (queue->flags & 8) {
        for (i = 0; i < queue->queuedCount; i++) {
            sceneActorResetFlags(queue->queuedValues[i]);
        }
    } else {
        recordQueueMoveCursor(unit, queue);
        sceneResetAndRun(ov02RecordQueueCursorValue(unit));
        if (queue->flags & 2) {
            queue->lastValueA = ov02RecordQueueCursorValue(unit);
        } else {
            queue->lastValueB = ov02RecordQueueCursorValue(unit);
        }
    }
}

void seVoiceStartDefaultCall(s32 voice);

void recordQueueMoveCursor(BattleUnitSide *unit, RecordQueue *queue)
{
    s32 buttons = dataVPadReadButtons(1);
    s32 cursor = queue->valueCursor;

    if (buttons & PAD_LEFT) {
        if (--queue->valueCursor < 0) {
            queue->valueCursor = queue->queuedCount - 1;
        }
    } else if (buttons & PAD_RIGHT) {
        if (++queue->valueCursor >= queue->queuedCount) {
            queue->valueCursor = 0;
        }
    }
    if (queue->valueCursor != cursor) {
        seVoiceStartDefaultCall(1);
    }
}

BattleUnitSide *ov02RecordQueueCursorValue(BattleUnitSide *unit) {
    RecordQueue *queue;

    queue = recordQueueForUnit(unit);
    if (!(queue->queuedCount > 0)) {
        return 0;
    }
    return queue->queuedValues[queue->valueCursor];
}

BattleUnitSide *ov02RecordPeekNext(BattleUnitSide *unit) {
    RecordQueue *queue;

    queue = recordQueueForUnit(unit);
    if (!(queue->queuedCount > 0)) {
        return 0;
    }
    return queue->queuedValues[queue->valueCursor + 1];
}

void ov02RecordNoOp(void) {

}
