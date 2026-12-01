#include "common.h"
#include "main/tu177.h"
#include "main/battle_shared.h"
#include "main/tu060.h"
#include "main/tu176.h"
#include "ov02/tu009.h"
#include "ov02/tu010.h"
#include "ov02/tu015.h"
#include "ov02/tu017.h"

/* Collects every item id 1..0xBF of category whose inventory count is > 0 into itemIds[]; returns the count. */
s32 inventoryHeldItemsCollect(u8 *itemIds, s32 category) {
    s32 itemId;
    s32 count;

    count = 0;
    for (itemId = 1; itemId < 0xC0; itemId++) {
        if (itemCountGet(category, itemId) > 0) {
            itemIds[count] = itemId;
            count++;
        }
    }
    return count;
}

extern unsigned char gPagedEntryKindTable[];

s32 slotKindResolve(s32 pagedEntryId) {
    if (!(pagedEntryId < 0xB)) {
        return 7;
    }
    return gPagedEntryKindTable[pagedEntryId];
}

extern signed char gItemCategoryEquipSlots[];

/* The equip slot an item of category goes in (gItemCategoryEquipSlots); -1 when it cannot be equipped. Slot 0 items
 * from 0x6C up go in slot 6 or 5 by their descriptor, slot 2 items in slot 3, 4 or 2 by their equipment type. */
s32 itemEquipSlotGet(s32 category, s32 itemId) {
    s32 slot;
    u8 *desc;
    u16 type;

    slot = gItemCategoryEquipSlots[category];
    if (slot == 0) {
        if (itemId >= 0x6C) {
            desc = equipDescriptorGet(itemId);
            if (desc[0] == 0) {
                slot = 6;
            } else {
                desc = equipDescriptorGet(itemId);
                if (desc[0] == 1) {
                    slot = 5;
                }
            }
        }
    } else if (slot == 2) {
        type = itemDataGet(category, itemId)->equipment.equipType;
        switch (type) {
        case 2:
            slot = 3;
            break;
        case 1:
            slot = 4;
            break;
        case 4:
            break;
        default:
            slot = -1;
            break;
        }
    }
    return slot;
}

/* Can character equip/use the item (category,itemId): characterMask bit (character - 1). */
s32 itemCharacterCanEquip(s32 character, s32 category, s32 itemId) {
    ItemData *item;
    s32 bit;

    item = itemDataGet(category, itemId);
    if (item == 0 || character == 0) {
        return 0;
    }
    bit = 1 << (character - 1);
    return (bit & item->equipment.characterMask) != 0;
}

/* Address of the item id in equipment slot `slot` of character: slots 0, 5 and 6 sit in the character's
   gBattleRosterTable record (0 and 5 share newGameDefaults[0]), slots 1..4 are equipSlots[slot + 2] and the others
   equipSlots[slot] of the character's BattleStats record. */
s16 *equipSlotGet(s32 character, s32 slot) {
    BattleStats *stats = unitGetValueById(character);
    s16 *slotItem;

    switch (slot) {
    case 0:
        slotItem = &gBattleRosterTable.characters[character].newGameDefaults[0];
        break;
    case 1:
        slotItem = &stats->armor;
        break;
    case 2:
    case 3:
    case 4:
        slotItem = &stats->accessories[slot - 2];
        break;
    case 5:
    case 6:
        slotItem = &gBattleRosterTable.characters[character].newGameDefaults[slot - 5];
        break;
    case 7:
        slotItem = &stats->frame;
        break;
    case 8:
        slotItem = &stats->generator;
        break;
    case 9:
        slotItem = &stats->cpu;
        break;
    case 10:
    default:
        slotItem = &stats->disks[slot - 10];
        break;
    }
    return slotItem;
}

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_00222848);

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_002228E8);

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_00222AC0);

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_00222BF8);

/* Item data record of itemId in category, from the overlay table of that category (category 0 by default): the
   ov02/tu009 entry getter of the category returns the ItemData member of that category. */
