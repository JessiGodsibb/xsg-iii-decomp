/*
 * OV02 original TU 4: 0x00a837c0..0x00a839a8 (5 functions)
 */
#include "common.h"
#include "ov02/battle_data_records.h"
#include "ov02/battle_target.h"
#include "ov02/boost_gauge.h"
#include "ov02/calc_hit.h"
#include "ov02/robo.h"
#include "shared.h"
#include "ov02/command_usable.h"

struct BattleUnit;

/* The number of targets that combatSessionCollectTargets finds for the command entry. */
s32 unitCountCommandTargets(BattleUnit *battleUnit, void *commandEntry)
{
    Combatant targetRequest;

    targetRequest.unit = battleUnit;
    targetRequest.command = commandEntry;
    return combatSessionCollectTargets(&targetRequest, 0);
}

#include "main/xenoActor.h"
#include "ov02/tu060.h"

/* An item entry is usable when the unit has its EP cost and more targets than the flag 0x80 asks for (one more with it set). */
s32 unitSlotUsable(BattleUnit *battleUnit, s32 itemNumber)
{
    CombatCommand *itemSlotDetail;
    s32 slotUsableFlags;
    s32 flagMask;
    itemSlotDetail = battleItemEntryGet(itemNumber);
    if (!(battleUnit->stats->ep >= entryCostGet(battleUnit, itemSlotDetail)))
    {
        return 0;
    }
    slotUsableFlags = itemSlotDetail->flags;
    flagMask = 0x80;
    return unitCountCommandTargets(battleUnit, itemSlotDetail) > ((slotUsableFlags & flagMask) != 0);
}

/* A slot entry is usable when the unit has its EP cost and at least one target. */
s32 unitRecordSlotUsable(BattleUnit *battleUnit, s32 slotNumber)
{
    CombatCommand *slotDetail;

    slotDetail = battleSlotEntryGet(slotNumber);
    if (!(battleUnit->stats->ep >= entryCostGet(battleUnit, slotDetail))) {
        return 0;
    }
    return unitCountCommandTargets(battleUnit, slotDetail) > 0;
}

/* An action entry is usable when the unit's boost stock covers its cost and it has at least one target. */
s32 unitStockSlotUsable(BattleUnit *battleUnit, s32 actionNumber)
{
    CombatCommand *actionSlotDetail;
    s32 boostStock;

    actionSlotDetail = battleActionEntryGet(actionNumber);
    boostStock = boostGaugeGet(battleUnit)->stock;
    if (!(boostStock >= entryCostGet(battleUnit, actionSlotDetail))) {
        return 0;
    }
    return unitCountCommandTargets(battleUnit, actionSlotDetail) > 0;
}

/* A stat entry is usable when it has at least one target. The two calls to unitCountCommandTargets are kept as the original. */
s32 unitStatUsable(BattleUnit *battleUnit, s32 statNumber)
{
    CombatCommand *statSlotDetail;

    statSlotDetail = battleSlotGet(statNumber);
    if (unitCountCommandTargets(battleUnit, statSlotDetail) <= 0) {
        return 0;
    }
    return unitCountCommandTargets(battleUnit, statSlotDetail) > 0;
}
