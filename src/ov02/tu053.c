/*
 * OV02 original TU 53: 0x00a95088..0x00a958d0 (15 functions)
 */
#include "common.h"
#include "ov02/tu009.h"
#include "ov02/tu056.h"
#include "ov02/tu053.h"
#include "ov02/boost_gauge.h"
#include "ov02/tu003.h"
#include "ov02/tu071.h"
#include "main/battle_shared.h"
#include "ov02/tu060.h"

void unitThinkParty(struct BattleUnit *attacker);

extern s32 D_00AC34A8;

void sbLastResultClear(void) {
    D_00AC34A8 = 0;
}

s32 sbLastResultGet(void) {
    return D_00AC34A8;
}

extern unsigned char gValueThreadName[];
s32 sbScriptImageGet(void);
int sbThreadEnqueueByName(s32 thread, unsigned char *name, s32 *message);

void sbThreadPostValue(s32 postedValue) {
    s32 messageValue;
    s32 threadId;

    messageValue = postedValue;
    threadId = sbScriptImageGet();
    sbThreadEnqueueByName(threadId, gValueThreadName, &messageValue);
}

typedef struct SbScriptImage SbScriptImage;

struct SbScriptImage {
    unsigned char unmodeled_00[0x72];
    unsigned char value;                /* +0x72 */
};

extern unsigned char gUnitEventThreadName[];

typedef struct ScriptEvent {
    BattleUnitSide *unit;
    BattleUnitSide *target;
    s32 argument;
    u8 slot;
} ScriptEvent;

typedef struct ScriptMessage {
    s32 kind;
    s32 unk_04;
    s32 code;
    s32 argument;
} ScriptMessage;

void unitScriptEventSend(s32 kind, ScriptEvent *event) {
    ScriptMessage message;

    if (!(event->unit->targetingFlags & 4)) {
        return;
    }
    message.kind = kind;
    message.code = (u8) event->unit->stats->targetId;
    if (kind == 2) {
        message.argument = event->argument;
 message.code = message.code | ((u8) event->target->stats->targetId << 8) | (event->slot << 16);
    }

    sbThreadEnqueueByName(sbScriptImageGet(), gUnitEventThreadName, (s32 *) &message);
}


s16 *roboKeyTableGet(s32 key);

int unitTblGet(int side, BattleUnit ***sideUnitTable);

void monsCommandQueueAdd(BattleUnit *unit, BattleCommand *record);

void thinkDispatch(BattleUnit *unit, BattleCommand *record) {
    BattleUnit **unitTable;
    s16 *keyTable;
    s32 value;

    unitTblGet(2, &unitTable);
    switch (record->kind) {
    case 1:
        keyTable = roboKeyTableGet(unit->lookupKeyRecord->lookupKey);
        keyTable += record->argument;
        value = (s32) ov02ChunkedEntryGet(*keyTable);
        record->value = value;
        record->target = (int)unitTable[record->target];
        break;
    case 3:
        value = (s32) ov02SlotEntryGet(record->argument);
        record->value = value;
        record->target = (int)unitTable[record->target];
        break;
    case 5:
        value = (s32) ov02ActionEntryGet(record->argument);
        record->value = value;
        record->target = (int)unitTable[record->target];
        break;
    case 15:
        value = record->argument;
        record->argument = 1;
        record->value = value;
        break;
    }
    monsCommandQueueAdd(unit, record);
}

void thinkSendEnd(s32 thread) {
    BattleCommand message;

    message.kind = 9;
    monsCommandQueueAdd((BattleUnit *) thread, (BattleCommand *) &message);
    D_00AC34A8 = 1;
}

void func_00AB1C48(void);

void unitThinkStart(BattleUnit *unit) {
    if (gSbThreadBlock.threadFlags & 1) {
        func_00AB1C48();
        return;
    }
    if (unit->lookupKeyRecord->lookupKey < 0x12) {
        unitThinkParty(unit);
    } else {
        unitThinkEnemy((BattleUnitSide *) unit);
    }
    thinkSendEnd((s32) unit);
}

