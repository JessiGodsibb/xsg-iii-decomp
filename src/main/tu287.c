#include "common.h"
#include "main/tu007.h"

/* One value of the scratchpad block at 0x70000000 (the effect work area). */
#define SEF_SCRATCHPAD(type, offset) (*(type *) (0x70000000 + (offset)))

typedef int s32;

typedef float f32;

typedef unsigned char u8;

struct MovieLayerState {
    s32 layerFlags;
    s32 setupKind;
    u8 unmodeled_08[0x8];
    f32 originX;
    f32 originY;
    u8 unmodeled_18[0x8];
    f32 posX;
    f32 posY;
    f32 posZ;
    f32 posW;
    u8 unmodeled_30[0x4];
    f32 scale;
    f32 fadeLevel;
    s32 labelWord0;
    s32 labelWord1;
    s32 id;
    signed char firstRow;
    signed char rowCount;
    signed char middleRow;
    signed char lastRow;
    f32 scroll;
    f32 scrollTarget;
    u8 unmodeled_54[0xC];
};

void objectPlaceForIndex(f32 *pos, s32 placeMode, s32 placeIndex);
void *memset(void *dst, int value, unsigned int count);
s32 textCountNewlines(s32 index);

/* Sets up movie layer 'layer' for keyedEntry: clears it, then places a box
 * centred on (256, 224) whose width follows the object position and whose
 * height is 27 pixels per visible row plus 8 (at most 5 rows shown). */
void movieLayerSetupForEntry(struct MovieLayerState *layer, s32 keyedEntry) {
    f32 pos;
    s32 placeSlot;
    s32 totalRows;
    f32 layerHeight;
    double halfPos;
    double halfHeight;

    memset(layer, 0, sizeof(*layer));
    layer->setupKind = 2;
    /* kept: &placeSlot goes in as the placeMode argument; passing the value is NOTSTRICT. */
    objectPlaceForIndex(&pos, &placeSlot, keyedEntry);
    totalRows = textCountNewlines(keyedEntry) + 1;
    layer->rowCount = totalRows;
    if ((signed char) totalRows >= 6) {
        layer->middleRow = 5;
    } else {
        layer->middleRow = totalRows;
    }
    layerHeight = (f32) layer->middleRow * 27.0f + 8.0f;
    layer->originX = pos;
    layer->originY = layerHeight;
    halfPos = (double) pos * 0.5;
    layer->posX = (f32) (256.0 - halfPos);
    halfHeight = (double) layerHeight * 0.5;
    layer->posY = (f32) (224.0 - halfHeight);
    layer->posZ = (f32) (halfPos + 256.0);
    layer->posW = (f32) (halfHeight + 224.0);
    layer->labelWord0 = 0x6E2F2F2F;
    layer->labelWord1 = 0x786C6448;
    layer->id = keyedEntry;
    layer->scale = 1.0f;
    layer->fadeLevel = 1.0f;
    layer->scroll = -9999.0f;
    layer->layerFlags |= 1;
}

/* Position block of an object: the origin (0x10/0x14) and the local and world coordinates (0x20-0x2C). */
struct ObjectPosition {
    u8 pad_00[0x10];
    f32 originX;
    f32 originY;
    u8 pad_18[0x8];
    f32 localX;
    f32 localY;
    f32 worldX;
    f32 worldY;
};

void movieLayerClearActive(s32 *layerFlags) {
    *layerFlags &= ~1;
}

void objectPositionSetLocal(struct ObjectPosition *position, f32 x, f32 y) {
    position->localX = x;
    position->localY = y;
    position->worldX = x + position->originX;
    position->worldY = y + position->originY;
}

extern s32 gGameLoopRuntimeStorage[];
s32 movieLayerUpdateCursor(struct MovieLayerState *layer);
void drawListInsert(s32 *drawObject);

