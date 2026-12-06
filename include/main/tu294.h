#ifndef INCLUDE_MAIN_TU294_H
#define INCLUDE_MAIN_TU294_H

typedef int s32;

/* Queues callback with its arg for the scratch batch run by scratchBatchRunCallbacks; a full queue (7 entries) drops it. */
void scratchBatchQueueCallback(void (*callback)(void), s32 queuedArg);

void movieBegin(void);

void movieStepIfActive(void);

void movieShutdown(void);

void movieSetFlagByte(s32 movieSlotId, s32 movieSlotByteOffset, s32 movieFlagValue);

#endif /* INCLUDE_MAIN_TU294_H */
