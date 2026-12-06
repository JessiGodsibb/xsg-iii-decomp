/*
 * OV02 original TU 22: 0x00a8a110..0x00a8abb0 (19 functions)
 */
#include "common.h"
#include "main/tu361.h"
#include "ov02/battle_data_records.h"
#include "ov02/exp_record.h"
#include "ov02/battle_inventory.h"
#include "ov02/battle_text.h"
#include "ov02/command_usable.h"
#include "ov02/data_vpad.h"
#include "ov02/calc_hit.h"
#include "ov02/tu060.h"
#include "ov02/battle_menu.h"
#include "ov02/calc.h"
#include "ov02/battle_roster.h"
#include "ov02/targeting_slot.h"

/* First scene slot of the panels filled by vpadReservePanelsUpdate (kept: the scene index, not proven). */
#define BATTLE_PANEL_SCENE_SLOT_BASE 6

extern s8 gVPadSlotIds[];
s32 scenePlaneSelect(s32 mode);
s32 mrPackModeBAppendLatchRecords();
s32 sceneStateDispatch();

extern VPadMenuSlot battleSlotRecords[];

/* Builds the item menu: one line per item entry flagged for the unit (entry ids up to 0x58, kept: count not proven),
 * then selects scene plane 2 and dispatches the scene state. */
void buildActiveSlotTable(BattleUnit *battleUnit)
{
    s32 entryNumber;
    s32 previousEntry;
    s32 activeSlotCount;
    char *nameText;
    char *helpText;
    s32 slotCost;
    s32 isUsable;
    CombatCommand *entryCommand;
    VPadMenuSlot *menuLine;
    activeSlotCount = 0;
    previousEntry = 0;
    menuLine = battleSlotRecords;
    do
    {
        entryNumber = previousEntry + 1;
        if (battleItemFlagIsSet(battleUnit->stats->lookupKey, entryNumber) != 0)
        {
            entryCommand = battleItemEntryGet(entryNumber);
            slotCost = entryCostGet(battleUnit, entryCommand);
            nameText = battleItemEntryTextGet(entryNumber, 0);
            menuLine->name = nameText;
            helpText = battleItemEntryTextGet(entryNumber, 1);
            menuLine->cost = slotCost;
            menuLine->help = helpText;
            isUsable = unitSlotUsable(battleUnit, entryNumber);
            gVPadSlotIds[activeSlotCount] = entryNumber;
            activeSlotCount += 1;
            menuLine->isUsable = isUsable;
            menuLine += 1;
        }
        previousEntry = entryNumber;
    }
    while (previousEntry < 0x58);
    mrPackModeBAppendLatchRecords(battleSlotRecords, activeSlotCount);
    scenePlaneSelect(2);
    sceneStateDispatch(targetingSlotGet(battleUnit, BATTLE_MENU_ITEM)->line);
}

/* Returns the entry id picked in the item menu (0 when the line is not usable) and targets it. */
s8 vpadItemMenuSelect(BattleUnit *battleUnit)
{
    s32 menuIndex;

    menuIndex = vpadMenuInput();
    if (battleSlotRecords[menuIndex].isUsable != 0) {
        targetingSlotSet(battleUnit, BATTLE_MENU_ITEM, menuIndex, gVPadSlotIds[menuIndex]);
        return gVPadSlotIds[menuIndex];
    }
    return 0;
}

void stateFlag0002ClearAndReset(void);

/* Clears state flag 0x0002 (stateFlag0002ClearAndReset). battleFlagClearA to battleFlagClearF share this body. */
void battleFlagClearA(void) {
    stateFlag0002ClearAndReset();
}

