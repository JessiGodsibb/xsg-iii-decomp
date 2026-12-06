#include "common.h"

typedef signed char s8;

typedef int s32;

typedef float f32;

typedef unsigned char u8;

void movieClearPending(void);

/* Parameters of the movie record at gMovieParams. */
typedef struct MovieParams {
    f32 originX;
    f32 originY;
    s32 displayMode;
} MovieParams;

extern MovieParams gMovieParams[];

void setMovieParams(s32 displayMode, f32 originX, f32 originY) {
    extern void movieClearPending();
    f32 storedOriginX;
    f32 storedOriginY;
    s32 storedDisplayMode;

    storedDisplayMode = displayMode;
    storedOriginY = originY;
    storedOriginX = originX;
    movieClearPending();
    gMovieParams[0].originX = storedOriginX;
    gMovieParams[0].originY = storedOriginY;
    gMovieParams[0].displayMode = storedDisplayMode;
}

extern s32 gMoviePending;

/* Queues callback with its arg for the scratch batch run by scratchBatchRunCallbacks; a full queue (7 entries) drops it. */
void scratchBatchQueueCallback(void (*callback)(void), s32 queuedArg) {
    extern s32 gMoviePending;
    extern unsigned int gDeferredCallQueue[14];
    s32 queueIndex = gMoviePending;

    if (queueIndex < 7) {
        gMoviePending = queueIndex + 1;
        ((unsigned int *) gDeferredCallQueue)[queueIndex * 2] = (unsigned int) callback;
        ((s32 *) gDeferredCallQueue)[queueIndex * 2 + 1] = queuedArg;
    }
}

void xglPacketScratchBegin();
void xglPacketScratchGetBatch();
void xglPacketScratchFlush();

/* Runs the queued callbacks in order inside one scratch batch, then empties the queue. */
void scratchBatchRunCallbacks(void) {
    extern void xglPacketScratchBegin(void);
    extern void xglPacketScratchGetBatch(void **quadsOut, s32 **countOut);
    extern void xglPacketScratchFlush(void);
    extern s32 gMoviePending;
    extern unsigned int gDeferredCallQueue[14];
    void *batchQuads;
    s32 *batchCount;
    s32 queuedIndex;
    void (*queuedCallback)(void *, s32 *, s32);
    s32 queuedArg;

    if (gMoviePending != 0) {
        xglPacketScratchBegin();
        xglPacketScratchGetBatch(&batchQuads, &batchCount);
        for (queuedIndex = 0; queuedIndex < gMoviePending; queuedIndex++) {
            queuedCallback = (void (*)(void *, s32 *, s32)) ((unsigned int *) gDeferredCallQueue)[queuedIndex * 2];
            queuedArg = ((s32 *) gDeferredCallQueue)[queuedIndex * 2 + 1];
            queuedCallback(batchQuads, batchCount, queuedArg);
        }
        xglPacketScratchFlush();
        gMoviePending = 0;
    }
}

extern f32 gMovieFrameAlpha;

void movieClearPending(void) {
    gMoviePending = 0;
}

void movieFrameUpdate(void);
extern unsigned char gDrawList[];
extern void (*gFrameUpdateHooks[])(void);
s32 textTagInit();
void movieResetCurrentIndex();
void movieClearWorkBuffer();
void movieRegisterNatives();
void movieEffectReset();
void movieCounterSlotsClear();
void movieClearCurrent();
void rgSingletonClearFlag();
s32 memset();

void movieInit(void) {
    extern s8 gMovieActive;
    movieEffectReset();
    movieClearWorkBuffer();
    movieResetCurrentIndex();
    textTagInit();
    rgSingletonClearFlag();
    movieCounterSlotsClear();
    movieClearCurrent();
    movieRegisterNatives();
    memset(gDrawList, 0, 0xA0);
    gMovieFrameAlpha = 0.0f;
    gMovieActive = 0;
    gFrameUpdateHooks[0] = movieFrameUpdate;
}

void movieInit(void);

void movieBegin(void) {
    extern s8 gMovieActive;
    extern void movieInit();
    movieInit();
    gMovieActive = 1;
}

extern s32 gGameLoopRuntimeStorage[];
void followSlotsUpdate();
void textStepCounterAdvance();
void movieUpdateAll();

void movieStepIfActive(void) {
    movieUpdateAll();
    if (!(gGameLoopRuntimeStorage[0] & 0x4000)) {
        followSlotsUpdate();
        textStepCounterAdvance();
    }
}

void movieRefreshCurrentIndex();
void movieSwitchUpdate();
void movieOverlayDraw();
void drawListSortByKey();
void drawListRender();

void movieFrameUpdate(void) {
    extern u8 gMovieActive;
    movieSwitchUpdate();
    drawListSortByKey();
    drawListRender();
    movieOverlayDraw();
    if (gMovieActive == 0) {
        movieRefreshCurrentIndex();
    }
}

s32 movieFrameSetFade(s32, s32, f32);
s32 gsMakeFrame();
s32 xglPacketScratchAddQuad();

void drawPendingMovieFrame(void) {
    extern f32 gMovieFrameAlpha;
    s32 frame_x;
    s32 frame_y;
    s32 frame_packet;

    if (gMovieFrameAlpha != 0.0f) {
        xglPacketScratchBegin();
        xglPacketScratchGetBatch(&frame_x, &frame_y);
        frame_packet = gsMakeFrame(0);
        xglPacketScratchAddQuad(0x4C, frame_packet);
        movieFrameSetFade(frame_x, frame_y, gMovieFrameAlpha);
        xglPacketScratchFlush();
        gMovieFrameAlpha = 0.0f;
    }
}

