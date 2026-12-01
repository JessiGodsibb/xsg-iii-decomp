/*
 * OV02 original TU 49: 0x00a936b8..0x00a93ea0 (8 functions)
 */
#include "common.h"
#include "ov02/tu061.h"
#include "ov02/tu050.h"
#include "ov02/tu049.h"
#include "ov02/tu044.h"
#include "ov02/tu043.h"
#include "ov02/tu030.h"
#include "ov02/tu023.h"
#include "ov02/tu013.h"
#include "ov02/tu011.h"
#include "ov02/tu010.h"
#include "ov02/mons_slot.h"
#include "ov02/tu009.h"
#include "ov02/tu003.h"
#include "ov02/tu071.h"
#include "shared.h"
#include "ov02/tu060.h"

extern int gDropActionStep;

extern int gDropActionFrames;

void battleDropActionArm(Combatant *unit) {
    CombatSession *session;
    int *handle;
    int kind;

    session = battleRecordBlockGet();
    kind = unit->command->kind;
    gDropActionStep = 0;
    gDropActionFrames = 0;
    handle = (int *) &session->targets[0].unit;
    switch (kind) {
    case 2:
        if (unit->commandId == 0x40) {
            return battleDropRequestArm(*handle);
        }
        break;
    case 3:
        if (unit->commandId == 0x1A) {
            battleDropRequestArm(*handle);
        }
        break;
    }
}

void battleUnitResetCounters(XenoActor *battleUnit) {
    battleUnit->rsrc[11] = 0;
    battleUnit->rsrc[4] = 0;
    battleUnit->rsrc[9] = 0;
    battleUnit->rsrc[0] = 0;
    battleUnit->rsrc[1] = 0;
    battleUnit->rsrc[2] = 0;
}

extern s32 gDropFirstScratchpadCommand[];

extern s32 gDropSecondScratchpadCommand[];

void scratchpadSendCmd23Mode1(s32 *params);

void scratchpadSendCmd23Mode0(s32 *params);

s32 slotRecord2CountDiff(void);

void sefReleaseGroupMatches(XenoActor *actor, s32 group);

void unitSetDrawFlagTree(BattleUnit *battleUnit);

void XenoActorReleaseChild(XenoActor *actor, XenoActor *child);

int func_001B60B8(int mode);
s32 unitModelBind(BattleUnitSide *unit, s32 index);

void unitClearDrawFlagTree(BattleUnitSide *unit);

void unitSetChildFlags(BattleUnitSide *unit);

void battleActionBlockStart(CombatSession *session);

void func_0028DE30(void);

s32 monsActionReady(Combatant *attacker);

void sefReleaseUnflaggedRecords(void);

void XenoActorSetChannelValueB(XenoActor *actor, float value);

void XenoActorEnableChannelB(XenoActor *actor);

void XenoActorSetSelector(XenoActor *actor, s32 selector);

void battleUnitRefreshActionCode(BattleUnitSide *unit);

void unitRefreshPhase(BattleUnitSide *unit);

s32 unitIsActorDone(BattleUnitSide *unit);

