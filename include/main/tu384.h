#ifndef INCLUDE_MAIN_TU384_H
#define INCLUDE_MAIN_TU384_H

typedef unsigned char u8;

typedef int s32;

typedef float f32;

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

void planeHostSetChannelHandle(PlaneHost *host, s32 channelHandle);

#endif /* INCLUDE_MAIN_TU384_H */
