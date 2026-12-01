/*
 * OV02 original TU 4: 0x00a837c0..0x00a839a8 (5 functions)
 */
#include "common.h"
#include "ov02/tu009.h"
#include "ov02/tu052.h"
#include "ov02/boost_gauge.h"
#include "ov02/tu003.h"
#include "ov02/tu071.h"
#include "shared.h"

struct BattleUnit;

s32 unitCountCommandTargets(struct BattleUnit *unit, void *entry)
{
    Combatant request;

    request.unit = (BattleUnitSide *) unit;
    request.command = entry;
    return func_00A94DC0(&request, 0);
}

#include "main/xenoActor.h"
#include "ov02/tu060.h"
#include "ov02/tu009.h"

typedef signed char s8;
typedef int s32;

s32 entryCostGet();
s32 unitSlotUsable(BattleUnit *battleUnit, s32 itemNumber)
{
    CombatCommand *itemSlotDetail;
    s32 slotUsableFlags;
    s32 flagMask;
    itemSlotDetail = ov02ItemEntryGet(itemNumber);
    if (!(battleUnit->stats->secondaryAmount >= entryCostGet(battleUnit, itemSlotDetail)))
    {
        return 0;
    }
    slotUsableFlags = itemSlotDetail->flags;
    flagMask = 0x80;
    return unitCountCommandTargets(battleUnit, itemSlotDetail) > ((slotUsableFlags & flagMask) != 0);
}

s32 unitRecordSlotUsable(BattleUnit *battleUnit, s32 slotNumber)
{
    CombatCommand *slotDetail;

    slotDetail = ov02SlotEntryGet(slotNumber);
    if (!(battleUnit->stats->secondaryAmount >= entryCostGet(battleUnit, slotDetail))) {
        return 0;
    }
    return unitCountCommandTargets(battleUnit, slotDetail) > 0;
}

s32 unitStockSlotUsable(BattleUnit *battleUnit, s32 actionNumber)
{
    CombatCommand *actionSlotDetail;
    s32 boostStock;

    actionSlotDetail = ov02ActionEntryGet(actionNumber);
    boostStock = boostGaugeGet((BattleUnitSide *) battleUnit)->stock;
    if (!(boostStock >= entryCostGet(battleUnit, actionSlotDetail))) {
        return 0;
    }
    return unitCountCommandTargets(battleUnit, actionSlotDetail) > 0;
}

s32 unitStatUsable(BattleUnit *battleUnit, s32 statNumber)
{
    CombatCommand *statSlotDetail;

    statSlotDetail = ov02BattleSlotGet(statNumber);
    if (unitCountCommandTargets(battleUnit, statSlotDetail) <= 0) {
        return 0;
    }
    return unitCountCommandTargets(battleUnit, statSlotDetail) > 0;
}
