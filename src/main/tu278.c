#include "common.h"
#include "shared.h"
#include "main/tu118.h"
#include "main/tu279.h"
#include "gs.h"

/* One value of the scratchpad block at 0x70000000 (the effect work area). */
#define SEF_SCRATCHPAD(type, offset) (*(type *) (0x70000000 + (offset)))
/* One value of the scratchpad block at 0x70000000 (the effect work area). */
#define SEF_SCRATCHPAD(type, offset) (*(type *) (0x70000000 + (offset)))

typedef unsigned char u8;

typedef signed char s8;

typedef int s32;

typedef float f32;

typedef unsigned int u32;

extern u8 gTextStepCounter;
extern f32 gMovieParams[];
extern s32 gTextLabelBox[8];
extern u8 gTextLineBuffer[16];

/* Text step object. textStepSetIndex (tu281) takes the same object. Offsets are the engine's. */
typedef struct TextStep {
    s32 statusBits;          /* +0x00: status bits (0x8 dirty, 0x10 started, 0x80 hold, 0x800 text pending) */
    s32 unk_04;         /* +0x04: cleared by stepStateResetToPending */
    u8 unk_08[0x10 - 0x08];
    f32 offsetX;        /* +0x10: added to rectX0 for rectX1 */
    f32 offsetY;        /* +0x14: added to rectY0 for rectY1 */
    u8 unk_18[0x20 - 0x18];
    f32 rectLeft;         /* +0x20 */
    f32 rectTop;         /* +0x24 */
    f32 rectRight;         /* +0x28 */
    f32 rectBottom;         /* +0x2C */
    f32 baseScale;         /* +0x30 */
    f32 secondaryScale;         /* +0x34 */
    f32 tertiaryScale;  /* +0x38: multiplies secondaryScale in textStepDrawPath */
    s32 tagA;           /* +0x3C */
    s32 tagB;           /* +0x40 */
    s32 textFlags;          /* +0x44: bit 0 selects the movie path */
    s32 labelLength;    /* +0x48 */
    s8 *textStart;     /* +0x4C: text start pointer */
    s8 *windowStart;    /* +0x50 */
    s8 *cursor;         /* +0x54 */
    s8 *windowEnd;      /* +0x58 */
    s32 auxValue;         /* +0x5C */
    u8 packetBuffer[3];       /* +0x60: buffer passed to packetSpanUpdate */
    u8 dirty;           /* +0x63 */
    u8 requestedIndex;  /* +0x64 */
    u8 text[0x3B];      /* +0x65 */
    s32 unk_A0;         /* +0xA0 */
    u8 activeStepIndex;           /* +0xA4: current step index */
    u8 unk_A5;
    u8 hold;            /* +0xA6 */
    u8 unk_A7;
    s8 printOffsetX;    /* +0xA8 */
    s8 printOffsetY;    /* +0xA9 */
} TextStep;

void textTagAppendGifPackets(union GifRecord *gifPackets, s32 *gifPacketCount, struct TextTagOwner *owner);
void fontStateMarkDirty();
void slotReleaseOwner();
void textStepUpdateActiveRow(TextStep *textStep);
void rgSingletonIDBoxPacket();
void textDrawModeSet(s32 mode);
void textDrawFlagSet();
void rgSingletonIDEnable();
void rgSingletonIDDisable();
void scratchBatchRunCallbacks();
void scratchBatchAppendHeader();
void textGsQueueTexReset();
struct TextPacketEntry;
void textPacketListProcess(struct TextPacketEntry *packetEntry, TextStep *textStep);
void packetBufferSetCurrent(s32 key);
s8 *packetSpanUpdate(s8 *cursor, s8 *windowEnd, void *buffer, s32 advance);
s32 scratchBatchQueueCallback();
s32 xglFontGetStringWidth();
s32 xglFontPrint();
void textTagClearKey(void *key);
void blendStateInit(TextStep *textStep);
void textStepSetIndex(TextStep *textStep, s32 index);
void setMovieParams(s32 mode, f32 x, f32 y);

void textStepCounterAdvance(void) {
    gTextStepCounter += 1;
}

extern const u8 gMovieFlagBlock;

typedef struct ByteCell {
    u8 value;
} ByteCell;

