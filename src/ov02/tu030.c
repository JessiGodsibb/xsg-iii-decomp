#include "common.h"
#include "ov02/mons_slot.h"
#include "main/battle_shared.h"
#include "ov02/boost_gauge.h"
#include "ov02/tu071.h"
#include "shared.h"
#include "ov02/tu030.h"
#include "main/tu007.h"

extern int padMode;
extern short padData;

#define VIRTUAL_PAD_BIT_COUNT 14

extern unsigned short padConvTbl[];

#define SAVE_STACK_LEVEL_CELLS 5  /* cells per SaveStack level */
#define SAVE_STACK_LEVELS 4       /* levels of a SaveStack (a push to this depth is refused) */

struct SaveStack;

/* battleStackSetSlot: writes value to slot of the current level; returns the cell's byte offset. */
int battleStackSetSlot(struct SaveStack *stack, int cellInLevel, int cellValue) {
    int cellIndex;
    int *slotCell;

    cellIndex = stack->count * SAVE_STACK_LEVEL_CELLS + cellInLevel;
    slotCell = &stack->cells[cellIndex];
    *slotCell = cellValue;
    return cellIndex * 4;
}

/* battleStackGetSlot: reads slot of the current level. */
int battleStackGetSlot(struct SaveStack *stack, int cellInLevel)
{
    int *slotCell = &stack->cells[stack->count * SAVE_STACK_LEVEL_CELLS + cellInLevel];
    return *slotCell;
}

/* Stock-count block of a battle unit (reached through BattleUnitSide.stats at 0x2B0). */

extern BattleUnitSide *gBattleUnitTable[];
extern BattleUnitSide *gBattleUnitGrid[];

/* Zeroes the 32-word table at gBattleUnitTable (walked from its last word down), the two rows of
 * two words at gBattleUnitGrid (each row written from its second word down), and the words
 * gBattleUnitCount and gBattleCounter. */
void battleTablesReset(void)
{
    extern int gBattleUnitCount;
    extern int gBattleCounter;
    int rowsPerPass;
    int columnsLeft;
    int clearedCount;
    BattleUnitSide **tableCell;
    BattleUnitSide **rowCellCursor;
    BattleUnitSide **rowCursor;

    tableCell = gBattleUnitTable;
    tableCell += 31;
    for (clearedCount = 0; clearedCount < 32; clearedCount++) {
        *tableCell = 0;
        tableCell -= 1;
    }

    clearedCount = 0;
    rowCursor = gBattleUnitGrid;
    do {
        rowsPerPass = 1;
        columnsLeft = rowsPerPass;
        rowCellCursor = rowCursor + 1;
    loop_column:
        columnsLeft -= 1;
        *rowCellCursor = 0;
        rowCellCursor -= 1;
        if (columnsLeft >= 0) {
            goto loop_column;
        }
        clearedCount += rowsPerPass;
        rowCursor += 2;
    } while (clearedCount < 2);
    gBattleUnitCount = 0;
    gBattleCounter = 0;
}

/* Thread mode used by the sound thread: 4 when bit 3 of the flags is set while the mode is zero,
 * 1 for mode 2, 2 for mode 3 and 0 otherwise. */
int battleStartModeGet(void)
{
    int mode;

    if (gSbThreadBlock.threadMode == 0) {
        if (gSbThreadBlock.threadFlags & 8)
            return 4;
    }
    mode = gSbThreadBlock.threadMode;
    if (mode == 2)
        return 1;
    if (mode == 3)
        return 2;
    return 0;
}

/* Stock-count block of a battle unit (reached through BattleUnitSide.stats at 0x2B0). */

int calcStatGet(BattleUnitSide *battleUnit, int row, int statMask);

/* Rolled value: (100 - rollBias) * unk_76 + rnd(8) + 1, then the stat responses of calcStatGet
 * for (row 0, mask 0x2000), (row 0, mask 0x100) and (row 1, mask 0x20) add or subtract shares of it. */
