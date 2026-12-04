/*
 * Battle TU 87: 0x00ab0868..0x00ab12b8 (9 functions). The word shuffle and six hand-written functions still in asm.
 */
#include "common.h"

INCLUDE_ASM("asm/nonmatchings/ov02/robo_pos", func_00AB0868);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_pos", func_00AB0B30);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_pos", func_00AB0BE8);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_pos", func_00AB0CA8);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_pos", func_00AB0D88);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_pos", func_00AB0F20);

typedef int s32;
s32 xglSRand();

/* Swaps two words at random indices once for each of the shuffleWordCount words; does nothing for a count of 0 or less. */
void shuffleWordTable(s32 *shuffledWords, s32 shuffleWordCount) {
    s32 firstSwapIndex;
    s32 secondSwapIndex;
    s32 remaining;
    s32 swapWord;

    if (shuffleWordCount > 0) {
        remaining = shuffleWordCount;
        do {
            firstSwapIndex = xglSRand() % shuffleWordCount;
            remaining -= 1;
            secondSwapIndex = xglSRand() % shuffleWordCount;
            swapWord = shuffledWords[secondSwapIndex];
            shuffledWords[secondSwapIndex] = shuffledWords[firstSwapIndex];
            shuffledWords[firstSwapIndex] = swapWord;
        } while (remaining != 0);
    }
}
INCLUDE_ASM("asm/nonmatchings/ov02/robo_pos", func_00AB1010);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_pos", func_00AB1100);
