/*
 * OV04 original TU 13: 0x00a9c918..0x00a9d408 (12 functions)
 */
#include "common.h"
#include "ov04/option_state.h"
#include "ov04/tu013.h"

INCLUDE_ASM("asm/nonmatchings/ov04/tu013", func_00A9C918);

INCLUDE_ASM("asm/nonmatchings/ov04/tu013", func_00A9C980);

INCLUDE_ASM("asm/nonmatchings/ov04/tu013", func_00A9CAE8);

INCLUDE_ASM("asm/nonmatchings/ov04/tu013", func_00A9CCB0);

typedef short s16;
typedef int s32;
/* gOptionWords.bitmapWords: one bit per index, 32 indices per word. The second bitmap starts at word 1. */

s32 indexBitTest(s16 bitIndex)
{
  s32 bitmapWordIndex;
  s32 bitMask;
  bitmapWordIndex = bitIndex / 32;
  bitMask = 1 << bitIndex;
  return (gOptionWords.bitmapWords[bitmapWordIndex] & bitMask) != 0;
}

void indexBitSet(s16 bitIndex)
{
  s32 bitmapWordIndex;
  s32 *bitmapWordPtr;
  s32 updatedWord;
  bitmapWordIndex = bitIndex / 32;
  bitmapWordPtr = &gOptionWords.bitmapWords[bitmapWordIndex];
  updatedWord = *bitmapWordPtr | (1 << bitIndex);
  *bitmapWordPtr = updatedWord;
}

s32 indexBitTestSecond(s16 bitIndex)
{
  s32 bitmapWordIndex;
  s32 bitMask;
  bitmapWordIndex = bitIndex / 32;
  bitMask = 1 << bitIndex;
  return (gOptionWords.bitmapWords[bitmapWordIndex + 1] & bitMask) != 0;
}

s32 indexBitRangeAllSet(s16 firstBit, s16 lastBit)
{
    s16 limit = lastBit;
    s32 hasFirstBit = firstBit != -1;
    s32 bitIndex = 0;

    if (lastBit == -1) {
        limit = 99;
    }
    if (hasFirstBit) {
        bitIndex = firstBit;
    }
    for (; bitIndex <= limit; bitIndex++) {
        if (indexBitTestSecond(bitIndex) == 0) {
            return 0;
        }
    }
    return 1;
}


void indexBitSetSecond(s16 bitIndex)
{
  s32 bitmapWordIndex;
  s32 *bitmapWordPtr;
  s32 updatedWord;
  s32 *secondBitmap;
  bitmapWordIndex = bitIndex / 32;
  /* Adding 1 folds an address instruction that the original keeps. */
  secondBitmap = gOptionWords.bitmapWords - -1;
  bitmapWordPtr = &secondBitmap[bitmapWordIndex];
  updatedWord = *bitmapWordPtr | (1 << bitIndex);
  *bitmapWordPtr = updatedWord;
}

void indexBitClearSecond(s16 bitIndex)
{
  s32 bitmapWordIndex;
  s32 *bitmapWordPtr;
  s32 updatedWord;
  s32 *secondBitmap;
  bitmapWordIndex = bitIndex / 32;
  /* Adding 1 folds an address instruction that the original keeps. */
  secondBitmap = gOptionWords.bitmapWords - -1;
  bitmapWordPtr = &secondBitmap[bitmapWordIndex];
  updatedWord = *bitmapWordPtr & (~(1 << bitIndex));
  *bitmapWordPtr = updatedWord;
}


void indexBitRangeSetSecond(s16 firstBit, s16 lastBit)
{
    s16 limit = lastBit;
    s32 hasFirstBit = firstBit != -1;
    s32 bitIndex = 0;

    if (lastBit == -1) {
        limit = 99;
    }
    if (hasFirstBit) {
        bitIndex = firstBit;
    }
    for (; bitIndex <= limit; bitIndex++) {
        indexBitSetSecond(bitIndex);
    }
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu013", func_00A9D1A0);
