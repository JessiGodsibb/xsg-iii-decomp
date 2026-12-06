#ifndef INCLUDE_MAIN_TU009_H
#define INCLUDE_MAIN_TU009_H

typedef unsigned char u8;

typedef int s32;

typedef unsigned short u16;

typedef struct FlagBlock {
    u8 unk_00[0x2C];
    u16 flags2C;
    u16 flags2E;
    u16 flags30;
    u16 flags32;
} FlagBlock;

s32 flagsHaveBits32(FlagBlock *flagBlock, s32 mask);

#endif /* INCLUDE_MAIN_TU009_H */
