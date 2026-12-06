#include "common.h"
#include "main/tu156.h"
#include "main/tu175.h"
#include "main/tu158.h"
#include "main/tu161.h"
#include "main/tu162.h"
#include "main/tu188.h"

/* One button-guide entry: the button glyph mask and the text drawn beside it. */
typedef struct KeyGuideEntry {
    /* +0x00 */ s32 buttonMask;
    /* +0x04 */ const char *text;
} KeyGuideEntry;

/* Button masks whose glyph takes 0x11 pixels in the guide; the other buttons take 0x16. */
#define KEY_GUIDE_NARROW_GLYPH_BUTTONS 0xF0

extern KeyGuideEntry gKeyGuidePrevEntries[KEY_GUIDE_MAX_ENTRIES];
extern KeyGuideEntry gKeyGuideEntries[KEY_GUIDE_MAX_ENTRIES];
extern s8 gVsyncsPerFrame;
extern s16 gKeyGuidePrevCount;
extern s16 gKeyGuideEntryCount;
extern s16 gKeyGuideFade;
extern s32 gKeyGuideScrollPos;
extern s32 gKeyGuideTotalWidth;
extern s32 gKeyGuideScrolls;

void mcModuleReset(void) {
    gKeyGuidePrevCount = 0;
    gKeyGuideEntryCount = 0;
    gKeyGuideFade = 0;
    gKeyGuideScrollPos = 0;
    gKeyGuideTotalWidth = 0;
    gKeyGuideScrolls = 0;
}

/* Sets the text of the entry with this button mask, or appends a new entry while fewer than KEY_GUIDE_MAX_ENTRIES
   exist. */
void keyGuideAddEntry(s32 buttonMask, const char *text) {
    s32 i;

    if (gKeyGuideEntryCount < KEY_GUIDE_MAX_ENTRIES) {
        for (i = 0; i < gKeyGuideEntryCount; i++) {
            if (gKeyGuideEntries[i].buttonMask == buttonMask) {
                gKeyGuideEntries[i].text = text;
                return;
            }
        }
        gKeyGuideEntries[gKeyGuideEntryCount].buttonMask = buttonMask;
        gKeyGuideEntries[gKeyGuideEntryCount].text = text;
        gKeyGuideEntryCount++;
    }
}

/* Removes the entry with this button mask and text and moves the later entries down. */
void keyGuideRemoveEntry(s32 buttonMask, const char *text) {
    s32 found;
    s32 i;

    found = -1;
    for (i = 0; i < gKeyGuideEntryCount; i++) {
        if (gKeyGuideEntries[i].buttonMask == buttonMask && gKeyGuideEntries[i].text == text) {
            found = i;
            break;
        }
    }
    if (found != -1) {
        for (i = found + 1; i < gKeyGuideEntryCount; i++) {
            gKeyGuideEntries[i - 1] = gKeyGuideEntries[i];
        }
        gKeyGuideEntryCount--;
    }
}

void mcClearSetupStatus(void) {
    gKeyGuideEntryCount = 0;
}

/* Restarts the fade and sums the width of every entry; the guide scrolls when it is 0x1ED or wider. */
void keyGuideCommit(void) {
    KeyGuideEntry *entry;
    s32 i;

    gKeyGuideFade = 0x80;
    gKeyGuideTotalWidth = 0;
    for (i = 0; i < gKeyGuideEntryCount; i++) {
        entry = &gKeyGuideEntries[i];
        /* Always true for an array element; without the test the compiler keeps gKeyGuideTotalWidth in a register
           past the loop instead of reloading it as the original does, and the function misses. */
        if (entry) {
            if (entry->text) {
                gKeyGuideTotalWidth += ((xglFontGetFormattedWidth(entry->text) * 12) >> 4) + 8;
            }
            if (entry->buttonMask & KEY_GUIDE_NARROW_GLYPH_BUTTONS) {
                gKeyGuideTotalWidth += 0x11;
            } else {
                gKeyGuideTotalWidth += 0x16;
            }
        }
    }
    if (gKeyGuideTotalWidth >= 0x1ED) {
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
            for (i = 0; i < gKeyGuideEntryCount; i++) {
                gKeyGuidePrevEntries[i] = gKeyGuideEntries[i];
            }
            gKeyGuidePrevCount = gKeyGuideEntryCount;
        }
    }
    if (gKeyGuideScrolls) {
        gKeyGuideScrollPos += gVsyncsPerFrame;
        if (gKeyGuideScrollPos > gKeyGuideTotalWidth) {
            gKeyGuideScrollPos -= gKeyGuideTotalWidth;
        }
    } else if (gKeyGuideScrollPos > 0) {
        gKeyGuideScrollPos >>= gVsyncsPerFrame;
    }
}

