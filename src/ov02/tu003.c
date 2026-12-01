/*
 * OV02 original TU 3: 0x00a81920..0x00a837c0 (34 functions)
 * Its first part was split off as TU 2, but calcHitDmg only matches with unitAddSkillPoints defined before it in the same
 * file.
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/tu060.h"
#include "ov02/tu009.h"
#include "ov02/tu050.h"
#include "ov02/tu047.h"
#include "ov02/tu017.h"
#include "ov02/mons_slot.h"
#include "ov02/boost_gauge.h"
#include "ov02/tu003.h"
#include "shared.h"
#include "ov02/tu071.h"
#include "ov02/tu015.h"
#include "ov02/calc.h"

/* X2's unitPercentAdd: the gauge is X2's counterGauge, with maxBreak in place of 100. */
void calcBreak(BattleUnit *unit, s32 amount)
{
    s32 value;

    if (unit->stats->motionFlags & 0x800) {
        return;
    }
    if (calcStatGet(unit, 1, 0x2000) != 0) {
        return;
    }
    value = unit->stats->breakAmount + amount;
    if (value < 0) {
        value = 0;
    } else if (unit->stats->maxBreak < value) {
        value = unit->stats->maxBreak;
    }
    if (value >= unit->stats->maxBreak) {
        if (calcStatGet(unit, 0, 1) == 0) {
            calcStatSet(unit, 0, 1);
        }
    }
    unit->stats->breakAmount = value;
}

s32 unitIsBroken(BattleUnit *unit)
{
    if (!(unit->targetingFlags & BATTLE_UNIT_UNTARGETABLE) && calcStatGet(unit, 0, 1) != 0) {
        return 1;
    }
    return 0;
}

s32 entryCostGet(BattleUnit *unit, CombatCommand *costEntry) {
    s32 halvedCost;
    s8 entryCost;
    u32 valueSignBits;
    u32 costKindIndex;
    u8 baseCost;

    baseCost = costEntry->baseCost;
    costKindIndex = (u8) costEntry->kind - 1;
    valueSignBits = baseCost << 0x18;
    entryCost = baseCost;
    if (costKindIndex < 2U) {
        if (unitPoolBonusGet(unit, 0xA, 1, 0) != 0) {
            halvedCost = entryCost + (valueSignBits >> 0x1F);
            entryCost = halvedCost >> 1;
        }
        if (unitPoolBonusGet(unit, 0xA, 2, 0) != 0) {
            entryCost = 1;
        }
    }
    return entryCost;
}

void unitAddSkillPoints(BattleUnit *unit, s32 amount)
{
    s32 value = unit->stats->skillPoints + amount;

    if (value < 0) {
        value = 0;
    } else if (value >= 1000) {
        value = 999;
    }
    unit->stats->skillPoints = value;
}

void battleEntryClearFlag2000(BattleUnit *unit) {
    unit->targetingFlags &= ~0x2000;
}

void unitStatTurn(BattleUnit *unit) {
    calcStatTurn(unit);
}

extern CombatSession gBattleSessionState;
void *memset(void *destination, int value, unsigned int count);

void battleRecordBlockClear(void) {
    memset(&gBattleSessionState, 0, sizeof(gBattleSessionState));
}

CombatSession *battleRecordBlockGet(void) {
    return &gBattleSessionState;
}

#define CLAMP_VALUE(value, low, high) ((value) < (low) ? ((value) = (low)) : (value) > (high) ? ((value) = (high)) : (value))

extern s32 gHitTypeBonusFlags[];
extern s32 gDamageTypeBonusFlags[];

