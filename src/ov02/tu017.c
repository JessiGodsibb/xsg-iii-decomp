/*
 * OV02 original TU 17: 0x00a874a0..0x00a88a08 (23 functions)
 */
#include "common.h"
#include "ov02/tu009.h"
#include "ov02/tu047.h"
#include "ov02/tu017.h"
#include "ov02/tu013.h"
#include "ov02/mons_slot.h"
#include "ov02/tu003.h"
#include "ov02/tu071.h"
#include "main/battle_shared.h"
#include "ov02/tu009.h"

void *batUnitRecordGet(int index);

void *memset();

void ov02ExpRecordsInit(void)
{
    BattleStats *record;
    unsigned char *kinds;
    unsigned char *extraKind;
    int count;
    int i;

    memset(&gOv02ExpRecords, 0, 0x630);
    i = 1;
    do {
        count = 4;
        record = batUnitRecordGet(i);
        kinds = record->entryNumbers;
        do {
            if (*kinds != 0) {
                ov02SlotFlagSet(i, *kinds);
            }
            count--;
            kinds++;
        } while (count >= 0);
        extraKind = &record->fallbackValue;
        if (*extraKind != 0) {
            ov02ActionKeyAdd(i, *extraKind);
        }
        i++;
    } while (i < 0x12);
}

/* Returns the 0x58-byte record recordNumber (1-based) of gOv02ExpRecords, or null when recordNumber is out of range. */
Ov02ExpRecord *ov02GetExpRecord(s32 recordNumber) {
    if (!(recordNumber < 0x12)) {
        return 0;
    }
    return &gOv02ExpRecords[recordNumber - 1];
}

s32 ov02SlotFlagSet(s32 recordNumber, s32 flagNumber)
{
    s32 flagBitPosition;

    flagNumber = flagNumber - 1;
    if ((unsigned int) flagNumber >= 0x58) {
        return 0;
    }
    flagBitPosition = flagNumber;
    flagNumber = 0;
    ov02GetExpRecord(recordNumber)->slotFlags[flagBitPosition / 8] |= 1 << (flagBitPosition % 8);
    return 1;
}

s32 ov02SlotFlagIsSet(s32 recordNumber, s32 flagNumber)
{
    s32 flagIndex;
    s32 i;

    flagIndex = flagNumber - 1;
    if ((unsigned int) flagIndex >= 0x58) {
        return 0;
    }
    if (recordNumber >= 0x12) {
        for (i = 0; i < 5; i++) {
            if (((BattleStats *) batUnitRecordGet(recordNumber))->entryNumbers[i] == flagNumber) {
                return 1;
            }
        }
        return 0;
    }
    flagNumber = flagIndex;
    flagIndex = 0;
    return ((unsigned int) ov02GetExpRecord(recordNumber)->slotFlags[flagNumber / 8] >> (flagNumber % 8)) & 1;
}

/* Sets flag number index (1-based, 1..120) in the flag bits of record key; returns 1 when set, 0 when out of range. */
s32 ov02ExpRecordFlagSet(s32 recordNumber, s32 flagNumber)
{
    s32 flagBitPosition;

    flagNumber = flagNumber - 1;
    if ((unsigned int) flagNumber >= 0x78) {
        return 0;
    }
    flagBitPosition = flagNumber;
    flagNumber = 0;
    ov02GetExpRecord(recordNumber)->flagBits[flagBitPosition / 8] |= 1 << (flagBitPosition % 8);
    return 1;
}

/* Tests flag number flagNumber (1-based, 1..120) of the flag bits of record recordNumber: returns 1 when that flag is set, 0 when it is clear or out of range. */
s32 ov02ExpRecordFlagIsSet(s32 recordNumber, s32 flagNumber)
{
    Ov02ExpRecord *expRecord;
    s32 flagBitPosition;

    flagNumber = flagNumber - 1;
    if ((unsigned int)flagNumber >= 120) {
        return 0;
    }
    flagBitPosition = flagNumber;
    flagNumber = 0;
    expRecord = ov02GetExpRecord(recordNumber);
    return ((unsigned int)expRecord->flagBits[flagBitPosition / 8] >> (flagBitPosition % 8)) & 1;
}

/* Clears flag number flagNumber (1-based, 1..120) of the flag bits of record recordNumber: returns 1 when the flag
 * was in range, 0 when it was not. Sibling of ov02ExpRecordFlagIsSet, which tests instead of clearing. */
