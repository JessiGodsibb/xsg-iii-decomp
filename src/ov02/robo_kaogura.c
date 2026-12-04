/*
 * Original TU 96: 0x00ab6298..0x00ab6770 (11 functions)
 */
#include "common.h"

INCLUDE_ASM("asm/nonmatchings/ov02/robo_kaogura", func_00AB6298);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_kaogura", func_00AB62E8);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_kaogura", func_00AB63A0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_kaogura", func_00AB6460);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_kaogura", func_00AB64E8);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_kaogura", func_00AB65A8);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_kaogura", func_00AB66B0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_kaogura", func_00AB66E0);

typedef int s32;

/* The size of the script buffer that roboScriptBufferClear zeroes. */
#define ROBO_SCRIPT_BUFFER_BYTES 0x44

s32 func_00AB62E8();
s32 func_00AB66B0(s32);

/* Applies the second script argument: resolves it with func_00AB62E8 and passes it to func_00AB66B0. */
void roboScriptApplySecond(void) {
    s32 resolvedSecondArg;

    resolvedSecondArg = func_00AB62E8();
    func_00AB66B0(resolvedSecondArg);
}

s32 func_00AB63A0();
s32 func_00AB66E0(s32);

/* Applies the third script argument: resolves it with func_00AB63A0 and passes it to func_00AB66E0. */
void roboScriptApplyThird(void) {
    s32 resolvedThirdArg;

    resolvedThirdArg = func_00AB63A0();
    func_00AB66E0(resolvedThirdArg);
}

s32 memset();

/* Zeroes the script buffer. */
void roboScriptBufferClear(void *scriptBuffer) {
    memset(scriptBuffer, 0, ROBO_SCRIPT_BUFFER_BYTES);
}
