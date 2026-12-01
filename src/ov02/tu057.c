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

void *memset(void *, s32, s32);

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

extern BattleIdList gListedFormationIds;

void battleCountersAddBattle(s32 arg0) {
    BattleIdList localIds;
    Ov02BattleCounterBlock *counters;
    s32 found;
    s32 *p;
    s32 ready;
    s32 mode;

    counters = ov02BattleCountersGet();
    localIds = gListedFormationIds;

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
        counters->endedCount += 1;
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
    counters->body.modes[arg0].value += mode;
    if (found) {
        counters->body.modes[arg0].listedCount += 1;
        counters->body.modes[arg0].listedFrames += ready;
        counters->body.modes[arg0].listedValue += mode;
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
        battleCounters->body.wides[counterId - 0xD].battleEntryCount += 1;
    }
}

void battleCountersAddAction(BattleUnitSide *actorUnit, signed char *actionValue, s32 id) {
    Ov02BattleCounterBlock *battleCounters;

    battleCounters = ov02BattleCountersGet();
    if (((BattleStats *) actorUnit->stats)->lookupKey < 0x12) {
        switch (actionValue[7]) {
        case 1:
            battleCounters->body.itemUses[id - 1] += 1;
            break;
        case 2:
            battleCounters->body.slotUses[id - 1] += 1;
            break;
        case 4:
            battleCounters->body.actionUses[id - 1] += 1;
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

void counterBlockIncrementEventA(void) {
    Ov02BattleCounterBlock *battleCounters;

    battleCounters = ov02BattleCountersGet();
    battleCounters->eventCountA += 1;
}

void counterBlockIncrementEventB(void) {
    Ov02BattleCounterBlock *battleCounters;

    battleCounters = ov02BattleCountersGet();
    battleCounters->eventCountB += 1;
}

BattleStats *battleEntrySlot(s32 key);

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
        block->body.players[i].ownerSlotCount = counterCountOwnerSlots(id);
        block->body.players[i].unk_0C = entry->parameterValues[0];
        block->body.players[i].unk_0E = entry->parameterValues[1];
        block->body.players[i].unk_10 = entry->unk_50;
        for (j = 0; j < 3; j++) {
            block->body.players[i].targetEntries[j] = entry->targetEntries[j];
        }
    }
    for (i = 0, id = 0xD; id < 0x11; id++, i++) {
        entry = battleEntrySlot(id);
        block->body.wides[i].unk_04 = entry->parameterValues[0];
        block->body.wides[i].unk_06 = entry->parameterValues[1];
        block->body.wides[i].unk_08 = entry->unk_58;
        block->body.wides[i].unk_0A = entry->unk_5A;
        block->body.wides[i].unk_0C = entry->unk_5C;
        for (j = 0; j < 10; j++) {
            block->body.wides[i].motionEntries[j] = entry->motionEntries[j];
        }
    }
    block->random = Get_Rnd_001B8CD0(10, 0);
    for (id = 1; id < 0x11; id++) {
        for (j = 0; j < 0x58; j++) {
            if (ov02ItemFlagIsSet(id, j + 1) != 0) {
                block->body.itemUses[j] |= 0x80000000;
            }
        }
        for (j = 0; j < 0x58; j++) {
            if (ov02SlotFlagIsSet(id, j + 1) != 0) {
                block->body.slotUses[j] |= 0x80000000;
            }
        }
        for (j = 0; j < 0x36; j++) {
            if (ov02ActionKeyIsHeld(id, j + 1) != 0) {
                block->body.actionUses[j] |= 0x80000000;
            }
        }
    }
}