s32 ov02ExpRecordFlagClear(s32 recordNumber, s32 flagNumber)
{
    Ov02ExpRecord *expRecord;
    s32 flagBitPosition;

    flagNumber = flagNumber - 1;
    if ((unsigned int)flagNumber >= 120) {
        return 0;
    }
    flagBitPosition = flagNumber;
    flagNumber = 0;
    expRecord = ov02GetExpRecord(recordNumber);
    expRecord->flagBits[flagBitPosition / 8] &= ~(1 << (flagBitPosition % 8));
    return 1;
}

s32 ov02ItemFlagSet(s32 recordNumber, s32 flagNumber)
{
    Ov02ExpRecord *expRecord;
    s32 flagBitPosition;
    u16 unitWord;
    u16 itemWord;

    flagBitPosition = flagNumber - 1;
    if ((unsigned int)flagBitPosition >= 0x58) {
        return 0;
    }
    unitWord = ov02GetU16Entry(recordNumber);
    itemWord = ov02ItemEntryGet(flagNumber)->actionMask;
    unitWord = unitWord & itemWord;
    if (!unitWord) {
        return 0;
    }
    flagNumber = flagBitPosition;
    expRecord = ov02GetExpRecord(recordNumber);
    expRecord->itemFlags[flagNumber / 8] |= 1 << (flagNumber % 8);
    return 1;
}

/* Tests flag number slotNumber (1-based, 1..0x58) of record recordNumber when the item entry's mask
 * has it; 0 when out of range, masked off or clear. */
s32 ov02ItemFlagIsSet(s32 recordNumber, s32 slotNumber)
{
    s32 result;
    s32 slotIndex;

    result = 0;
    slotIndex = slotNumber - 1;
    if ((unsigned int)slotIndex >= 0x58) {
        return result;
    }
    result = ov02GetU16Entry(recordNumber);
    result &= ov02ItemEntryGet(slotNumber)->actionMask;
    if (!result) {
        return 0;
    }
    slotNumber = slotIndex;
    return (((unsigned int)ov02GetExpRecord(recordNumber)->itemFlags[slotNumber / 8]) >> (slotNumber % 8)) & 1;
}

s32 ov02ActionKeyAdd(s32 recordNumber, s32 ownerSlot)
{
    s32 i;
    u16 entry;
    u16 mask;

    if ((u32) (ownerSlot - 1) >= 0x36) {
        return 0;
    }
    entry = ov02GetU16Entry(recordNumber);
    mask = ov02ActionEntryGet(ownerSlot)->actionMask;
    entry = entry & mask;
    if (!entry) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (ov02GetExpRecord(recordNumber)->actionKeys[i] == ownerSlot) {
            return 1;
        }
    }
    for (i = 0; i < 4; i++) {
        if (ov02GetExpRecord(recordNumber)->actionKeys[i] == 0) {
            ov02GetExpRecord(recordNumber)->actionKeys[i] = ownerSlot;
            return 1;
        }
    }
    return 0;
}

s32 ov02ActionKeyIsHeld(s32 recordNumber, s32 ownerSlot)
{
    s32 entry;
    s32 count;

    if ((u32) (ownerSlot - 1) >= 0x36) {
        return 0;
    }
    if (recordNumber >= 0x12) {
        for (count = 0; count < 1; count++) {
            if (((BattleStats *) batUnitRecordGet(recordNumber))->fallbackValue == ownerSlot) {
                return 1;
            }
        }
        return 0;
    }
    count = 0;
    entry = ov02GetU16Entry(recordNumber);
    if (!(entry & ov02ActionEntryGet(ownerSlot)->actionMask)) {
        return 0;
    }
    for (; count < 4; count++) {
        if (ov02GetExpRecord(recordNumber)->actionKeys[count] == ownerSlot) {
            return 1;
        }
    }
    return 0;
}

short ov02ActionCountGet(s32 recordNumber, s32 key)
{
    s32 i;

    if ((unsigned int) (key - 1) >= 0x36) {
        return 0;
    }
    if (recordNumber >= 0x12) {
        return 0;
    }
    {
        for (i = 0; i < 4; i++) {
            if (ov02GetExpRecord(recordNumber)->actionKeys[i] == key) {
                return ov02GetExpRecord(recordNumber)->actionCounts[i].sv;
            }
        }
    }
    return 0;
}

void ov02ActionCountIncrement(s32 recordNumber, s32 key)
{
    s32 i;

    if ((unsigned int)(key - 1) >= 0x36) {
        return;
    }
    if (recordNumber >= 0x12) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (ov02GetExpRecord(recordNumber)->actionKeys[i] == key) {
            ov02GetExpRecord(recordNumber)->actionCounts[i].up += 1;
            if (ov02GetExpRecord(recordNumber)->actionCounts[i].sv < 0) {
                ov02GetExpRecord(recordNumber)->actionCounts[i].sv = 0;
            } else if (ov02GetExpRecord(recordNumber)->actionCounts[i].sv > 999) {
                ov02GetExpRecord(recordNumber)->actionCounts[i].sv = 999;
            } else {
                ov02GetExpRecord(recordNumber);
            }
        }
    }
}