/* Resets a text step to its defaults: flags, rect, scales and print offsets, then sets the active row. */
void textStepInitDefaults(TextStep *textStep) {
    memset(textStep, 0, 176);
    textStep->unk_04 = 1;
    textStep->statusBits |= 1;
    textStep->offsetX = 488.0f;
    textStep->offsetY = 93.0f;
    textStep->rectLeft = 11.0f;
    textStep->rectTop = 340.0f;
    textStep->rectRight = 499.0f;
    textStep->rectBottom = 433.0f;
    textStep->tagA = 0x6e2f2f2f;
    textStep->tagB = 0x786c6448;
    textStep->secondaryScale = 1.0f;
    textStep->baseScale = 0.0f;
    /* kept: a plain read of gMovieFlagBlock does not match the byte view */
    textStep->packetBuffer[2] = ((const ByteCell *) &gMovieFlagBlock)->value;
    textStep->tertiaryScale = 1.0f;
    textStep->printOffsetX = 16;
    textStep->printOffsetY = 6;
    textStepUpdateActiveRow(textStep);
}

extern f32 gTextRowScale;

/* Sets activeStepIndex from the vertical position: (offsetY - 2 * printOffsetY + 0.1) / 27; the movie path with a label subtracts 25 first. */
void textStepUpdateActiveRow(TextStep *textStep) {
    f32 stepRow;

    if (textStep->textFlags & 1) {
        if (textStep->labelLength != 0) {
            stepRow = ((textStep->offsetY - (textStep->printOffsetY * 2)) - 25.0f + 0.1f) *
                    gTextRowScale;
            textStep->activeStepIndex = stepRow;
            return;
        }
    }
    stepRow = ((textStep->offsetY - (textStep->printOffsetY * 2)) + 0.1f) * gTextRowScale;
    textStep->activeStepIndex = stepRow;
}

void stepStateResetToPending(TextStep *textStep) {
    slotReleaseOwner();
    textTagClearKey(textStep);
    textStep->unk_04 = 0;
    textStep->statusBits = (textStep->statusBits & ~1) | 0x800;
}

s8 *textSkipBracketGroup();
s32 textSkipOpenBracket();
void stepStateResetWindow(TextStep *textStep);
void stepStateSetFirstTag(TextStep *textStep, s32 firstTag);
void stepStateSetSecondTag(TextStep *textStep, s32 secondTag);
void textStepBindTags();
void textStepLayout(TextStep *textStep, s32 mode);
void textStepPeekMode();
void textDrawModeSet();
s8 *textSkipNewlines(s8 *windowStart, s8 index);

void stepStateSetup(TextStep *textStep, s32 textSource, s32 requestedMode) {
    u8 resolvedMode;
    s8 *textStart;
    s32 labelLength;

    resolvedMode = requestedMode;
    if (textStep->textFlags & 1) {
        textDrawModeSet(1);
        stepStateSetFirstTag(textStep, 0x6E3E3030);
        stepStateSetSecondTag(textStep, 0x6E3E3030);
    } else {
        textDrawModeSet(0);
        stepStateSetFirstTag(textStep, 0x6E2F2F2F);
        stepStateSetSecondTag(textStep, 0x786C6448);
    }
    textStart = textSkipBracketGroup(textSource);
    textStep->textStart = textStart;
    labelLength = textSkipOpenBracket(textSource);
    textStep->labelLength = labelLength;
    if (resolvedMode == 0) {
        textStepPeekMode(&resolvedMode, textStep, textStep->textStart);
    }
    textStepLayout(textStep, resolvedMode);
    textStepBindTags(textStep, textStep->textStart);
    textStepUpdateActiveRow(textStep);
    stepStateResetWindow(textStep);
}

void stepStateUpdateWindowEnd(TextStep *textStep);

void stepStateUpdateWindowEnd(TextStep *textStep) {
    s8 *windowStart;

    windowStart = textStep->windowStart;
    if (windowStart != 0) {
        textStep->windowEnd = textSkipNewlines(windowStart, textStep->activeStepIndex);
    }
}

void stepStateSetOrigin(TextStep *textStep, f32 x, f32 y) {
    textStep->rectLeft = x;
    textStep->rectTop = y;
    textStep->rectRight = x + textStep->offsetX;
    textStep->rectBottom = y + textStep->offsetY;
}