int calcWct(BattleUnitSide *battleUnit)
{
    int derived;
    int adjust;

    adjust = 0;
    derived = (100 - battleUnit->stats->rollBias) * battleUnit->stats->unk_76 + rnd(8) + 1;
    if (calcStatGet(battleUnit, 0, 0x2000) != 0) {
        adjust = derived / 2;
    } else if (calcStatGet(battleUnit, 0, 0x100) != 0) {
        adjust = derived / 2;
    }
    if (calcStatGet(battleUnit, 1, 0x20) != 0) {
        adjust -= derived / 2;
    }
    return derived + adjust;
}

s32 unitTblGet(s32 side, BattleUnitSide ***units);

extern s32 gBattleUnitCount;

extern s32 gBattleCounter;

void battleTurnOrderInit(void)
{
    BattleUnitSide **units[1];
    BattleUnitSide *unit;
    s32 mode;
    s32 count;
    s32 i;

    gBattleUnitCount = 0;
    gBattleCounter = 0;
    mode = battleStartModeGet();
    if (mode & 1) {
        battleTurnOrderAddSide(0);
        count = unitTblGet(1, units);
        for (i = 0; i < count; i++) {
            unit = units[0][i];
            if (unit != 0) {
                unit->targetingFlags |= 0x400;
            }
        }
    } else if (mode & 2) {
        battleTurnOrderAddSide(1);
        count = unitTblGet(0, units);
        for (i = 0; i < count; i++) {
            unit = units[0][i];
            if (unit != 0) {
                unit->targetingFlags |= 0x400;
            }
        }
    } else if (mode & 4) {
        battleTurnOrderAddSide(0);
        battleTurnOrderAddSide(1);
    } else if (mode & 8) {
        battleTurnOrderAddSide(1);
        battleTurnOrderAddSide(0);
    } else {
        battleTurnOrderAddSide(2);
    }
    battleEmptyHook();
}

void battleCountersReset(void) {
    extern int gBattleUnitCount;
    extern int gBattleCounter;
    gBattleUnitCount = 0;
    gBattleCounter = 0;
    battleTurnOrderAddSide(2);
    battleEmptyHook();
}

void battleTurnOrderAddSide(s32 side)
{
    BattleUnitSide **units[1];
    BattleUnitSide *unit;
    s32 start;
    s32 count;
    s32 i;
    s32 j;

    start = gBattleUnitCount;
    count = unitTblGet(side, units);
    for (i = 0; i < count; i++) {
        unit = units[0][i];
        /* The single-pass loop keeps the original's register allocation. */
        if (unit != 0 && !(unit->targetingFlags & 0x8000)) do {
            s32 priority = calcWct(unit);
            units[0][i]->stats->turnPriority = priority;
            units[0][i]->stats->unk_76 = 1;
            if (gBattleUnitCount >= 0x20) {
                return;
            }
            gBattleUnitTable[gBattleUnitCount++] = units[0][i];
        } while (0);
    }
    for (i = start; i < gBattleUnitCount - 1; i++) {
        for (j = i + 1; j < gBattleUnitCount; j++) {
            BattleUnitSide *a = gBattleUnitTable[i];
            BattleUnitSide *b = gBattleUnitTable[j];
            if (b->stats->turnPriority < a->stats->turnPriority) {
                gBattleUnitTable[i] = b;
                gBattleUnitTable[j] = a;
            }
        }
    }
}

/* The part of a battle unit this file reads: the flags word at +0x0C. */
struct BattleUnitFlagView {
    u8 unmodeled_00[0xC];
    unsigned int targetingFlags;        /* +0x0C: bit 0x8000 */
};

/* Counts the units of gBattleUnitTable[gBattleCounter..gBattleUnitCount) with bit 0x8000 of
 * targetingFlags set; when none, walks the 2x2 table at gBattleUnitGrid and returns 0 if it holds
 * a unit without that bit. */
