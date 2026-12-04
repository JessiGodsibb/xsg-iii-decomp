/*
 * Original TU 64 of the battle overlay: 0x00a9ba10..0x00a9d888 (16 functions)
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

extern GifAdPair *gGifAdPacketStart;

/* Texture descriptor, 16 bytes. */
typedef struct GifAdTextureDesc {
    s32 width;
    s32 height;
    s32 psm;
    s32 dbp;
} GifAdTextureDesc;

/* The default texture descriptors (8 of 16 bytes), read by gsPacketSetTexture. */
const GifAdTextureDesc gGifAdDefaultTextureDesc[8] = {
    { 0x400, 0x100, 0x13, 0x10 },
    { 0x40, 0x40, 0, 0 },
    { 0, 0, 0x100, 0x100 },
    { 0, 0, 0, 0 },
    { 0x100, 0x100, 0x10, 0 },
    { 0, 0, 0x100, 0x100 },
    { 0x10, 0, 0, 0 },
    { 0x40, 0x40, 0, 0 },
};

void gsPacketBegin(void) {
    if (gGifAdBufferState != GIF_AD_BUFFER_CLOSED) {
        assertFailed("!s_bPacketOpen", gGifAdAssertFile, 0x3E);
    }
    gGifAdBufferState = GIF_AD_BUFFER_OPEN;
    nmlPacketGsInit();
    gGifAdPacketStart = gGifAdWriteCursor = (GifAdPair *) (xglDirectQueueBuffer + xglDirectQueueCount);
}

/* Assert strings of this file (the asserts pass gGifAdAssertFile as the file name). */
const char gGifAdAssertFile[16] = "ksprite.euc.c";
const char gGifAdAssertMessage[16] = "s_bPacketOpen";
/* Strings read by the asm functions below (with their own labels). */
const char gGifAdAssertTexInfoExpr[16] = "pPrim->pTexInfo";
/* JP: TexInfoを設定する必要があります
 * EN: TexInfo must be set */
const char gGifAdAssertTexInfoMessage[32] = "TexInfo\xa4\xf2\xc0\xdf\xc4\xea\xa4\xb9\xa4\xeb\xc9\xac\xcd\xd7\xa4\xac\xa4\xa2\xa4\xea\xa4\xde\xa4\xb9";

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
    short startX;
    short startY;
    short endX;
    short endY;
    int z;
    unsigned char color[2][4];
} GifLine;

/* Adds a line in screen coordinates, transformed by matrix (or not, for 0).
 * The end points are DoublewordAlignedVector4: declared as plain Vector4 the function differs by 44 words. */
void gsPacketAddLine2D(GifLine *line, Matrix4 matrix) {
    DoublewordAlignedVector4 startPoint = {line->startX, line->startY, 0.0f, 1.0f};
    DoublewordAlignedVector4 endPoint = {line->endX, line->endY, 0.0f, 1.0f};

    if (gGifAdBufferState == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0x72);
    }
    xglMatrixStackUnit();
    if (matrix != 0) {
        xglMatrixStackMul(matrix);
    }
    xglMatrixStackMulVector(&startPoint, &startPoint);
    xglMatrixStackMulVector(&endPoint, &endPoint);
    gsPacketAddAD(GS_PRIM, GS_SET_PRIM(GS_PRIM_LINE, 1, 0, 0, 1, 0, 1, 0, 0));
    gsPacketAddAD(GS_RGBAQ, GS_SET_RGBAQ(line->color[0][0], line->color[0][1], line->color[0][2],
                                         line->color[0][3], 0));
    gsPacketAddAD(GS_XYZ2, GS_SET_XYZ((int) (startPoint.x * GS_SUBPIXEL_SCALE) + GIF_VERTEX_ORIGIN_X,
                                      (int) (startPoint.y * GS_SUBPIXEL_SCALE) + GIF_VERTEX_ORIGIN_Y,
                                      (u64) (float) line->z));
    gsPacketAddAD(GS_RGBAQ, GS_SET_RGBAQ(line->color[1][0], line->color[1][1], line->color[1][2],
                                         line->color[1][3], 0));
    gsPacketAddAD(GS_XYZ2, GS_SET_XYZ((int) (endPoint.x * GS_SUBPIXEL_SCALE) + GIF_VERTEX_ORIGIN_X,
                                      (int) (endPoint.y * GS_SUBPIXEL_SCALE) + GIF_VERTEX_ORIGIN_Y,
                                      (u64) (float) line->z));
}

