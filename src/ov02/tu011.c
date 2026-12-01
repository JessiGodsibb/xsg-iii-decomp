/*
 * OV02 original TU 11: 0x00a852d8..0x00a859a0 (12 functions)
 */
#include "common.h"
#include "main/tu118.h"
#include "main/battle_shared.h"
#include "ov02/tu071.h"
#include "ov02/tu047.h"
#include "ov02/tu011.h"
#include "ov02/tu003.h"
#include "shared.h"

struct XenoActor;

void battleNoOpCallback(void) {

}

s32 commandSefBaseGet(BattleUnit *battleUnit, CombatCommand *command) {
    BattleStats *stats;
    s32 value;

    value = 0;
    switch (command->kind) {
    case 2:
        break;
    case 3:
        value = 0xC8;
        break;
    case 4:
        stats = battleUnit->stats;
        if (stats->lookupKey < BATTLE_UNIT_COUNT) {
            value = stats->sequenceIndex + 0x32;
        } else {
            value = stats->sequenceIndex + 0x64;
        }
        break;
    default:
        value = battleUnit->stats->sequenceIndex;
        break;
    }
    return value;
}

s32 battleAttackCodeFromFlags(s32 attackFlags) {
    s32 attackCode;

    attackCode = 0xF;
    if (!(attackFlags & 2)) {
        attackCode = 0x10;
        if (!(attackFlags & 4)) {
            attackCode = 0x11;
            if (!(attackFlags & 8)) {
                attackCode = !(attackFlags & 0x10) ? 0 : 0x12;
            }
        }
    }
    return attackCode;
}

void sefObjectSetStateIdle(SefSpawnRequest *request);

s32 sefSpawnEffectFromRequest(SefSpawnRequest *request);

/* The actors are stored as pointers here: with the int members the stores of combatSessionSpawnSef and unitSpawnSef move. */
#define REQUEST_ACTOR(member) (*(struct XenoActor **) &request.member)

void combatSessionSpawnSef(CombatSession *session)
{
    SefSpawnRequest request;
    Combatant *attacker = &session->attackers[0];
    CombatCommand *command;
    BattleUnit *unit;
    s32 code;
    s32 event;
    s32 i;

    command = attacker->command;
    code = commandSefBaseGet(attacker->unit, command);
    event = command->eventId;
    if (event == 0) {
        return;
    }
    sefObjectSetStateIdle(&request);
    unit = attacker->unit;
    REQUEST_ACTOR(actor) = unit->motionActor;
    request.unk_18 = unit->stats->motionFlags & 0x300;
    REQUEST_ACTOR(children[0]) = unit->children[0];
    request.groupId = (code << 12) | event;
    session->unk_428 = (code << 12) | event;
    REQUEST_ACTOR(children[1]) = unit->children[1];
    REQUEST_ACTOR(children[2]) = unit->children[3];
    for (i = 0; i < session->targetCount; i++) {
        CombatTarget *target = &session->targets[i];
        BattleUnit *targetUnit = target->unit;
        u16 kind = target->kindWord;

        request.unk_3A = kind;
        request.spawnCounter = targetUnit->stats->percent;
        REQUEST_ACTOR(target) = targetUnit->motionActor;
        request.unk_1C = targetUnit->stats->motionFlags & 0x300;
        request.unk_20 = targetUnit->stats->lookupKey;
        if ((kind & 0xFF) == 1) {
            request.unk_3C &= 0xF000;
            request.unk_3C |= command->element;
        }
        sefSpawnEffectFromRequest(&request);
    }
}

void unitSpawnSef(BattleUnit *battleUnit, s32 category, s32 event) {
    SefSpawnRequest request;

    sefObjectSetStateIdle(&request);
    request.groupId = (category << 12) | event;
    REQUEST_ACTOR(actor) = battleUnit->motionActor;
    REQUEST_ACTOR(target) = battleUnit->motionActor;
    REQUEST_ACTOR(children[0]) = battleUnit->children[0];
    REQUEST_ACTOR(children[1]) = battleUnit->children[1];
    REQUEST_ACTOR(children[2]) = battleUnit->children[3];
    sefSpawnEffectFromRequest(&request);
}

s32 sefReleaseGroupMatches(struct XenoActor *, s32);

void unitReleaseSef(BattleUnit *battleUnit, s32 category, s32 event) {
    sefReleaseGroupMatches(battleUnit->motionActor, (category << 0xC) | event);
}

extern s32 D_00AB7950[];

