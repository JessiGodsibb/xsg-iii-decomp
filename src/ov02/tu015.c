/*
 * OV02 original TU 15: 0x00a86bf8..0x00a871b0 (10 functions)
 */
#include "common.h"
#include "ov02/tu009.h"
#include "main/tu176.h"
#include "ov02/unit_tbl.h"
#include "ov02/tu003.h"
#include "ov02/tu060.h"
#include "ov02/tu071.h"

extern XenoActor *gUnitActorTable[];
s32 unitTblGet(s32 tableId, BattleUnit ***units);

XenoActor **unitActorTableBuild(void) {
    BattleUnit **units;
    XenoActor **actorTableCursor;
    s32 battleUnitTotal;
    XenoActor *unitActor;
    s32 writtenCount;
    s32 remaining;
    BattleUnit **unitCursor;
    BattleUnit *battleUnit;

    battleUnitTotal = unitTblGet(2, &units);
    writtenCount = 0;
    if (battleUnitTotal > 0) {
        unitCursor = units;
        remaining = battleUnitTotal;
        actorTableCursor = gUnitActorTable;
        do {
            battleUnit = *unitCursor;
            unitCursor += 1;
            if (battleUnit != 0) {
                unitActor = battleUnit->motionActor;
                writtenCount += 1;
                *actorTableCursor = unitActor;
                actorTableCursor += 1;
            } else {
                *actorTableCursor = 0;
                actorTableCursor += 1;
                writtenCount += 1;
            }
            remaining -= 1;
        } while (remaining != 0);
    }
    gUnitActorTable[writtenCount] = 0;
    return gUnitActorTable;
}

void unitPlNumUpdate(void) {
    unitPlNumGet();
}

void unitEnNumUpdate(void) {
    unitEnNumGet();
}

/* Result unitMotionResultGet fills for one unit. */
typedef struct UnitMotionResult {
    float ratio;                 /* +0x0: the unit's percent over 100 */
    float vectorY;               /* +0x4: y of the unit's scaled vector */
    XenoActor **motionActorSlot; /* +0x8: &BattleUnit.motionActor, 0 when the unit cannot be used */
} UnitMotionResult;

extern s32 XenoActorMulVector(s32 actor, s32 value, void *out, s32 count);

void unitMotionResultGet(UnitMotionResult *result, s32 index) {
    Vector4 vector;
    BattleUnitSide **units;
    BattleUnitSide *unit;

    unitTblGet(2, (BattleUnit ***) &units);
    unit = units[index];
    if (index >= 8 || unit == 0 || unit->motionActor == 0 || ((XenoActor *) unit->motionActor)->rsrc[11] == 0 || (unit->stats->motionFlags & 0x400)) {
        result->motionActorSlot = 0;
        return;
    }
    XenoActorMulVector((s32) unit->motionActor, 0, &vector, 1);
    result->ratio = unit->stats->percent / 100.0f;
    result->motionActorSlot = &unit->motionActor;
    result->vectorY = vector.y;
}

s32 unitMotionFlagBitsGet(s32 index) {
    BattleUnit **units;
    BattleUnit *unit;

    unitTblGet(2, &units);
    if (index < 8) {
        unit = units[index];
        if (unit != 0)
            return unit->stats->motionFlags & 0x300;
    }
    return 0;
}

BattleUnit *unitSideGet();

BattleUnitLookupKeyView *unitGetValueById(s32 unitId) {
    u32 unitPoolId;

    unitPoolId = unitId - 1;
    if (!(unitPoolId < 0xC2U)) {
        return 0;
    }
    return unitSideGet(unitId)->lookupKeyRecord;
}

BattleStats *battleEntrySlot(s32 key);

s32 func_00A86638(s32 arg0, s32 arg2, s32 arg3);

void ov02EntryEquip(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    BattleStats *entry;

    entry = battleEntrySlot(arg0);
    switch (arg1) {
    case 2:
        if (func_00A86638(arg0, arg2, arg3) != 0) {
            break;
        }
        break;
    case 3:
        entry->unk_50 = arg2;
        break;
    case 4:
        if (arg3 < 3) {
            entry->targetEntries[arg3] = arg2;
        }
        break;
    case 5:
        entry->unk_58 = arg2;
        break;
    case 6:
        entry->unk_5A = arg2;
        break;
    case 7:
        entry->unk_5C = arg2;
        break;
    case 8:
        if (arg3 < 10) {
            entry->motionEntries[arg3] = arg2;
        }
        break;
    }
}

s32 entryCostGet(BattleUnit *, s32);
void unitEntryCostCheck(s32 unused, s32 entryId) {
    BattleUnit *sideUnit;
    s32 costSlotEntry;

    sideUnit = unitSideGet();
    costSlotEntry = (s32) ov02SlotEntryGet(entryId);
    entryCostGet(sideUnit, costSlotEntry);
}

extern s32 gSlotTargetIds[];

void calcEp(BattleUnit *unit, s32 amount);

void calcPara2OrgSub(BattleUnit *unit);

BattleUnit *unitSideTouch(s32 id);

void unitUseSlotOnTargets(s32 unitId, s32 targetId, s32 slotId)
{
    Combatant attacker;
    CombatTarget target;
    BattleUnit *unit;
    s32 count;
    s32 i;

    unit = unitSideGet(unitId);
    calcEp(unit, -entryCostGet(unit, (s32) ov02SlotEntryGet(slotId)));
    calcPara2OrgSub(unit);
    attacker.unit = (BattleUnitSide *) unit;
    attacker.commandKind = 3;
    attacker.command = ov02SlotEntryGet(slotId);
    attacker.commandId = slotId;
    if (attacker.command->flags & 8) {
        count = battleCurrentRosterEntryCountGet();
        for (i = 0; i < count; i++) {
            gSlotTargetIds[i] = battleCurrentRosterEntryIdGet(i);
        }
    } else {
        count = 1;
        gSlotTargetIds[0] = targetId;
    }
    for (i = 0; i < count; i++) {
        target.unit = (BattleUnitSide *) unitSideTouch(gSlotTargetIds[i]);
        battleUnitSetValueByKind(&attacker, &target);
        target.result = calcDmg(&attacker, &target);
        calcHpDmg(&attacker, &target);
        calcPara2OrgSub((BattleUnit *) target.unit);
    }
}

void battleSlotApply(s32, BattleUnit *, s32);

extern s32 gBattleSlotTargetIds[18];

void unitUseBattleSlot(s32 unused, s32 value, s32 slotNumber) {
    CombatCommand *slot;
    s32 *entry;
    s32 count;
    s32 end;
    s32 first;
    s32 i;

    count = 0;
    slot = ov02BattleSlotGet(slotNumber);
    if (slot->flags & 8) {
        slot = ov02BattleSlotGet(slotNumber);
        if (slot->readyFlags & 0x10) {
            first = 0xD;
            end = 0x10;
        } else {
            first = 1;
            end = 0xA;
        }
        for (i = first; i <= end; i++) {
            gBattleSlotTargetIds[count] = i;
            count++;
        }
    } else {
        count = 1;
        gBattleSlotTargetIds[0] = value;
    }
    if (count > 0) {
        i = count;
        entry = gBattleSlotTargetIds;
        do {
            BattleUnit *unit;

            i--;
            unit = unitSideGet(*entry);
            entry++;
            battleSlotApply(0, unit, slotNumber);
            calcPara2OrgSub(unit);
        } while (i != 0);
    }
}