/* Two-vertex line for the camera path: the positions are Vector4s at 0x00 and 0x10, and the RGBA bytes of the two
 * vertices follow at 0x20 and 0x24. */
typedef struct ClipLine {
    Vector4 position[2];
    unsigned char color[2][4];
} ClipLine;

/* Adds a 3D line through every enabled studio camera, unless an end is clipped.
 * Codegen devices: a loop over the two vertices differs by 98 words, so the pair is written out in order. The screen
 * array is declared before viewMatrix so that the locals land at the original stack offsets. */
void gsPacketAddLine3D(ClipLine *line, Matrix4 matrix) {
    int studio;
    XglCamera *camera;
    ScreenVector4 screen[2];
    Matrix4 viewMatrix;

    if (gGifAdBufferState == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0x89);
    }
    gsPacketAddAD(GS_PRIM, GS_SET_PRIM(GS_PRIM_LINE, 1, 0, 0, 1, 0, 1, 0, 0));
    for (studio = 0; studio < CAMERA_STUDIO_COUNT; studio++) {
        camera = xglStudioSelectGetActiveCamera(studio);
        if (pxyCameraEnabled[studio] == 0 || camera == 0) {
            continue;
        }
        xglMatrixStackUnit();
        xglMatrixStackMul(camera->volume[0].viewMatrix);
        if (matrix != 0) {
            xglMatrixStackMul(matrix);
        }
        xglMatrixStackSave(viewMatrix);
        _CurMatrixSet(&viewMatrix);
        _CurSetViewScaleTrans(&camera->screen.screenScale, &camera->screen.screenOffset);
        if (_CurRotTransPersClipScreen(&screen[0], &line->position[0]) == 0 &&
            _CurRotTransPersClipScreen(&screen[1], &line->position[1]) == 0) {
            gsPacketAddAD(GS_RGBAQ, GS_SET_RGBAQ(line->color[0][0], line->color[0][1], line->color[0][2],
                                                 line->color[0][3], 0));
            gsPacketAddAD(GS_XYZ2, GS_SET_XYZ(screen[0].x, screen[0].y, screen[0].z));
            gsPacketAddAD(GS_RGBAQ, GS_SET_RGBAQ(line->color[1][0], line->color[1][1], line->color[1][2],
                                                 line->color[1][3], 0));
            gsPacketAddAD(GS_XYZ2, GS_SET_XYZ(screen[1].x, screen[1].y, screen[1].z));
        }
    }
}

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
    u32 vertexCount;
    GifVertex *vertices;
} GifVertexList;

/* The DoublewordVector4 union (only its .vector member is accessed) is what matches: with a plain Vector4 return and
 * local, gsPacketAddStrip2D compiles to 112 words instead of 108 (27 differing rows), and a DoublewordAlignedVector4
 * return and local keep 108 words but differ in 42 rows. */
static inline DoublewordVector4 gifVertexPoint(const GifVertex *vertex) {
    DoublewordVector4 point;

    point.vector.x = vertex->x;
    point.vector.y = vertex->y;
    point.vector.z = 0.0f;
    point.vector.w = 1.0f;
    return point;
}

/* Adds a triangle strip in screen coordinates, transformed by matrix (or not, for 0). */
void gsPacketAddStrip2D(GifVertexList *vertexList, Matrix4 matrix) {
    Matrix4 viewMatrix;
    DoublewordVector4 point;
    GifVertex *vertices;
    int i;

    vertices = vertexList->vertices;
    if (gGifAdBufferState == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0xB0);
    }
    xglMatrixStackUnit();
    if (matrix != 0) {
        xglMatrixStackMul(matrix);
    }
    xglMatrixStackSave(viewMatrix);
    gsPacketAddAD(GS_PRIM, GS_SET_PRIM(GS_PRIM_TRIANGLE_STRIP, 1, 0, 0, 1, 0, 1, 0, 0));
    for (i = 0; i < vertexList->vertexCount; i++) {
        point = gifVertexPoint(&vertices[i]);
        xglVectorMulMat(&point.vector, viewMatrix, &point.vector);
        gsPacketAddAD(GS_RGBAQ, GS_SET_RGBAQ(vertices[i].colorR, vertices[i].colorG, vertices[i].colorB,
                                             vertices[i].colorA, 0));
        gsPacketAddAD(GS_XYZ2,
                      GS_SET_XYZ((int) (point.vector.x * GS_SUBPIXEL_SCALE) + GIF_VERTEX_ORIGIN_X,
                                 (int) (point.vector.y * GS_SUBPIXEL_SCALE) + GIF_VERTEX_ORIGIN_Y,
                                 (u64) (float) vertices[i].z));
    }
}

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
    u32 vertexCount;
    ClipVertex *vertices;
} ClipVertexList;

