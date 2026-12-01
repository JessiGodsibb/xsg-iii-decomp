/*
 * OV02 original TU 22: 0x00a8a110..0x00a8abb0 (19 functions)
 */
#include "common.h"
#include "main/tu361.h"
#include "ov02/tu009.h"
#include "ov02/tu017.h"
#include "ov02/tu013.h"
#include "ov02/tu010.h"
#include "ov02/tu004.h"
#include "ov02/data_vpad.h"
#include "ov02/tu003.h"
#include "ov02/tu060.h"
#include "ov02/tu022.h"
#include "ov02/calc.h"
#include "ov02/tu005.h"
#include "ov02/tu019.h"

extern s8 gVPadSlotIds[];
s32 scenePlaneSelect(s32 mode);
s32 func_002AC498();
s32 sceneStateDispatch();

extern VPadMenuSlot battleSlotRecords[];

void buildActiveSlotTable(BattleUnit *battleUnit)
{
    s32 battleSlotNumber;
    s32 previousSlot;
    s32 activeSlotCount;
    char *primaryHandle;
    char *secondaryHandle;
    s32 slotCost;
    s32 isUsable;
    CombatCommand *battleSlotItem;
    VPadMenuSlot *battleSlotRecord;
    activeSlotCount = 0;
    previousSlot = 0;
    battleSlotRecord = battleSlotRecords;
    do
    {
        battleSlotNumber = previousSlot + 1;
        if (ov02ItemFlagIsSet(battleUnit->stats->lookupKey, battleSlotNumber) != 0)
        {
            battleSlotItem = ov02ItemEntryGet(battleSlotNumber);
            slotCost = entryCostGet(battleUnit, battleSlotItem);
            primaryHandle = ov02ItemEntryTextGet(battleSlotNumber, 0);
            battleSlotRecord->name = primaryHandle;
            secondaryHandle = ov02ItemEntryTextGet(battleSlotNumber, 1);
            battleSlotRecord->cost = slotCost;
            battleSlotRecord->help = secondaryHandle;
            isUsable = unitSlotUsable(battleUnit, battleSlotNumber);
            gVPadSlotIds[activeSlotCount] = battleSlotNumber;
            activeSlotCount += 1;
            battleSlotRecord->isUsable = isUsable;
            battleSlotRecord += 1;
        }
        previousSlot = battleSlotNumber;
    }
    while (previousSlot < 0x58);
    func_002AC498(battleSlotRecords, activeSlotCount);
    scenePlaneSelect(2);
    sceneStateDispatch(targetingSlotGet(battleUnit, 1)->line);
}

s8 vpadItemMenuSelect(BattleUnit *unit)
{
    s32 index;

    index = vpadMenuInput();
    if (battleSlotRecords[index].isUsable != 0) {
        targetingSlotSet(unit, 1, index, gVPadSlotIds[index]);
        return gVPadSlotIds[index];
    }
    return 0;
}

void stateFlag0002ClearAndReset(void);

void battleFlagClearA(void) {
    stateFlag0002ClearAndReset();
}

void vpadSlotMenuBuild(BattleUnit *battleUnit)
{
    s32 battleSlotNumber;
    s32 previousSlot;
    s32 activeSlotCount;
    char *primaryHandle;
    char *secondaryHandle;
    s32 slotCost;
    s32 isUsable;
    CombatCommand *battleSlotItem;
    VPadMenuSlot *battleSlotRecord;
    activeSlotCount = 0;
    previousSlot = 0;
    battleSlotRecord = battleSlotRecords;
    do
    {
        battleSlotNumber = previousSlot + 1;
        if (ov02SlotFlagIsSet(battleUnit->stats->lookupKey, battleSlotNumber) != 0)
        {
            battleSlotItem = ov02SlotEntryGet(battleSlotNumber);
            slotCost = entryCostGet(battleUnit, battleSlotItem);
            primaryHandle = ov02SlotEntryTextGet(battleSlotNumber, 0);
            battleSlotRecord->name = primaryHandle;
            secondaryHandle = ov02SlotEntryTextGet(battleSlotNumber, 1);
            battleSlotRecord->cost = slotCost;
            battleSlotRecord->help = secondaryHandle;
            isUsable = unitRecordSlotUsable(battleUnit, battleSlotNumber);
            gVPadSlotIds[activeSlotCount] = battleSlotNumber;
            activeSlotCount += 1;
            battleSlotRecord->isUsable = isUsable;
            battleSlotRecord += 1;
        }
        previousSlot = battleSlotNumber;
    }
    while (previousSlot < 0x57);
    func_002AC498(battleSlotRecords, activeSlotCount);
    scenePlaneSelect(3);
    sceneStateDispatch(targetingSlotGet(battleUnit, 2)->line);
}

