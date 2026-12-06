/*
 * Battle command status application, the battle scene main loop and the item awards of the battle
 * (battle overlay, original 0x00a947e8..0x00a94c68).
 */
#include "common.h"
#include "main/tu361.h"
#include "main/battle_shared.h"
#include "ov02/scene_load.h"
#include "main/xgl_render.h"
#include "ov02/battle_scene.h"
#include "ov02/item_pool_bonus.h"
#include "ov02/battle_model_load.h"
#include "ov02/battle_text.h"
#include "ov02/battle_noop_callbacks.h"
#include "ov02/mons_slot.h"
#include "ov02/battle_advance.h"
#include "ov02/calc_hit.h"
#include "ov02/robo.h"
#include "main/tu176.h"
#include "shared.h"
#include "main/control_entry.h"
#include "main/tu055.h"
#include "ov02/battle_stat_flags.h"
#include "ov02/exp_record.h"
#include "ov02/calc.h"
#include "ov02/battle_drops.h"

void sceneSetFlagClearsPlanes(int value);

/* Applies the statuses of the command to the target with one roll for all its bits. */
void calcStatAtk(Combatant *attacker, CombatTarget *hitTarget)
{
    int chance;
    int row;
    int mask;
    int bonus;

    chance = attacker->command->chance;
    row = attacker->command->statRow;
    mask = attacker->command->statMask;
    if (attacker->command->handlerKind == 2) {
        return;
    }
    if ((hitTarget->kindWord & 0xFF) == 0) {
        return;
    }
    if (hitTarget->unit->stats->hp == 0) {
        return;
    }
    if (attacker->command->actionKind == 5) {
        if (mask != 0) {
            calcStatReset(hitTarget->unit, row, mask);
        }
        return;
    }
    if (mask == 0) {
        if (attacker->command->kind == 0 && unitPoolBonusGet(attacker->unit, 3, 2, &bonus) != 0) {
            chance = 100;
            row = 0;
            mask = bonus;
        } else if (unitPoolBonusGet(attacker->unit, 3, 4, &bonus) != 0) {
            mask = bonus;
            chance = 100;
            row = 1;
        } else {
            return;
        }
    }
    if (row == 0) {
        if (hitTarget->unit->stats->unk_24 & mask) {
            sceneStateFlush(hitTarget->unit->motionActor, 1);
            sceneSetFlagClearsPlanes(1);
            return;
        }
        if (hitTarget->unit->stats->unk_28 & mask) {
            chance /= 2;
        }
        if (mask == 2) {
            chance -= hitTarget->unit->stats->unk_15;
        }
    }
    if (chance < 0) {
        chance = 0;
    } else {
        chance = (chance > 100) ? 100 : chance;
    }
    if (battleRollPercent(chance) != 0) {
        calcStatSet(hitTarget->unit, row, mask);
        if (row == 0 && mask == 2) {
            hitTarget->unit->stats->linkedUnit = attacker->unit->stats->tblSlot;
        }
    }
}

void xglRenderClearFrame(void);

void poolInit(s32, s32);

extern u8 gBattleSceneRunning;

extern XglRenderStateBlock gRenderStateBlock;

void xglCdReadQueueClear(void);

void gameOverCopyRecord(void);

void sefResetEffectSystem(void);

u32 soundWorkBufferSize(u32 count);
void *soundWorkSource(s32 soundSlotNumber, void *packetData, s32 packetSize);

void sbNativeOwnersAddExtra(void);

void cameraRegisterBcamNatives(void);

void sbClearVmTables(void);

unsigned char *XenoActorPoolInitDefault(void);
void soundSetFullVolume(void);

