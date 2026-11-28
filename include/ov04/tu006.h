#ifndef INCLUDE_OV04_TU006_H
#define INCLUDE_OV04_TU006_H

#include "shared.h"

/* Functions of ov04/tu006.c that other OV04 files call. */
void editorMenuOpen(void);
void menuCursorInit(s16 mode);
s32 buttonHistoryMatches(const char *code);
void buttonHistoryPush(s16 button);
void editorToolsMenuOpen(void);
void ov04SlotsClearUpper(void);

#endif
