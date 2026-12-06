#include "common.h"
#include "shared.h"
#include "main/tu031.h"

extern const DoublewordVector4 lightDebugBoxPointTable;
extern const DoublewordVector4 lightDebugBoxPointB;
extern const DoublewordVector4 lightDebugBoxPointC;
extern const DoublewordVector4 lightDebugBoxPointD;
extern const DoublewordVector4 lightDebugBoxPointE;
/* .rodata of xgl_light_031 (0x00541380..0x00541460): the debug box and directional points, in address order. */
const DoublewordVector4 lightDebugBoxPointTable = {{ 1.0f, 1.0f, 0.0f, 1.0f }};
const DoublewordVector4 lightDebugBoxPointB = {{ 1.0f, -1.0f, 0.0f, 1.0f }};
const DoublewordVector4 lightDebugBoxPointC = {{ -1.0f, -1.0f, 0.0f, 1.0f }};
const DoublewordVector4 lightDebugBoxPointD = {{ -1.0f, 1.0f, 0.0f, 1.0f }};
const DoublewordVector4 lightDebugBoxPointE = {{ 0.0f, 0.0f, -1.0f, 1.0f }};
const DoublewordVector4 lightDebugDirectionalPointTable = {{ 0.0f, 0.0f, 1.0f, 1.0f }};
const DoublewordVector4 D_005413E0 = {{ 0.0f, 0.0f, -1.0f, 1.0f }};
const DoublewordVector4 D_005413F0 = {{ 0.100000001f, 0.0f, -0.300000012f, 1.0f }};
const DoublewordVector4 D_00541400 = {{ -0.100000001f, 0.0f, -0.300000012f, 1.0f }};
const DoublewordVector4 D_00541410 = {{ 0.0f, 1.0f, 0.0f, 1.0f }};
const DoublewordVector4 D_00541420 = {{ 0.0f, -1.0f, 0.0f, 1.0f }};
const DoublewordVector4 D_00541430 = {{ 0.0f, 0.0f, -1.0f, 1.0f }};
const DoublewordVector4 D_00541440 = {{ 0.300000012f, 0.0f, 0.0f, 1.0f }};
const DoublewordVector4 D_00541450 = {{ -0.300000012f, 0.0f, 0.0f, 1.0f }};
void xglMatrixStackUnit(void);
void xglMatrixStackTrans(const Vector4 *vector);
void xglMatrixStackRotX(float angle);
void xglMatrixStackRotY(float angle);
void xglMatrixStackRotZ(float angle);
void xglMatrixStackScale(const Vector4 *vector);
void xglMatrixStackMulVector(Vector4 *destination, const Vector4 *source);

void xglLightPackDebugBox(XglLightKey *key)
{
    int scaled[3];
    DoublewordVector4 debugBoxPointA;
    DoublewordVector4 debugBoxPointB;
    DoublewordVector4 debugBoxPointC;
    DoublewordVector4 debugBoxPointD;
    DoublewordVector4 debugBoxPointE;

    debugBoxPointA = lightDebugBoxPointTable;
    debugBoxPointB = lightDebugBoxPointB;
    debugBoxPointC = lightDebugBoxPointC;
    debugBoxPointD = lightDebugBoxPointD;
    debugBoxPointE = lightDebugBoxPointE;
    xglMatrixStackUnit();
    xglMatrixStackTrans(&key->position);
    xglMatrixStackRotZ(key->rotation.z);
    xglMatrixStackRotY(key->rotation.y);
    xglMatrixStackRotX(key->rotation.x);
    xglMatrixStackScale(&key->extent);
    xglMatrixStackMulVector(&debugBoxPointA.vector, &debugBoxPointA.vector);
    xglMatrixStackMulVector(&debugBoxPointB.vector, &debugBoxPointB.vector);
    xglMatrixStackMulVector(&debugBoxPointC.vector, &debugBoxPointC.vector);
    xglMatrixStackMulVector(&debugBoxPointD.vector, &debugBoxPointD.vector);
    xglMatrixStackMulVector(&debugBoxPointE.vector, &debugBoxPointE.vector);
}

void xglLightPackDebugEmpty(XglLightKey *key) {

}

float tanf(float angle);
float cosf(float angle);
float sinf(float angle);