s32 combatSessionTargetEvades(CombatSession *session)
{
    Combatant *attacker = &session->attackers[0];
    CombatTarget *target = &session->targets[0];
    s32 chance;
    s32 penalty;
    s32 bonus;

    if (unitPoolBonusGet(target->unit, 7, 1, 0) == 0) {
        return 0;
    }
    if (target->unit->targetingFlags & BATTLE_UNIT_FACING_AWAY) {
        return 0;
    }
    if (attacker->command->flags & 0x68) {
        return 0;
    }
    if (unitIsBroken(target->unit) != 0) {
        return 0;
    }
    if (attacker->command->handlerKind == 2 || attacker->command->actionKind != 1) {
        return 0;
    }
    if (!(target->unit->stats->motionFlags & 0x800)) {
        if (ov02ChunkedEntryGet(roboKeyTableGet(target->unit->stats->lookupKey)[1])->flags & OV02_SLOT_SINGLE_REACTION) {
            if (!(attacker->unit->stats->motionFlags & 0x10) || (attacker->unit->targetingFlags & BATTLE_UNIT_FACING_AWAY)) {
                return 0;
            }
        }
    }
    chance = 10;
    if (calcStatGet(target->unit, 1, 0x80000) != 0) {
        chance = 100;
    }
    penalty = unitPoolBonusGet(attacker->unit, 8, 1, 0) ? 100 : 0;
    if (unitPoolBonusGet(target->unit, 7, 8, &bonus) != 0) {
        chance += bonus;
    }
    chance -= penalty;
    if (chance < 0) {
        chance = 0;
    } else if (chance > 100) {
        chance = 100;
    }
    return rnd(100) < chance;
}

s32 combatSessionCanChain(CombatSession *session)
{
    CombatTarget *target = &session->targets[0];
    Combatant *attacker = &session->attackers[0];
    s32 slot;
    s32 chance;
    s32 bonus;
    s16 *keys;

    if (unitPoolBonusGet(attacker->unit, 7, 4, 0) == 0) {
        return 0;
    }
    if ((attacker->command->unk_1E & 0xF) == 0) {
        return 0;
    }
    if (session->phase == 3) {
        return 0;
    }
    if (attacker->command->flagsHalfword & 0x28) {
        return 0;
    }
    if ((target->kindWord & 0xFF) != 1 && (target->kindWord & 0xFF) != 3 && (target->kindWord & 0xFF) != 0xB) {
        return 0;
    }
    if (target->unit->stats->hp == 0) {
        return 0;
    }
    slot = (attacker->command->unk_1E & 0xF) - 1;
    if (!(attacker->unit->stats->motionFlags & 0x800)) {
        keys = roboKeyTableGet(attacker->unit->stats->lookupKey) + slot;
        if (ov02ChunkedEntryGet(*keys)->flags & OV02_SLOT_SINGLE_REACTION) {
            if (!(target->unit->stats->motionFlags & 0x10) || (target->unit->targetingFlags & BATTLE_UNIT_FACING_AWAY)) {
                return 0;
            }
        }
    }
    chance = 30;
    if (unitPoolBonusGet(target->unit, 8, 4, 0) != 0) {
        chance = 0;
    }
    if (unitPoolBonusGet(attacker->unit, 7, 0x20, &bonus) != 0) {
        chance += bonus;
    }
    return rnd(100) < chance;
}

