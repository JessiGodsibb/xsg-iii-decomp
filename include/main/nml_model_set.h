/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_NML_MODEL_SET_H
#define INCLUDE_MAIN_NML_MODEL_SET_H

#include "shared.h"
#include "main/tu045.h"

typedef struct XglPacket XglPacket;

struct PxyBatch;

/* The clip plane table of a draw packet (PxyDrawPacket.planes). */
typedef struct PxyClipPlaneTable {
    PxyVector plane[2];
    PxyVector angle[2];
} PxyClipPlaneTable;

/* The model packet: the 0x370-byte parameter block nmlModelEntry copies from nmlRenderStatus. The scratchpad word at
 * 0x70000010 points at the one being drawn. */
typedef struct PxyDrawPacket {
    u32 renderStatus; /* +0x00 */
    int camera; /* +0x04: camera that owns the model */
    int drawMode; /* +0x08: 1 and 4 cast shadows, 2 draws the circle shadow */
    u8 unk0C[0x14 - 0x0C];
    PxyModelHeader *header; /* +0x14 */
    PxyDrawPartRange *ranges; /* +0x18: [0] opaque, [1] translucent */
    u8 unk1C[0x20 - 0x1C];
    u8 *channelTable; /* +0x20: 0x70-byte record per matrix index, its bone ids from +0x30 */
    PxyPart *parts; /* +0x24 */
    u8 unk28[0x30 - 0x28];
    u8 *matrixTable; /* +0x30 */
    u8 unk34[4];
    u8 *partFlags; /* +0x38: per part (PxyPart.index), one visibility bit per camera */
    u8 *secondPartFlags; /* +0x3c: the model's secondPartFlags, per part; 0xFF where the part draws in its own batch */
    TxyBlock *textureTable; /* +0x40 */
    PxyTableEntry *entries; /* +0x44 */
    u8 unk48[4];
    float alpha; /* +0x4c: transparency of the break-up pieces */
    u8 unk50[4];
    float circleShadowScale; /* +0x54: the model's circleShadowScale */
    u8 unk58[0x60 - 0x58];
    float shadowAlpha; /* +0x60: the model's shadowAlpha */
    union Matrix *boneMatrices; /* +0x64: one per part matrix index */
    u8 unk68[0x70 - 0x68];
    void *geometryFogFactors; /* +0x70: int[4] per matrix index */
    XglLightSet *light; /* +0x74 */
    u8 unk78[0x80 - 0x78];
    float vuConstants3DB[4]; /* +0x80: uploaded to VU1 0x3DB when renderStatus bit 0x80 is set */
    struct PxyShadow *shadow; /* +0x90: the shadow projector */
    int renderLevel; /* +0x94: bit 0x10 sorts the batch first */
    u8 unk98[0xA4 - 0x98];
    float shadowY; /* +0xa4 */
    float (*shadowMatrix)[4]; /* +0xa8: nonzero where the mode 3 pass draws the packet */
    int frameMask; /* +0xac: GS frame write mask */
    u8 unkB0[0xB4 - 0xB0];
    s16 planeCount; /* +0xb4 */
    s16 reflectMode; /* +0xb6: 2 = the pieces move the other way */
    struct PxyClipPlaneTable *planes; /* +0xb8: clip planes */
    u8 unkBC[0xC0 - 0xBC];
    float reflectBlend; /* +0xc0: time factor of the break-up */
    u8 *reflectMask; /* +0xc4: mask of the geometries that break up */
    float reflectScale; /* +0xc8: plane distance scale */
    float reflectExtra; /* +0xcc: push strength */
    float lowerClipHeight; /* +0xd0 */
    /* +0xd4: the model's copy of pxyState +0x3d4 (X2 pxySecondPartMask), one bit per part matrix; parts whose bit
     * is set are drawn outside mode 4 only */
    PxyHideMask *secondPartBitMask;
    float upperClipHeight; /* +0xd8 */
    u8 unkDC[4];
    u8 *partIndexList; /* +0xe0: up to 16 part indices ended by 0xff, 0 when every part may draw */
    u32 flags; /* +0xe4: bit 0 skips the translucent passes, bit 2 draws with the alternate light tables */
    float uniformScale; /* +0xe8: written to the fade alpha quadword */
    u8 unkEC[4];
    Matrix4 localMatrix; /* +0xf0: model to world */
    Matrix worldMatrix; /* +0x130: X2's +0x120 */
    u8 unk170[0x180 - 0x170];
    int cameraMask[4]; /* +0x180: nonzero where a camera draws the model */
    int cameraFog[4]; /* +0x190: per studio camera fog factor, out of 4080 */
    float fogColorR; /* +0x1a0 */
    float fogColorG; /* +0x1a4 */
    float fogColorB; /* +0x1a8 */
    u8 unk1AC[4];
    float vuConstants39C[4]; /* +0x1b0: uploaded to VU1 0x39C when renderStatus bit 0 is set */
    Vector4 center; /* +0x1c0: bounding sphere centre and radius (the shadow position) */
    void (*preDraw)(int camera, int drawPass); /* +0x1d0 */
    u8 unk1D4[0x1E0 - 0x1D4];
    void (*postDraw)(int camera, int drawPass); /* +0x1e0 */
    u8 unk1E4[0x1F0 - 0x1E4];
    float trackValues[20][4]; /* +0x1f0: uploaded to VU1 0x370 when the header has flag 0x4 */
    float bestRecords[4][4]; /* +0x330: uploaded to VU1 0x37C when the header has flag 0x10 */
} PxyDrawPacket;

