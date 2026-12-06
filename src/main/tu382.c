#include "common.h"

typedef unsigned char u8;

typedef float f32;

void njPlaneInit(void *plane);
void njStringReset(void *string);

typedef int s32;

void njStringSetFlags(void *string, s32 styleFlags);

typedef struct SubHost {
    u8 plane[0xC0];
    f32 pointX;
    f32 pointY;
    u8 unk_C8[0x8];
    u8 subString[0x100];
    u8 visibleLineSpan;
} SubHost;

/* Initialises a sub-host record: its njPlane at offset 0, the string at 0xD0,
 * the point and the visible line span. Called by func_002B45F8. */
void subHostInit(SubHost *host, s32 styleFlags) {
    njPlaneInit(host);
    njStringReset(host->subString);
    njStringSetFlags(host->subString, styleFlags);
    host->pointX = 0.0f;
    host->pointY = 0.0f;
    host->visibleLineSpan = 0;
}

s32 njStringSetCounter(s32);
s32 njStringSetPosition(void *, f32, f32);

void subHostResetString(s32 hostAddress) {
    njStringSetCounter(hostAddress + 0xD0);
}

void setSubObjectPoint(SubHost *host, s32 stringX, s32 stringY, f32 pointX, f32 pointY) {
    host->pointX = pointX;
    host->pointY = pointY;
    njStringSetPosition(host->subString, stringX, stringY);
}
