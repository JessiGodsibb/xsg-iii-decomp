/*
 * OV02 original TU 6: 0x00a83b80..0x00a83ce0 (6 functions)
 */
#include "common.h"
#include "ov02/tu006.h"

typedef signed char s8;
typedef int s32;

void commandQueueReset(CommandQueue *queue);

void commandQueueInit(CommandQueue *queue, void *entryStorage, s32 entryCapacity) {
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
s32 commandQueueDone(CommandQueue *queue)
{
  return queue->cursor > queue->limit;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu006", commandQueuePush);

s32 commandQueueDone(CommandQueue *queue);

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
