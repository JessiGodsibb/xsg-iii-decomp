#include "common.h"

#include "main/xgl_render.h"
typedef int s32;

typedef struct MovieRecord {
    unsigned char unk_00[8];
    s32 movieId;
} MovieRecord;

static s32 gCurrentMovieId;

void movieClearCurrent(void) {
    gCurrentMovieId = 0;
}

typedef struct MovieCdRequest {
    s32 channel;
    s32 movieId;
    s32 fileLoadAddress;
    void (*callback)();
    unsigned char unmodeled_10[112];
} MovieCdRequest;

void xglCdFileRequestClear(MovieCdRequest *request);
s32 xglCdReadRecordPrepare(MovieCdRequest *request);
void movieSetCurrentFromRecord(MovieRecord *movieRecord);

/*
 * Queues a CD read of the record of movieId into address 0x9FF800 on channel 1. movieSetCurrentFromRecord is the
 * read callback. Returns the address of gCurrentMovieId.
 */
s32 movieRequestRecord(s32 movieId) {
    MovieCdRequest movieReadRequest;

    xglCdFileRequestClear(&movieReadRequest);
    movieReadRequest.channel = 1;
    movieReadRequest.movieId = movieId;
    movieReadRequest.callback = movieSetCurrentFromRecord;
    movieReadRequest.fileLoadAddress = 0x9FF800;
    xglCdReadRecordPrepare(&movieReadRequest);
    gCurrentMovieId = 0;
    return (s32) &gCurrentMovieId;
}

void movieSetCurrentFromRecord(MovieRecord *movieRecord) {
    gCurrentMovieId = movieRecord->movieId;
}

typedef short s16;

typedef struct SwitchState {
    s16 enabled;
    s16 disabled;
    s32 activeSwitchIndex;
} SwitchState;

void setSwitchState(SwitchState *movieSwitch, s32 switchIndex) {
    if (switchIndex != 0) {
        movieSwitch->activeSwitchIndex = switchIndex;
        movieSwitch->enabled = 1;
        movieSwitch->disabled = 0;
        return;
    }
    movieSwitch->enabled = 0;
    movieSwitch->disabled = 1;
}

typedef struct MovieFadeObject {
    s32 fadeObjectId;
} MovieFadeObject;

typedef struct MovieFade {
    s16 enabled;
    s16 level;
    MovieFadeObject *fadeObject;
} MovieFade;

/*
 * One step of a movie fade: while enabled the level rises by 8 up to 128, otherwise it falls by 8 down to 0.
 * Nothing changes without a fade object whose fadeObjectId is set.
 */
void movieFadeStep(MovieFade *fade) {
    if (fade->fadeObject == 0) {
        return;
    }
    if (fade->fadeObject->fadeObjectId == 0) {
        return;
    }
    if (fade->enabled != 0) {
        if (fade->level < 128) {
            fade->level += 8;
            if (fade->level > 128) {
                fade->level = 128;
            }
        }
        return;
    }
    if (fade->level > 0) {
        fade->level -= 8;
        if (fade->level < 0) {
            fade->level = 0;
        }
    }
}

typedef struct MovieFadeObjectView {
    void *textureSet;
} MovieFadeObjectView;

typedef struct MovieFadeView {
    s16 enabled;
    union {
        s16 fadeLevel;
    } level;
    MovieFadeObjectView *fadeObject;
} MovieFadeView;

extern s32 gMovieFadePacketTemplate[36];

extern u16 gFontClutBase[];
void xglPacketTextureTrans(void *textureSet);
void xglPacketScratchBegin(void);
void xglPacketScratchGetBatch(GsAdPair **quadsOut, s32 **countOut);
void xglPacketScratchFlush(void);

typedef struct GsAdPacket9 {
    GsAdPair pairs[9];
} GsAdPacket9;

/*
 * Draws one fade sprite: uploads the fade's texture set, then appends a 9-pair packet built from the gMovieFadePacketTemplate
 * template (grey 0x808080 with the fade level as alpha) to the scratchpad batch.
 */
void movieFadeDraw(MovieFadeView *fade) {
    GsAdPair *scratchQuads;
    s32 *batchQuadCount;
    GsAdPair *scratchTemplate;

    if (fade->fadeObject == 0) {
        return;
    }
    if (fade->fadeObject->textureSet == 0) {
        return;
    }
    xglPacketTextureTrans(fade->fadeObject->textureSet);
    xglPacketScratchBegin();
    xglPacketScratchGetBatch(&scratchQuads, &batchQuadCount);
    scratchTemplate = (GsAdPair *) gMovieFadePacketTemplate;
    scratchTemplate[4].data = (fade->level.fadeLevel << 24) | 0x808080;
    scratchTemplate[0].data = 0x24220000 | (gFontClutBase[0] << 5) | ((u64) 0xC800 << 19);
    *(GsAdPacket9 *) (scratchQuads + *batchQuadCount) = *(GsAdPacket9 *) scratchTemplate;
    *batchQuadCount += 9;
    xglPacketScratchFlush();
}

/* Template of the fade packet read by movieFadeDraw (pairs of words, 8 bytes each). */
s32 gMovieFadePacketTemplate[36] = {
    0, 0, 6, 0, 68, 0, 66, 0,
    822083584, 1, 78, 0, 350, 0, 0, 0,
    0, 0, 1, 0, 0, 0, 3, 0,
    1912631296, -1, 12, 0, 469770240, 0, 3, 0,
    -1912565760, -1, 4, 0
};
