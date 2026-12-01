#include "common.h"
typedef float f32;
typedef int s32;
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned long u64;
#include "main/njPlane.h"

/* Voice header block: the plane and origin, slot values, the position pair at 0xF0 (x) and 0xF4 (y),
 * the label text and the last slot index. */
typedef struct SeVoiceHeader {
    f32 offsetX; /* 0x00, plane offset */
    f32 offsetY; /* 0x04 */
    u8 unk_08[0x8];
    f32 originX; /* 0x10 */
    f32 originY; /* 0x14 */
    u8 unk_18[0x8];
    NjPlane plane; /* 0x20 */
    u8 unk_A0[0x40];
    s32 slotStride; /* 0xE0 */
    s32 slotBase;   /* 0xE4 */
    u8 unk_E8[0x8];
    f32 x;        /* 0xF0 */
    f32 y;        /* 0xF4 */
    s8 *text;     /* 0xF8 */
    s32 slotLast; /* 0xFC */
} SeVoiceHeader;

void seVoiceHeaderSetPosition(SeVoiceHeader *voiceHeader, f32 x, f32 y) {
    voiceHeader->x = x;
    voiceHeader->y = y;
}



void njPlaneSetOffset(NjPlane *plane, f32 x, f32 y);
void njPlaneSetOrigin(NjPlane *plane, f32 x, f32 y);
void njPlaneSetTintWord(NjPlane *plane, u64 value);

/* Sets the origin Y from slotStride * slotLast + 2 * slotBase, then places the plane at
 * (originX, origin Y) and offset, and calls njPlaneSetTintWord with 0x73221E1D. */
void seVoiceHeaderSetPlane(SeVoiceHeader *voice) {
    NjPlane *plane;
    f32 originY;

    plane = &voice->plane;
    originY = (f32) (voice->slotStride * voice->slotLast + (voice->slotBase << 1));
    voice->originY = originY;
    njPlaneSetOrigin(plane, voice->originX, originY);
    njPlaneSetOffset(plane, voice->offsetX, voice->offsetY);
    njPlaneSetTintWord(plane, 0x73221E1D);
}

typedef struct RowTransform {
    f32 words[4];
} RowTransform;

void njPlaneDrawBoxBlend(NjPlane *plane, s32 a, unsigned int b, s32 c);
void njPlaneTintVectorSetRgba(RowTransform *transform, s32 a, s32 b, s32 c, s32 d);
void xglFontQueueLineScaled(u64 start, u64 end, RowTransform *transform);
void xglFontFreeBuffer(void);
void fontQueueColorState(s32 colour);
s32 xglFontDrawStringScaled(s32 startX, s32 startY, s8 *text, s32 scale);

/* Draws the voice label: one line record per slot through xglFontQueueLineScaled on a fixed
 * row transform, then the text at (x, y) in 1/16 units when text is set. */
void seVoiceHeaderDraw(SeVoiceHeader *voice) {
    union {
        f32 f[8];
        u64 q[4];
    } line;
    RowTransform transform;
    s32 slotNumber;
    s32 count;

    count = voice->slotLast + 1;
    njPlaneDrawBoxBlend(&voice->plane, 0x22, 0x73312A29, 1);
    njPlaneTintVectorSetRgba(&transform, 0x32, 0x37, 0x42, 0x80);
    for (slotNumber = 0; slotNumber < count; slotNumber++) {
        line.f[0] = voice->offsetX + 3.0f;
        line.f[4] = voice->offsetX + voice->originX - 3.0f;
        line.f[5] = voice->offsetY + (f32) voice->slotBase + (f32) (voice->slotStride * slotNumber);
        line.f[1] = line.f[5];
        xglFontQueueLineScaled(line.q[0], line.q[2], &transform);
    }
    if (voice->text == 0) {
        return;
    }
    xglFontFreeBuffer();
    fontQueueColorState(-0x7FA9D1D3);
    xglFontDrawStringScaled((((s32) (voice->offsetX + voice->x) << 4) + 0x6FF8) & 0xFFF8,
                            (((s32) (voice->offsetY + voice->y) << 4) + 0x71F8) & 0xFFF8, voice->text, 0xD);
}
