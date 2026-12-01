/*
 * OV02 original TU 64: 0x00a9ba10..0x00a9d888 (16 functions)
 */
#include "common.h"
#include "shared.h"
#include "gs.h"
#include "main/Packet.h"
#include "main/pxy_packet_state.h"
#include "main/assert_fail.h"
#include "main/cur_matrix_asm.h"
#include "main/xgl_matrix_stack.h"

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

extern GifAdBufferState gGifAdBufferState;
extern const char gGifAdAssertFile[];
extern const char gGifAdAssertMessage[];

extern const char gGifAdPacketOpenAssert[];
extern GifAdPair *gGifAdPacketStart;

void gsPacketBegin(void) {
    if (gGifAdBufferState != GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdPacketOpenAssert, gGifAdAssertFile, 0x3E);
    }
    gGifAdBufferState = GIF_AD_BUFFER_OPEN;
    nmlPacketGsInit();
    gGifAdPacketStart = gGifAdWriteCursor = (GifAdPair *) (xglDirectQueueBuffer + xglDirectQueueCount);
}

void gsPacketAddAD(s64 gsRegister, s64 gsRegisterValue) {
    GifAdPair *adPair;

    if (gGifAdBufferState == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0x48);
    }
    adPair = gGifAdWriteCursor;
    adPair->gsRegister = gsRegister;
    adPair->gsRegisterValue = gsRegisterValue;
    gGifAdWriteCursor += 1;
}

void xglDirectQueueSubmitRef(void);

void gsPacketEnd(void) {
    if (gGifAdBufferState == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0x52);
    }
    xglDirectQueueCount += ((u32) gGifAdWriteCursor - (u32) gGifAdPacketStart) / sizeof(GifAdPair);
    gGifAdBufferState = GIF_AD_BUFFER_CLOSED;
    xglDirectQueueSubmitRef();
}

void gsPacketResetContextState(void) {
    if (gGifAdBufferState == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0x5D);
    }
    gsPacketAddAD(GS_TEXFLUSH, 0);
    gsPacketAddAD(GS_ALPHA_1, GS_SET_ALPHA(0, 1, 0, 1, 0));
    gsPacketAddAD(GS_CLAMP_1, GS_SET_CLAMP(GS_CLAMP, GS_CLAMP, 0, 0, 0, 0));
    gsPacketAddAD(GS_TEX1_1, 0);
    gsPacketAddAD(GS_ZBUF_1, GS_SET_ZBUF(0, GS_PSMZ24, 0));
    gsPacketAddAD(GS_TEST_1, GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, GS_ZTST_GEQUAL));
}

/* GS drawing coordinates are 12.4 fixed point; the vertex origin sits at (1792, 1824). */
#define GS_SUBPIXEL_SCALE 16.0f
#define GIF_VERTEX_ORIGIN_X 0x7000
#define GIF_VERTEX_ORIGIN_Y 0x7200
/* The studios whose cameras the 3D primitives are drawn through. */
#define CAMERA_STUDIO_COUNT 4

/* Screen-space line: integer end points, one depth, and the RGBA bytes of the two end points. */
typedef struct GifLine {
    short x0;
    short y0;
    short x1;
    short y1;
    int z;
    unsigned char color[2][4];
} GifLine;

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", gsPacketAddLine2D);

/* Two-vertex line for the camera path: the positions are Vector4s at 0x00 and 0x10, and the RGBA bytes of the two
 * vertices follow at 0x20 and 0x24. */
typedef struct ClipLine {
    Vector4 position[2];
    unsigned char color[2][4];
} ClipLine;

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", gsPacketAddLine3D);

/* One integer vertex with its RGBA bytes. */
typedef struct GifVertex {
    short x;
    short y;
    int z;
    unsigned char colorR;
    unsigned char colorG;
    unsigned char colorB;
    unsigned char colorA;
} GifVertex;

typedef struct GifVertexList {
    u32 count;
    GifVertex *vertices;
} GifVertexList;

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", gsPacketAddStrip2D);

/* One clip vertex: the position, the RGBA bytes read by the packet loop, and the unused tail. */
typedef struct ClipVertex {
    Vector4 position;
    unsigned char colorR;
    unsigned char colorG;
    unsigned char colorB;
    unsigned char colorA;
    unsigned char unmodeled_14[0xC];
} ClipVertex;

typedef struct ClipVertexList {
    u32 count;
    ClipVertex *vertices;
} ClipVertexList;

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", gsPacketAddStrip3D);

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
    if (gGifAdBufferState == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0x205);
    }
    xglPacketTextureTrans(textureSet);
    /* The builtin: plain memcpy is emitted as a call here (14 words differ). */
    __builtin_memcpy(gGifAdTextureDesc, src, GIF_AD_TEXTURE_BYTES);
    gsPacketAddAD(GS_TEXFLUSH, 0);
}

/* Texture descriptor, 16 bytes: the copy into gGifAdTextureDesc is the whole struct. */
typedef struct GifAdTextureDesc {
    s32 width;
    s32 height;
    s32 psm;
    s32 dbp;
} GifAdTextureDesc;

extern const char gGifAdTexTransAssert[];
extern const char gGifAdPixelAssert[];
void gsImageUpload(const void *data, s32 dbp, u32 width, s32 height, u32 qwc);

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", gsTextureTransfer);

/* VIF code DIRECT; the low halfword is the quadword count. */
#define VIF_CODE_DIRECT 0x50000000
/* GS buffer block pointer that texture uploads are relative to. */
#define GS_TEXTURE_BASE_BLOCK 0x3800

/* VIF DIRECT packet header: the VIF codes quadword and the GIF tag it sends. */
typedef struct GsDirectHeader {
    u32 vifCode[4];
    u64 gifTag[2];
} GsDirectHeader;

/* The register writes that start a host-to-local image transfer. */
typedef struct GsImageSetupPacket {
    GsDirectHeader header;
    GifAdPair bitbltbuf;
    GifAdPair trxpos;
    GifAdPair trxreg;
    GifAdPair trxdir;
} GsImageSetupPacket;

/* The TEXFLUSH write sent after the image data. */
typedef struct GsTexFlushPacket {
    GsDirectHeader header;
    GifAdPair texflush;
} GsTexFlushPacket;

extern GsImageSetupPacket gGifAdImageSetupPacket;
/* The IMAGE mode GIF tag that precedes the image data. */
extern GsDirectHeader gGifAdImageTagPacket;
extern GsTexFlushPacket gGifAdTexFlushPacket;

XglPacket *xglPacketGetCurrent(void);
void sceVif1PkCnt(XglPacket *packet, unsigned int count);
void sceVif1PkAddDataN(XglPacket *packet, const void *data, unsigned int count);
void sceVif1PkRef(XglPacket *packet, const void *data, unsigned int qwc, unsigned int code0, unsigned int code1,
                  unsigned int flags);

INCLUDE_ASM("asm/nonmatchings/ov02/tu064", gsImageUpload);
