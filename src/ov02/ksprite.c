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

typedef struct GifAdPrimVertex {
    s16 x;
    s16 y;
    s16 s;
    s16 t;
    s32 z;
    u8 color[4];
} GifAdPrimVertex;

typedef struct GifAdTexInfo {
    s32 originX;
    s32 originY;
    s32 unk08[3];
    s32 bufferBase;
} GifAdTexInfo;

typedef struct GifAdPrim {
    u32 vertexCount;
    GifAdPrimVertex *vertices;
    GifAdTexInfo *texInfo;
} GifAdPrim;

s32 xglPacketCeilLogTwo(s32 value);
s64 __fixunssfdi(f32 value);
extern GifAdTextureDesc gGifAdTextureDesc;

/* The point of one vertex: the vector view of the union is what the matrix multiply reads. */
/* Returns the vertex position as a homogeneous point: x and y from the vertex, z 0 and w 1. */
static inline DoublewordVector4 gifAdPrimPoint(const GifAdPrimVertex *vertex) {
    DoublewordVector4 point;

    point.vector.x = vertex->x;
    point.vector.y = vertex->y;
    point.vector.z = 0.0f;
    point.vector.w = 1.0f;
    return point;
}

/* Draws a textured GIF A+D primitive: the vertices are transformed by matrix and the camera-free unit matrix stack,
 * then written as RGBAQ, UV and XYZ2 entries after a TEX0 setup. */
void gifAdDrawPrim(GifAdPrim *prim, Matrix4 matrix) {
    Matrix4 savedMatrix;
    DoublewordVector4 vertexPoint;
    GifAdPrimVertex *vertex;
    GifAdTexInfo *tex;
    GifAdTextureDesc *textureDesc;
    s64 xyPacked;
    u32 vertexIndex;

    if (prim->texInfo == 0) {
        assertFailedWithFormat(gGifAdAssertTexInfoExpr, gGifAdAssertFile, 0xEC, gGifAdAssertTexInfoMessage);
    }
    if (gGifAdBufferState == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0xED);
    }
    tex = prim->texInfo;
    textureDesc = &gGifAdTextureDesc;
    vertex = prim->vertices;
    xglMatrixStackUnit();
    if (matrix != 0) {
        xglMatrixStackMul(matrix);
    }
    xglMatrixStackSave(savedMatrix);
    gsPacketAddAD(GS_PRIM, 0x15C);

    gsPacketAddAD(GS_TEX0_1,
                  GS_SET_TEX0(0x3800, textureDesc->width / 64, (u32) textureDesc->psm, xglPacketCeilLogTwo(textureDesc->width),
                              xglPacketCeilLogTwo(textureDesc->height), 1, 0, tex->bufferBase + 0x3800, 0, 0, 0, 1));

    vertexIndex = 0;
    while (vertexIndex < prim->vertexCount) {
        {
            vertexIndex++;
            vertexPoint = gifAdPrimPoint(vertex);
            xglVectorMulMat(&vertexPoint.vector, savedMatrix, &vertexPoint.vector);
            gsPacketAddAD(GS_RGBAQ, GS_SET_RGBAQ(vertex->color[0], vertex->color[1], vertex->color[2], vertex->color[3], 0));
            gsPacketAddAD(3, __fixunssfdi(((f32) (tex->originX + vertex->s) + 0.5f) * 16.0f) |
                                 (__fixunssfdi(((f32) (tex->originY + vertex->t) + 0.5f) * 16.0f) << 16));
            xyPacked = (s64) ((s32) (vertexPoint.vector.x * 16.0f) + 0x7000) |
                       ((s64) ((s32) (vertexPoint.vector.y * 16.0f) + 0x7200) << 16);
            gsPacketAddAD(GS_XYZ2, xyPacked | ((s64) __fixunssfdi((f32) vertex->z) << 32));
            vertex++;
        }
    }
}

typedef struct GifAdCameraVertex {
    Vector4 position;
    s16 s;
    s16 t;
    u8 color[4];
    u8 unk18[8];
} GifAdCameraVertex;

typedef struct GifAdTexCoord {
    f32 x;
    f32 y;
    volatile s32 z;
    volatile f32 w;
} GifAdTexCoord;

/* Draws a textured primitive once per enabled studioIndex camera: the vertices are transformed by that camera's view and
 * screen scale, and each vertex is written as RGBAQ, ST and XYZ2 entries. */