/* Builds the slot menu: one line per slot entry flagged for the unit (entry ids up to 0x57, kept: count not proven). */
void vpadSlotMenuBuild(BattleUnit *battleUnit)
{
    s32 entryNumber;
    s32 previousEntry;
    s32 activeSlotCount;
    char *nameText;
    char *helpText;
    s32 slotCost;
    s32 isUsable;
    CombatCommand *entryCommand;
    VPadMenuSlot *menuLine;
    activeSlotCount = 0;
    previousEntry = 0;
    menuLine = battleSlotRecords;
    do
    {
        entryNumber = previousEntry + 1;
        if (slotFlagIsSet(battleUnit->stats->lookupKey, entryNumber) != 0)
        {
            entryCommand = battleSlotEntryGet(entryNumber);
            slotCost = entryCostGet(battleUnit, entryCommand);
            nameText = battleSlotEntryTextGet(entryNumber, 0);
            menuLine->name = nameText;
            helpText = battleSlotEntryTextGet(entryNumber, 1);
            menuLine->cost = slotCost;
            menuLine->help = helpText;
            isUsable = unitRecordSlotUsable(battleUnit, entryNumber);
            gVPadSlotIds[activeSlotCount] = entryNumber;
            activeSlotCount += 1;
            menuLine->isUsable = isUsable;
            menuLine += 1;
        }
        previousEntry = entryNumber;
    }
    while (previousEntry < 0x57);
    mrPackModeBAppendLatchRecords(battleSlotRecords, activeSlotCount);
    scenePlaneSelect(3);
    sceneStateDispatch(targetingSlotGet(battleUnit, BATTLE_MENU_SLOT)->line);
}

/* Returns the entry id picked in the slot menu (0 when the line is not usable) and targets it. */
s8 vpadSlotMenuSelect(BattleUnit *battleUnit)
{
    s32 menuIndex;

    menuIndex = vpadMenuInput();
    if (battleSlotRecords[menuIndex].isUsable != 0)
    {
        targetingSlotSet(battleUnit, BATTLE_MENU_SLOT, menuIndex, gVPadSlotIds[menuIndex]);
        return gVPadSlotIds[menuIndex];
    }
    return 0;
}

void battleFlagClearB(void) {
    stateFlag0002ClearAndReset();
}

/* Builds the battle slot menu: entries with a count above 0 whose readyFlags has both bits of mask 0xA
 * (entry ids up to 0x40, kept: count and mask not proven). */
void vpadBattleSlotMenuBuild(BattleUnit *battleUnit)
{
    s32 entryNumber;
    s32 previousEntry;
    s32 activeSlotCount;
    char *nameText;
    char *helpText;
    s32 slotCost;
    s32 isUsable;
    VPadMenuSlot *menuLine;

    activeSlotCount = 0;
    previousEntry = 0;
    menuLine = battleSlotRecords;
    do
    {
        entryNumber = previousEntry + 1;
        slotCost = battleItemCountGet(entryNumber);
        if (slotCost > 0)
        {
            if ((battleSlotGet(entryNumber)->readyFlags & 0xA) == 0xA)
            {
                nameText = battleSlotTextGet(entryNumber, 0);
                menuLine->name = nameText;
                helpText = battleSlotTextGet(entryNumber, 1);
                menuLine->cost = slotCost;
                menuLine->help = helpText;
                isUsable = unitStatUsable(battleUnit, entryNumber);
                gVPadSlotIds[activeSlotCount] = entryNumber;
                activeSlotCount += 1;
                menuLine->isUsable = isUsable;
                menuLine += 1;
            }
        }
        previousEntry = entryNumber;
    }
    while (previousEntry < 0x40);
    mrPackModeBAppendLatchRecords(battleSlotRecords, activeSlotCount);
    scenePlaneSelect(5);
    sceneStateDispatch(targetingSlotGet(battleUnit, BATTLE_MENU_BATTLE_SLOT)->line);
}

/* Returns the entry id picked in the battle slot menu (0 when the line is not usable) and targets it. */
s8 vpadBattleSlotMenuSelect(BattleUnit *battleUnit) {
    s32 menuIndex;

    menuIndex = vpadMenuInput();
    if (battleSlotRecords[menuIndex].isUsable != 0) {
        targetingSlotSet(battleUnit, BATTLE_MENU_BATTLE_SLOT, menuIndex, gVPadSlotIds[menuIndex]);
        return gVPadSlotIds[menuIndex];
    }
    return 0;
}

void battleFlagClearC(void) {
    stateFlag0002ClearAndReset();
}

/* One line of the action menu: a VPadMenuSlot with the level added. */
typedef struct BattleSlotLevelRecord {
    char *name;                         /* +0x00 */
    char *help;                         /* +0x04 */
    s32 cost;                           /* +0x08 */
    s32 level;                          /* +0x0C */
    s32 isUsable;                       /* +0x10 */
} BattleSlotLevelRecord;

