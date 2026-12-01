/*
 * OV02 original TU 54: 0x00a958d0..0x00a964f0 (8 functions)
 */
#include "common.h"
#include "ov02/tu054.h"
#include "ov02/tu009.h"
#include "ov02/mons_slot.h"
#include "ov02/tu003.h"
#include "ov02/tu060.h"
#include "ov02/tu071.h"

s32 triangularNumber(s32 lastTerm) {
    s32 i;
    s32 triangleSum;

    triangleSum = 0;
    i = 1;
    if (lastTerm > 0) {
        do {
            triangleSum += i;
            i += 1;
        } while (lastTerm >= i);
    }
    return triangleSum;
}

/* Header of an item list: the item count at +0x00 and a second counter at +0x38. */

/* Owner whose item list hangs off +0x2B0. */

s32 triangularRoll(s32 arg0) {
    s32 i;
    s32 result;
    s32 scale;
    s32 next;

    i = 0;
    result = 0;
    scale = 100 / triangularNumber(arg0);
    while (i < arg0) {
        next = i + 1;
        if (battleRollPercent(scale * next) != 0) {
            result = arg0 - i - 1;
            break;
        }
        i = next;
    }
    return result;
}


extern int calcStatGet(BattleUnit *battleUnit, int row, int statMask);

extern BattleUnit *unitTblEntryGet(int index);

extern void battleTargetPickRandom(BattleUnit *attacker, BattleCommand *targetChoice);

extern void thinkDispatch(BattleUnit *unit, BattleCommand *result);

void targetPickLinked(BattleUnit *unit, BattleCommand *choice) {
    BattleUnit *target;
    s16 index;

    if (calcStatGet(unit, 0, 2) == 0) {
        return;
    }
    index = unit->stats->linkedUnit;
    target = unitTblEntryGet(index);
    if (target == 0 || (target->targetingFlags & 0x8000) != 0) {
        battleTargetPickRandom(unit, choice);
    } else {
        choice->target = index;
    }
    choice->argument = 0;
    choice->kind = 1;
    thinkDispatch(unit, choice);
}


extern s32 gPickChunkIndexes[8];

extern s32 gPickSlotNumbers[];

extern s32 gPickChunkCount;

extern s32 gPickSlotCount;

extern s32 gPickTargetCount;

s16 *roboKeyTableGet(s32 key);

s32 entryCostGet(BattleUnit *unit, s32 entry);

void unitPickActionAscending(BattleUnit *unit, BattleCommand *result)
{
    s32 i;
    s32 id;
    s32 kind;
    s32 key;
    s16 *keys;

    if (unitPickHealSlot((BattleUnitSide *) unit, result) != 0) {
        return;
    }
    gPickChunkCount = gPickSlotCount = gPickTargetCount = 0;
    for (i = 0; i < 7; i++) {
        keys = roboKeyTableGet(((BattleStats *) unit->stats)->lookupKey) + i;
        key = *keys;
        if (key != 0) {
            if (((BattleStats *) unit->stats)->secondaryAmount >= entryCostGet(unit, (s32) ov02ChunkedEntryGet(key))) {
                gPickChunkIndexes[gPickChunkCount++] = i;
            }
        }
    }
    for (i = 0; i < 5; i++) {
        id = ((BattleStats *) unit->stats)->entryNumbers[i];
        if (id != 0) {
            if (((BattleStats *) unit->stats)->secondaryAmount >= entryCostGet(unit, (s32) ov02SlotEntryGet(id))) {
                kind = ov02SlotEntryGet(id)->actionKind;
                if (kind == 1 || kind == 6) {
                    gPickSlotNumbers[gPickSlotCount++] = id;
                }
            }
        }
    }
    if (gPickSlotCount == 0 || battleRollPercent(50) != 0) {
        result->kind = 1;
        result->argument = gPickChunkIndexes[triangularRoll(gPickChunkCount)];
    } else {
        result->kind = 3;
        result->argument = gPickSlotNumbers[triangularRoll(gPickSlotCount)];
    }
}

void unitPickActionDescending(BattleUnit *unit, BattleCommand *result)
{
    s32 i;
    s32 id;
    s32 kind;
    s32 key;
    s16 *keys;

    if (unitPickHealSlot((BattleUnitSide *) unit, result) != 0) {
        return;
    }
    gPickChunkCount = gPickSlotCount = gPickTargetCount = 0;
    for (i = 6; i >= 0; i--) {
        keys = roboKeyTableGet(((BattleStats *) unit->stats)->lookupKey) + i;
        key = *keys;
        if (key != 0) {
            if (((BattleStats *) unit->stats)->secondaryAmount >= entryCostGet(unit, (s32) ov02ChunkedEntryGet(key))) {
                gPickChunkIndexes[gPickChunkCount++] = i;
            }
        }
    }
    for (i = 4; i >= 0; i--) {
        id = ((BattleStats *) unit->stats)->entryNumbers[i];
        if (id != 0) {
            if (((BattleStats *) unit->stats)->secondaryAmount >= entryCostGet(unit, (s32) ov02SlotEntryGet(id))) {
                kind = ov02SlotEntryGet(id)->actionKind;
                if (kind == 1 || kind == 6) {
                    gPickSlotNumbers[gPickSlotCount++] = id;
                }
            }
        }
    }
    if (gPickSlotCount == 0 || battleRollPercent(50) != 0) {
        result->kind = 1;
        result->argument = gPickChunkIndexes[triangularRoll(gPickChunkCount)];
    } else {
        result->kind = 3;
        result->argument = gPickSlotNumbers[triangularRoll(gPickSlotCount)];
    }
}

