#ifndef INCLUDE_MAIN_TU402_H
#define INCLUDE_MAIN_TU402_H

typedef int s32;

void stateResetSystems(void);

/* Stores the leading run of non-zero slot values and clears every slot from the first zero slot on. */
void valueTableStorePrefix(s32 *slotLevels);

void pendingValueCommit(s32 pendingCounterValue);

void recordSubmitPlain(s32 id, s32 submitValue, s32 submitFlags);

void recordQueueService(void);

#endif /* INCLUDE_MAIN_TU402_H */
