/*
 * OV02 original TU 46: 0x00a92030..0x00a92900 (10 functions)
 */
#include "common.h"
#include "ov02/tu043.h"
#include "ov02/tu030.h"
#include "ov02/tu017.h"
#include "ov02/boost_gauge.h"
#include "ov02/tu048.h"
#include "ov02/tu003.h"
#include "ov02/tu046.h"
#include "ov02/tu071.h"
#include "ov02/tu060.h"


/* Placement record read by unitPlaceAt: placed unit slot and two position floats. */
typedef struct UnitPlaceRecord {
    u8 unk_00[4];
    s32 placedUnitSlot;                 /* +0x04 */
    u8 unk_08[4];
    f32 positionX;                      /* +0x0C */
    f32 positionY;                      /* +0x10 */
} UnitPlaceRecord;

s32 unitStepSendPairA(s32 unused_arg0, BattleCommand *actionRecord) {
    actionDispatchDefault(actionRecord->value, actionRecord->argument);
    return 1;
}

s32 battleClearEntryFlags(void);
s32 unitModelBind(s32 unit, s32 unitIndex);
s32 unitPlayerCreate(s32 unitIndex);
s32 unitSetPositionPercent(s32 unit, s32 firstPercent, s32 secondPercent);
s32 unitSetTargetPercent(s32 unit, s32 firstPercent, s32 secondPercent);
s32 unitSetFacing(s32 unit, f32 angle);
s32 unitSetDrawFlagTree(s32 unit);
s32 unitRefreshPhase(s32 unit);

s32 unitPlaceAt(s32 unused_arg0, UnitPlaceRecord *placeRecord)
{
    f32 xScaled;
    f32 yScaled;
    s32 placedUnitIndex;
    s32 battleUnit;
    s32 yInt;
    s32 xInt;

    placedUnitIndex = placeRecord->placedUnitSlot;
    xScaled = placeRecord->positionX * 100.0f;
    yScaled = placeRecord->positionY * 100.0f;
    battleUnit = unitPlayerCreate(placedUnitIndex);
    yInt = yScaled;
    xInt = xScaled;
    unitSetTargetPercent(battleUnit, xInt, yInt);
    unitSetPositionPercent(battleUnit, xInt, yInt);
    unitSetFacing(battleUnit, PI_F);
    soundSlotSystemInit();
    if (unitModelBind(battleUnit, placedUnitIndex) != 0)
    {
        unitRefreshPhase(battleUnit);
        unitSetDrawFlagTree(battleUnit);
        battleClearEntryFlags();
    }
    do { return 1; } while (0);
}

s32 func_001B60B8(s32 slot);
s32 unitStepCanAdvance(void) {
    if (soundSlotPrimaryActive() != 0) {
        return 0;
    }
    return func_001B60B8(3) == 0;
}

s32 unitStepSendPairB(s32 unused_arg0, BattleCommand *actionRecord) {
    actionModelLoad(actionRecord->value, actionRecord->argument);
    return 1;
}

s32 actionModelBind(s32 id, s32 kind, s32 value);
s32 monsAttachActor(s32 id, s32 value);

s32 unitActionApply(s32 unused_arg0, BattleCommand *actionRecord)
{
    s32 actorId;
    s32 actionValue;
    s32 actionKind;

    actorId = actionRecord->target;
    actionValue = actionRecord->argument;
    actionKind = actionRecord->value;
    if (actionKind == 5)
    {
        monsAttachActor(actorId, actionValue);
    }
    actionModelBind(actorId, actionKind, actionValue);
    return 1;
}

s32 unitStepHasPending(void) {
    return soundSlotLoadUpdate() != 0;
}

void battleUnitRefreshActionCode(BattleUnit *battleUnit);
void unitClearDrawFlagTree(BattleUnit *battleUnit);
s32 unitTblGet(s32 side, BattleUnit ***table);

s32 unitActionInitFromTable(s32 unused_arg0, BattleCommand *actionRecord) {
    BattleUnit **battleUnitTable;
    BattleUnit *battleUnit;

    unitTblGet(2, &battleUnitTable);
    battleUnit = battleUnitTable[actionRecord->argument];
    battleUnitRefreshActionCode(battleUnit);
    unitClearDrawFlagTree(battleUnit);
    return 1;
}

extern s32 gMenuUnitKeys[32];

extern struct BattleUnit *battleUnitGet(int index);

extern void menuWepSpPanelApplySlots(s32 *list);

extern void *memset(void *destination, int value, unsigned int count);

s32 menuWepSpPanelSetUnits(void)
{
    s32 *dst;
    s32 i;
    struct BattleUnit *unit;

    memset(gMenuUnitKeys, 0, 0x80);
    dst = gMenuUnitKeys;
    for (i = 0; i < battleUnitCount(); i++)
    {
        unit = battleUnitGet(i);
        if (unit != 0)
        {
            *dst = unit->lookupKeyRecord->lookupKey;
            dst++;
        }
    }
    menuWepSpPanelApplySlots(gMenuUnitKeys);
    boostGaugeUpdateMax(0);
    return 1;
}

/* The entry lists of a unit's stats record. */

