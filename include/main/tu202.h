#ifndef INCLUDE_MAIN_TU202_H
#define INCLUDE_MAIN_TU202_H

typedef unsigned char u8;

struct MovieSlotCycle {
    u8 unmodeled_00[0x8];
    unsigned int frameCount; /* +0x08 */
};

struct MovieSlotPlayback {
    u8 unmodeled_00[0x4F0];
    float unk_4F0; /* +0x4F0: converted to an int for the info line */
    u8 unmodeled_4F4[0x20];
    struct MovieSlotCycle *cycle; /* +0x514 */
};

#endif /* INCLUDE_MAIN_TU202_H */
