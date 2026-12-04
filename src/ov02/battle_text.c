/*
 * Battle text accessors: the names and help texts of the battle data tables. Original TU 10,
 * 0x00a84998..0x00a852d8 (19 functions). A text record holds two s16 offsets (name and description),
 * relative to the start of its sectionTable; the accessors return the string they point to.
 */
#include "common.h"
#include "main/battle_shared.h"
#include "shared.h"
#include "ov02/battle_data_records.h"
#include "ov02/battle_text.h"

extern char gEmptyUnitName[];

/* Section ids of battleDataSectionTable, the same ids as ov02/battle_data_records.c. */
#define SECTION_STRING 0x64

/* Entry numbers and strides of the text tables. */
#define UNIT_NAME_OFFSET 0x16           /* s16 name offset of a unit record; BattleStats leaves it unmodeled */
#define COMMAND_TEXT_SIZE 0x20
#define ITEM_TEXT_SIZE 0x28
#define SLOT_TEXT_SIZE 0x20
#define ACTION_TEXT_SIZE 0x28
#define BATTLE_SLOT_TEXT_SIZE 0x28
#define POOL_TEXT_SIZE 0x14
#define TARGET_TEXT_SIZE 0x14
#define TEMPLATE_TEXT_SIZE 0x1C
#define PROFILE_TEXT_SIZE 0x18
#define DEF_TEXT_SIZE 0x14
#define SEQUENCE_TEXT_SIZE 0x14
#define EFFECT_TEXT_SIZE 0x14
#define MOTION_TEXT_SIZE 0x18

/* Kinds of battleCommandNameByKind and battleRecordNameByKind. */
#define COMMAND_KIND_SLOT 1
#define COMMAND_KIND_ITEM 2
#define COMMAND_KIND_ACTION 3
#define COMMAND_KIND_POOL 4
#define RECORD_KIND_BATTLE_SLOT 1
#define RECORD_KIND_TEMPLATE 2
#define RECORD_KIND_PROFILE 3
#define RECORD_KIND_TARGET 4
#define RECORD_KIND_DEF 5
#define RECORD_KIND_SEQUENCE 6
#define RECORD_KIND_EFFECT 7
#define RECORD_KIND_MOTION 8
#define RECORD_KIND_SMALL 9

/* A pool text record: the name and description offsets, then the unmodeled rest of the 0x14 bytes. */
typedef struct PoolTextRecord {
    s16 nameOffset;
    s16 descriptionOffset;
    u8 unmodeled_04[0x10];
} PoolTextRecord;

/* A text pair of 8 bytes, the record of the pair and small tables. */
typedef struct TextPairRecord {
    s16 nameOffset;
    s16 descriptionOffset;
    u8 unmodeled_04[4];
} TextPairRecord;

/* The name of a unit: the entry 0 unit name is gEmptyUnitName, entries past UNIT_RECORD_END have none. */
char *batUnitNameGet(s32 entryNumber)
{
    s32 entryIndex;
    s32 section;
    u8 *sectionTable;

    if (entryNumber == 0) {
        return gEmptyUnitName;
    }
    if (entryNumber < BATTLE_UNIT_COUNT) {
        entryIndex = entryNumber - 1;
        section = SECTION_UNIT_STATS_LOW;
    } else {
        if (entryNumber >= UNIT_RECORD_END) {
            return 0;
        }
        entryIndex = entryNumber - BATTLE_UNIT_COUNT;
        section = SECTION_UNIT_STATS_HIGH;
    }
    sectionTable = battleDataSectionGet(section);
    return (char *) sectionTable + *(s16 *) (sectionTable + entryIndex * UNIT_STATS_SIZE + UNIT_NAME_OFFSET);
}

/* The name or description of a command record (the low sectionTable holds entries 1..98, the high one the rest). */
char *battleChunkedEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;
    s32 section;

    if (entryNumber == 0) {
        return 0;
    }
    if (entryNumber >= COMMAND_HIGH_FIRST) {
        section = SECTION_COMMAND_HIGH;
        entryNumber -= COMMAND_HIGH_FIRST;
    } else {
        section = SECTION_COMMAND_LOW;
        entryNumber--;
    }
    sectionTable = battleDataSectionGet(section);
    return battleNameOrHelpGet(sectionTable, (s16 *) (sectionTable + entryNumber * COMMAND_TEXT_SIZE), textField);
}

/* The name or description of an item. */
char *battleItemEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_ITEM);
    return battleNameOrHelpGet(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * ITEM_TEXT_SIZE), textField);
}

/* The name or description of a slot. */
char *battleSlotEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_SLOT);
    return battleNameOrHelpGet(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * SLOT_TEXT_SIZE), textField);
}

/* The name or description of an action. */
char *battleActionEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_ACTION);
    return battleNameOrHelpGet(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * ACTION_TEXT_SIZE), textField);
}

/* The name or description of a battle slot. */
char *battleSlotTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_BATTLE_SLOT);
    return battleNameOrHelpGet(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * BATTLE_SLOT_TEXT_SIZE), textField);
}

/* The name or description of a pool entry (the 0x14-byte text records). */
char *battlePoolEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_POOL);
    if (textField == 1) {
        return (char *) sectionTable + ((PoolTextRecord *) sectionTable)[entryNumber - 1].descriptionOffset;
    }
    return (char *) sectionTable + ((PoolTextRecord *) sectionTable)[entryNumber - 1].nameOffset;
}

