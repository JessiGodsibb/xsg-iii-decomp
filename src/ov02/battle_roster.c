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
#include "ov02/battle_roster.h"
#include "ov02/unit_tbl.h"

/* True for the kinds 8, 9 and 10, 0 for the others. */
int kindIsEightToTen(int commandKind)
{
    switch (commandKind) {
    case 8:
    case 9:
    case 10:
        return 1;
    }
    return 0;
}

void *memset(void *destination, int value, unsigned int count);

/* Counts the roster entries with hp above 0 that are not in the side-0 unit table. When foundKeys is not null it clears
 * the array first (0x28 bytes) and stores the key of each counted entry. unit is not read. */
int reserveMembersGet(BattleUnit *unit, int *foundKeys)
{
    BattleUnit **sideUnits;
    BattleStats *rosterStats;
    int sideUnitCount;
    int rosterCount;
    int benchCount;
    int i;
    int j;
    int rosterKey;
    int *foundCursor;

    if (foundKeys != 0) {
        memset(foundKeys, 0, 0x28);
    }
    sideUnitCount = unitTblGet(0, &sideUnits);
    i = 0;
    rosterCount = battleCurrentRosterEntryCountGet();
    benchCount = 0;
    if (rosterCount > 0) {
        foundCursor = foundKeys;
        for (; i < rosterCount; i++) {
            rosterKey = battleCurrentRosterEntryIdGet(i);
            for (j = 0; j < sideUnitCount; j++) {
                if (sideUnits[j] != 0 && sideUnits[j]->stats->lookupKey == rosterKey) {
                    break;
                }
            }
            if (j >= sideUnitCount) {
                rosterStats = battleEntryFindByKey(rosterKey);
                if (rosterStats == 0) {
                    rosterStats = battleEntrySlot(rosterKey);
                }
                if (rosterStats->hp > 0) {
                    if (foundKeys != 0) {
                        *foundCursor = rosterKey;
                    }
                    foundCursor++;
                    benchCount++;
                }
            }
        }
    }
    return benchCount;
}

/* Awards one to three boost stock when the thread flag 8 is set; the roll sets the amount. */
int battleStartBoostAward(void) {
    int awardedStock;
    int roll;

    if (!(gSbThreadBlock.threadFlags & 8))
        return 0;
    awardedStock = 3;
    roll = rnd(100);
    if (roll < 0x60)
        awardedStock = (roll >= 0x51) ? 2 : 1;
    boostGaugeAddStock(gBoostGaugeTable, awardedStock);
    return awardedStock;
}
