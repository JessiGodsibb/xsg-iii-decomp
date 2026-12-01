/*
 * OV02 original TU 31: 0x00a8c5e8..0x00a8cfb0 (21 functions)
 */
#include "common.h"
#include "ov02/tu055.h"
#include "ov02/tu003.h"
#include "ov02/tu053.h"
#include "ov02/tu017.h"
#include "ov02/mons_slot.h"
#include "ov02/tu071.h"
#include "ov02/tu060.h"

/* The stats record at +0x2B0 of a battle unit: its flag word is at +0x24. */

s32 vmArgGet(s32 vm, s32 index);
BattleUnit *unitTblEntryGet(s32 index);
s32 sbNativeUnitRefresh(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    unitThinkStart(battleUnit);
    return 1;
}

s32 sbNativeUnitReset(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    unitThinkBoost(battleUnit);
    return 1;
}


s32 calcStatGet(BattleUnit *battleUnit, int row, int statMask);

void targetPickLinked(BattleUnit *unit, BattleCommand *work);

s32 unitCommandUsable(BattleUnit *unit, BattleCommand *work);

void thinkDispatch(BattleUnit *unit, BattleCommand *work);

void thinkSendEnd(BattleUnit *unit);

s32 sbNativeUnitCommand(s32 vm) {
    BattleCommand work;
    BattleUnit *battleUnit;
    s32 result;

    result = 1;
    battleUnit = unitTblEntryGet(vmArgGet(vm, 1));
    work.kind = vmArgGet(vm, 2);
    work.argument = vmArgGet(vm, 3);
    work.target = vmArgGet(vm, 4);
    if (calcStatGet(battleUnit, 0, 2) != 0) {
        targetPickLinked(battleUnit, &work);
    } else {
        result = unitCommandUsable(battleUnit, &work);
        if (result == 0) {
            return result;
        }
        thinkDispatch(battleUnit, &work);
    }
    thinkSendEnd(battleUnit);
    return result;
}


void battleTargetPickRandom(BattleUnit *attacker, BattleCommand *targetChoice);

void battleTargetPickHighest80(BattleUnit *attacker, BattleCommand *targetChoice);

void battleTargetPickHighest38(BattleUnit *attacker, BattleCommand *targetChoice);

void battleTargetPickLowest38(BattleUnit *attacker, BattleCommand *targetChoice);

s32 targetPickMostSlots(BattleUnit *attacker, BattleCommand *targetChoice);

s32 sbNativePickTarget(s32 vm) {
    BattleUnit *unit;
    s32 pickKind;
    BattleCommand choice;

    unit = unitTblEntryGet(vmArgGet(vm, 1));
    pickKind = vmArgGet(vm, 2);
    switch (pickKind) {
    case 0:
        battleTargetPickRandom(unit, &choice);
        return choice.target;
    case 1:
        battleTargetPickHighest80(unit, &choice);
        return choice.target;
    case 2:
        battleTargetPickHighest38(unit, &choice);
        return choice.target;
    case 3:
        battleTargetPickLowest38(unit, &choice);
        return choice.target;
    case 4:
        targetPickMostSlots(unit, &choice);
        return choice.target;
    case 5:
        battleTargetPickLastPassing(unit, &choice);
        return choice.target;
    case 6:
        battleTargetPickLastPassingAlt(unit, &choice);
        return choice.target;
    case 7:
        battleTargetPickLowest80(unit, &choice);
        return choice.target;
    }
    return 0;
}

s32 unitTblGet(s32 side, BattleUnit ***units);

s32 sbNativeFindUnit(s32 vm)
{
    s32 ids[8];
    BattleUnit **units[1];
    BattleUnit *unit;
    s32 row;
    s32 count;
    s32 found;
    s32 i;

    unitTblEntryGet(vmArgGet(vm, 1));
    row = vmArgGet(vm, 2);
    if (vmArgGet(vm, 3) != 0) {
        count = unitTblGet(2, units);
        for (i = 0; i < count; i++) {
            unit = units[0][i];
            if (unit != 0 && !(unit->targetingFlags & 0x8000) && unit->stats->lookupKey == row) {
                return unit->stats->targetId;
            }
        }
    } else {
        found = 0;
        count = unitTblGet(row >= 0x12, units);
        for (i = 0; i < count; i++) {
            unit = units[0][i];
            if (unit != 0 && !(unit->targetingFlags & 0x8000) && unit->stats->lookupKey != row) {
                ids[found++] = unit->stats->targetId;
            }
        }
        if (found > 0) {
            return ids[rnd(found - 1)];
        }
    }
    return -1;
}

