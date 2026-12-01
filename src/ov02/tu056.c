/*
 * OV02 original TU 56: 0x00a96d38..0x00a96e70 (4 functions)
 */
#include "common.h"
#include "ov02/tu003.h"
#include "ov02/mons_slot.h"
#include "ov02/tu060.h"


void thinkDispatch(int owner, BattleCommand *params);

s32 calcBoostChk(s32 owner, s32 mode);

void actorApplyLevelMode(s32 owner, s32 mode);

void unitRollBoost(int owner, int percent) {
    BattleCommand params;

    if ((battleRollPercent(percent) != 0) && (calcBoostChk(owner, 1) != 0)) {
        actorApplyLevelMode(owner, 1);
        params.kind = 0x19;
        params.argument = 0x1E;
        thinkDispatch(owner, &params);
    }
}

void unitRollChanceApply(s32 battleUnit, s32 percent) {
    if ((battleRollPercent(percent) != 0) && (calcBoostChk(battleUnit, 1) != 0)) {
        actorApplyLevelMode(battleUnit, 1);
    }
}

void ov02EmptyHook(void) {

}

s16 *ov02ShortEntryGet(s32 entryNumber);

void unitRollBoostByEntry(BattleUnit *unit) {
    s16 *entry;
    s16 kind;

    entry = ov02ShortEntryGet(unit->lookupKeyRecord->lookupKey);
    kind = entry[0];
    switch (kind & 0xF00) {
    case 0x400:
        unitRollChanceApply((s32)unit, 0x14);
        return;
    case 0x500:
        unitRollChanceApply((s32)unit, 0x32);
        break;
    }
}
