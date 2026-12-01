/*
 * OV02 original TU 11: 0x00a852d8..0x00a859a0 (12 functions)
 */
#include "common.h"
#include "ov02/tu047.h"
#include "ov02/tu011.h"
#include "ov02/tu003.h"
#include "shared.h"

struct XenoActor;

void battleNoOpCallback(void) {

}

/* The record whose handler-kind byte at +7 selects the action code. */
struct HandlerKindRecord {
    unsigned char unmodeled_00[7];
    s8 handlerKind;                       /* +0x07 */
};

s32 commandSefBaseGet(BattleUnitSide *battleUnit, struct HandlerKindRecord *link) {
    BattleStats *stats;
    s32 value;

    value = 0;
    switch (link->handlerKind) {
    case 2:
        break;
    case 3:
        value = 0xC8;
        break;
    case 4:
        stats = battleUnit->stats;
        if (stats->lookupKey < 0x12) {
            value = stats->actionKind + 0x32;
        } else {
            value = stats->actionKind + 0x64;
        }
        break;
    default:
        value = battleUnit->stats->actionKind;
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

typedef struct SpawnEffectRequest {
    struct XenoActor *unk_00;
    struct XenoActor *unk_04;
    struct XenoActor *unk_08;
    struct XenoActor *unk_0C;
    struct XenoActor *unk_10;
    s32 unk_14;
    s32 unk_18;
    s32 unk_1C;
    s32 unk_20;
    s32 unk_24[2];
    s32 unk_2C;
    s32 unk_30[2];
    u16 unk_38;
    u16 unk_3A;
    u16 unk_3C;
    u16 unk_3E;
    s32 unk_40[16];
} SpawnEffectRequest;

void sefObjectSetStateIdle(SpawnEffectRequest *request);

s32 sefSpawnEffectFromRequest(SpawnEffectRequest *request);

void combatSessionSpawnSef(CombatSession *session)
{
    SpawnEffectRequest request;
    Combatant *attacker = &session->attackers[0];
    CombatCommand *command;
    BattleUnitSide *unit;
    s32 code;
    s32 event;
    s32 i;

    command = attacker->command;
    code = commandSefBaseGet(attacker->unit, (struct HandlerKindRecord *) command);
    event = command->eventId;
    if (event == 0) {
        return;
    }
    sefObjectSetStateIdle(&request);
    unit = attacker->unit;
    request.unk_00 = unit->motionActor;
    request.unk_18 = unit->stats->motionFlags & 0x300;
    request.unk_08 = unit->children[0];
    request.unk_2C = (code << 12) | event;
    session->unk_428 = (code << 12) | event;
    request.unk_0C = unit->children[1];
    request.unk_10 = unit->children[3];
    for (i = 0; i < session->targetCount; i++) {
        CombatTarget *target = &session->targets[i];
        BattleUnitSide *targetUnit = target->unit;
        u16 kind = target->kindWord;

        request.unk_3A = kind;
        request.unk_38 = targetUnit->stats->percent;
        request.unk_04 = targetUnit->motionActor;
        request.unk_1C = targetUnit->stats->motionFlags & 0x300;
        request.unk_20 = targetUnit->stats->lookupKey;
        if ((kind & 0xFF) == 1) {
            request.unk_3C &= 0xF000;
            request.unk_3C |= command->element;
        }
        sefSpawnEffectFromRequest(&request);
    }
}

void unitSpawnSef(BattleUnitSide *battleUnit, s32 category, s32 event) {
    SpawnEffectRequest request;

    sefObjectSetStateIdle(&request);
    request.unk_2C = (category << 12) | event;
    request.unk_00 = battleUnit->motionActor;
    request.unk_04 = battleUnit->motionActor;
    request.unk_08 = battleUnit->children[0];
    request.unk_0C = battleUnit->children[1];
    request.unk_10 = battleUnit->children[3];
    sefSpawnEffectFromRequest(&request);
}

s32 sefReleaseGroupMatches(struct XenoActor *, s32);

void battleUnitSendSlotValue(BattleUnitSide *battleUnit, s32 category, s32 event) {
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

void *memset(void *, int, unsigned int);

s32 sefGroupHasMatch(struct XenoActor *, s32);

void unitUpdateStatSefs(BattleUnitSide *battleUnit)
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
            if (sefGroupHasMatch(battleUnit->motionActor, (0x136 << 12) | event) == 0) {
                unitSpawnSef(battleUnit, 0x136, event);
            }
        } else {
            if (sefGroupHasMatch(battleUnit->motionActor, (0x136 << 12) | event) != 0) {
                battleUnitSendSlotValue(battleUnit, 0x136, event);
            }
        }
    }
}

void battleUnitRefreshActionCode(BattleUnitSide *battleUnit) {
    s32 actionFlags;
    s32 actionCode;

    unitSpawnSef(battleUnit, battleUnit->stats->actionKind, 8);
    if (unitPoolBonusGet(battleUnit, 3, 1, &actionFlags) != 0) {
        actionCode = battleAttackCodeFromFlags(actionFlags);
        if (actionCode != 0) {
            unitSpawnSef(battleUnit, battleUnit->stats->actionKind, actionCode);
        }
    }
}

void unitSendAttackSefs(BattleUnitSide *battleUnit) {
    s32 actionFlags;
    s32 actionCode;
    s32 i;

    battleUnitSendSlotValue(battleUnit, battleUnit->stats->actionKind, 8);
    if (unitPoolBonusGet(battleUnit, 3, 1, &actionFlags) != 0) {
        actionCode = battleAttackCodeFromFlags(actionFlags);
        if (actionCode != 0) {
            battleUnitSendSlotValue(battleUnit, battleUnit->stats->actionKind, actionCode);
        }
    }
    i = 0;
    do {
        battleUnitSendSlotValue(battleUnit, 0x136, battleWordTableGet(i));
        i++;
    } while (i < 12);
}

void sefRunGroupEffectFrames(struct XenoActor *actor, s32 groupKey, float frames, float frameStep);

void unitRestartAttackSefs(BattleUnitSide *battleUnit) {
    s32 actionFlags;
    s32 actionCode;

    battleUnitSendSlotValue(battleUnit, battleUnit->stats->actionKind, 8);
    unitSpawnSef(battleUnit, battleUnit->stats->actionKind, 8);
    sefRunGroupEffectFrames(battleUnit->motionActor,
        (battleUnit->stats->actionKind << 12) | 8, 120.0f, 20.0f);

    if (unitPoolBonusGet(battleUnit, 3, 1, &actionFlags) != 0) {
        actionCode = battleAttackCodeFromFlags(actionFlags);
        if (actionCode != 0) {
            actionCode |= battleUnit->stats->actionKind << 12;
            battleUnitSendSlotValue(battleUnit, battleUnit->stats->actionKind, actionCode);
            unitSpawnSef(battleUnit, battleUnit->stats->actionKind, actionCode);
            sefRunGroupEffectFrames(battleUnit->motionActor,
                (battleUnit->stats->actionKind << 12) | actionCode, 120.0f, 20.0f);
        }
    }
}