/* Runs the battle scene loop until battleAlwaysTrue returns 0, then tears the scene down and restores the render state. */
void battleSceneMain(void)
{
    s32 soundBufferSize;

    xglRenderClearFrame();
    gSceneScriptHandlerBlock->color_r = 0;
    gSceneScriptHandlerBlock->color_g = 0x40;
    gSceneScriptHandlerBlock->color_a = 0x80;
    gSceneScriptHandlerBlock->color_b = 0;
    poolInit(0xE00000, 0x1200000);
    xglCdReadQueueClear();
    gameOverCopyRecord();
    sefResetEffectSystem();
    soundBufferSize = soundWorkBufferSize(2);
    soundWorkSource(0, (void *) poolBlockAlloc(soundBufferSize), soundBufferSize);
    soundWorkSource(1, (void *) poolBlockAlloc(soundBufferSize), soundBufferSize);
    battleInit();
    scriptImageBlocksAlloc();
    sbNativeOwnersAddExtra();
    cameraRegisterBcamNatives();
    gBattleStatusBlock.statusWords[0] = 1;
    gBattleStatusBlock.statusWords[6] = 1;
    gBattleSceneRunning = 1;
    for (;;) {
        battleSceneInit();
        if (battleAlwaysTrue() == 0) {
            break;
        }
        poolBlockWalkReport();
        sceneStartSubsystem();
        battleSceneTeardown();
        battleAwardEntryItems();
        battleCallbackNoOp();
        sceneStateSpinWait();
        xglSleep();
    }
    battleSceneTeardown();
    xglRenderClearFrame();
    gRenderStateBlock.finalPacketCallbacks[RENDER_FINAL_CALLBACK_BATTLE] = 0;
    sbClearVmTables();
    XenoActorPoolInitDefault();
    sefResetEffectSystem();
    soundSetFullVolume();
}

/* Power of the items and record points awarded to each roster entry: the first three entries get the full
 * share, the others 0x50/100 of it (BATTLE_AWARD_REDUCED_PERCENT). */
#define BATTLE_AWARD_FULL_SHARE_COUNT 3
#define BATTLE_AWARD_REDUCED_PERCENT 0x50

/* Awards the experience and record points of every roster entry, and applies the items that the experience grants. */
void battleAwardEntryItems(void)
{
    s32 entryId;
    s32 awardedItemCount;
    s32 itemAwardBase;
    s32 remaining;
    s32 nextItemSlotNumber;
    s32 awardIndex;
    s32 recordPointAward;
    s32 itemSlotNumber;
    s32 firstItemSlotNumber;
    SceneState *sceneState;
    LearnGroupEntry *awardedItem;
    if (advanceBlockGet()->advanceStatus != 2)
    {
        awardIndex = 0;
        sceneState = sceneStateGet();
        while (awardIndex < battleCurrentRosterEntryCountGet())
        {
            entryId = battleCurrentRosterEntryIdGet(awardIndex);
            firstItemSlotNumber = battleEntrySlot(entryId)->expLevel;
            if (awardIndex >= BATTLE_AWARD_FULL_SHARE_COUNT)
            {
                itemAwardBase = (sceneState->exp * BATTLE_AWARD_REDUCED_PERCENT) / 100;
                recordPointAward = (sceneState->skillPoints * BATTLE_AWARD_REDUCED_PERCENT) / 100;
            }
            else
            {
                itemAwardBase = sceneState->exp;
                recordPointAward = sceneState->skillPoints;
            }
            recordPointsAdd(entryId, recordPointAward);
            awardedItemCount = expAdd(entryId, itemAwardBase);
            if (awardedItemCount > 0)
            {
                nextItemSlotNumber = firstItemSlotNumber + 1;
                remaining = awardedItemCount;
                do
                {
                    itemSlotNumber = nextItemSlotNumber;
                    nextItemSlotNumber += 1;
                    awardedItem = groupEntryApply(entryId, itemSlotNumber);
                    if (awardedItem != 0)
                    {
                        battleCommandNameByKind(awardedItem->kind, awardedItem->id);
                    }
                    remaining -= 1;
                }
                while (remaining != 0);
            }
            awardIndex += 1;
        }

    }
}