s32 battleDropActionUpdate(Combatant *attacker)
{
    BattleUnitCommand arguments;
    CombatSession *session;
    CombatTarget *target;
    XenoActor *actor;
    s32 i;

    session = battleRecordBlockGet();
    target = &session->targets[0];
    switch (attacker->command->kind) {
    case 2:
        switch (attacker->commandId) {
        case 0x3E:
        case 0x3F:
            if (gDropActionStep == 0) {
                if (monsActorHasSefFlagOne(attacker, target) != 0) {
                    battleUnitRollFirstDrop((BattleUnit *) target->unit, (attacker->commandId == 0x3E) ? 0x32 : 0x4B);
                    gDropActionStep++;
                }
            } else {
                if (battleDropMessageDone() != 0) {
                    ov02ResetEventFlagsNow();
                    return 1;
                }
            }
            break;
        case 0x41:
        case 0x42:
        case 0x43:
        case 0x44:
            switch (gDropActionStep) {
            case 0:
                if (gDropActionFrames >= 0x10) {
                    gDropActionStep++;
                }
                gDropActionFrames++;
                break;
            case 1:
                scratchpadSendCmd23Mode1(gDropFirstScratchpadCommand);
                gDropActionStep++;
                break;
            case 3:
                attacker->unit->targetingFlags |= 0x1000;
                sefReleaseGroupMatches((XenoActor *) attacker->unit->motionActor, 0x136012);
                unitSendAttackSefs(attacker->unit);
                unitSetDrawFlagTree((BattleUnit *) attacker->unit);
                attacker->unit->motionActor->resetFlags |= 0x2000;
                for (i = 0; i < 4; i++) {
                    if (attacker->unit->children[i] != 0) {
                        XenoActorReleaseChild((XenoActor *) attacker->unit->motionActor, (XenoActor *) attacker->unit->children[i]);
                    }
                }
                battleUnitResetCounters((XenoActor *) attacker->unit->motionActor);
                actionDispatchDefault(statCodeFromIndex(attacker->commandId), attacker->unit->stats->targetId);
                gDropActionStep++;
                /* fall through */
            case 4:
                if (func_001B60B8(3) != 0) {
                    return 0;
                }
                gDropActionStep++;
                scratchpadSendCmd23Mode0(gDropFirstScratchpadCommand);
                /* fall through */
            case 5:
                unitModelBind(attacker->unit, statCodeFromIndex(attacker->commandId));
                actor = (XenoActor *) attacker->unit->motionActor;
                actor->resetFlags &= ~0x2000;
                actor->resetFlags |= 2;
                actor->drawFlags |= 0x80000000;
                unitClearDrawFlagTree(attacker->unit);
                unitSetChildFlags(attacker->unit);
                battleActionBlockStart(session);
                gDropActionStep++;
                /* fall through */
            case 6:
                func_0028DE30();
                monsApplyHits(attacker);
                if (monsActionReady(attacker) == 0) {
                    break;
                }
                gDropActionStep++;
                scratchpadSendCmd23Mode1(gDropSecondScratchpadCommand);
                return 0;
            case 2:
            case 7:
                if (slotRecord2CountDiff() > 0) {
                    return 0;
                }
                gDropActionStep++;
                break;
            case 8:
                sefReleaseUnflaggedRecords();
                unitSendAttackSefs(attacker->unit);
                unitSetDrawFlagTree((BattleUnit *) attacker->unit);
                attacker->unit->motionActor->resetFlags |= 0x2000;
                battleUnitResetCounters((XenoActor *) attacker->unit->motionActor);
                actionDispatchDefault(attacker->unit->stats->lookupKey, attacker->unit->stats->targetId);
                gDropActionStep++;
                /* fall through */
            case 9:
                if (func_001B60B8(3) != 0) {
                    return 0;
                }
                gDropActionStep++;
                scratchpadSendCmd23Mode0(gDropSecondScratchpadCommand);
                return 0;
            case 10:
                unitModelBind(attacker->unit, attacker->unit->stats->lookupKey);
                actor = (XenoActor *) attacker->unit->motionActor;
                actor->resetFlags &= ~0x2000;
                actor->resetFlags &= ~2;
                actor->drawFlags &= 0x7FFFFFFF;
                XenoActorSetChannelValueB(actor, 0.0f);
                XenoActorEnableChannelB(actor);
                XenoActorSetSelector(actor, 0);
                attacker->unit->targetingFlags &= ~0x1000;
                gDropActionStep++;
                break;
            case 11:
                battleUnitRefreshActionCode(attacker->unit);
                unitClearDrawFlagTree(attacker->unit);
                unitRefreshPhase(attacker->unit);
                return 1;
            }
            break;
        case 0x40:
            return battleDropRequestConsume();
        }
        break;
    case 3:
        if (attacker->commandId == 0x1A) {
            return battleDropRequestConsume();
        }
        break;
    case 1:
        switch (attacker->commandId) {
        case 0x26:
        case 0x27:
        case 0x28:
        case 0x29:
            if (unitIsActorDone(attacker->unit) != 0) {
                arguments.command = 0x17;
                unitCommandQueuePush((BattleUnit *) attacker->unit, &arguments);
                return 1;
            }
            break;
        }
        break;
    }
    return 0;
}

s32 seVoiceCursorSetEnable(s32);

void battleDropRequestArm(int handle) {
    seVoiceCursorSetEnable(1);
}

s32 battleDropRequestConsume(void) {
    if (!(dataVPadReadButtons(1) & 0x60)) {
        return 0;
    }
    seVoiceCursorSetEnable(0);
    return 1;
}

#define UNIT_FLAG_DROP_FIRST 0x20

char *stringTableGet(int textId);
void ov02SetEventFlag(char *text);
char *strcpy(char *destination, const char *source);
char *func_0030E3D0(char *destination, const char *source);
extern char battleDropMessage[];
extern int D_00AC34A0;

void battleUnitRollFirstDrop(BattleUnit *battleUnit, int percent)
{
    DropRecord *dropRecord;
    char *name;
    int category;
    int id;

    dropRecord = ov02DropRecordGet(battleUnit->lookupKeyRecord->lookupKey);
    category = dropRecord->firstCategory;
    id = dropRecord->firstId;
    if (category == 0 || (battleUnit->targetingFlags & UNIT_FLAG_DROP_FIRST) != 0) {
        category = 0;
    }
    if (category == 0) {
        strcpy(battleDropMessage, stringTableGet(39));
    } else if (battleRollPercent(percent) != 0) {
        battleUnit->targetingFlags |= UNIT_FLAG_DROP_FIRST;
        ov02AdjustRollUp(category, id);
        strcpy(battleDropMessage, stringTableGet(36));
        name = ov02EquipmentNameByKind(category, id);
        func_0030E3D0(battleDropMessage, name);
        func_0030E3D0(battleDropMessage, stringTableGet(37));
    } else {
        strcpy(battleDropMessage, stringTableGet(38));
    }
    ov02SetEventFlag(battleDropMessage);
    D_00AC34A0 = 0;
}

s32 battleDropMessageDone(void) {
    s32 pad;
    s32 count;

    pad = dataVPadReadButtons(1) & 0x60;
    count = ++D_00AC34A0;
    if (pad || count >= 0x3D) {
        return 1;
    }
    return 0;
}

void battleUnitSetActorFlag2000(BattleUnit *battleUnit, s32 actionSlot) {
    s32 actorFlags;
    struct XenoActor *actor;
    struct BattleStats *battleStats;

    unitSetDrawFlagTree(battleUnit);
    actor = battleUnit->motionActor;
    battleStats = battleUnit->stats;
    actorFlags = actor->resetFlags | 0x2000;
    actor->resetFlags = actorFlags;
    actionDispatchDefault(actionSlot, battleStats->targetId);
}