s8 vpadSlotMenuSelect(BattleUnit *battleUnit)
{
    s32 battleSlotIndex;

    battleSlotIndex = vpadMenuInput();
    if (battleSlotRecords[battleSlotIndex].isUsable != 0)
    {
        targetingSlotSet(battleUnit, 2, battleSlotIndex, gVPadSlotIds[battleSlotIndex]);
        return gVPadSlotIds[battleSlotIndex];
    }
    return 0;
}

void battleFlagClearB(void) {
    stateFlag0002ClearAndReset();
}

void vpadBattleSlotMenuBuild(BattleUnit *battleUnit)
{
    s32 battleSlotNumber;
    s32 previousSlot;
    s32 activeSlotCount;
    char *primaryHandle;
    char *secondaryHandle;
    s32 slotCost;
    s32 isUsable;
    VPadMenuSlot *battleSlotRecord;

    activeSlotCount = 0;
    previousSlot = 0;
    battleSlotRecord = battleSlotRecords;
    do
    {
        battleSlotNumber = previousSlot + 1;
        slotCost = ov02ItemCountGet(battleSlotNumber);
        if (slotCost > 0)
        {
            if ((ov02BattleSlotGet(battleSlotNumber)->readyFlags & 0xA) == 0xA)
            {
                primaryHandle = ov02BattleSlotTextGet(battleSlotNumber, 0);
                battleSlotRecord->name = primaryHandle;
                secondaryHandle = ov02BattleSlotTextGet(battleSlotNumber, 1);
                battleSlotRecord->cost = slotCost;
                battleSlotRecord->help = secondaryHandle;
                isUsable = unitStatUsable(battleUnit, battleSlotNumber);
                gVPadSlotIds[activeSlotCount] = battleSlotNumber;
                activeSlotCount += 1;
                battleSlotRecord->isUsable = isUsable;
                battleSlotRecord += 1;
            }
        }
        previousSlot = battleSlotNumber;
    }
    while (previousSlot < 0x40);
    func_002AC498(battleSlotRecords, activeSlotCount);
    scenePlaneSelect(5);
    sceneStateDispatch(targetingSlotGet(battleUnit, 3)->line);
}

s8 vpadBattleSlotMenuSelect(BattleUnit *unit) {
    s32 index;

    index = vpadMenuInput();
    if (battleSlotRecords[index].isUsable != 0) {
        targetingSlotSet(unit, 3, index, gVPadSlotIds[index]);
        return gVPadSlotIds[index];
    }
    return 0;
}

void battleFlagClearC(void) {
    stateFlag0002ClearAndReset();
}

typedef struct BattleSlotLevelRecord {
    char *name;                         /* +0x00 */
    char *help;                         /* +0x04 */
    s32 cost;                           /* +0x08 */
    s32 level;                          /* +0x0C */
    s32 isUsable;                       /* +0x10 */
} BattleSlotLevelRecord;

extern BattleSlotLevelRecord gVPadActionSlots[];

s32 func_002AC520();

void vpadActionMenuBuild(BattleUnit *battleUnit)
{
    s32 number;
    s32 count;
    s32 cost;
    s32 level;
    s32 i;

    count = 0;
    for (i = 0; i < 0x36; i++) {
        number = i + 1;
        if (ov02ActionKeyIsHeld(battleUnit->stats->lookupKey, number) != 0) {
            cost = entryCostGet(battleUnit, ov02ActionEntryGet(number));
            if (number == 0x11 || number == 0x15) {
                level = ov02SlotLevelGet(battleUnit->stats->lookupKey);
            } else {
                level = ov02GetClampedLevel(battleUnit->stats->lookupKey, number);
            }
            gVPadActionSlots[count].name = ov02ActionEntryTextGet(number, 0);
            gVPadActionSlots[count].help = ov02ActionEntryTextGet(number, 1);
            gVPadActionSlots[count].cost = cost;
            gVPadActionSlots[count].level = level;
            gVPadActionSlots[count].isUsable = unitStockSlotUsable(battleUnit, number);
            gVPadSlotIds[count] = number;
            count++;
        }
    }
    func_002AC520(gVPadActionSlots, count);
    scenePlaneSelect(4);
    sceneStateDispatch(targetingSlotGet(battleUnit, 4)->line);
}

