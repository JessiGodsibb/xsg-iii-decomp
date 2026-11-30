#ifndef INCLUDE_OV04_TU012_H
#define INCLUDE_OV04_TU012_H

#include "ov04/board.h"

/* Functions of ov04/tu012.c that other OV04 files call. */
void ov04ProcessEntry(s16 searchKey, char *text);
extern char *ov04NotFoundFlagPtr;

void textFormatWrapped(unsigned char *source, char *dest);

#endif