/* Adds a 3D triangle strip through every enabled studio camera; clipped vertices are left out. */
void gsPacketAddStrip3D(ClipVertexList *vertexList, Matrix4 matrix) {
    int studio;
    int j;
    XglCamera *camera;
    Matrix4 viewMatrix;
    ScreenVector4 screen;

    if (gGifAdBufferState == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0xCA);
    }
    for (studio = 0; studio < CAMERA_STUDIO_COUNT; studio++) {
        camera = xglStudioSelectGetActiveCamera(studio);
        if (pxyCameraEnabled[studio] == 0 || camera == 0) {
            continue;
        }
        xglMatrixStackUnit();
        xglMatrixStackMul(camera->volume[0].viewMatrix);
        if (matrix != 0) {
            xglMatrixStackMul(matrix);
        }
        xglMatrixStackSave(viewMatrix);
        _CurMatrixSet(&viewMatrix);
        _CurSetViewScaleTrans(&camera->screen.screenScale, &camera->screen.screenOffset);
        gsPacketAddAD(GS_PRIM, GS_SET_PRIM(GS_PRIM_TRIANGLE_STRIP, 1, 0, 0, 1, 0, 1, 0, 0));
        for (j = 0; j < vertexList->vertexCount; j++) {
            if (_CurRotTransPersClipScreen(&screen, &vertexList->vertices[j].position) == 0) {
                gsPacketAddAD(GS_RGBAQ, GS_SET_RGBAQ(vertexList->vertices[j].colorR, vertexList->vertices[j].colorG,
                                                     vertexList->vertices[j].colorB, vertexList->vertices[j].colorA, 0));
                gsPacketAddAD(GS_XYZ2, GS_SET_XYZ(screen.x, screen.y, screen.z));
            }
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/ksprite", func_00A9C330);

INCLUDE_ASM("asm/nonmatchings/ov02/ksprite", func_00A9C600);

INCLUDE_ASM("asm/nonmatchings/ov02/ksprite", func_00A9C918);

INCLUDE_ASM("asm/nonmatchings/ov02/ksprite", func_00A9CE98);

INCLUDE_ASM("asm/nonmatchings/ov02/ksprite", func_00A9D2E0);

extern GifAdTextureDesc gGifAdTextureDesc;

void xglPacketTextureTrans(void *textureSet);

void gsPacketSetTexture(void *textureSet) {
    /* The source address is formed at entry: with gGifAdDefaultTextureDesc written in the copy the function differs
     * by 31 words. */
    const GifAdTextureDesc *defaultTextureDesc = gGifAdDefaultTextureDesc;

    if (textureSet == 0) {
        assertFailed("pvXTX", gGifAdAssertFile, 0x204);
    }
    if (gGifAdBufferState == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0x205);
    }
    xglPacketTextureTrans(textureSet);
    gGifAdTextureDesc = *defaultTextureDesc;
    gsPacketAddAD(GS_TEXFLUSH, 0);
}

void gsImageUpload(const void *pixelData, s32 dbp, u32 width, s32 height, u32 qwc);

void gsTextureTransfer(const GifAdTextureDesc *textureDesc, const void *pixelData) {
    if (textureDesc == 0) {
        assertFailed("pTexTrans", gGifAdAssertFile, 0x211);
    }
    if (pixelData == 0) {
        assertFailed("pPixel", gGifAdAssertFile, 0x212);
    }
    if (gGifAdBufferState == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0x214);
    }
    /* The plain if / else-if / else chain compiles with the
     * GS_PSMT8 test inverted (11 words); the switch gives the original dispatch order.
     * The divisors are the quadword counts: 1 byte per pixel for PSMT8, 1/2 for PSMT4 and 4 for PSMCT32. */
    switch (textureDesc->psm) {
    case GS_PSMT8:
        gsImageUpload(pixelData, textureDesc->dbp, textureDesc->width, textureDesc->height,
                      textureDesc->width * textureDesc->height / 16);
        break;
    case GS_PSMT4:
        gsImageUpload(pixelData, textureDesc->dbp, textureDesc->width, textureDesc->height,
                      textureDesc->width * textureDesc->height / 32);
        break;
    default:
        gsImageUpload(pixelData, textureDesc->dbp, textureDesc->width, textureDesc->height,
                      textureDesc->width * textureDesc->height / 4);
        break;
    }
    gGifAdTextureDesc = *textureDesc;
}