s32 unitCollectUsableSlots(BattleUnitSide *owner, s32 kind, s32 mask) {
    CombatCommand *entry;
    s32 *out;
    s32 count;
    s32 i;
    u8 number;

    count = 0;
    out = gPickSlotNumbers;
    for (i = 0; i < 5; i++) {
        number = owner->stats->entryNumbers[i];
        entry = ov02SlotEntryGet(number);
        if (number == 0) {
            continue;
        }
        if (owner->stats->secondaryAmount < entryCostGet((BattleUnit *) owner, (s32) entry)) {
            continue;
        }
        if (entry->actionKind != kind) {
            continue;
        }
        if ((entry->flags & mask) == 0) {
            continue;
        }
        *out = number;
        out++;
        count++;
    }
    return count;
}

extern s32 gPickTargetIds[];

int unitTblGet(int side, BattleUnitSide ***table);

s32 unitIsAtQuarter(BattleUnitSide *unit);

s32 calcStatRowMask(BattleUnitSide *unit, s32 row);

s32 unitPickHealSlot(BattleUnitSide *unit, BattleCommand *result)
{
    BattleUnitSide **units;
    s32 count;
    s32 picked;
    s32 i;

    count = unitTblGet(1, &units);
    gPickTargetCount = 0;
    gPickSlotCount = unitCollectUsableSlots(unit, 2, 1);
    if (gPickSlotCount > 0) {
        for (i = 0; i < count; i++) {
            if (units[i] != 0 && !(units[i]->targetingFlags & 0x8000)) {
                if (unitIsAtQuarter(units[i]) != 0) {
                    gPickTargetIds[gPickTargetCount++] = units[i]->stats->targetId;
                }
            }
        }
        if (gPickTargetCount > 0 && battleRollPercent(50) != 0) {
            result->kind = 3;
            result->argument = gPickSlotNumbers[triangularRoll(gPickSlotCount)];
            result->target = gPickTargetIds[rnd(gPickTargetCount - 1)];
            return 1;
        }
    }
    gPickTargetCount = 0;
    gPickSlotCount = unitCollectUsableSlots(unit, 4, 1);
    if (gPickSlotCount > 0) {
        s32 j;

        picked = 0;
        for (j = 0; j < gPickSlotCount; j++) {
            CombatCommand *entry = ov02SlotEntryGet(gPickSlotNumbers[j]);
            for (i = 0; i < count; i++) {
                if (units[i] != 0 && !(units[i]->targetingFlags & 0x8000)) {
                    if (calcStatGet((BattleUnit *) units[i], entry->statRow, entry->statMask) == 0) {
                        picked = j;
                        gPickTargetIds[gPickTargetCount++] = units[i]->stats->targetId;
                    }
                }
            }
            if (gPickTargetCount != 0) {
                break;
            }
        }
        if (gPickTargetCount > 0 && battleRollPercent(25) != 0) {
            result->kind = 3;
            result->argument = gPickSlotNumbers[picked];
            result->target = gPickTargetIds[rnd(gPickTargetCount - 1)];
            return 1;
        }
    }
    gPickTargetCount = 0;
    gPickSlotCount = unitCollectUsableSlots(unit, 5, 1);
    if (gPickSlotCount > 0) {
        for (i = 0; i < count; i++) {
            if (units[i] != 0 && !(units[i]->targetingFlags & 0x8000)) {
                if (calcStatRowMask(units[i], 0) & ~1) {
                    gPickTargetIds[gPickTargetCount++] = units[i]->stats->targetId;
                }
            }
        }
        if (gPickTargetCount > 0 && battleRollPercent(25) != 0) {
            result->kind = 3;
            result->argument = gPickSlotNumbers[rnd(gPickSlotCount - 1)];
            result->target = gPickTargetIds[rnd(gPickTargetCount - 1)];
            return 1;
        }
    }
    count = unitTblGet(0, &units);
    gPickTargetCount = 0;
    gPickSlotCount = unitCollectUsableSlots(unit, 4, 2);
    if (gPickSlotCount > 0) {
        s32 j;

        picked = 0;
        for (j = 0; j < gPickSlotCount; j++) {
            CombatCommand *entry = ov02SlotEntryGet(gPickSlotNumbers[j]);
            for (i = 0; i < count; i++) {
                if (units[i] != 0 && !(units[i]->targetingFlags & 0x8000)) {
                    if (calcStatGet((BattleUnit *) units[i], entry->statRow, entry->statMask) == 0) {
                        picked = j;
                        gPickTargetIds[gPickTargetCount++] = units[i]->stats->targetId;
                    }
                }
            }
            if (gPickTargetCount != 0) {
                break;
            }
        }
        if (gPickTargetCount > 0 && battleRollPercent(25) != 0) {
            result->kind = 3;
            result->argument = gPickSlotNumbers[picked];
            result->target = gPickTargetIds[rnd(gPickTargetCount - 1)];
            return 1;
        }
    }
    return 0;
}

void listOwnerPickState(BattleUnitSide *owner, s32 *pickedState) {
    s32 listLength;
    s32 isBelowHalf;
    BattleStats *ownerList;

    ownerList = owner->stats;
    listLength = ownerList->currentCap;
    isBelowHalf = ownerList->currentAmount < (listLength / 2);
    if (isBelowHalf != 0) {
        *pickedState = 7;
        return;
    }
    unitPickActionDescending((BattleUnit *) owner, (BattleCommand *) pickedState);
}
