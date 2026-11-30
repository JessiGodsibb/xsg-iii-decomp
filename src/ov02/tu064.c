/*
 * OV02 original TU 64: 0x00a9ba10..0x00a9d888 (16 functions)
 */
#include "common.h"
#include "shared.h"
#include "main/pxy_packet_state.h"

typedef int s32;
typedef long long s64;
/* One GIF A+D entry: the data doubleword first, then the GS register address. The same layout as XglDirectQueueEntry
 * (main/xgl_direct_queue.h), kept as its own type: with that union gsPacketAddAD differs by 6 words. */
typedef struct GifAdPair {
    s64 gsRegisterValue;
    s64 gsRegister;
} GifAdPair;

extern GifAdPair *gGifAdWriteCursor;
/* Open/closed state of the A+D buffer. Declared as an enum: with a plain s32 flag the closing store in
 * gsPacketEnd was scheduled ahead of the queue-count loads (5 rows); the enum's own alias set orders it as
 * the original does. */
typedef enum GifAdBufferState {
    GIF_AD_BUFFER_CLOSED,
    GIF_AD_BUFFER_OPEN
} GifAdBufferState;

extern GifAdBufferState gGifAdBufferReady;
extern const char gGifAdAssertFile[];
extern const char gGifAdAssertMessage[];
void assertFailed(const char *message, const char *file, int line);

extern const char gGifAdPacketOpenAssert[];
extern GifAdPair *gGifAdPacketStart;

void gsPacketBegin(void) {
    if (gGifAdBufferReady != GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdPacketOpenAssert, gGifAdAssertFile, 0x3E);
    }
    gGifAdBufferReady = GIF_AD_BUFFER_OPEN;
    nmlPacketGsInit();
    gGifAdPacketStart = gGifAdWriteCursor = (GifAdPair *) (xglDirectQueueBuffer + xglDirectQueueCount);
}

void gsPacketAddAD(s64 gsRegister, s64 gsRegisterValue) {
    GifAdPair *adPair;

    if (gGifAdBufferReady == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0x48);
    }
    adPair = gGifAdWriteCursor;
    adPair->gsRegister = gsRegister;
    adPair->gsRegisterValue = gsRegisterValue;
    gGifAdWriteCursor += 1;
}

void xglDirectQueueSubmitRef(void);

void gsPacketEnd(void) {
    if (gGifAdBufferReady == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0x52);
    }
    xglDirectQueueCount += ((u32) gGifAdWriteCursor - (u32) gGifAdPacketStart) / sizeof(GifAdPair);
    gGifAdBufferReady = GIF_AD_BUFFER_CLOSED;
    xglDirectQueueSubmitRef();
}

void gsPacketAddAD();

void gsPacketResetContextState(void) {
    if (gGifAdBufferReady == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0x5D);
    }
    gsPacketAddAD(0x3F, 0);
    gsPacketAddAD(0x42, 0x44);
    gsPacketAddAD(8, 5);
    gsPacketAddAD(0x14, 0);
    gsPacketAddAD(0x4E, 0x31000000);
    gsPacketAddAD(0x47, 0x50000);
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", func_00A9BBF0);

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", func_00A9BE10);

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", func_00A9BFE0);

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", func_00A9C190);

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", func_00A9C330);

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", func_00A9C600);

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", func_00A9C918);

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", func_00A9CE98);

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", func_00A9D2E0);

extern const char gGifAdTextureAssert[];
extern unsigned char gGifAdTextureDesc[];
extern unsigned char gGifAdDefaultTextureDesc[];
/* Bytes of the texture descriptor at gGifAdTextureDesc. */
#define GIF_AD_TEXTURE_BYTES 16

void xglPacketTextureTrans(void *textureSet);

void gsPacketSetTexture(void *textureSet) {
    /* The source address is formed at entry: with gGifAdDefaultTextureDesc written in the copy the function differs by 31 words. */
    unsigned char *src = gGifAdDefaultTextureDesc;

    if (textureSet == 0) {
        assertFailed(gGifAdTextureAssert, gGifAdAssertFile, 0x204);
    }
    if (gGifAdBufferReady == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0x205);
    }
    xglPacketTextureTrans(textureSet);
    /* The builtin: plain memcpy is emitted as a call here (14 words differ). */
    __builtin_memcpy(gGifAdTextureDesc, src, GIF_AD_TEXTURE_BYTES);
    gsPacketAddAD(0x3F, 0);
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", func_00A9D5E8);

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", func_00A9D750);