void ov02EmptyHook(BattleUnit *unit);

void unitThinkBoost(BattleUnit *unit) {
    if (gSbThreadBlock.threadFlags & 1) {
        return;
    }
    if (unit->lookupKeyRecord->lookupKey < 0x12) {
        ov02EmptyHook(unit);
        return;
    }
    unitRollBoostByEntry(unit);
}

/* The battle stats block reached through a unit's +0x2B0 word (the BattleStats of
 * ov02/tu071.h); only the fields this TU reads are claimed. */

/* A battle unit (same layout as BattleUnit in ov02/tu060.h): only the stats pointer
 * at +0x2B0 is read by this TU. */

BattleUnitSide *unitTblEntryGet(s32 index);

s32 unitParaFieldGet(s32 unitIndex, s32 fieldId) {
    BattleUnitSide *unit;
    BattleStats *stats;

    unit = unitTblEntryGet(unitIndex);
    if (unit == 0)
        return 0;
    stats = unit->stats;
    switch (fieldId) {
    case 0:
        return stats->currentCap;
    case 1:
        return stats->secondaryCap;
    case 2:
        return stats->physAttack;
    case 3:
        return stats->physDefence;
    case 4:
        return stats->magAttack;
    case 5:
        return stats->magDefence;
    case 6:
        return stats->hitRate;
    case 7:
        return stats->evadeRate;
    case 8:
        return stats->rollBias;
    case 9:
        return stats->critRate;
    case 10:
        return stats->currentAmount;
    case 11:
        return stats->secondaryAmount;
    case 12:
        return stats->lookupKey;
    case 13:
        return stats->currentPoints;
    case 14:
        return stats->modeNumber;
    case 15:
        return stats->activeMode;
    case 16:
        return stats->breakAmount;
    case 17:
        return stats->maxBreak;
    case 18:
        return stats->expLevel;
    case 19:
        return stats->resist[0];
    case 20:
        return stats->resist[1];
    case 21:
        return stats->resist[2];
    case 22:
        return stats->resist[3];
    case 23:
        return stats->resist[4];
    }
    return 0;
}

void unitParaFieldSet(s32 index, s32 field, s32 value)
{
    BattleUnitSide *unit;
    BattleStats *stats;

    unit = unitTblEntryGet(index);
    if (unit != 0) {
        stats = unit->stats;
        switch (field) {
        case 0:
            stats->currentCap = value;
            break;
        case 1:
            stats->secondaryCap = value;
            break;
        case 2:
            stats->physAttack = value;
            break;
        case 3:
            stats->physDefence = value;
            break;
        case 4:
            stats->magAttack = value;
            break;
        case 5:
            stats->magDefence = value;
            break;
        case 6:
            stats->hitRate = value;
            break;
        case 7:
            stats->evadeRate = value;
            break;
        case 8:
            stats->rollBias = value;
            break;
        case 9:
            stats->critRate = value;
            break;
        case 10:
            stats->currentAmount = value;
            break;
        case 11:
            stats->secondaryAmount = value;
            break;
        case 13:
            stats->currentPoints = value;
            break;
        case 14:
            stats->modeNumber = value;
            break;
        case 15:
            stats->activeMode = value;
            break;
        case 16:
            stats->breakAmount = value;
            break;
        case 17:
            stats->maxBreak = value;
            break;
        case 18:
            stats->expLevel = value;
            break;
        case 19:
            stats->resist[0] = value;
            break;
        case 20:
            stats->resist[1] = value;
            break;
        case 21:
            stats->resist[2] = value;
            break;
        case 22:
            stats->resist[3] = value;
            break;
        case 23:
            stats->resist[4] = value;
            break;
        }
    }
}

s32 func_00A95580(CombatCommand *command, s32 field)
{
    switch (field) {
    case 0:
        return command->kind;
    case 1:
        return command->handlerKind;
    case 2:
        return command->actionKind;
    case 3:
        return command->element;
    case 4:
        return command->flags;
    }
    return 0;
}