void stepStateSetRectFixed(TextStep *textStep, f32 left, f32 top, f32 right, f32 bottom) {
    textStep->rectLeft = ((s32) left * 0x10) + 0x7000;
    textStep->rectTop = ((s32) top * 0x10) + 0x7200;
    textStep->rectRight = ((s32) right * 0x10) + 0x7000;
    textStep->rectBottom = ((s32) bottom * 0x10) + 0x7200;
}

typedef struct PairSnapshot {
    u8 bytes[8];
} PairSnapshot;

typedef struct VectorSnapshot {
    u8 bytes[16];
} VectorSnapshot;

typedef struct Vec2f {
    f32 x;
    f32 y;
} Vec2f;

typedef struct MovieSlotView {
    u8 unk_00[0x20];
    f32 rectLeft;
    f32 rectTop;
    f32 rectRight;
    f32 rectBottom;
    u8 unk_30[0x70 - 0x30];
    VectorSnapshot vectorSnapshot;
    PairSnapshot pairSnapshot;
} MovieSlotView;

void xglStudioCameraPlaneOffset(void *out, f32 x, f32 y);
void xglStudioSetActiveCameraMatrices(void);
s32 xglProjectPointToGsScreen(f32 *x, f32 *y, void *v);

/* Copies the vector and the pair into the movie slot, then fills its two screen rects. */
void movieSlotSetRectFromVector(MovieSlotView *movieSlot, VectorSnapshot *vectorSource, Vec2f *planePosition) {
    VectorSnapshot planeOffset;
    VectorSnapshot summedVector;
    VectorSnapshot *summedOut;
    union {
        Vec2f v;
    } *planePositionView;

    /* kept: 8-byte struct copy of the pair */
    movieSlot->pairSnapshot = *(PairSnapshot *) planePosition;
    movieSlot->vectorSnapshot = *vectorSource;
    /* kept: the union view with the void cast; a plain Vec2f field read does not match */
    planePositionView = (void *) planePosition;
    xglStudioCameraPlaneOffset(&planeOffset, planePositionView->v.x, -planePositionView->v.y);
    summedOut = &summedVector;
    __asm__ __volatile__(
        "lqc2 $vf20, 0(%2)\n\tlqc2 $vf21, 0(%3)\n\tvadd.xyzw $vf20, $vf20, $vf21\n\tsqc2 $vf20, 0(%1)"
        : "=m"(*summedOut)
        : "r"(summedOut), "r"(vectorSource), "r"(&planeOffset)
        : "memory");
    xglStudioSetActiveCameraMatrices();
    xglProjectPointToGsScreen(&movieSlot->rectLeft, &movieSlot->rectTop, vectorSource);
    xglProjectPointToGsScreen(&movieSlot->rectRight, &movieSlot->rectBottom, &summedVector);
}

/* Returns the step offsets, scaled by 0.8888 on the movie path (textFlags bit 0). */
void textStepGetScaledOffset(f32 *offsetX, f32 *offsetY, TextStep *textStep) {
    if (!(textStep->textFlags & 1)) {
        *offsetX = textStep->offsetX;
        *offsetY = textStep->offsetY;
    } else {
        *offsetX = textStep->offsetX * 0.8888f;
        *offsetY = textStep->offsetY * 0.8888f;
    }
}

void stepStateSetOffsetIfNonZero(TextStep *textStep, f32 x, f32 y) {
    if (x != 0.0f) {
        textStep->offsetX = x;
    }
    if (y != 0.0f) {
        textStep->offsetY = y;
    }
}

void stepStateResetWindow(TextStep *textStep) {
    s8 *textStart;

    textStart = textStep->textStart;
    textStep->windowStart = textStart;
    textStep->cursor = textStart;
    stepStateUpdateWindowEnd(textStep);
}

void blendStateSetModeFlag(s32 *statusBits, s32 blendMode) {
    fontStateMarkDirty();
    if (blendMode == 1) {
        *statusBits = *statusBits | 0x20;
    } else if (blendMode == 2) {
        *statusBits = *statusBits | 0x40;
    }
}

