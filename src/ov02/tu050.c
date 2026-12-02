/*
 * OV02 original TU 50: 0x00a93ea0..0x00a947e8 (14 functions)
 */
#include "common.h"
#include "ov02/tu061.h"
#include "ov02/tu050.h"
#include "ov02/mons_slot.h"
#include "ov02/tu003.h"
#include "ov02/tu060.h"
#include "ov02/tu071.h"
#include "ov02/boost_gauge.h"
#include "ov02/tu045.h"
#include "ov02/tu011.h"
#include "ov02/tu009.h"
#include "ov02/unit_tbl.h"

s32 statCodeFromIndex(s32 statNumber) {
    return statNumber + 0x7A;
}

s32 statFlagBitIndex(u32 mask)
{
    u32 flagMask;
    s32 bitIndex;
    short bitStep;
    s32 bitMask;
    bitMask = 1;
    bitIndex = 0;
    bitStep = 1;
    if (!(mask & bitStep))
    {
        for (;;)
        {
            bitIndex += bitStep;
            flagMask = mask;
            bitMask *= 2;
            if (bitIndex < 0x20)
            {
                if (!(flagMask & bitMask))
                {
                    continue;
                }
            }
            break;
        }

    }
    return bitIndex;
}

s32 statFlagFromBitIndex(s32 bitIndex) {
    return 1 << bitIndex;
}

int calcStatGet(BattleUnit *battleUnit, int row, int statMask)
{
    int bitIndex;

    if (row >= 2) {
        return 0;
    }
    bitIndex = statFlagBitIndex(statMask);
    return battleUnit->stats->byBit[row][bitIndex];
}

void calcStatSet(BattleUnit *unit, s32 row, s32 statMask)
{
    s32 bitMask;
    s32 bitIndex;

    if (row < 2) {
        bitMask = 1;
        for (bitIndex = 0; bitIndex < 0x20; bitIndex++) {
            if (statMask & bitMask) {
                calcStatSetBit(unit, row, statMask, bitIndex);
            }
            bitMask *= 2;
        }
    }
}

void calcStatSetBit(BattleUnit *battleUnit, s32 row, s32 statMask, s32 bitIndex)
{
    s16 value;

    if (row == 0) {
        if (statMask == 0x2000) {
            if ((battleUnit->stats->motionFlags & 3) == 0) {
                return;
            }
        }
        if (statMask == 0x1000) {
            if (battleUnit->stats->byBit[0][bitIndex] > 0) {
                return;
            }
            if (battleRollPercent(battleUnit->stats->gaugePercent) != 0) {
                return;
            }
        }
    }
    if (battleUnit->stats->modeNumber > 0 && battleUnit->stats->activeMode > 0) {
        return;
    }
    if (row == 0 && statMask == 0x4000) {
        if (battleUnit->stats->byBit[0][bitIndex] > 0) {
            return;
        }
    }
    value = ov02PairEntryGet(row, bitIndex)->turns;
    battleUnit->stats->byBit[row][bitIndex] = value;
}

void calcStatReset(BattleUnit *battleUnit, int row, int statMask)
{
    int bitIndex;
    int bitMask;

    if (row < 2) {
        bitMask = 1;
        bitIndex = 0;
        do {
            if (statMask & bitMask) {
                calcStatClearBit(battleUnit, row, statMask, bitIndex);
            }
            bitMask *= 2;
            bitIndex += 1;
        } while (bitIndex < 0x20);
    }
}

void calcStatClearBit(BattleUnit *battleUnit, s32 row, s32 unused_arg2, s32 bitIndex) {
    battleUnit->stats->byBit[row][bitIndex] = 0;
}

s32 calcStatRowMask(BattleUnit *battleUnit, s32 row) {
    s32 flagBit;
    s32 bitIndex;
    s32 mask;

    bitIndex = 0;
    mask = 0;
    do {
        flagBit = 1 << bitIndex;
        bitIndex += 1;
        if (calcStatGet(battleUnit, row, flagBit) != 0) {
            mask = mask | flagBit;
        }
    } while (bitIndex < 0x20);
    return mask;
}

void calcStatTurn(BattleUnit *battleUnit)
{
    BattleStats *stats;
    s32 row;
    s32 bit;
    s32 count;
    BattleUnitCommand arg;

    stats = battleUnit->stats;
    for (row = 0; row < 2; row++) {
        for (bit = 0; bit < 0x20; bit++) {
            count = stats->byBit[row][bit];
            if (count > 0) {
                count = count - 1;
                if (count <= 0) {
                    count = 0;
                    if (row == 0 && bit == statFlagBitIndex(1)) {
                        battleUnit->stats->breakAmount = 0;
                        arg.command = 9;
                        unitCommandQueuePush(battleUnit, &arg);
                    }
                }
                stats->byBit[row][bit] = count;
            }
        }
    }
    unitUpdateStatSefs(battleUnit);
}

