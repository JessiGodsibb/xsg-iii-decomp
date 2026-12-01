/*
 * OV02 original TU 41: 0x00a8e830..0x00a8ed30 (6 functions)
 */
#include "common.h"
#include "ov02/tu041.h"
#include "ov02/tu003.h"
#include "ov02/tu060.h"
#include "ov02/tu071.h"

void actorBlockUpdate(CombatSession *session) {
    CombatCommand *command = session->attackers[0].command;
    s32 handlerSelect = (s8) command->unk_1E & 0xF0;
    s32 handled;

    if (!(command->flags & 1 & 0xFF)) {
        handled = 0;
        if (handlerSelect != 0) {
            combatSessionPlaceUnits(session, handlerSelect);
            handled = 1;
        }
        if (handled == 0) {
            if (command->flags & 0x20) {
                combatSessionPlaceFar(session);
            } else {
                combatSessionPlaceNear(session);
            }
        }
    }
    combatSessionStartEvent(session);
}

void unitSetPositionPercent(BattleUnitSide *unit, s32 xPercent, s32 zPercent);

void unitSetFacing(BattleUnitSide *unit, float facing);

void combatSessionPlaceUnits(CombatSession *actor, s32 variant)
{
    CombatSession *state = actor;
    BattleUnitSide *target;
    s32 offsets[2];
    float facing;
    s32 total;

    switch (variant) {
    case 0x10:
        unitSetPositionPercent(state->attackers[0].unit, 0, 0);
        facing = state->attackers[0].facing;
        target = state->targets[0].unit;
        unitSetPositionPercent(target, 0, 0);
        if (state->attackers[0].unit->targetingFlags & 0x80) {
            facing += PI_F;
        }
        unitSetFacing(target, facing);
        break;
    case 0x20:
        unitSetPositionPercent(state->attackers[0].unit, 0, 0);
        target = state->targets[0].unit;
        unitSetPositionPercent(target, 0, target->stats->percent);
        break;
    case 0x30:
        unitSetPositionPercent(state->attackers[0].unit, 0, 200);
        total = state->targets[0].unit->stats->percent + state->targets[1].unit->stats->percent + 200;
        offsets[0] = -(total / 2);
        offsets[1] = total - total / 2;
        target = state->targets[0].unit;
        unitSetPositionPercent(target, offsets[0], -target->stats->percent);
        target = state->targets[1].unit;
        unitSetPositionPercent(target, offsets[1], -target->stats->percent);
        break;
    }
}

void combatSessionPlaceNear(CombatSession *actor)
{
    s32 value = 0xC8;
    BattleUnitSide *unit;

    unit = actor->attackers[0].unit;
    if (unit->stats->lookupKey >= 0x12) {
        value = -unit->stats->percent;
    }
    unitSetPositionPercent(actor->attackers[0].unit, 0, (actor->attackers[0].unit->targetingFlags & 0x80) ? -value : value);
    value = 0xC8;
    unit = actor->targets[0].unit;
    if (!(actor->attackers[0].command->flags & 8)) {
        if (unit->stats->lookupKey >= 0x12) {
            value = -unit->stats->percent;
        }
        unitSetPositionPercent(unit, 0, (actor->attackers[0].unit->targetingFlags & 0x80) ? -value : value);
    }
}

void combatSessionPlaceFar(CombatSession *self) {
    BattleUnitSide *unit;
    s32 amount;

    amount = 0x12C;
    unit = self->attackers[0].unit;
    if (unit->stats->lookupKey >= 0x12) {
        amount = -0x12C - unit->stats->percent;
    }
    unitSetPositionPercent((BattleUnitSide *) unit, 0, amount);

    amount = 0x12C;
    unit = self->targets[0].unit;
    if (!(self->attackers[0].command->flags & 8)) {
        if (unit->stats->lookupKey >= 0x12) {
            amount = -0x12C - unit->stats->percent;
        }
        unitSetPositionPercent((BattleUnitSide *) unit, 0, amount);
    }
}

void textEndScene(void);

void ov02PendingCommit(void) {
    textEndScene();
}

void func_0025D2D8(s32 value, s32 targetEntry, s32 attackerEntry);

void func_0025D0B8(s32 entry);

void func_0025D130(s32 entry);

void func_0025CD08(s32 entry);

void textSubmitBandEntry1500(s32 entry);

void textSubmitBandEntry1830(s32 entry);

void textSubmitScoredEntry(s32 entry);

void textSubmitIndexEntry(s32 entry);

void textSubmitSlotPairByLevel(s32 entry);

void combatSessionStartEvent(CombatSession *state)
{
    CombatCommand *command;
    BattleUnitSide *attacker;
    s32 targetEntry;
    s32 attackerEntry;
    s32 value;

    command = state->attackers[0].command;
    attacker = state->attackers[0].unit;
    targetEntry = state->targets[0].unit->stats->targetId;
    attackerEntry = attacker->stats->targetId;
    value = state->attackers[0].commandId;
    if (command->moveFlags & 0x400) {
        if (command->kind == 2 && (unsigned int) (value - 0x41) < 4) {
            func_0025D2D8(value, targetEntry, attackerEntry);
        }
        return;
    }
    switch (command->kind) {
    case 2:
        if (command->actionKind == 1) {
            if (command->flags & 8) {
                func_0025D0B8(targetEntry);
            } else {
                textSubmitBandEntry1500(targetEntry);
            }
            break;
        }
        if (command->actionKind == 6) {
            if (command->flags & 8) {
                func_0025CD08(attackerEntry);
            } else {
                textSubmitIndexEntry(attackerEntry);
            }
            break;
        }
        /* fall through */
    case 3:
        if (command->flags & 8) {
            func_0025D130(targetEntry);
        } else {
            textSubmitBandEntry1830(targetEntry);
        }
        break;
    default:
        if (attacker->targetingFlags & 0x80) {
            textSubmitScoredEntry(attackerEntry);
        } else if (command->flags & 8) {
            func_0025CD08(attackerEntry);
        } else if (command->flags & 4) {
            textSubmitBandEntry1830(targetEntry);
        } else if (command->flags & 0x20) {
            textSubmitIndexEntry(attackerEntry);
        } else {
            textSubmitSlotPairByLevel(attackerEntry);
        }
        break;
    }
}