void blendStateResetMode(TextStep *textStep, s32 blendMode) {
    slotReleaseOwner();
    textTagClearKey(textStep);
    blendStateInit(textStep);
    if (blendMode == 1) {
        textStep->statusBits = textStep->statusBits | 0x20;
    } else if (blendMode == 2) {
        textStep->statusBits = textStep->statusBits | 0x40;
    }
}

void stepStateMarkStarted(TextStep *textStep, s32 requestedStepIndex) {
    s32 nextStatusBits;

    nextStatusBits = textStep->statusBits | 0x10;
    textStep->unk_A0 = 0;
    textStep->statusBits = nextStatusBits;
    if (requestedStepIndex != 0) {
        textStepSetIndex(textStep, requestedStepIndex);
    }
}

void textTagUpdate(TextTag *tag);
void drawListInsert(s32 *drawObject);

/* Per-frame update of an active step: runs the draw mode and textTagUpdate unless game loop flag 0x4000 is set, then drawListInsert while the step stays active. */
void textStepUpdateFrame(TextStep *textStep) {
    if (textStep->statusBits & 1) {
        if (!(gGameLoopRuntimeStorage.flags & 0x4000)) {
            if (textStep->textFlags & 1) {
                textDrawModeSet(1);
            } else {
                textDrawModeSet(0);
            }
            /* the original call passes a TextStep; the definition is src/main/tu279.c:9 */
            textTagUpdate((TextTag *) textStep);
        }
        if (textStep->statusBits & 1) {
            drawListInsert((s32 *) textStep);
        }
    }
}

void stepStateDraw(TextStep *textStep);

/* Draws the step when its scales are positive and its rect lies on screen (movie or default bounds). */
void textStepDrawIfVisible(TextStep *textStep) {
    if (textStep->textFlags & 1) {
        textDrawModeSet(1);
    } else {
        textDrawModeSet(0);
    }
    if (textStep->secondaryScale <= 0.0f) {
        return;
    }
    if (textStep->rectRight <= textStep->rectLeft) {
        return;
    }
    if (textStep->rectBottom <= textStep->rectTop) {
        return;
    }
    if (textStep->textFlags & 1) {
        if (textStep->rectRight < 28672.0f) {
            return;
        }
        if (36864.0f <= textStep->rectLeft) {
            return;
        }
        if (textStep->rectBottom < 29184.0f) {
            return;
        }
        if (36352.0f <= textStep->rectTop) {
            return;
        }
    } else {
        if (textStep->rectRight < 0.0f) {
            return;
        }
        if (512.0f <= textStep->rectLeft) {
            return;
        }
        if (textStep->rectBottom < 0.0f) {
            return;
        }
        if (448.0f <= textStep->rectTop) {
            return;
        }
    }
    stepStateDraw(textStep);
}

typedef union GsQueueSlot {
    struct {
        u64 value;
        u64 reg;
    } regWrite;
    u64 words[2];
} GsQueueSlot;

void singletonIdQuadPacketWrite(GsQueueSlot *queue, s32 *count, void *a2, s32 flag);

/* Queues a GS TEX1_1 register write, then calls singletonIdQuadPacketWrite with the frame bit of gTextStepCounter. */
void textGsQueueTexReset(GsQueueSlot *gsQueue, s32 *queueCount, void *drawArg) {
    s32 frameBit;

    frameBit = gTextStepCounter & 8;
    gsQueue[*queueCount].words[1] = GS_TEX1_1;
    gsQueue[*queueCount].words[0] = 0;
    *queueCount += 1;
    singletonIdQuadPacketWrite(gsQueue, queueCount, drawArg, frameBit);
}

void textFlushCallback(void) {
    /* the original call passes no arguments; the definition is src/main/tu267.c:98 */
    ((void (*)(void)) textTagAppendGifPackets)();
}

/* Per-frame advance of a text step: 0.066 when statusBits 0x40 is set, 0.1 on the movie path or by default, 0.0166 when textFlags 0x40 is set. */
f32 textStepAdvanceRate(TextStep *textStep) {
    if (textStep->statusBits & 0x40) {
        return 0.066f;
    }
    if (textStep->textFlags & 1) {
        return 0.1f;
    }
    if (textStep->textFlags & 0x40) {
        return 0.0166f;
    }
    return 0.1f;
}