void gifAdDrawCameraPrim(GifAdPrim *prim, Matrix4 matrix) {
    Matrix4 savedMatrix;
    ScreenVector4 screen;
    GifAdTexCoord texCoord;
    GifAdCameraVertex *vertex;
    GifAdTextureDesc *textureDesc;
    GifAdTexInfo *tex;
    XglCamera *camera;
    u32 vertexIndex;
    int studioIndex;

    if (prim->texInfo == 0) {
        assertFailedWithFormat(gGifAdAssertTexInfoExpr, gGifAdAssertFile, 0x115, gGifAdAssertTexInfoMessage);
    }
    if (gGifAdBufferState == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0x116);
    }
    tex = prim->texInfo;
    textureDesc = &gGifAdTextureDesc;
    for (studioIndex = 0; studioIndex < CAMERA_STUDIO_COUNT; studioIndex++) {
        camera = xglStudioSelectGetActiveCamera(studioIndex);
        if (pxyCameraEnabled[studioIndex] == 0 || camera == 0) {
            continue;
        }
        xglMatrixStackUnit();
        xglMatrixStackMul(camera->volume[0].viewMatrix);
        if (matrix != 0) {
            xglMatrixStackMul(matrix);
        }
        xglMatrixStackSave(savedMatrix);
        vertexIndex = 0;
        _CurMatrixSet(&savedMatrix);
        _CurSetViewScaleTrans(&camera->screen.screenScale, &camera->screen.screenOffset);
        gsPacketAddAD(GS_PRIM, 0x5C);
        gsPacketAddAD(GS_TEX0_1,
                      GS_SET_TEX0(0x3800, textureDesc->width / 64, (u32) textureDesc->psm, xglPacketCeilLogTwo(textureDesc->width),
                                  xglPacketCeilLogTwo(textureDesc->height), 1, 0, tex->bufferBase + 0x3800, 0, 0, 0,
                                  1));

        vertex = (GifAdCameraVertex *) prim->vertices;
        if (prim->vertexCount != 0) {
            do {
                GifAdCameraVertex *cameraPoint = &((GifAdCameraVertex *) prim->vertices)[vertexIndex];
                s16 texS = vertex->s;
                s16 texT = vertex->t;
                vertexIndex++;
                texCoord.x = (f32) (tex->originX + texS) / (f32) textureDesc->width;
                texCoord.y = (f32) (tex->originY + texT) / (f32) textureDesc->height;
                texCoord.z = 0;
                texCoord.w = 1.0f;
                if (_CurRotTransPersClipScreen(&screen, &cameraPoint->position) == 0) {
                    texCoord.x *= screen.w;
                    texCoord.y *= screen.w;
                    gsPacketAddAD(GS_RGBAQ, GS_SET_RGBAQ(vertex->color[0], vertex->color[1], vertex->color[2],
                                                         vertex->color[3], *(int *) &screen.w));
                    gsPacketAddAD(GS_ST, GS_SET_ST(*(int *) &texCoord.x, *(int *) &texCoord.y));
                    gsPacketAddAD(GS_XYZ2, GS_SET_XYZ(screen.x, screen.y, screen.z));
                }
                vertex++;
            } while (vertexIndex < prim->vertexCount);
        }
    }
}

typedef struct GifAdQuadPrim {
    s16 x;
    s16 y;
    s16 width;
    s16 height;
    s16 u;
    s16 v;
    s16 uWidth;
    s16 vHeight;
    s32 z;
    u8 color[4];
    GifAdTexInfo *texInfo;
} GifAdQuadPrim;

/* Draws a textured GIF A+D quad primitive from its rectangle and texture coordinates, transforming the four corners
 * by matrix when it is given. */
