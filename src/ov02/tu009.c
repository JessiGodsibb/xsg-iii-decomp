/*
 * OV02 original TU 9: 0x00a84170..0x00a84998 (28 functions)
 */
#include "common.h"
#include "ov02/tu009.h"
#include "main/battle_shared.h"
#include "ov02/tu009.h"

typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef unsigned int u32;

u8 *ov02DataSectionGet(s32 sectionOffset) {
    return &ov02DataSectionTable[*(s32 *) (0x4CC8C0 + sectionOffset)];
}

u8 *ov02NameOrHelpGet(u8 *table, s16 *offsets, s32 field)
{
    if (field == 1) {
        return table + offsets[1];
    }
    return table + offsets[0];
}

u8 *ov02NameOrHelpGetB(u8 *table, s16 *offsets, s32 field)
{
    if (field == 1) {
        return table + offsets[1];
    }
    return table + offsets[0];
}

u8 *batUnitRecordGet(s32 entryNumber)
{
    s32 index;
    s32 section;

    if (entryNumber == 0) {
        return 0;
    }
    if (entryNumber < 0x12) {
        index = entryNumber - 1;
        section = 8;
    } else {
        if (entryNumber >= 0xBB) {
            return 0;
        }
        index = entryNumber - 0x12;
        section = 0xC;
    }
    return ov02DataSectionGet(section) + index * 0x38;
}

u8 *ov02Record14Get(s32 entryNumber) {
    if (entryNumber >= 0x12) {
        return 0;
    }
    return ov02DataSectionGet(0x10) + ((entryNumber - 1) * 0x14);
}

u8 *roboKeyTableGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return ov02DataSectionGet(0x14) + ((entryNumber - 1) * 0xE);
}

CombatCommand *ov02ChunkedEntryGet(s32 entryNumber)
{
    s32 sectionOffset;
    s32 entryWithinSection;

    if (entryNumber == 0)
    {
        return 0;
    }
    if (entryNumber >= 0x63)
    {
        entryWithinSection = entryNumber - 0x63;
        sectionOffset = 0x1C;
    }
    else
    {
        entryWithinSection = entryNumber - 1;
        sectionOffset = 0x18;
    }
    return (CombatCommand *) (ov02DataSectionGet(sectionOffset) + (entryWithinSection << 5));
}

CombatCommand *ov02ItemEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (CombatCommand *) (ov02DataSectionGet(0x24) + ((entryNumber - 1) * 0x28));
}

CombatCommand *ov02SlotEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (CombatCommand *) ((ov02DataSectionGet(0x20) + (entryNumber << 5)) - 0x20);
}

CombatCommand *ov02ActionEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (CombatCommand *) (ov02DataSectionGet(0x28) + ((entryNumber - 1) * 0x28));
}

CombatCommand *ov02BattleSlotGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (CombatCommand *) (ov02DataSectionGet(0x2C) + ((entryNumber - 1) * 0x28));
}

u8 *ov02PairEntryGet(s32 set, s32 entryNumber)
{
    if (entryNumber >= 0x20) {
        return 0;
    }
    return ov02DataSectionGet(set == 1 ? 0x34 : 0x30) + entryNumber * 8;
}

ItemPoolEntry *ov02PoolEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (ItemPoolEntry *) (ov02DataSectionGet(0x38) + ((entryNumber - 1) * 0x14));
}

EntryItems *ov02TargetEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (EntryItems *) (ov02DataSectionGet(0x3C) + ((entryNumber - 1) * 0x14));
}

u8 *ov02TemplateEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return ov02DataSectionGet(0x40) + ((entryNumber - 1) * 0x1C);
}

u8 *ov02ProfileEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return ov02DataSectionGet(0x44) + ((entryNumber - 1) * 0x18);
}

u8 *ov02DefEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return ov02DataSectionGet(0x48) + ((entryNumber - 1) * 0x14);
}

u8 *ov02SequenceEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return ov02DataSectionGet(0x4C) + ((entryNumber - 1) * 0x14);
}

u8 *ov02EffectEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return ov02DataSectionGet(0x50) + ((entryNumber - 1) * 0x14);
}

EntryItems *ov02MotionEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return (EntryItems *) (ov02DataSectionGet(0x54) + ((entryNumber - 1) * 0x18));
}

u8 *ov02WordEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return ov02DataSectionGet(0x60) + ((entryNumber - 1) * 4);
}

u8 *ov02FormEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return ov02DataSectionGet(0x5C) + ((entryNumber - 1) * 0x2C);
}

DropRecord *ov02DropRecordGet(s32 entryNumber) {
    if (entryNumber < 0x12) {
        return 0;
    }
    return (DropRecord *) ov02DataSectionGet(0x58) + (entryNumber - 0x12);
}

u8 *ov02GroupEntryGet(s32 entryNumber) {
    if (entryNumber == 0) {
        return 0;
    }
    return ov02DataSectionGet(0x68) + ((entryNumber - 1) * 0x14);
}

u8 *ov02ShortEntryGet(s32 entryNumber) {
    if (entryNumber < 0x12) {
        return 0;
    }
    return ov02DataSectionGet(0x6C) + ((entryNumber - 0x12) * 2);
}

u8 *ov02BlockEntryGet(s32 entryNumber) {
    u32 zeroBasedEntry;

    zeroBasedEntry = entryNumber - 1;
    if (zeroBasedEntry >= 0x190U) {
        return 0;
    }
    return ov02DataSectionGet(0x70) + ((entryNumber - 1) * 8);
}

u8 *ov02SmallBlockEntryGet(s32 entryNumber) {
    u32 zeroBasedEntry;

    zeroBasedEntry = entryNumber - 1;
    if (zeroBasedEntry >= 0x40U) {
        return 0;
    }
    return ov02DataSectionGet(0x74) + ((entryNumber - 1) * 8);
}

s32 ov02EntryByteByKind(s32 kind, s32 entryNumber)
{
    s32 result;

    switch (kind) {
    case 1:
        result = (s8) ov02BattleSlotGet(entryNumber)->templateId;
        break;
    case 2:
        result = ((EntryItems *) ov02TemplateEntryGet(entryNumber))->unk_0E;
        break;
    case 3:
        result = ((EntryItems *) ov02ProfileEntryGet(entryNumber))->unk_0E;
        break;
    case 4:
        result = ((EntryItems *) ov02TargetEntryGet(entryNumber))->unk_0E;
        break;
    case 5:
        result = ((EntryItems *) ov02DefEntryGet(entryNumber))->unk_0E;
        break;
    case 6:
        result = ((EntryItems *) ov02SequenceEntryGet(entryNumber))->unk_0E;
        break;
    case 7:
        result = ((EntryItems *) ov02EffectEntryGet(entryNumber))->unk_0E;
        break;
    case 8:
        result = ((EntryItems *) ov02MotionEntryGet(entryNumber))->unk_0E;
        break;
    case 9:
        result = *(s8 *) (ov02SmallBlockEntryGet(entryNumber) + 4);
        break;
    default:
        result = 0;
        break;
    }
    return result;
}