/* Level for the experience points: the thresholds are 6, 15, 27, ... (each step grows by 3 more). Returns
 * the number of thresholds reached, minus one. */
s32 ov02LevelFromPoints(s32 expPoints)
{
    s32 threshold;
    s32 thresholdStep;
    s32 level;

    threshold = 6;
    level = 2;
    if (expPoints >= threshold)
    {
        thresholdStep = 6;
        do
        {
            thresholdStep += 3;
            threshold += thresholdStep;
            level += 1;
        }
        while (expPoints >= threshold);
    }
    return level - 1;
}

/* Clamps the level from the experience points of ov02ActionCountGet to 1..25. */
s32 ov02GetClampedLevel(s32 recordNumber, s32 key)
{
    s32 level;
    s32 expPoints;

    expPoints = ov02ActionCountGet(recordNumber, key);
    level = ov02LevelFromPoints(expPoints);
    if (level <= 0)
    {
        level = 1;
    }
    else
    {
        if (level > (0x1A - 1))
        {
            level = 0x19;
        }
    }
    return level;
}

void *battleEntrySlot(s32 key);

s32 ov02SlotLevelGet(s32 slotNumber)
{
    s32 level;

    level = ov02LevelFromPoints(((BattleStats *) battleEntrySlot(slotNumber))->skillPoints);
    if (level <= 0)
    {
        level = 1;
    }
    else
    {
        if (level > (0x1A - 1))
        {
            level = 0x19;
        }
    }
    return level;
}

typedef struct Ov02BattleEntryLevel {
    unsigned char unmodeled_00[0x14];
    unsigned char level; /* +0x14 */
} Ov02BattleEntryLevel;

typedef struct Ov02PackedWord {
    s32 value;
} __attribute__((packed)) Ov02PackedWord;

struct BattleStats *unitGetValueById(s32 slot);

s32 ov02ExpAdd(s32 key, s32 gain)
{
    s32 count;
    s32 level;
    s32 exp;
    s32 newPoints;
    s32 newCounter;
    Ov02ExpRecord *record;
    Ov02BattleEntryLevel *slot;

    count = 0;
    record = ov02GetExpRecord(key);
    slot = (Ov02BattleEntryLevel *)battleEntrySlot(key);
    if (((BattleStats *)slot)->expLevel >= 0x63) {
        return 0;
    }
    newPoints = record->exp + gain;
    newCounter = record->expToNext - gain;
    record->exp = newPoints;
    record->expToNext = newCounter;
    if (newCounter > 0) {
        return 0;
    }
    do {
        level = slot->level;
        count++;
        level++;
        slot->level = level;
        exp = ((Ov02PackedWord *)ov02WordEntryGet((signed char)level))->value;
        record->expToNext = record->expToNext + exp;
        ov02GrowthApply(key);
        unitGetValueById(key);
    } while (record->expToNext <= 0);
    return count;
}

typedef struct Ov02FormEntry {
    u8 unmodeled_00[6];
    struct {
        u8 unmodeled_00[0x10];
        u16 target[11];
    } growth;
} Ov02FormEntry;

Ov02FormEntry *ov02FormEntryGet(s32 key);