int battleTurnOrderIsDone(void)
{
    extern int gBattleUnitCount;
    extern int gBattleCounter;
    int i;
    int count;
    int column;

    count = 0;
    for (i = gBattleCounter; i < gBattleUnitCount; i++) {
        if (gBattleUnitTable[i] != 0 && !(((struct BattleUnitFlagView *) gBattleUnitTable[i])->targetingFlags & 0x8000)) {
            count++;
        }
    }
    if (count > 0) {
        return 0;
    }
    for (i = 0; i < 2; i++) {
        for (column = 0; column < 2; column++) {
            if (gBattleUnitGrid[i * 2 + column] != 0 && !(((struct BattleUnitFlagView *) gBattleUnitGrid[i * 2 + column])->targetingFlags & 0x8000)) {
                return 0;
            }
        }
    }
    return 1;
}

BattleUnitSide *battleTurnOrderNext(s32 *cursor)
{
    BattleUnitSide *unit = 0;
    s32 row;
    s32 column;

    *cursor = 0;
    do {
        for (row = 0; row < 2; row++) {
            for (column = 0; column < 2; column++) {
                if (gBattleUnitGrid[column * 2 + row] != 0) {
                    unit = gBattleUnitGrid[column * 2 + row];
                    gBattleUnitGrid[column * 2 + row] = 0;
                    if (unit->targetingFlags & 0x8000) {
                        unit = 0;
                    } else {
                        *cursor = column * 10 + (row + 11);
                        battleTurnOrderInsert(unit);
                        gBattleCounter++;
                        break;
                    }
                }
            }
            if (unit != 0) break;
        }
        if (unit == 0) {
            if (gBattleCounter >= gBattleUnitCount) {
                return 0;
            }
            unit = gBattleUnitTable[gBattleCounter++];
        }
        if (unit == 0 || (unit->targetingFlags & 0x8000)) unit = 0;
    } while (unit == 0);
    if (*cursor != 0) {
        unit->targetingFlags |= 0x800;
    } else {
        unit->targetingFlags &= ~0x800;
    }
    return unit;
}

void battleTurnOrderInsert(BattleUnitSide *battleUnit)
{
    extern int gBattleUnitCount;
    extern int gBattleCounter;
    int index;

    if (gBattleUnitCount < 0x20) {
        index = gBattleUnitCount - 1;
        if (index >= gBattleCounter) {
            do {
                gBattleUnitTable[index + 1] = gBattleUnitTable[index];
                index -= 1;
            } while (index >= gBattleCounter);
        }
        gBattleUnitTable[gBattleCounter] = battleUnit;
        gBattleUnitCount += 1;
    }
}

/* Clears every cell of the 2x2 table at gBattleUnitGrid that holds battleUnit (cells are
 * visited column-major: row r, column c is element r + c*2). */
void battleTurnGridRemove(BattleUnitSide *battleUnit)
{
    int rowsPerPass;
    int columnsLeft;
    int clearedCount;
    BattleUnitSide **rowCellCursor;

    clearedCount = 0;
    do {
        rowsPerPass = 1;
        columnsLeft = rowsPerPass;
        rowCellCursor = &gBattleUnitGrid[clearedCount];
    loop_column:
        if (*rowCellCursor == battleUnit) {
            *rowCellCursor = 0;
        }
        columnsLeft -= 1;
        rowCellCursor += 2;
        if (columnsLeft >= 0) {
            goto loop_column;
        }
        clearedCount += rowsPerPass;
    } while (clearedCount < 2);
}

s32 unitIsBroken(BattleUnitSide *unit);

s32 scenePollStatus(void);

/* 1 when the unit can be given the effect: no blocker flag, not on the battle grid and the
 * action poll succeeds; for mode 1 only while the gauge is up. */
s32 calcBoostChk(BattleUnitSide *unit, s32 mode)
{
    struct BoostGauge *gauge;
    int overLimit;

    if (unit == 0 || (unit->targetingFlags & 0x8000) || unitIsBroken(unit) != 0 || (unit->targetingFlags & 0x1400) || calcStatGet(unit, 0, 0x800) != 0 || scenePollStatus() != 0) {
        return 0;
    }
    overLimit = unit->stats->lookupKey <= (0x12 - 1);
    overLimit = overLimit == 0;
    if (gBattleUnitGrid[overLimit * 2 + mode] != 0) {
        return 0;
    }
    gauge = boostGaugeGet(unit);
    if (mode == 1 && gauge->stock <= 0) {
        return 0;
    }
    return 1;
}

