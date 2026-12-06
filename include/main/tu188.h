#ifndef INCLUDE_MAIN_TU188_H
#define INCLUDE_MAIN_TU188_H

typedef unsigned char u8;

typedef int s32;

typedef signed char s8;

void xglFontQueueTextureBind(u8 *fontBuffer);

s32 xglFontDrawStringScaled(s32 startX, s32 startY, s8 *text, s32 scale);

#endif /* INCLUDE_MAIN_TU188_H */
