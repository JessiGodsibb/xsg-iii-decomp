/*
 * OV02 original TU 10: 0x00a84998..0x00a852d8 (19 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "shared.h"
#include "ov02/tu009.h"
#include "ov02/tu010.h"

extern char gEmptyUnitName[];

typedef struct Text14 { s16 name; s16 description; u8 unmodeled_04[0x10]; } Text14;
typedef struct Text8 { s16 name; s16 description; u8 unmodeled_04[4]; } Text8;

char *batUnitNameGet(s32 entryNumber)
{
    s32 index;
    s32 section;
    u8 *table;

    if (entryNumber == 0) {
        return gEmptyUnitName;
    }
    if (entryNumber < BATTLE_UNIT_COUNT) {
        index = entryNumber - 1;
        section = 8;
    } else {
        if (entryNumber >= 0xBB) {
            return 0;
        }
        index = entryNumber - BATTLE_UNIT_COUNT;
        section = 0xC;
    }
    table = ov02DataSectionGet(section);
    return (char *) table + *(s16 *) (table + index * 0x38 + 0x16);
}

char *ov02ChunkedEntryTextGet(s32 entryNumber, s32 field)
{
    u8 *table;
    s32 section;

    if (entryNumber == 0) {
        return 0;
    }
    if (entryNumber >= 0x63) {
        section = 0x1C;
        entryNumber -= 0x63;
    } else {
        section = 0x18;
        entryNumber--;
    }
    table = ov02DataSectionGet(section);
    return ov02NameOrHelpGet(table, (s16 *) (table + entryNumber * 0x20), field);
}

char *ov02ItemEntryTextGet(s32 entryNumber, s32 field)
{
    u8 *table;

    if (entryNumber == 0) {
        return 0;
    }
    table = ov02DataSectionGet(0x24);
    return ov02NameOrHelpGet(table, (s16 *) (table + (entryNumber - 1) * 0x28), field);
}

char *ov02SlotEntryTextGet(s32 entryNumber, s32 field)
{
    u8 *table;

    if (entryNumber == 0) {
        return 0;
    }
    table = ov02DataSectionGet(0x20);
    return ov02NameOrHelpGet(table, (s16 *) (table + (entryNumber - 1) * 0x20), field);
}

char *ov02ActionEntryTextGet(s32 entryNumber, s32 field)
{
    u8 *table;

    if (entryNumber == 0) {
        return 0;
    }
    table = ov02DataSectionGet(0x28);
    return ov02NameOrHelpGet(table, (s16 *) (table + (entryNumber - 1) * 0x28), field);
}

char *ov02BattleSlotTextGet(s32 entryNumber, s32 field)
{
    u8 *table;

    if (entryNumber == 0) {
        return 0;
    }
    table = ov02DataSectionGet(0x2C);
    return ov02NameOrHelpGet(table, (s16 *) (table + (entryNumber - 1) * 0x28), field);
}

char *ov02PoolEntryTextGet(s32 entryNumber, s32 field)
{
    u8 *table;

    if (entryNumber == 0) {
        return 0;
    }
    table = ov02DataSectionGet(0x38);
    if (field == 1) {
        return (char *) table + ((Text14 *) table)[entryNumber - 1].description;
    }
    return (char *) table + ((Text14 *) table)[entryNumber - 1].name;
}

char *ov02TargetEntryTextGet(s32 entryNumber, s32 field)
{
    u8 *table;

    if (entryNumber == 0) {
        return 0;
    }
    table = ov02DataSectionGet(0x3C);
    return ov02NameOrHelpGetB(table, (s16 *) (table + (entryNumber - 1) * 0x14), field);
}

char *ov02TemplateEntryTextGet(s32 entryNumber, s32 field)
{
    u8 *table;

    if (entryNumber == 0) {
        return 0;
    }
    table = ov02DataSectionGet(0x40);
    return ov02NameOrHelpGetB(table, (s16 *) (table + (entryNumber - 1) * 0x1C), field);
}

char *ov02ProfileEntryTextGet(s32 entryNumber, s32 field)
{
    u8 *table;

    if (entryNumber == 0) {
        return 0;
    }
    table = ov02DataSectionGet(0x44);
    return ov02NameOrHelpGetB(table, (s16 *) (table + (entryNumber - 1) * 0x18), field);
}

char *ov02DefEntryTextGet(s32 entryNumber, s32 field)
{
    u8 *table;

    if (entryNumber == 0) {
        return 0;
    }
    table = ov02DataSectionGet(0x48);
    return ov02NameOrHelpGetB(table, (s16 *) (table + (entryNumber - 1) * 0x14), field);
}

char *ov02SequenceEntryTextGet(s32 entryNumber, s32 field)
{
    u8 *table;

    if (entryNumber == 0) {
        return 0;
    }
    table = ov02DataSectionGet(0x4C);
    return ov02NameOrHelpGetB(table, (s16 *) (table + (entryNumber - 1) * 0x14), field);
}

char *ov02EffectEntryTextGet(s32 entryNumber, s32 field)
{
    u8 *table;

    if (entryNumber == 0) {
        return 0;
    }
    table = ov02DataSectionGet(0x50);
    return ov02NameOrHelpGetB(table, (s16 *) (table + (entryNumber - 1) * 0x14), field);
}

char *ov02MotionEntryTextGet(s32 entryNumber, s32 field)
{
    u8 *table;

    if (entryNumber == 0) {
        return 0;
    }
    table = ov02DataSectionGet(0x54);
    return ov02NameOrHelpGetB(table, (s16 *) (table + (entryNumber - 1) * 0x18), field);
}

/* Returns the string with the given id (0 for id 0); the table of s16 offsets sits at base + id * 2 - 2. */
char *stringTableGet(s32 stringId)
{
    u8 *stringTableBase;
    if (stringId == 0)
    {
        return 0;
    }
    stringTableBase = ov02DataSectionGet(0x64);
    return (char *) stringTableBase + ((s16 *) stringTableBase)[stringId - 1];
}

