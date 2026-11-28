#include "common.h"

typedef signed char s8;

typedef int s32;

typedef float f32;

typedef unsigned char u8;

/* The first word of a blend channel: read-modify-written as one s32 in blendStateInit. */
typedef union BlendStateHead {
    s32 word;
    struct {
        u8 blendMode;           /* +0x00 */
        u8 previousBlendMode;   /* +0x01 */
        s8 unk_02;         /* +0x02 */
        u8 unk_03;         /* +0x03 */
    } headBytes;
} BlendStateHead;

/* Blend channel state. */
typedef struct BlendState {
    BlendStateHead head;   /* +0x00 */
    s32 blendLevel;         /* +0x04 */
    s32 previousBlendLevel; /* +0x08 */
    u8 unk_0C[0x38 - 0x0C];
    f32 unk_38;        /* +0x38: 1.0 after init */
} BlendState;

void blendStateInit(BlendState *blendChannel) {
    blendChannel->unk_38 = 1.0f;
    blendChannel->head.word |= 4;
}

void blendStateSetValue(BlendState *blendChannel, u8 blendMode, s32 blendLevel) {
    blendChannel->previousBlendLevel = blendChannel->blendLevel;
    blendChannel->head.headBytes.previousBlendMode = blendChannel->head.headBytes.blendMode;
    blendChannel->blendLevel = blendLevel;
    blendChannel->head.headBytes.blendMode = blendMode;
    blendChannel->head.headBytes.unk_02 = 0;
}

f32 clampedRatio(f32 position, f32 startPosition, f32 travel)
{
  f32 difference;
  f32 ratio;
  f32 quotient;

  difference = startPosition;
  difference = position - difference;
  ratio = 0.0f;
  if (!(difference < 0.0f))
  {
    ratio = 1.0f;
    quotient = difference / travel;
    if (quotient > ratio)
    {
      quotient = ratio;
    }
    ratio = quotient;
  }
  return ratio;
}

typedef struct BlendTween {
    u8 sideA;                       /* +0x00 */
    u8 sideB;                       /* +0x01 */
    s8 colorMode;                   /* +0x02 */
    s8 fadeOut;                     /* +0x03 */
    struct TextureRef *textureRefA; /* +0x04 */
    struct TextureRef *textureRefB; /* +0x08 */
    f32 tailLevel;                  /* +0x0C */
    f32 fadeLevel;                  /* +0x10 */
} BlendTween;

/* Steps a blend tween one frame: fadeLevel falls by 0.058 while fadeOut is set and
   rises otherwise; tailLevel decays by 0.05 to zero. */
void blendTweenStep(BlendTween *tween) {
    if (tween->fadeOut != 0) {
        if (tween->fadeLevel != 0.0f) {
            tween->fadeLevel -= 0.058f;
            if (tween->fadeLevel <= 0.0f) {
                tween->fadeLevel = 0.0f;
            }
        }
    }
    if (tween->fadeOut == 0 && tween->fadeLevel < 1.0f) {
        tween->fadeLevel += 0.058f;
        if (1.0f <= tween->fadeLevel) {
            tween->fadeLevel = 1.0f;
        }
    }
    if (tween->tailLevel != 0.0f) {
        tween->tailLevel -= 0.05f;
        if (tween->tailLevel <= 0.0f) {
            tween->tailLevel = 0.0f;
        }
    }
}

typedef struct TextureRef {
    void *texture; /* +0x00 */
} TextureRef;


typedef struct ScreenOffset {
    s32 x; /* +0x00 */
    s32 y; /* +0x04 */
    u8 unmodeled_08[8];
} ScreenOffset;

extern f32 D_0054F3B8;
extern f32 D_0054F3BC;
extern f32 D_0054F3C0;
extern f32 D_0054F3C4;
void screenOffsetForSide(ScreenOffset *screenOffset, s32 side, f32 progress);
void scratchTextureBatchEmit(TextureRef *textureRef, ScreenOffset *quadOrigin, f32 intensity, s32 sideParity, s32 colorMode);

typedef struct ScratchQuad2 {
    unsigned long dwords[2];
} ScratchQuad2;

/* Draws the blend tween: computes the two side weights from the fade and tail
   levels, then emits one or two texture scratchQuads through scratchTextureBatchEmit. */
