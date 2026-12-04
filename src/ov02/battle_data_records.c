/*
 * Battle data tables: the record accessors of the battle overlay. Original TU 9, 0x00a84170..0x00a84998
 * (28 functions). Each accessor reads one table of the overlay's data section, selected by its section id,
 * and returns the record of an entry number (1-based; entry 0 means "no record").
 */
#include "common.h"
#include "shared.h"
#include "ov02/battle_data_records.h"
#include "main/battle_shared.h"

/* Section ids of battleDataSectionTable, one per table: the id names the record type the accessor returns. */
#define SECTION_RECORD14 0x10
#define SECTION_ROBO_KEYS 0x14          /* s16 keys of the E.S. units, 0xE bytes each */
#define SECTION_DROP 0x58
#define SECTION_FORM 0x5C
#define SECTION_WORD 0x60
#define SECTION_GROUP 0x68
#define SECTION_SHORT 0x6C
#define SECTION_BLOCK 0x70

/* Record strides of the tables above (the struct sizes of ov02/battle_data_records.h where they match). */
#define COMMAND_RECORD_SIZE 0x20
#define ROBO_KEY_SIZE 0x0E
#define POOL_ENTRY_SIZE 0x14
#define TEMPLATE_ENTRY_SIZE 0x1C
#define PROFILE_ENTRY_SIZE 0x18
#define EQUIP_ENTRY_SIZE 0x14
#define MOTION_ENTRY_SIZE 0x18
#define FORM_ENTRY_SIZE 0x2C
#define DROP_RECORD_SIZE 0x14
#define GROUP_ENTRY_SIZE 0x14
#define BLOCK_ENTRY_SIZE 8
#define STAT_ROW_SIZE 8

/* Entry numbers of the first unit records and the first entries of the second command table. */
#define BLOCK_ENTRY_COUNT 0x190
#define SMALL_BLOCK_ENTRY_COUNT 0x40

/* Kinds of battleEntryByteByKind: the table each entryKind reads. */
#define ENTRY_KIND_BATTLE_SLOT 1
#define ENTRY_KIND_TEMPLATE 2
#define ENTRY_KIND_PROFILE 3
#define ENTRY_KIND_TARGET 4
#define ENTRY_KIND_DEF 5
#define ENTRY_KIND_SEQUENCE 6
#define ENTRY_KIND_EFFECT 7
#define ENTRY_KIND_MOTION 8
#define ENTRY_KIND_SMALL_BLOCK 9

/* The section table of the overlay: the offset of each section is stored at 0x4CC8C0 (data, not a symbol). */
u8 *battleDataSectionGet(s32 sectionOffset) {
    return &battleDataSectionTable[*(s32 *) (0x4CC8C0 + sectionOffset)];
}

/* A text record of a table: field 1 selects the description (offsets[1]), any other field the name (offsets[0]). */
char *battleNameOrHelpGet(u8 *table, s16 *offsets, s32 textField)
{
    if (textField == 1) {
        return (char *) table + offsets[1];
    }
    return (char *) table + offsets[0];
}

/* The same body as battleNameOrHelpGet; the original keeps both functions. */
char *battleNameOrHelpGetB(u8 *table, s16 *offsets, s32 textField)
{
    if (textField == 1) {
        return (char *) table + offsets[1];
    }
    return (char *) table + offsets[0];
}

/* The stats of a battle unit: entries 1..17 are in the low unit table, the rest in the high one. */
BattleStats *batUnitRecordGet(s32 entryNumber)
{
    s32 index;
    s32 section;

    if (entryNumber == 0) {
        return 0;
    }
    if (entryNumber < BATTLE_UNIT_COUNT) {
        index = entryNumber - 1;
        section = SECTION_UNIT_STATS_LOW;
    } else {
        if (entryNumber >= UNIT_RECORD_END) {
            return 0;
        }
        index = entryNumber - BATTLE_UNIT_COUNT;
        section = SECTION_UNIT_STATS_HIGH;
    }
    return (BattleStats *) (battleDataSectionGet(section) + index * UNIT_STATS_SIZE);
}

/* The 0x14-byte record of an entry of the record-14 table. */
u8 *battleRecord14Get(s32 entryNumber) {
    if (entryNumber >= BATTLE_UNIT_COUNT) {
        return 0;
    }
    return battleDataSectionGet(SECTION_RECORD14) + ((entryNumber - 1) * 0x14);
}

