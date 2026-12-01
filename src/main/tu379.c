#include "common.h"

typedef int s32;

extern s32 func_00A84BF0(s32, s32);
extern s32 func_00A84CE0(s32, s32);
extern s32 func_00A84D58(s32, s32);
extern s32 func_00A84DD0(s32, s32);
extern s32 func_00A84E48(s32, s32);
extern s32 func_00A84EC0(s32, s32);
extern s32 func_00A84F38(s32, s32);
extern s32 func_00A84FB0(s32, s32);
extern s32 func_00A850F0(s32, s32);

/* Looks up one of nine overlay values by statCategory (0..8), each through its own
 * func_00A84xxx getter with value and 0; any other kind returns 0.
 * kept: the unsigned kind compare (sltiu) stays. */
s32 commandStatByKind(s32 statCategory, s32 statId) {
    s32 result;

    if ((unsigned int) statCategory < 9U) {
        switch (statCategory) {
        case 0:
            result = func_00A84BF0(statId, 0);
            break;
        case 1:
            result = func_00A84D58(statId, 0);
            break;
        case 2:
            result = func_00A84DD0(statId, 0);
            break;
        case 3:
            result = func_00A84CE0(statId, 0);
            break;
        case 4:
            result = func_00A84E48(statId, 0);
            break;
        case 5:
            result = func_00A84EC0(statId, 0);
            break;
        case 6:
            result = func_00A84F38(statId, 0);
            break;
        case 7:
            result = func_00A84FB0(statId, 0);
            break;
        case 8:
            result = func_00A850F0(statId, 0);
            break;
        }
    } else {
        result = 0;
    }
    return result;
}

extern s32 gGameLoopRuntimeStorage[];
s32 bitmapTestBit(s32 bit);

s32 masterFlagTest(void)
{
  s32 masterFlagBit;
  s32 isEnabled;
  int overrideBitSet;
  masterFlagBit = gGameLoopRuntimeStorage[0];
  isEnabled = 1;
  masterFlagBit &= 0x08000000;
  masterFlagBit = masterFlagBit != 0;
  overrideBitSet = bitmapTestBit(0xC7);
  isEnabled = 1;
  if (overrideBitSet == 0)
  {
    isEnabled = masterFlagBit;
  }
  return isEnabled;
}

s32 saveStateIndexGet();
s32 masterFlagTest();

s32 masterFlagValueGet(void)
{
  s32 overrideValue;
  s32 isEnabled;
  isEnabled = masterFlagTest();
  overrideValue = 0x189;
  if (isEnabled == 0)
  {
    overrideValue = saveStateIndexGet();
  }
  return overrideValue;
}
