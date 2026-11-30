/*
 * OV04 original TU 13: 0x00a9c918..0x00a9d408 (12 functions)
 */
#include "common.h"
#include "ov04/tu021.h"
#include "main/tu060.h"
#include "ov04/tu013.h"
#include "ov04/option_state.h"
#include "ov04/board.h"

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

/* Loads the options and the boards they save. */
void optionStateLoad(void)
{
    s32 i;

    /* The original copies inline. */
    __builtin_memcpy(&gOptionWords, D_4B714C, sizeof(gOptionWords));
    optionStateInitDefaults();
    optionUnlocksUpdate(0);

    gScreenModeControlStorage.cancelButtons = (gOptionWords.confirmButton == 0x20) ? 0x40 : 0x20;

    for (i = 0; i < 10; i++) {
        s16 stage = i + 82;

        gEntryCellTable[stage] = gOptionWords.savedStages[i];
        gScreenModeControlStorage.stageCacheLoaded[stage - 2] = 1;
    }
}

/* The options of a new game: the ten saved boards are empty. */
void optionStateInitDefaults(void)
{
    s32 i;
    s32 stage;
    s32 group;
    s32 row;
    s32 column;
    s32 lift;
    BoardImage *board;

    if (gOptionWords.flags & 1) {
        return;
    }
    gOptionWords.flags = OPTION_STAGE_ONMEMORY | 0x1201;
    gOptionWords.cameraSpeed = 1;
    gOptionWords.confirmButton = 0x20;
    gScreenModeControlStorage.cancelButtons = 0x40;
    gOptionWords.reverseCameraX = 0;
    gOptionWords.reverseCameraY = 0;
    bestRecordsClear();
    for (i = 0; i < 4; i++) {
        gOptionWords.liftPad[i] = 0;
    }
    for (i = 0; i < 4; i++) {
        gOptionWords.characterIndex[i] = i;
    }
    /* One word of character bits: the original has the loop. */
    for (i = 0; i < 1; i++) {
        gOptionWords.bitmapWords[i] = 0;
    }
    for (i = 0; i < 4; i++) {
        indexBitSet(i);
    }
    for (i = 0; i < 4; i++) {
        gOptionWords.bitmapWords[i + 1] = 0;
    }
    for (stage = 0; stage < 10; stage++) {
        board = &gOptionWords.savedStages[stage];
        for (group = 0; group < BOARD_CELL_GROUPS; group++) {
            for (row = 0; row < BOARD_ROWS; row++) {
                for (column = 0; column < BOARD_COLUMNS; column++) {
                    board->cells[BOARD_CELL_INDEX(group, row, column)] = 0;
                    gScreenModeControlStorage.cellTransforms[BOARD_CELL_INDEX(group, row, column)] = -1;
                }
            }
        }
        for (lift = 0; lift < LIFT_COUNT; lift++) {
            board->liftCoords[lift].cellGroupIndex = board->liftCoords[lift].rowIndex
                = board->liftCoords[lift].columnIndex = 0;
            board->liftTravel[lift] = -1;
            board->liftDirection[lift] = 0;
        }
        board->counterA = 1;
        board->counterB = 1;
        board->cameraFocus.vector.x = 8.5f;
        board->cameraFocus.vector.y = 1.5f;
        board->cameraFocus.vector.z = 11.5f;
        board->cameraPitch = -0.6285035f;
        board->cameraYaw = 0.3247778f;
        board->cameraDistance = 26.75998f;
        /* The original copies the two texts inline. */
        __builtin_strcpy(board->title, "EMPTY!");
        __builtin_strcpy(board->hint, "NoHint!");
    }
}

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

void optionUnlocksUpdate(signed char unlockAll)
{
    int progress = saveStateIndexGet();

    if (gOptionWords.flags & OPTION_MASTER_CODE) {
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
