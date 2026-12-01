/*
 * OV02 original TU 47: 0x00a92900..0x00a92c88 (3 functions)
 */
#include "common.h"
#include "ov02/tu009.h"
#include "main/battle_shared.h"
#include "ov02/tu047.h"
#include "ov02/tu017.h"
#include "ov02/tu046.h"
#include "ov02/tu071.h"
#include "shared.h"

s32 unitPoolBonusGet(BattleUnit *unit, s32 kind, s32 subKind, s32 *out)
{
    s32 value;
    s32 total;
    s32 count;
    s32 i;
    s32 j;
    s32 entry;
    s32 item;

    total = 0;
    count = 0;
    if (unit->stats->lookupKey >= 1 && unit->stats->lookupKey <= 12) {
        for (i = 0; i < 3; i++) {
            entry = unit->stats->accessories[i];
            if (entry != 0) {
                for (j = 0; j < 4; j++) {
                    item = ov02TargetEntryGet(entry)->items[j];
                    if (item != 0) {
                        count += poolItemMatch(unit, item, kind, subKind, &value);
                        total = poolValueAccumulate(total, kind, subKind, value);
                    }
                }
            }
        }
        for (i = 1; i < 0x78; i++) {
            if (ov02ExpRecordFlagIsSet(unit->stats->lookupKey, i) != 0) {
                count += poolItemMatch(unit, i, kind, subKind, &value);
                total = poolValueAccumulate(total, kind, subKind, value);
            }
        }
    } else if (unit->stats->lookupKey >= 13 && unit->stats->lookupKey <= 17) {
        for (i = 0; i < 10; i++) {
            entry = unit->stats->disks[i];
            if (entry != 0) {
                for (j = 0; j < 4; j++) {
                    item = ov02MotionEntryGet(entry)->items[j];
                    if (item != 0) {
                        count += poolItemMatch(unit, item, kind, subKind, &value);
                        total = poolValueAccumulate(total, kind, subKind, value);
                    }
                }
            }
        }
    } else if (unit->stats->lookupKey >= BATTLE_UNIT_COUNT) {
        for (i = 0; i < 3; i++) {
            item = unit->stats->extraEntries[i];
            if (item != 0) {
                count += poolItemMatch(unit, item, kind, subKind, &value);
                total = poolValueAccumulate(total, kind, subKind, value);
            }
        }
    }
    if (out != 0) {
        *out = total;
    }
    return count != 0;
}

s32 poolItemMatch(BattleUnit *unit, s32 index, s32 kind, s32 mask, s32 *out) {
    ItemPoolEntry *entry = ov02PoolEntryGet(index);

    if (entry != 0 && entry->kind == kind && (entry->flags & mask)) {
        if (out != 0) {
            *out = entry->value;
        }
        return 1;
    }
    if (out != 0) {
        *out = 0;
    }
    return 0;
}

s32 poolValueAccumulate(s32 arg0, s32 arg1, s32 unused, s32 arg3)
{
    switch (arg1) {
    case 3:
    case 4:
    case 5:
    case 9:
    case 14:
        arg0 |= arg3;
        break;
    default:
        arg0 += arg3;
        break;
    }
    return arg0;
}
