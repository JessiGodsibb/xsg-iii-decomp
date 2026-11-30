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

extern char D_00ABDD08[4];
extern char D_00ABDD10[];
extern char gStageMenuTexts[10][32];

void stageMenuOpen(s16 screenMode, s16 group);
void ov04SlotsClearLower(void);
void stageGroupMenuUpdate(void);
void stageMenuUpdate(void);
void pauseMenuUpdate(void);
void stageReadyUpdate(void);
void stageStartMenuUpdate(void);
void resultMenuUpdate(void);
void optionMenuUpdate(void);
void editorMenuUpdate(void);
void editorToolsMenuUpdate(void);
void ov04Mode20Update(void);
void ov04Mode21Update(void);
void boardTitleInputUpdate(void);
void editorHelpUpdate(void);
void helpPagesUpdate(void);
void screenContinueOnButton(void);
void pauseMenuOpen(void);
void stageStartMenuOpen(void);
void resultMenuOpen(void);

#endif