void ov02GrowthApply(s32 key)
{
    Ov02FormEntry *form;
    Ov02ExpRecord *record;
    BattleStats *stats;
    s32 step;
    s32 goal;
    s32 current;
    s32 next;
    s32 cap;
    s32 value;
    s32 i;

    form = ov02FormEntryGet(key);
    record = ov02GetExpRecord(key);
    stats = (BattleStats *) battleEntrySlot(key);
    for (i = 0; i < 11; i++) {
        goal = form->growth.target[i];
        current = record->growth[i];
        next = (100 * (goal - current) / (100 - stats->expLevel) + 25) / 50 + current;
        record->growth[i] = next;
        step = next - current;
        switch (i) {
        case 0:
            stats->physAttack += step;
            if (stats->physAttack < 0) {
                stats->physAttack = 0;
            } else if (stats->physAttack > 999) {
                stats->physAttack = 999;
            }
            break;
        case 1:
            stats->physDefence += step;
            if (stats->physDefence < 0) {
                stats->physDefence = 0;
            } else if (stats->physDefence > 999) {
                stats->physDefence = 999;
            }
            break;
        case 2:
            stats->magAttack += step;
            if (stats->magAttack < 0) {
                stats->magAttack = 0;
            } else if (stats->magAttack > 999) {
                stats->magAttack = 999;
            }
            break;
        case 3:
            stats->magDefence += step;
            if (stats->magDefence < 0) {
                stats->magDefence = 0;
            } else if (stats->magDefence > 999) {
                stats->magDefence = 999;
            }
            break;
        case 4:
            value = stats->hitRate + step;
            if (value < 0) {
                value = 0;
            } else if (value > 99) {
                value = 99;
            }
            stats->hitRate = value;
            break;
        case 5:
            value = stats->evadeRate + step;
            if (value < 0) {
                value = 0;
            } else if (value > 99) {
                value = 99;
            }
            stats->evadeRate = value;
            break;
        case 6:
            value = stats->rollBias + step;
            if (value < 0) {
                value = 0;
            } else if (value > 99) {
                value = 99;
            }
            stats->rollBias = value;
            break;
        case 9:
            stats->currentCap += step;
            if (stats->lookupKey < 13) {
                cap = 9999;
            } else if (stats->lookupKey < 18) {
                cap = 99999;
            } else {
                cap = 999999;
            }
            if (stats->currentCap < 0) {
                stats->currentCap = 0;
            } else if (stats->currentCap > cap) {
                stats->currentCap = cap;
            }
            break;
        case 10:
            stats->secondaryCap += step;
            if (stats->secondaryCap < 0) {
                stats->secondaryCap = 0;
            } else if (stats->secondaryCap > 999) {
                stats->secondaryCap = 999;
            }
            break;
        case 7:
            value = stats->critRate + step;
            if (value < 0) {
                value = 0;
            } else if (value > 99) {
                value = 99;
            }
            stats->critRate = value;
            break;
        case 8:
            stats->maxBreak += step;
            if (stats->maxBreak < 0) {
                stats->maxBreak = 0;
            } else if (stats->maxBreak > 999) {
                stats->maxBreak = 999;
            }
            break;
        }
    }
}

typedef struct Ov02GroupEntry {
    u8 kind;
    u8 id;
} Ov02GroupEntry;

typedef struct Ov02Group {
    Ov02GroupEntry entries[12];
} Ov02Group;

Ov02Group *ov02GroupEntryGet(s32 groupNumber);

Ov02GroupEntry *ov02GroupEntryApply(s32 key, s32 groupNumber)
{
    Ov02Group *group;

    if (key != 0 && key < 0xD) {
        group = ov02GroupEntryGet(groupNumber);
        if (group != 0) {
    switch (group->entries[key - 1].kind) {
    case 1:
        ov02SlotFlagSet(key, group->entries[key - 1].id);
        break;
    case 2:
        ov02ItemFlagSet(key, group->entries[key - 1].id);
        break;
    case 3:
        ov02ActionKeyAdd(key, group->entries[key - 1].id);
        break;
    case 4:
        ov02ExpRecordFlagSet(key, group->entries[key - 1].id);
        break;
    default:
        return 0;
    }
        } else {
            return 0;
        }
    } else {
        return 0;
    }
    return &group->entries[key - 1];
}

/* Adds pointsDelta to the experience points of record recordNumber and clamps them to 0..99999. */
void ov02AddRecordPoints(s32 recordNumber, s32 pointsDelta) {
    s32 expPoints;
    Ov02ExpRecord *expRecord;

    expRecord = ov02GetExpRecord(recordNumber);
    expPoints = expRecord->expPoints + pointsDelta;
    expRecord->expPoints = expPoints;
    if (expPoints < 0) {
        expRecord->expPoints = 0;
        return;
    }
    if (expPoints > 0x1869F) {
        expRecord->expPoints = 0x1869F;
    }
}

s32 ov02GetRecordClass(s32 unused_first, s32 unused_second, s32 slotNumber)
{
    s32 recordClass;
    u8 classFlags;

    classFlags = ov02BattleSlotGet(slotNumber)->classFlags;
    recordClass = 0x802;
    if (!(classFlags & 4))
    {
        recordClass = 2;
        if (!(classFlags & 1))
        {
            recordClass = 4;
            if (!(classFlags & 2))
            {
                recordClass = (classFlags & 8) ? (6) : (0xB);
            }
        }
    }
    return recordClass;
}

