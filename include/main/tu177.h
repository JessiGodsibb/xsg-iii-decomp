/* header_harvest: hand-maintained (owner header of main/tu177; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU177_H
#define INCLUDE_MAIN_TU177_H

/* Types owned by main/tu177 and shared with other TUs: ItemData, the record itemDataGet returns (its members are the
   ov02 data records). The character block the equipment slots live in is BattleStats (main/battle_stats.h), which
   unitGetValueById returns. */

#include "shared.h"
#include "ov02/tu009.h"

/* The EquipRecord of an item as main reads it: only 2-aligned, so price (+0x08) reads compile to lwl/lwr. */
typedef EquipRecord ItemEquipRecord __attribute__((aligned(2)));

/* The record itemDataGet returns for an item: its layout is chosen by the category the item belongs to. */
typedef union ItemData {
    CombatCommand consumable;           /* category 0 */
    ItemEquipRecord equipment;          /* categories 1..7 */
} ItemData;

s32 inventoryHeldItemsCollect(u8 *itemIds, s32 category);
s32 slotKindResolve(s32 pagedEntryId);
s32 itemEquipSlotGet(s32 category, s32 itemId);
s32 itemCharacterCanEquip(s32 character, s32 category, s32 itemId);
s16 *equipSlotGet(s32 character, s32 slot);
ItemData *itemDataGet(s32 category, s32 itemId);
s32 itemPriceGet(s32 category, ItemData *item);
char *itemTextGet(s32 category, s32 itemId, s32 textKind);
s32 inventoryCountGet(s32 category, s32 item);
s32 inventoryCountAdd(s32 category, s32 itemId, s32 delta);
s32 itemPartyUse(ItemData *item, s32 itemId);
s32 itemCharacterUse(s32 character, s32 itemId);
s32 characterSlotValuesCollect(s32 character, u8 *values);
u8 *equipDescriptorGet(s32 itemId);

#endif /* INCLUDE_MAIN_TU177_H */
