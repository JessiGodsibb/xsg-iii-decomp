#include "common.h"
#include "shared.h"
#include "main/xgl_cd.h"
#include "main/tu178.h"
#include "main/tu176.h"
#include "main/tu065.h"
#include "main/xgl_cd_clock.h"
#include "main/rg_dispmodel.h"

typedef int s32;
typedef short s16;

/* GameLoopBlock.loopFlags bit: a temporary scene runs and sceneReturn of the save image holds the way back. */
#define LOOP_FLAG_SCENE_RETURN 0x200000

/* Number of entries of gXglMcOption3ETable that func_002257F0 cycles option3E through. */
#define XGL_MC_OPTION3E_COUNT 5

extern unsigned char gXglMcOption3ETable[];

void soundDriverSetStreamMode(s32 streamEnable);
RgDispModel *RgDispModelFindByKey(s32 key);
void clearSaveWordTable(void);
void valueSlotChangeRequest(s16 slotId, s16 slotIndex);
void valueSlotChangeToPosition(s16 slotId, DoublewordVector4 *position);
void sefResetSceneEffects(void);

s32 stubReturnZeroPrimary(void) {
    return 0;
}

s32 stubReturnZeroSecondary(void) {
    return 0;
}

/* Sets the save-image options to their defaults (flag46, flag28 and flag3F on, flag47, flag42 and option3E off),
   switches sound streaming on and clears the gXglMcOption3ETable table. The table is cleared through a cursor as in
   clearSaveWordTable (tu060.c): with gXglMcOption3ETable[i] = 0 gcc computes table + i inside the loop instead of
   stepping a pointer down from table + 4. */
void xglMcOptionsReset(void) {
    s32 i;
    unsigned char *entry;

    gXglMcAgedEntries.flag28 = 1;
    gXglMcAgedEntries.flag3F = 1;
    gXglMcAgedEntries.flag46 = 1;
    gXglMcAgedEntries.flag42 = 0;
    gXglMcAgedEntries.option3E = 0;
    gXglMcAgedEntries.flag47 = 0;
    soundDriverSetStreamMode(1);
    entry = gXglMcOption3ETable;
    entry += XGL_MC_OPTION3E_COUNT - 1;
    for (i = XGL_MC_OPTION3E_COUNT - 1; i >= 0; i--) {
        *entry = 0;
        entry--;
    }
}

INCLUDE_ASM("asm/main/nonmatchings/xgl_cd_clock", func_002257F0);

void xglClockRead(XglClock *clock);

unsigned int xglClockDayTime2UInt(XglClock *clock_time);


extern int xglClockLastDayTime;

/* Enters a temporary scene with a way back, unless one already runs: refreshes roster 0 of a taken roster snapshot,
   stores the position of display model 0, the value slot and the current roster in sceneReturn, selects roster 1
   when selectSecondRoster is set, clears the save word table and requests value slot (slotId, slotIndex). */
void sceneEnterWithReturn(s32 slotId, s32 slotIndex, s32 selectSecondRoster) {
    RgDispModel *model;

    if (GAME_LOOP_BLOCK->loopFlags & LOOP_FLAG_SCENE_RETURN) {
        return;
    }
    if (gSaveGameHeader.snapshotFlags != 0) {
        gSaveGameHeader.roster.rosters[0] = gBattleRosterTable.rosterPair.rosters[0];
    }
    model = RgDispModelFindByKey(0);
    gXglMcAgedEntries.sceneReturn.position.vector = model->position;
    gXglMcAgedEntries.sceneReturn.valueSlotId = GAME_LOOP_BLOCK->valueSlotId;
    gXglMcAgedEntries.sceneReturn.rosterIndex = battleCurrentRosterIndexGet();
    if (selectSecondRoster) {
        battleCurrentRosterIndexSet(1);
    }
    GAME_LOOP_BLOCK->loopFlags |= LOOP_FLAG_SCENE_RETURN;
    clearSaveWordTable();
    valueSlotChangeRequest(slotId, slotIndex);
}

/* Leaves the temporary scene sceneEnterWithReturn entered: puts a taken roster snapshot back (both rosters when
   snapshotFlags bit 1 is set, else roster 0) and drops it, then restores the roster and the value slot position
   saved in sceneReturn and resets the scene effects. */
void sceneReturnRestore(void) {
    if (!(GAME_LOOP_BLOCK->loopFlags & LOOP_FLAG_SCENE_RETURN)) {
        return;
    }
    if (gSaveGameHeader.snapshotFlags != 0) {
        if (gSaveGameHeader.snapshotFlags & 2) {
            gBattleRosterTable.rosterPair = gSaveGameHeader.roster;
        } else {
            gBattleRosterTable.rosterPair.rosters[0] = gSaveGameHeader.roster.rosters[0];
        }
        gSaveGameHeader.snapshotFlags = 0;
    }
    GAME_LOOP_BLOCK->loopFlags &= ~LOOP_FLAG_SCENE_RETURN;
    battleCurrentRosterIndexSet(gXglMcAgedEntries.sceneReturn.rosterIndex);
    valueSlotChangeToPosition(gXglMcAgedEntries.sceneReturn.valueSlotId, &gXglMcAgedEntries.sceneReturn.position);
    sefResetSceneEffects();
}

/* xglClockSampleDayTime: reads the clock and stores its day time in xglClockLastDayTime. */
void xglClockSampleDayTime(void) {
    XglClock clock_time;

    xglClockRead(&clock_time);
    xglClockLastDayTime = xglClockDayTime2UInt(&clock_time);
}

/* Moves gSaveGameHeader.startTime and xglClockLastDayTime forward by the time elapsed since the last sample, so
   that time does not count as play time. */
void xglClockShiftStartTime(void) {
    XglClock clock_time;
    unsigned int now;
    int elapsed;

    xglClockRead(&clock_time);
    now = xglClockDayTime2UInt(&clock_time);
    elapsed = now - xglClockLastDayTime;
    gSaveGameHeader.startTime = gSaveGameHeader.startTime + elapsed;
    xglClockLastDayTime = xglClockLastDayTime + elapsed;
}
