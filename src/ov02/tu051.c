/*
 * OV02 original TU 51: 0x00a947e8..0x00a94c68 (3 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/scene_load.h"
#include "main/xgl_render.h"
#include "ov02/tu051.h"
#include "ov02/tu047.h"
#include "ov02/tu043.h"
#include "ov02/tu010.h"
#include "ov02/tu007.h"
#include "ov02/scene_load.h"
#include "ov02/mons_slot.h"
#include "ov02/tu000.h"
#include "ov02/tu003.h"
#include "ov02/tu071.h"
#include "main/tu176.h"
#include "shared.h"
#include "main/control_entry.h"
#include "main/tu055.h"

void calcStatSet(BattleUnitSide *unit, int row, int mask);

void calcStatReset(BattleUnitSide *unit, int row, int mask);

void sceneStateFlush(struct XenoActor *actor, int state);

void func_002ACD50(int value);

void calcStatAtk(Combatant *attacker, CombatTarget *target)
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
    if ((target->kindWord & 0xFF) == 0) {
        return;
    }
    if (target->unit->stats->currentAmount == 0) {
        return;
    }
    if (attacker->command->actionKind == 5) {
        if (mask != 0) {
            calcStatReset(target->unit, row, mask);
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
        if (target->unit->stats->unk_24 & mask) {
            sceneStateFlush(target->unit->motionActor, 1);
            func_002ACD50(1);
            return;
        }
        if (target->unit->stats->unk_28 & mask) {
            chance /= 2;
        }
        if (mask == 2) {
            chance -= target->unit->stats->unk_15;
        }
    }
    if (chance < 0) {
        chance = 0;
    } else {
        chance = (chance > 100) ? 100 : chance;
    }
    if (battleRollPercent(chance) != 0) {
        calcStatSet(target->unit, row, mask);
        if (row == 0 && mask == 2) {
            target->unit->stats->linkedUnit = attacker->unit->stats->targetId;
        }
    }
}

/* Clear-environment block: the bytes at +0x40..+0x43 are the colours. */



void xglRenderClearFrame(void);

void func_001B64D8(s32, s32);

extern u8 D_004B377F;

extern XglRenderStateBlock D_004C8390;

void xglCdReadQueueClear(void);

void gameOverCopyRecord(void);

void sefResetEffectSystem(void);

u32 func_0018F7E8(u32 count);
void *soundWorkSource(s32 soundSlotNumber, void *packetData, s32 packetSize);

void sbNativeOwnersAddExtra(void);

void cameraRegisterBcamNatives(void);

void sbClearVmTables(void);

unsigned char *XenoActorPoolInitDefault(void);
void soundSetFullVolume(void);

void gameOverSceneEnter(void)
{
    s32 size;

    xglRenderClearFrame();
    gSceneScriptHandlerBlock->color_r = 0;
    gSceneScriptHandlerBlock->color_g = 0x40;
    gSceneScriptHandlerBlock->color_a = 0x80;
    gSceneScriptHandlerBlock->color_b = 0;
    func_001B64D8(0xE00000, 0x1200000);
    xglCdReadQueueClear();
    gameOverCopyRecord();
    sefResetEffectSystem();
    size = func_0018F7E8(2);
    soundWorkSource(0, (void *) func_001B6520(size), size);
    soundWorkSource(1, (void *) func_001B6520(size), size);
    battleInit();
    scriptImageBlocksAlloc();
    sbNativeOwnersAddExtra();
    cameraRegisterBcamNatives();
    D_004CC320.statusWords[0] = 1;
    D_004CC320.statusWords[6] = 1;
    D_004B377F = 1;
    while (battleSceneInit(), ov02AlwaysTrue() != 0)
    {
        func_001B6AB0();
        sceneStartSubsystem();
        battleSceneTeardown();
        battleAwardEntryItems();
        ov02CallbackNoOp();
        sceneStateSpinWait();
        xglSleep();
    }
    battleSceneTeardown();
    xglRenderClearFrame();
    D_004C8390.finalPacketCallbacks[RENDER_FINAL_CALLBACK_BATTLE] = 0;
    sbClearVmTables();
    XenoActorPoolInitDefault();
    sefResetEffectSystem();
    soundSetFullVolume();
}

/* Battle entry header: the first slot number of the entry sits at +0x14. */
typedef struct BattleEntry {
    unsigned char unk_00[0x14];
    signed char firstItemSlotNumber;
} BattleEntry;

/* One item of an entry: its kind and count, the two bytes at the start of the item record. */
typedef struct BattleItem {
    unsigned char itemId;
    unsigned char quantity;
} BattleItem;

s32 *sceneStateGet(s32);
s32 ov02ExpAdd(s32, s32);
BattleItem *ov02GroupEntryApply(s32, s32);
void ov02AddRecordPoints(s32, s32);
BattleEntry *battleEntrySlot(s32);

void battleAwardEntryItems(void)
{
    s32 entry_id;
    s32 awardedItemCount;
    s32 itemAwardBase;
    s32 remaining;
    s32 nextItemSlotNumber;
    s32 awardIndex;
    s32 recordPointAward;
    s32 itemSlotNumber;
    s32 firstItemSlotNumber;
    s32 *awardStats;
    BattleItem *awardedItem;
    if (advanceBlockGet()->advanceStatus != 2)
    {
        awardIndex = 0;
        awardStats = sceneStateGet(2);
        while (awardIndex < battleCurrentRosterEntryCountGet())
        {
            entry_id = battleCurrentRosterEntryIdGet(awardIndex);
            firstItemSlotNumber = battleEntrySlot(entry_id)->firstItemSlotNumber;
            if (awardIndex >= 3)
            {
                itemAwardBase = (awardStats[0] * 0x50) / 100;
                recordPointAward = (awardStats[1] * 0x50) / 100;
            }
            else
            {
                itemAwardBase = awardStats[0];
                recordPointAward = awardStats[1];
            }
            ov02AddRecordPoints(entry_id, recordPointAward);
            awardedItemCount = ov02ExpAdd(entry_id, itemAwardBase);
            if (awardedItemCount > 0)
            {
                nextItemSlotNumber = firstItemSlotNumber + 1;
                remaining = awardedItemCount;
                do
                {
                    itemSlotNumber = nextItemSlotNumber;
                    nextItemSlotNumber += 1;
                    awardedItem = ov02GroupEntryApply(entry_id, itemSlotNumber);
                    if (awardedItem != 0)
                    {
                        ov02CommandNameByKind(awardedItem->itemId, awardedItem->quantity);
                    }
                    remaining -= 1;
                    itemSlotNumber = nextItemSlotNumber;
                }
                while (remaining != 0);
            }
            awardIndex += 1;
        }

    }
}
