/*
 * OV02 original TU 3: 0x00a81b48..0x00a837c0 (26 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/tu003.h"

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A81B48);

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A81CD0);

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A81E40);

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A81FC8);

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A821D8);

void func_00A81FC8(RoboRecordEntry *entry, RoboActorSlot *slot);
void func_00A821D8(RoboRecordEntry *entry, RoboActorSlot *slot);

void battleUnitSetValueByKind(RoboRecordEntry *entry, RoboActorSlot *slot) {
    if (entry->battleHandlerLink->battleHandlerKind == 2) {
        func_00A821D8(entry, slot);
        return;
    }
    func_00A81FC8(entry, slot);
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A82260);

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A82308);

signed char battleUnitGetStatsByte13(BattleUnitSide *battleUnit) {
    return battleUnit->stats->unk_13;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A823C0);

s32 battleUnitPairFlagTest(RoboRecordEntry *entry, RoboActorSlot *slot)
{
    s32 pairFlagsMatch;

    pairFlagsMatch = 1;
    if (!(entry->unit->targetingFlags & 0x80))
    {
        pairFlagsMatch = 0x400;
        pairFlagsMatch = (slot->unit->targetingFlags & pairFlagsMatch) != 0;
    }
    return pairFlagsMatch;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A82668);

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A82800);

void func_00A82668(RoboRecordEntry *entry, RoboActorSlot *slot);
void func_00A82800(RoboRecordEntry *entry, RoboActorSlot *slot);

void battleUnitSetValueByKindSecondary(RoboRecordEntry *entry, RoboActorSlot *slot) {
    if (entry->battleHandlerLink->battleHandlerKind == 2) {
        func_00A82800(entry, slot);
        return;
    }
    func_00A82668(entry, slot);
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A828D8);

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A829B0);

s32 battleUnitStatBonus(RoboRecordEntry *sourceEntry, RoboActorSlot *targetSlot) {
    s32 bonusBase;
    BattleUnitSide *bonusTarget;

    bonusTarget = targetSlot->unit;
    if (sourceEntry->battleHandlerLink->battleHandlerKind == 0) {
        bonusBase = bonusTarget->stats->bonusForKindZero;
    } else {
        bonusBase = bonusTarget->stats->bonusForOtherKinds;
    }
    return bonusBase * 3;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A82A98);

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A831C0);

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A83258);

s32 flagsFirstSetBit(s32 bitField)
{
  s32 bitIndex;
  s32 bitMask;
  unsigned int lowBit;
  bitMask = 1;
  bitIndex = 0;
  lowBit = 1;
  if (!(bitField & lowBit))
  {
    for (;;)
    {
      bitIndex += 1;
      bitMask *= 2;
      if (bitIndex < 5)
      {
        if (!(bitField & bitMask))
        {
          continue;
        }
      }
      break;
    }

  }
  return bitIndex;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A83310);

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A83418);

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A834A0);

INCLUDE_ASM("asm/nonmatchings/ov02/tu003", func_00A83618);

struct BattleUnitLookupKeyView;
struct BattleUnitLookupKeyView *unitGetValueById(s32 unitId);
BattlePoolEntry *battleEntrySlot(int key);

/* Copies the two caps of each unit's stats into the current amounts of its key slot, whose head is read as BattleStats
 * (as in ov02/calc). */
void battleEntriesCopyStats(s32 reserved0, s32 reserved1) {
    s32 copiedStatValue;
    s32 hasMoreSlots;
    s32 battleEntryKey;
    BattleStats *battleEntry;
    BattleStats *sourceBattleStats;

    battleEntryKey = 1;
    do {
        battleEntry = (BattleStats *) battleEntrySlot(battleEntryKey);
        sourceBattleStats = (BattleStats *) unitGetValueById(battleEntryKey);
        battleEntryKey += 1;
        copiedStatValue = sourceBattleStats->currentCap;
        hasMoreSlots = battleEntryKey < 0x12;
        battleEntry->secondaryAmount = sourceBattleStats->secondaryCap;
        battleEntry->currentAmount = copiedStatValue;
    } while (hasMoreSlots != 0);
}