void blendTweenDraw(BlendTween *tween) {
    ScreenOffset sideOffsetA;
    f32 firstWeight;
    f32 sideWeight[2];
    ScreenOffset sideOffsetB;
    f32 fadeRatio;
    f32 tailStart;
    f32 tailTravel;
    f32 tailLevel;

    fadeRatio = clampedRatio(1.0f - tween->fadeLevel, D_0054F3B8, D_0054F3BC);
    if (fadeRatio == 0.0f) {
        return;
    }
    if (tween->textureRefA != 0 && tween->tailLevel == 0.0f) {
        screenOffsetForSide(&sideOffsetA, tween->sideA, fadeRatio);
        scratchTextureBatchEmit(tween->textureRefA, &sideOffsetA, fadeRatio, tween->sideA & 1, tween->colorMode);
        return;
    }
    if (tween->textureRefA == 0 && tween->textureRefB == 0) {
        return;
    }
    tailLevel = tween->tailLevel;
    tailStart = D_0054F3C0;
    tailTravel = D_0054F3C4;
    firstWeight = clampedRatio(1.0f - tailLevel, tailStart, tailTravel);
    sideWeight[0] = firstWeight;
    if (tween->sideA == tween->sideB) {
        sideWeight[1] = 1.0f - firstWeight;
        screenOffsetForSide(&sideOffsetA, tween->sideA, 1.0f);
        *(ScratchQuad2 *) &sideOffsetB = *(ScratchQuad2 *) &sideOffsetA;
    } else {
        sideWeight[1] = clampedRatio(tailLevel, tailStart, tailTravel);
        screenOffsetForSide(&sideOffsetA, tween->sideA, firstWeight);
        screenOffsetForSide(&sideOffsetB, tween->sideB, sideWeight[1]);
    }
    scratchTextureBatchEmit(tween->textureRefA, &sideOffsetA, sideWeight[0], tween->sideA & 1, tween->colorMode);
    scratchTextureBatchEmit(tween->textureRefB, &sideOffsetB, sideWeight[1], tween->sideB & 1, tween->colorMode);
}

extern unsigned char gScreenOffsetTable[64];

/* Loads the screen offset of side `side` from gScreenOffsetTable. While the progress is
   below 0.99 it moves x by (1 - progress)^2 * 15, left or right by the side parity. */
void screenOffsetForSide(ScreenOffset *screenOffset, s32 side, f32 progress) {
    *screenOffset = ((ScreenOffset *) gScreenOffsetTable)[side];
    if (!(0.99f <= progress)) {
        progress = 1.0f - progress;
        progress = progress * progress;
        progress = progress * 15.0f;
        if (side & 1) {
            screenOffset->x += (s32) progress;
        } else {
            screenOffset->x -= (s32) progress;
        }
    }
}

extern unsigned long gScratchPacketTemplate[50];
extern unsigned short gFontClutBase[];
void xglPacketTextureTrans(void *texture);
void xglPacketScratchBegin(void);
void xglPacketScratchGetBatch(void **quadsOut, s32 **countOut);
void xglPacketScratchFlush(void);
void *memset(void *dst, int value, unsigned int size);
unsigned long func_003098D0(f32 value);

/* The 50-doubleword GIF packet template that scratchTextureBatchEmit patches and copies out. */
typedef struct ScratchPacket {
    unsigned long dwords[50];
} ScratchPacket;

/* Emits one 25-quad scratch batch for a texture: the quad coordinates come from
   quadOrigin and the intensity; sideParity picks the x slot and quad shape, colorMode the colour. */
