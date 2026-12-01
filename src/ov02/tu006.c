/*
 * OV02 original TU 6: 0x00a83b80..0x00a83ce0 (6 functions)
 */
#include "common.h"
#include "shared.h"
#include "ov02/tu006.h"

void commandQueueInit(CommandQueue *queue, void *entryStorage, int entryCapacity) {
    commandQueueReset(queue);
    queue->entryStorage = entryStorage;
    queue->entryCapacity = entryCapacity;
}

void commandQueueReset(CommandQueue *queue)
{
    queue->commandWaitFrames = 0;
    queue->cursor = 0;
    queue->commandSteps = 0;
    queue->limit = -1;
}

/* True once the cursor at +4 has passed the limit at +8. */
int commandQueueDone(CommandQueue *queue)
{
    return queue->cursor > queue->limit;
}

/* The part of a BattleUnitCommand the queue keeps. */
typedef struct CommandQueueEntry {
    int words[COMMAND_QUEUE_ENTRY_BYTES / sizeof(int)];
} CommandQueueEntry;

void commandQueuePush(CommandQueue *queue, const void *command)
{
    if (++queue->limit < queue->entryCapacity && command != 0) {
        ((CommandQueueEntry *) queue->entryStorage)[queue->limit] = *(const CommandQueueEntry *) command;
    }
}

void *commandQueueNext(CommandQueue *queue) {
    if (commandQueueDone(queue) != 0) {
        commandQueueReset(queue);
        return 0;
    }
    return (s8 *) queue->entryStorage + (queue->cursor * COMMAND_QUEUE_ENTRY_BYTES);
}

void *commandQueueAdvance(CommandQueue *queue) {
    void *entry;
    s32 cursor;

    entry = commandQueueNext(queue);
    if (entry != 0) {
        cursor = queue->cursor + 1;
        queue->cursor = cursor;
    }
    return entry;
}