extern s32 gRandomStatMasks[];

void unitRollRandomStat(BattleUnit *battleUnit)
{
    BattleUnitCommand buffer;

    if (calcStatGet(battleUnit, 0, 0x1000) == 1) {
        buffer.command = 0x18;
        unitCommandQueuePush(battleUnit, &buffer);
        battleUnit->targetingFlags |= BATTLE_UNIT_COMMAND_ACTIVE;
    } else {
        calcStatSet(battleUnit, 0, gRandomStatMasks[rnd(5)]);
    }
}

void battleUnitApplyFlagDamage(BattleUnit *battleUnit) {
    s32 damage;

    if (calcStatGet(battleUnit, 0, 0x4000) == 1) {
        damage = battleUnit->stats->maxHp * 0x28; /* 40% of the maximum HP */
        calcHp(battleUnit, -(damage / 100));
    }
}

void unitTurnEndDrains(BattleUnit *battleUnit, CombatTarget *target)
{
    s32 damage;
    s32 secondary;
    s32 points;

    damage = 0;
    points = 0;
    secondary = 0;
    if (calcStatGet(battleUnit, 0, 0x8000) != 0 && target->unit != 0 && (u8) target->kindWord == 1) {
        if (battleUnit->stats->lastDamage > 0) {
            damage = battleUnit->stats->lastDamage;
        }
    }
    if (calcStatGet(battleUnit, 0, 4) != 0) {
        damage += battleUnit->stats->maxHp / 5;
    }
    if (calcStatGet(battleUnit, 1, 4) != 0) {
        damage -= battleUnit->stats->maxHp / 10;
    }
    if (calcStatGet(battleUnit, 1, 8) != 0) {
        secondary = -(battleUnit->stats->maxEp / 20);
    }
    if (calcStatGet(battleUnit, 1, 0x10) != 0) {
        points = -(battleUnit->stats->maxBreak / 6);
    }
    if (calcStatGet(battleUnit, 1, 0x100000) != 0) {
        battleUnit->stats->physAttack += 5;
    }
    if (calcStatGet(battleUnit, 1, 0x200000) != 0) {
        battleUnit->stats->magAttack += 5;
    }
    if (calcStatGet(battleUnit, 1, 0x400000) != 0) {
        battleUnit->stats->physDefence += 5;
    }
    if (calcStatGet(battleUnit, 1, 0x800000) != 0) {
        battleUnit->stats->magDefence += 5;
    }
    if (damage != 0) {
        if (damage >= battleUnit->stats->hp) {
            damage = battleUnit->stats->hp - 1;
            if (damage < 0) {
                damage = 0;
            }
        }
        calcHp(battleUnit, -damage);
        unitShowTurnDamage(battleUnit, damage, 0);
        battleUnit->stats->mainEntryUnit = 0;
    }
    if (secondary != 0) {
        calcEp(battleUnit, -secondary);
        unitShowTurnDamage(battleUnit, secondary, 1);
    }
    if (points != 0) {
        calcBreak(battleUnit, points);
        unitShowTurnDamage(battleUnit, points, 2);
    }
    if (calcStatGet(battleUnit, 0, 0x1000) != 0) {
        unitRollRandomStat(battleUnit);
    }
}

void battleUnitsApplyStatDelta(void)
{
    BattleUnit **battleUnitPtrs;
    BattleUnit *affectedUnit;
    int battleUnitTotal;
    int i;
    int statDelta;

    battleUnitTotal = unitTblGet(2, &battleUnitPtrs);
    for (i = 0; i < battleUnitTotal; i++) {
        statDelta = 0;
        affectedUnit = battleUnitPtrs[i];
        if (affectedUnit == 0) {
            continue;
        }
        if (affectedUnit->targetingFlags & BATTLE_UNIT_UNTARGETABLE) {
            if (calcStatGet(affectedUnit, 1, 2) != 0) {
                statDelta = -affectedUnit->stats->maxHp;
                calcStatReset(affectedUnit, 1, 2);
            } else if (calcStatGet(affectedUnit, 1, 1) != 0) {
                statDelta = affectedUnit->stats->maxHp / 2;
                statDelta = -statDelta;
                calcStatReset(affectedUnit, 1, 1);
            }
        }
        if (statDelta != 0) {
            affectedUnit->targetingFlags = (affectedUnit->targetingFlags & 0xffff7fff) | 1;
            calcHp(affectedUnit, -statDelta);
            unitShowTurnDamage(affectedUnit, statDelta, 3);
        }
    }
}