/* Stores record into the 2x2 table at gBattleUnitGrid, in the column given by index and the row
 * chosen from the 16-bit count at record->0x2B0->0x3E; returns that cell's byte offset. */
int battleUnitTableStore(BattleUnitSide *battleUnit, int column)
{
    int cellIndex;
    int overLimit;

    if (column == 1) {
        boostGaugeAddStockCurrent(battleUnit, -1);
    }
    overLimit = battleUnit->stats->lookupKey <= (0x12 - 1);
    overLimit = overLimit == 0;
    cellIndex = overLimit * 2 + column;
    gBattleUnitGrid[cellIndex] = battleUnit;
    return cellIndex * 4;
}

/* Battle unit pointer at index of the table at gBattleUnitTable (data_vpad.c reads the units with it). */
BattleUnitSide *battleUnitGet(int unitNumber)
{
    return gBattleUnitTable[unitNumber];
}

/* Battle unit pointer at row, column of the 2x2 table at gBattleUnitGrid. */
BattleUnitSide *battleTableCellGet(int row, int column)
{
    return gBattleUnitGrid[row * 2 + column];
}

int battleCounterGetRemaining(void)
{
    extern int gBattleCounter;
    return gBattleCounter - (gBattleCounter > 0);
}

/* Unit count: the word gBattleUnitCount (data_vpad.c loops over it). */
int battleUnitCount(void)
{
    extern int gBattleUnitCount;
    return gBattleUnitCount;
}

void battleEmptyHook(void) {

}

void battleVPadReset(void) {
    dataVPadModeSet(0);
}

void dataVPadModeSet(int newPadMode)
{
    padMode = newPadMode;
    padData = 0;
}

void dataVPadSet(int virtualPad)
{
    unsigned short convertedPad = 0;
    int shift = 0;
    const unsigned short *convEntry = padConvTbl;
    virtualPad &= 0xFFFF;
    /* Original entry at 0x00A1D2A0 enters the body before testing the
     * loop count; keep the table pointer advance and 16-bit mask. */
    do {
        if ((virtualPad >> shift) & 1) {
            convertedPad |= *convEntry;
        }
        shift++;
        convEntry++;
    } while (shift < VIRTUAL_PAD_BIT_COUNT);
    padData = convertedPad;
}

struct PadRecordView {
    unsigned char unmodeled_00[0x30];
    unsigned short directionHeld;
    unsigned short directionPressed;
    unsigned short directionRepeated;
    unsigned char unmodeled_36[0x32];
    unsigned short tailHalfword[3];
};

extern struct PadRecordView gPadPortRecords[2];

/* Reads the pad word of the current mode: while padMode is zero, the directionHeld, directionPressed or
 * directionRepeated halfword of port 0 (ports 0 to 2); otherwise the padData word. */
unsigned short dataVPadReadButtons(int port)
{
    unsigned short padButtons;

    padButtons = 0;
    if (padMode == 0) {
        switch (port) {
        case 0:
            padButtons = gPadPortRecords[0].directionHeld;
            break;
        case 1:
            padButtons = gPadPortRecords[0].directionPressed;
            break;
        case 2:
            padButtons = gPadPortRecords[0].directionRepeated;
            break;
        }
    } else {
        padButtons = padData;
    }
    return padButtons;
}

/* Port record of the pad table as this TU reads it: the direction halfwords at +0x30 and the three
 * halfwords at +0x68 that PadRecord leaves unmodeled. */

/* Reads the same pad word as dataVPadReadButtons for the three halfwords at +0x68 of the port 0 record. */
unsigned short dataVPadReadTailWord(int port)
{
    unsigned short padButtons;

    padButtons = 0;
    if (padMode == 0) {
        switch (port) {
        case 0:
            padButtons = gPadPortRecords[0].tailHalfword[0];
            break;
        case 1:
            padButtons = gPadPortRecords[0].tailHalfword[1];
            break;
        case 2:
            padButtons = gPadPortRecords[0].tailHalfword[2];
            break;
        }
    } else {
        padButtons = padData;
    }
    return padButtons;
}