/* One key-guide entry, right-aligned at rightX: the text (if any), then the button glyph. Returns the
   total width used so the caller can keep subtracting it from rightX. */
s32 keyGuideEntryDraw(s32 rightX, s32 y, KeyGuideEntry *entry, s32 alpha) {
    s32 width;
    s32 x;

    fontQueueColorState(((long long) alpha << 24) | 0x00808080);
    width = 0;
    if (entry->text != 0) {
        width = ((xglFontGetFormattedWidth(entry->text) * 12) >> 4) + 8;
        xglFontPrintIndexed(rightX - width, y, entry->text);
    }
    if (entry->buttonMask & KEY_GUIDE_NARROW_GLYPH_BUTTONS) {
        width += 0x11;
    } else {
        width += 0x16;
    }
    x = rightX - width;
    xglFontQueueFlaggedRow(CELL_GS_X_SNAPPED(x), CELL_GS_Y_SNAPPED(y), entry->buttonMask);
    return width;
}

/* The key guide at scrollX: while the fade runs the entries both lists share are drawn once, the rest of the new
   list fades in over the rest of the previous one; afterwards only the previous list is drawn. */
void keyGuideDraw(s32 scrollX, s32 y) {
    s32 sharedRightX;
    s32 rightX;
    s32 sharedCount;
    s32 i;

    xglFontFreeBuffer();
    xglFontPrintTitle();
    xglFontPrintEscapeByte(0xC);
    xglFontPrintExtendedColorByte(0, 0, 0, 2);
    xglFontSetColor(0x5A, 0x5C, 0x78);
    if (gKeyGuideFade > 0) {
        sharedRightX = scrollX + 0x1F6;
        sharedCount = 0;
        /* do-while: for (i = 0; i < KEY_GUIDE_MAX_ENTRIES; i++) copies the count tests ahead of the loop. */
        i = 0;
        do {
            if (i >= gKeyGuideEntryCount || i >= gKeyGuidePrevCount) {
                break;
            }
            if (gKeyGuidePrevEntries[i].buttonMask != gKeyGuideEntries[i].buttonMask
                || gKeyGuidePrevEntries[i].text != gKeyGuideEntries[i].text) {
                break;
            }
            sharedCount++;
            sharedRightX -= keyGuideEntryDraw(sharedRightX, y, &gKeyGuidePrevEntries[i], 0x80);
            i++;
        } while (i < KEY_GUIDE_MAX_ENTRIES);
        /* The alpha is a byte: without the (u8) casts the original's andi and lbu of the fade go. */
        xglFontPrintAlphaCommand(0x44, 0, (u8) (0x80 - gKeyGuideFade));
        rightX = sharedRightX;
        for (i = sharedCount; i < gKeyGuideEntryCount; i++) {
            rightX -= keyGuideEntryDraw(rightX, y, &gKeyGuideEntries[i], 0x80 - gKeyGuideFade);
        }
        xglFontPrintAlphaCommand(0x44, 0, (u8) gKeyGuideFade);
        rightX = sharedRightX;
        for (i = sharedCount; i < gKeyGuidePrevCount; i++) {
            rightX -= keyGuideEntryDraw(rightX, y, &gKeyGuidePrevEntries[i], gKeyGuideFade);
        }
    } else {
        xglFontPrintAlphaCommand(0x44, 0, 0x80);
        rightX = scrollX + 0x1F6;
        for (i = 0; i < gKeyGuidePrevCount; i++) {
            rightX -= keyGuideEntryDraw(rightX, y, &gKeyGuidePrevEntries[i], 0x80);
        }
    }
}

void mcStateSeekEntry(s32 y) {
    keyGuideDraw(-gKeyGuideScrollPos, y);
    if (gKeyGuideScrollPos != 0) {
        keyGuideDraw(gKeyGuideTotalWidth - gKeyGuideScrollPos, y);
    }
}


void mcStateSetupRequest(s32 setupFlags, const char *buttonText) {
    const char *resolvedText;
    mcClearSetupStatus();
    if (setupFlags & 1) {
        resolvedText = messageTextGet(0x20);
        keyGuideAddEntry(0x10, resolvedText);
    }
    if (buttonText != 0) {
        keyGuideAddEntry(0x80, buttonText);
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
