/*
 * OV02 original TU 14: 0x00a86638..0x00a86bf8 (6 functions)
 */
#include "common.h"
#include "ov02/calc.h"
#include "ov02/tu009.h"
#include "ov02/tu071.h"
#include "shared.h"
#include "ov02/tu014.h"

void entryWeaponEquip(s32 key, s32 value, s32 index) {
    if (index < 4) {
        battleEntrySlot(key)->weapons[index] = value;
        if (value != 0) {
            battleEntrySlot(key)->joints[index] = ov02TemplateEntryGet(value)->joint;
        }
    }
}

void unitApplyEquipment(BattleUnit *unit)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (unit->stats->weapons[i] != 0) {
            unitApplyStatDeltas(unit, ov02TemplateEntryGet(unit->stats->weapons[i])->deltas);
        }
    }
    if (unit->stats->armor != 0) {
        unitApplyStatDeltas(unit, ov02ProfileEntryGet(unit->stats->armor)->deltas);
    }
    if (unit->stats->frame != 0) {
        unit->stats->maxHp = ov02DefEntryGet(unit->stats->frame)->maxHp;
    }
    if (unit->stats->generator != 0) {
        unit->stats->maxEp = ov02SequenceEntryGet(unit->stats->generator)->maxEp;
    }
}

void unitApplyStatDeltas(BattleUnit *unit, StatDelta *deltas)
{
    BattleStats *stats = unit->stats;
    s32 i;
    s32 value;

    for (i = 0; i < 4; i++) {
        switch (deltas[i].kind) {
        case 1:
            stats->physAttack += deltas[i].amount;
            if (stats->physAttack < 0) {
                stats->physAttack = 0;
            } else if (stats->physAttack > 999) {
                stats->physAttack = 999;
            }
            break;
        case 2:
            stats->physDefence += deltas[i].amount;
            if (stats->physDefence < 0) {
                stats->physDefence = 0;
            } else if (stats->physDefence > 999) {
                stats->physDefence = 999;
            }
            break;
        case 3:
            stats->magAttack += deltas[i].amount;
            if (stats->magAttack < 0) {
                stats->magAttack = 0;
            } else if (stats->magAttack > 999) {
                stats->magAttack = 999;
            }
            break;
        case 4:
            stats->magDefence += deltas[i].amount;
            if (stats->magDefence < 0) {
                stats->magDefence = 0;
            } else if (stats->magDefence > 999) {
                stats->magDefence = 999;
            }
            break;
        case 5:
            stats->maxBreak += deltas[i].amount;
            if (stats->maxBreak < 0) {
                stats->maxBreak = 0;
            } else if (stats->maxBreak > 999) {
                stats->maxBreak = 999;
            }
            break;
        case 6:
            value = stats->hitRate + deltas[i].amount;
            if (value < 0) {
                value = 0;
            } else if (value > 99) {
                value = 99;
            }
            stats->hitRate = value;
            break;
        case 7:
            value = stats->evadeRate + deltas[i].amount;
            if (value < 0) {
                value = 0;
            } else if (value > 99) {
                value = 99;
            }
            stats->evadeRate = value;
            break;
        case 8:
            value = stats->rollBias + deltas[i].amount;
            if (value <= 0) {
                value = 1;
            } else if (value > 99) {
                value = 99;
            }
            stats->rollBias = value;
            break;
        case 9:
            value = stats->critRate + deltas[i].amount;
            if (value <= 0) {
                value = 1;
            } else if (value > 99) {
                value = 99;
            }
            stats->critRate = value;
            break;
        }
    }
}

int entryWearsDefaultArmor(int key) {
    int letters[10] = {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J'};
    int result = 0;

    if ((unsigned int) (key - 1) >= 10U) {
        return result;
    }
    return battleEntrySlot(key)->armor == letters[key - 1];
}

int saveProgressTierGet(void);

int saveProgressIsLate(void)
{
    switch (saveProgressTierGet()) {
    case 0:
    case 1:
        return 0;
    case 2:
    case 3:
        return 1;
    }
    return 0;
}

s32 entryArmorModelGet(s32 key)
{
    if ((u32) (key - 1) >= 10) {
        return 0;
    }
    {
        if (key == 1) {
            switch (battleEntrySlot(key)->armor) {
            case 0x4B:
                return 0x02000004;
            case 0x4C:
                return 0x02000005;
            case 0x4D:
                return 0x02000008;
            case 0x50:
                return 0x0200000A;
            }
        } else if (key == 6) {
            if (battleEntrySlot(key)->armor == 0x4E) {
                return 0x02000023;
            }
        } else if (key == 5) {
            if (battleEntrySlot(key)->armor == 0x4F) {
                return 0x02000048;
            }
        }
    }
    return 0;
}