s32 battleSlotAmountGet(BattleUnitSide *attacker, BattleUnitSide *unit, s32 slotNumber, s32 kind)
{
    s32 value;
    s32 result = 0;
    s32 bonus;

    ov02BattleSlotGet(slotNumber);
    value = ov02BattleSlotGet(slotNumber)->statBits;
    if (kind & 5) {
        result = unit->stats->currentCap * value / 4;
        if (unitPoolBonusGet(unit, 0xC, 2, &bonus) != 0) {
            result += result * bonus / 100;
        }
    } else if (kind & 2) {
        result = unit->stats->secondaryCap * value / 4;
        if (unitPoolBonusGet(unit, 0xC, 2, &bonus) != 0) {
            result += result * bonus / 100;
        }
    } else if (kind & 0x10) {
        result = value & 0xF;
        if (value & 0x1000) {
            result *= 0x19;
        } else if (value & 0x2000) {
            result *= 5;
        }
    } else if (kind & 0x20) {
        result = value;
    }
    return result;
}

#define CLAMP_FIELD(field, low, high) ((field) < (low) ? ((field) = (low)) : (field) > (high) ? ((field) = (high)) : (field))

void calcHp(BattleUnitSide *unit, s32 amount);

void calcEp(BattleUnitSide *unit, s32 amount);

void calcStatReset(BattleUnitSide *unit, s32 row, s32 mask);

void calcStatSet(BattleUnitSide *unit, s32 row, s32 mask);

void battleSlotApply(BattleUnitSide *attacker, BattleUnitSide *unit, s32 slotNumber)
{
    CombatCommand *slot;
    BattleStats *stats;
    u8 flags;
    s32 bits;
    s32 amount;
    s32 value;
    s32 cap;

    slot = ov02BattleSlotGet(slotNumber);
    flags = slot->classFlags;
    if ((flags & 1) || (flags & 4)) {
        calcHp(unit, battleSlotAmountGet(attacker, unit, slotNumber, 1));
    }
    if (flags & 2) {
        calcEp(unit, battleSlotAmountGet(attacker, unit, slotNumber, 2));
    }
    if (flags & 8) {
        calcStatReset(unit, slot->statRow, slot->statMask);
    }
    if (flags & 0x10) {
        bits = ov02BattleSlotGet(slotNumber)->statBits;
        stats = battleEntrySlot(unit->stats->lookupKey);
        amount = battleSlotAmountGet(attacker, unit, slotNumber, 0x10);
        if (bits & 0x10) {
            stats->physAttack += amount;
            CLAMP_FIELD(stats->physAttack, 0, 999);
        }
        if (bits & 0x20) {
            stats->physDefence += amount;
            CLAMP_FIELD(stats->physDefence, 0, 999);
        }
        if (bits & 0x40) {
            value = stats->hitRate + amount;
            CLAMP_FIELD(value, 0, 99);
            stats->hitRate = value;
        }
        if (bits & 0x80) {
            value = stats->evadeRate + amount;
            CLAMP_FIELD(value, 0, 99);
            stats->evadeRate = value;
        }
        if (bits & 0x100) {
            stats->magAttack += amount;
            CLAMP_FIELD(stats->magAttack, 0, 999);
        }
        if (bits & 0x200) {
            stats->magDefence += amount;
            CLAMP_FIELD(stats->magDefence, 0, 999);
        }
        if (bits & 0x400) {
            value = stats->rollBias + amount;
            CLAMP_FIELD(value, 1, 99);
            stats->rollBias = value;
        }
        if (bits & 0x800) {
            value = stats->critRate + amount;
            CLAMP_FIELD(value, 1, 99);
            stats->critRate = value;
        }
        if (bits & 0x1000) {
            stats->currentCap += amount;
            if (stats->lookupKey < 13) {
                cap = 9999;
            } else if (stats->lookupKey < 18) {
                cap = 99999;
            } else {
                cap = 999999;
            }
            CLAMP_FIELD(stats->currentCap, 0, cap);
        }
        if (bits & 0x2000) {
            stats->secondaryCap += amount;
            CLAMP_FIELD(stats->secondaryCap, 0, 999);
        }
        if (bits & 0x4000) {
            stats->unk_86 += amount;
            CLAMP_FIELD(stats->unk_86, 0, 100);
        }
    }
    if (flags & 0x20) {
        amount = battleSlotAmountGet(attacker, unit, slotNumber, 0x20);
        ov02GetExpRecord(unit->stats->lookupKey)->expPoints += amount;
        CLAMP_FIELD(ov02GetExpRecord(unit->stats->lookupKey)->expPoints, 0, 99999);
    }
    if (flags & 0x40) {
        if (battleRollPercent(slot->chance) != 0) {
            calcStatSet(unit, slot->statRow, slot->statMask);
        }
    }
}
