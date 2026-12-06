/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_OV04_TEXT_UTIL_H
#define INCLUDE_OV04_TEXT_UTIL_H

#include "ov04/board.h"

/* Functions of ov04/text_util.c that other OV04 files call. */
s16 textFindString(const char *text, const char *pattern);
s16 textFindSkippingAscii(const unsigned char *text, const unsigned char *pattern, s16 *last);
void textInsert(char *text, const char *insert, short position, short count);
int textIsNoLineStartChar(const unsigned char *character);

void soundDefaultSlotReset(void);
void musicPlay(s16 music);
s16 textFindChar(const unsigned char *text, const unsigned char *character);
void textCopyRange(unsigned char *destination, const unsigned char *source, s16 first, s16 last);

#endif
