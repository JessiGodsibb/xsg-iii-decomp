/* header_harvest: hand-maintained (tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU060_H
#define INCLUDE_MAIN_TU060_H

/* Functions of main/tu060 used by other TUs. */

#include "shared.h"

/* Save image written by stateSave and read back by stateRestore (0xA40 bytes). */
typedef struct StateSaveImage {
    s32 saveTag;                        /* 0x00: copy of GameLoopBlock.valueSlotId, the map id */
    f32 positionX;                      /* 0x04: position of display model 0 (model +0x40); the placement starts
                                                 put 0x04..0x10 back into GameLoopBlock.valueSlotPosition */
    f32 positionY;                      /* 0x08: model +0x44 */
    f32 positionZ;                      /* 0x0C: model +0x48 */
    f32 positionW;                      /* 0x10: model subobject +0x54 */
    s32 saveStateIndex;                     /* 0x14 */
    u8 bitmapA[0x80];                   /* 0x18: copy of gSaveBitmapA */
    u8 saveFlagBytes[0x20];                 /* 0x98: copy of gSaveFlagBytes */
    u8 saveWordTable[0x200];                 /* 0xB8: copy of gSaveWordTable */
    u8 bitmapB[0x80];                   /* 0x2B8: copy of gSaveBitmapB */
    s8 inventoryTable[0x6C0];           /* 0x338: copy of gInventoryTable */
    s32 money;                          /* 0x9F8: copy of gInventoryMoney */
    u8 tail[0x44];                      /* 0x9FC: copy of D_0031A560 */
} StateSaveImage;

s32 stateSave(StateSaveImage *saveImage);
s32 stateRestore(StateSaveImage *saveImage);

int rndRollKind(int rollKind);
int itemCountGet(int category, int itemId);
int bitmapTestBit(int bitIndex);
int bitmapSetBit(int bitIndex, int newBit);
int bitmapSecondTestBit(int bitIndex);
int bitmapSecondSetBit(int bitIndex, int newBit);
int saveStateIndexGet(void);
int saveStateIndexSet(int saveStateIndex);
unsigned char saveFlagByteGet(int flagNumber);
int saveFlagByteSet(int flagNumber, int storedFlagByte);
int func_001B8B58(int bitIndex, int useSecondHalf);
int func_001B8BA0(int bitIndex, int useSecondHalf, int newBit);
int itemCountSet(int category, int itemId, int count);
int func_001B9590(int key);

/* itemCountGet / itemCountSet: the inventory gInventoryTable holds INVENTORY_CATEGORY_CAPACITY item counts per category
 * ([category * INVENTORY_CATEGORY_CAPACITY + itemId]); category INVENTORY_KIND_MONEY is the money, gInventoryMoney. */
#define INVENTORY_KIND_MONEY 10
#define INVENTORY_CATEGORY_CAPACITY 0xC0
/* Most money gInventoryMoney holds (itemCountSet and inventoryMoneyAdd clamp to it). */
#define INVENTORY_MONEY_MAX 99999999

extern signed char gInventoryTable[];
extern int gInventoryMoney;

void func_001B9228(void);

#endif
