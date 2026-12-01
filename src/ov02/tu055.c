/*
 * OV02 original TU 55: 0x00a964f0..0x00a96d38 (13 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/tu060.h"
#include "ov02/tu071.h"
#include "ov02/tu003.h"
#include "ov02/tu009.h"
#include "ov02/tu017.h"
#include "ov02/mons_slot.h"
#include "shared.h"
#include "ov02/tu055.h"
#include "ov02/boost_gauge.h"
#include "ov02/unit_tbl.h"

/* 30% a random target, otherwise the highest 0x38 (battleTargetPickHighestHp). */
void battleTargetPickRandomOrHighestHp(BattleUnit *attacker, BattleCommand *targetChoice) {
    if (rnd(0x64) < 0x1E) {
        battleTargetPickRandom(attacker, targetChoice);
        return;
    }
    battleTargetPickHighestHp(attacker, targetChoice);
}

/* Rolled: under 20 the highest 0x38, under 50 a random target, otherwise the highest 0x80 (battleTargetPickHighestBreak). */
void battleTargetPickRolledHighest(BattleUnit *attacker, BattleCommand *targetChoice) {
    s32 roll;

    roll = rnd(0x64);
    if (roll < 0x14) {
        battleTargetPickHighestHp(attacker, targetChoice);
        return;
    }
    if (roll < 0x32) {
        battleTargetPickRandom(attacker, targetChoice);
        return;
    }
    battleTargetPickHighestBreak(attacker, targetChoice);
}

/* Rolled: under 10 a random target, under 30 the highest 0x80, under 80 targetPickMostSlots, otherwise the lowest 0x38. */
void targetPickRolled(BattleUnit *attacker, BattleCommand *targetChoice) {
    s32 roll;

    roll = rnd(0x64);
    if (roll < 0xA) {
        battleTargetPickRandom(attacker, targetChoice);
        return;
    }
    if (roll < 0x1E) {
        battleTargetPickHighestBreak(attacker, targetChoice);
        return;
    }
    if (roll < 0x50) {
        targetPickMostSlots(attacker, targetChoice);
        return;
    }
    battleTargetPickLowestHp(attacker, targetChoice);
}

/* Rolled: under 20 the highest 0x80 (battleTargetPickHighestBreak), under 50 targetPickMostSlots, otherwise the lowest 0x38. */
void battleTargetPickRolledHighestOrLowest(BattleUnit *attacker, BattleCommand *targetChoice) {
    s32 roll;

    roll = rnd(0x64);
    if (roll < 0x14) {
        battleTargetPickHighestBreak(attacker, targetChoice);
        return;
    }
    if (roll < 0x32) {
        targetPickMostSlots(attacker, targetChoice);
        return;
    }
    battleTargetPickLowestHp(attacker, targetChoice);
}

/* A random target among the unit table entries of the attacker's filter, skipping empty and excluded units. */
void battleTargetPickRandom(BattleUnit *attacker, BattleCommand *targetChoice) {
    BattleUnit **units;
    s32 candidateCount;
    BattleUnit *candidateUnit;
    s32 targetId;

    candidateCount = unitTblGet(attacker->stats->lookupKey < BATTLE_UNIT_COUNT, &units) - 1;
    do {
        candidateUnit = units[rnd(candidateCount)];
    } while ((candidateUnit == 0) || (candidateUnit->targetingFlags & BATTLE_UNIT_UNTARGETABLE));
    targetId = candidateUnit->stats->tblSlot;
    targetChoice->target = targetId;
}

/* The highest unk_80 of the filtered units, skipping empty and excluded ones. */
void battleTargetPickHighestBreak(BattleUnit *attacker, BattleCommand *targetChoice)
{
    BattleUnit **units;
    s32 targetId;
    s32 candidateCount;
    BattleUnit **cursor;
    s32 remaining;
    BattleUnit *candidateUnit;
    BattleUnit *best;
    best = 0;
    candidateCount = unitTblGet((attacker->stats->lookupKey) < BATTLE_UNIT_COUNT, &units);
    if (candidateCount > 0)
    {
        cursor = units;
        remaining = candidateCount;
        do
        {
            candidateUnit = *cursor;
            cursor += 1;
            if ((candidateUnit != 0) && !(candidateUnit->targetingFlags & BATTLE_UNIT_UNTARGETABLE))
            {
                if (best == 0)
                {
                    best = candidateUnit;
                }
                else
                {
                    if ((best->stats->breakAmount) < (candidateUnit->stats->breakAmount))
                    {
                        best = candidateUnit;
                    }
                }
            }
            remaining -= 1;
        }
        while (remaining != 0);
    }
    targetId = best->stats->tblSlot;
    targetChoice->target = targetId;
}

