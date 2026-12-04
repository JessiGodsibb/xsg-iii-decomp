#include "common.h"
typedef int s32;
typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
#include "main/tu007.h"
#include "main/tu367.h"

/* Slides planeGroup->y toward labelY by scale, from whichever side it starts; on arrival it snaps to labelY and
 * stops (scale 0). Returns 1 once it has arrived. */
s32 planeGroupSlideToLabelY(PlaneGroup *planeGroup) {
    s32 arrived = 0;

    if (0.0f < planeGroup->scale) {
        f32 labelY = planeGroup->labelY;

        if (planeGroup->y < labelY) {
            planeGroup->y += planeGroup->scale;
        } else {
            planeGroup->y = labelY;
            planeGroup->scale = 0.0f;
            arrived = 1;
        }
    } else {
        f32 labelY = planeGroup->labelY;

        if (labelY < planeGroup->y) {
            planeGroup->y += planeGroup->scale;
        } else {
            planeGroup->y = labelY;
            planeGroup->scale = 0.0f;
            arrived = 1;
        }
    }
    return arrived;
}

void *memset(void *dest, int value, unsigned int count);
extern void xglCdFileRequestClear(s32 *request);
extern s32 xglCdReadRecordPrepare(s32 *request);
extern void xglCdWaitQueueDrain(s32 a, s32 b, s32 c);
extern s32 memPoolAlloc(s32 size);
extern void memPoolFree(s32 block);
extern void xglJpegDecode(s32 *request);

/* Reads CD record cdRecordId into a 0x6E72-byte pool jpegBuffer and JPEG-decodes it into decodeDestination. Returns the read
 * result, or 0 when the pool allocation, the decodeDestination or the record read fails. */
s32 xglJpegLoadRecord(s32 decodeDestination, s32 cdRecordId) {
    s32 jpegRequestWords[40];
    s32 jpegBuffer;
    s32 cdPrepareResult;

    jpegBuffer = memPoolAlloc(0x6E72);
    if (jpegBuffer == 0) {
        memPoolFree(0);
        return 0;
    }
    if (decodeDestination == 0) {
        memPoolFree(jpegBuffer);
        return 0;
    }
    xglCdFileRequestClear(&jpegRequestWords[8]);
    jpegRequestWords[9] = cdRecordId;
    jpegRequestWords[10] = jpegBuffer;
    jpegRequestWords[11] = 0;
    jpegRequestWords[8] = 0;
    cdPrepareResult = xglCdReadRecordPrepare(&jpegRequestWords[8]);
    xglCdWaitQueueDrain(0, 0, 0);
    if (cdPrepareResult == 0) {
        memPoolFree(jpegBuffer);
        return 0;
    }
    memset(jpegRequestWords, 0, 0x20);
    jpegRequestWords[0] = jpegBuffer;
    jpegRequestWords[1] = decodeDestination;
    xglJpegDecode(jpegRequestWords);
    return cdPrepareResult;
}

/* Voice status block at gSeVoiceStatus; seUpdateVoiceStart (tu387) tests voiceFlags at +0x04 against 0x20 and 0x40. */
typedef struct SeVoiceStatus {
    u16 directionHeld;             /* +0x00 */
    u16 directionPressed;          /* +0x02 */
    u16 voiceFlags;                /* +0x04 */
    u16 previousDirectionPressed;  /* +0x06 */
    u16 groupPressed;              /* +0x08 */
    u16 groupRepeated;             /* +0x0A */
    s8 rightStickX;                /* +0x0C */
    s8 rightStickY;                /* +0x0D */
    s8 leftStickX;                 /* +0x0E */
    s8 leftStickY;                 /* +0x0F */
} SeVoiceStatus;

extern SeVoiceStatus gSeVoiceStatus[];

SeVoiceStatus *seVoiceStatusGet(void) {
    return gSeVoiceStatus;
}

/* Pad input mask applied to the direction bits; -1 (reset) lets every bit through.
 * kept: the name stays seVoiceCurrentIndex, static data names are in the object's symbol table. */
static s16 seVoiceCurrentIndex;

void seVoiceStatusReset(void)
{
  seVoiceCurrentIndex = -1;
  gSeVoiceStatus[0].leftStickY = 0;
  gSeVoiceStatus[0].leftStickX = 0;
  gSeVoiceStatus[0].rightStickY = 0;
  gSeVoiceStatus[0].rightStickX = 0;
  gSeVoiceStatus[0].previousDirectionPressed = 0;
  gSeVoiceStatus[0].voiceFlags = 0;
  gSeVoiceStatus[0].directionPressed = 0;
  gSeVoiceStatus[0].directionHeld = 0;
}

extern PadRecord PadData[];

/* Copies pad 0 into gSeVoiceStatus: direction bits masked by seVoiceCurrentIndex, the previous pressed bits kept in
 * previousDirectionPressed, and the analog stick values. */
void seVoiceStatusUpdateFromPad(void) {
    u16 voiceMask = seVoiceCurrentIndex;
    u8 rightStickX = PadData[0].rightX;
    u16 heldBits = PadData[0].directionHeld & voiceMask;
    u16 pressedBits = PadData[0].directionPressed & voiceMask;
    u16 repeatedBits = PadData[0].directionRepeated & voiceMask;
    u16 groupPressedBits = PadData[0].groupPressed & voiceMask;
    u16 groupRepeatedBits = PadData[0].groupRepeated & voiceMask;
    u16 previousPressedBits = gSeVoiceStatus[0].directionPressed;
    u8 leftStickX = PadData[0].leftX;
    u8 rightStickY = PadData[0].rightY;
    u8 leftStickY = PadData[0].leftY;

    gSeVoiceStatus[0].leftStickY = leftStickY;
    gSeVoiceStatus[0].directionHeld = heldBits;
    gSeVoiceStatus[0].directionPressed = pressedBits;
    gSeVoiceStatus[0].voiceFlags = repeatedBits;
    gSeVoiceStatus[0].groupPressed = groupPressedBits;
    gSeVoiceStatus[0].groupRepeated = groupRepeatedBits;
    gSeVoiceStatus[0].rightStickX = rightStickX;
    gSeVoiceStatus[0].rightStickY = rightStickY;
    gSeVoiceStatus[0].leftStickX = leftStickX;
    gSeVoiceStatus[0].previousDirectionPressed = previousPressedBits;
}

s32 seVoiceStatusAnyBits(s32 mask) {
    return (gSeVoiceStatus[0].directionHeld & mask) != 0;
}

s32 seVoiceStatusAnyBits02(s32 mask) {
    return (gSeVoiceStatus[0].directionPressed & mask) != 0;
}

s32 seVoiceFlagsTest(s32 mask) {
    return (gSeVoiceStatus[0].voiceFlags & mask) != 0;
}

/* Returns 1 when none of the direction bits 0xF00F are held and a pressed bit in mask is set. */
s32 padCirclePressedAlone(s32 mask) {
    if ((PadData[0].directionHeld & 0xF00F) == 0) {
        if ((PadData[0].directionPressed & mask) != 0) {
            return 1;
        }
    }
    return 0;
}

SeVoiceStatus gSeVoiceStatus[3];