ItemData *itemDataGet(s32 category, s32 itemId) {
    void *item;

    switch (category) {
    default:
    case 0:
        item = ov02BattleSlotGet(itemId);
        break;
    case 1:
        item = ov02TemplateEntryGet(itemId);
        break;
    case 2:
        item = ov02ProfileEntryGet(itemId);
        break;
    case 3:
        item = ov02TargetEntryGet(itemId);
        break;
    case 4:
        item = ov02DefEntryGet(itemId);
        break;
    case 5:
        item = ov02SequenceEntryGet(itemId);
        break;
    case 6:
        item = ov02EffectEntryGet(itemId);
        break;
    case 7:
        item = ov02MotionEntryGet(itemId);
        break;
    }
    return item;
}

/* Item price (unaligned u32): category 0 at CombatCommand.price (+0x20), categories 1..7 at EquipItemRecord.price
 * (+0x08). NULL-safe. */
s32 itemPriceGet(s32 category, ItemData *item) {
    if (item == 0) {
        return 0;
    }
    if (category == 0) {
        return item->consumable.price;
    }
    return item->equipment.price;
}

/* Text textKind (0 and 1 in the callers) of itemId in category, from the overlay text getter of that category
   (category 0 by default). */
char *itemTextGet(s32 category, s32 itemId, s32 textKind) {
    char *text;

    switch (category) {
    default:
    case 0:
        text = ov02BattleSlotTextGet(itemId, textKind);
        break;
    case 1:
        text = ov02TemplateEntryTextGet(itemId, textKind);
        break;
    case 2:
        text = ov02ProfileEntryTextGet(itemId, textKind);
        break;
    case 3:
        text = ov02TargetEntryTextGet(itemId, textKind);
        break;
    case 4:
        text = ov02DefEntryTextGet(itemId, textKind);
        break;
    case 5:
        text = ov02SequenceEntryTextGet(itemId, textKind);
        break;
    case 6:
        text = ov02EffectEntryTextGet(itemId, textKind);
        break;
    case 7:
        text = ov02MotionEntryTextGet(itemId, textKind);
        break;
    case 8:
        text = ov02SmallEntryTextGet(itemId, textKind);
        break;
    }
    return text;
}

/* Returns the inventory count of item in category (gInventoryTable). */
s32 inventoryCountGet(s32 category, s32 item) {
    return itemCountGet(category, item);
}

/* Adds delta to the inventory count of itemId in category and clamps it to 0..99. Returns the new count, as the
 * tu060 setter itemCountSet returns the value it stores. */
s32 inventoryCountAdd(s32 category, s32 itemId, s32 delta) {
    s32 count;

    count = inventoryCountGet(category, itemId) + delta;
    if (count < 0) {
        count = 0;
    }
    if (count > 99) {
        count = 99;
    }
    gInventoryTable[itemId + category * INVENTORY_CATEGORY_CAPACITY] = count;
    return count;
}

/* Whole-party branch of itemCharacterUse: usable when any member of the item's roster (readyFlags bit 0x10) is below
 * max HP or EP; then applies the item through the roster's first member and removes one from the inventory. */
s32 itemPartyUse(ItemData *item, s32 itemId) {
    s32 canUse;
    s32 i, count;
    u32 readyFlags;
    s32 roster;
    s32 classFlags;
    s32 rosterId;
    BattleStats *stats;

    canUse = 0;
    i = 0;
    readyFlags = item->consumable.readyFlags;
    roster = (readyFlags >> 4) & 1;
    count = battleRosterEntryIdCountGet(roster);
    /* The plain `for (i = 0; i < count; i++)` and `while (i < count)` loops compile to a slt/beq entry test
       and another register order; the original tests count > 0 once and runs a do-while. */
    if (count > 0) {
        do {
            stats = unitGetValueById(battleRosterEntryIdGet(i++, roster));
            classFlags = item->consumable.classFlags;
            if ((classFlags & ITEM_RESTORES_HP) && stats->hp != stats->maxHp) {
                canUse = 1;
            }
            if ((classFlags & ITEM_RESTORES_EP) && stats->ep != stats->maxEp) {
                canUse = 1;
            }
            if (canUse) {
                break;
            }
        } while (i < count);
    }
    if (canUse) {
        rosterId = battleRosterEntryIdGet(0, roster);
        unitUseBattleSlot(rosterId, rosterId, itemId);
        inventoryCountAdd(0, itemId, -1);
    }
    return canUse;
}

/* Uses item (category 0) on character: checks the relevant stat caps for the item's effect bits (classFlags),
 * applies it and removes one from the inventory. The whole-party target (ITEM_TARGETS_PARTY) is
 * delegated to itemPartyUse with a tail call. */
