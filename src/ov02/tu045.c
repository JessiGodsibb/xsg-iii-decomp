/*
 * OV02 original TU 45: 0x00a914d0..0x00a92030 (13 functions)
 */
#include "common.h"
#include "ov02/tu009.h"
#include "ov02/unit_tbl.h"
#include "ov02/tu061.h"
#include "ov02/tu051.h"
#include "ov02/tu050.h"
#include "ov02/tu049.h"
#include "ov02/tu045.h"
#include "ov02/tu044.h"
#include "ov02/tu023.h"
#include "ov02/tu017.h"
#include "ov02/tu013.h"
#include "ov02/tu011.h"
#include "ov02/boost_gauge.h"
#include "ov02/tu041.h"
#include "ov02/tu048.h"
#include "ov02/tu000.h"
#include "ov02/tu003.h"
#include "ov02/tu060.h"
#include "ov02/tu071.h"
#include "ov02/tu030.h"
#include "ov02/tu016.h"
#include "ov02/tu022.h"
#include "ov02/tu042.h"
#include "ov02/data_vpad.h"
#include "ov02/tu010.h"
#include "ov02/tu057.h"

s32 battleTargetUnitStep(CommandQueue *queue, MonsStep *step) {
    return unitCommandQueueDone(step->unit);
}

void battleActionBlockStart(CombatSession *session) {
    Combatant *attacker;

    attacker = &session->attackers[0];
    combatSessionSpawnSef(session);
    soundToggleReset();
    unitSoundStartRecord(attacker->unit, attacker->command);
}

void unitPayCommandCost(BattleUnit *unit, BattleCommand *request)
{
    CombatCommand *target;
    s32 value;

    if (request->kind == 1 || request->kind == 3 || request->kind == 2 || request->kind == 5 || request->kind == 4) {
        target = (CombatCommand *) request->command;
        value = request->argument;
        switch (target->kind) {
        case 1:
        case 2:
            calcEp(unit, -entryCostGet(unit, target));
            battleCountersAddAction(unit, target, value);
            break;
        case 4:
            boostGaugeAddStockCurrent(unit, -target->baseCost);
            ov02ActionCountIncrement(unit->stats->lookupKey, value);
            battleCountersAddAction(unit, target, value);
            break;
        case 3:
            ov02InventoryTakeOne(1, value);
            break;
        }
        unit->stats->waitWeight += target->unk_0E & 0xF;
    }
}

extern s32 gActionStepDone;

void sceneStateTailReset(void);

s32 actionStateStep(CommandQueue *queue)
{
    CombatSession *session;
    Combatant *attacker;
    s32 done;
    s32 i;
    u16 flag;

    session = battleRecordBlockGet();
    attacker = &session->attackers[0];
    switch (queue->commandSteps) {
    case 0:
        monsSessionSavePositions();
        gActionStepDone = 0;
        queue->commandSteps++;
        /* fall through */
    case 1:
        actorBlockUpdate(session);
        queue->commandSteps++;
        /* fall through */
    case 2:
        if (session->phase == 0) {
            queue->commandSteps++;
        } else {
            if (monsSessionTryEnd() == 0) {
                break;
            }
            queue->commandSteps++;
        }
        /* fall through */
    case 3:
        for (i = 0; i < session->targetCount; i++) {
            unitRestartAttackSefs(session->targets[i].unit);
        }
        unitShowCommandName(attacker->unit, attacker->commandId, attacker->command);
        if (attacker->command->kind != 2 || (unsigned int) (attacker->commandId - 0x41) >= 4) {
            battleActionBlockStart(session);
        }
        queue->commandSteps++;
        /* fall through */
    case 4:
        flag = attacker->command->moveFlags & 1;
        if (flag) {
            if (gActionStepDone == 0) {
                battleDropActionArm(attacker);
                gActionStepDone++;
                done = 0;
            } else {
                done = battleDropActionUpdate(attacker);
            }
        } else {
            monsApplyHits(attacker);
            done = monsActionReady(attacker);
        }
        if (done == 0) {
            return 0;
        }
        for (i = 0; i < session->targetCount; i++) {
            calcStatAtk(attacker, &session->targets[i]);
            unitUpdateStatSefs(session->targets[i].unit);
            session->targets[i].unit->targetingFlags &= ~0x300;
        }
        ov02ResetEventFlags();
        sceneStateTailReset();
        queue->commandSteps++;
        /* fall through */
    case 5:
        if (session->unk_42C != 0) {
            battleStateEnterStep3(session);
            session->unk_42C = 0;
            queue->commandSteps = 1;
        } else if (combatSessionCanChain(session) != 0) {
            combatSessionSetupChain(session);
            queue->commandSteps = 1;
        } else if (combatSessionCanCounter(session) != 0) {
            battleStateEnterStep2(session);
            queue->commandSteps = 1;
        } else {
            monsSessionEnd();
            battleUnitsFaceFront();
            ov02PendingCommit();
            for (i = 0; i < session->targetCount; i++) {
                unitRestartAttackSefs(session->targets[i].unit);
            }
            return 1;
        }
        break;
    }
    return 0;
}

