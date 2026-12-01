/*
 * OV02 original TU 56: 0x00a96d38..0x00a96e70 (4 functions)
 */
#include "common.h"
#include "ov02/tu003.h"
#include "ov02/mons_slot.h"
#include "ov02/tu060.h"
#include "ov02/tu000.h"
#include "ov02/tu030.h"
#include "ov02/tu056.h"
#include "ov02/tu009.h"
#include "ov02/tu053.h"

void unitRollBoost(BattleUnit *owner, s32 percent) {
    BattleCommand params;

    if ((battleRollPercent(percent) != 0) && (calcBoostChk(owner, 1) != 0)) {
        actorApplyLevelMode(owner, 1);
        params.kind = 0x19;
        params.argument = 0x1E;
        thinkDispatch(owner, &params);
    }
}

void unitRollChanceApply(BattleUnit *battleUnit, s32 percent) {
    if ((battleRollPercent(percent) != 0) && (calcBoostChk(battleUnit, 1) != 0)) {
        actorApplyLevelMode(battleUnit, 1);
    }
}

void ov02EmptyHook(BattleUnit *unit) {

}

void unitRollBoostByEntry(BattleUnit *unit) {
    s16 *entry;
    s16 kind;

    entry = ov02ShortEntryGet(unit->stats->lookupKey);
    kind = entry[0];
    switch (kind & 0xF00) {
    case 0x400:
        unitRollChanceApply(unit, 0x14);
        return;
    case 0x500:
        unitRollChanceApply(unit, 0x32);
        break;
    }
}