/* The robo key of an E.S. unit (s16 array of 7 keys per entry). */
s16 *roboKeyTableGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (s16 *) (battleDataSectionGet(SECTION_ROBO_KEYS) + ((entryNumber - 1) * ROBO_KEY_SIZE));
}

/* The command record of an entry: the low table holds entries 1..98, the high table the rest from 0x63 on. */
CombatCommand *battleChunkedEntryGet(s32 entryNumber)
{
    s32 sectionOffset;
    s32 entryWithinSection;

    if (entryNumber == 0)
    {
        return 0;
    }
    if (entryNumber >= COMMAND_HIGH_FIRST)
    {
        entryWithinSection = entryNumber - COMMAND_HIGH_FIRST;
        sectionOffset = SECTION_COMMAND_HIGH;
    }
    else
    {
        entryWithinSection = entryNumber - 1;
        sectionOffset = SECTION_COMMAND_LOW;
    }
    return (CombatCommand *) (battleDataSectionGet(sectionOffset) + (entryWithinSection << 5));
}

/* The item record of an entry of the item table. */
CombatCommand *battleItemEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (CombatCommand *) battleDataSectionGet(SECTION_ITEM) + (entryNumber - 1);
}

/* The slot record of an entry; the table is read one record back, as the original does. */
CombatCommand *battleSlotEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (CombatCommand *) ((battleDataSectionGet(SECTION_SLOT) + (entryNumber << 5)) - COMMAND_RECORD_SIZE);
}

/* The action record of an entry of the action table. */
CombatCommand *battleActionEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (CombatCommand *) battleDataSectionGet(SECTION_ACTION) + (entryNumber - 1);
}

/* The battle slot record of an entry. */
CombatCommand *battleSlotGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (CombatCommand *) battleDataSectionGet(SECTION_BATTLE_SLOT) + (entryNumber - 1);
}

/* The StatRowRecord of an entry of pair pairSet 0 or 1 (pairSet 1 uses the second table). */
StatRowRecord *battlePairEntryGet(s32 pairSet, s32 entryNumber)
{
    if (entryNumber >= PAIR_ENTRY_COUNT) {
        return 0;
    }
    return (StatRowRecord *) (battleDataSectionGet(pairSet == 1 ? SECTION_PAIR_B : SECTION_PAIR_A) + entryNumber * STAT_ROW_SIZE);
}

/* The pool entry of an entry number. */
ItemPoolEntry *battlePoolEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (ItemPoolEntry *) (battleDataSectionGet(SECTION_POOL) + ((entryNumber - 1) * POOL_ENTRY_SIZE));
}

/* The target record of an entry of the target table. */
EquipRecord *battleTargetEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (EquipRecord *) (battleDataSectionGet(SECTION_TARGET) + ((entryNumber - 1) * EQUIP_ENTRY_SIZE));
}

/* The template record of an entry (0x1C-byte records). */
EquipRecord *battleTemplateEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (EquipRecord *) (battleDataSectionGet(SECTION_TEMPLATE) + ((entryNumber - 1) * TEMPLATE_ENTRY_SIZE));
}

/* The profile record of an entry (0x18-byte records). */
EquipRecord *battleProfileEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (EquipRecord *) (battleDataSectionGet(SECTION_PROFILE) + ((entryNumber - 1) * PROFILE_ENTRY_SIZE));
}

/* The def record of an entry. */
EquipRecord *battleDefEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (EquipRecord *) (battleDataSectionGet(SECTION_DEF) + ((entryNumber - 1) * EQUIP_ENTRY_SIZE));
}

/* The sequence record of an entry. */
EquipRecord *battleSequenceEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (EquipRecord *) (battleDataSectionGet(SECTION_SEQUENCE) + ((entryNumber - 1) * EQUIP_ENTRY_SIZE));
}

/* The effect record of an entry. */
EquipRecord *battleEffectEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (EquipRecord *) (battleDataSectionGet(SECTION_EFFECT) + ((entryNumber - 1) * EQUIP_ENTRY_SIZE));
}

