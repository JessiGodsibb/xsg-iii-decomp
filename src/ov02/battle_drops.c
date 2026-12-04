/*
 * OV02 original TU 16: 0x00a871b0..0x00a874a0 (3 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/item_pool_bonus.h"
#include "ov02/mons_slot.h"
#include "ov02/battle_data_records.h"
#include "ov02/battle_drops.h"
#include "ov02/calc_hit.h"
#include "ov02/robo.h"
#include "shared.h"

/* unitPoolBonusGet kind of the drop bonuses. Its sub kinds pick the experience (2), the first value (1), the skill
 * points (4) and the item chance (8) of unitRollDrops. */
#define POOL_BONUS_KIND_DROP 6
#define DROP_BONUS_SUB_EXP 2
#define DROP_BONUS_SUB_VALUE 1
#define DROP_BONUS_SUB_SKILL_POINTS 4
#define DROP_BONUS_SUB_ITEM_CHANCE 8

/* CombatCommand.kind 4 also adds half of each drop value to the matching scene counter (kept as a number: its meaning
 * is not proven). */
#define DROP_ACTION_KIND_HALF_BONUS 4

static unsigned char gBattleSceneState[108];
void *memset(void *destination, int value, unsigned int count);

/* Clears the scene state of the battle (the drops so far). */
void sceneStateReset(void) {
    memset(gBattleSceneState, 0, sizeof(SceneState));
}

/* The scene state of the battle (the storage that sceneStateReset clears). */
SceneState *sceneStateGet(void) {
    return (SceneState *) gBattleSceneState;
}

/* Adds the drops of a defeated unit to the scene state: the three values of its drop record, each with a pool
 * bonus, then one item roll (chanceA with item A, else chanceB with item B) when the record has an item. */
void unitRollDrops(BattleUnit *defeatedUnit) {
    s32 amount;
    BattleUnit *owner = (BattleUnit *) defeatedUnit->stats->mainEntryUnit;
    CombatCommand *action = (CombatCommand *) defeatedUnit->stats->mainEntryLink;
    SceneState *sceneState;
    DropRecord *dropRecord;
    s32 dropValue;
    s32 bonusValue;

    if (owner == 0 || action == 0) {
        return;
    }
    if (defeatedUnit->stats->lookupKey < BATTLE_UNIT_COUNT) {
        return;
    }
    sceneState = (SceneState *) gBattleSceneState;
    dropRecord = battleDropRecordGet(defeatedUnit->stats->lookupKey);
    dropValue = dropRecord->unk_00;
    bonusValue = 0;
    if (action->kind == DROP_ACTION_KIND_HALF_BONUS) {
        bonusValue = dropValue / 2;
        sceneState->unk_60 += bonusValue;
    }
    if (unitPoolBonusGet(owner, POOL_BONUS_KIND_DROP, DROP_BONUS_SUB_EXP, &amount) != 0) {
        bonusValue += dropValue * amount / 100;
    }
    sceneState->exp += dropValue + bonusValue;
    dropValue = dropRecord->unk_06;
    bonusValue = 0;
    if (action->kind == DROP_ACTION_KIND_HALF_BONUS) {
        bonusValue = dropValue / 2;
        sceneState->unk_68 += bonusValue;
    }
    if (unitPoolBonusGet(owner, POOL_BONUS_KIND_DROP, DROP_BONUS_SUB_VALUE, &amount) != 0) {
        bonusValue += dropValue * amount / 100;
    }
    sceneState->unk_08 += dropValue + bonusValue;
    dropValue = dropRecord->unk_04;
    bonusValue = 0;
    if (action->kind == DROP_ACTION_KIND_HALF_BONUS) {
        bonusValue = dropValue / 2;
        sceneState->unk_64 += bonusValue;
    }
    if (unitPoolBonusGet(owner, POOL_BONUS_KIND_DROP, DROP_BONUS_SUB_SKILL_POINTS, &amount) != 0) {
        bonusValue += dropValue * amount / 100;
    }
    sceneState->skillPoints += dropValue + bonusValue;
    bonusValue = dropRecord->chanceA;
    if (unitPoolBonusGet(owner, POOL_BONUS_KIND_DROP, DROP_BONUS_SUB_ITEM_CHANCE, &amount) != 0) {
        bonusValue += bonusValue * amount / 100;
    }
    if (battleRollPercent(bonusValue) != 0 && dropRecord->itemA != 0) {
        sceneState->items[sceneState->itemCount] = dropRecord->itemA;
        sceneState->counts[sceneState->itemCount] = dropRecord->countA;
        sceneState->itemCount++;
    } else if (battleRollPercent(dropRecord->chanceB) != 0 && dropRecord->itemB != 0) {
        sceneState->items[sceneState->itemCount] = dropRecord->itemB;
        sceneState->counts[sceneState->itemCount] = dropRecord->countB;
        sceneState->itemCount++;
    }
}

/* .bss: the uninitialized data of this file, in address order. */
static unsigned char gBattleSceneState[108];