void stepStateSyncWindow(TextStep *textStep) {
    slotReleaseOwner();
    textTagClearKey(textStep);
    textStep->windowStart = textStep->windowEnd;
    stepStateUpdateWindowEnd(textStep);
}

void blendStateResetMode(TextStep *textStep, s32 blendMode);

void stepStateUpdateHold(TextStep *textStep) {
    if (textStep->hold == 0) {
        blendStateResetMode(textStep, 0);
    }
}

void stepStateAdvanceText(TextStep *textStep, s32 advance)
{
    packetBufferSetCurrent(0x70003000);
    textStep->cursor = packetSpanUpdate(textStep->cursor, textStep->windowEnd, textStep->packetBuffer, advance);
    packetBufferSetCurrent(0);
    if ((textStep->requestedIndex != 0) && (textStep->activeStepIndex != textStep->requestedIndex)) {
        stepStateMarkStarted(textStep, textStep->requestedIndex);
        textStepUpdateActiveRow(textStep);
        stepStateUpdateWindowEnd(textStep);
    }
    if (textStep->dirty != 0) {
        textStep->statusBits |= 8;
    }
    if (SEF_SCRATCHPAD(s8, 0x3000) != 0) {
        textPacketListProcess((struct TextPacketEntry *) 0x70003000, textStep);
    }
}

struct TextStepCursor;
s32 textStepMeasureLine(f32 *rectOut, s8 *textStart, s8 *textEnd, s8 *extraTextEnd, struct TextStepCursor *cursor);
s32 textStepMeasureRect(f32 *rectOut, s8 *windowStart, s8 *cursor, s32 extra, TextStep *textStep);

/* Measures the text rect with textStepMeasureLine and adds the print offsets to it. */
s32 textStepMeasureRect(f32 *rectOut, s8 *windowStart, s8 *cursor, s32 extraTextEnd, TextStep *textStep) {
    if (textStepMeasureLine(rectOut, windowStart, cursor, extraTextEnd, (struct TextStepCursor *) textStep)) {
        rectOut[0] = rectOut[0] + textStep->printOffsetX;
        rectOut[1] = rectOut[1] + textStep->printOffsetY;
        rectOut[2] = rectOut[2] + textStep->printOffsetX;
        rectOut[3] = rectOut[3] + textStep->printOffsetY;
        return 1;
    }
    return 0;
}

void stepStateFetchOffset(f32 *offsetX, f32 *offsetY, TextStep *textStep) {
    *offsetX = textStep->offsetX;
    *offsetY = textStep->offsetY;
}

void stepStateSetAuxValue(TextStep *textStep, s32 auxValue) {
    textStep->auxValue = auxValue;
}

void stepStateSetSecondaryScale(TextStep *textStep, f32 secondaryScale) {
    textStep->secondaryScale = secondaryScale;
}

void stepStateSetFirstTag(TextStep *textStep, s32 firstTag) {
    textStep->tagA = firstTag;
}

void stepStateSetSecondTag(TextStep *textStep, s32 secondTag) {
    textStep->tagB = secondTag;
}

void stepStateSetBaseScale(TextStep *textStep, f32 baseScale) {
    textStep->baseScale = baseScale;
}

typedef union VectorWords {
    Vector4 vector;
    s32 words[4];
} VectorWords;

/* Same object as TextStep, with a 16-byte position at 0x90 where TextStep has the text tail:
   kept apart: the position and the text tail overlap at 0x90. */
