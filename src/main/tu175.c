#include "common.h"
#include "main/tu156.h"
#include "main/tu175.h"

typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned long long u64;

/* One button-guide entry: the button glyph mask and the text drawn beside it. */
typedef struct KeyGuideEntry {
    /* +0x00 */ s32 buttonMask;
    /* +0x04 */ const char *text;
} KeyGuideEntry;

/* Button masks whose glyph takes 0x11 pixels in the guide; the other buttons take 0x16. */
#define KEY_GUIDE_NARROW_GLYPH_BUTTONS 0xF0

extern KeyGuideEntry gKeyGuidePrevEntries[8];
extern KeyGuideEntry gKeyGuideEntries[8];
extern s8 gVsyncsPerFrame;
extern s16 gKeyGuidePrevCount;
extern s16 gMcSetupStatus;
extern s16 gKeyGuideFade;
extern s32 gMcSeekCurrentPos;
extern s32 gMcSeekTargetPos;
extern s32 gKeyGuideScrolls;

void mcModuleReset(void) {
    gKeyGuidePrevCount = 0;
    gMcSetupStatus = 0;
    gKeyGuideFade = 0;
    gMcSeekCurrentPos = 0;
    gMcSeekTargetPos = 0;
    gKeyGuideScrolls = 0;
}

/* Sets the text of the entry with this button mask, or appends a new entry while fewer than 8 exist. */
void keyGuideAddEntry(s32 buttonMask, const char *text) {
    s32 i;

    if (gMcSetupStatus < 8) {
        for (i = 0; i < gMcSetupStatus; i++) {
            if (gKeyGuideEntries[i].buttonMask == buttonMask) {
                gKeyGuideEntries[i].text = text;
                return;
            }
        }
        gKeyGuideEntries[gMcSetupStatus].buttonMask = buttonMask;
        gKeyGuideEntries[gMcSetupStatus].text = text;
        gMcSetupStatus++;
    }
}

/* Removes the entry with this button mask and text and moves the later entries down. */
void keyGuideRemoveEntry(s32 buttonMask, const char *text) {
    s32 found;
    s32 i;

    found = -1;
    for (i = 0; i < gMcSetupStatus; i++) {
        if (gKeyGuideEntries[i].buttonMask == buttonMask && gKeyGuideEntries[i].text == text) {
            found = i;
            break;
        }
    }
    if (found != -1) {
        for (i = found + 1; i < gMcSetupStatus; i++) {
            gKeyGuideEntries[i - 1] = gKeyGuideEntries[i];
        }
        gMcSetupStatus--;
    }
}

void mcClearSetupStatus(void) {
    gMcSetupStatus = 0;
}

/* Restarts the fade and sums the width of every entry; the guide scrolls when it is 0x1ED or wider. */
void keyGuideCommit(void) {
    KeyGuideEntry *entry;
    s32 i;

    gKeyGuideFade = 0x80;
    gMcSeekTargetPos = 0;
    for (i = 0; i < gMcSetupStatus; i++) {
        entry = &gKeyGuideEntries[i];
        /* Always true for an array element; without the test the compiler keeps gMcSeekTargetPos in a register
           past the loop instead of reloading it as the original does, and the function misses. */
        if (entry) {
            if (entry->text) {
                gMcSeekTargetPos += ((xglFontGetFormattedWidth(entry->text) * 12) >> 4) + 8;
            }
            if (entry->buttonMask & KEY_GUIDE_NARROW_GLYPH_BUTTONS) {
                gMcSeekTargetPos += 0x11;
            } else {
                gMcSeekTargetPos += 0x16;
            }
        }
    }
    if (gMcSeekTargetPos >= 0x1ED) {
        gKeyGuideScrolls = 1;
    } else {
        gKeyGuideScrolls = 0;
    }
}

/*
 * Per-frame tick. When the fade runs out the current entries become the previous list. The scroll
 * position advances and wraps at the total width while the guide scrolls, else it decays to 0.
 */
void keyGuideUpdate(void) {
    s32 i;

    if (gKeyGuideFade > 0) {
        gKeyGuideFade -= gVsyncsPerFrame << 4;
        if (gKeyGuideFade <= 0) {
            gKeyGuideFade = 0;
            for (i = 0; i < gMcSetupStatus; i++) {
                gKeyGuidePrevEntries[i] = gKeyGuideEntries[i];
            }
            gKeyGuidePrevCount = gMcSetupStatus;
        }
    }
    if (gKeyGuideScrolls) {
        gMcSeekCurrentPos += gVsyncsPerFrame;
        if (gMcSeekCurrentPos > gMcSeekTargetPos) {
            gMcSeekCurrentPos -= gMcSeekTargetPos;
        }
    } else if (gMcSeekCurrentPos > 0) {
        gMcSeekCurrentPos >>= gVsyncsPerFrame;
    }
}

INCLUDE_ASM("asm/main/nonmatchings/tu175", func_00220ED8);

INCLUDE_ASM("asm/main/nonmatchings/tu175", func_00220FB0);

s32 func_00220FB0(s32 offset, s32 seekMode);

void mcStateSeekEntry(s32 seekMode) {
    func_00220FB0(-gMcSeekCurrentPos, seekMode);
    if (gMcSeekCurrentPos != 0) {
        func_00220FB0(gMcSeekTargetPos - gMcSeekCurrentPos, seekMode);
    }
}

char *messageTextGet(s32 textId);

void mcStateSetupRequest(s32 setupFlags, const char *id) {
    char *resolvedText;
    mcClearSetupStatus();
    if (setupFlags & 1) {
        resolvedText = messageTextGet(0x20);
        keyGuideAddEntry(0x10, resolvedText);
    }
    if (id != 0) {
        keyGuideAddEntry(0x80, id);
    }
    if (setupFlags & 2) {
        resolvedText = messageTextGet(0x1F);
        keyGuideAddEntry(0x40, resolvedText);
    }
    if (setupFlags & 4) {
        resolvedText = messageTextGet(0x1E);
        keyGuideAddEntry(0x20, resolvedText);
    }
    if (setupFlags & 8) {
        resolvedText = messageTextGet(0x22);
        keyGuideAddEntry(8, resolvedText);
        keyGuideAddEntry(4, 0);
    }
    if (setupFlags & 0x10) {
        resolvedText = messageTextGet(0x23);
        keyGuideAddEntry(2, resolvedText);
        keyGuideAddEntry(1, 0);
    }
    if (setupFlags & 0x20) {
        resolvedText = messageTextGet(0x2C);
        keyGuideAddEntry(2, resolvedText);
        keyGuideAddEntry(1, 0);
    }
    keyGuideCommit();
}