/* Debug draw of a spot cone: an apex at the light position and an eight-point rim of radius
 * tan(coneAngle / 2) * height, transformed by the light rotation. kept: scaledColor is never read, but its stores change the emitted code. */
void xglLightPackDebugSpot(XglLightKey *key) {
    union {
        int words[3];
        float floats[3];
    } scaledColor;
    Vector4 coneRing[8];
    DoublewordVector4 apex = {{0}};
    float height;
    float radius;
    Vector4 *rimPoint;
    int i;
    int j;

    height = key->extent.z * 0.44f + 0.867f;
    apex.vector.w = 1.0f;
    radius = tanf(key->coneAngle * 0.5f) * height;
    apex.vector.z = -height * 1.2f;
    scaledColor.words[0] = key->color.x * 128.0f * key->intensity;
    scaledColor.words[1] = key->color.y * 128.0f * key->intensity;
    scaledColor.words[2] = key->color.z * 128.0f * key->intensity;
    for (i = 0, rimPoint = coneRing; i < 8; i++, rimPoint++) {
        rimPoint->x = radius * cosf(2.0f * ((float) i / 8.0f * 3.141592f));
        rimPoint->y = radius * sinf(2.0f * ((float) i / 8.0f * 3.141592f));
        rimPoint->z = -height;
        rimPoint->w = 1.0f;
    }
    xglMatrixStackUnit();
    xglMatrixStackTrans(&key->position);
    xglMatrixStackRotZ(key->rotation.z);
    xglMatrixStackRotY(key->rotation.y);
    xglMatrixStackRotX(key->rotation.x);
    xglMatrixStackMulVector(&apex.vector, &apex.vector);
    for (j = 0; j < 8; j++) {
        xglMatrixStackMulVector(&coneRing[j], &coneRing[j]);
    }
}

void xglLightPackDebugMarker(XglLightKey *key)
{
    int scaled[3];
    DoublewordAlignedVector4 copy;

    copy = key->position;
    copy.w = 0.5f;
}


/* Debug draw of a directional light: four points at lightDebugDirectionalPointTable..D_00541400
 * transformed by the light rotation. kept: scaledColor is never read, but its stores change the emitted code. */
void xglLightPackDebugDirectional(XglLightKey *key) {
    int scaledColor[3];
    DoublewordVector4 point0;
    DoublewordVector4 point1;
    DoublewordVector4 point2;
    DoublewordVector4 point3;

    point0.words[0] = lightDebugDirectionalPointTable.words[0];
    point0.words[1] = lightDebugDirectionalPointTable.words[1];
    point1.words[0] = D_005413E0.words[0];
    point1.words[1] = D_005413E0.words[1];
    point2.words[0] = D_005413F0.words[0];
    point2.words[1] = D_005413F0.words[1];
    point3.words[0] = D_00541400.words[0];
    point3.words[1] = D_00541400.words[1];
    scaledColor[0] = key->color.x * 128.0f * key->intensity;
    scaledColor[1] = key->color.y * 128.0f * key->intensity;
    scaledColor[2] = key->color.z * 128.0f * key->intensity;
    xglMatrixStackUnit();
    xglMatrixStackRotZ(key->rotation.z);
    xglMatrixStackRotY(key->rotation.y);
    xglMatrixStackRotX(key->rotation.x);
    xglMatrixStackMulVector(&point0.vector, &point0.vector);
    xglMatrixStackMulVector(&point1.vector, &point1.vector);
    xglMatrixStackMulVector(&point2.vector, &point2.vector);
    xglMatrixStackMulVector(&point3.vector, &point3.vector);
}

void xglLightPackDebugPoint(XglLightKey *key)
{
    int scaled[3];
    DoublewordAlignedVector4 copy;

    copy = key->position;
    copy.w = key->extent.x;
    copy.w = key->extent.y;
}

#include "vu0_macro.h"


/* Debug draw of a spot cone with two base rings: ringA (y = +1) and ringB (y = -1) are the base ring scaled by the
 * extent and transformed; ringC and ringD are a second ring of points at radius 0.707. kept: scaledColor is never read, but its stores change the emitted code. */
