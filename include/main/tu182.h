/* header_harvest: hand-maintained (owner header of main/tu182; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU182_H
#define INCLUDE_MAIN_TU182_H

/* Functions of main/tu182 used by other TUs. */

#include "shared.h"
#include "main/tu185.h"

/* Swaps the target levels of the two stepped values when the swap state (shouldSwap > 0) changes. */
void sceneSetSwapTargets(s32 shouldSwap);
/* Gives activeStepTarget to the stepped value of the roster shown and 0 to the other one. */
void sceneSetStepTargets(s32 activeStepTarget);
/* Makes recordToActivate the table that takes the pad (flag 0x8, wave phase 0); the previous one loses the flag. */
void sceneSetActiveRecord(PagedTable *recordToActivate);
/* Mirrors setupFlags bits 0x8/0x10 into voiceControlBits and forwards to mcStateSetupRequest. */
void sceneMcStateSetupRequest(s32 setupFlags, const char *buttonText);
/* Clears pendingMode and copies requestedMode to activeMode. */
void sceneCommitMode(void);
/* Moves the roster table cursor past the roster ids 8..12 and stores the id it stops on. */
void sceneRosterCursorSkipReserved(s32 stepBackward);
/* Marks the roster table entries of roster ids 8..12 (key flag 0x100) and sets voiceControlBits 0x20. */
void sceneLockRosterEntries(void);
/* Clears key flag 0x100 of every roster table entry and voiceControlBits 0x20. */
void sceneUnlockRosterEntries(void);
/* Clears gSaveLoadMenuStorage, the buffer cursor and the payload sections, and resets the memory-card options. */
void sceneReset(void);
/* Draws bodyText under titleText (both messageTextGet results) on a plain box at (0x100, 0xA0). */
void sceneShowMessagePair(const char *bodyText, const char *titleText);
/* sceneShowMessagePair with the fixed message pairs their names give (body text; title 0x5A, 0xE4 or 0xE9). */
void sceneShowMsgPair139(void);
void sceneShowMsgPair1D1(void);
void sceneShowMsgPairD7(void);
void sceneShowMsgPairE5(void);
void sceneShowMsgPairE7(void);
void sceneShowMsgPairE8(void);
void sceneShowMsgPair166(void);
void sceneShowMsgPair167(void);

#endif /* INCLUDE_MAIN_TU182_H */