s32 combatSessionCanCounter(CombatSession *session)
{
    CombatTarget *target = &session->targets[0];
    Combatant *attacker = &session->attackers[0];
    s32 chance;
    s32 penalty;
    s32 bonus;

    if (target->unit->stats->hp == 0) {
        return 0;
    }
    if (target->unit->targetingFlags & BATTLE_UNIT_FACING_AWAY) {
        return 0;
    }
    if (unitIsBroken(target->unit) != 0) {
        return 0;
    }
    if (unitPoolBonusGet(target->unit, 7, 2, 0) == 0) {
        return 0;
    }
    if (session->phase != 0) {
        return 0;
    }
    if (attacker->command->flags & 0x68) {
        return 0;
    }
    if ((target->kindWord & 0xFF) != 1 && (target->kindWord & 0xFF) != 3) {
        return 0;
    }
    if (!(target->unit->stats->motionFlags & 0x800)) {
        if (ov02ChunkedEntryGet(roboKeyTableGet(target->unit->stats->lookupKey)[2])->flags & OV02_SLOT_SINGLE_REACTION) {
            if (!(attacker->unit->stats->motionFlags & 0x10) || (attacker->unit->targetingFlags & BATTLE_UNIT_FACING_AWAY)) {
                return 0;
            }
        }
    }
    chance = 25;
    if (calcStatGet(target->unit, 1, 0x40000) != 0) {
        chance = 100;
    }
    penalty = unitPoolBonusGet(attacker->unit, 8, 2, 0) ? 100 : 0;
    if (unitPoolBonusGet(target->unit, 7, 0x10, &bonus) != 0) {
        chance += bonus;
    }
    penalty = chance - penalty;
    return rnd(100) < penalty;
}

void calcHit(Combatant *attacker, CombatTarget *target)
{
    s32 kind;
    s32 flagTwo;
    s32 flagEight;
    s32 pairFlag;
    s32 result;
    s32 code;
    s32 bonus;

    pairFlag = 0;
    kind = attacker->command->actionKind;
    flagTwo = attacker->command->moveFlags & 2;
    flagEight = attacker->command->moveFlags & 8;
    switch (kind) {
    case 0:
        target->outcome = 8;
        code = 0xB;
        break;
    case 1:
    case 6:
        if (attacker->command->handlerKind == 0) {
            if (unitPoolBonusGet(attacker->unit, 3, 0x10, 0) != 0) {
                kind = 6;
                flagTwo |= 2;
            }
            if (unitPoolBonusGet(attacker->unit, 3, 8, 0) != 0) {
                kind = 6;
                flagTwo &= ~2;
            }
        }
        pairFlag = battleUnitPairFlagTest(attacker, target);
        result = 0;
        if (pairFlag == 0) {
            result = calcHitRate(attacker, target);
        }
        if (result == 2) {
            target->outcome = 0xC;
            code = 0;
            break;
        }
        if (flagTwo != 0) {
            code = (kind == 6) ? 8 : 3;
        } else if (flagEight != 0) {
            code = 9;
        } else {
            code = (kind == 6) ? 7 : 1;
        }
        if (result == 1) {
            target->outcome = 0xD;
            code |= 0x200;
            if (unitPoolBonusGet(target->unit, 9, 1, &bonus) != 0) {
                calcStatSet(target->unit, 1, bonus);
            }
        } else {
            target->outcome = 0xB;
        }
        break;
    case 2:
        if (flagTwo != 0) {
            code = 4;
        } else {
            code = (flagEight != 0) ? 0xA : 2;
        }
        target->outcome = 0x11;
        break;
    case 3:
        target->outcome = 0x12;
        code = 0x802;
        break;
    case 4:
        target->outcome = 0x11;
        code = 5;
        break;
    case 5:
        target->outcome = 0x11;
        code = 6;
        break;
    default:
        target->outcome = 0xB;
        code = 1;
        break;
    }
    target->flags = (target->flags & 0xFF) | ((pairFlag & 0xFF) << 8);
    target->kindWord = code;
}

void calcHitItem(Combatant *attacker, CombatTarget *target)
{
    s32 recordClass;

    recordClass = ov02GetRecordClass(attacker->unit, target->unit, attacker->commandId);
    target->kindWord = recordClass;
    if ((recordClass >> 8) & 8) {
        target->outcome = 0x12;
    } else {
        target->outcome = 0x11;
    }
    target->flags = target->flags & 0xFF;
}

void battleUnitSetValueByKind(Combatant *attacker, CombatTarget *target)
{
    if (attacker->command->handlerKind == 2) {
        calcHitItem(attacker, target);
        return;
    }
    calcHit(attacker, target);
}