void func_00199160(XglLightKey *key) {
    int scaledColor[3];
    Vector4 baseRing[8];
    Vector4 ringA[8];
    Vector4 ringB[8];
    Vector4 ringC[8];
    Vector4 ringD[8];
    Vector4 coneScale;
    DoublewordVector4 point0;
    DoublewordVector4 point1;
    int i;
    Vector4 *baseRingPtr;
    float radius;
    float *baseRingFloats;
    Vector4 *ringAOut;
    Vector4 *ringBOut;
    Vector4 *baseRingEntry;
    Vector4 *ringCOut;
    Vector4 *ringDOut;

    point0 = D_00541410;
    point1 = D_00541420;
    radius = 1.0f;
    point0.vector.y = (1.0f / key->extent.z) * key->extent.y + 1.0f;
    point1.vector.y = -1.0f - (1.0f / key->extent.z) * key->extent.y;
    scaledColor[0] = key->color.x * 128.0f * key->intensity;
    scaledColor[1] = key->color.y * 128.0f * key->intensity;
    scaledColor[2] = key->color.z * 128.0f * key->intensity;
    coneScale.x = key->extent.x;
    coneScale.y = key->extent.z;
    coneScale.z = key->extent.x;
    coneScale.w = 1.0f;
    xglMatrixStackUnit();
    xglMatrixStackTrans(&key->position);
    xglMatrixStackRotZ(key->rotation.z);
    xglMatrixStackRotY(key->rotation.y);
    xglMatrixStackRotX(key->rotation.x);
    xglMatrixStackScale(&coneScale);
    xglMatrixStackMulVector(&point0.vector, &point0.vector);
    xglMatrixStackMulVector(&point1.vector, &point1.vector);
    ringAOut = ringA;
    ringBOut = ringB;
    baseRingPtr = baseRing;
    baseRingFloats = &baseRing[0].y;
    for (i = 0; i < 8; i++) {
        baseRingPtr = baseRing;
        baseRingFloats[i * 4 - 1] = cosf(2.0f * ((float) i / 8.0f * 3.141592f));
        baseRingFloats[i * 4] = 1.0f;
        baseRingFloats[i * 4 + 1] = sinf(2.0f * ((float) i / 8.0f * 3.141592f));
        baseRingFloats[i * 4 + 2] = 1.0f;
        xglMatrixStackMulVector(&ringAOut[i], &baseRingPtr[i]);
        baseRingFloats[i * 4] = -1.0f;
        xglMatrixStackMulVector(&ringBOut[i], &baseRingPtr[i]);
    }
    coneScale.x = key->extent.y;
    coneScale.z = key->extent.y;
    xglMatrixStackUnit();
    xglMatrixStackTrans(&key->position);
    xglMatrixStackRotZ(key->rotation.z);
    xglMatrixStackRotY(key->rotation.y);
    xglMatrixStackRotX(key->rotation.x);
    xglMatrixStackScale(&coneScale);
    baseRingEntry = baseRing;
    ringCOut = ringC;
    ringDOut = ringD;
    for (i = 0; i < 8; i++) {
        baseRingEntry->x = radius * cosf(2.0f * ((float) i / 8.0f * 3.141592f));
        baseRingEntry->y = 1.0f;
        baseRingEntry->z = radius * sinf(2.0f * ((float) i / 8.0f * 3.141592f));
        baseRingEntry->w = 1.0f;
        xglMatrixStackMulVector(&ringA[i], baseRingEntry);
        baseRingEntry->y = -1.0f;
        xglMatrixStackMulVector(&ringB[i], baseRingEntry);
        baseRingEntry++;
        ringDOut->x = ringCOut->x = cosf(2.0f * ((float) i / 8.0f * 3.141592f)) * 0.707f;
        ringCOut->y = (0.707f / key->extent.z) * key->extent.y + 1.0f;
        ringDOut->y = -1.0f - (0.707f / key->extent.z) * key->extent.y;
        ringDOut->z = ringCOut->z = sinf(2.0f * ((float) i / 8.0f * 3.141592f)) * 0.707f;
        ringDOut->w = ringCOut->w = 1.0f;
        xglMatrixStackMulVector(ringCOut, ringCOut);
        xglMatrixStackMulVector(ringDOut, ringDOut);
        ringCOut++;
        ringDOut++;
    }
}

/* Debug draw of three table points (D_00541430..D_00541450) transformed by the light rotation, then
 * point0 minus the zero vector. */