/* The action menu lines (vpadActionMenuBuild). */
extern BattleSlotLevelRecord gVPadActionSlots[];

s32 mrPackModeBAppendWideRecords();

/* Builds the action menu: each held action key (ids 1..0x36) becomes a line. Ids 0x11 and 0x15 take the slot
 * level, the others the clamped level. */
void vpadActionMenuBuild(BattleUnit *battleUnit)
{
    s32 actionNumber;
    s32 lineCount;
    s32 cost;
    s32 level;
    s32 i;

    lineCount = 0;
    /* kept: action ids 1..0x36 (the lineCount is not proven as a table size). */
    for (i = 0; i < 0x36; i++) {
        actionNumber = i + 1;
        if (battleActionKeyIsHeld(battleUnit->stats->lookupKey, actionNumber) != 0) {
            cost = entryCostGet(battleUnit, battleActionEntryGet(actionNumber));
            if (actionNumber == 0x11 || actionNumber == 0x15) {
                level = slotLevelGet(battleUnit->stats->lookupKey);
            } else {
                level = battleGetClampedLevel(battleUnit->stats->lookupKey, actionNumber);
            }
            gVPadActionSlots[lineCount].name = battleActionEntryTextGet(actionNumber, 0);
            gVPadActionSlots[lineCount].help = battleActionEntryTextGet(actionNumber, 1);
            gVPadActionSlots[lineCount].cost = cost;
            gVPadActionSlots[lineCount].level = level;
            gVPadActionSlots[lineCount].isUsable = unitStockSlotUsable(battleUnit, actionNumber);
            gVPadSlotIds[lineCount] = actionNumber;
            lineCount++;
        }
    }
    mrPackModeBAppendWideRecords(gVPadActionSlots, lineCount);
    scenePlaneSelect(4);
    sceneStateDispatch(targetingSlotGet(battleUnit, BATTLE_MENU_ACTION)->line);
}

/* Returns the action id picked in the action menu (0 when the line is not usable) and targets it. */
s8 vpadActionMenuSelect(BattleUnit *battleUnit) {
    s32 menuIndex;

    menuIndex = vpadMenuInputVertical();
    if (gVPadActionSlots[menuIndex].isUsable != 0) {
        targetingSlotSet(battleUnit, BATTLE_MENU_ACTION, menuIndex, gVPadSlotIds[menuIndex]);
        return gVPadSlotIds[menuIndex];
    }
    return 0;
}

void battleFlagClearD(void) {
    stateFlag0002ClearAndReset();
}

/* Unit keys of the reserve panels (vpadReservePanelsUpdate). */
static s32 battleSlotValues[10];

void sceneSlotParamApply(int slotIndex, VPadStatSnapshot *slotParams);

/* Applies an empty snapshot to the four panel scene slots from BATTLE_PANEL_SCENE_SLOT_BASE, then one snapshot per
 * reserve unit of battleSlotValues. Selects plane 7. */
void vpadReservePanelsUpdate(BattleUnit *battleUnit)
{
    VPadStatSnapshot snapshot;
    BattleUnit reserveUnit;
    s32 i;
    s32 reserveCount;
    s32 reserveIndex;
    s32 panelIndex;
    BattleStats *reserveStats;

    snapshot.name = 0;
    for (i = 0; i < 4; i++) {
        sceneSlotParamApply(i + BATTLE_PANEL_SCENE_SLOT_BASE, &snapshot);
    }

    panelIndex = 0;
    reserveCount = reserveMembersGet(battleUnit, battleSlotValues);
    for (reserveIndex = 0; reserveIndex < reserveCount; reserveIndex++) {
        if (battleSlotValues[reserveIndex] != 0) {
            reserveStats = battleEntryFindByKey(battleSlotValues[reserveIndex]);
            if (reserveStats == 0) {
                reserveStats = battleEntrySlot(battleSlotValues[reserveIndex]);
            }
            reserveUnit.stats = reserveStats;
            vpadStatSnapshotFill(&reserveUnit, &snapshot);
            sceneSlotParamApply(panelIndex + BATTLE_PANEL_SCENE_SLOT_BASE, &snapshot);
            panelIndex++;
        }
    }

    scenePlaneSelect(7);
}

