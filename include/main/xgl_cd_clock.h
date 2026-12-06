/* header_harvest: hand-maintained (owner header of main/xgl_cd_clock; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_XGL_CD_CLOCK_H
#define INCLUDE_MAIN_XGL_CD_CLOCK_H

/* Functions of main/xgl_cd_clock used by other TUs. */

#include "shared.h"

/* Sets the save-image options to their defaults and switches sound streaming on. */
void xglMcOptionsReset(void);
/* Steps option3E to the next (direction 1) or previous (-1) table value and reloads the font and scene files. */
void xglMcOption3ECycle(s32 direction);
/* Enters a temporary scene and stores the way back in gXglMcAgedEntries.sceneReturn. */
void sceneEnterWithReturn(s32 slotId, s32 slotIndex, s32 selectSecondRoster);
/* Leaves the temporary scene sceneEnterWithReturn entered. */
void sceneReturnRestore(void);
/* Stores the clock's day time in xglClockLastDayTime. */
void xglClockSampleDayTime(void);
/* Moves gSaveGameHeader.startTime and xglClockLastDayTime forward by the time elapsed since the last sample. */
void xglClockShiftStartTime(void);

#endif /* INCLUDE_MAIN_XGL_CD_CLOCK_H */
