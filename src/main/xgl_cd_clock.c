#include "common.h"
#include "shared.h"
#include "main/xgl_cd.h"
#include "main/tu178.h"
#include "main/tu176.h"
#include "main/tu054.h"
#include "main/tu065.h"
#include "main/xgl_cd_clock.h"
#include "main/rg_dispmodel.h"
#include "main/xc_decode.h"
#include "main/xgl_font.h"

/* Number of entries of gXglMcOption3ETable that xglMcOption3ECycle cycles option3E through. */
#define XGL_MC_OPTION3E_COUNT 5

extern unsigned char gXglMcOption3ETable[];
extern u8 gFontBuffer[];
extern u8 gSceneMode1File[];
extern u8 gSceneMode0File[];
extern u8 gBufferArena[];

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

/* Steps option3E to the neighbouring gXglMcOption3ETable value in direction (+1 or -1, wrapping), then selects font 1,
   reloads the font, the two scene mode files and the buffer arena from disc and waits for the reads. */
void xglMcOption3ECycle(s32 direction) {
    s32 current;
    s32 index;
    s32 i;
    XcLoadCommand command;

    index = 0;
    current = gXglMcAgedEntries.option3E;
    for (i = 0; i < XGL_MC_OPTION3E_COUNT; i++) {
        if (gXglMcOption3ETable[i] == current) {
            index = i;
            break;
        }
    }
    /* Two statements: index = (index + direction + 5) % 5 gives the modulo its own register. */
    index += direction + XGL_MC_OPTION3E_COUNT;
    index %= XGL_MC_OPTION3E_COUNT;
    gXglMcAgedEntries.option3E = gXglMcOption3ETable[index];

    xglFontLoad(1, 0);

    xcBlockClear(&command);
    command.channel = 2;
    command.key = 0x09000001;
    command.buffer = gFontBuffer;
    xcLoadFile(&command);
    command.key = 0x04000002;
    command.buffer = gSceneMode1File;
    xcLoadFile(&command);
    command.key = 0x04000001;
    command.buffer = gSceneMode0File;
    xcLoadFile(&command);
    command.key = 0x09000004;
    command.buffer = gBufferArena;
    xcLoadFile(&command);
    xglCdWaitQueueDrain(3, 1, 0);
}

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
    gSaveGameHeader.startTime += elapsed;
    xglClockLastDayTime += elapsed;
}
