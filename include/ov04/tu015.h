#ifndef INCLUDE_OV04_TU015_H
#define INCLUDE_OV04_TU015_H

#include "ov04/board.h"

/* Functions of ov04/tu015.c that other OV04 files call. */
s16 func_00A9E228(char *text, char *search, s16 *offset);
void textInsert(char *text, const char *insert, short position, short count);
int textIsNoLineStartChar(const unsigned char *character);

#endif