void movieLayerUpdate(s32 *layerFlags) {
    s32 layerFlagWord;

    layerFlagWord = *layerFlags;
    if (layerFlagWord & 1) {
        if (!(gGameLoopRuntimeStorage[0] & 0x4000)) {
            movieLayerUpdateCursor(layerFlags);
        }
        if (*layerFlags & 1) {
            drawListInsert(layerFlags);
        }
    }
}

void movieLayerDraw(struct MovieLayerState *layer);
s32 textDrawModeSet(s32 value);

void objectRestartWithValue(s32 value) {
    textDrawModeSet(0);
    movieLayerDraw(value);
}

void objectPositionGetOrigin(f32 *outX, f32 *outY, struct ObjectPosition *position) {
    *outX = position->originX;
    *outY = position->originY;
}

s32 textMeasureLines(f32 *pos, s32 placeMode, s32 id);
s32 textSkipBracketGroup(s32);

void objectPlaceForIndex(f32 *pos, s32 placeMode, s32 placeIndex) {
    s32 objectId;

    textDrawModeSet(0);
    objectId = textSkipBracketGroup(placeIndex);
    textMeasureLines(pos, placeMode, objectId);
    *pos += 32.0f;
}

void seVoiceStartDefault(unsigned int voice);
s32 movieLayerFadeInStep(struct MovieLayerState *layer);
s32 movieLayerFadeOutStep(struct MovieLayerState *layer);
extern PadRecord PadData[];
extern unsigned char gMovieActive;

static inline int rowBeforeEnd(struct MovieLayerState *layer, int candidateRow) {
    return (signed char) candidateRow < layer->rowCount;
}

/* Per-frame cursor of a movie layer list: runs the fade flags 2 and 4 first,
 * then the pad. Pad bits 0x4000 and 0x1000 (repeated) step lastRow forward
 * and back and scroll firstRow, bit 0x40 jumps to the last row, and a row
 * change plays voice 1.
 * kept: the goto blockADone and the do { } while (0) blocks order the
 * branches as the match needs; the restructured forms were NOTSTRICT. */
s32 movieLayerUpdateCursor(struct MovieLayerState *layer) {
    s32 padPressed;
    s32 padRepeated;
    signed char originalRow;
    unsigned char row;
    s32 previousRow;

    if (layer->layerFlags & 2) {
        if (movieLayerFadeInStep(layer)) {
            layer->layerFlags &= ~2;
        }
    }
    if (layer->layerFlags & 4) {
        if (movieLayerFadeOutStep(layer)) {
            layer->layerFlags &= ~4;
            movieLayerClearActive(&layer->layerFlags);
        }
    }
    if (!(layer->layerFlags & 6)) {
        if (layer->layerFlags & 1) {
            row = layer->lastRow;
            originalRow = layer->lastRow;
            if (!gMovieActive) {
                padRepeated = PadData[0].directionRepeated;
                padPressed = PadData[0].directionPressed;
            } else {
                padRepeated = PadData[0].repeated;
                padPressed = PadData[0].pressed;
            }
            if (padRepeated & 0x4000) {
                layer->lastRow = row + 1;
                if (padPressed & 0x4000) {
                    if (!rowBeforeEnd(layer, row + 1)) {
                        layer->lastRow = 0;
                        layer->firstRow = 0;
                        goto blockADone;
                    }
                } else if (!rowBeforeEnd(layer, row + 1)) {
                    layer->lastRow = row;
                    goto blockADone;
                }
                if ((signed char) layer->lastRow >= layer->firstRow + layer->middleRow) {
                    layer->firstRow++;
                }
            }
        /* kept: goto target of the branch above */
        blockADone:
            /* kept: do { } while (0) groups the tail with the goto target */
            do {
                if (padRepeated & 0x1000) {
                    row = layer->lastRow;
                    previousRow = row - 1;
                    layer->lastRow = previousRow;
                    do {
                        if (padPressed & 0x1000) {
                            if ((previousRow << 24) < 0) {
                                layer->lastRow = layer->rowCount - 1;
                                layer->firstRow = layer->rowCount - layer->middleRow;
                                break;
                            }
                        } else if ((previousRow << 24) < 0) {
                            layer->lastRow = row;
                            break;
                        }
                        if ((signed char) layer->lastRow < layer->firstRow) {
                            layer->firstRow--;
                        }
                    } while (0);
                }
                if (PadData[0].pressed & 0x40) {
                    layer->lastRow = layer->rowCount - 1;
                    layer->firstRow = layer->rowCount - layer->middleRow;
                }
            } while (0);
            if (originalRow != layer->lastRow) {
                seVoiceStartDefault(1);
            }
        }
    }
}