s32 statSefIndexOf(s32 arg0) {
    s32 i;

    for (i = 0; i < 0xC; i++) {
        if (D_00AB7950[i] == arg0) {
            return i;
        }
    }
    return -1;
}

s32 battleWordTableGet(s32 battleWordIndex) {
    return D_00AB7950[battleWordIndex];
}

extern s32 gStatSefCounts[];

extern s32 gStatBadSefCodes[];

extern s32 gStatGoodSefCodes[];

void *memset(void *destination, int value, unsigned int count);

s32 sefGroupHasMatch(struct XenoActor *, s32);

void unitUpdateStatSefs(BattleUnit *battleUnit)
{
    s32 i;
    s32 index;
    s32 event;

    memset(gStatSefCounts, 0, 0x30);
    for (i = 0; i < 0x20; i++) {
        if (battleUnit->stats->byBit[0][i] != 0) {
            if (gStatBadSefCodes[i] != 0) {
                index = statSefIndexOf(gStatBadSefCodes[i]);
                if (index >= 0) {
                    gStatSefCounts[index]++;
                }
            }
        }
    }
    for (i = 0; i < 0x20; i++) {
        if (battleUnit->stats->byBit[1][i] != 0) {
            if (gStatGoodSefCodes[i] != 0) {
                index = statSefIndexOf(gStatGoodSefCodes[i]);
                if (index >= 0) {
                    gStatSefCounts[index]++;
                }
            }
        }
    }
    for (i = 0; i < 0xC; i++) {
        event = battleWordTableGet(i);
        if (gStatSefCounts[i] > 0) {
            if (sefGroupHasMatch(battleUnit->motionActor, (ROBO_EFFECT_CATEGORY << 12) | event) == 0) {
                unitSpawnSef(battleUnit, ROBO_EFFECT_CATEGORY, event);
            }
        } else {
            if (sefGroupHasMatch(battleUnit->motionActor, (ROBO_EFFECT_CATEGORY << 12) | event) != 0) {
                unitReleaseSef(battleUnit, ROBO_EFFECT_CATEGORY, event);
            }
        }
    }
}

void battleUnitRefreshActionCode(BattleUnit *battleUnit) {
    s32 actionFlags;
    s32 actionCode;

    unitSpawnSef(battleUnit, battleUnit->stats->sequenceIndex, 8);
    if (unitPoolBonusGet(battleUnit, 3, 1, &actionFlags) != 0) {
        actionCode = battleAttackCodeFromFlags(actionFlags);
        if (actionCode != 0) {
            unitSpawnSef(battleUnit, battleUnit->stats->sequenceIndex, actionCode);
        }
    }
}

void unitSendAttackSefs(BattleUnit *battleUnit) {
    s32 actionFlags;
    s32 actionCode;
    s32 i;

    unitReleaseSef(battleUnit, battleUnit->stats->sequenceIndex, 8);
    if (unitPoolBonusGet(battleUnit, 3, 1, &actionFlags) != 0) {
        actionCode = battleAttackCodeFromFlags(actionFlags);
        if (actionCode != 0) {
            unitReleaseSef(battleUnit, battleUnit->stats->sequenceIndex, actionCode);
        }
    }
    i = 0;
    do {
        unitReleaseSef(battleUnit, ROBO_EFFECT_CATEGORY, battleWordTableGet(i));
        i++;
    } while (i < 12);
}

void sefRunGroupEffectFrames(struct XenoActor *actor, s32 groupKey, float frames, float frameStep);

void unitRestartAttackSefs(BattleUnit *battleUnit) {
    s32 actionFlags;
    s32 actionCode;

    unitReleaseSef(battleUnit, battleUnit->stats->sequenceIndex, 8);
    unitSpawnSef(battleUnit, battleUnit->stats->sequenceIndex, 8);
    sefRunGroupEffectFrames(battleUnit->motionActor,
        (battleUnit->stats->sequenceIndex << 12) | 8, 120.0f, 20.0f);

    if (unitPoolBonusGet(battleUnit, 3, 1, &actionFlags) != 0) {
        actionCode = battleAttackCodeFromFlags(actionFlags);
        if (actionCode != 0) {
            actionCode |= battleUnit->stats->sequenceIndex << 12;
            unitReleaseSef(battleUnit, battleUnit->stats->sequenceIndex, actionCode);
            unitSpawnSef(battleUnit, battleUnit->stats->sequenceIndex, actionCode);
            sefRunGroupEffectFrames(battleUnit->motionActor,
                (battleUnit->stats->sequenceIndex << 12) | actionCode, 120.0f, 20.0f);
        }
    }
}