s32 calcHitParaGet(Combatant *attacker, CombatTarget *target)
{
    BattleUnit *unit;
    s32 value;

    unit = attacker->unit;
    value = unit->stats->hitRate;
    if (calcStatGet(unit, 1, 0x100) != 0) {
        value += value / 2;
    }
    if (calcStatGet(unit, 0, 0x2000) != 0 || calcStatGet(unit, 0, 0x80) != 0) {
        value -= value / 2;
    }
    return value;
}

s32 calcEvadeRate(Combatant *attacker, CombatTarget *target)
{
    BattleUnit *unit;
    s32 value;

    unit = target->unit;
    value = unit->stats->evadeRate;
    if (calcStatGet(unit, 1, 0x100) != 0) {
        value += value / 2;
    }
    if (calcStatGet(unit, 0, 0x2000) != 0 || calcStatGet(unit, 0, 0x80) != 0) {
        value -= value / 2;
    }
    return value;
}

s8 unitCritRateGet(BattleUnit *unit)
{
    return unit->stats->critRate;
}

s32 calcHitRate(Combatant *attacker, CombatTarget *target)
{
    s32 flags;
    s32 hit;
    s32 avoid;
    s32 bias;
    s32 roll;
    s32 limit;
    s32 diff;
    s32 spread;
    s32 rank;

    if (target->unit->stats->hp == 0) {
        return 0;
    }
    if (unitIsBroken(target->unit) != 0) {
        return 0;
    }
    if (attacker->command->moveFlags & 0x40) {
        return 0;
    }
    flags = target->unit->stats->motionFlags;
    if (calcStatGet(target->unit, 1, 0x10000) != 0 && !(flags & 8)) {
        if (unitPoolBonusGet(attacker->unit, 8, 0x10, 0) == 0) {
            return 2;
        }
    } else if (calcStatGet(target->unit, 1, 0x20000) != 0 && !(flags & 4)) {
        if (unitPoolBonusGet(attacker->unit, 8, 8, 0) == 0) {
            return 1;
        }
    }
    hit = calcHitParaGet(attacker, target);
    rank = unitCritRateGet(attacker->unit);
    avoid = calcEvadeRate(attacker, target);
    bias = rank - unitCritRateGet(target->unit);
    CLAMP_VALUE(bias, 0, 99);
    diff = hit - avoid;
    roll = rnd(100);
    spread = rnd(bias * 2);
    hit = roll - diff - spread / 10;
    CLAMP_VALUE(hit, 0, 100);
    limit = attacker->command->unk_0F;
    if (attacker->unit->stats->motionFlags & 0x800) {
        limit += target->stepCount * 2;
    }
    if (limit < hit) {
        if (rnd(100) < avoid && !(flags & 8)) {
            if (unitPoolBonusGet(attacker->unit, 8, 0x10, 0) == 0) {
                return 2;
            }
        }
        if (!(flags & 4)) {
            if (unitPoolBonusGet(attacker->unit, 8, 8, 0) == 0) {
                return 1;
            }
        }
    }
    if (target->unit->targetingFlags & 0x2000) {
        if (!(flags & 4)) {
            return 1;
        }
    }
    return 0;
}

s32 battleUnitPairFlagTest(Combatant *attacker, CombatTarget *target)
{
    s32 pairFlagsMatch;

    pairFlagsMatch = 1;
    if (!(attacker->unit->targetingFlags & 0x80))
    {
        pairFlagsMatch = BATTLE_UNIT_FACING_AWAY;
        pairFlagsMatch = (target->unit->targetingFlags & pairFlagsMatch) != 0;
    }
    return pairFlagsMatch;
}