s32 sbNativeSideIsOnly(s32 vm)
{
    BattleUnit *unit;
    BattleUnit **table;
    s32 index;
    s32 count;
    s32 i;

    unitTblEntryGet(vmArgGet(vm, 1));
    index = vmArgGet(vm, 2);
    count = unitTblGet(index >= 0x12, &table);
    for (i = 0; i < count; i++)
    {
        unit = table[i];
        if (unit != 0 && (unit->targetingFlags & 0x8000) == 0)
        {
            if (unit->lookupKeyRecord->lookupKey != index)
            {
                return 0;
            }
        }
    }
    return 1;
}

void sbNativeArgPairCall(s32 vm) {
    s32 firstArg;
    s32 secondArg;

    firstArg = vmArgGet(vm, 1);
    secondArg = vmArgGet(vm, 2);
    unitParaFieldGet(firstArg, secondArg);
}

s32 sbNativeArgTripleCall(s32 vm) {
    s32 firstArg;
    s32 secondArg;
    s32 thirdArg;

    firstArg = vmArgGet(vm, 1);
    secondArg = vmArgGet(vm, 2);
    thirdArg = vmArgGet(vm, 3);
    unitParaFieldSet(firstArg, secondArg, thirdArg);
    return 1;
}

void func_00A95580(s32 firstArg, s32 secondArg);

void sbNativeArgPairApply(s32 vm) {
    s32 firstArg;
    s32 secondArg;

    firstArg = vmArgGet(vm, 1);
    secondArg = vmArgGet(vm, 2);
    func_00A95580(firstArg, secondArg);
}

void sbNativeArgPairApplyAlt(s32 vm) {
    s32 firstArg;
    s32 secondArg;

    firstArg = vmArgGet(vm, 1);
    secondArg = vmArgGet(vm, 2);
    boostGaugeGetSlot(firstArg, secondArg);
}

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


void sbNativeCommandUsable(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    BattleCommand arg;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    arg.kind = vmArgGet(vm, 2);
    arg.argument = vmArgGet(vm, 3);
    unitCommandUsable(battleUnit, (BattleCommand *) &arg);
}

s32 calcStatRowMask(BattleUnit *unit, s32 row);

void sbNativeUnitStatRowMask(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    s32 statRow;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    statRow = vmArgGet(vm, 2);
    calcStatRowMask(battleUnit, statRow);
}

void calcStatSet(BattleUnit *unit, s32 value, s32 thirdArg);

s32 sbNativeUnitStatApply(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    s32 value;
    s32 thirdArg;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    value = vmArgGet(vm, 2);
    thirdArg = vmArgGet(vm, 3);
    calcStatSet(battleUnit, value, thirdArg);
    return 1;
}

void calcStatReset(BattleUnit *unit, s32 row, s32 flag);

s32 sbNativeUnitStatFlagSet(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    s32 statRow;
    s32 statRowFlag;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    statRow = vmArgGet(vm, 2);
    statRowFlag = vmArgGet(vm, 3);
    calcStatReset(battleUnit, statRow, statRowFlag);
    return 1;
}

void actorApplyLevelMode(void *owner, s32 mode);
s32 calcBoostChk(BattleUnit *unit, s32 value);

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

void sbNativeUnitTryEffectQuiet(s32 vm) {
    s32 battleUnitIndex;
    BattleUnit *battleUnit;
    s32 levelMode;

    battleUnitIndex = vmArgGet(vm, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    levelMode = vmArgGet(vm, 2);
    calcBoostChk(battleUnit, levelMode);
}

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

s32 sbNativeRecordPointsAdd(s32 vm) {
    s32 unusedArg;
    s32 points;

    unusedArg = vmArgGet(vm, 1);
    points = vmArgGet(vm, 2);
    ov02AddRecordPoints(unusedArg, points);
    return 1;
}

void sbNativeRandom(s32 vm) {
    s32 randomLimit;

    randomLimit = vmArgGet(vm, 1);
    rnd(randomLimit);
}
