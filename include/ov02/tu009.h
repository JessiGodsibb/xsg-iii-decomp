#ifndef INCLUDE_OV02_TU009_H
#define INCLUDE_OV02_TU009_H

#include "ov02/tu003.h"

#include "shared.h"
#include "ov02/tu071.h"

/* CombatCommand.flags */
#define OV02_SLOT_OWNER_VOICE 0x01      /* unitCmdPlayOwnerSound plays the command's sound */
#define OV02_SLOT_TARGETS_ARG_A 0x02    /* the command targets through commandArgA, not commandArgB */
#define OV02_SLOT_REFRESH_ON_DONE 0x20  /* unitCmdStartSlotCode and unitCmdStartSlotCodeRefresh refresh when the actor is done */
/* The target reacts once to the whole command (monsApplySefFlags), unitCmdShortStep skips the z move of its step 1, and only
 * a unit with motionFlags bit 0x10 that does not face away can be the target. */
#define OV02_SLOT_SINGLE_REACTION 0x40

/* CombatCommand.moveFlags: the command neither sets up nor runs its short z move. */
#define OV02_SLOT_NO_SHORT_STEP 0x80

/* CombatCommand.flags of an item or a slot entry: it is used on the whole party. */
#define ITEM_TARGETS_PARTY 0x08

/* CombatCommand.readyFlags and EquipItemRecord.flags: the item cannot be sold (the shop's sell list, main/tu187). */
#define ITEM_NOT_SELLABLE 0x20

/* CombatCommand.classFlags of a category 0 item: what it restores. */
#define ITEM_RESTORES_HP 0x01
#define ITEM_RESTORES_EP 0x02
#define ITEM_RESTORES_STATS 0x10
#define ITEM_RESTORES_EXPERIENCE 0x20
/* The item can always be used. */
#define ITEM_ALWAYS_USABLE 0x80

/* CombatCommand.actionMask of an ITEM_RESTORES_STATS item: the BattleStats fields it raises (caps 999 for the shorts,
 * 99 for the bytes, 9999 for maxHp, 999 for maxEp, 100 for gaugePercent). */
#define ITEM_RAISES_PHYS_ATTACK 0x0010
#define ITEM_RAISES_PHYS_DEFENCE 0x0020
#define ITEM_RAISES_HIT_RATE 0x0040
#define ITEM_RAISES_EVADE_RATE 0x0080
#define ITEM_RAISES_MAG_ATTACK 0x0100
#define ITEM_RAISES_MAG_DEFENCE 0x0200
#define ITEM_RAISES_ROLL_BIAS 0x0400
#define ITEM_RAISES_CRIT_RATE 0x0800
#define ITEM_RAISES_MAX_HP 0x1000
#define ITEM_RAISES_MAX_EP 0x2000
#define ITEM_RAISES_GAUGE 0x4000

/* A stat and what an equipped item adds to it. */
typedef struct StatDelta {
    s8 kind;
    s8 amount;
} StatDelta;

/* The head of an equipment record. The tables have strides of 0x14 to 0x1C bytes; what +0x10 holds depends on the table. */
typedef struct EquipRecord {
    u8 unmodeled_00[0xE];
    s8 unk_0E;                          /* +0x0E: what ov02EntryByteByKind returns, not sure */
    u8 unk_0F;
    union {                             /* +0x10 */
        StatDelta deltas[4];            /* template and profile entries */
        u8 items[4];                    /* target and motion entries: numbers of pool entries */
        s32 maxHp;                      /* def entries */
        u16 maxEp;                      /* sequence entries */
    };
    u8 unmodeled_18[0x1A - 0x18];
    s8 joint;                           /* +0x1A: template entries: the joint the weapon is attached to */
} EquipRecord;

/* The same records as main sees them: the item record of categories 1..7 (main/tu177 itemDataGet). Kept apart from
 * EquipRecord on purpose: EquipRecord's s32 maxHp makes it 4-aligned (ov02/tu014 reads it with lw), while main reads
 * price with lwl/lwr, which only a 2-aligned record gives. */
typedef struct EquipItemRecord {
    u8 unmodeled_00[0x04];
    u16 flags;                          /* +0x04: ITEM_NOT_SELLABLE */
    u16 equipType;                      /* +0x06: category 3 compares it with gEquipKindTypes */
    UnalignedU32 price;                 /* +0x08 */
    u16 characterMask;                  /* +0x0C: bit (character - 1) = the character can equip the item */
    u8 unmodeled_0E[0x10 - 0x0E];
    union {                             /* +0x10 */
        StatDelta deltas[4];            /* equipment: the stats it changes (seVoiceRecordTableDraw) */
        struct {
            s16 capacity;               /* +0x10: category 6 (E.S. parts), the skill cost it can carry */
            u8 unmodeled_12[0x14 - 0x12];
            s16 cost;                   /* +0x14: category 7, the cost of a skill */
        };
    };
} EquipItemRecord;