void calcHitDmg(Combatant *attacker, CombatTarget *target)
{
    s32 result;
    s32 amount;
    s32 state;

    if ((target->kindWord & 0xFF) == 0 || (target->kindWord & 0xFF) == 5 || (target->kindWord & 0xFF) == 6 || (target->kindWord & 0xFF) == 0xB) {
        return;
    }
    result = calcDmg(attacker, target);
    target->accumulated += result;
    target->stepCount++;
    target->kindWord &= ~0x1000;
    target->result = result;
    amount = attacker->command->unk_10;
    if (calcStatGet(attacker->unit, 1, 0x400) != 0) {
        amount *= 2;
    }
    if (!(target->unit->stats->motionFlags & 0x800)) {
        calcBreak(target->unit, amount);
    }
    target->flags = (target->flags & 0xFF00) | ((target->kindWord >> 8) & 1);
    calcHpDmg(attacker, target);
    target->unit->stats->mainEntryUnit = (s32) attacker->unit;
    target->unit->stats->mainEntryLink = (s32) attacker->command;
    if (target->unit->stats->hp == 0 && !(target->unit->targetingFlags & 0x40)) {
        state = target->unit->stats->motionFlags & 3;
        if ((attacker->command->moveFlags & 0x10) && state == 0) {
            unitAddSkillPoints(attacker->unit, 1);
            target->unit->targetingFlags |= 0x40;
        }
        if ((attacker->command->moveFlags & 0x20) && state == 1) {
            unitAddSkillPoints(attacker->unit, 1);
            target->unit->targetingFlags |= 0x40;
        }
    }
}

void calcHitDmgItem(Combatant *attacker, CombatTarget *target)
{
    s32 result;

    result = battleSlotAmountGet(attacker->unit, target->unit, attacker->commandId, ov02BattleSlotGet(attacker->commandId)->actionKind);
    target->result = result;
    target->accumulated += result;
    target->stepCount++;
    if ((attacker->command->kindHalfword & 0x3FF) == 0x302) {
        target->altResult = battleSlotAmountGet(attacker->unit, target->unit, attacker->commandId, 2);
    }
    target->flags &= 0xFF00;
    battleSlotApply(attacker->unit, target->unit, attacker->commandId);
}

void battleUnitSetValueByKindSecondary(Combatant *attacker, CombatTarget *target)
{
    if (attacker->command->handlerKind == 2) {
        calcHitDmgItem(attacker, target);
        return;
    }
    calcHitDmg(attacker, target);
}

void calcHitStateStep(Combatant *attacker, CombatTarget *target)
{
    s32 state;
    u8 kind;

    kind = (target->kindWord & 0xFF);
    if (kind != 0 && kind != 5 && kind != 6 && kind != 0xB && attacker->command->handlerKind != 2) {
        state = target->flags & 0xFF;
        if (unitIsBroken(target->unit) != 0) {
            state = 2;
            target->kindWord |= 0x1000;
            target->unit->stats->waitWeight += 0xF;
        }
        if (target->unit->stats->hp == 0) {
            target->outcome = 0xB;
            state = 2;
            target->kindWord &= ~0x200;
        }
        target->flags = (target->flags & 0xFF00) | state;
    }
}

/* X2's calcAtkPhy and calcAtkMag in one. */
s32 calcAtk(Combatant *attacker)
{
    CombatCommand *command;
    s32 value;

    command = attacker->command;
    if (command->handlerKind == 0) {
        value = attacker->unit->stats->physAttack;
    } else {
        value = attacker->unit->stats->magAttack;
    }
    if (command->kind == 4) {
        if (attacker->unit->stats->lookupKey < BATTLE_UNIT_COUNT) {
            if (command->moveFlags & 4) {
                value += ov02SlotLevelGet(attacker->unit->stats->lookupKey) * 10;
            } else {
                /* The call passes a third argument that the function does not take: without it command is not kept in a2. */
                value += ((s32 (*)(s32, s32, CombatCommand *)) ov02GetClampedLevel)(attacker->unit->stats->lookupKey, attacker->commandId, command) * 5;
            }
        }
    }
    return value * 4;
}

