/*
 * OV02 original TU 57: 0x00a96e70..0x00a975d8 (9 functions)
 */
#include "common.h"
#include "main/tu060.h"
#include "ov02/tu057.h"
#include "ov02/tu017.h"
#include "ov02/robo_battle.h"
#include "ov02/mons_slot.h"
#include "ov02/tu000.h"
#include "main/battle_shared.h"
#include "ov02/tu071.h"
#include "ov02/calc.h"

void *memset(void *destination, int value, unsigned int count);

/* The battle counter block at gOv02BattleCounters (0x56C bytes): two event counts at +0x564 and +0x568. */
void ov02BattleCountersClear(void) {
    memset(&gOv02BattleCounters, 0, 0x56C);
}

Ov02BattleCounterBlock *ov02BattleCountersGet(void) {
    return &gOv02BattleCounters;
}

typedef struct BattleIdList {
    s32 ids[30];
} BattleIdList;

extern BattleIdList gBossFormationIds;

void battleCountersAddBattle(s32 arg0) {
    BattleIdList localIds;
    Ov02BattleCounterBlock *counters;
    s32 found;
    s32 *p;
    s32 ready;
    s32 mode;

    counters = ov02BattleCountersGet();
    localIds = gBossFormationIds;

    found = 0;
    p = localIds.ids;
    while (*p != 0) {
        if (*p == advanceBlockGet()->blockEntryNumber) {
            found = 1;
            break;
        }
        p++;
    }

    counters->battleCount += 1;
    if (advanceStatusGet() == 3) {
        counters->escapeCount += 1;
    }

    if (arg0 == 0) {
        ready = monsReadyCountGet();
        mode = advanceBlockGet()->unk_04 + 1;
    } else {
        ready = roboFlagGet();
        mode = roboModeGet();
    }

    counters->body.modes[arg0].count += 1;
    counters->body.modes[arg0].frames += ready;
    counters->body.modes[arg0].turns += mode;
    if (found) {
        counters->body.modes[arg0].bossCount += 1;
        counters->body.modes[arg0].bossFrames += ready;
        counters->body.modes[arg0].bossTurns += mode;
    }
}

void counterBlockIncrementById(s32 counterId) {
    Ov02BattleCounterBlock *battleCounters;

    battleCounters = ov02BattleCountersGet();
    if (counterId - 1 < 0xAU) {
        battleCounters->body.players[counterId - 1].battleEntryCount += 1;
        return;
    }
    if (counterId - 0xD < 4U) {
        battleCounters->body.es[counterId - 0xD].battleEntryCount += 1;
    }
}

void battleCountersAddAction(BattleUnit *actorUnit, CombatCommand *command, s32 id) {
    Ov02BattleCounterBlock *battleCounters;

    battleCounters = ov02BattleCountersGet();
    if (actorUnit->stats->lookupKey < BATTLE_UNIT_COUNT) {
        switch (command->kind) {
        case 1:
            battleCounters->body.artsUses[id - 1] += 1;
            break;
        case 2:
            battleCounters->body.etherUses[id - 1] += 1;
            break;
        case 4:
            battleCounters->body.specialUses[id - 1] += 1;
            break;
        }
    }
}

s32 counterCountOwnerSlots(s32 owner) {
    s32 ownerSlot;
    s32 ownerSecondSlot;
    s32 ownerThirdSlot;
    s32 ownerSlotIndex;
    s32 ownerSecondSlotIndex;
    s32 ownerThirdSlotIndex;
    s32 matchingSlotCount;

    ownerSlotIndex = 0;
    matchingSlotCount = 0;
    do {
        ownerSlot = ownerSlotIndex;
        ownerSlotIndex += 1;
        if (ov02ItemFlagIsSet(owner, ownerSlot) != 0) {
            matchingSlotCount = matchingSlotCount + 1;
        }
    } while (ownerSlotIndex < 0x58);
    ownerSecondSlotIndex = 0;
    do {
        ownerSecondSlot = ownerSecondSlotIndex;
        ownerSecondSlotIndex += 1;
        if (ov02SlotFlagIsSet(owner, ownerSecondSlot) != 0) {
            matchingSlotCount = matchingSlotCount + 1;
        }
    } while (ownerSecondSlotIndex < 0x58);
    ownerThirdSlotIndex = 0;
    do {
        ownerThirdSlot = ownerThirdSlotIndex;
        ownerThirdSlotIndex += 1;
        if (ov02ActionKeyIsHeld(owner, ownerThirdSlot) != 0) {
            matchingSlotCount = matchingSlotCount + 1;
        }
    } while (ownerThirdSlotIndex < 0x36);
    return matchingSlotCount;
}

void counterBlockIncrementBoost(void) {
    Ov02BattleCounterBlock *battleCounters;

    battleCounters = ov02BattleCountersGet();
    battleCounters->boostCount += 1;
}

void counterBlockIncrementCharge(void) {
    Ov02BattleCounterBlock *battleCounters;

    battleCounters = ov02BattleCountersGet();
    battleCounters->chargeCount += 1;
}

void battleCountersCollect(void)
{
    Ov02BattleCounterBlock *block;
    BattleStats *entry;
    s32 id;
    s32 i;
    s32 j;

    block = ov02BattleCountersGet();
    for (id = 1, i = 0; id < 0xB; id++, i++) {
        entry = battleEntrySlot(id);
        block->body.players[i].level = entry->expLevel;
        block->body.players[i].skillCount = counterCountOwnerSlots(id);
        block->body.players[i].weaponLeft = entry->weapons[0];
        block->body.players[i].weaponRight = entry->weapons[1];
        block->body.players[i].armor = entry->armor;
        for (j = 0; j < 3; j++) {
            block->body.players[i].accessories[j] = entry->accessories[j];
        }
    }
    for (i = 0, id = 0xD; id < 0x11; id++, i++) {
        entry = battleEntrySlot(id);
        block->body.es[i].weaponLeft = entry->weapons[0];
        block->body.es[i].weaponRight = entry->weapons[1];
        block->body.es[i].frame = entry->frame;
        block->body.es[i].generator = entry->generator;
        block->body.es[i].cpu = entry->cpu;
        for (j = 0; j < 10; j++) {
            block->body.es[i].disks[j] = entry->disks[j];
        }
    }
    block->gold = Get_Rnd_001B8CD0(10, 0);
    for (id = 1; id < 0x11; id++) {
        for (j = 0; j < 0x58; j++) {
            if (ov02ItemFlagIsSet(id, j + 1) != 0) {
                block->body.artsUses[j] |= 0x80000000;
            }
        }
        for (j = 0; j < 0x58; j++) {
            if (ov02SlotFlagIsSet(id, j + 1) != 0) {
                block->body.etherUses[j] |= 0x80000000;
            }
        }
        for (j = 0; j < 0x36; j++) {
            if (ov02ActionKeyIsHeld(id, j + 1) != 0) {
                block->body.specialUses[j] |= 0x80000000;
            }
        }
    }
}
