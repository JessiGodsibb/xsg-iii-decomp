#include "common.h"

typedef unsigned char u8;

typedef signed char s8;

typedef int s32;

s32 textIsNewlineEscape(s8 *text);
s8 *packetSlotAfterHeader(s8 *packetHeaderSlot);
s32 fontMeasureString(void *text);

/* Measures a text split at newline escapes: *maxWidth gets the widest line, *height and the
 * return value the line count. */
s32 textMeasureLines(float *maxWidth, float *height, s8 *text) {
    float lineCount;
    float lineStep;
    s8 *cursor = text;
    s8 *lineStart = text;
    s8 savedChar;
    s8 *nextCursor;
    float lineWidth;

    *maxWidth = 0.0f;
    lineCount = 1.0f;
    lineStep = 1.0f;
    /* kept: the empty do/while(0) blocks below decide the emitted order */
    do {
        goto checkChar;
    } while (0);
    for (;;) {
        nextCursor = packetSlotAfterHeader(cursor);
        do {
        } while (0);
        lineCount += lineStep;
        do {
        } while (0);
        cursor = nextCursor;
        lineStart = cursor;
        goto checkChar;
    advance:
        cursor++;
    checkChar:
        if (*cursor != 0 && textIsNewlineEscape(cursor) == 0) {
            goto advance;
        }
        savedChar = *cursor;
        *cursor = 0;
        lineWidth = (float) fontMeasureString(lineStart);
        if (*maxWidth < lineWidth) {
            *maxWidth = lineWidth;
        }
        *cursor = savedChar;
        if (savedChar == 0) {
            break;
        }
    }
    *height = lineCount;
    return (s32) lineCount;
}

/* Font state: redrawFlags at +0x00, pendingCount at +0x38. */
typedef struct FontRecord {
    s32 redrawFlags;
    u8 unk_04[0x38 - 0x04];
    s32 pendingCount;
} FontRecord;

s32 textDrawPacket();
s32 textSkipNewlines();
s32 xglFontGetStringWidth();

s32 fontMeasureString(void *text) {
    s32 textEnd;
    textEnd = textSkipNewlines(text, 1);
    textDrawPacket(0x70000000, text, textEnd, 0);
    return xglFontGetStringWidth(0x70000000);
}

void fontStateMarkDirty(FontRecord *font) {
    font->pendingCount = 0;
    font->redrawFlags |= 2;
}