char *ov02PairEntryTextGet(s32 set, s32 entryNumber, s32 field)
{
    u8 *table;

    if (entryNumber >= 0x20) {
        return 0;
    }
    table = ov02DataSectionGet(set == 1 ? 0x34 : 0x30);
    if (field == 1) {
        return (char *) table + ((Text8 *) table)[entryNumber].description;
    }
    return (char *) table + ((Text8 *) table)[entryNumber].name;
}

char *ov02SmallEntryTextGet(s32 entryNumber, s32 field)
{
    u8 *table;

    if (entryNumber == 0) {
        return 0;
    }
    table = ov02DataSectionGet(0x74);
    if (field == 1) {
        return (char *) table + ((Text8 *) table)[entryNumber - 1].description;
    }
    return (char *) table + ((Text8 *) table)[entryNumber - 1].name;
}

char *ov02CommandNameByKind(s32 kind, s32 entryNumber)
{
    char *result;

    switch (kind) {
    case 1:
        result = ov02SlotEntryTextGet(entryNumber, 0);
        break;
    case 2:
        result = ov02ItemEntryTextGet(entryNumber, 0);
        break;
    case 3:
        result = ov02ActionEntryTextGet(entryNumber, 0);
        break;
    case 4:
        result = ov02PoolEntryTextGet(entryNumber, 0);
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

char *ov02RecordNameByKind(s32 kind, s32 entryNumber)
{
    char *result;

    switch (kind) {
    case 1:
        result = ov02BattleSlotTextGet(entryNumber, 0);
        break;
    case 2:
        result = ov02TemplateEntryTextGet(entryNumber, 0);
        break;
    case 3:
        result = ov02ProfileEntryTextGet(entryNumber, 0);
        break;
    case 4:
        result = ov02TargetEntryTextGet(entryNumber, 0);
        break;
    case 5:
        result = ov02DefEntryTextGet(entryNumber, 0);
        break;
    case 6:
        result = ov02SequenceEntryTextGet(entryNumber, 0);
        break;
    case 7:
        result = ov02EffectEntryTextGet(entryNumber, 0);
        break;
    case 8:
        result = ov02MotionEntryTextGet(entryNumber, 0);
        break;
    case 9:
        result = ov02SmallEntryTextGet(entryNumber, 0);
        break;
    default:
        result = 0;
        break;
    }
    return result;
}