/* X2's calcDefPhy and calcDefMag in one. */
s32 calcDef(Combatant *attacker, CombatTarget *target)
{
    s32 bonusBase;
    BattleUnit *unit;

    unit = target->unit;
    if (attacker->command->handlerKind == 0) {
        bonusBase = unit->stats->physDefence;
    } else {
        bonusBase = unit->stats->magDefence;
    }
    return bonusBase * 3;
}

s32 calcDmg(Combatant *attacker, CombatTarget *target)
{
    s32 base;
    s32 defense;
    s32 value;
    s32 saved;
    s32 flags;
    s32 param;
    s32 dummy;
    s32 kind;

    base = calcAtk(attacker);
    defense = calcDef(attacker, target);

    switch ((target->kindWord & 0xFF)) {
    case 1:
    case 3:
    case 7:
    case 8:
        value = (base * attacker->command->power) / 20 - defense;
        if (value > 0) {
            value += rnd(value / 20);
        }
        flags = calcTypeFlags(attacker, target);
        saved = value;
        if (flags & 2) {
            value += value / 2;
        }
        if (flags & 4) {
            value += saved;
        }
        if (flags & 8) {
            value += saved * 2;
        }
        saved = value;
        if (unitPoolBonusGet(target->unit, 2, gHitTypeBonusFlags[attacker->unit->stats->motionFlags & 3], 0) != 0) {
            value -= value / 2;
        }
        if (attacker->command->handlerKind == 0) {
            if (unitPoolBonusGet(target->unit, 2, 8, &param) != 0) {
                value -= saved * param / 100;
            }
        }
        if (attacker->command->handlerKind == 1) {
            if (unitPoolBonusGet(target->unit, 2, 0x10, &param) != 0) {
                value -= saved * param / 100;
            }
        }
        saved = value;
        if (calcStatGet(attacker->unit, 1, 0x4000) != 0) {
            value += value * 2;
        } else if (calcStatGet(attacker->unit, 1, 0x40) != 0) {
            value += value / 4;
        }
        if (attacker->command->handlerKind == 0) {
            if (calcStatGet(attacker->unit, 0, 0x2000) != 0 || calcStatGet(attacker->unit, 0, 8) != 0) {
                value -= saved / 4;
            }
        } else {
            if (calcStatGet(attacker->unit, 0, 0x2000) != 0 || calcStatGet(attacker->unit, 0, 0x10) != 0) {
                value -= saved / 4;
            }
        }
        if (calcStatGet(target->unit, 1, 0x8000) != 0) {
            value -= saved * 90 / 100;
        } else if (calcStatGet(target->unit, 1, 0x80) != 0) {
            value -= saved / 4;
        }
        if (attacker->command->handlerKind == 0) {
            if (calcStatGet(target->unit, 0, 0x2000) != 0 || calcStatGet(target->unit, 0, 0x20) != 0) {
                value += saved / 4;
            }
        } else {
            if (calcStatGet(target->unit, 0, 0x2000) != 0 || calcStatGet(target->unit, 0, 0x40) != 0) {
                value += saved / 4;
            }
        }
        CLAMP_VALUE(value, 0, 99999);
        switch (calcElementResist(attacker, target)) {
        case 1:
            value = value / 2;
            break;
        case 2:
            value = 0;
            break;
        case 3:
            value = -value;
            break;
        case 4:
            value += value / 2;
            break;
        }
        if (calcCritRoll(attacker, target, flags) != 0) {
            value *= 2;
            target->kindWord |= 0x100;
        } else {
            target->kindWord &= ~0x100;
        }
        param = target->unit->stats->unk_D8;
        if (param >= 2) {
            /* The original clamps to 1..20; the lower bound cannot be hit here. */
            if (param <= 0) {
                param = 1;
            } else if (param >= 0x15) {
                param = 0x14;
            }
            target->unk_1C = value * (param * 5 - 5) / 100;
            value += target->unk_1C;
        } else {
            target->unk_1C = 0;
        }
        if ((target->kindWord >> 8) & 2) {
            if (unitPoolBonusGet(target->unit, 2, 0x20, &param) != 0) {
                param = 0x32 - param;
                if (param < 0) {
                    param = 0;
                } else if (param > 0x32) {
                    param = 0x32;
                }
                value = value * param / 100;
            } else {
                value = value / 2;
            }
        }
        if (attacker->command->element == 1) {
            if (unitPoolBonusGet(attacker->unit, 3, 1, &dummy) == 0) {
                if (calcStatGet(target->unit, 1, 0x1000) != 0) {
                    value = 0;
                }
            }
        }
        if (attacker->command->moveFlags & 0x200) {
            value = 0x29A;
        }
        kind = (target->kindWord & 0xFF);
        if (kind == 8) {
            value = 0x14;
        }
        if (kind < 9) {
            if (kind >= 7) {
                target->altResult = calcDrainAmount(target->unit, value, kind);
            }
        }
        break;
    case 2:
    case 4:
        value = (base / 4) * attacker->command->power;
        if (unitPoolBonusGet(attacker->unit, 0xC, 1, &param) != 0) {
            value += value * param / 100;
        }
        break;
    case 5:
    case 6:
        value = 0;
        break;
    case 9:
    case 10:
        value = target->unit->stats->maxBreak * attacker->command->power / 20;
        break;
    default:
        value = 0;
        break;
    }

    value = value / ((attacker->command->unk_0E >> 4) + 1);
    CLAMP_VALUE(value, -99999, 99999);
    target->unk_1C = target->unk_1C / ((attacker->command->unk_0E >> 4) + 1);
    return value;
}

