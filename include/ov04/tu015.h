#ifndef INCLUDE_OV04_TU015_H
#define INCLUDE_OV04_TU015_H

#include "ov04/board.h"

/* Functions of ov04/tu015.c that other OV04 files call. */
s16 textFind(const char *text, const char *pattern);
s16 textFindSkippingAscii(const unsigned char *text, const unsigned char *pattern, s16 *last);
void textInsert(char *text, const char *insert, short position, short count);
int textIsNoLineStartChar(const unsigned char *character);

void soundDefaultSlotReset(void);
void musicPlay(s16 music);
s16 textFindChar(const unsigned char *text, const unsigned char *character);
void textCopyRange(unsigned char *destination, const unsigned char *source, s16 first, s16 last);

#endif