/* The highest 0x38 of the filtered units, skipping empty and excluded ones. */
void battleTargetPickHighestHp(BattleUnit *attacker, BattleCommand *targetChoice)
{
    BattleUnit **units;
    s32 targetId;
    s32 candidateCount;
    BattleUnit **cursor;
    s32 remaining;
    BattleUnit *candidateUnit;
    BattleUnit *best;
    best = 0;
    candidateCount = unitTblGet((attacker->stats->lookupKey) < BATTLE_UNIT_COUNT, &units);
    if (candidateCount > 0)
    {
        cursor = units;
        remaining = candidateCount;
        do
        {
            candidateUnit = *cursor;
            cursor += 1;
            if ((candidateUnit != 0) && !(candidateUnit->targetingFlags & BATTLE_UNIT_UNTARGETABLE))
            {
                if (best == 0)
                {
                    best = candidateUnit;
                }
                else
                {
                    if ((best->stats->hp) < (candidateUnit->stats->hp))
                    {
                        best = candidateUnit;
                    }
                }
            }
            remaining -= 1;
        }
        while (remaining != 0);
    }
    targetId = best->stats->tblSlot;
    targetChoice->target = targetId;
}

/* The lowest 0x38 of the filtered units, skipping empty and excluded ones. */
void battleTargetPickLowestHp(BattleUnit *attacker, BattleCommand *targetChoice)
{
    BattleUnit **units;
    s32 targetId;
    s32 candidateCount;
    BattleUnit **cursor;
    s32 remaining;
    BattleUnit *candidateUnit;
    BattleUnit *best;
    best = 0;
    candidateCount = unitTblGet((attacker->stats->lookupKey) < BATTLE_UNIT_COUNT, &units);
    if (candidateCount > 0)
    {
        cursor = units;
        remaining = candidateCount;
        do
        {
            candidateUnit = *cursor;
            cursor += 1;
            if ((candidateUnit != 0) && !(candidateUnit->targetingFlags & BATTLE_UNIT_UNTARGETABLE))
            {
                if (best == 0)
                {
                    best = candidateUnit;
                }
                else
                {
                    if ((candidateUnit->stats->hp) < (best->stats->hp))
                    {
                        best = candidateUnit;
                    }
                }
            }
            remaining -= 1;
        }
        while (remaining != 0);
    }
    targetId = best->stats->tblSlot;
    targetChoice->target = targetId;
}

/* How many of the slots 1..9 the attacker's unit covers the entry cost of. */
s32 unitCountUsableSlots(BattleUnit *attacker)
{
    s32 count;
    s32 i;
    s16 value;

    count = 0;
    for (i = 1; i < 0xA; i++)
    {
        if (ov02SlotFlagIsSet(attacker->stats->lookupKey, i) != 0)
        {
            value = attacker->stats->ep;
            if (value >= entryCostGet(attacker, ov02SlotEntryGet(i)))
            {
                count++;
            }
        }
    }
    return count;
}

/* The filtered unit whose unitCountUsableSlots score is highest (later units only win strictly). */
void targetPickMostSlots(BattleUnit *attacker, BattleCommand *targetChoice)
{
    BattleUnit **units;
    s32 targetId;
    s32 candidateCount;
    s32 candidateIndex;
    BattleUnit *candidateUnit;
    BattleUnit *chosen;
    candidateIndex = 0;
    chosen = 0;
    candidateCount = unitTblGet((attacker->stats->lookupKey) < BATTLE_UNIT_COUNT, &units);
    if (candidateCount > 0)
    {
        do
        {
            candidateUnit = units[candidateIndex];
            if ((candidateUnit != 0) && !(candidateUnit->targetingFlags & BATTLE_UNIT_UNTARGETABLE))
            {
                if (chosen == 0)
                {
                    chosen = candidateUnit;
                }
                else
                {
                    if (unitCountUsableSlots(chosen) < unitCountUsableSlots(units[candidateIndex]))
                    {
                        chosen = units[candidateIndex];
                    }
                }
            }
            candidateIndex++;
        }
        while (candidateIndex < candidateCount);
    }
    targetId = chosen->stats->tblSlot;
    targetChoice->target = targetId;
}

