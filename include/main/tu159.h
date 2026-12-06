/* header_harvest: hand-maintained (owner header of main/tu159; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU159_H
#define INCLUDE_MAIN_TU159_H

/* Functions of main/tu159 used by other TUs. */

#include "shared.h"

/* Copies text into the font escape buffer with each placeholder byte replaced by the next digit of number, most
   significant first (the code 7 once the digits are used up), and returns the buffer. */
char *fontFormatPlaceholderNumber(const char *text, s32 number, s8 placeholder);

#endif /* INCLUDE_MAIN_TU159_H */
