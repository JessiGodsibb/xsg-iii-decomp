/* header_harvest: hand-maintained (owner header of main/tu169; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU169_H
#define INCLUDE_MAIN_TU169_H

/* Functions of main/tu169 used by other TUs. */

#include "main/tu162.h"
#include "main/tu185.h"
#include "shared.h"

/* Draws a centred window at cell (x, y) with a title line and a body line (either may be null). */
void centeredTextWindowDraw(s32 x, s32 y, const char *titleText, const char *bodyText);

/* Draws the help bar at cell (x, y) with text, at least minWidth pixels wide (0: 0x90). */
void helpBarDraw(s32 x, s32 y, const char *text, s32 minWidth);

/* Sets the help bar text that helpBarTextFlush draws. */
void helpBarTextSet(const char *value);
void helpBarTextFlush(void);

/* Draw text in a box at (x, y) width pixels wide. */
s32 func_0021EA68(s32 x, s32 y, u8 *text, s32 width);
void func_0021EBD0(s32 x, s32 y, u8 *text, s32 width);

/* Draws a half-width highlight bar of the font state's colour over the box at (x, y). */
void highlightBarDraw(u16 x, u16 y, u16 width, u16 height);

/* Draws the entry page of table at cell (x, y) plus its text box origin; reveal counts the fade-in steps. */
void pagedTableDrawPage(PagedTable *table, s32 x, s32 y, s32 reveal);

/* Draws the slot list of the kind 3 or kind 7 pool entry entryNumber at cell (x, y). */
void poolEntryListDraw(s32 x, s32 y, s32 kind, s32 entryNumber);

#endif /* INCLUDE_MAIN_TU169_H */