s32 calcTypeFlags(Combatant *attacker, CombatTarget *target)
{
    BattleUnit *unit;
    CombatCommand *command;
    s32 select;
    s32 value;
    s32 bonus;

    unit = target->unit;
    command = attacker->command;
    select = unit->stats->motionFlags & 3;
    if (command->kind == 1) {
        value = command->values[select];
    } else if (command->kind == 4) {
        value = command->values[select];
    } else {
        value = 0;
    }
    if (unitPoolBonusGet(attacker->unit, 0xE, gDamageTypeBonusFlags[select], &bonus) != 0) {
        value |= bonus;
    }
    return value;
}

s8 calcElementResist(Combatant *attacker, CombatTarget *target)
{
    s32 element;
    s32 bonus;

    element = attacker->command->element;
    if (element == 1) {
        element = unitPoolBonusGet(attacker->unit, 3, 1, &bonus) != 0 ? bonus : element;
    }
    return target->unit->stats->resist[flagsFirstSetBit(element)];
}

s32 flagsFirstSetBit(s32 bitField)
{
    s32 bitIndex;
    s32 bitMask;
    unsigned int lowBit;
    bitMask = 1;
    bitIndex = 0;
    lowBit = 1;
    if (!(bitField & lowBit))
    {
        for (;;)
        {
            bitIndex += 1;
            bitMask *= 2;
            if (bitIndex < 5)
            {
                if (!(bitField & bitMask))
                {
                    continue;
                }
            }
            break;
        }

    }
    return bitIndex;
}

s32 calcCritRoll(Combatant *attacker, CombatTarget *target, s32 flags)
{
    s32 value;
    s32 attackerRoll;
    s32 defenderRoll;
    s32 roll;

    if (attacker->command->moveFlags & 0x100) {
        return 0;
    }
    if ((target->kindWord >> 8) & 2) {
        return 0;
    }
    attackerRoll = attacker->unit->stats->critRate;
    defenderRoll = target->unit->stats->critRate;
    roll = rnd(10);
    value = (attackerRoll + roll) - (defenderRoll + rnd(10));
    if (unitIsBroken(target->unit) != 0) {
        value += 25;
    }
    if (((target->flags >> 8) & 0xFF) == 1) {
        value += 25;
    }
    if (flags & 1) {
        value += 25;
    }
    if (calcStatGet(attacker->unit, 1, 0x800) != 0) {
        value = 100;
    }
    if (value < rnd(100)) {
        return 0;
    }
    return 1;
}

