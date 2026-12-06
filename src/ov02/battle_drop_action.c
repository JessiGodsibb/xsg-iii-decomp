/*
 * Battle drop actions: the item drop of a defeated unit, its drop message and the drop request
 * (battle overlay, original 0x00a936b8..0x00a93ea0).
 */
#include "common.h"
#include "main/tu007.h"
#include "ov02/unit_cmd.h"
#include "ov02/battle_stat_flags.h"
#include "ov02/battle_drop_action.h"
#include "ov02/mons_session.h"
#include "ov02/battle_model_load.h"
#include "ov02/battle_turn_order.h"
#include "ov02/scene_layout_text.h"
#include "ov02/battle_inventory.h"
#include "ov02/battle_sef.h"
#include "ov02/battle_text.h"
#include "ov02/mons_slot.h"
#include "ov02/battle_data_records.h"
#include "ov02/calc_hit.h"
#include "ov02/robo.h"
#include "shared.h"
#include "ov02/tu060.h"
#include "ov02/unit_motion.h"
#include "ov02/battle_action_state.h"

/* Frames that step 0 of the drop action counts before the drop sequence starts. */
#define DROP_ACTION_WAIT_FRAMES 0x10

/* Step counter of the drop action (gDropActionStep) and frames counted in step 0 (gDropActionFrames). */
static int gDropActionStep;

static int gDropActionFrames;

/* Arms the drop request for the command kinds that drop: 2 with command 0x40, 3 with command 0x1A. */
void battleDropActionArm(Combatant *combatant) {
    CombatSession *session;
    int *dropTargetHandle;
    int commandKind;

    session = battleRecordBlockGet();
    commandKind = combatant->command->kind;
    gDropActionStep = 0;
    gDropActionFrames = 0;
    dropTargetHandle = (int *) &session->targets[0].unit;
    switch (commandKind) {
    case 2:
        if (combatant->commandId == 0x40) {
            return battleDropRequestArm(*dropTargetHandle);
        }
        break;
    case 3:
        if (combatant->commandId == 0x1A) {
            battleDropRequestArm(*dropTargetHandle);
        }
        break;
    }
}

/* Clears the six resource counters of the actor that the drop action uses. */
void actorResourcesReset(XenoActor *actor) {
    actor->rsrc[11] = 0;
    actor->rsrc[4] = 0;
    actor->rsrc[9] = 0;
    actor->rsrc[0] = 0;
    actor->rsrc[1] = 0;
    actor->rsrc[2] = 0;
}

extern s32 gDropFirstScratchpadCommand[];

extern s32 gDropSecondScratchpadCommand[];

void scratchpadSendCmd23Mode1(s32 *params);

void scratchpadSendCmd23Mode0(s32 *params);

s32 slotRecord2CountDiff(void);

void sefReleaseGroupMatches(XenoActor *actor, s32 group);

void XenoActorReleaseChild(XenoActor *actor, XenoActor *child);

int xglCdReadQueuedCount(int mode);

void actorSuppressFogThisFrame(void);

void sefReleaseUnflaggedRecords(void);

void XenoActorSetChannelValueB(XenoActor *actor, float value);

void XenoActorEnableChannelB(XenoActor *actor);

void XenoActorSetSelector(XenoActor *actor, s32 selector);

/*
 * Runs one frame of the drop action of the attacker: step 0 waits for the drop message, the steps
 * 1-11 are the drop sequence (scratchpad commands, SEF release, unit model rebind).
 * Returns 1 when the action is over, 0 while it still runs.
 */
