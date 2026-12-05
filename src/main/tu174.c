#include "common.h"
#include "main/tu174.h"

INCLUDE_ASM("asm/main/nonmatchings/tu174", func_00220618);

typedef signed char s8;
typedef short s16;
typedef int s32;
typedef unsigned char u8;
extern s8 gPendingGlyphActive;
extern s8 gPendingGlyphKind;
extern s8 gPendingGlyphFade;
extern s16 gPendingGlyphX;
extern s16 gPendingGlyphY;
extern s32 gSheetIndex;
extern s16 gSheetDrawLimit;
extern s8 gSheetOffset;
extern s8 gSheetTargetOffset;
extern s32 gSheetPanOffset;
extern s32 gSheetWidth;
extern s32 gSheetNeedsScroll;

void sheetStateReset(void) {
    gSheetIndex = 0;
    gSheetDrawLimit = 0;
    gSheetOffset = 0;
    gSheetTargetOffset = 0;
    gSheetPanOffset = 0;
    gSheetWidth = 0;
    gSheetNeedsScroll = 0;
    gPendingGlyphX = 0;
    gPendingGlyphY = 0;
    gPendingGlyphKind = 0;
    gPendingGlyphFade = 0;
    gPendingGlyphActive = 0;
}

s32 xglFontCountLines(s32);
s32 xglFontGetMultilineWidth(s32);
s32 xglFontExpandButtonEscapes();

void sheetSetIndex(s32 newSheetIndex) {
    if (gSheetIndex != newSheetIndex) {
        gSheetIndex = newSheetIndex;
        if (gSheetDrawLimit >= 0x320) {
            gSheetDrawLimit = 0x320;
        }
        if (newSheetIndex != 0) {
            xglFontExpandButtonEscapes();
            gSheetTargetOffset = xglFontCountLines(newSheetIndex) * 0x14;
            gSheetWidth = xglFontGetMultilineWidth(newSheetIndex);
        } else {
            gPendingGlyphActive = 0;
            gSheetWidth = 0;
            gSheetTargetOffset = -0x18;
        }
        gSheetPanOffset = 0;
        if (gSheetWidth >= 0x1E1) {
            gSheetNeedsScroll = 1;
            return;
        }
        gSheetNeedsScroll = 0;
    }
}

extern s8 gVsyncsPerFrame;

/* Per-frame tick of the help window: grows gSheetDrawLimit by gVsyncsPerFrame (x16 up to 0x100, or up to 0x320 while
 * a sheet is set), pans a scrolling sheet and wraps it at gSheetWidth + 0x20, and eases gSheetOffset toward
 * gSheetTargetOffset by 4. */
void sheetUpdate(void) {
    if (gSheetIndex != 0 && gSheetDrawLimit < 0x320) {
        gSheetDrawLimit += gVsyncsPerFrame << 4;
    } else if (gSheetDrawLimit < 0x100) {
        gSheetDrawLimit += gVsyncsPerFrame << 4;
        if (gSheetDrawLimit > 0x100) {
            gSheetDrawLimit = 0x100;
        }
    } else if (gSheetNeedsScroll != 0) {
        if (gSheetDrawLimit >= 0x349) {
            gSheetPanOffset += gVsyncsPerFrame;
            if (gSheetWidth + 0x20 < gSheetPanOffset) {
                gSheetPanOffset = gSheetPanOffset - gSheetWidth - 0x20;
            }
        } else {
            gSheetDrawLimit += gVsyncsPerFrame;
        }
    }
    if (gSheetTargetOffset > gSheetOffset) {
        gSheetOffset += 4;
    }
    if (gSheetTargetOffset < gSheetOffset) {
        gSheetOffset -= 4;
    }
}

s32 func_00220618(s32, s32, s32, s16, s32);

void sheetDrawFrame(s32 position) {
    if (gSheetNeedsScroll != 0) {
        func_00220618(0x18 - gSheetPanOffset, position - gSheetOffset, gSheetIndex, gSheetDrawLimit, 1);
        func_00220618((gSheetWidth - gSheetPanOffset) + 0x38, position - gSheetOffset, gSheetIndex, gSheetDrawLimit, 0);
        return;
    }
    func_00220618(0x18, position - gSheetOffset, gSheetIndex, gSheetDrawLimit, 1);
}

s32 sheetGetIndex(void) {
    return gSheetIndex;
}

void sheetLatchTarget(void) {
    gSheetOffset = gSheetTargetOffset;
}