void gifAdDrawQuadPrim(GifAdQuadPrim *prim, Matrix4 matrix) {
    union DoublewordVector4 corners[4];
    GifAdTexInfo *tex;
    GifAdTextureDesc *textureDesc;
    u32 texLeft;
    u32 texTop;
    u32 texRight;
    u32 texBottom;
    s32 quadLeft;
    s32 quadTop;
    s32 quadRight;
    s32 quadBottom;

    if (prim->texInfo == 0) {
        assertFailedWithFormat(gGifAdAssertTexInfoExpr, gGifAdAssertFile, 0x14D, gGifAdAssertTexInfoMessage);
    }
    if (gGifAdBufferState == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0x14E);
    }
    tex = prim->texInfo;
    textureDesc = &gGifAdTextureDesc;
    quadLeft = prim->x;
    quadTop = prim->y;
    quadRight = quadLeft + prim->width;
    quadBottom = quadTop + prim->height;
    texLeft = (u32) (((f32) (tex->originX + prim->u) + 0.5f) * 16.0f);
    texTop = (u32) (((f32) (tex->originY + prim->v) + 0.5f) * 16.0f);
    texRight = (u32) (((f32) (tex->originX + prim->u + prim->uWidth) + 0.5f) * 16.0f);
    texBottom = (u32) (((f32) (tex->originY + prim->v + prim->vHeight) + 0.5f) * 16.0f);
    corners[0] = (union DoublewordVector4){{(f32) quadLeft, (f32) quadTop, 0.0f, 1.0f}};
    corners[1] = (union DoublewordVector4){{(f32) quadRight, (f32) quadTop, 0.0f, 1.0f}};
    corners[2] = (union DoublewordVector4){{(f32) quadLeft, (f32) quadBottom, 0.0f, 1.0f}};
    corners[3] = (union DoublewordVector4){{(f32) quadRight, (f32) quadBottom, 0.0f, 1.0f}};
    if (matrix != 0) {
        xglVectorMulMat(&corners[0].vector, matrix, &corners[0].vector);
        xglVectorMulMat(&corners[1].vector, matrix, &corners[1].vector);
        xglVectorMulMat(&corners[2].vector, matrix, &corners[2].vector);
        xglVectorMulMat(&corners[3].vector, matrix, &corners[3].vector);
    }
    gsPacketAddAD(GS_PRIM, 0x15C);
    gsPacketAddAD(GS_RGBAQ, GS_SET_RGBAQ(prim->color[0], prim->color[1], prim->color[2], prim->color[3], 0));
    gsPacketAddAD(GS_TEX0_1,
                  GS_SET_TEX0(0x3800, textureDesc->width / 64, (u32) textureDesc->psm, xglPacketCeilLogTwo(textureDesc->width),
                              xglPacketCeilLogTwo(textureDesc->height), 1, 0, tex->bufferBase + 0x3800, 0, 0, 0, 1));

    gsPacketAddAD(3, texLeft | ((s64) texTop << 16));
    {
        s64 xyPacked = (s64) ((s32) (corners[0].vector.x * 16.0f) + 0x7000) |
                       ((s64) ((s32) (corners[0].vector.y * 16.0f) + 0x7200) << 16);
        gsPacketAddAD(GS_XYZ2, xyPacked | ((s64) __fixunssfdi((f32) prim->z) << 32));
    }
    gsPacketAddAD(3, texRight | ((s64) texTop << 16));
    {
        s64 xyPacked = (s64) ((s32) (corners[1].vector.x * 16.0f) + 0x7000) |
                       ((s64) ((s32) (corners[1].vector.y * 16.0f) + 0x7200) << 16);
        gsPacketAddAD(GS_XYZ2, xyPacked | ((s64) __fixunssfdi((f32) prim->z) << 32));
    }
    gsPacketAddAD(3, texLeft | ((s64) texBottom << 16));
    {
        s64 xyPacked = (s64) ((s32) (corners[2].vector.x * 16.0f) + 0x7000) |
                       ((s64) ((s32) (corners[2].vector.y * 16.0f) + 0x7200) << 16);
        gsPacketAddAD(GS_XYZ2, xyPacked | ((s64) __fixunssfdi((f32) prim->z) << 32));
    }
    gsPacketAddAD(3, texRight | ((s64) texBottom << 16));
    {
        s64 xyPacked = (s64) ((s32) (corners[3].vector.x * 16.0f) + 0x7000) |
                       ((s64) ((s32) (corners[3].vector.y * 16.0f) + 0x7200) << 16);
        gsPacketAddAD(GS_XYZ2, xyPacked | ((s64) __fixunssfdi((f32) prim->z) << 32));
    }
}

typedef struct GifAdRectPrim {
    float left;
    float top;
    float right;
    float bottom;
    s16 offsetX;
    s16 offsetY;
    s16 extentX;
    s16 extentY;
    u8 color[4];
    GifAdTexInfo *texInfo;
} GifAdRectPrim;

typedef struct SpriteQuad {
    DoublewordAlignedVector4 vertex[4];
} SpriteQuad;

typedef struct GifQuadCorners98 {
    union DoublewordVector4 topLeft;
    union DoublewordVector4 topRight;
    union DoublewordVector4 bottomLeft;
    union DoublewordVector4 bottomRight;
} GifQuadCorners98;