void scratchTextureBatchEmit(TextureRef *textureRef, ScreenOffset *quadOrigin, f32 intensity, s32 sideParity, s32 colorMode) {
    void *scratchQuads;
    s32 *batchLength;
    unsigned long quadCoords[6];
    unsigned long tintWord;
    s32 xLeft;
    s32 xRight;
    s32 y15;
    s32 y14;
    s32 y8;
    s32 y16;
    s32 yOffset;
    unsigned long alphaByte;

    if (intensity <= 0.01f) {
        return;
    }
    if (textureRef == 0 || textureRef->texture == 0) {
        return;
    }
    xglPacketTextureTrans(textureRef->texture);
    xglPacketScratchBegin();
    xglPacketScratchGetBatch(&scratchQuads, &batchLength);

    gScratchPacketTemplate[2] = 0x600000000UL | (unsigned long) (0x20010000 | (gFontClutBase[0] << 5));
    if (colorMode == 0) {
        gScratchPacketTemplate[12] = 0x808080UL;
    } else {
        gScratchPacketTemplate[12] = 0x404040UL;
    }
    tintWord = gScratchPacketTemplate[12];
    gScratchPacketTemplate[40] = tintWord;
    alphaByte = func_003098D0(intensity * 128.0f);
    gScratchPacketTemplate[22] = tintWord | (alphaByte << 24);

    memset(quadCoords, 0, 16);
    if (sideParity == 0) {
        quadCoords[1] = 160;
    } else {
        quadCoords[0] = 160;
    }

    xLeft = (((s32) quadCoords[0] + quadOrigin->x) << 4) + 0x7000;
    xRight = (((s32) quadCoords[1] + quadOrigin->x) << 4) + 0x7000;
    yOffset = quadOrigin->y << 4;
    y15 = yOffset + 0x7200;
    y14 = yOffset + 0x72F0;
    y8 = yOffset + 0x7B10;
    y16 = yOffset + 0x7C00;
    quadCoords[0] = xLeft;
    quadCoords[1] = xRight;
    quadCoords[2] = y15;
    quadCoords[3] = y14;
    quadCoords[4] = y8;
    quadCoords[5] = y16;

    gScratchPacketTemplate[16] = (unsigned long) xLeft | ((unsigned long) y15 << 16) | 0xFFFFFFFF00000000UL;
    gScratchPacketTemplate[20] = (unsigned long) xRight | ((unsigned long) y15 << 16) | 0xFFFFFFFF00000000UL;
    gScratchPacketTemplate[26] = (unsigned long) xLeft | ((unsigned long) y14 << 16) | 0xFFFFFFFF00000000UL;
    gScratchPacketTemplate[30] = (unsigned long) xRight | ((unsigned long) y14 << 16) | 0xFFFFFFFF00000000UL;
    gScratchPacketTemplate[34] = (unsigned long) xLeft | ((unsigned long) y8 << 16) | 0xFFFFFFFF00000000UL;
    gScratchPacketTemplate[38] = (unsigned long) xRight | ((unsigned long) y8 << 16) | 0xFFFFFFFF00000000UL;
    gScratchPacketTemplate[44] = (unsigned long) xLeft | ((unsigned long) y16 << 16) | 0xFFFFFFFF00000000UL;
    gScratchPacketTemplate[48] = (unsigned long) xRight | ((unsigned long) y16 << 16) | 0xFFFFFFFF00000000UL;

    if (sideParity == 0) {
        /* kept: the gifWord locals are assigned in constant order and stored in the
           original order, which decides the emitted instruction order. */
        {
            unsigned long gifWord18;
            unsigned long gifWord24;
            unsigned long gifWord28;
            unsigned long gifWord32;
            unsigned long gifWord36;
            unsigned long gifWord46;
            unsigned long gifWord42;
            gifWord18 = 0xA00UL;
            gifWord24 = 0xF00000UL;
            gifWord28 = 0xF00A00UL;
            gifWord32 = 0x9100000UL;
            gifWord36 = 0x9100A00UL;
            gifWord42 = 0xA000000UL;
            gifWord46 = 0xA000A00UL;
            gScratchPacketTemplate[18] = gifWord18;
            gScratchPacketTemplate[46] = gifWord46;
            gScratchPacketTemplate[24] = gifWord24;
            gScratchPacketTemplate[28] = gifWord28;
            gScratchPacketTemplate[32] = gifWord32;
            gScratchPacketTemplate[36] = gifWord36;
            gScratchPacketTemplate[42] = gifWord42;
            gScratchPacketTemplate[14] = 0;
        }
    } else {
        {
            unsigned long gifWord18;
            unsigned long gifWord24;
            unsigned long gifWord28;
            unsigned long gifWord32;
            unsigned long gifWord36;
            unsigned long gifWord46;
            unsigned long gifWord42;
            gifWord18 = 0x9F0UL;
            gifWord24 = 0xF00000UL;
            gifWord28 = 0xF009F0UL;
            gifWord32 = 0x9100000UL;
            gifWord36 = 0x91009F0UL;
            gifWord42 = 0xA000000UL;
            gifWord46 = 0xA0009F0UL;
            gScratchPacketTemplate[18] = gifWord18;
            gScratchPacketTemplate[46] = gifWord46;
            gScratchPacketTemplate[24] = gifWord24;
            gScratchPacketTemplate[28] = gifWord28;
            gScratchPacketTemplate[32] = gifWord32;
            gScratchPacketTemplate[36] = gifWord36;
            gScratchPacketTemplate[42] = gifWord42;
            gScratchPacketTemplate[14] = 0;
        }
    }

    *(ScratchPacket *) ((ScratchQuad2 *) scratchQuads + (*batchLength)) = *(ScratchPacket *) gScratchPacketTemplate;

    *batchLength = *batchLength + 25;
    xglPacketScratchFlush();
}

unsigned char gScreenOffsetTable[64] = {
    20, 0, 0, 0, 10, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    76, 1, 0, 0, 10, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    20, 0, 0, 0, 22, 1, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    76, 1, 0, 0, 22, 1, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

unsigned long gScratchPacketTemplate[50] = {
    0x30000UL, 71, 0, 6, 0, 20, 68, 66,
    0x131000000UL, 78, 348, 0, 0, 1, 0, 3,
    0, 12, 2560, 3, 0, 12, 0, 1,
    0xF00000UL, 3, 0, 4, 0xF00A00UL, 3, 0, 4,
    0x9100000UL, 3, 0, 4, 0x9100A00UL, 3, 0, 4,
    0, 1, 0xA000000UL, 3, 0, 4, 0xA000A00UL, 3,
    0, 4
};