typedef struct TextStepWithPosition {
    s32 statusBits; /* +0x00: status bits (0x8 dirty, 0x10 started, 0x80 hold, 0x800 text pending) */
    s32 unk_04;     /* +0x04: cleared by stepStateResetToPending */
    u8 unk_08[0x10 - 0x08];
    f32 offsetX; /* +0x10: added to rectX0 for rectX1 */
    f32 offsetY; /* +0x14: added to rectY0 for rectY1 */
    u8 unk_18[0x20 - 0x18];
    f32 rectLeft;       /* +0x20 */
    f32 rectTop;        /* +0x24 */
    f32 rectRight;      /* +0x28 */
    f32 rectBottom;     /* +0x2C */
    f32 baseScale;      /* +0x30 */
    f32 secondaryScale; /* +0x34 */
    f32 tertiaryScale;
    s32 tagA;             /* +0x3C */
    s32 tagB;             /* +0x40 */
    s32 textFlags;        /* +0x44: bit 0 selects the movie path */
    s32 labelLength;      /* +0x48 */
    s8 *textStart;        /* +0x4C: text start pointer */
    s8 *windowStart;      /* +0x50 */
    s8 *cursor;           /* +0x54 */
    s8 *windowEnd;        /* +0x58 */
    s32 auxValue;         /* +0x5C */
    u8 packetBuffer[3];   /* +0x60: buffer passed to packetSpanUpdate */
    u8 dirty;             /* +0x63 */
    u8 requestedIndex;    /* +0x64 */
    u8 text[0x2B];        /* +0x65 */
    VectorWords position; /* +0x90 */
    s32 unk_A0;           /* +0xA0 */
    u8 activeStepIndex;   /* +0xA4: current step index */
    u8 unk_A5;
    u8 hold; /* +0xA6 */
    u8 unk_A7;
    s8 printOffsetX; /* +0xA8 */
    s8 printOffsetY; /* +0xA9 */
} TextStepWithPosition;

/* Stores the position in a TextStepWithPosition and sets textFlags bit 5. */
void textStepSetPosition(TextStepWithPosition *textStep, Vector4 *position) {
    textStep->position.vector = *position;
    textStep->textFlags |= 0x20;
}

void stepStateSetHold(TextStep *textStep, s8 hold) {
    textStep->hold = hold;
    textStep->statusBits |= 0x80;
}

extern char gTextMarkerChars[];
s8 *func_0030EF98(s8 *text, char *accept);
void slotBindOwner();

/* Binds every marker character of the text (the set in gTextMarkerChars) to the step through slotBindOwner. */
void textStepBindTags(TextStepWithPosition *textStep, s8 *text) {
    while (*text != 0) {
        text = func_0030EF98(text, gTextMarkerChars);
        if (text == 0) {
            break;
        }
        slotBindOwner(textStep, text);
        text++;
    }
}

/* The movie-active byte follows the byte read by textStepInitDefaults. */
typedef struct MovieFlagBlock {
    u8 first;
    u8 movieActive;
} MovieFlagBlock;

void textMeasureLines(f32 *offsetX, f32 *offsetY, s8 *textStart);
s32 fontMeasureString(void *text);
s32 func_0030E4FC(s32, s32);

/* Lays out one text step: its print offsets, the label width when the step has a label, and the rectangle.
 * explicitRow 0 keeps the row from the text flags; any other value is the row itself. */
/* Lays out one text step: its print offsets, the label width when the step has a label, and the rectangle.
 * explicitRow 0 keeps the row from the text flags; any other value is the row itself. */
void textStepLayout(TextStep *textStep, s32 explicitRow) {
    s8 *labelText;
    s32 closeBracket;
    s32 width;
    s32 flags;

    if (textStep->textFlags & 1) {
        textStep->printOffsetX = 16;
        textStep->printOffsetY = 8;
    } else {
        textStep->printOffsetX = 16;
        textStep->printOffsetY = 6;
    }
    textMeasureLines(&textStep->offsetX, &textStep->offsetY, textStep->textStart);
    if (textStep->textFlags & 1) {
        labelText = (s8 *) textStep->labelLength;
        if (labelText != 0) {
            closeBracket = func_0030E4FC((s32) labelText, ']');
            *(s8 *) closeBracket = 0;
            width = fontMeasureString((s8 *) textStep->labelLength);
            *(s8 *) closeBracket = ']';
            if (textStep->offsetX < (f32) width) {
                textStep->offsetX = (f32) width;
            }
        }
    }
    textStep->offsetX = textStep->offsetX + (f32) (textStep->printOffsetX * 2);
    flags = textStep->textFlags;
    if (explicitRow == 0) {
        if (flags & 1) {
            if (((MovieFlagBlock *) &gMovieFlagBlock)->movieActive == 0 && 2.0f < textStep->offsetY) {
                textStep->offsetY = 2.0f;
            }
        } else if ((flags & 0xc0) == 0) {
            textStep->offsetY = 3.0f;
        }
    } else {
        textStep->offsetY = (f32) explicitRow;
    }
    textStep->offsetY = textStep->offsetY * 27.0f + (f32) (textStep->printOffsetY * 2);
    if (flags & 0x100) {
        textStep->offsetX = textStep->offsetX + 11.0f;
    }
    if ((textStep->textFlags & 1) && textStep->labelLength != 0) {
        textStep->offsetY = textStep->offsetY + 25.0f;
    }
    if ((flags & 0xc1) == 0) {
        textStep->rectTop = 433.0f - textStep->offsetY;
    }
    textStep->rectRight = textStep->rectLeft + textStep->offsetX;
    textStep->rectBottom = textStep->rectTop + textStep->offsetY;
}