s32 itemCharacterUse(s32 character, s32 itemId) {
    ItemData *item = itemDataGet(0, itemId);
    s32 canUse = 0;
    BattleStats *status;
    Ov02ExpRecord *expRecord;
    s32 classFlags;
    u16 statMask;
    s32 newCount;

    if (item->consumable.flags & ITEM_TARGETS_PARTY) {
        return itemPartyUse(item, itemId);
    }

    status = unitGetValueById(character);
    expRecord = &gOv02ExpRecords[character - 1];
    classFlags = item->consumable.classFlags;

    if ((classFlags & ITEM_RESTORES_HP) && status->hp != status->maxHp) {
        canUse = 1;
    }
    if ((classFlags & ITEM_RESTORES_EP) && status->ep != status->maxEp) {
        canUse = 1;
    }
    if ((classFlags & ITEM_RESTORES_EXPERIENCE) && expRecord->expPoints < 99999) {
        canUse = 1;
    }
    if (classFlags & ITEM_RESTORES_STATS) {
        statMask = item->consumable.actionMask;
        if ((statMask & ITEM_RAISES_PHYS_ATTACK) && status->physAttack < 999) {
            canUse = 1;
        }
        if ((statMask & ITEM_RAISES_PHYS_DEFENCE) && status->physDefence < 999) {
            canUse = 1;
        }
        if ((statMask & ITEM_RAISES_HIT_RATE) && status->hitRate < 99) {
            canUse = 1;
        }
        if ((statMask & ITEM_RAISES_EVADE_RATE) && status->evadeRate < 99) {
            canUse = 1;
        }
        if ((statMask & ITEM_RAISES_MAG_ATTACK) && status->magAttack < 999) {
            canUse = 1;
        }
        if ((statMask & ITEM_RAISES_MAG_DEFENCE) && status->magDefence < 999) {
            canUse = 1;
        }
        if ((statMask & ITEM_RAISES_ROLL_BIAS) && status->rollBias < 99) {
            canUse = 1;
        }
        if ((statMask & ITEM_RAISES_CRIT_RATE) && status->critRate < 99) {
            canUse = 1;
        }
        if ((statMask & ITEM_RAISES_MAX_HP) && status->maxHp < 9999) {
            canUse = 1;
        }
        if ((statMask & ITEM_RAISES_MAX_EP) && status->maxEp < 999) {
            canUse = 1;
        }
        if ((statMask & ITEM_RAISES_GAUGE) && status->gaugePercent < 100) {
            canUse = 1;
        }
    }
    if (classFlags & ITEM_ALWAYS_USABLE) {
        canUse = 1;
    }

    if (canUse) {
        newCount = inventoryCountGet(0, itemId) - 1;
        if (newCount < 0) {
            newCount = 0;
        }
        unitUseBattleSlot(character, character, itemId);
        itemCountSet(0, itemId, newCount);
    }
    return canUse;
}

/* The zero-terminated list of values 1..7 characterSlotValuesCollect tests. */
const u8 gCharacterSlotValues[] = { 1, 2, 3, 4, 5, 6, 7, 0 };

/* Copies every value of gCharacterSlotValues that ov02SlotFlagIsSet accepts for character into values[];
   returns the count. */
s32 characterSlotValuesCollect(s32 character, u8 *values) {
    s32 i;
    s32 count;

    count = 0;
    for (i = 0; gCharacterSlotValues[i] != 0; i++) {
        if (ov02SlotFlagIsSet(character, gCharacterSlotValues[i]) != 0) {
            values[count] = gCharacterSlotValues[i];
            count++;
        }
    }
    return count;
}

/* Out-of-battle use of a healing entry of the EP-cost slot table (ov02SlotEntryGet): whole-party entries
   (ITEM_TARGETS_PARTY) are usable when any roster-0 member is below max HP, the others when character is; then
   applies it (unitUseSlotOnTargets). casterId is only forwarded to unitUseSlotOnTargets. */