void unitApplyEquippedItems(BattleUnitSide *unit)
{
    s32 i;
    s32 j;
    s32 entry;
    s32 item;

    if (unit->stats->lookupKey >= 1 && unit->stats->lookupKey <= 12) {
        for (i = 0; i < 3; i++) {
            entry = unit->stats->targetEntries[i];
            if (entry != 0) {
                for (j = 0; j < 4; j++) {
                    item = ov02TargetEntryGet(entry)->items[j];
                    if (item != 0) {
                        unitApplyPoolItem(unit, item);
                    }
                }
            }
        }
        for (i = 1; i < 0x78; i++) {
            if (ov02ExpRecordFlagIsSet(unit->stats->lookupKey, i) != 0) {
                unitApplyPoolItem(unit, i);
            }
        }
    } else if (unit->stats->lookupKey >= 13 && unit->stats->lookupKey <= 17) {
        for (i = 0; i < 10; i++) {
            entry = unit->stats->motionEntries[i];
            if (entry != 0) {
                for (j = 0; j < 4; j++) {
                    item = ov02MotionEntryGet(entry)->items[j];
                    if (item != 0) {
                        unitApplyPoolItem(unit, item);
                    }
                }
            }
        }
    } else if (unit->stats->lookupKey >= 0x12) {
        for (i = 0; i < 3; i++) {
            item = unit->stats->extraEntries[i];
            if (item != 0) {
                unitApplyPoolItem(unit, item);
            }
        }
    }
}

void unitApplyPoolItem(BattleUnitSide *unit, s32 item)
{
    ItemPoolEntry *entry;
    BattleStats *stats;
    s32 value;
    s32 limit;
    s32 value2;
    s32 mask;
    s32 index;

    entry = ov02PoolEntryGet(item);
    if (entry == 0) {
        return;
    }
    stats = unit->stats;
    switch (entry->kind) {
    case 1:
        value = entry->value;
        if (entry->flags & 0x1) {
            stats->physAttack += value;
            if (stats->physAttack < 0) {
                stats->physAttack = 0;
            } else if (stats->physAttack >= 1000) {
                stats->physAttack = 999;
            }
        }
        if (entry->flags & 0x2) {
            stats->physDefence += value;
            if (stats->physDefence < 0) {
                stats->physDefence = 0;
            } else if (stats->physDefence >= 1000) {
                stats->physDefence = 999;
            }
        }
        if (entry->flags & 0x4) {
            value2 = stats->hitRate + value;
            if (value2 < 0) {
                value2 = 0;
            } else {
                value2 = (value2 > 99) ? 99 : value2;
            }
            stats->hitRate = value2;
        }
        if (entry->flags & 0x8) {
            value2 = stats->evadeRate + value;
            if (value2 < 0) {
                value2 = 0;
            } else {
                value2 = (value2 > 99) ? 99 : value2;
            }
            stats->evadeRate = value2;
        }
        if (entry->flags & 0x10) {
            stats->magAttack += value;
            if (stats->magAttack < 0) {
                stats->magAttack = 0;
            } else if (stats->magAttack >= 1000) {
                stats->magAttack = 999;
            }
        }
        if (entry->flags & 0x20) {
            stats->magDefence += value;
            if (stats->magDefence < 0) {
                stats->magDefence = 0;
            } else if (stats->magDefence >= 1000) {
                stats->magDefence = 999;
            }
        }
        if (entry->flags & 0x40) {
            value2 = stats->rollBias + value;
            if (value2 < 1) {
                value2 = 1;
            } else {
                value2 = (value2 > 99) ? 99 : value2;
            }
            stats->rollBias = value2;
        }
        if (entry->flags & 0x80) {
            value2 = stats->critRate + value;
            if (value2 < 1) {
                value2 = 1;
            } else {
                value2 = (value2 > 99) ? 99 : value2;
            }
            stats->critRate = value2;
        }
        if (entry->flags & 0x100) {
            stats->currentCap += value;
            if (stats->lookupKey < 13) {
                limit = 9999;
            } else if (stats->lookupKey < 0x12) {
                limit = 99999;
            } else {
                limit = 999999;
            }
            if (stats->currentCap < 0) {
                stats->currentCap = 0;
            } else if (stats->currentCap > limit) {
                stats->currentCap = limit;
            }
        }
        if (entry->flags & 0x200) {
            stats->secondaryCap += value;
            if (stats->secondaryCap < 0) {
                stats->secondaryCap = 0;
            } else if (stats->secondaryCap >= 1000) {
                stats->secondaryCap = 999;
            }
        }
        if (entry->flags & 0x400) {
            stats->maxBreak += value;
            if (stats->maxBreak < 0) {
                stats->maxBreak = 0;
            } else if (stats->maxBreak >= 1000) {
                stats->maxBreak = 999;
            }
        }
        if (entry->flags & 0x800) {
            stats->unk_86 += value;
            if (stats->unk_86 < 0) {
                stats->unk_86 = 0;
            } else if (stats->unk_86 >= 101) {
                stats->unk_86 = 100;
            }
        }
        break;
    case 4:
        index = flagsFirstSetBit(entry->value);
        if (stats->resist[index] < entry->flags) {
            stats->resist[index] = entry->flags;
        }
        break;
    case 5:
        mask = entry->value;
        if (entry->flags & 1) {
            stats->unk_28 |= mask;
        }
        if (entry->flags & 2) {
            stats->unk_24 |= mask;
        }
        break;
    }
}