void combatSessionSetupChain(CombatSession *state) {
    BattleUnitCommand args;
    Combatant *req;
    short *keyTable;
    BattleUnit **otherPtr;

    req = &state->attackers[0];
    otherPtr = &state->targets[0].unit;
    state->phase = 1;
    req->commandKind = 1;
    req->commandId = (req->command->unk_1E & 0xF) - 1;
    keyTable = roboKeyTableGet(req->unit->stats->lookupKey) + req->commandId;
    req->command = ov02ChunkedEntryGet(*keyTable);

    args.command = 8;
    unitCommandQueuePush(req->unit, &args);
    monsSessionBegin();
    args.command = 0x1A;
    unitCommandQueuePush(req->unit, &args);

    args.command = req->commandKind;
    args.code = req->commandId;
    args.state = (s32) req->command;
    args.arg.wait = (*otherPtr)->stats->tblSlot;
    unitCommandQueuePush(req->unit, &args);
    monsSessionSetOutcomes();
}

void combatSessionSetupCounter(CombatSession *session)
{
    BattleUnitCommand arguments;
    DoublewordVector4 position;
    Combatant *attacker;
    CombatTarget *target;
    BattleUnit *unit;
    float facing;
    s16 *keys;
    s32 slot;

    attacker = &session->attackers[0];
    target = &session->targets[0];
    session->total = 0;
    session->hits = 0;
    unit = attacker->unit;
    attacker->unit = target->unit;
    target->unit = unit;
    facing = attacker->facing;
    attacker->facing = target->facing;
    target->facing = facing;
    position.words[0] = attacker->position.words[0];
    position.words[1] = attacker->position.words[1];
    attacker->position.words[0] = target->position.words[0];
    attacker->position.words[1] = target->position.words[1];
    target->position.words[0] = position.words[0];
    target->position.words[1] = position.words[1];
    target->accumulated = 0;
    target->stepCount = 0;
    unitCommandQueueReset(target->unit);
    arguments.command = 0x19;
    arguments.code = 1;
    unitCommandQueuePush(target->unit, &arguments);
    arguments.command = 8;
    unitCommandQueuePush(target->unit, &arguments);
    monsDetachActor(target->unit);
    attacker->commandKind = 1;
    slot = session->phase;
    if (slot != 2) {
        slot = 1;
    }
    attacker->commandId = slot;
    keys = roboKeyTableGet(attacker->unit->stats->lookupKey) + attacker->commandId;
    attacker->command = ov02ChunkedEntryGet(*keys);
    monsSessionBegin();
    arguments.command = 0x1A;
    unitCommandQueuePush(attacker->unit, &arguments);
    arguments.command = attacker->commandKind;
    arguments.code = attacker->commandId;
    arguments.state = (s32) attacker->command;
    arguments.arg.wait = target->unit->stats->tblSlot;
    unitCommandQueuePush(attacker->unit, &arguments);
    attacker->unit->targetingFlags &= ~0x300;
    target->unit->motionActor->rsrc[6] = attacker->unit->motionActor->rsrc[4];
    monsSessionSetOutcomes();
}

void battleStateEnterStep2(CombatSession *session) {
    session->phase = 2;
    combatSessionSetupCounter(session);
}

void battleStateEnterStep3(CombatSession *session) {
    session->phase = 3;
    combatSessionSetupCounter(session);
}

