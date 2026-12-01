/*
 * OV02 original TU 5: 0x00a839a8..0x00a83b80 (3 functions)
 */
#include "common.h"
#include "main/tu176.h"
#include "ov02/boost_gauge.h"
#include "main/battle_shared.h"
#include "ov02/tu060.h"
#include "ov02/mons_slot.h"
#include "ov02/calc.h"
#include "ov02/tu005.h"
#include "ov02/unit_tbl.h"

int kindIsEightToTen(int kind)
{
    switch (kind) {
    case 8:
    case 9:
    case 10:
        return 1;
    }
    return 0;
}

void *memset(void *destination, int value, unsigned int count);

int reserveMembersGet(BattleUnit *unit, int *found)
{
    BattleUnit **table;
    BattleStats *entry;
    int count;
    int total;
    int result;
    int i;
    int j;
    int key;
    int *out;

    if (found != 0) {
        memset(found, 0, 0x28);
    }
    count = unitTblGet(0, &table);
    i = 0;
    total = battleCurrentRosterEntryCountGet();
    result = 0;
    if (total > 0) {
        out = found;
        for (; i < total; i++) {
            key = battleCurrentRosterEntryIdGet(i);
            for (j = 0; j < count; j++) {
                if (table[j] != 0 && table[j]->stats->lookupKey == key) {
                    break;
                }
            }
            if (j >= count) {
                entry = battleEntryFindByKey(key);
                if (entry == 0) {
                    entry = battleEntrySlot(key);
                }
                if (entry->hp > 0) {
                    if (found != 0) {
                        *out = key;
                    }
                    out++;
                    result++;
                }
            }
        }
    }
    return result;
}

int battleStartBoostAward(void) {
    int gauge;
    int roll;

    if (!(gSbThreadBlock.threadFlags & 8))
        return 0;
    gauge = 3;
    roll = rnd(100);
    if (roll < 0x60)
        gauge = (roll >= 0x51) ? 2 : 1;
    boostGaugeAddStock(gBoostGaugeTable, gauge);
    return gauge;
}
