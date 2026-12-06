/*
 * Battle overlay original TU 31: 0x00a8c5e8..0x00a8cfb0 (21 VM natives over battle units)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/battle_target_pick.h"
#include "ov02/calc_hit.h"
#include "ov02/battle_think.h"
#include "ov02/exp_record.h"
#include "ov02/mons_slot.h"
#include "ov02/robo.h"
#include "ov02/tu060.h"
#include "ov02/battle_stat_flags.h"
#include "ov02/battle_action_pick.h"
#include "ov02/battle_advance.h"
#include "ov02/battle_turn_order.h"
#include "ov02/unit_tbl.h"

/* Target pick kinds of sbNativePickTarget (the case of pickKind selects the battleTargetPick* function). */
#define TARGET_PICK_RANDOM 0
#define TARGET_PICK_HIGHEST_BREAK 1
#define TARGET_PICK_HIGHEST_HP 2
#define TARGET_PICK_LOWEST_HP 3
#define TARGET_PICK_MOST_SLOTS 4
#define TARGET_PICK_LAST_BROKEN 5
#define TARGET_PICK_LAST_AT_QUARTER 6
#define TARGET_PICK_LOWEST_BREAK 7

s32 vmArgGet(s32 vm, s32 index);
/* VM native: starts the unit's thinking (unitThinkStart) for the unit named by argument 1; returns 1. */
s32 sbNativeUnitRefresh(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    unitThinkStart(battleUnit);
    return 1;
}

/* VM native: runs unitThinkBoost for the unit named by argument 1; returns 1. */
s32 sbNativeUnitReset(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    unitThinkBoost(battleUnit);
    return 1;
}

/* VM native: runs the unit's command. A linked command goes to targetPickLinked; otherwise the command is checked with unitCommandUsable and dispatched. Sends the end of the thinking and returns the result. */
s32 sbNativeUnitCommand(s32 vm) {
    BattleCommand command;
    BattleUnit *battleUnit;
    s32 result;

    result = 1;
    battleUnit = unitTblEntryGet(vmArgGet(vm, 1));
    command.kind = vmArgGet(vm, 2);
    command.argument = vmArgGet(vm, 3);
    command.target = vmArgGet(vm, 4);
    if (calcStatGet(battleUnit, 0, 2) != 0) {
        targetPickLinked(battleUnit, &command);
    } else {
        result = unitCommandUsable(battleUnit, &command);
        if (result == 0) {
            return result;
        }
        thinkDispatch(battleUnit, &command);
    }
    thinkSendEnd(battleUnit);
    return result;
}

/* VM native: picks a target for the unit (argument 1) with the pick kind of argument 2 (TARGET_PICK_*); returns 0 for an unknown kind. */
s32 sbNativePickTarget(s32 vm) {
    BattleUnit *unit;
    s32 pickKind;
    BattleCommand choice;

    unit = unitTblEntryGet(vmArgGet(vm, 1));
    pickKind = vmArgGet(vm, 2);
    switch (pickKind) {
    case TARGET_PICK_RANDOM:
        battleTargetPickRandom(unit, &choice);
        return choice.target;
    case TARGET_PICK_HIGHEST_BREAK:
        battleTargetPickHighestBreak(unit, &choice);
        return choice.target;
    case TARGET_PICK_HIGHEST_HP:
        battleTargetPickHighestHp(unit, &choice);
        return choice.target;
    case TARGET_PICK_LOWEST_HP:
        battleTargetPickLowestHp(unit, &choice);
        return choice.target;
    case TARGET_PICK_MOST_SLOTS:
        targetPickMostSlots(unit, &choice);
        return choice.target;
    case TARGET_PICK_LAST_BROKEN:
        battleTargetPickLastBroken(unit, &choice);
        return choice.target;
    case TARGET_PICK_LAST_AT_QUARTER:
        battleTargetPickLastAtQuarter(unit, &choice);
        return choice.target;
    case TARGET_PICK_LOWEST_BREAK:
        battleTargetPickLowestBreak(unit, &choice);
        return choice.target;
    }
    return 0;
}

