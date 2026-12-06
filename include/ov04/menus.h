/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_OV04_MENUS_H
#define INCLUDE_OV04_MENUS_H

#include "shared.h"

/* Functions of ov04/menus.c that other OV04 files call. */
void editorMenuOpen(void);
void menuCursorInit(s16 mode);
s32 buttonHistoryMatches(const char *code);
void buttonHistoryPush(s16 button);
void editorToolsMenuOpen(void);
void buttonHistoryClear(void);

void editorHelpOpen(void);

s16 menuCursorUpdate(s16 x, s16 y, s16 step, s16 count, signed char wrap);

void stageGroupMenuOpen(s16 screenMode);
void optionMenuOpen(s16 screenMode);
void stageReadyOpen(void);

extern const char gStageMenuRowPrefix[8];
extern const char gStageEmptyText[8];
extern char gStageMenuTexts[10][32];

void stageMenuOpen(s16 screenMode, s16 group);
void savedMenuCursorsClear(void);
void stageGroupMenuUpdate(void);
void stageMenuUpdate(void);
void pauseMenuUpdate(void);
void stageReadyUpdate(void);
void stageStartMenuUpdate(void);
void resultMenuUpdate(void);
void optionMenuUpdate(void);
void editorMenuUpdate(void);
void editorToolsMenuUpdate(void);
void boardPasswordUpdate(void);
void editorNoticeUpdate(void);
void boardTitleInputUpdate(void);
void editorHelpUpdate(void);
void helpPagesUpdate(void);
void screenContinueOnButton(void);
void pauseMenuOpen(void);
void stageStartMenuOpen(void);
void resultMenuOpen(void);

#endif
