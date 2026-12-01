#include "common.h"

typedef int s32;

typedef float f32;

typedef unsigned char u8;

void njPlaneSetOffset();
void njPlaneSetOrigin(s32 planeElement, f32 scale, f32 y);

typedef struct PlaneHost {
    f32 offset_x;           /* 0x00 */
    f32 offset_y;           /* 0x04 */
    u8 unk_08[0x8];         /* 0x08 */
    f32 level;              /* 0x10 */
    f32 unk_14;             /* 0x14 */
    f32 stringWidth;        /* 0x18 */
    f32 stringHeight;      /* 0x1C */
    u8 plane[0xA0];         /* 0x20, njPlane record passed to njPlaneInit (first 0xA0 bytes) */
    f32 anchorX;            /* 0xC0 */
    f32 anchorY;            /* 0xC4 */
    u8 unk_C8[0x8];         /* 0xC8 */
    u8 stringRecord[0x10];  /* 0xD0, string record passed to njStringSetPosition */
    s32 unk_E0;             /* 0xE0 */
    s32 unk_E4;             /* 0xE4 */
    s32 flags;              /* 0xE8 */
    u8 unk_EC[0xC];         /* 0xEC */
    s32 channelHandle;      /* 0xF8 */
    s32 unk_FC;             /* 0xFC */
    u8 unk_100[0xCA];       /* 0x100 */
    u8 lineSpan;            /* 0x1CA */
    u8 unk_1CB[0x5];        /* 0x1CB */
    u8 planeMode;           /* 0x1D0 */
} PlaneHost;

void njPlaneSetPlacement(s32 planeElement, s32 x, s32 y) {
    njPlaneSetOffset();
    njPlaneSetOrigin(planeElement, (f32) x, (f32) y);
}

void njPlaneSetTint(f32 red, f32 green, f32 blue);

void njPlaneSetTintInt(s32 unused_arg0, s32 x, s32 y, s32 z) {
    njPlaneSetTint((f32) x, (f32) y, (f32) z);
}

void njPlaneSetLevel(f32 level);

void njPlaneSetLevelInt(s32 unused_arg0, s32 level) {
    njPlaneSetLevel((f32) level);
}

void planeHostSetMode(PlaneHost *host, u8 planeMode) {
    host->planeMode = planeMode;
}

void njPlaneDrawDefault(PlaneHost *host, u8 mode);

void planeHostFlushMode(PlaneHost *host) {
    njPlaneDrawDefault(host, host->planeMode);
}



void njStringSetPosition(void *string, f32 x, f32 y);
s32 func_002D8358(void *string);

/* Places the string of a plane host at its anchor: flag 0x200 right-aligns it, 0x80 centres it
 * horizontally, otherwise it is drawn at the anchor. The vertical centre uses lineSpan. */
void planeHostPlaceString(PlaneHost *host) {
    void *string;
    s32 flags;
    s32 boundsWidth;
    s32 boundsHeight;
    f32 anchorY;
    f32 offsetX;
    f32 offsetY;
    f32 anchorX;
    s32 lineSpan;
    f32 x;
    f32 y;

    flags = host->flags;
    boundsWidth = (s32) host->stringWidth;
    boundsHeight = (s32) host->stringHeight;
    anchorY = host->anchorY;
    offsetX = host->offset_x;
    offsetY = host->offset_y;
    anchorX = host->anchorX;
    lineSpan = host->lineSpan;
    if ((flags & 0x200) != 0) {
        string = host->stringRecord;
        x = (offsetX + (f32) boundsWidth) - anchorX;
        y = ((offsetY + (f32) ((boundsHeight - lineSpan) / 2)) - 2.0f) + anchorY;
        njStringSetPosition(string, x, y);
    } else if ((flags & 0x80) != 0) {
        string = host->stringRecord;
        x = offsetX + (f32) (boundsWidth / 2);
        y = ((offsetY + (f32) ((boundsHeight - lineSpan) / 2)) - 2.0f) + anchorY;
        njStringSetPosition(string, x, y);
    } else {
        string = host->stringRecord;
        njStringSetPosition(string, offsetX + anchorX, offsetY + anchorY);
    }
    func_002D8358(string);
}

s32 planeHostGetLevel(PlaneHost *host) {
    return (s32) host->level;
}

s32 planeHostGetSecondaryValue(PlaneHost *host) {
    return (s32) host->unk_14;
}

void njPlaneInit(u8 *plane);

void planeHostInit(PlaneHost *host) {
    host->offset_x = 0;
    host->offset_y = 0;
    host->level = 0;
    host->unk_14 = 0;
    host->unk_E4 = 0;
    host->unk_E0 = 0;
    njPlaneInit(host->plane);
    host->unk_FC = 0;
}

void planeHostSetChannelHandle(PlaneHost *host, s32 channelHandle) {
    if (channelHandle != 0) {
        host->channelHandle = channelHandle;
    }
}

void planeHostSetWordFC(PlaneHost *host, s32 value) {
    host->unk_FC = value;
}

void planeHostSetLevel(PlaneHost *host, f32 level) {
    host->level = level;
}

void planeHostSetWordE4(PlaneHost *host, s32 value) {
    host->unk_E4 = value;
}

void planeHostSetWordE0(PlaneHost *host, s32 value) {
    host->unk_E0 = value;
}

void planeHostSetOffset(PlaneHost *host, f32 x, f32 y) {
    host->offset_x = x;
    host->offset_y = y;
}