s32 battleSetPendingFlag(s32);
s32 battleStatusQueueTryClose(void) {
    if (unitCountFlagged(2) == 0) {
        battleSetPendingFlag(0);
        return 1;
    }
    return 0;
}

s32 battleExecDead(void) {
    BattleUnitCommand args;
    BattleUnit **units;
    BattleUnit *unit;
    int count;
    int i;

    count = unitTblGet(2, &units);
    for (i = 0; i < count; i++) {
        if (units[i] == 0) {
            continue;
        }
        if (units[i]->targetingFlags & BATTLE_UNIT_UNTARGETABLE) {
            continue;
        }
        if (units[i]->stats->hp != 0) {
            continue;
        }
        unitRollDrops(units[i]);
        args.command = 0xE;
        unitCommandQueuePush(units[i], &args);
        unit = units[i];
        unit->targetingFlags |= BATTLE_UNIT_UNTARGETABLE | BATTLE_UNIT_COMMAND_ACTIVE;
        vpadUnitPanelClear(unit);
        battleTurnGridRemove(units[i]);
    }
    return 1;
}

void blockSubmitPlain(XenoActor *actor, s32 value, s32 style);

void blockSubmitWithLevel(XenoActor *actor, s32 value, s32 style, s32 level);

void func_002ACD50(s32 value);

static inline s32 hitAbs(s32 value)
{
    if (value < 0) {
        value = -value;
    }
    return value;
}

void unitShowTurnDamage(BattleUnit *unit, s32 value, s32 mode)
{
    CombatTarget hit;
    s32 kind;
    s32 level;

    hit.unit = unit;
    hit.accumulated = value;
    hit.result = value;
    hit.flags = 0;
    if (value >= 0) {
        hit.outcome = 0xB;
        switch (mode) {
        case 0:
            kind = 1;
            break;
        case 1:
            kind = 3;
            break;
        case 2:
            kind = 10;
            break;
        default:
            return;
        }
        hit.kindWord = (hit.kindWord & 0xFF00) | kind;
        blockSubmitPlain(unit->motionActor, hitAbs(value), 0);
    } else {
        hit.outcome = 0x11;
        level = 1;
        switch (mode) {
        case 0:
            kind = 2;
            break;
        case 1:
            kind = 4;
            level = 2;
            break;
        case 2:
            kind = 9;
            level = 3;
            break;
        case 3:
            hit.outcome = 0x12;
            kind = 0x802;
            break;
        default:
            return;
        }
        hit.kindWord = (hit.kindWord & 0xFF00) | kind;
        blockSubmitWithLevel(unit->motionActor, -value, 0, level);
    }
    func_002ACD50(1);
    hit.kindWord |= 0x400;
    monsQueueReaction(0, &hit);
}

s32 battleTurnEndUpdate(void) {
    BattleUnit *unit;
    BattleUnitCommand command;
    s32 value;

    unit = advanceBlockGet()->unk_28;
    if (unit != 0 && (calcStatRowMask(unit, 0) | calcStatRowMask(unit, 1)) != 0) {
        if (unitCommandQueueDone(unit) == 0) {
            return 0;
        }
        unitTurnEndDrains(unit, battleRecordBlockGet()->targets);
        value = calcStatGet(unit, 0, 0x1000);
        if (value >= 2) {
            unitTargetApplyPrimary(unit);
            ov02SetEventFlag(stringTableGet(value + 0x6A));
            unit->targetingFlags |= BATTLE_UNIT_COMMAND_ACTIVE;
            command.command = 0x19;
            command.code = 0x3C;
            unitCommandQueuePush(unit, &command);
            command.command = 9;
            unitCommandQueuePush(unit, &command);
        }
    }
    return 1;
}

int battleStatusQueueWait(void)
{
    BattleUnit **units;
    BattleUnit *battleUnit;
    int sideUnitCount;
    int i;

    sideUnitCount = unitTblGet(2, &units);
    for (i = 0; i < sideUnitCount; i++) {
        battleUnit = units[i];
        if (battleUnit != 0) {
            if (calcStatGet(battleUnit, 1, 1) != 0 || calcStatGet(battleUnit, 1, 2) != 0) {
                if (unitCommandQueueDone(battleUnit) == 0) {
                    return 0;
                }
            }
        }
    }
    battleUnitsApplyStatDelta();
    return 1;
}
