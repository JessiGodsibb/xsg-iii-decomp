/*
 * OV02 original TU 53: 0x00a95088..0x00a958d0 (15 functions)
 */
#include "common.h"
#include "main/tu105.h"
#include "ov02/tu009.h"
#include "ov02/tu056.h"
#include "ov02/tu053.h"
#include "ov02/boost_gauge.h"
#include "ov02/tu003.h"
#include "ov02/tu071.h"
#include "main/battle_shared.h"
#include "ov02/tu060.h"
#include "ov02/tu055.h"
#include "ov02/tu050.h"
#include "ov02/tu054.h"
#include "ov02/tu044.h"
#include "ov02/tu043.h"
#include "ov02/tu004.h"
#include "ov02/unit_tbl.h"

void unitThinkParty(BattleUnit *attacker);

extern s32 D_00AC34A8;

void sbLastResultClear(void) {
    D_00AC34A8 = 0;
}

s32 sbLastResultGet(void) {
    return D_00AC34A8;
}

extern char gValueThreadName[];
int sbThreadEnqueueByName(struct SbImageHeader *image, const char *name, SbMessage *message);

void sbThreadPostValue(s32 postedValue, s32 unused) {
    SbMessage message;

    message.kind = postedValue;
    sbThreadEnqueueByName(sbScriptImageGet(), gValueThreadName, &message);
}

extern char gUnitEventThreadName[];

void unitScriptEventSend(s32 kind, ScriptEvent *event) {
    SbMessage message;

    if (!(event->unit->targetingFlags & 4)) {
        return;
    }
    message.kind = kind;
    message.args[0] = (u8) event->unit->stats->tblSlot;
    if (kind == 2) {
        message.args[1] = (s32) event->command;
        message.args[0] = message.args[0] | ((u8) event->attacker->stats->tblSlot << 8) | ((u8) event->commandId << 16);
    }

    sbThreadEnqueueByName(sbScriptImageGet(), gUnitEventThreadName, &message);
}

void thinkDispatch(BattleUnit *unit, BattleCommand *record) {
    BattleUnit **unitTable;
    s16 *keyTable;

    unitTblGet(2, &unitTable);
    switch (record->kind) {
    case 1:
        keyTable = roboKeyTableGet(unit->stats->lookupKey);
        keyTable += record->argument;
        record->command = (s32) ov02ChunkedEntryGet(*keyTable);
        record->target = (s32) unitTable[record->target];
        break;
    case 3:
        record->command = (s32) ov02SlotEntryGet(record->argument);
        record->target = (s32) unitTable[record->target];
        break;
    case 5:
        record->command = (s32) ov02ActionEntryGet(record->argument);
        record->target = (s32) unitTable[record->target];
        break;
    case 15:
        record->command = record->argument;
        record->argument = 1;
        break;
    }
    monsCommandQueueAdd(unit, record);
}

void thinkSendEnd(BattleUnit *unit) {
    BattleCommand message;

    message.kind = 9;
    monsCommandQueueAdd(unit, &message);
    D_00AC34A8 = 1;
}

void func_00AB1C48(void);

void unitThinkStart(BattleUnit *unit) {
    if (gSbThreadBlock.threadFlags & 1) {
        func_00AB1C48();
        return;
    }
    if (unit->stats->lookupKey < BATTLE_UNIT_COUNT) {
        unitThinkParty(unit);
    } else {
        unitThinkEnemy(unit);
    }
    thinkSendEnd(unit);
}

void unitThinkBoost(BattleUnit *unit) {
    if (gSbThreadBlock.threadFlags & 1) {
        return;
    }
    if (unit->stats->lookupKey < BATTLE_UNIT_COUNT) {
        ov02EmptyHook(unit);
        return;
    }
    unitRollBoostByEntry(unit);
}

s32 unitParaFieldGet(s32 unitIndex, s32 fieldId) {
    BattleUnit *unit;
    BattleStats *stats;

    unit = unitTblEntryGet(unitIndex);
    if (unit == 0)
        return 0;
    stats = unit->stats;
    switch (fieldId) {
    case 0:
        return stats->maxHp;
    case 1:
        return stats->maxEp;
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
        return stats->hp;
    case 11:
        return stats->ep;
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
    BattleUnit *unit;
    BattleStats *stats;

    unit = unitTblEntryGet(index);
    if (unit != 0) {
        stats = unit->stats;
        switch (field) {
        case 0:
            stats->maxHp = value;
            break;
        case 1:
            stats->maxEp = value;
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
            stats->hp = value;
            break;
        case 11:
            stats->ep = value;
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

s32 unitCommandUsable(BattleUnit *unit, BattleCommand *record) {
    switch (record->kind) {
    case 3:
        return unitRecordSlotUsable(unit, record->argument);
    case 5:
        return unitStockSlotUsable(unit, record->argument);
    }
    return 1;
}

struct BattleUnit;

void unitThinkParty(BattleUnit *attacker) {
    BattleCommand targetChoice;

    targetChoice.kind = 1;
    targetChoice.argument = 0;
    battleTargetPickRandom(attacker, &targetChoice);
    thinkDispatch(attacker, &targetChoice);
}

void unitThinkEnemy(BattleUnit *unit)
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
            battleTargetPickRandomOrHighestHp(unit, &choice);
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
    thinkDispatch(unit, &choice);
}
