/* header_harvest: hand-maintained (tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU060_H
#define INCLUDE_MAIN_TU060_H

/* Functions of main/tu060 used by other TUs. */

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

extern signed char gInventoryTable[];
extern int gInventoryMoney;

#endif
