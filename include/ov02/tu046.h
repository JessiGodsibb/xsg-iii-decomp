/* header_harvest: hand-maintained (the item records of tu010 that tu046 and tu047 read). */
#ifndef INCLUDE_OV02_TU046_H
#define INCLUDE_OV02_TU046_H

#include "shared.h"
#include "ov02/tu071.h"

/* A target or motion entry: the item numbers it holds. */
typedef struct EntryItems {
    u8 unmodeled_00[0xE];
    s8 unk_0E;                          /* +0x0E: what ov02EntryByteByKind returns, not sure */
    u8 unk_0F;
    u8 items[4];                        /* +0x10 */
} EntryItems;

/* An item of the pool; value is unaligned. */
typedef struct ItemPoolEntry {
    u8 unmodeled_00[8];
    u16 kind;                           /* +0x08 */
    u16 flags;                          /* +0x0A */
    s32 value __attribute__((packed));  /* +0x0C */
} ItemPoolEntry;

EntryItems *ov02TargetEntryGet(s32 entryNumber);
EntryItems *ov02MotionEntryGet(s32 entryNumber);
ItemPoolEntry *ov02PoolEntryGet(s32 entryNumber);

void unitApplyPoolItem(BattleUnitSide *unit, s32 item);

#endif /* INCLUDE_OV02_TU046_H */