/* The last filtered unit that unitIsBroken accepts; the target id, or -1 when none. */
void battleTargetPickLastBroken(BattleUnit *attacker, BattleCommand *targetChoice)
{
    BattleUnit **units;
    s32 targetId;
    s32 candidateCount;
    s32 candidateIndex;
    BattleUnit *candidateUnit;
    BattleUnit *chosen;
    candidateIndex = 0;
    chosen = 0;
    candidateCount = unitTblGet((attacker->stats->lookupKey) < BATTLE_UNIT_COUNT, &units);
    if (candidateCount > 0)
    {
        do
        {
            candidateUnit = units[candidateIndex];
            if (((candidateUnit != 0) && (!(candidateUnit->targetingFlags & BATTLE_UNIT_UNTARGETABLE))) && (unitIsBroken(candidateUnit) != 0))
            {
                chosen = units[candidateIndex];
            }
            candidateIndex++;
        }
        while (candidateIndex < candidateCount);
    }
    if (chosen != 0)
    {
        targetId = chosen->stats->tblSlot;
    }
    else
    {
        targetId = -1;
    }
    targetChoice->target = targetId;
}

/* The last filtered unit that unitIsAtQuarter accepts; the target id, or -1 when none. */
void battleTargetPickLastAtQuarter(BattleUnit *attacker, BattleCommand *targetChoice)
{
    BattleUnit **units;
    s32 targetId;
    s32 candidateCount;
    s32 candidateIndex;
    BattleUnit *candidateUnit;
    BattleUnit *chosen;
    candidateIndex = 0;
    chosen = 0;
    candidateCount = unitTblGet((attacker->stats->lookupKey) < BATTLE_UNIT_COUNT, &units);
    if (candidateCount > 0)
    {
        do
        {
            candidateUnit = units[candidateIndex];
            if (((candidateUnit != 0) && (!(candidateUnit->targetingFlags & BATTLE_UNIT_UNTARGETABLE))) && (unitIsAtQuarter(candidateUnit) != 0))
            {
                chosen = units[candidateIndex];
            }
            candidateIndex++;
        }
        while (candidateIndex < candidateCount);
    }
    if (chosen != 0)
    {
        targetId = chosen->stats->tblSlot;
    }
    else
    {
        targetId = -1;
    }
    targetChoice->target = targetId;
}

/* The lowest unk_80 of the filtered units, skipping empty and excluded ones. */
void battleTargetPickLowestBreak(BattleUnit *attacker, BattleCommand *targetChoice)
{
    BattleUnit **units;
    s32 targetId;
    s32 candidateCount;
    BattleUnit **cursor;
    s32 remaining;
    BattleUnit *candidateUnit;
    BattleUnit *best;
    best = 0;
    candidateCount = unitTblGet((attacker->stats->lookupKey) < BATTLE_UNIT_COUNT, &units);
    if (candidateCount > 0)
    {
        cursor = units;
        remaining = candidateCount;
        do
        {
            candidateUnit = *cursor;
            cursor += 1;
            if ((candidateUnit != 0) && !(candidateUnit->targetingFlags & BATTLE_UNIT_UNTARGETABLE))
            {
                if (best == 0)
                {
                    best = candidateUnit;
                }
                else
                {
                    if ((candidateUnit->stats->breakAmount) < (best->stats->breakAmount))
                    {
                        best = candidateUnit;
                    }
                }
            }
            remaining -= 1;
        }
        while (remaining != 0);
    }
    targetId = best->stats->tblSlot;
    targetChoice->target = targetId;
}