/* Draws a textured GIF A+D rectangle primitive: the four corners are the rectangle, transformed by the camera view and
 * screen scale of each enabled studioIndex camera, with texture coordinates from the texture size and the offsets. */
void gifAdDrawRectPrim(GifAdRectPrim *prim, Matrix4 matrix) {
    SpriteQuad uvQuad;
    GifQuadCorners98 corners;
    f32 texLeft;
    f32 texRight;
    f32 texBottom;
    f32 texTop;
    f32 texHeight;
    f32 texWidth;
    GifAdTexInfo *tex;
    GifAdTextureDesc *textureDesc;
    XglCamera *camera;
    int studioIndex;
    int cornerIndex;

    if (prim->texInfo == 0) {
        assertFailedWithFormat(gGifAdAssertTexInfoExpr, gGifAdAssertFile, 0x189, gGifAdAssertTexInfoMessage);
    }
    if (gGifAdBufferState == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0x18A);
    }
    tex = prim->texInfo;
    textureDesc = &gGifAdTextureDesc;
    {
        /* kept: the alias-0 union read of originX decides the local allocation. */
        typedef union GifAdTexCoord {
            s32 value;
        } GifAdTexCoord;
        s32 offsetX = prim->offsetX;
        s32 offsetY = prim->offsetY;
        texWidth = (f32) textureDesc->width;
        texHeight = (f32) textureDesc->height;
        texLeft = (f32) (((GifAdTexCoord *) &tex->originX)->value + offsetX) / texWidth;
        texRight = (f32) (((GifAdTexCoord *) &tex->originX)->value + offsetX + prim->extentX) / texWidth;
        texTop = (f32) (tex->originY + offsetY) / texHeight;
        texBottom = (f32) (tex->originY + offsetY + prim->extentY) / texHeight;
    }
    *(union DoublewordVector4 *) &uvQuad.vertex[0] = (union DoublewordVector4){{texLeft, texTop, 0.0f, 1.0f}};
    *(union DoublewordVector4 *) &uvQuad.vertex[1] = (union DoublewordVector4){{texRight, texTop, 0.0f, 1.0f}};
    *(union DoublewordVector4 *) &uvQuad.vertex[2] = (union DoublewordVector4){{texLeft, texBottom, 0.0f, 1.0f}};
    *(union DoublewordVector4 *) &uvQuad.vertex[3] = (union DoublewordVector4){{texRight, texBottom, 0.0f, 1.0f}};
    corners = (GifQuadCorners98){{{prim->left, prim->top, 0.0f, 1.0f}},
                                 {{prim->right, prim->top, 0.0f, 1.0f}},
                                 {{prim->left, prim->bottom, 0.0f, 1.0f}},
                                 {{prim->right, prim->bottom, 0.0f, 1.0f}}};
    for (studioIndex = 0; studioIndex < CAMERA_STUDIO_COUNT; studioIndex++) {
        /* kept: unused, but its stack slots decide the frame layout. */
        DoublewordAlignedVector4 spare[4];
        ScreenVector4 screen;
        Vector4 screenTexCoord;
        camera = xglStudioSelectGetActiveCamera(studioIndex);
        if (pxyCameraEnabled[studioIndex] == 0 || camera == 0) {
            continue;
        }
        if (matrix != 0) {
            xglVectorMulMat(&corners.topLeft.vector, matrix, &corners.topLeft.vector);
            xglVectorMulMat(&corners.topRight.vector, matrix, &corners.topRight.vector);
            xglVectorMulMat(&corners.bottomLeft.vector, matrix, &corners.bottomLeft.vector);
            xglVectorMulMat(&corners.bottomRight.vector, matrix, &corners.bottomRight.vector);
        }
        _CurMatrixSet(&camera->volume[0].viewMatrix);
        _CurSetViewScaleTrans(&camera->screen.screenScale, &camera->screen.screenOffset);
        gsPacketAddAD(GS_PRIM, 0x5C);
        gsPacketAddAD(GS_TEX0_1,
                      GS_SET_TEX0(0x3800, textureDesc->width / 64, (u32) textureDesc->psm, xglPacketCeilLogTwo(textureDesc->width),
                                  xglPacketCeilLogTwo(textureDesc->height), 1, 0, tex->bufferBase + 0x3800, 0, 0, 0,
                                  1));
        for (cornerIndex = 0; cornerIndex < 4; cornerIndex++) {
            if (_CurRotTransPersClipScreen(&screen, &(&corners.topLeft)[cornerIndex].vector) == 0) {
                screenTexCoord.x = uvQuad.vertex[cornerIndex].x * screen.w;
                screenTexCoord.y = uvQuad.vertex[cornerIndex].y * screen.w;
                gsPacketAddAD(GS_RGBAQ, GS_SET_RGBAQ(prim->color[0], prim->color[1], prim->color[2],
                                                     prim->color[3], *(int *) &screen.w));
                gsPacketAddAD(GS_ST, GS_SET_ST(*(int *) &screenTexCoord.x, *(int *) &screenTexCoord.y));
                gsPacketAddAD(GS_XYZ2, GS_SET_XYZ(screen.x, screen.y, screen.z));
            }
        }
    }
}

