/*
 * OV04 original TU 13: 0x00a9c918..0x00a9d408 (12 functions)
 */
#include "common.h"
#include "ov04/tu013.h"
#include "ov04/option_state.h"
#include "ov04/board.h"
#include "ov04/tu013.h"

/* Gives board `board` of gEntryCellTable the default camera. */
void boardSetDefaultCamera(s16 board)
{
    BoardImage *image = &gEntryCellTable[board];

    image->cameraFocus.vector.x = 0.0f;
    image->cameraFocus.vector.y = 4.0f;
    image->cameraFocus.vector.z = 0.0f;
    image->cameraFocus.vector.w = 1.0f;
    image->cameraPitch = 16.0f;
    image->cameraYaw = 0.0f;
    image->cameraDistance = 1024.0f;
}

/* The save data buffer of main (0x004B714C); not sure of its type. It is only 4-aligned. */
extern unsigned char D_4B714C[];

/* Copies boards 82..91 into gOptionWords, then gOptionWords into the save buffer. */
void optionStateSave(void)
{
    s32 i;

    for (i = 0; i < 10; i++) {
        gOptionWords.savedStages[i] = gEntryCellTable[(s16) (i + 82)];
    }
    __builtin_memcpy(D_4B714C, &gOptionWords, sizeof(gOptionWords));
}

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

int saveStateIndexGet(void);
extern signed char gCheatCodesEnabled;

void optionUnlocksUpdate(signed char unlockAll)
{
    int progress = saveStateIndexGet();

    if (gOptionWords.flags & 0x8000) {
        gCheatCodesEnabled = 1;
    }
    if (unlockAll == 1) {
        gOptionWords.flags |= 0x8080;
        progress = 284;
    }
    if (progress >= 28) {
        gOptionWords.flags |= 2;
    }
    if (progress >= 102) {
        gOptionWords.flags |= 4;
    }
    if (progress >= 164) {
        gOptionWords.flags |= 8;
    }
    if (progress >= 256) {
        gOptionWords.flags |= 0x10;
    }
    if (progress >= 284) {
        gOptionWords.flags |= 0x20;
    }
    if (indexBitRangeAllSet(0, 49) == 1) {
        gOptionWords.flags |= 0x40;
    }
    gScreenModeControlStorage.unlockedStages = 1;
    if (gOptionWords.flags & 0x80) {
        gOptionWords.flags |= 0x3E;
    }
    if (gOptionWords.flags & 2) {
        indexBitSet(0);
        indexBitSet(1);
        indexBitSet(2);
        indexBitSet(3);
        indexBitSet(4);
        indexBitSet(5);
    }
    if (gOptionWords.flags & 4) {
        indexBitSet(6);
        indexBitSet(8);
        indexBitSet(9);
        indexBitSet(10);
        indexBitSet(11);
        gScreenModeControlStorage.unlockedStages = 2;
    }
    if (gOptionWords.flags & 8) {
        indexBitSet(12);
        indexBitSet(13);
        indexBitSet(14);
        gScreenModeControlStorage.unlockedStages = 3;
    }
    if (gOptionWords.flags & 0x10) {
        indexBitSet(7);
        indexBitSet(15);
        indexBitSet(16);
        gScreenModeControlStorage.unlockedStages = 4;
    }
    if (gOptionWords.flags & 0x20) {
        indexBitSet(17);
        indexBitSet(18);
        indexBitSet(19);
        indexBitSet(20);
        gScreenModeControlStorage.unlockedStages = 5;
    }
    if (gOptionWords.flags & 0x40) {
        gScreenModeControlStorage.unlockedStages = 6;
    }
    if (gOptionWords.flags & 0x80) {
        gScreenModeControlStorage.unlockedStages = 10;
    }
}
