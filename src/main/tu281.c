#include "common.h"

/* One value of the scratchpad block at 0x70000000 (the effect work area). */
#define SEF_SCRATCHPAD(type, offset) (*(type *) (0x70000000 + (offset)))

/* Height of one text line in pixels; the text step index counts lines. */
#define TEXT_LINE_HEIGHT 27
/* Extra vertical offset of an interpolated step with extraOffsetEnabled set. */
#define TEXT_EXTRA_OFFSET 25.0f
/* Bit 0 of TextStepCursor.textFlags: the interpolated path. */
#define TEXT_STEP_FLAG_INTERPOLATED 1

typedef int s32;

typedef float f32;

typedef signed char s8;

typedef unsigned char u8;

typedef struct TextStepCursor {
    u8 unk_00[0x14];
    f32 scale;          /* +0x14: divisor that turns a position into a ratio */
    u8 unk_18[0x20 - 0x18];
    f32 rectLeft;        /* +0x20 */
    f32 rectTop;        /* +0x24 */
    f32 rectRight;       /* +0x28 */
    f32 rectBottom;       /* +0x2C */
    u8 unk_30[0x44 - 0x30];
    s32 textFlags;     /* +0x44: bit 0 selects the interpolated path */
    s32 extraOffsetEnabled;     /* +0x48: adds 25.0 to the position when set */
    u8 unk_4C[0xA4 - 0x4C];
    u8 activeStepIndex;           /* +0xA4: current step index */
    u8 unk_A5[0xA7 - 0xA5];
    s8 stepDelta;               /* +0xA7: position minus the previous position, written on each step */
    u8 unk_A8;
    s8 positionBias;            /* +0xA9: adds twice its value to the position */
} TextStepCursor;

s32 textIsNewlineEscape(s8 *text);
s32 packetSlotAfterHeader(s32 packetHeaderSlot);
void textDrawPacket(s32, s8 *, s8 *, u8 *);
int xglFontGetStringWidth(s8 *text);

/* Measures the last line of the text into rectOut: rectOut[0] is its width up to textEnd, rectOut[2] the
   width up to extraTextEnd (when set), rectOut[1] and rectOut[3] the top and bottom of the line.
   Returns 0 when the scan meets a NUL byte first. */
s32 textStepMeasureLine(f32 *rectOut, s8 *textStart, s8 *textEnd, s8 *extraTextEnd, TextStepCursor *cursor) {
    s32 lineCount;
    s8 *lastLineStart;
    s8 *scanPos;
    s32 width;
    f32 top;

    scanPos = textStart;
    lineCount = 0;
    lastLineStart = scanPos;
    if (scanPos < textEnd) {
        do {
            if (*scanPos == 0) {
                return 0;
            }
            if (textIsNewlineEscape(scanPos) != 0) {
                lastLineStart = scanPos;
                lineCount++;
                scanPos = (s8 *) packetSlotAfterHeader((s32) scanPos);
            } else {
                scanPos++;
            }
        } while (scanPos < textEnd);
    }
    textDrawPacket(0x70000000, lastLineStart, textEnd, 0);
    width = xglFontGetStringWidth(&SEF_SCRATCHPAD(s8, 0x0));
    rectOut[0] = width;
    if (extraTextEnd != 0) {
        textDrawPacket(0x70000000, lastLineStart, extraTextEnd, 0);
        width = xglFontGetStringWidth(&SEF_SCRATCHPAD(s8, 0x0));
        rectOut[2] = width;
    }
    top = lineCount * TEXT_LINE_HEIGHT;
    rectOut[1] = top;
    rectOut[3] = top + TEXT_LINE_HEIGHT;
    if (cursor->textFlags & TEXT_STEP_FLAG_INTERPOLATED) {
        if (cursor->extraOffsetEnabled != 0) {
            rectOut[1] = top + TEXT_EXTRA_OFFSET;
            rectOut[3] = top + TEXT_LINE_HEIGHT + TEXT_EXTRA_OFFSET;
        }
    }
    return 1;
}

/* rect holds x, y, z, w floats: the midpoint of the (x, y) and (z, w) corners. */
void rectCenter(f32 *center, const f32 *rect) {
    center[0] = (rect[0] + rect[2]) * 0.5f;
    center[1] = (rect[1] + rect[3]) * 0.5f;
}

s32 stepStateSetOrigin(void *, f32, f32);
s32 stepStateSetRectFixed(void *, f32, f32, f32, f32);

void textStepSetIndex(TextStepCursor *cursor, s32 newTextStepIndex) {
    f32 scale;
    f32 rectEndY;
    f32 position;
    s32 interpolated;

    if (newTextStepIndex == cursor->activeStepIndex) {
        cursor->stepDelta = 0;
        cursor->activeStepIndex = newTextStepIndex;
        return;
    }
    interpolated = cursor->textFlags & TEXT_STEP_FLAG_INTERPOLATED;
    position = (newTextStepIndex * TEXT_LINE_HEIGHT) + (cursor->positionBias * 2);
    if (interpolated != 0) {
        if (cursor->extraOffsetEnabled != 0) {
            position += TEXT_EXTRA_OFFSET;
        }
        scale = cursor->scale;
        rectEndY = cursor->rectBottom;
        cursor->stepDelta = position - scale;
        stepStateSetRectFixed(cursor, cursor->rectLeft, rectEndY - ((rectEndY - cursor->rectTop) * (position / scale)), cursor->rectRight, rectEndY);
    } else {
        stepStateSetOrigin(cursor, cursor->rectLeft, cursor->rectTop);
    }
    cursor->scale = position;
    cursor->activeStepIndex = newTextStepIndex;
}