/* The motion record of an entry (0x18-byte records). */
EquipRecord *battleMotionEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (EquipRecord *) (battleDataSectionGet(SECTION_MOTION) + ((entryNumber - 1) * MOTION_ENTRY_SIZE));
}

/* The word of an entry of the word table (4 bytes each). */
u8 *battleWordEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return battleDataSectionGet(SECTION_WORD) + ((entryNumber - 1) * 4);
}

/* The growth record of a party form. */
PartyGrowthEntry *battleFormEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (PartyGrowthEntry *) (battleDataSectionGet(SECTION_FORM) + ((entryNumber - 1) * FORM_ENTRY_SIZE));
}

/* The drop record of an enemy unit: only unit entries from BATTLE_UNIT_COUNT on have one. */
DropRecord *battleDropRecordGet(s32 entryNumber) {
    if (entryNumber < BATTLE_UNIT_COUNT) {
        return 0;
    }
    return (DropRecord *) battleDataSectionGet(SECTION_DROP) + (entryNumber - BATTLE_UNIT_COUNT);
}

/* The group of an entry: what a party member learns. */
LearnGroup *battleGroupEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (LearnGroup *) (battleDataSectionGet(SECTION_GROUP) + ((entryNumber - 1) * GROUP_ENTRY_SIZE));
}

/* The s16 of an entry; only unit entries from BATTLE_UNIT_COUNT on have one. */
s16 *battleShortEntryGet(s32 entryNumber) {
    if (entryNumber < BATTLE_UNIT_COUNT) {
        return 0;
    }
    return (s16 *) (battleDataSectionGet(SECTION_SHORT) + ((entryNumber - BATTLE_UNIT_COUNT) * 2));
}

/* The enemy formation of an entry (1..BLOCK_ENTRY_COUNT). */
BlockEntry *battleBlockEntryGet(s32 entryNumber) {
    u32 zeroBasedEntry;

    zeroBasedEntry = entryNumber - 1;
    if (zeroBasedEntry >= BLOCK_ENTRY_COUNT) {
        return 0;
    }
    return (BlockEntry *) (battleDataSectionGet(SECTION_BLOCK) + ((entryNumber - 1) * BLOCK_ENTRY_SIZE));
}

/* The small formation of an entry (1..SMALL_BLOCK_ENTRY_COUNT). */
u8 *battleSmallBlockEntryGet(s32 entryNumber) {
    u32 zeroBasedEntry;

    zeroBasedEntry = entryNumber - 1;
    if (zeroBasedEntry >= SMALL_BLOCK_ENTRY_COUNT) {
        return 0;
    }
    return battleDataSectionGet(SECTION_SMALL_BLOCK) + ((entryNumber - 1) * BLOCK_ENTRY_SIZE);
}

/* The unk_0E byte of an entry of the table the entryKind selects (ENTRY_KIND_*), 0 for an unknown entryKind. */
s32 battleEntryByteByKind(s32 entryKind, s32 entryNumber)
{
    s32 entryByte;

    switch (entryKind) {
    case ENTRY_KIND_BATTLE_SLOT:
        entryByte = (s8) battleSlotGet(entryNumber)->templateId;
        break;
    case ENTRY_KIND_TEMPLATE:
        entryByte = battleTemplateEntryGet(entryNumber)->unk_0E;
        break;
    case ENTRY_KIND_PROFILE:
        entryByte = battleProfileEntryGet(entryNumber)->unk_0E;
        break;
    case ENTRY_KIND_TARGET:
        entryByte = battleTargetEntryGet(entryNumber)->unk_0E;
        break;
    case ENTRY_KIND_DEF:
        entryByte = battleDefEntryGet(entryNumber)->unk_0E;
        break;
    case ENTRY_KIND_SEQUENCE:
        entryByte = battleSequenceEntryGet(entryNumber)->unk_0E;
        break;
    case ENTRY_KIND_EFFECT:
        entryByte = battleEffectEntryGet(entryNumber)->unk_0E;
        break;
    case ENTRY_KIND_MOTION:
        entryByte = battleMotionEntryGet(entryNumber)->unk_0E;
        break;
    case ENTRY_KIND_SMALL_BLOCK:
        entryByte = *(s8 *) (battleSmallBlockEntryGet(entryNumber) + 4);
        break;
    default:
        entryByte = 0;
        break;
    }
    return entryByte;
}