void movieLayerShutdown();

void movieShutdown(void) {
    gFrameUpdateHooks[0] = 0;
    movieLayerShutdown();
    movieCounterSlotsClear();
}

/* Puts an active object (bit 0 of obj[0]) into the first free draw-list slot; a full list ignores it. */
void drawListInsert(s32 *drawObject) {
    s32 firstFreeDrawSlot;

    firstFreeDrawSlot = 0;
    if (drawObject[0] & 1) {
        for (;;) {
            if (firstFreeDrawSlot >= 40) {
                return;
            }
            if (((s32 *) gDrawList)[firstFreeDrawSlot] == 0) {
                break;
            }
            firstFreeDrawSlot++;
        }
        ((s32 *) gDrawList)[firstFreeDrawSlot] = (s32) drawObject;
    }
}

void movieSetFrameAlpha(f32 alpha) {
    extern f32 gMovieFrameAlpha;
    gMovieFrameAlpha = alpha;
}

extern unsigned char gMoviePathBuffer[];
s32 sprintf();
s32 moviePlaySetup();

s32 playMpeg2(s32 movieFormat, s32 movieFormatArg) {
    sprintf(gMoviePathBuffer, movieFormat, movieFormatArg);
    return moviePlaySetup(gMoviePathBuffer, 0, 0, 0);
}

void moviePlayFromMessages();

void movieSetFlagByte(s32 movieSlotId, s32 movieSlotByteOffset, s32 movieFlagValue) {
    moviePlayFromMessages(movieSlotId, movieSlotByteOffset, movieFlagValue & 0xFF);
}

void moviePlayLocalized();

void movieDecoderReset(void) {
    moviePlayLocalized();
}

typedef struct SortEntry {
    u8 unk_00[0x30];
    f32 sortKey;
} SortEntry;

/* Sorts the draw list by sortKey, largest first (selection sort over the 40 slots).
 * kept apart: the SortEntry view of the slots decides the emitted order, not the s32 view. */
void drawListSortByKey(void) {
    extern unsigned char gDrawList[];
    SortEntry *leadingEntry;
    SortEntry *laterEntry;
    SortEntry *swapEntry;
    s32 i;
    s32 k;

    for (i = 0; i < 39; i++) {
        leadingEntry = ((SortEntry **) gDrawList)[i];
        if (leadingEntry != 0) {
            for (k = i + 1; k < 40; k++) {
                laterEntry = ((SortEntry **) gDrawList)[k];
                if (laterEntry != 0 && leadingEntry->sortKey < laterEntry->sortKey) {
                    swapEntry = ((SortEntry **) gDrawList)[i];
                    ((SortEntry **) gDrawList)[i] = laterEntry;
                    ((SortEntry **) gDrawList)[k] = swapEntry;
                }
            }
        }
    }
}

/* Renders the draw list: kind 1 entries go to textStepDrawIfVisible and kind 2 entries to
 * objectRestartWithValue; the pending movie frame is drawn once before the first entry that needs it,
 * then the list is cleared. */
void drawListRender(void) {
    extern unsigned char gDrawList[];
    extern void xglFontFlush(void);
    extern void scratchBatchPendingClear(void);
    extern void singletonFontTexturePrepare(void);
    extern void scratchBatchFlushIfPending(void);
    extern void drawPendingMovieFrame(void);
    extern void textStepDrawIfVisible(s32 * drawEntry);
    extern void objectRestartWithValue(s32 * drawEntry);
    s32 *drawListSlots;
    s32 *drawEntry;
    s32 i;
    s32 movieFrameDrawn;
    s32 drawKind;

    movieFrameDrawn = 0;
    drawListSlots = (s32 *) gDrawList;
    xglFontFlush();
    scratchBatchPendingClear();
    if (drawListSlots[0] != 0) {
        singletonFontTexturePrepare();
    }
    for (i = 0; i < 40; i++) {
        drawEntry = (s32 *) drawListSlots[i];
        if (drawEntry != 0) {
            if (movieFrameDrawn == 0 && (drawEntry[1] != 1 || (drawEntry[17] & 1) == 0)) {
                scratchBatchFlushIfPending();
                movieFrameDrawn = 1;
                drawPendingMovieFrame();
            }
            drawKind = drawEntry[1];
            switch (drawKind) {
            case 1:
                textStepDrawIfVisible(drawEntry);
                break;
            case 2:
                objectRestartWithValue(drawEntry);
                break;
            }
            xglFontFlush();
        }
    }
    scratchBatchFlushIfPending();
    drawPendingMovieFrame();
    memset(gDrawList, 0, 160);
}

/* .data, .sdata: scaffold items of this file, in address order. */
unsigned int gDeferredCallQueue[14] = { 0 };

unsigned char gDrawList[168] = { 0 };

s32 gMoviePending = 0;

s32 D_0055088C = 0;

u8 gMovieFlagBlock = 4;

s8 gMovieActive = 0;

f32 gMovieFrameAlpha = 0.0f;

/* .bss, autobss: the uninitialized data of this file, in address order. */
unsigned char gMoviePathBuffer[72];