/* VIF code DIRECT; the low halfword is the quadword count. */
#define VIF_CODE_DIRECT 0x50000000
/* GS buffer block pointer that texture uploads are relative to. */
#define GS_TEXTURE_BASE_BLOCK 0x3800

/* VIF DIRECT packet header: the VIF codes quadword and the GIF tag it sends. */
typedef struct GsDirectHeader {
    u32 vifCode[4];
    u64 gifTag[2];
} GsDirectHeader;

/* The register writes that startPoint a host-to-local image transfer. */
typedef struct GsImageSetupPacket {
    GsDirectHeader directHeader;
    GifAdPair bitbltbuf;
    GifAdPair trxpos;
    GifAdPair trxreg;
    GifAdPair trxdir;
} GsImageSetupPacket;

/* The TEXFLUSH write sent after the image data. */
typedef struct GsTexFlushPacket {
    GsDirectHeader directHeader;
    GifAdPair texflush;
} GsTexFlushPacket;

extern GsImageSetupPacket gGifAdImageSetupPacket;
/* The IMAGE mode GIF tag that precedes the image data. */
extern GsDirectHeader gGifAdImageTagPacket;
extern GsTexFlushPacket gGifAdTexFlushPacket;

XglPacket *xglPacketGetCurrent(void);
void sceVif1PkCnt(XglPacket *packet, unsigned int vertexCount);
void sceVif1PkAddDataN(XglPacket *packet, const void *data, unsigned int count);
void sceVif1PkRef(XglPacket *packet, const void *pixelData, unsigned int qwc, unsigned int code0, unsigned int code1,
                  unsigned int flags);

/* Uploads qwc quadwords of PSMCT32 image data to the texture area of GS memory. */
void gsImageUpload(const void *pixelData, s32 dbp, u32 width, s32 height, u32 qwc) {
    XglPacket *packet;

    packet = xglPacketGetCurrent();
    gGifAdImageSetupPacket.bitbltbuf.gsRegisterValue =
        GS_SET_BITBLTBUF(0, 0, 0, dbp + GS_TEXTURE_BASE_BLOCK, width >> 6, GS_PSMCT32);
    gGifAdImageSetupPacket.trxreg.gsRegisterValue = GS_SET_TRXREG(width, height);
    gGifAdImageTagPacket.gifTag[0] = GIF_SET_TAG(qwc, 0, 0, 0, GIF_FLG_IMAGE, 0);

    sceVif1PkCnt(packet, 0);
    sceVif1PkAddDataN(packet, &gGifAdImageSetupPacket, sizeof(gGifAdImageSetupPacket) / sizeof(u32));
    sceVif1PkRef(packet, &gGifAdImageTagPacket, sizeof(gGifAdImageTagPacket) / 16, 0, 0, 0);
    sceVif1PkRef(packet, pixelData, qwc, 0, qwc | VIF_CODE_DIRECT, 0);
    sceVif1PkRef(packet, &gGifAdTexFlushPacket, sizeof(gGifAdTexFlushPacket) / 16, 0, 0, 0);
}

/* A+D write cursor, packet start and the open/closed state of the A+D buffer (zero until a packet opens). */
GifAdPair *gGifAdWriteCursor = 0;
GifAdPair *gGifAdPacketStart = 0;
/* Texture descriptor of the last texture transfer, copied from the default table. */
GifAdTextureDesc gGifAdTextureDesc = { 0x400, 0x100, 0x13, 1 };
GifAdBufferState gGifAdBufferState = GIF_AD_BUFFER_CLOSED;
/* The image setup packet: VIF codes, GIF tag (4 A+D pairs) and the BITBLTBUF, TRXPOS, TRXREG and TRXDIR writes. */
GsImageSetupPacket gGifAdImageSetupPacket = {
    { { 0, 0, 0, 0x51000005 }, { 0x1000000000000004, 0xE } },
    { 0, 0x50 },
    { 0, 0x51 },
    { 0, 0x52 },
    { 0, 0x53 },
};
/* The IMAGE mode GIF tag that precedes the image data. */
GsDirectHeader gGifAdImageTagPacket = { { 0, 0, 0, 0x50000001 }, { 0, 0 } };
/* The TEXFLUSH write sent after the image data. */
GsTexFlushPacket gGifAdTexFlushPacket = { { { 0, 0, 0, 0x50000002 }, { 0x1000000000008001, 0xE } }, { 0, 0x3F } };