/* VM native: finds a unit for the lookup key of argument 2. Argument 3 selects side 2 (the lookup key match, returns its table slot) or the other units (a random slot among them); returns -1 when none is found. */
s32 sbNativeFindUnit(s32 vm)
{
    s32 tblSlots[8];
    BattleUnit **units[1];
    BattleUnit *unit;
    s32 lookupKey;
    s32 count;
    s32 candidateCount;
    s32 i;

    unitTblEntryGet(vmArgGet(vm, 1));
    lookupKey = vmArgGet(vm, 2);
    if (vmArgGet(vm, 3) != 0) {
        count = unitTblGet(2, units);
        for (i = 0; i < count; i++) {
            unit = units[0][i];
            if (unit != 0 && !(unit->targetingFlags & BATTLE_UNIT_UNTARGETABLE) && unit->stats->lookupKey == lookupKey) {
                return unit->stats->tblSlot;
            }
        }
    } else {
        candidateCount = 0;
        count = unitTblGet(lookupKey >= BATTLE_UNIT_COUNT, units);
        for (i = 0; i < count; i++) {
            unit = units[0][i];
            if (unit != 0 && !(unit->targetingFlags & BATTLE_UNIT_UNTARGETABLE) && unit->stats->lookupKey != lookupKey) {
                tblSlots[candidateCount++] = unit->stats->tblSlot;
            }
        }
        if (candidateCount > 0) {
            return tblSlots[rnd(candidateCount - 1)];
        }
    }
    return -1;
}

/* VM native: returns 0 when a targetable unit of the side named by argument 2 has another lookup key, otherwise 1. */
s32 sbNativeSideIsOnly(s32 vm)
{
    BattleUnit *unit;
    BattleUnit **table;
    s32 lookupKey;
    s32 count;
    s32 i;

    unitTblEntryGet(vmArgGet(vm, 1));
    lookupKey = vmArgGet(vm, 2);
    count = unitTblGet(lookupKey >= BATTLE_UNIT_COUNT, &table);
    for (i = 0; i < count; i++)
    {
        unit = table[i];
        if (unit != 0 && (unit->targetingFlags & BATTLE_UNIT_UNTARGETABLE) == 0)
        {
            if (unit->stats->lookupKey != lookupKey)
            {
                return 0;
            }
        }
    }
    return 1;
}

/* VM native: unitParaFieldGet(unitIndex, fieldId) on the two arguments; the result is not used. */
void sbNativeArgPairCall(s32 vm) {
    s32 unitIndex;
    s32 fieldId;

    unitIndex = vmArgGet(vm, 1);
    fieldId = vmArgGet(vm, 2);
    unitParaFieldGet(unitIndex, fieldId);
}

/* VM native: unitParaFieldSet(unitIndex, fieldId, fieldValue) on arguments 1 to 3; returns 1. */
s32 sbNativeArgTripleCall(s32 vm) {
    s32 unitIndex;
    s32 fieldId;
    s32 fieldValue;

    unitIndex = vmArgGet(vm, 1);
    fieldId = vmArgGet(vm, 2);
    fieldValue = vmArgGet(vm, 3);
    unitParaFieldSet(unitIndex, fieldId, fieldValue);
    return 1;
}

/* VM native: applies combatCommandFieldSelect to the command pointer (argument 1) with the field of argument 2. */
void sbNativeArgPairApply(s32 vm) {
    s32 command;
    s32 field;

    command = vmArgGet(vm, 1);
    field = vmArgGet(vm, 2);
    combatCommandFieldSelect((CombatCommand *) command, field);
}

/* VM native: boostGaugeGetField(gaugeIndex, gaugeFieldId) on arguments 1 and 2; the result is not used. */
void sbNativeArgPairApplyAlt(s32 vm) {
    s32 gaugeIndex;
    s32 gaugeFieldId;

    gaugeIndex = vmArgGet(vm, 1);
    gaugeFieldId = vmArgGet(vm, 2);
    boostGaugeGetField(gaugeIndex, gaugeFieldId);
}

