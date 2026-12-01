/*
 * OV02 original TU 52: 0x00a94c68..0x00a95088 (3 functions)
 */
#include "common.h"
#include "ov02/tu052.h"
#include "ov02/tu003.h"
#include "ov02/tu071.h"
#include "shared.h"

int unitTblGet(int side, BattleUnitSide ***table);

s32 func_00A94C68(Combatant *record, BattleUnitSide *value)
{
    CombatSession *session;
    s32 i;
    CombatSession *slot;

    session = battleRecordBlockGet();
    func_00A94DC0(record, value);
    if (record->command->flags & 0x80) {
        if (value != 0) {
            for (i = 0; i < session->targetCount; i++) {
                slot = (CombatSession *) ((u8 *) session + i * sizeof(CombatTarget));
                if (slot->targets[0].unit == value) {
                    session->targets[0] = slot->targets[0];
                    session->targets[1] = slot->targets[1];
                }
            }
        }
        session->targetCount = 2;
    } else if (!(record->command->flags & 8)) {
        session->targetCount = 1;
    }
    return session->targetCount;
}

s32 func_00A94DC0(Combatant *record, BattleUnitSide *value)
{
    BattleUnitSide *singleTarget[1];
    BattleUnitSide **sideUnits;
    CombatSession *session;
    BattleUnitSide *attacker;
    s32 actionFlags;
    s32 accepted;
    s32 sideCount;
    s32 side;
    s32 unitIndex;

    session = battleRecordBlockGet();
    actionFlags = record->command->flags;
    attacker = record->unit;
    session->targetCount = 0;
    if ((actionFlags & 0x88) == 0) {
        accepted = 0;
        if (value != 0 && func_00A95058(record, value)) {
            if (actionFlags & 4) {
                if (attacker == value) {
                    accepted = 1;
                }
            } else if (actionFlags & 0x10) {
                if (value->targetingFlags & 0x8000) {
                    accepted = 1;
                }
            } else {
                if (!(value->targetingFlags & 0x8000)) {
                    accepted = 1;
                }
            }
            if (actionFlags & 0x40) {
                if ((value->stats->motionFlags & 0x10) && !(value->targetingFlags & 0x400)) {
                    accepted = 1;
                } else {
                    accepted = 0;
                }
            }
        }
        if (accepted == 1) {
            session->targets[session->targetCount++].unit = value;
            return session->targetCount;
        }
    }
    if (actionFlags & 4) {
        singleTarget[0] = attacker;
        sideUnits = singleTarget;
        sideCount = 1;
    } else {
        if ((actionFlags & 3) == 3) {
            side = 2;
        } else if (actionFlags & 1) {
            if (attacker->stats->lookupKey >= 0x12) {
                side = 1;
            } else {
                side = 0;
            }
        } else {
            side = attacker->stats->lookupKey < 0x12;
        }
        sideCount = unitTblGet(side, &sideUnits);
    }
    for (unitIndex = 0; unitIndex < sideCount; unitIndex++) {
        if (sideUnits[unitIndex] == 0 || !func_00A95058(record, sideUnits[unitIndex])) {
            continue;
        }
        if (actionFlags & 0x10) {
            if (!(sideUnits[unitIndex]->targetingFlags & 0x8000)) {
                continue;
            }
        } else if (sideUnits[unitIndex]->targetingFlags & 0x8000) {
            continue;
        }
        if (actionFlags & 0x40) {
            if (!(sideUnits[unitIndex]->stats->motionFlags & 0x10)) {
                continue;
            }
            if (sideUnits[unitIndex]->targetingFlags & 0x400) {
                continue;
            }
        }
        session->targets[session->targetCount++].unit = sideUnits[unitIndex];
    }
    return session->targetCount;
}

s32 func_00A95058(Combatant *record, BattleUnitSide *unit)
{
    if (!(unit->stats->motionFlags & 0x400)) {
        if (!(unit->targetingFlags & 0x4000)) {
            return 1;
        }
    }
    return 0;
}
