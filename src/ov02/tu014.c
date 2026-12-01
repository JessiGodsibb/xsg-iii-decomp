/*
 * OV02 original TU 14: 0x00a86638..0x00a86bf8 (6 functions)
 */
#include "common.h"
#include "ov02/tu009.h"
#include "ov02/tu071.h"
#include "shared.h"

extern void *battleEntrySlot(s32 key);

extern u8 *ov02TemplateEntryGet(s32 entryNumber);

void func_00A86638(s32 key, s32 value, s32 index) {
    u8 *base;
    s32 off;

    if (index < 4) {
        base = (u8 *)battleEntrySlot(key);
        off = index * 2 + 0x40;
        *(s16 *)(base + off) = value;
        if (value != 0) {
            base = (u8 *)battleEntrySlot(key);
            *(s16 *)(base + off + 8) = (s8)ov02TemplateEntryGet(value)[0x1A];
        }
    }
}

struct StatDelta;
void func_00A86798(BattleUnitSide *unit, struct StatDelta *deltas);

void func_00A866C0(BattleUnitSide *unit)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (unit->stats->parameterValues[i] != 0) {
            func_00A86798(unit, (struct StatDelta *) (ov02TemplateEntryGet(unit->stats->parameterValues[i]) + 0x10));
        }
    }
    if (unit->stats->unk_50 != 0) {
        func_00A86798(unit, (struct StatDelta *) (ov02ProfileEntryGet(unit->stats->unk_50) + 0x10));
    }
    if (unit->stats->unk_58 != 0) {
        unit->stats->currentCap = *(int *)(ov02DefEntryGet(unit->stats->unk_58) + 0x10);
    }
    if (unit->stats->unk_5A != 0) {
        unit->stats->secondaryCap = *(unsigned short *)(ov02SequenceEntryGet(unit->stats->unk_5A) + 0x10);
    }
}

typedef struct StatDelta {
    s8 kind;
    s8 amount;
} StatDelta;

void func_00A86798(BattleUnitSide *unit, StatDelta *deltas)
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

int func_00A86A18(int key) {
    int letters[10] = {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J'};
    int result = 0;

    if ((unsigned int) (key - 1) >= 10U) {
        return result;
    }
    return ((BattleStats *) battleEntrySlot(key))->unk_50 == letters[key - 1];
}

int saveProgressTierGet(void);

int func_00A86AC0(void)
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

s32 func_00A86B08(s32 key)
{
    if ((u32) (key - 1) >= 10) {
        return 0;
    }
    {
        if (key == 1) {
            switch (((BattleStats *) battleEntrySlot(key))->unk_50) {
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
            if (((BattleStats *) battleEntrySlot(key))->unk_50 == 0x4E) {
                return 0x02000023;
            }
        } else if (key == 5) {
            if (((BattleStats *) battleEntrySlot(key))->unk_50 == 0x4F) {
                return 0x02000048;
            }
        }
    }
    return 0;
}