typedef struct PacketSpanBuffer {
    u8 unk00[2];
    u8 windowMode;
    u8 unk03;
    u8 unk04;
    u8 windowBytes[7];
} PacketSpanBuffer;

/* Scans the packet span of the text without keeping it: a requested index replaces the mode. */
void textStepPeekMode(u8 *resolvedMode, TextStepWithPosition *textStep, s8 *textStart) {
    PacketSpanBuffer savedSpan;
    PacketSpanBuffer *packetSpan;
    s8 *windowEnd;

    /* kept: explicit span view of the u8 packetBuffer field */
    packetSpan = (PacketSpanBuffer *) textStep->packetBuffer;
    windowEnd = func_0030E4FC(textStart, 0);
    savedSpan = *packetSpan;
    packetSpanUpdate(textStart, windowEnd, packetSpan, 0);
    if (textStep->requestedIndex != 0) {
        *resolvedMode = textStep->requestedIndex;
    }
    *packetSpan = savedSpan;
}

void stepStateSubmitMovie(TextStep *textStep);
s32 textFindLineBreak(TextStep *textStep);
void stepStateQueueFlush(TextStep *textStep);
void stepStateLayoutText(TextStep *textStep);
void stepStateDrawText(TextStep *textStep);
void textStepDrawPath(TextStepWithPosition *textStep);
void setMovieParams(s32, f32, f32);

void stepStateDraw(TextStep *textStep)
{
    s32 textFlags;

    textFlags = textStep->textFlags;
    if (textFlags & 1) {
        if (!(textFlags & 2)) {
            setMovieParams(0, 0.0f, 0.0f);
        } else {
            setMovieParams(1, 0.0f, 0.0f);
        }
        stepStateSubmitMovie(textStep);
    } else {
        setMovieParams(0, textStep->rectLeft, textStep->rectTop);
        textStepDrawPath(textStep);
    }
    if (textStep->textFlags & 1) {
        if (!(textStep->statusBits & 0x16)) {
            stepStateLayoutText(textStep);
            textFindLineBreak(textStep);
            stepStateQueueFlush(textStep);
        }
    } else if (!(textStep->statusBits & 6)) {
        stepStateDrawText(textStep);
        if (!(textStep->statusBits & 0x10)) {
            textFindLineBreak(textStep);
            stepStateQueueFlush(textStep);
        }
    }
    scratchBatchRunCallbacks();
}

static f32 D_005513C0;
void rgSingletonIDDrawBox();
void func_0026F160();
void func_0026F220();
void singletonFadePacketFromAmount();

/* Draws the step: the movie callback for textFlags 0x40, the 0x80 path (func_0026F160 / func_0026F220), or the default path. */
void textStepDrawPath(TextStepWithPosition *textStep) {
    s32 holdFlag;

    if (textStep->textFlags & 0x40) {
        D_005513C0 = textStep->tertiaryScale * textStep->secondaryScale;
        scratchBatchQueueCallback(singletonFadePacketFromAmount, &D_005513C0);
        return;
    }
    holdFlag = textStep->textFlags & 0x80;
    if (holdFlag != 0) {
        if (textStep->statusBits & 6) {
            func_0026F220(textStep, holdFlag);
            return;
        }
        func_0026F160(textStep, holdFlag);
        return;
    }
    rgSingletonIDDrawBox(textStep);
}

void stepStateSubmitMovie(TextStep *textStep) {
    scratchBatchQueueCallback(scratchBatchAppendHeader, textStep);
}

