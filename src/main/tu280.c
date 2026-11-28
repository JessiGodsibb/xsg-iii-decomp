#include "common.h"

#include "main/tu278.h"
typedef int s32;

typedef struct TextPacketEntry {
    s8 packetKind;
    s8 tagKind;
    u8 unk_02[2];
    s32 textCursor;
} TextPacketEntry;

typedef struct {
    unsigned char bytes[8];
} Doubleword;

typedef float f32;

s32 vec4DivideByScale(f32 *position, s8 *windowStart, s32 textCursor, TextStep *textStep);
s32 textTagPositionGet(f32 *position, s8 *windowStart, s32 textCursor, s8 tagKind, TextStep *textStep);
void rectCenter(f32 *center, const f32 *rect);
void slotActivate(s32 key, Doubleword *anchorOffset, Doubleword *source);
void textTagAdd(s32 frames, s32 tagKind, s32 key, Doubleword *placementOffset);

/* Walks the text packet list in scratchpad until kind 0. Kind 1 entries centre the
   window rect and activate the slot; the other kinds add a text tag at the tag rect.
   stepStateAdvanceText (tu278) passes the list at scratchpad 0x70003000. */
void textPacketListProcess(TextPacketEntry *packetEntry, TextStep *textStep) {
    f32 textRect[4];
    f32 textRectCenter[4];

    while (packetEntry->packetKind != 0) {
        if (packetEntry->packetKind == 1) {
            vec4DivideByScale(textRect, textStep->windowStart, packetEntry->textCursor, textStep);
            rectCenter(textRectCenter, textRect);
            slotActivate(packetEntry->textCursor, (Doubleword *) textRectCenter, (Doubleword *) textRect);
        } else {
            textTagPositionGet(textRect, textStep->windowStart, packetEntry->textCursor, packetEntry->tagKind, textStep);
            textTagAdd(packetEntry->textCursor, packetEntry->tagKind, (s32) textStep, (Doubleword *) textRect);
        }
        packetEntry++;
    }
}

s32 textStepMeasureRect(void *, s8 *, s32, s32, void *);
s32 textFindCloseAngle(s32);

/* Divides the window rect by the step scale (offsetX, offsetY) when the text rect is found.
   Returns 1 when it was found. */
s32 vec4DivideByScale(f32 *position, s8 *windowStart, s32 textCursor, TextStep *textStep) {
    s32 hasTextRect;
    s32 tagEnd;

    tagEnd = textFindCloseAngle(textCursor);
    hasTextRect = textStepMeasureRect(position, windowStart, textCursor, tagEnd, textStep);
    if (hasTextRect != 0) {
        hasTextRect = 1;
        position[0] = position[0] / textStep->offsetX;
        position[1] = position[1] / textStep->offsetY;
        position[2] = position[2] / textStep->offsetX;
        position[3] = position[3] / textStep->offsetY;
    }
    return hasTextRect;
}

/* Text tag position: the text rect found at the close angle, offset by the step offsets
   (the movie path when textFlags bit 0 is set), divided by the step offset. Returns 1 when
   the rect was found. */
s32 textTagPositionGet(f32 *position, s8 *windowStart, s32 textCursor, s8 tagKind, TextStep *textStep) {
    f32 textRect[4];
    s32 hasTextRect;
    s32 tagEnd;

    tagEnd = textFindCloseAngle(textCursor);
    hasTextRect = textStepMeasureRect(textRect, windowStart, textCursor, tagEnd, textStep);
    if (hasTextRect != 0) {
        if (textStep->textFlags & 1) {
            position[0] = textRect[0] + 1.0f;
            position[1] = textRect[1] + 5.0f;
        } else {
            position[0] = textRect[0] + 0.0f;
            position[1] = textRect[1] + 7.0f;
        }
        position[0] = position[0] / textStep->offsetX;
        position[1] = position[1] / textStep->offsetY;
        hasTextRect = 1;
    }
    return hasTextRect;
}