s8 vpadActionMenuSelect(BattleUnit *unit) {
    s32 battleSlotIndex;

    battleSlotIndex = vpadMenuInputVertical();
    if (gVPadActionSlots[battleSlotIndex].isUsable != 0) {
        targetingSlotSet(unit, 4, battleSlotIndex, gVPadSlotIds[battleSlotIndex]);
        return gVPadSlotIds[battleSlotIndex];
    }
    return 0;
}

void battleFlagClearD(void) {
    stateFlag0002ClearAndReset();
}

extern s32 battleSlotValues[];

void sceneSlotParamApply(int slotIndex, VPadStatSnapshot *slotParams);

void vpadReservePanelsUpdate(BattleUnit *battleUnit)
{
    VPadStatSnapshot snapshot;
    BattleUnit unit;
    s32 i;
    s32 count;
    s32 k;
    s32 j;
    BattleStats *entry;

    snapshot.name = 0;
    for (i = 0; i < 4; i++) {
        sceneSlotParamApply(i + 6, &snapshot);
    }

    j = 0;
    count = reserveMembersGet(battleUnit, battleSlotValues);
    for (k = 0; k < count; k++) {
        if (battleSlotValues[k] != 0) {
            entry = battleEntryFindByKey(battleSlotValues[k]);
            if (entry == 0) {
                entry = battleEntrySlot(battleSlotValues[k]);
            }
            unit.stats = entry;
            vpadStatSnapshotFill(&unit, &snapshot);
            sceneSlotParamApply(j + 6, &snapshot);
            j++;
        }
    }

    scenePlaneSelect(7);
}

s32 activeSlotGetValue(BattleUnit *unit) {
    s32 battleSlotIndex;

    battleSlotIndex = vpadMenuInputVertical();
    return battleSlotValues[battleSlotIndex];
}

void battleFlagClearE(void) {
    stateFlag0002ClearAndReset();
}

void buildSmallSlotTable(BattleUnit *battleUnit)
{
    s16 slot_id;
    char *primaryHandle;
    s32 battleSlotIndex;
    s32 smallSlotCount;
    s8 *slot_ids_entry;
    s16 *slotIdSource;
    VPadMenuSlot *battleSlotRecord;
    battleSlotRecord = battleSlotRecords;
    battleSlotIndex = 0;
    smallSlotCount = 0;
    do
    {
        /* element address kept in a pointer local: base first, as in the original */
        slotIdSource = roboKeyTableGet(battleUnit->stats->lookupKey) + battleSlotIndex;
        slot_id = *slotIdSource;
        if (slot_id != 0)
        {
            primaryHandle = ov02ChunkedEntryTextGet(slot_id, 0);
            battleSlotRecord->help = 0;
            battleSlotRecord->name = primaryHandle;
            slot_ids_entry = &gVPadSlotIds[smallSlotCount];
            battleSlotRecord->cost = 0;
            smallSlotCount += 1;
            battleSlotRecord->isUsable = 1;
            battleSlotRecord += 1;
            *slot_ids_entry = battleSlotIndex;
        }
        battleSlotIndex += 1;
    }
    while (battleSlotIndex < 7);
    func_002AC498(battleSlotRecords, smallSlotCount);
    scenePlaneSelect(4);
}

s32 activeSlotGetNumber(BattleUnit *unit) {
    s32 battleSlotIndex;

    battleSlotIndex = vpadMenuInputVertical();
    if (battleSlotRecords[battleSlotIndex].isUsable == 0) {
        return 0;
    }
    return gVPadSlotIds[battleSlotIndex] + 1;
}

void battleFlagClearF(void) {
    stateFlag0002ClearAndReset();
}

void unitShowCommandName(BattleUnit *battleUnit, s32 slotIndex, CombatCommand *action)
{
    char *text;
    s32 state;
    s16 *keys;

    switch (action->kind) {
    case 0:
        keys = roboKeyTableGet(battleUnit->stats->lookupKey) + slotIndex;
        text = ov02ChunkedEntryTextGet(*keys, 0);
        break;
    case 1:
        text = ov02ItemEntryTextGet(slotIndex, 0);
        break;
    case 2:
        text = ov02SlotEntryTextGet(slotIndex, 0);
        break;
    case 4:
        text = ov02ActionEntryTextGet(slotIndex, 0);
        break;
    case 3:
        text = ov02BattleSlotTextGet(slotIndex, 0);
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
        state = 3;
        break;
    case 2:
        state = 2;
        break;
    case 3:
        state = 1;
        break;
    default:
        state = 0;
        break;
    }
    sceneStateSetup(text, state, (battleUnit->stats->lookupKey < BATTLE_UNIT_COUNT) ? 2 : 1);
}
