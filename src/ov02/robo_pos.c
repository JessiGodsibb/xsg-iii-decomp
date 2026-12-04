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

const float gRoboPosDistanceChoices[4] = {
    0.0f, 8.0f, 16.0f, 24.0f
};
const s32 gRoboPosWeightsDefault[4] = {
    30, 30, 25, 15
};
const s32 gRoboPosWeightsForced[4] = {
    100, 0, 0, 0
};
const s32 gRoboPosWeightsMode13[4] = {
    80, 20, 0, 0
};
const s32 gRoboPosWeightsMode14[4] = {
    20, 40, 30, 10
};
const s32 gRoboPosWeightsMode15[4] = {
    20, 30, 40, 10
};
const s32 gRoboPosWeightsMode16[4] = {
    80, 20, 0, 0
};
const float gRoboPosBaseDistance[6] = {
    24.0f, 24.0f, 24.0f, 14.0f, 8.0f, 0.0f
};
typedef struct RoboPosRecord {
    s32 kind;
    float weight;
    s32 target;
    float factor;
} RoboPosRecord;

const RoboPosRecord gRoboPosRecordKindOne =
    { 1, 1.0f, 0, 1.0f };
const RoboPosRecord gRoboPosRecordKindTwo =
    { 2, 1.0f, 0, 1.0f };
const RoboPosRecord gRoboPosRecordSetA[3] = {
    { 1, 1.0f, 2, 1.39999998f },
    { 2, 1.39999998f, 1, 1.0f },
    { 3, 1.0f, 0, 1.0f }
};
const RoboPosRecord gRoboPosRecordSetB[3] = {
    { 4, 1.0f, 0, 1.0f },
    { 2, 0.649999976f, 2, 1.85000002f },
    { 2, 1.85000002f, 2, 0.649999976f }
};
const RoboPosRecord gRoboPosRecordSetC[3] = {
    { 3, 1.5f, 2, 0.899999976f },
    { 2, 0.800000012f, 3, 1.5f },
    { 1, 1.0f, 4, 1.5f }
};
const char gRoboPosListNumAssertMessage[16] = "nListNum < 5";
const char gRoboPosSourceFile[16] = "robo_pos.euc.c";
const char gRoboPosRecordIndexAssertMessage[24] = "0 < nNum && nNum <= 5";
const char gRoboPosBaseDistanceAssertMessage[56] = "0 <= nNum && nNum < (int)NUM_OF(s_afBaseDistance)";
const char gRoboPosListBufferAssertMessage[24] = "*pnListNum < nBufSize";
