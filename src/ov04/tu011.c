/*
 * OV04 original TU 11: 0x00a9a8d8..0x00a9a9d0 (4 functions)
 */
#include "common.h"
#include "ov04/tu020.h"
#include "ov04/tu011.h"

typedef short s16;
typedef int s32;
extern s32 gScratchpadSendValue;
s32 scratchpadSendCmd23Mode0(s32 *);

void ov04SetValueNotifyA(s16 scratchpadValue) {
    gScratchpadSendValue = scratchpadValue;
    scratchpadSendCmd23Mode0(&gScratchpadSendValue);
}

s32 scratchpadSendCmd23Mode1(s32 *);

void ov04SetValueNotifyB(s16 scratchpadValue) {
    gScratchpadSendValue = scratchpadValue;
    scratchpadSendCmd23Mode1(&gScratchpadSendValue);
}

unsigned int colorScale(unsigned int color, float scale)
{
    s16 red;
    s16 green;
    s16 blue;

    green = (s32) ((color & 0xFF00) >> 8) * scale;
    red = (s32) (color & 0xFF) * scale;
    blue = (s32) ((color >> 16) & 0xFF) * scale;
    return ((blue << 16) + (green << 8) + red) | (color & 0xFF000000);
}

s32 ov04CounterValueGet(void) {
    return (s32) gOv04Resources[1];
}