/* VM native: boostGaugeSetField on arguments 1 to 3; returns 1. */
s32 sbNativeBoostGaugeByteSet(s32 vm) {
    s32 gaugeIndex;
    s32 gaugeFieldId;
    s32 gaugeByteValue;

    gaugeIndex = vmArgGet(vm, 1);
    gaugeFieldId = vmArgGet(vm, 2);
    gaugeByteValue = vmArgGet(vm, 3);
    boostGaugeSetField(gaugeIndex, gaugeFieldId, gaugeByteValue);
    return 1;
}

/* VM native: checks the command given by arguments 2 and 3 for the unit of argument 1 (unitCommandUsable); the result is not returned. */
void sbNativeCommandUsable(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    BattleCommand command;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    command.kind = vmArgGet(vm, 2);
    command.argument = vmArgGet(vm, 3);
    unitCommandUsable(battleUnit, &command);
}

/* VM native: calcStatRowMask for the unit of argument 1 and the row of argument 2; the result is not returned. */
void sbNativeUnitStatRowMask(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    s32 statRow;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    statRow = vmArgGet(vm, 2);
    calcStatRowMask(battleUnit, statRow);
}

/* VM native: calcStatSet on the unit of argument 1 with the row of argument 2 and the mask of argument 3; returns 1. */
s32 sbNativeUnitStatApply(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    s32 statRow;
    s32 statMask;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    statRow = vmArgGet(vm, 2);
    statMask = vmArgGet(vm, 3);
    calcStatSet(battleUnit, statRow, statMask);
    return 1;
}

/* VM native: calcStatReset on the unit of argument 1 with the row of argument 2 and the mask of argument 3; returns 1. */
s32 sbNativeUnitStatFlagSet(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    s32 statRow;
    s32 statMask;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    statRow = vmArgGet(vm, 2);
    statMask = vmArgGet(vm, 3);
    calcStatReset(battleUnit, statRow, statMask);
    return 1;
}

/* VM native: calcBoostChk on the unit of argument 1 with the level mode of argument 2; when it applies, actorApplyLevelMode runs. Returns its result. */
s32 sbNativeUnitTryEffect(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    s32 levelMode;
    s32 effectApplied;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    levelMode = vmArgGet(vm, 2);
    effectApplied = calcBoostChk(battleUnit, levelMode);
    if (effectApplied != 0) {
        actorApplyLevelMode(battleUnit, levelMode);
    }
    return effectApplied;
}

/* VM native: calcBoostChk on the unit of argument 1 with the level mode of argument 2; the result is not returned. */
void sbNativeUnitTryEffectQuiet(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    s32 levelMode;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    levelMode = vmArgGet(vm, 2);
    calcBoostChk(battleUnit, levelMode);
}

/* VM native: returns 1 when the unit of argument 1 has targetingFlags bit 0x800 set, otherwise 0. */
s32 sbNativeUnitFlagTest(s32 vm)
{
    s32 battleUnitIndex;

    battleUnitIndex = vmArgGet(vm, 1);
    if ((unitTblEntryGet(battleUnitIndex)->targetingFlags & 0x800) != 0)
    {
        return 1;
    }
    return 0;
}

/* VM native: clears (argument 3 is 0) or sets the mask of argument 2 in the stats word unk_24 of the unit of argument 1; returns 1. */
s32 sbNativeUnitStatBitsUpdate(s32 vm)
{
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    s32 statBitMask;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    statBitMask = vmArgGet(vm, 2);
    if (vmArgGet(vm, 3) == 0)
    {
        battleUnit->stats->unk_24 &= ~statBitMask;
    }
    else
    {
        battleUnit->stats->unk_24 |= statBitMask;
    }
    return 1;
}

/* VM native: recordPointsAdd(recordNumber, pointsDelta) with arguments 1 and 2; returns 1. */
s32 sbNativeRecordPointsAdd(s32 vm) {
    s32 recordNumber;
    s32 pointsDelta;

    recordNumber = vmArgGet(vm, 1);
    pointsDelta = vmArgGet(vm, 2);
    recordPointsAdd(recordNumber, pointsDelta);
    return 1;
}

/* VM native: rnd(randomLimit) with argument 1; the result is not returned. */
void sbNativeRandom(s32 vm) {
    s32 randomLimit;

    randomLimit = vmArgGet(vm, 1);
    rnd(randomLimit);
}