s32 battleDropActionUpdate(Combatant *attacker)
{
    BattleUnitCommand queuedCommand;
    CombatSession *session;
    CombatTarget *dropTarget;
    XenoActor *actor;
    s32 i;

    session = battleRecordBlockGet();
    dropTarget = &session->targets[0];
    switch (attacker->command->kind) {
    case 2:
        switch (attacker->commandId) {
        case 0x3E:
        case 0x3F:
            if (gDropActionStep == 0) {
                if (monsActorHasSefFlagOne(attacker, dropTarget) != 0) {
                    battleUnitRollFirstDrop(dropTarget->unit, (attacker->commandId == 0x3E) ? 0x32 : 0x4B);
                    gDropActionStep++;
                }
            } else {
                if (battleDropMessageDone() != 0) {
                    battleResetEventFlagsNow();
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
                if (gDropActionFrames >= DROP_ACTION_WAIT_FRAMES) {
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
                sefReleaseGroupMatches(attacker->unit->motionActor, (ROBO_EFFECT_CATEGORY << 12) | 0x12);
                unitSendAttackSefs(attacker->unit);
                unitSetDrawFlagTree(attacker->unit);
                attacker->unit->motionActor->resetFlags |= 0x2000;
                for (i = 0; i < 4; i++) {
                    if (attacker->unit->children[i] != 0) {
                        XenoActorReleaseChild(attacker->unit->motionActor, attacker->unit->children[i]);
                    }
                }
                actorResourcesReset(attacker->unit->motionActor);
                actionDispatchDefault(statCodeFromIndex(attacker->commandId), attacker->unit->stats->tblSlot);
                gDropActionStep++;
                /* fall through */
            case 4:
                if (xglCdReadQueuedCount(3) != 0) {
                    return 0;
                }
                gDropActionStep++;
                scratchpadSendCmd23Mode0(gDropFirstScratchpadCommand);
                /* fall through */
            case 5:
                unitModelBind(attacker->unit, statCodeFromIndex(attacker->commandId));
                actor = attacker->unit->motionActor;
                actor->resetFlags &= ~0x2000;
                actor->resetFlags |= 2;
                actor->drawFlags |= 0x80000000;
                unitClearDrawFlagTree(attacker->unit);
                unitSetChildFlags(attacker->unit);
                battleActionBlockStart(session);
                gDropActionStep++;
                /* fall through */
            case 6:
                actorSuppressFogThisFrame();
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
                unitSetDrawFlagTree(attacker->unit);
                attacker->unit->motionActor->resetFlags |= 0x2000;
                actorResourcesReset(attacker->unit->motionActor);
                actionDispatchDefault(attacker->unit->stats->lookupKey, attacker->unit->stats->tblSlot);
                gDropActionStep++;
                /* fall through */
            case 9:
                if (xglCdReadQueuedCount(3) != 0) {
                    return 0;
                }
                gDropActionStep++;
                scratchpadSendCmd23Mode0(gDropSecondScratchpadCommand);
                return 0;
            case 10:
                unitModelBind(attacker->unit, attacker->unit->stats->lookupKey);
                actor = attacker->unit->motionActor;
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
                queuedCommand.command = 0x17;
                unitCommandQueuePush(attacker->unit, &queuedCommand);
                return 1;
            }
            break;
        }
        break;
    }
    return 0;
}

s32 seVoiceCursorSetEnable(s32);

/* Turns the voice cursor on for the drop request. The handle is not used. */
void battleDropRequestArm(int dropTargetHandle) {
    seVoiceCursorSetEnable(1);
}

/* Waits for a confirm button; turns the voice cursor off and returns 1 when one is pressed. */
s32 battleDropRequestConsume(void) {
    if (!(dataVPadReadButtons(1) & (PAD_CIRCLE | PAD_CROSS))) {
        return 0;
    }
    seVoiceCursorSetEnable(0);
    return 1;
}

/* BattleUnit.targetingFlags bit: the first drop of the unit has already been rolled. */
#define UNIT_FLAG_DROP_FIRST 0x20

char *strcpy(char *destination, const char *source);
char *strcat(char *destination, const char *source);
static char battleDropMessage[128];
static int gDropMessageFrames;

/*
 * Rolls the first drop of the unit: the record of the enemy picks an item (category and id) that is added to
 * the inventory when the roll of percent succeeds, then the drop message is shown.
 */
void battleUnitRollFirstDrop(BattleUnit *battleUnit, int percent)
{
    DropRecord *dropRecord;
    char *recordName;
    int category;
    int itemId;

    dropRecord = battleDropRecordGet(battleUnit->stats->lookupKey);
    category = dropRecord->firstCategory;
    itemId = dropRecord->firstId;
    if (category == 0 || (battleUnit->targetingFlags & UNIT_FLAG_DROP_FIRST) != 0) {
        category = 0;
    }
    if (category == 0) {
        strcpy(battleDropMessage, stringTableGet(39));
    } else if (battleRollPercent(percent) != 0) {
        battleUnit->targetingFlags |= UNIT_FLAG_DROP_FIRST;
        battleInventoryAddOne(category, itemId);
        strcpy(battleDropMessage, stringTableGet(36));
        recordName = battleRecordNameByKind(category, itemId);
        strcat(battleDropMessage, recordName);
        strcat(battleDropMessage, stringTableGet(37));
    } else {
        strcpy(battleDropMessage, stringTableGet(38));
    }
    battleSetEventFlag(battleDropMessage);
    gDropMessageFrames = 0;
}

/* Frame counter of the drop message: done when a confirm button is pressed or after 0x3D calls. */
s32 battleDropMessageDone(void) {
    s32 buttons;
    s32 frames;

    buttons = dataVPadReadButtons(1) & (PAD_CIRCLE | PAD_CROSS);
    frames = ++gDropMessageFrames;
    if (buttons || frames >= 0x3D) {
        return 1;
    }
    return 0;
}

/* Sets the 0x2000 reset flag of the motion actor and dispatches the action of the unit. */
void battleUnitSetResetFlagAndDispatch(BattleUnit *battleUnit, s32 actionSlot) {
    s32 actorResetFlags;
    struct XenoActor *actor;
    struct BattleStats *battleStats;

    unitSetDrawFlagTree(battleUnit);
    actor = battleUnit->motionActor;
    battleStats = battleUnit->stats;
    actorResetFlags = actor->resetFlags | 0x2000;
    actor->resetFlags = actorResetFlags;
    actionDispatchDefault(actionSlot, battleStats->tblSlot);
}

/* .data: the scratchpad command words of the drop sequence (gDropFirstScratchpadCommand, gDropSecondScratchpadCommand). */
s32 gDropFirstScratchpadCommand[6] = {
    6, 0, 0, 0, 128, 0
};
s32 gDropSecondScratchpadCommand[6] = {
    4, 0, 0, 0, 128, 0
};

/* .bss: the uninitialized data of this file, in address order. */
static int gDropActionStep;
static int gDropActionFrames;
static char battleDropMessage[128];
static int gDropMessageFrames;