s32 boostGaugeGetSlot(s32 gaugeIndex, s32 gaugeFieldId) {
    struct BoostGauge *gauge;

    gauge = boostGaugeAt(gaugeIndex);
    switch (gaugeFieldId) {
    case 0:
        return gauge->maxStock;
    case 1:
        return gauge->stock;
    }
    return 0;
}

void boostGaugeSetField(s32 gaugeIndex, s32 gaugeFieldId, s32 gaugeByteValue) {
    struct BoostGauge *gauge;

    gauge = boostGaugeAt(gaugeIndex);
    switch (gaugeFieldId) {
    case 0:
        gauge->maxStock = gaugeByteValue;
        return;
    case 1:
        gauge->stock = gaugeByteValue;
        break;
    }
}

extern s32 unitRecordSlotUsable(s32 unused, s32 slot);

extern s32 unitStockSlotUsable(s32 unused, s32 slot);

s32 unitCommandUsable(s32 unused, BattleCommand *record) {
    switch (record->kind) {
    case 3:
        return unitRecordSlotUsable(unused, record->argument);
    case 5:
        return unitStockSlotUsable(unused, record->argument);
    }
    return 1;
}

struct BattleUnit;


void battleTargetPickRandom(struct BattleUnit *attacker, BattleCommand *targetChoice);

void unitThinkParty(struct BattleUnit *attacker) {
    BattleCommand targetChoice;

    targetChoice.kind = 1;
    targetChoice.argument = 0;
    battleTargetPickRandom(attacker, &targetChoice);
    thinkDispatch(attacker, (BattleCommand *) &targetChoice);
}


short *ov02ShortEntryGet(s32 key);

s32 calcStatGet(BattleUnitSide *unit, s32 row, s32 statMask);

void targetPickLinked(BattleUnitSide *unit, BattleCommand *choice);

void unitPickActionAscending(BattleUnitSide *unit, BattleCommand *choice);

void unitPickActionDescending(BattleUnitSide *unit, BattleCommand *choice);

void listOwnerPickState(BattleUnitSide *unit, BattleCommand *choice);

void battleTargetPickRolledHighest(BattleUnitSide *unit, BattleCommand *choice);

void targetPickRolled(BattleUnitSide *unit, BattleCommand *choice);

void battleTargetPickRolledHighestOrLowest(BattleUnitSide *unit, BattleCommand *choice);

void battleTargetPickRandomOrHighest38(BattleUnitSide *unit, BattleCommand *choice);

void unitRollBoost(BattleUnitSide *unit, s32 chance);

void unitThinkEnemy(BattleUnitSide *unit)
{
    BattleCommand choice;
    s32 flags;

    flags = *ov02ShortEntryGet(unit->stats->lookupKey);
    choice.target = -1;
    if (calcStatGet(unit, 0, 2) != 0) {
        targetPickLinked(unit, &choice);
        return;
    }
    switch (flags & 0xF) {
    case 1:
        unitPickActionDescending(unit, &choice);
        break;
    case 3:
        listOwnerPickState(unit, &choice);
        break;
    default:
        unitPickActionAscending(unit, &choice);
        break;
    }
    if (choice.target == -1) {
        switch (flags & 0xF0) {
        case 0x10:
            battleTargetPickRolledHighest(unit, &choice);
            break;
        case 0x20:
            targetPickRolled(unit, &choice);
            break;
        case 0x30:
            battleTargetPickRolledHighestOrLowest(unit, &choice);
            break;
        default:
            battleTargetPickRandomOrHighest38(unit, &choice);
            break;
        }
    }
    switch (flags & 0xF00) {
    case 0x100:
        unitRollBoost(unit, 10);
        break;
    case 0x200:
        unitRollBoost(unit, 20);
        break;
    case 0x300:
        unitRollBoost(unit, 30);
        break;
    }
    thinkDispatch((BattleUnit *) unit, (BattleCommand *) &choice);
}
