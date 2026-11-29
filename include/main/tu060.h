/* header_harvest: hand-maintained (tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU060_H
#define INCLUDE_MAIN_TU060_H

/* Functions of main/tu060 used by other TUs. */

int rndRollKind(int rollKind);
int Get_Rnd_001B8CD0(int rndKind, int rndIndex);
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
int func_001B8D08(int rndKind, int rndIndex, int value);
int func_001B9590(int key);

/* Get_Rnd_001B8CD0 / func_001B8D08: the save random table has RND_TABLE_STRIDE entries per kind; kind RND_KIND_STATE
 * is stored in gSaveRndState instead. */
#define RND_KIND_STATE 10
#define RND_TABLE_STRIDE 0xC0

#endif