u8 D_0055CBC0[64];
void func_0026F160(struct MovieLayerState *layer);
void func_0026F220(struct MovieLayerState *layer);
s32 textSkipNewlines(s32 id, s32 row);
void textCopyMarked(u8 *text, s32 first, s32 middle, s32 last);
void singletonBoxCommandSend();
void scratchBatchRunCallbacks();
void xglFontPrint(int x, int y, unsigned int color, u8 *text);
int xglFontPrintExtFunc(int z, void *callback, void *arg);

/* Draws one movie layer. While a fade runs (flags 2 or 4) the layer is drawn
 * by func_0026F220; otherwise func_0026F160 draws the box, the scroll eases
 * toward the cursor row (27 pixels per row) and the first, middle and last
 * row labels are printed inside the box. */
void movieLayerDraw(struct MovieLayerState *layer) {
    s32 firstRowId;
    s32 lastRowId;
    s32 middleRowId;
    s32 scrollDistance;
    f32 boxTop;
    f32 *boxRect;
    u8 *rowText;

    if (layer->layerFlags & 6) {
        func_0026F220(layer);
    } else {
        func_0026F160(layer);
        scrollDistance = 27 * (layer->lastRow - layer->firstRow);
        layer->scrollTarget = (f32) scrollDistance;
        if (layer->scroll == -9999.0f) {
            layer->scroll = (f32) scrollDistance;
        } else {
            layer->scroll = ((f32) scrollDistance - layer->scroll) * 0.5f + layer->scroll;
        }
        boxTop = layer->posY + 4.0f + layer->scroll - 1.0f;
        boxRect = (f32 *) D_0055CBC0;
        boxRect[1] = boxTop;
        boxRect[3] = boxTop + 27.0f + 2.0f;
        boxRect[0] = layer->posX + 2.0f;
        boxRect[2] = layer->posZ - 4.0f;
        xglFontPrintExtFunc(0, singletonBoxCommandSend, boxRect);
        firstRowId = textSkipNewlines(layer->id, layer->firstRow);
        lastRowId = textSkipNewlines(layer->id, layer->lastRow);
        middleRowId = textSkipNewlines(firstRowId, layer->middleRow);
        rowText = &SEF_SCRATCHPAD(u8, 0x0);
        textCopyMarked(rowText, firstRowId, middleRowId, lastRowId);
        xglFontPrint((s32) (layer->posX + 16.0f), (s32) (layer->posY + 4.0f), 0xFFFFFF, rowText);
    }
    scratchBatchRunCallbacks();
}

/* One fade-in step of a movie layer (+0.1 per call, clamped at 1.0).
 * Returns 1 once the layer is fully visible. */
s32 movieLayerFadeInStep(struct MovieLayerState *layer) {
    f32 nextFade;

    nextFade = layer->fadeLevel + 0.1f;
    layer->fadeLevel = nextFade;
    if (1.0f <= nextFade) {
        layer->fadeLevel = 1.0f;
        return 1;
    }
    return 0;
}

/* One fade-out step of a movie layer (-0.1 per call, clamped at 0.0).
 * Returns 1 once the layer is fully hidden. */
s32 movieLayerFadeOutStep(struct MovieLayerState *layer) {
    f32 nextFade;

    nextFade = layer->fadeLevel - 0.1f;
    layer->fadeLevel = nextFade;
    if (nextFade <= 0.0f) {
        layer->fadeLevel = 0.0f;
        return 1;
    }
    return 0;
}