typedef struct GifQuad {
    float x0;
    float y0;
    float x1;
    float y1;
    unsigned char color[4];
} GifQuad;

/* Four quad corners stored as separate DoublewordVector4 fields rather than an array: each union-typed field
 * emits the two store_constructor clobbers (without the extra array-level clobber) needed for the original's
 * sched1 order and early ld batching. */
typedef struct GifQuadCorners {
    DoublewordVector4 topLeft;
    DoublewordVector4 topRight;
    DoublewordVector4 bottomLeft;
    DoublewordVector4 bottomRight;
} GifQuadCorners;

/* The Q word of a projected screenPoint: the w word is read as the raw GS bits (a float conversion adds __fixunssfdi). */
static inline s32 gifScreenQ(const ScreenVector4 *screenPoint) {
    union {
        float f;
        s32 i;
    } bits;

    bits.f = screenPoint->w;
    return bits.i;
}

/* Adds a screen quad through every enabled studio camera: the four corners (x0, y0) (x1, y0) (x0, y1) (x1, y1) are
 * transformed by matrix (or not, for 0) and each corner that survives clipping adds its RGBA and XYZ. */
void gifAdDrawScreenQuad(GifQuad *quad, Matrix4 matrix) {
    GifQuadCorners corners;
    XglCamera *camera;
    int studio;
    int cornerIndex;

    if (gGifAdBufferState == GIF_AD_BUFFER_CLOSED) {
        assertFailed(gGifAdAssertMessage, gGifAdAssertFile, 0x1D2);
    }
    corners = (GifQuadCorners){{{quad->x0, quad->y0, 0.0f, 1.0f}},
                               {{quad->x1, quad->y0, 0.0f, 1.0f}},
                               {{quad->x0, quad->y1, 0.0f, 1.0f}},
                               {{quad->x1, quad->y1, 0.0f, 1.0f}}};
    for (studio = 0; studio < CAMERA_STUDIO_COUNT; studio++) {
        /* kept: unused, but its stack slots decide the frame layout. */
        DoublewordAlignedVector4 spare[4];
        ScreenVector4 screen;
        camera = xglStudioSelectGetActiveCamera(studio);
        if (pxyCameraEnabled[studio] == 0 || camera == 0) {
            continue;
        }
        if (matrix != 0) {
            xglVectorMulMat(&corners.topLeft.vector, matrix, &corners.topLeft.vector);
            xglVectorMulMat(&corners.topRight.vector, matrix, &corners.topRight.vector);
            xglVectorMulMat(&corners.bottomLeft.vector, matrix, &corners.bottomLeft.vector);
            xglVectorMulMat(&corners.bottomRight.vector, matrix, &corners.bottomRight.vector);
        }
        _CurMatrixSet(camera->volume[0].viewMatrix);
        _CurSetViewScaleTrans(&camera->screen.screenScale, &camera->screen.screenOffset);
        gsPacketAddAD(GS_PRIM, GS_SET_PRIM(GS_PRIM_TRIANGLE_STRIP, 1, 0, 0, 1, 0, 0, 0, 0));
        for (cornerIndex = 0; cornerIndex < 4; cornerIndex++) {
            if (_CurRotTransPersClipScreen(&screen, &(&corners.topLeft)[cornerIndex].vector) == 0) {
                gsPacketAddAD(GS_RGBAQ, GS_SET_RGBAQ(quad->color[0], quad->color[1], quad->color[2],
                                                     quad->color[3], gifScreenQ(&screen)));
                gsPacketAddAD(GS_XYZ2, GS_SET_XYZ(screen.x, screen.y, screen.z));
            }
        }
    }
}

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
