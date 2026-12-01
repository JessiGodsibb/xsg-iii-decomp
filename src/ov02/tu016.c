/*$
 * OV02 original TU 16: 0x00a871b0..0x00a874a0 (3 functions)$
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/tu047.h"
#include "ov02/mons_slot.h"
#include "ov02/tu009.h"
#include "ov02/tu016.h"
#include "ov02/tu003.h"
#include "ov02/tu071.h"
#include "shared.h"

extern unsigned char D_00ABD2B0[];
void *memset(void *destination, int value, unsigned int count);

void sceneStateReset(void) {
    memset(D_00ABD2B0, 0, sizeof(SceneState));
}

SceneState *sceneStateGet(void) {
    return (SceneState *) D_00ABD2B0;
}

void unitRollDrops(BattleUnit *unit)
{
    s32 amount;
    BattleUnit *owner = (BattleUnit *) unit->stats->mainEntryUnit;
    CombatCommand *action = (CombatCommand *) unit->stats->mainEntryLink;
    SceneState *state;
    DropRecord *record;
    s32 value;
    s32 bonus;

    if (owner == 0 || action == 0) {
        return;
    }
    if (unit->stats->lookupKey < BATTLE_UNIT_COUNT) {
        return;
    }
    state = (SceneState *) D_00ABD2B0;
    record = ov02DropRecordGet(unit->stats->lookupKey);
    value = record->unk_00;
    bonus = 0;
    if (action->kind == 4) {
        bonus = value / 2;
        state->unk_60 += bonus;
    }
    if (unitPoolBonusGet(owner, 6, 2, &amount) != 0) {
        bonus += value * amount / 100;
    }
    state->exp += value + bonus;
    value = record->unk_06;
    bonus = 0;
    if (action->kind == 4) {
        bonus = value / 2;
        state->unk_68 += bonus;
    }
    if (unitPoolBonusGet(owner, 6, 1, &amount) != 0) {
        bonus += value * amount / 100;
    }
    state->unk_08 += value + bonus;
    value = record->unk_04;
    bonus = 0;
    if (action->kind == 4) {
        bonus = value / 2;
        state->unk_64 += bonus;
    }
    if (unitPoolBonusGet(owner, 6, 4, &amount) != 0) {
        bonus += value * amount / 100;
    }
    state->skillPoints += value + bonus;
    bonus = record->chanceA;
    if (unitPoolBonusGet(owner, 6, 8, &amount) != 0) {
        bonus += bonus * amount / 100;
    }
    if (battleRollPercent(bonus) != 0 && record->itemA != 0) {
        state->items[state->itemCount] = record->itemA;
        state->counts[state->itemCount] = record->countA;
        state->itemCount++;
    } else if (battleRollPercent(record->chanceB) != 0 && record->itemB != 0) {
        state->items[state->itemCount] = record->itemB;
        state->counts[state->itemCount] = record->countB;
        state->itemCount++;
    }
}
