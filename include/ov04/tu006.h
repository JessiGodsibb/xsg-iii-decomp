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

void ov04EnterMode23(void);

s16 menuCursorUpdate(s16 x, s16 y, s16 step, s16 count, signed char wrap);

void stageGroupMenuOpen(s16 screenMode);
void optionMenuOpen(s16 screenMode);
void ov04EnterModeD(void);

extern unsigned char D_00ABDD08[4];
extern unsigned char D_00ABDD10[];
extern unsigned char D_00AA5130[10][32];

void stageMenuOpen(s32 screenModeArg, s32 groupArg);

#endif