/* An item of the pool; value is unaligned. */
typedef struct ItemPoolEntry {
    u8 unmodeled_00[8];
    u16 kind;                           /* +0x08 */
    u16 flags;                          /* +0x0A */
    s32 value __attribute__((packed));  /* +0x0C */
} ItemPoolEntry;

/* A status of a row (8 bytes). */
typedef struct StatRowRecord {
    s16 nameOffset;                     /* +0x00 */
    s16 helpOffset;                     /* +0x02 */
    s16 turns;                          /* +0x04: what calcStatSetBit stores for the status */
    s16 unk_06;
} StatRowRecord;

/* The growth of a party member (0x2C bytes). */
typedef struct Ov02FormEntry {
    u8 unmodeled_00[6];
    struct {
        u8 unmodeled_00[0x10];
        u16 target[11];                 /* +0x16: the totals at level 100 */
    } growth;
} Ov02FormEntry;

/* An entry of a group: what a party member learns. */
typedef struct Ov02GroupEntry {
    u8 kind;
    u8 id;
} Ov02GroupEntry;

typedef struct Ov02Group {
    Ov02GroupEntry entries[10];
} Ov02Group;

/* An enemy formation (8 bytes). */
typedef struct BlockEntry {
    u8 ids[5];                          /* +0x00: the unit keys, 0 for none */
    s8 unk_05;
    u8 unk_06;                          /* +0x06: the rank it needs, 0 for any */
} BlockEntry;

/* A drop record (0x14 bytes) of an enemy unit. */
typedef struct DropRecord {
    s32 unk_00 __attribute__((packed));
    s16 unk_04;
    s16 unk_06;
    u8 chanceB;                         /* +0x08 */
    u8 chanceA;                         /* +0x09 */
    u8 unk_0A;
    u8 itemB;                           /* +0x0B */
    u8 itemA;                           /* +0x0C */
    u8 firstCategory;                   /* +0x0D: 0 when there is no first drop */
    u8 countB;                          /* +0x0E */
    u8 countA;                          /* +0x0F */
    u8 firstId;                         /* +0x10 */
    u8 unmodeled_11[0x14 - 0x11];
} DropRecord;

u8 *ov02DataSectionGet(s32 sectionOffset);
char *ov02NameOrHelpGet(u8 *table, s16 *offsets, s32 field);
char *ov02NameOrHelpGetB(u8 *table, s16 *offsets, s32 field);
BattleStats *batUnitRecordGet(s32 entryNumber);
s16 *roboKeyTableGet(s32 entryNumber);

/* The command record entryNumber of each table, 0 for entry 0. The records of ov02ChunkedEntryGet and ov02SlotEntryGet are
 * 0x20 bytes: they end before CombatCommand.values. */
CombatCommand *ov02ChunkedEntryGet(s32 entryNumber);
CombatCommand *ov02ItemEntryGet(s32 entryNumber);
CombatCommand *ov02SlotEntryGet(s32 entryNumber);
CombatCommand *ov02ActionEntryGet(s32 entryNumber);
CombatCommand *ov02BattleSlotGet(s32 entryNumber);

StatRowRecord *ov02PairEntryGet(s32 set, s32 entryNumber);
ItemPoolEntry *ov02PoolEntryGet(s32 entryNumber);
EquipRecord *ov02TargetEntryGet(s32 entryNumber);
EquipRecord *ov02TemplateEntryGet(s32 entryNumber);
EquipRecord *ov02ProfileEntryGet(s32 entryNumber);
EquipRecord *ov02DefEntryGet(s32 entryNumber);
EquipRecord *ov02SequenceEntryGet(s32 entryNumber);
EquipRecord *ov02EffectEntryGet(s32 entryNumber);
EquipRecord *ov02MotionEntryGet(s32 entryNumber);
u8 *ov02WordEntryGet(s32 entryNumber);
Ov02FormEntry *ov02FormEntryGet(s32 entryNumber);
DropRecord *ov02DropRecordGet(s32 entryNumber);
Ov02Group *ov02GroupEntryGet(s32 entryNumber);
s16 *ov02ShortEntryGet(s32 entryNumber);
BlockEntry *ov02BlockEntryGet(s32 entryNumber);
s32 ov02EntryByteByKind(s32 kind, s32 entryNumber);

#endif /* INCLUDE_OV02_TU009_H */