/* The name or description of a target entry. */
char *battleTargetEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_TARGET);
    return battleNameOrHelpGetB(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * TARGET_TEXT_SIZE), textField);
}

/* The name or description of a template entry. */
char *battleTemplateEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_TEMPLATE);
    return battleNameOrHelpGetB(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * TEMPLATE_TEXT_SIZE), textField);
}

/* The name or description of a profile entry. */
char *battleProfileEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_PROFILE);
    return battleNameOrHelpGetB(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * PROFILE_TEXT_SIZE), textField);
}

/* The name or description of a def entry. */
char *battleDefEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_DEF);
    return battleNameOrHelpGetB(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * DEF_TEXT_SIZE), textField);
}

/* The name or description of a sequence entry. */
char *battleSequenceEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_SEQUENCE);
    return battleNameOrHelpGetB(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * SEQUENCE_TEXT_SIZE), textField);
}

/* The name or description of an effect entry. */
char *battleEffectEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_EFFECT);
    return battleNameOrHelpGetB(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * EFFECT_TEXT_SIZE), textField);
}

/* The name or description of a motion entry. */
char *battleMotionEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_MOTION);
    return battleNameOrHelpGetB(sectionTable, (s16 *) (sectionTable + (entryNumber - 1) * MOTION_TEXT_SIZE), textField);
}

/* Returns the string with the given id (0 for id 0); the sectionTable of s16 offsets sits at base + id * 2 - 2. */
char *stringTableGet(s32 stringId)
{
    u8 *stringTableBase;
    if (stringId == 0)
    {
        return 0;
    }
    stringTableBase = battleDataSectionGet(SECTION_STRING);
    return (char *) stringTableBase + ((s16 *) stringTableBase)[stringId - 1];
}

/* The name or description of a pair entry of pairSet 0 or 1; the pair table has PAIR_ENTRY_COUNT records. */
char *battlePairEntryTextGet(s32 pairSet, s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber >= PAIR_ENTRY_COUNT) {
        return 0;
    }
    sectionTable = battleDataSectionGet(pairSet == 1 ? SECTION_PAIR_B : SECTION_PAIR_A);
    if (textField == 1) {
        return (char *) sectionTable + ((TextPairRecord *) sectionTable)[entryNumber].descriptionOffset;
    }
    return (char *) sectionTable + ((TextPairRecord *) sectionTable)[entryNumber].nameOffset;
}

/* The name or description of a small entry. */
char *battleSmallEntryTextGet(s32 entryNumber, s32 textField)
{
    u8 *sectionTable;

    if (entryNumber == 0) {
        return 0;
    }
    sectionTable = battleDataSectionGet(SECTION_SMALL_BLOCK);
    if (textField == 1) {
        return (char *) sectionTable + ((TextPairRecord *) sectionTable)[entryNumber - 1].descriptionOffset;
    }
    return (char *) sectionTable + ((TextPairRecord *) sectionTable)[entryNumber - 1].nameOffset;
}

/* The name of a command of the given textKind (COMMAND_KIND_*), 0 for an unknown textKind. */
char *battleCommandNameByKind(s32 textKind, s32 entryNumber)
{
    char *text;

    switch (textKind) {
    case COMMAND_KIND_SLOT:
        text = battleSlotEntryTextGet(entryNumber, 0);
        break;
    case COMMAND_KIND_ITEM:
        text = battleItemEntryTextGet(entryNumber, 0);
        break;
    case COMMAND_KIND_ACTION:
        text = battleActionEntryTextGet(entryNumber, 0);
        break;
    case COMMAND_KIND_POOL:
        text = battlePoolEntryTextGet(entryNumber, 0);
        break;
    default:
        text = 0;
        break;
    }
    return text;
}

/* The name of a record of the given textKind (RECORD_KIND_*), 0 for an unknown textKind. */
char *battleRecordNameByKind(s32 textKind, s32 entryNumber)
{
    char *text;

    switch (textKind) {
    case RECORD_KIND_BATTLE_SLOT:
        text = battleSlotTextGet(entryNumber, 0);
        break;
    case RECORD_KIND_TEMPLATE:
        text = battleTemplateEntryTextGet(entryNumber, 0);
        break;
    case RECORD_KIND_PROFILE:
        text = battleProfileEntryTextGet(entryNumber, 0);
        break;
    case RECORD_KIND_TARGET:
        text = battleTargetEntryTextGet(entryNumber, 0);
        break;
    case RECORD_KIND_DEF:
        text = battleDefEntryTextGet(entryNumber, 0);
        break;
    case RECORD_KIND_SEQUENCE:
        text = battleSequenceEntryTextGet(entryNumber, 0);
        break;
    case RECORD_KIND_EFFECT:
        text = battleEffectEntryTextGet(entryNumber, 0);
        break;
    case RECORD_KIND_MOTION:
        text = battleMotionEntryTextGet(entryNumber, 0);
        break;
    case RECORD_KIND_SMALL:
        text = battleSmallEntryTextGet(entryNumber, 0);
        break;
    default:
        text = 0;
        break;
    }
    return text;
}
