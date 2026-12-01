/*
 * OV02 original TU 1: 0x00a81558..0x00a81920 (12 functions)
 */
#include "common.h"
#include "ov02/tu047.h"
#include "ov02/tu003.h"
#include "ov02/boost_gauge.h"
#include "ov02/tu071.h"

extern s32 gSavedBoostStock;
extern s32 gSavedBoostProgress;
void *memset(void *, s32, unsigned int);
void boostGaugeTableInit(void)
{
    memset(gBoostGaugeTable, 0, sizeof(gBoostGaugeTable));
    gBoostGaugeTable[0].maxStock = 3;
    gBoostGaugeTable[1].maxStock = 3;
    gBoostGaugeTable[0].stock = gSavedBoostStock;
    gBoostGaugeTable[0].progress = gSavedBoostProgress;
    battleRecordBlockClear();
}

void boostGaugeSave(void)
{
    gSavedBoostStock = gBoostGaugeTable[0].stock;
    gSavedBoostProgress = gBoostGaugeTable[0].progress;
}

struct BoostGauge *boostGaugeGet(BattleUnitSide *unit)
{
    if (unit->stats->lookupKey < 0x12) {
        return &gBoostGaugeTable[0];
    }
    return &gBoostGaugeTable[1];
}

void boostGaugeAddProgress(struct BoostGauge *gauge, int amount);

struct BoostGauge *boostGaugeAt(s32 gaugeIndex) {
    return &gBoostGaugeTable[gaugeIndex];
}

s32 unitTblGet(s32 side, BattleUnitSide ***units);
void boostGaugeUpdateMax(s32 side)
{
    BattleUnitSide **units;
    s32 amount;
    s32 count;
    s32 i;

    if ((u32) side >= 2) {
        return;
    }
    gBoostGaugeTable[side].maxStock = 3;
    count = unitTblGet(side, &units);
    for (i = 0; i < count; i++) {
        if (units[i] != 0 && unitPoolBonusGet(units[i], 0xF, 1, &amount) != 0) {
            gBoostGaugeTable[side].maxStock += amount;
            if (gBoostGaugeTable[side].maxStock < 0) {
                gBoostGaugeTable[side].maxStock = 0;
            } else if (gBoostGaugeTable[side].maxStock >= 10) {
                gBoostGaugeTable[side].maxStock = 9;
            }
        }
    }
    if (gBoostGaugeTable[side].stock >= gBoostGaugeTable[side].maxStock) {
        gBoostGaugeTable[side].stock = gBoostGaugeTable[side].maxStock;
        gBoostGaugeTable[side].progress = 0;
    }
}

void boostGaugeAddStockCurrent(BattleUnitSide *unit, s32 amount) {
    struct BoostGauge *gauge;
    gauge = boostGaugeGet(unit);
    boostGaugeAddStock(gauge, amount);
}

void boostGaugeAddStock(struct BoostGauge *gauge, int amount)
{
    int value = gauge->stock + amount;
    int below;

    if (value < 0) {
        value = 0;
    } else if (gauge->maxStock < value) {
        value = gauge->maxStock;
    }
    gauge->stock = value;
    if (amount > 0) {
        below = gauge->stock < gauge->maxStock;
    } else {
        below = gauge->progress < 100;
    }
    if (!below) {
        gauge->progress = 0;
    }
}

void boostGaugeAddProgressCurrent(BattleUnitSide *unit, s32 amount) {
    struct BoostGauge *gauge;
    gauge = boostGaugeGet(unit);
    boostGaugeAddProgress(gauge, amount);
}

/* Boost gauge of one battle unit: maximum stock, stock and progress toward the next stock. */

void boostGaugeAddProgress(struct BoostGauge *gauge, int amount)
{
    int nextProgress;

    nextProgress = gauge->progress + amount;
    if (nextProgress < 0) {
        nextProgress = 0;
    } else if (nextProgress >= 100) {
        boostGaugeAddStock(gauge, 1);
        nextProgress -= 100;
    }
    if (gauge->stock >= gauge->maxStock) {
        nextProgress = 0;
    }
    gauge->progress = nextProgress;
}

s32 calcHp(BattleUnitSide *unit, s32 amount)
{
    s32 value = unit->stats->currentAmount + amount;

    if (value < 0) {
        value = 0;
    } else if (unit->stats->currentCap < value) {
        value = unit->stats->currentCap;
    }
    unit->stats->currentAmount = value;
    return value != 0;
}

void calcEp(BattleUnitSide *unit, s32 amount)
{
    s32 value = unit->stats->secondaryAmount + amount;

    if (value < 0) {
        value = 0;
    } else if (unit->stats->secondaryCap < value) {
        value = unit->stats->secondaryCap;
    }
    unit->stats->secondaryAmount = value;
}

s32 unitIsAtQuarter(BattleUnitSide *unit)
{
    if (!(unit->targetingFlags & 0x8000) && unit->stats->currentAmount != 0
        && unit->stats->currentCap / 4 >= unit->stats->currentAmount) {
        return 1;
    }
    return 0;
}