/* Returns the battleSlotValues entry at the vertical menu cursor. */
s32 activeSlotGetValue(BattleUnit *battleUnit) {
    s32 menuIndex;

    menuIndex = vpadMenuInputVertical();
    return battleSlotValues[menuIndex];
}

void battleFlagClearE(void) {
    stateFlag0002ClearAndReset();
}

/* Builds the small menu from the robo key table of the unit: keys 0..6 (kept: limit 7) that are nonzero. */
void buildSmallSlotTable(BattleUnit *battleUnit)
{
    s16 chunkedId;
    char *nameText;
    s32 keyIndex;
    s32 smallSlotCount;
    s8 *slotIdEntry;
    s16 *slotIdSource;
    VPadMenuSlot *menuLine;
    menuLine = battleSlotRecords;
    keyIndex = 0;
    smallSlotCount = 0;
    do
    {
        /* element address kept in a pointer local: base first, as in the original */
        slotIdSource = roboKeyTableGet(battleUnit->stats->lookupKey) + keyIndex;
        chunkedId = *slotIdSource;
        if (chunkedId != 0)
        {
            nameText = battleChunkedEntryTextGet(chunkedId, 0);
            menuLine->help = 0;
            menuLine->name = nameText;
            slotIdEntry = &gVPadSlotIds[smallSlotCount];
            menuLine->cost = 0;
            smallSlotCount += 1;
            menuLine->isUsable = 1;
            menuLine += 1;
            *slotIdEntry = keyIndex;
        }
        keyIndex += 1;
    }
    while (keyIndex < 7);
    mrPackModeBAppendLatchRecords(battleSlotRecords, smallSlotCount);
    scenePlaneSelect(4);
}

/* Returns the 1-based entry at the vertical menu cursor, 0 when the line is not usable. */
s32 activeSlotGetNumber(BattleUnit *battleUnit) {
    s32 menuIndex;

    menuIndex = vpadMenuInputVertical();
    if (battleSlotRecords[menuIndex].isUsable == 0) {
        return 0;
    }
    return gVPadSlotIds[menuIndex] + 1;
}

void battleFlagClearF(void) {
    stateFlag0002ClearAndReset();
}

/* Shows the name text of one command on the scene layout. action->kind picks the table: 0 chunked (robo key
 * table), BATTLE_MENU_ITEM, BATTLE_MENU_SLOT, BATTLE_MENU_BATTLE_SLOT, BATTLE_MENU_ACTION. drawFlagB follows the
 * block phase. */
void unitShowCommandName(BattleUnit *battleUnit, s32 entryNumber, CombatCommand *action)
{
    char *text;
    s32 drawFlagB;
    s16 *keyEntry;

    switch (action->kind) {
    case 0:
        keyEntry = roboKeyTableGet(battleUnit->stats->lookupKey) + entryNumber;
        text = battleChunkedEntryTextGet(*keyEntry, 0);
        break;
    case BATTLE_MENU_ITEM:
        text = battleItemEntryTextGet(entryNumber, 0);
        break;
    case BATTLE_MENU_SLOT:
        text = battleSlotEntryTextGet(entryNumber, 0);
        break;
    case BATTLE_MENU_ACTION:
        text = battleActionEntryTextGet(entryNumber, 0);
        break;
    case BATTLE_MENU_BATTLE_SLOT:
        text = battleSlotTextGet(entryNumber, 0);
        break;
    default:
        text = 0;
        break;
    }
    if (text == 0) {
        return;
    }
    switch (battleRecordBlockGet()->phase) {
    case 1:
        drawFlagB = 3;
        break;
    case 2:
        drawFlagB = 2;
        break;
    case 3:
        drawFlagB = 1;
        break;
    default:
        drawFlagB = 0;
        break;
    }
    sceneStateSetup(text, drawFlagB, (battleUnit->stats->lookupKey < BATTLE_UNIT_COUNT) ? 2 : 1);
}

/* .bss: the uninitialized data of this file, in address order. */
VPadMenuSlot battleSlotRecords[256];
BattleSlotLevelRecord gVPadActionSlots[256];
s8 gVPadSlotIds[256];
static s32 battleSlotValues[10];
u64 gTargetingSlotTable[15];
u64 gTargetingSharedSlot[1];
