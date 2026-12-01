/*
 * OV02 original TU 22: 0x00a8a110..0x00a8abb0 (19 functions)
 */
#include "common.h"
#include "ov02/tu009.h"
#include "ov02/tu017.h"
#include "ov02/tu013.h"
#include "ov02/tu010.h"
#include "ov02/tu004.h"
#include "ov02/data_vpad.h"
#include "ov02/tu003.h"
#include "ov02/tu060.h"

extern s8 gVPadSlotIds[];
s32 scenePlaneSelect(s32 mode);
s32 func_002AC498();
s32 sceneStateDispatch();
s8 entryCostGet(BattleUnitSide *unit, CombatCommand *costEntry);
u8 *ov02ItemEntryTextGet(s32 entryNumber, s32 field);
s32 * targetingSlotGet();

/* One 0x10-byte record of the slot tables built by buildActiveSlotTable and buildSmallSlotTable. */
typedef struct BattleSlotRecord {
    s32 primaryHandle;             /* 0x0 */
    s32 secondaryHandle;   /* 0x4 */
    s32 slotCost;              /* 0x8 */
    s32 isUsable;              /* 0xC */
} BattleSlotRecord;

extern BattleSlotRecord battleSlotRecords[];

void buildActiveSlotTable(BattleUnit *battleUnit)
{
    s32 battleSlotNumber;
    s32 previousSlot;
    s32 activeSlotCount;
    s32 primaryHandle;
    s32 secondaryHandle;
    s32 slotCost;
    s32 isUsable;
    s32 battleSlotItem;
    BattleSlotRecord *battleSlotRecord;
    s32 *sceneStateTable;
    activeSlotCount = 0;
    previousSlot = 0;
    battleSlotRecord = battleSlotRecords;
    do
    {
        battleSlotNumber = previousSlot + 1;
        if (ov02ItemFlagIsSet(battleUnit->lookupKeyRecord->lookupKey, battleSlotNumber) != 0)
        {
            battleSlotItem = (s32) ov02ItemEntryGet(battleSlotNumber);
            slotCost = entryCostGet((BattleUnitSide *) battleUnit, (CombatCommand *) battleSlotItem);
            primaryHandle = (s32) ov02ItemEntryTextGet(battleSlotNumber, 0);
            battleSlotRecord->primaryHandle = primaryHandle;
            secondaryHandle = (s32) ov02ItemEntryTextGet(battleSlotNumber, 1);
            battleSlotRecord->slotCost = slotCost;
            battleSlotRecord->secondaryHandle = secondaryHandle;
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
    sceneStateTable = targetingSlotGet(battleUnit, 1);
    sceneStateDispatch(*sceneStateTable);
}

s32 targetingSlotSet(s32, s32, s32, s8);

s8 vpadItemMenuSelect(s32 arg0)
{
    s32 index;

    index = vpadMenuInput();
    if (battleSlotRecords[index].isUsable != 0) {
        targetingSlotSet(arg0, 1, index, gVPadSlotIds[index]);
        return gVPadSlotIds[index];
    }
    return 0;
}

void stateFlag0002ClearAndReset(void);

void battleFlagClearA(void) {
    stateFlag0002ClearAndReset();
}

s32 ov02SlotEntryTextGet(s32, s32);

s32 unitRecordSlotUsable(BattleUnit *, s32);

void vpadSlotMenuBuild(BattleUnit *battleUnit)
{
    s32 battleSlotNumber;
    s32 previousSlot;
    s32 activeSlotCount;
    s32 primaryHandle;
    s32 secondaryHandle;
    s32 slotCost;
    s32 isUsable;
    s32 battleSlotItem;
    BattleSlotRecord *battleSlotRecord;
    s32 *sceneStateTable;
    activeSlotCount = 0;
    previousSlot = 0;
    battleSlotRecord = battleSlotRecords;
    do
    {
        battleSlotNumber = previousSlot + 1;
        if (ov02SlotFlagIsSet(battleUnit->lookupKeyRecord->lookupKey, battleSlotNumber) != 0)
        {
            battleSlotItem = (s32) ov02SlotEntryGet(battleSlotNumber);
            slotCost = entryCostGet((BattleUnitSide *) battleUnit, (CombatCommand *) battleSlotItem);
            primaryHandle = ov02SlotEntryTextGet(battleSlotNumber, 0);
            battleSlotRecord->primaryHandle = primaryHandle;
            secondaryHandle = ov02SlotEntryTextGet(battleSlotNumber, 1);
            battleSlotRecord->slotCost = slotCost;
            battleSlotRecord->secondaryHandle = secondaryHandle;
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
    sceneStateTable = targetingSlotGet(battleUnit, 2);
    sceneStateDispatch(*sceneStateTable);
}

s8 vpadSlotMenuSelect(BattleUnit *battleUnit)
{
    s32 battleSlotIndex;

    battleSlotIndex = vpadMenuInput();
    if (battleSlotRecords[battleSlotIndex].isUsable != 0)
    {
        targetingSlotSet((s32) battleUnit, 2, battleSlotIndex, gVPadSlotIds[battleSlotIndex]);
        return gVPadSlotIds[battleSlotIndex];
    }
    return 0;
}

void battleFlagClearB(void) {
    stateFlag0002ClearAndReset();
}

s32 ov02BattleSlotTextGet(s32 slotNumber, s32 secondaryIndex);

void vpadBattleSlotMenuBuild(BattleUnit *battleUnit)
{
    s32 battleSlotNumber;
    s32 previousSlot;
    s32 activeSlotCount;
    s32 primaryHandle;
    s32 secondaryHandle;
    s32 slotCost;
    s32 isUsable;
    BattleSlotRecord *battleSlotRecord;
    s32 *sceneStateTable;

    activeSlotCount = 0;
    previousSlot = 0;
    battleSlotRecord = battleSlotRecords;
    do
    {
        battleSlotNumber = previousSlot + 1;
        slotCost = ov02BattleSlotCountGet(battleSlotNumber);
        if (slotCost > 0)
        {
            if ((ov02BattleSlotGet(battleSlotNumber)->readyFlags & 0xA) == 0xA)
            {
                primaryHandle = ov02BattleSlotTextGet(battleSlotNumber, 0);
                battleSlotRecord->primaryHandle = primaryHandle;
                secondaryHandle = ov02BattleSlotTextGet(battleSlotNumber, 1);
                battleSlotRecord->slotCost = slotCost;
                battleSlotRecord->secondaryHandle = secondaryHandle;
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
    sceneStateTable = targetingSlotGet(battleUnit, 3);
    sceneStateDispatch(*sceneStateTable);
}

s8 vpadBattleSlotMenuSelect(s32 arg0) {
    s32 index;

    index = vpadMenuInput();
    if (battleSlotRecords[index].isUsable != 0) {
        targetingSlotSet(arg0, 3, index, gVPadSlotIds[index]);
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

s32 ov02GetClampedLevel(s32, s32);

s32 unitStockSlotUsable(BattleUnit *, s32);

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
        if (ov02ActionKeyIsHeld(battleUnit->lookupKeyRecord->lookupKey, number) != 0) {
            cost = entryCostGet((BattleUnitSide *) battleUnit, ov02ActionEntryGet(number));
            if (number == 0x11 || number == 0x15) {
                level = ov02SlotLevelGet(battleUnit->lookupKeyRecord->lookupKey);
            } else {
                level = ov02GetClampedLevel(battleUnit->lookupKeyRecord->lookupKey, number);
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
    sceneStateDispatch(*targetingSlotGet(battleUnit, 4));
}

s8 vpadActionMenuSelect(s32 arg0) {
    s32 battleSlotIndex;

    battleSlotIndex = vpadMenuInputVertical();
    if (gVPadActionSlots[battleSlotIndex].isUsable != 0) {
        targetingSlotSet(arg0, 4, battleSlotIndex, gVPadSlotIds[battleSlotIndex]);
        return gVPadSlotIds[battleSlotIndex];
    }
    return 0;
}

void battleFlagClearD(void) {
    stateFlag0002ClearAndReset();
}

typedef struct BattleSlotWorkBuffer {
    s32 unk_00;
    unsigned char unmodeled_04[0x40 - 0x04];
    unsigned char unk_40[0x2F0 - 0x40];
    s32 entry;
    unsigned char unmodeled_2F4[0x350 - 0x2F4];
} BattleSlotWorkBuffer;

extern s32 battleSlotValues[];

s32 func_00A839D0(BattleUnit *battleUnit, s32 *values);

s32 battleEntryFindByKey(s32 key);

s32 battleEntrySlot(s32 key);

void vpadStatSnapshotFill(void *dest, void *src);

void sceneSlotParamApply(s32 slotIndex, void *params);

void vpadReservePanelsUpdate(BattleUnit *battleUnit)
{
    BattleSlotWorkBuffer work;
    s32 i;
    s32 count;
    s32 k;
    s32 j;
    s32 entry;

    work.unk_00 = 0;
    for (i = 0; i < 4; i++) {
        sceneSlotParamApply(i + 6, &work);
    }

    j = 0;
    count = func_00A839D0(battleUnit, battleSlotValues);
    for (k = 0; k < count; k++) {
        if (battleSlotValues[k] != 0) {
            entry = battleEntryFindByKey(battleSlotValues[k]);
            if (entry == 0) {
                entry = battleEntrySlot(battleSlotValues[k]);
            }
            work.entry = entry;
            vpadStatSnapshotFill(work.unk_40, &work);
            sceneSlotParamApply(j + 6, &work);
            j++;
        }
    }

    scenePlaneSelect(7);
}

s32 activeSlotGetValue(void) {
    s32 battleSlotIndex;

    battleSlotIndex = vpadMenuInputVertical();
    return battleSlotValues[battleSlotIndex];
}

void battleFlagClearE(void) {
    stateFlag0002ClearAndReset();
}

u8 *roboKeyTableGet(s32 entryNumber);
u8 *ov02ChunkedEntryTextGet(s32 entryNumber, s32 field);

void buildSmallSlotTable(BattleUnit *battleUnit)
{
    s16 slot_id;
    s32 primaryHandle;
    s32 battleSlotIndex;
    s32 smallSlotCount;
    s8 *slot_ids_entry;
    s16 *slotIdSource;
    BattleSlotRecord *battleSlotRecord;
    battleSlotRecord = battleSlotRecords;
    battleSlotIndex = 0;
    smallSlotCount = 0;
    do
    {
        /* element address kept in a pointer local: base first, as in the original */
        slotIdSource = (s16 *) roboKeyTableGet(battleUnit->lookupKeyRecord->lookupKey) + battleSlotIndex;
        slot_id = *slotIdSource;
        if (slot_id != 0)
        {
            primaryHandle = (s32) ov02ChunkedEntryTextGet(slot_id, 0);
            battleSlotRecord->secondaryHandle = 0;
            battleSlotRecord->primaryHandle = primaryHandle;
            slot_ids_entry = &gVPadSlotIds[smallSlotCount];
            battleSlotRecord->slotCost = 0;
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

s32 activeSlotGetNumber(void) {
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

s32 sceneStateSetup(s32, s32, s32);

void unitShowCommandName(BattleUnit *battleUnit, s32 slotIndex, CombatCommand *action)
{
  s32 value;
  s32 state;
  s16 *keys;

  switch (action->kind)
  {
  case 0:
    keys = (s16 *) roboKeyTableGet(battleUnit->lookupKeyRecord->lookupKey) + slotIndex;
    value = (s32) ov02ChunkedEntryTextGet(*keys, 0);
    break;
  case 1:
    value = (s32) ov02ItemEntryTextGet(slotIndex, 0);
    break;
  case 2:
    value = ov02SlotEntryTextGet(slotIndex, 0);
    break;
  case 4:
    value = (s32) ov02ActionEntryTextGet(slotIndex, 0);
    break;
  case 3:
    value = ov02BattleSlotTextGet(slotIndex, 0);
    break;
  default:
    value = 0;
    break;
  }
  if (value == 0)
    return;

  switch (battleRecordBlockGet()->phase)
  {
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
  sceneStateSetup(value, state, (battleUnit->lookupKeyRecord->lookupKey < 0x12) ? 2 : 1);
}
