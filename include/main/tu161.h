/* header_harvest: hand-maintained (owner header of main/tu161; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU161_H
#define INCLUDE_MAIN_TU161_H

/* Functions of main/tu161 used by other TUs. */

#include "shared.h"

/* Halves two packed RGBA32 colours and adds them per channel (alpha included). */
u32 colorBlendAverage(u32 colorA, u32 colorB);

/* Each of these writes one font escape into the text buffer and prints it at the origin: the text colour, the 0x12
   escape with a byte argument, the 0xD/0xE extended colour (the Byte form also sets its byte value), and the 0xF
   alpha command (alpha scaled by the alpha scale). */
void xglFontSetColor(int red, int green, int blue);
void xglFontPrintEscapeByte(int escapeArgument);
void xglFontPrintExtendedColor(int red, int green, int blue);
void xglFontPrintExtendedColorByte(int red, int green, int blue, int escapeByte);
void xglFontPrintAlphaCommand(int alphaMode, int alphaIndex, int alpha);
/* Prints the title command bytes at the origin. */
void xglFontPrintTitle(void);

#endif /* INCLUDE_MAIN_TU161_H */