s32 etherHealUse(s32 casterId, s32 character, s32 slotId) {
    s32 i, count;
    s32 needsHeal;
    s32 rosterId;
    BattleStats *stats;

    needsHeal = 0;
    if (ov02SlotEntryGet(slotId)->flags & ITEM_TARGETS_PARTY) {
        count = battleRosterEntryIdCountGet(0);
        for (i = 0; i < count; i++) {
            rosterId = battleRosterEntryIdGet(i, 0);
            stats = unitGetValueById(rosterId);
            if (stats->hp != stats->maxHp) {
                needsHeal = 1;
                break;
            }
        }
    } else {
        stats = unitGetValueById(character);
        needsHeal = (stats->hp != stats->maxHp);
    }
    if (needsHeal) {
        unitUseSlotOnTargets(casterId, character, slotId);
    }
    return needsHeal;
}

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_002233A8);

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_002234F8);

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_00223778);

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_00223830);

extern unsigned char gRecordSlotBitTable[];

s32 recordSlotFieldBitTest(s32 recordNumber, s32 slotNumber, s32 fieldDisplacement, s32 bitNumber)
{
  s32 recordStrideOffset;
  s32 selectedBits;
  u8 *packedSlotByte;
  recordStrideOffset = recordNumber * 0x24;
  packedSlotByte = &gRecordSlotBitTable[((slotNumber >> 1) * 8) + (fieldDisplacement + recordStrideOffset)];
  selectedBits = (*packedSlotByte) & (1 << (bitNumber + ((slotNumber & 1) * 4)));
  return selectedBits != 0;
}

void func_00223DC0(s32 record, s32 slot, s32 field, s32 bit);

void recordSlotFlagApply(s32 recordNumber, s32 slotNumber) {
    func_00223DC0(recordNumber, slotNumber, 7, 0);
}

s32 recordSlotFieldBitTest();

s32 recordSlotFlagTest(s32 recordNumber, s32 slotNumber) {
    return recordSlotFieldBitTest(recordNumber, slotNumber, 7, 0);
}

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_00223970);

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_002239B0);

s32 slotKindFromMode(s32 unused, s32 mode)
{
  return (!(mode < 2)) ? (7) : (8);
}

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_00223B08);

/* Skill-board node entries {type << 8 | value}: pages 0 and 1 of characters 1.. by [page][row][column], and
   pages 2 and up (page & 1) of every character by [page][row - 1][column] (rows 1..6). */
extern u16 gSkillBoardNodes[][2][8][4];
extern u16 gSkillBoardUpperNodes[][2][6][8];

/* Type (high byte) of the skill-board node at page, row and column of character; 0 for row 0 of pages 2 and up. */
u8 skillBoardNodeTypeGet(s32 character, s32 page, s32 row, s32 column) {
    if (page >= 2) {
        page &= 1;
        row--;
        if (row < 0) {
            return 0;
        }
        return gSkillBoardUpperNodes[character][page][row][column] >> 8;
    }
    return gSkillBoardNodes[character - 1][page][row][column] >> 8;
}

/* Value (low byte) of the same skill-board node. */
u8 skillBoardNodeValueGet(s32 character, s32 page, s32 row, s32 column) {
    if (page >= 2) {
        page &= 1;
        row--;
        if (row < 0) {
            return 0;
        }
        return gSkillBoardUpperNodes[character][page][row][column];
    }
    return gSkillBoardNodes[character - 1][page][row][column];
}

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_00223CE0);

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_00223D58);

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_00223DC0);

/* Two-byte equip descriptor {flags, paired id} for item id (tu187 prototype). */
extern unsigned char gEquipDescriptors[][2];

u8 *equipDescriptorGet(s32 itemId) {
    s32 idx;

    idx = itemId;
    if (!(idx < 0xAE)) {
        idx = 0;
    }
    return gEquipDescriptors[idx];
}

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_00223F98);

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_00224058);

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_00224118);

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_002241A0);

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_00224310);

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_00224420);

INCLUDE_ASM("asm/main/nonmatchings/tu177", func_00224508);

s32 recordActiveSlotCount(s32 recordNumber)
{
  s32 slotNumber;
  s32 activeSlotIndex;
  s32 activeSlotCount;
  activeSlotIndex = 0;
  activeSlotCount = 0;
  do
  {
    slotNumber = activeSlotIndex + 0xA;
    if ((*equipSlotGet(recordNumber, slotNumber)) != 0)
    {
      activeSlotCount = activeSlotCount + 1;
    }
    activeSlotIndex += 1;
  }
  while (activeSlotIndex < 0xA);
  return activeSlotCount;
}