void func_001994F0(XglLightKey *key) {
    int scaledColor[3];
    DoublewordVector4 zero = {{0}};
    DoublewordVector4 point0 = D_00541430;
    DoublewordVector4 point1 = D_00541440;
    DoublewordVector4 point2 = D_00541450;

    scaledColor[0] = key->color.x * 128.0f * key->intensity;
    scaledColor[1] = key->color.y * 128.0f * key->intensity;
    scaledColor[2] = key->color.z * 128.0f * key->intensity;
    xglMatrixStackUnit();
    xglMatrixStackRotZ(key->rotation.z);
    xglMatrixStackRotY(key->rotation.y);
    xglMatrixStackRotX(key->rotation.x);
    xglMatrixStackMulVector(&point0.vector, &point0.vector);
    xglMatrixStackMulVector(&point1.vector, &point1.vector);
    xglMatrixStackMulVector(&point2.vector, &point2.vector);
    scaledColor[0] = key->extent.x * 128.0f;
    scaledColor[1] = key->extent.y * 128.0f;
    scaledColor[2] = key->extent.z * 128.0f;
    Vu0SubVectorXYZ(&point0.vector, &zero.vector, &point0.vector);
}

/* Light pack as the light-packEntry loop reads it: lightEntryCount at 0x30, keyOffset at 0x3C, lightEntryByteOffsets at 0xF0. */
typedef struct XglLightPack {
    u8 unmodeled_00[0x30];
    int lightEntryCount;                 /* 0x30 */
    u8 unmodeled_34[0x8];
    int keyOffset;                  /* 0x3C */
    u8 unmodeled_40[0xB0];
    int lightEntryByteOffsets[1];            /* 0xF0: byte offsets of the entries, relative to the pack */
} XglLightPack;

/* One packEntry of a light pack: its entryType is read at 0x04. */
typedef struct XglLightEntry {
    u8 unmodeled_00[0x4];
    int entryType;                       /* 0x04 */
} XglLightEntry;

/* One of the 16 light slots at xglLightSlotTable: the pack registered in it (0 when free). */
typedef struct XglLightPackSlot {
    XglLightPack *pack;             /* 0x00 */
    u8 unmodeled_04[0xC];
} XglLightPackSlot;

extern XglLightPackSlot xglLightSlotTable[16];
void func_001994F0(XglLightKey *key);
void xglLightPackDebugDirectional(XglLightKey *key);
void xglLightPackDebugPoint(XglLightKey *key);
void xglLightPackDebugSpot(XglLightKey *key);
void func_00199160(XglLightKey *key);
void xglLightPackDebugMarker(XglLightKey *key);

void xglLightPackDebugDrawAll(void)
{
    int lightSlotIndex;
    int lightEntryIndex;
    XglLightKey *key;
    int *lightEntryByteOffsets;
    XglLightEntry *packEntry;

    for (lightSlotIndex = 0; lightSlotIndex < 16; lightSlotIndex++) {
        if (xglLightSlotTable[lightSlotIndex].pack != 0) {
            key = (XglLightKey *)((u8 *)xglLightSlotTable[lightSlotIndex].pack + xglLightSlotTable[lightSlotIndex].pack->keyOffset);
            lightEntryByteOffsets = xglLightSlotTable[lightSlotIndex].pack->lightEntryByteOffsets;
            for (lightEntryIndex = 0; lightEntryIndex < xglLightSlotTable[lightSlotIndex].pack->lightEntryCount; lightEntryIndex++) {
                packEntry = (XglLightEntry *)((u8 *)xglLightSlotTable[lightSlotIndex].pack + lightEntryByteOffsets[lightEntryIndex]);
                switch (packEntry->entryType - 1) {
                case 0:
                    xglLightPackDebugEmpty(key);
                    break;
                case 1:
                    func_001994F0(key);
                    break;
                case 7:
                case 9:
                    xglLightPackDebugDirectional(key);
                    break;
                case 3:
                case 4:
                case 20:
                case 21:
                    xglLightPackDebugBox(key);
                    break;
                case 5:
                case 22:
                    xglLightPackDebugSpot(key);
                    break;
                case 23:
                    func_00199160(key);
                    break;
                case 10:
                case 18:
                    xglLightPackDebugMarker(key);
                    break;
                case 2:
                case 19:
                case 34:
                    xglLightPackDebugPoint(key);
                    break;
                }
                key++;
            }
        }
    }
}
