#ifndef INCLUDE_MAIN_TU401_H
#define INCLUDE_MAIN_TU401_H

typedef int s32;

typedef struct SetupPair {
    int high;
    int low;
} SetupPair;

typedef struct SetupRequest {
    int countA;
    int countB;
    int mode;
    int rowCount;
    int wordC;
    SetupPair pairs[22];
} SetupRequest;

/* Copies a setup request into the plane ring block. It starts the ring when the row count goes from zero to non-zero and stops it the other way round. */
void planeRingSetup(SetupRequest *request);

/* Sets or clears one sequence flag group of the plane ring block: flagGroup 1, 2, 3 and 5 are the single bits 0x0200, 0x0400, 0x0800 and 0x1000; group 4 is the three bits 0x0E00. */
void planeRingSetFlagGroup(s32 flagGroup, s32 enable);

/* Sets or clears sequence flag bit 0x0020 of the plane ring block. */
void planeRingSetFlag0020(s32 enable);

void slotMarkUsed(s32 usedSlotId);

/* Clears the used flag of the twelve slots. */
void slotUsedFlagsClearAll(void);

#endif /* INCLUDE_MAIN_TU401_H */