s32 textFindLineBreak(TextStep *textStep)
{
    s32 textFlags;
    s32 lineBreakResult;
    s32 lineBreakStatus;
    s8 *windowEnd;
    s8 *textStart;
    s8 *candidate;
    s8 *cursor;

    textFlags = textStep->textFlags;
    lineBreakStatus = textFlags & 0x100;
    if ((lineBreakStatus != 0) && ((cursor = textStep->cursor, windowEnd = textStep->windowEnd, lineBreakStatus = cursor < windowEnd, lineBreakStatus == 0)))
    {
        if ((textFlags & 0x200) || ((lineBreakStatus = textStep->statusBits & 0x108, lineBreakStatus != 0)))
        {
            textStart = textStep->textStart;
            candidate = cursor - 2;
            if (((candidate >= textStart) && (candidate[0] == '\\')) && (cursor[-1] == 'n'))
            {
                for (;;)
                {
                    cursor = candidate;
                    candidate = cursor - 2;
                    if (candidate[0] == '\\')
                    {
                        if (cursor[-1] == 'n')
                        {
                            continue;
                        }
                    }
                    break;
                }

            }
            textStepMeasureRect(gTextLineBuffer, textStep->windowStart, cursor, 0, textStep);
            lineBreakResult = scratchBatchQueueCallback(textGsQueueTexReset, gTextLineBuffer);
            lineBreakStatus = lineBreakResult;
        }
    }
    return lineBreakStatus;
}

void textFlushCallback(void);

void stepStateQueueFlush(TextStep *textStep) {
    scratchBatchQueueCallback(textFlushCallback, textStep);
}

void followSlotTagsDraw(s8 *, s8 *);
s32 scratchHeaderPrintText(s32, s32);
void textDrawPacket(s32, s8 *, s8 *, u8 *);
s32 textDrawBracketTag(s32, s32);

void stepStateLayoutText(TextStep *textStep) {
    s32 labelOffset;

    labelOffset = 0;
    textDrawPacket(0x70000000, textStep->windowStart, textStep->cursor, textStep->text);
    if (textStep->labelLength != 0) {
        labelOffset = func_0030E4FC(0x70000000, 0) + 5;
        textDrawBracketTag(labelOffset, textStep->labelLength);
    }
    scratchHeaderPrintText(0x70000000, labelOffset);
    followSlotTagsDraw(textStep->windowStart, textStep->cursor);
}

void stepStateDrawText(TextStep *textStep) {
    s32 labelLength;
    s32 textX;
    s32 textY;

    if (textStep->textFlags & 0x800) {
        textDrawFlagSet(1);
        scratchBatchQueueCallback(rgSingletonIDEnable, 0);
    }
    labelLength = textStep->labelLength;
    if (labelLength != 0) {
        textDrawBracketTag(0x70000000, labelLength);
        if (!(textStep->textFlags & 0x40)) {
            textX = gTextLabelBox[0] + xglFontGetStringWidth(0x70000000);
            textY = gTextLabelBox[1] + 0x14;
            gTextLabelBox[4] = textX;
            gTextLabelBox[5] = textY;
            scratchBatchQueueCallback(rgSingletonIDBoxPacket, gTextLabelBox);
        }
        xglFontPrint((s32) (gMovieParams[0] + 25.0f), (s32) (gMovieParams[1] + -16.0f), 0xFFFFFF, 0x70000000);
    }
    textDrawPacket(0x70000000, textStep->windowStart, textStep->cursor, textStep->text);
    xglFontPrint((s32) (textStep->printOffsetX + gMovieParams[0]), (s32) (textStep->printOffsetY + gMovieParams[1] + 4.0f), 0xFFFFFF, 0x70000000);
    if (textStep->textFlags & 0x800) {
        textDrawFlagSet(0);
        scratchBatchQueueCallback(rgSingletonIDDisable, 0);
    }
}

s32 gTextLabelBox[8] = { 25, -11, 0, 0, 0, 0, 0, 0 };

f32 gTextRowScale = 0.0370370373f;

u8 gTextStepCounter = 0;

char gTextMarkerChars[] = "<k";

/* .sbss, autobss: the uninitialized data of this file, in address order. */
s32 gRgSingletonIdEnabled;
