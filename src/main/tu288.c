#include "common.h"

#include "shared.h"
typedef int s32;

typedef short s16;

typedef float f32;

extern s32 gRgSingletonIdEnabled;

void rgSingletonClearFlag(void) {
    gRgSingletonIdEnabled = 0;
}

typedef struct RgSingletonSprite {
    u32 animationFlags;
    unsigned char unmodeled_04[0x1C];
    f32 coords[4];
    unsigned char unmodeled_30[0x4];
    f32 alphaScale;
    f32 animationProgress;
    u32 fontMask;
    u32 boxColour;
} RgSingletonSprite;

f32 rgSingletonWriteRect(s16 *rectOut, f32 *coords, f32 yOffset);
void fontQueueDepthTest(s32 depthTest);
void xglFontSetAlphaScale(s32 alphaScale);
void fontQueueColorState(s32 mask);
void fontQueueFrameBuffer(unsigned short page, unsigned char psm);
void xglFontDrawBoxBlend(unsigned short *rect, s32 inset, unsigned int colour, unsigned int blendMode);
extern unsigned short movieFramebufferBasePage[];
void rgSingletonIDUpdateSlideIn(s32 spriteRect, RgSingletonSprite *idSprite);
void rgSingletonIDUpdateBob(s32 spriteRect, RgSingletonSprite *idSprite);
void rgSingletonIDUpdateCollapse(s32 spriteRect, RgSingletonSprite *idSprite);

/* Queues the text box of one ID sprite; its rect and alpha come from the slide-in, bob or static path chosen by flags. */
void rgSingletonIDDrawBox(RgSingletonSprite *sprite) {
    unsigned short rect[4];
    f32 alphaScale;
    u32 channelAlphas[2];

    if ((sprite->animationFlags & 0x6) != 0) {
        if ((sprite->animationFlags & 0x40) != 0) {
            alphaScale = sprite->alphaScale * ((sprite->animationProgress * 2.0f) - 1.0f);
            if (alphaScale < 0.0f) {
                return;
            }
            rgSingletonIDUpdateSlideIn(rect, sprite);
        } else {
            alphaScale = sprite->alphaScale * sprite->animationProgress;
            if ((sprite->animationFlags & 0x20) != 0) {
                rgSingletonIDUpdateBob(rect, sprite);
            } else {
                rgSingletonIDUpdateCollapse(rect, sprite);
            }
        }
    } else {
        rgSingletonWriteRect(rect, sprite->coords, 0.0f);
        alphaScale = sprite->alphaScale;
    }
    fontQueueDepthTest(0);
    xglFontSetAlphaScale(128);
    fontQueueFrameBuffer(movieFramebufferBasePage[0], 0);
    channelAlphas[0] = (sprite->fontMask >> 24) * alphaScale;
    channelAlphas[1] = (sprite->boxColour >> 24) * alphaScale;
    fontQueueColorState((sprite->fontMask & 0x00FFFFFF) | (channelAlphas[0] << 24));
    xglFontDrawBoxBlend(rect, 4, (sprite->boxColour & 0x00FFFFFF) | (channelAlphas[1] << 24), 1);
}

f32 rgSingletonWriteRect(s16 *rectOut, f32 *coords, f32 yOffset)
{
  f32 rectTopY;
  rectTopY = coords[1] + yOffset;
  rectOut[0] = 0x6F88;
  rectOut[2] = -0x6F98;
  rectOut[3] = ((((s32) (coords[3] - yOffset)) * 0x10) + 0x71F8);
  rectOut[1] = ((((s32) rectTopY) * 0x10) + 0x71F8);
  return rectTopY;
}

/* kept apart: fontMask and boxColour are s32 here and u32 in RgSingletonSprite; the field types decide the emitted order */
typedef struct RgSingletonSpriteView {
    unsigned char unmodeled_00[0x20];
    f32 coords[4];
    unsigned char unmodeled_30[0xC];
    s32 fontMask;
    s32 boxColour;
} RgSingletonSpriteView;

/* Queues the text box of a view sprite: GS 12.4 screen rect from coords (0x7000/0x7200 origin), then its font and box colours. */
void func_0026F160(RgSingletonSpriteView *sprite) {
    unsigned short rect[4];

    rect[0] = (((s32) sprite->coords[0]) * 0x10) + 0x7000;
    rect[1] = (((s32) sprite->coords[1]) * 0x10) + 0x7200;
    rect[2] = (((s32) sprite->coords[2]) * 0x10) + 0x7000;
    rect[3] = (((s32) sprite->coords[3]) * 0x10) + 0x7200;
    fontQueueDepthTest(0);
    xglFontSetAlphaScale(128);
    fontQueueColorState(sprite->fontMask);
    fontQueueFrameBuffer(movieFramebufferBasePage[0], 0);
    xglFontDrawBoxBlend(rect, 3, sprite->boxColour, 1);
}

/* kept apart: threshold sits at 0x38 here, where RgSingletonSprite has unmodeled_30 and alphaScale; the field types decide the emitted order */
typedef struct RgSingletonBackdropSprite {
    u32 animationFlags;
    unsigned char unmodeled_04[0x1C];
    f32 coords[4];
    unsigned char unmodeled_30[0x8];
    f32 threshold;
    s32 fontMask;
    s32 boxColour;
} RgSingletonBackdropSprite;

extern unsigned short movieBackdropBasePage[];
void singletonPulseFrameWrite(void);
void singletonInsetFrameWrite(void);

/* Queues the backdrop box of an alt sprite unless flags bit 0x40 is set and threshold is below 0.5; flag 0x40 then picks the follow-up callback. */
void func_0026F220(RgSingletonBackdropSprite *sprite) {
    unsigned short rect[4];

    if ((sprite->animationFlags & 0x40) != 0 && sprite->threshold < 0.5f) {
        return;
    }
    rect[0] = (((s32) sprite->coords[0]) * 0x10) + 0x7000;
    rect[1] = (((s32) sprite->coords[1]) * 0x10) + 0x7200;
    rect[2] = (((s32) sprite->coords[2]) * 0x10) + 0x7000;
    rect[3] = (((s32) sprite->coords[3]) * 0x10) + 0x7200;
    fontQueueDepthTest(0);
    xglFontSetAlphaScale(128);
    fontQueueColorState((sprite->fontMask & 0x00FFFFFF) | 0x80000000);
    fontQueueFrameBuffer(movieBackdropBasePage[0], 0);
    xglFontDrawBoxBlend(rect, 3, (sprite->boxColour & 0x00FFFFFF) | 0x80000000, 1);
    if ((sprite->animationFlags & 0x40) == 0) {
        scratchBatchQueueCallback(singletonPulseFrameWrite, sprite);
    } else {
        scratchBatchQueueCallback(singletonInsetFrameWrite, sprite);
    }
}
