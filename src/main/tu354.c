#include "common.h"
#include "main/find_native_method.h"

typedef char *va_list;

#define va_start(args, last) ((args) = (va_list)__builtin_next_arg(last) - (8 - __builtin_args_info(2)) * 8)

typedef unsigned char u8;

extern SbNativeMethod idNativeTable[];
extern char idModuleName[];
s32 sbNativeOwnerAdd(const char *name, void *methods);

void sbRegisterIdNatives(void) {
    sbNativeOwnerAdd(idModuleName, idNativeTable);
}

s32 saveStateIndexGet(void);

/* Progress tier of the current save state: 0 below index 116, 1 from 116, 2 from 347 up to 376, 3 from 376. */
s32 saveProgressTierGet(void) {
    s32 saveStateIndex = saveStateIndexGet();
    s32 progressTier = 0;

    if (saveStateIndex >= 116) {
        progressTier = 1;
        if (saveStateIndex >= 347) {
            progressTier = saveStateIndex < 376 ? 2 : 3;
        }
    }
    return progressTier;
}

void func_AB7538(void);
s32 printf(const char *format, ...);

/* Prints the "KomatsuTest" debug banner, then runs the test hook func_AB7538. */
void debugPrintTestBanner(void) {
    printf("KomatsuTest\n");
    func_AB7538();
}

extern char gDebugNewline[];
s32 vsprintf(char *str, const char *format, va_list args);

void debugPrintf(const char *format, ...) {
    va_list formatArgs;
    u8 messageBuffer[0x100];
    va_start(formatArgs, format);

    vsprintf(messageBuffer, format, formatArgs);
    printf(messageBuffer);
    printf(gDebugNewline);
}

s32 mapFlagBitSetLowNative();
s32 mapFlagBitSetHighNative();
s32 sbNativeSlotStartWithArgs(s32 vm);
s32 mapFlagPairSetNative();
s32 undulateVectorSetInScaleNative();
s32 undulateVectorSetPointScaleNative();
s32 undulateVectorEnableNative();
s32 undulateFlagSetNative();
s32 undulateFlagByteSetNative();
s32 undulateNativeSetIndex(s32 vm);
extern char D_00542DE8[];
extern char D_00542DD8[];
extern char D_00542DD0[];
extern char D_00542DC0[];
extern char D_00542DB0[];
extern char D_00542DA0[];
extern char D_00542D90[];
extern char D_00542D88[];
extern char D_00542D80[];
extern char D_00542D78[];

SbNativeMethod idNativeTable[11] = {
    { D_00542DE8, mapFlagBitSetLowNative, 0 },
    { D_00542DD8, mapFlagBitSetHighNative, 0 },
    { D_00542DD0, sbNativeSlotStartWithArgs, 0 },
    { D_00542DC0, mapFlagPairSetNative, 0 },
    { D_00542DB0, undulateVectorSetInScaleNative, 0 },
    { D_00542DA0, undulateVectorSetPointScaleNative, 0 },
    { D_00542D90, undulateVectorEnableNative, 0 },
    { D_00542D88, undulateFlagSetNative, 0 },
    { D_00542D80, undulateFlagByteSetNative, 0 },
    { D_00542D78, undulateNativeSetIndex, 0 },
    { 0, 0, 0 },
};

char gDebugNewline[4] = "\n";