/* One 8-byte record of the draw entry table: the part and the packet it belongs to. */
typedef struct PxyDrawEntry {
    PxyPart *part;
    PxyDrawPacket *packet;
} PxyDrawEntry;

/* Draw state kept in the EE scratchpad (at SCRATCHPAD_BASE) while the batches are drawn; the draw helpers read the packet
 * (+0x10) and part (+0x1C) from there. */
typedef struct PxyDrawWork {
    PxyDrawEntry *entry; /* +0x00 */
    int i; /* +0x04 */
    u32 batchFlags; /* +0x08 */
    int count; /* +0x0c */
    PxyDrawPacket *packet; /* +0x10 */
    PxyDrawPacket *lastPacket; /* +0x14 */
    int mode; /* +0x18: draw pass mode of func_001A7690 */
    PxyPart *part; /* +0x1c */
    u32 partFlags; /* +0x20 */
    u32 packetFlags; /* +0x24: copy of the packet's renderStatus */
    int unk28; /* +0x28 */
    u8 cameraBit; /* +0x2c: bit of the camera being drawn */
    u8 unk2D[3];
    u32 frameMask; /* +0x30: frame bits masked in addition to the packet's */
    u32 frameBase; /* +0x34 */
    struct PxyBatch *batch; /* +0x38 */
} PxyDrawWork;

#define pxyDrawWork ((PxyDrawWork *) SCRATCHPAD_BASE)

void pxySetDrawCallback(s32 drawCallback);
/* Init of the pxy module (xgl_render.c runs it). */
void nmlModelConstruct(void);
/* Flushes the frame's models. */
void pxyFlush(void);
/* Queues a direct send; bit 0 of key keeps the data in place, key % 12 / 2 is the group, key / 12 the row. */
void nmlModelDirectSendFull(int key, void *packetData, int qwc, int sendFlag, int sendState);
/* The value of a key track (x time, y value) at time. */
float pxyInterpolateKeys(int count, Vector4 *keyframes, float time, float weight);

/* Per studio, nonzero when its camera takes part in drawing. */
extern int pxyCameraEnabled[4];

void pxyEnableFlag8(void);

#endif /* INCLUDE_MAIN_NML_MODEL_SET_H */
