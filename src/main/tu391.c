#include "common.h"

#include "main/xgl_render.h"
void xglFontFlush(void);
void func_002D3548(XglPacket *packet);
void func_002D36E0(XglPacket *packet);
extern XglRenderStateBlock gRenderStateBlock;

typedef int s32;

/* Selects the final packet callback in slot 19 of the render state block: func_002D36E0 for
 * mode 1, func_002D3548 otherwise. The font is flushed before and after.
 * kept: the goto skips the second store; an if/else form changes the emitted code. */
void xglFontSelectFinalCallback(s32 mode) {
    xglFontFlush();
    if (mode != 0) {
        if (mode == 1) {
            if (gRenderStateBlock.finalPacketCallbacks[19] != func_002D36E0) {
                gRenderStateBlock.finalPacketCallbacks[19] = func_002D36E0;
            }
            goto done;
        }
    }
    if (gRenderStateBlock.finalPacketCallbacks[19] != func_002D3548) {
        gRenderStateBlock.finalPacketCallbacks[19] = func_002D3548;
    }
done:
    xglFontFlush();
}

typedef unsigned char u8;

extern s32 D_004C83F8[];

void gameClearRuntimeFlag(void) {
    D_004C83F8[0] = 0;
}

s32 vmArgGet(s32 vm, s32 argIndex);
signed char soundTableByteGet(s32 index);
void soundTableByteSet(s32 index, s32 value);
s32 messageTextGet(s32 messageId);
s32 playMpeg2(s32 text, s32 arg);
void seVoiceStartDefault(s32 id);

s32 sbNativeMpegPlay(s32 vm, s32 *playResult) {
    s32 mpegKind;
    s32 mpegArg;
    s32 soundTableRow;
    s32 soundTableValue;
    s32 soundTableSetRow;
    s32 messageText;

    mpegKind = vmArgGet(vm, 2);
    mpegArg = vmArgGet(vm, 1);
    soundTableRow = vmArgGet(vm, 1);
    soundTableValue = soundTableByteGet(soundTableRow - 1);
    if (mpegKind < 4) {
        soundTableSetRow = vmArgGet(vm, 1);
        soundTableByteSet(soundTableSetRow - 1, mpegKind);
    }
    switch (mpegKind) {
    case 1:
        messageText = messageTextGet(340);
        if (playMpeg2(messageText, mpegArg) != 0) {
            if (soundTableValue != mpegKind) {
                seVoiceStartDefault(12);
            }
            *playResult = mpegKind;
        }
        break;
    case 2:
        messageText = messageTextGet(341);
        if (playMpeg2(messageText, mpegArg) != 0) {
            *playResult = 1;
        }
        break;
    case 3:
        messageText = messageTextGet(342);
        if (playMpeg2(messageText, mpegArg) != 0) {
            if (soundTableValue != mpegKind) {
                seVoiceStartDefault(39);
            }
            *playResult = 1;
        }
        break;
    }
    return 1;
}

void sbNativeTableByteRead(s32 vm) {
    s32 byteRow;

    byteRow = vmArgGet(vm, 1);
    soundTableByteGet(byteRow - 1);
}

extern u8 D_00402858[];

s32 sbStatusFlag10Test(void) {
    if ((D_00402858[0] & 0x10) != 0) {
        return 1;
    }
    return 0;
}

s32 seVoiceSlotAdvance(s32 count, s32 index);

s32 sbNativeIndexedCall(s32 vm) {
    s32 callCount;
    s32 callIndex;
    s32 callResult;

    callCount = vmArgGet(vm, 1);
    callIndex = vmArgGet(vm, 2);
    callResult = 0;
    if (callCount > 0) {
        callResult = seVoiceSlotAdvance(callCount, callIndex);
    }
    return callResult;
}

s32 sbStatusLevelGet(void) {
    if (!(!(D_00402858[0] & 4))) {
        return 2;
    }
    if ((D_00402858[0] & 2) != 0) {
        return 1;
    }
    return 0;
}

extern u8 gSoundTableRowFlags[];

/* Native: when D_00402858[index] is zero, marks gSoundTableRowFlags[index] with bit 2. The second
 * argument is read and dropped. */
s32 sbNativeTableFlagMark(s32 vm) {
    s32 index;

    index = vmArgGet(vm, 1);
    vmArgGet(vm, 2);
    if (((signed char *) D_00402858)[index] == 0) {
        gSoundTableRowFlags[index] |= 2;
    }
    return 1;
}

/* D_004C8400 (+0x70, the global fade callback) and D_004C8410 (+0x80, the video mode bytes) are fields of
   gRenderStateBlock (xgl_render.c). */
extern s32 D_004C8400[];
extern u8 D_004C8410[];