s32 calcDrainAmount(BattleUnit *unit, s32 amount, s32 kind)
{
    s32 limit;

    if (kind == 7) {
        amount = amount * 30 / 100;
        if (amount < 0) {
            amount = 0;
        } else {
            limit = unit->stats->hp;
            if (limit < amount) {
                amount = limit;
            }
        }
    } else if (kind == 8) {
        if (amount < 0) {
            amount = 0;
        } else {
            limit = unit->stats->ep;
            if (limit < amount) {
                amount = limit;
            }
        }
    }
    return amount;
}

void calcHpDmg(Combatant *attacker, CombatTarget *target)
{
    switch ((target->kindWord & 0xFF)) {
    case 1:
        calcHp(target->unit, -target->result);
        return;
    case 3:
        calcEp(target->unit, -target->result);
        return;
    case 2:
        calcHp(target->unit, target->result);
        return;
    case 4:
        calcEp(target->unit, target->result);
        return;
    case 5:
    case 6:
        return;
    case 7:
        calcHp(target->unit, -target->result);
        calcHp(attacker->unit, target->altResult);
        return;
    case 8:
        calcEp(target->unit, -target->result);
        calcEp(attacker->unit, target->altResult);
        return;
    case 9:
        calcBreak(target->unit, target->result);
        return;
    case 10:
        if (unitIsBroken(target->unit) != 0) {
            break;
        }
        calcBreak(target->unit, -target->result);
        break;
    }
}

void calcBoostGain(Combatant *attacker, CombatTarget *target)
{
    s32 multiplier = 1;
    s32 index;
    s32 value;
    s32 amount;

    if ((target->kindWord & 0xFF) == 0) {
        return;
    }
    if (attacker->command->handlerKind == 2 || attacker->command->actionKind != 1 || attacker->command->kind == 4) {
        return;
    }
    if (target->accumulated <= 0) {
        return;
    }
    multiplier = (calcStatGet(attacker->unit, 1, 0x200) == 0) ? 1 : 3;
    multiplier += (target->kindWord >> 8) & 1;
    index = statFlagBitIndex(1);
    value = calcStatGet(target->unit, 0, 1);
    if (value == ov02PairEntryGet(0, index)->turns) {
        multiplier++;
    }
    amount = multiplier * 20;
    if ((target->kindWord >> 8) & 2) {
        amount = amount / 2;
    }
    boostGaugeAddProgressCurrent(attacker->unit, amount);
    if (battleRecordBlockGet()->phase == 3) {
        boostGaugeAddProgressCurrent(target->unit, -amount);
    }
}

/* Copies the two caps of each unit's stats into the current amounts of its key slot, whose head is read as BattleStats
 * (as in ov02/calc). */
void battleEntriesCopyStats(s32 reserved0, s32 reserved1) {
    s32 copiedStatValue;
    s32 hasMoreSlots;
    s32 battleEntryKey;
    BattleStats *battleEntry;
    BattleStats *sourceBattleStats;

    battleEntryKey = 1;
    do {
        battleEntry = battleEntrySlot(battleEntryKey);
        sourceBattleStats = unitGetValueById(battleEntryKey);
        battleEntryKey += 1;
        copiedStatValue = sourceBattleStats->maxHp;
        hasMoreSlots = battleEntryKey < BATTLE_UNIT_COUNT;
        battleEntry->ep = sourceBattleStats->maxEp;
        battleEntry->hp = copiedStatValue;
    } while (hasMoreSlots != 0);
}
