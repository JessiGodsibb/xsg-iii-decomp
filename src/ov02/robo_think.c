/*
 * Original TU 94: 0x00ab3200..0x00ab4ab8 (29 functions)
 */
#include "common.h"
#include "ov02/robo.h"
#include "ov02/battle_data_records.h"
#include "ov02/battle_inventory.h"
#include "ov02/battle_stat_flags.h"
#include "ov02/command_usable.h"
#include "main/assert_fail.h"
#include "ov02/kmisc.h"
#include "ov02/robo_battle.h"
#include "ov02/robo_cmd.h"
#include "main/find_native_method.h"

typedef int s32;
typedef unsigned char u8;
typedef float f32;
typedef unsigned int u32;
typedef short s16;

/* The hp percent scale: hp * 100 / maxHp (the hit threshold uses 100 - percent as the rest). */
#define ROBO_HP_PERCENT_FULL 0x64

typedef struct RoboThinkRow {
    s32 unk_00[5];
    f32 unk_14[6];
    s32 unk_2C[5];
    s32 unk_40[5];
} RoboThinkRow;

s32 func_00AAB628();
s32 func_00AB2000();
s32 func_00AB2A18();
s32 func_00AB2078();
s32 func_00AB2148();
s32 func_00AB2370();
s32 func_00AB2450();
s32 func_00AB2B60();
s32 func_00AB2BF0();
s32 func_00AB2E90();
s32 func_00AB2FC0();
s32 roboVmObjectSetValue();
s32 roboVmObjectReset();
s32 roboVmUnitStoreResult();
s32 roboWaitMovieScript();
s32 roboVmDispatchFourArgs();
s32 roboVmDispatchKeyed();
s32 msgPutWait();
s32 roboVmUnitGetValue();
s32 roboVmUnitAddFlags();
s32 roboVmStartEntry();
s32 roboVmSeVoiceStart();
s32 roboWaitSeVoiceEnabled();
s32 roboVmSeVoiceStop();
s32 roboUnitSetValue();
s32 roboSavedThreadSlotGet();
s32 roboSeVoiceCurrentClear();
s32 roboSetAngles();
s32 roboVmSelectOrderUnit();
s32 roboUnitIsActive();
s32 roboUnitSetRatio();
s32 sbNativeOwnerAdd(const char *, SbNativeMethod *);
extern SbNativeMethod gRoboNativeMethods[];

const char gRoboMethodNameDamageKind[16] = "damageKind";
const char gRoboMethodNameSetAlpha[16] = "setAlpha";
const char gRoboMethodNameIsManual[16] = "isManual";
const char gRoboMethodNameSpecialFlag[16] = "specialFlag";
const char gRoboMethodNameMapRotXY[16] = "mapRotXY";
const char gRoboMethodNameHideCursor[16] = "hideCursor";
const char gRoboMethodNameShowCursor[16] = "showCursor";
const char gRoboMethodNameTutorial[16] = "tutorial";
const char gRoboMethodNameMenuCtrl[16] = "menuCtrl";
const char gRoboMethodNameCheckLeader[16] = "checkLeader";
const char gRoboMethodNameMsgClose[16] = "msgClose";
const char gRoboMethodNameMsgWait[8] = "msgWait";
const char gRoboMethodNameMsgOpen[8] = "msgOpen";
const char gRoboMethodNameDispSkillName[16] = "dispSkillName";
const char gRoboMethodNameFlagOn[8] = "flagOn";
const char gRoboMethodNameCheckSpecial[16] = "checkSpecial";
const char gRoboMethodNameCheckAnima[16] = "checkAnima";
const char gRoboMethodNameGetInstance[16] = "getInstance";
const char gRoboMethodNameSearch[8] = "search";
const char gRoboMethodNameSearchBIC[16] = "searchBIC";
const char gRoboMethodNameKaoWait[8] = "kaoWait";
const char gRoboMethodNameKaoOpen2[16] = "kaoOpen2";
const char gRoboMethodNameKaoOpen[8] = "kaoOpen";
const char gRoboMethodNameEventEnd[16] = "eventEnd";
const char gRoboMethodNameEventStart[16] = "eventStart";
const char gRoboMethodNameAddAnimaPoint[16] = "addAnimaPoint";
const char gRoboMethodNameSetTargetBIC[16] = "setTargetBIC";
const char gRoboMethodNameSetTarget[16] = "setTarget";
const char gRoboMethodNameDispTecList[16] = "dispTecList";
const char gRoboMethodNameTerminateCmd[16] = "terminateCmd";
const char gRoboMethodNameAddCmd[8] = "addCmd";

/* Initializes the robo state table. */
void roboStateTableInit(void) {
    func_00AAB628();
}

/* Registers the robo native owner. */
void sbRegisterNativeOwner(void) {
    sbNativeOwnerAdd("robo", gRoboNativeMethods);
}

const char gRoboConsoleColorOn[16] = "\x1b" "[1;37m\x1b" "[42m";
const char gRoboLineFormat[8] = "%s\n";
const char gRoboConsoleColorOff[16] = "\x1b" "[40m\x1b" "[m";
const s32 gRoboStateClassA[10] = { 0, 0, 0, 0, 0, 0, 0, 2, 2, 2 };
const s32 gRoboStateClassB[10] = { 0, 0, 2, 2, 2, 1, 1, 2, 2, 2 };
const RoboThinkRow gRoboThinkWeightRows[4] = {
    { { 1, 1, 20, 0, 0 }, { 30.0f, 20.0f, 60.0f, 60.0f, 100.0f, 100.0f }, { 3, 3, 3, 3, 3 }, { 1, 1, 4, 2, 2 } },
    { { 1, 0, 0, 0, 0 }, { 30.0f, 0.0f, 60.0f, 40.0f, 100.0f, 80.0f }, { 3, 3, 3, 3, 3 }, { 3, 3, 3, 2, 2 } },
    { { 0, 1, 60, 0, 0 }, { 30.0f, 30.0f, 60.0f, 75.0f, 100.0f, 100.0f }, { 3, 3, 3, 3, 4 }, { 4, 4, 2, 2, 2 } },
    { { 1, 1, 0, 0, 0 }, { 30.0f, 20.0f, 60.0f, 75.0f, 100.0f, 100.0f }, { 2, 2, 2, 2, 2 }, { 2, 2, 2, 2, 2 } },
};

const s32 gRoboStatIds[6] = { 8, 16, 32, 64, 128, 256 };
const s32 gRoboOwnedStatIdsC[4] = { 21, 22, 23, 24 };
const s32 gRoboOwnedStatIdsD[4] = { 22, 24, 21, 23 };
const s32 gRoboOwnedStatIdsA[2] = { 23, 24 };
const s32 gRoboOwnedStatIdsB[2] = { 24, 23 };
const s32 gRoboOwnedStatIdsE[2] = { 25, 0 };
const char gRoboDebugVarNameRobo[8] = "pRobo";
const char gRoboThinkSourceFile[24] = "robo_think.euc.c";
const char gRoboDebugVarNameThinkData[16] = "pThinkData";
/* JP: pThinkData取得に失敗 %s
 * EN: Failed to get pThinkData %s */
const char gRoboDebugFailThinkData[24] = "pThinkData\xbc" "\xe8" "\xc6" "\xc0" "\xa4" "\xcb" "\xbc" "\xba" "\xc7" "\xd4" " %s";
const char gRoboThinkDataFormat[16] = "thinkData:0x%X";
const char gRoboAssertCmdNotEmpty[24] = "!RoboCmdIsEmpty(pRobo)";
/* JP: BIC:%s 何も出来ないのはおかしいぞ
 * EN: BIC:%s Nothing can be done here, that is odd */
const char gRoboBicNoActionMessage[40] = "BIC:%s \xb2" "\xbf" "\xa4" "\xe2" "\xbd" "\xd0" "\xcd" "\xe8" "\xa4" "\xca" "\xa4" "\xa4" "\xa4" "\xce" "\xa4" "\xcf" "\xa4" "\xaa" "\xa4" "\xab" "\xa4" "\xb7" "\xa4" "\xa4" "\xa4" "\xbe" "";
const char gRoboAssertListCount[24] = "nCount < nListSize";
/* JP: アニマを使うまでもない target:%d my:%d diff:%d
 * EN: Not worth using anima: target:%d my:%d diff:%d */
const char gRoboAnimaSkipMessage[48] = "\xa5" "\xa2" "\xa5" "\xcb" "\xa5" "\xde" "\xa4" "\xf2" "\xbb" "\xc8" "\xa4" "\xa6" "\xa4" "\xde" "\xa4" "\xc7" "\xa4" "\xe2" "\xa4" "\xca" "\xa4" "\xa4" " target:%d my:%d diff:%d";
const char gRoboCmdDebugFormat[32] = "cmd:%d %s cost:%d/%d rnd:%d";
const s32 gRoboAttackPercentTable[12] = { 50, 80, 100, 80, 100, 0, 60, 95, 100, 85, 100, 0 };
const char gRoboAssertAttackPerCount[32] = "nFlag < NUM_OF(s_aAttackPer)";
const char gRoboTargetDebugFormat[24] = "%s t[%d] %d,%d,%d";

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB3240);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB32C0);

/* Does nothing. */
void roboNoOp(void) {

}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB34E8);

s32 func_00AB34E8();

/* Starts a command with the flag set. */
s32 roboStartCommandFlagged(s32 actorId, s32 targetId, s32 commandValue) {
    return func_00AB34E8(actorId, 1, targetId, commandValue);
}

/* Starts a command with the flag clear. */
s32 roboStartCommandPlain(s32 actorId, s32 targetId, s32 commandValue) {
    return func_00AB34E8(actorId, 0, targetId, commandValue);
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB3618);

/* The hp of the left unit minus the hp of the right unit (a side without stats counts as 0 hp). */
s32 roboPairStatDelta(s32 *leftId, s32 *rightId) {
    BattleActor *leftUnit;
    BattleActor *rightUnit;
    BattleUnitSide *rightSide;
    BattleUnitSide *leftSide;
    BattleStats *leftStats;
    BattleStats *rightStats;

    leftUnit = roboBattleUnitGet(*leftId, gRoboThinkSourceFile, 0x15B);
    rightUnit = roboBattleUnitGet(*rightId, gRoboThinkSourceFile, 0x15C);
    rightStats = 0;
    leftSide = leftUnit->battleUnit;
    leftStats = 0;
    if (leftSide != 0) {
        leftStats = leftSide->stats;
    }
    rightSide = rightUnit->battleUnit;
    if (rightSide != 0) {
        rightStats = rightSide->stats;
    }
    return leftStats->hp - rightStats->hp;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB3780);

/* The combat command of statId when the unit can use that stat and the item count is positive, else 0. */
CombatCommand *roboUnitOwnedStat(BattleActor *roboActor, s32 statId) {
    s32 isUsable;
    CombatCommand *ownedStat;

    isUsable = unitStatUsable(roboActor->battleUnit, statId);
    ownedStat = battleSlotGet(statId);
    if ((isUsable != 0) && (battleItemCountGet(statId) > 0)) {
        return ownedStat;
    }
    return 0;
}

/* The OR of the stat ids (gRoboStatIds, six of them) that the unit's calcStatGet reports as set. */
s32 roboUnitOwnedStatMask(BattleActor *roboActor) {
    s32 statIdIndex;
    s32 ownedStatMask;
    const s32 *statIdCursor;

    statIdCursor = gRoboStatIds;
    ownedStatMask = 0;
    for (statIdIndex = 0; statIdIndex < 6; statIdIndex++) {
        if (calcStatGet(roboActor->battleUnit, 0, *statIdCursor) != 0) {
            ownedStatMask |= *statIdCursor;
        }
        statIdCursor += 1;
    }
    return ownedStatMask;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB3948);

s32 func_00AB3A30();
s32 func_00AB3CC8();

/* Starts the action for actorId: modes 0 and 1 through func_00AB3A30, any other mode through func_00AB3CC8. */
void roboStartModeAction(s32 actorId, s32 actionMode) {
    if (actionMode == 0) {
        func_00AB3A30(actorId, actionMode);
        return;
    }
    if (actionMode == 1) {
        func_00AB3A30(actorId, actionMode);
        return;
    }
    func_00AB3CC8(actorId);
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB3A30);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB3BE0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB3CC8);


/* Interpolates the hit threshold for the unit's hp percent (hp * 100 / maxHp) and writes the threshold
 * and the percent through the out parameters; a failed interpolation reports a message instead. */
void roboUnitCalcHitThreshold(BattleActor *roboActor, const ScalarKey *keys, s32 keyCount, s32 *thresholdOut,
                              s32 *percentOut) {
    f32 hitThreshold;
    BattleStats *ownerStats;
    BattleStats *ownerBase;
    s32 percent;
    s32 divisor;
    s32 scaledTotal;
    s32 hitThresholdInt;
    BattleUnitSide *owner;

    ownerStats = 0;
    owner = roboActor->battleUnit;
    if (owner != 0) {
        ownerStats = owner->stats;
    }
    ownerBase = 0;
    scaledTotal = ownerStats->hp * ROBO_HP_PERCENT_FULL;
    if (owner != 0) {
        ownerBase = owner->stats;
    }
    divisor = ownerBase->maxHp;
    percent = scaledTotal / divisor;
    if (scalarKeysInterpolate(keys, keyCount, &hitThreshold, (ROBO_HP_PERCENT_FULL - percent)) == 0) {
        /* JP: 危険度判定に失敗！！ %s
         * EN: Danger level judgment failed!! %s */
        func_001936F0(gRoboThinkSourceFile, 0x253, "\264\355\270\261\305\331\310\275\304\352\244\313\274\272\307\324\241\252\241\252 %s", roboActor->messageParam);
        return;
    }
    hitThresholdInt = (s32) hitThreshold;
    *thresholdOut = hitThresholdInt;
    *percentOut = percent;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB3FE0);

/* Walks the stat id list and applies the first stat the unit owns to the target: queues the pair and
 * restarts the queue with command value 0x12 (the original's id). */
void roboUnitApplyFirstOwned(BattleActor *roboActor, s32 targetId, s32 *statIdList, s32 statIdCount) {
    s32 *statIdCursor;
    s32 statIdIndex;
    s32 hasMore;
    s32 statId;
    s32 targetSlot;

    statIdCursor = statIdList;
    statIdIndex = 0;
    for (;;) {
        hasMore = statIdIndex < statIdCount;
        statIdIndex += 1;
        if (hasMore == 0) {
            break;
        }
        statId = *statIdCursor;
        statIdCursor += 1;
        if (roboUnitOwnedStat(roboActor, statId) != 0) {
            targetSlot = roboBattleUnitSlot((BattleActor *) targetId);
            queueSetPair(roboActor, statId, targetSlot);
            queueRestartWithValue(roboActor, 0x12);
            break;
        }
    }
}

s32 func_00AB3240();
s32 func_00AB3FE0();
u32 xglSRand();

/* Hit roll: when the roll under the threshold hits, applies stat set A if hpPercent >= limit, else set B.
 * limit is 0x2D plus a roll of 0 to 9 (kept: the 0x2D base is the original's). The condition below keeps the
 * original's evaluation order, which decides the emitted code. */
void roboUnitRollAction(BattleActor *roboActor, s32 targetId, s32 actionMode) {
    s32 hitThreshold;
    s32 hpPercent;
    s32 isHit;
    s32 limit;
    u32 hitRoll;
    u32 limitRoll;
    u32 hitRollPercent;

/* JP: 全体 危険度:%d％ HP:%d％
 * EN: Overall danger:%d%% HP:%d%% */
    if ((queueIsEmpty(roboActor) != 0) && (func_00AB3FE0(roboActor, targetId, actionMode, &hitThreshold, &hpPercent) >= 2) && (func_00AB3240(gRoboThinkSourceFile, 0x299, "\301\264\302\316 \264\355\270\261\305\331:%d\241\363 HP:%d\241\363", hitThreshold, hpPercent), hitRoll = xglSRand(), hitRollPercent = hitRoll % 100U, isHit = (s32) hitRollPercent < hitThreshold, (isHit != 0))) {
        limitRoll = xglSRand();
        limit = (limitRoll % 10U) + 0x2D;
        if (hpPercent >= limit) {
            roboUnitApplyFirstOwned(roboActor, (s32) roboActor, gRoboOwnedStatIdsA, 2);
            return;
        }
        roboUnitApplyFirstOwned(roboActor, (s32) roboActor, gRoboOwnedStatIdsB, 2);
    }
}

/* JP: %s 危険度:%d％ HP:%d/%d(%d％)
 * EN: %s danger:%d%% HP:%d/%d(%d%%) */
const char gRoboDangerFormat[32] = "%s \xb4" "\xed" "\xb8" "\xb1" "\xc5" "\xd9" ":%d\xa1" "\xf3" " HP:%d/%d(%d\xa1" "\xf3" ")";
const char gRoboAssertCountPositive[16] = "0 < nCount";
const char gRoboAssertTargetSet[24] = "pRobo->nTarget != -1";
/* JP: 多分、勝敗がついてるのに思考を実行しようとしました
 * EN: Probably tried to run the thinking although the battle outcome was already decided */
const char gRoboMsgThinkAfterEnd[56] = "\xc2" "\xbf" "\xca" "\xac" "\xa1" "\xa2" "\xbe" "\xa1" "\xc7" "\xd4" "\xa4" "\xac" "\xa4" "\xc4" "\xa4" "\xa4" "\xa4" "\xc6" "\xa4" "\xeb" "\xa4" "\xce" "\xa4" "\xcb" "\xbb" "\xd7" "\xb9" "\xcd" "\xa4" "\xf2" "\xbc" "\xc2" "\xb9" "\xd4" "\xa4" "\xb7" "\xa4" "\xe8" "\xa4" "\xa6" "\xa4" "\xc8" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb7" "\xa4" "\xbf" "";
const char gRoboTargetLabelHpMax[32] = "==== thinkTarget:HPMAX ====";
const char gRoboTargetLabelHpMin[32] = "==== thinkTarget:HPMIN ====";
const char gRoboTargetLabelRandom[32] = "==== thinkTarget:RANDOM ====";
const char gRoboTargetLabelLeader[32] = "==== thinkTarget:LEADER ====";
const char gRoboTargetLabelLast[40] = "==== thinkTarget:LAST ====";

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB42C0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB44D8);

s32 roboParamCanStartMode(BattleActor *actor, s32 modeNumber);
s32 roboModeIsActive(void *, s16);

/* Despite the name, this reads the unit's mode fields (BattleStats modeNumber and activeMode): while activeMode is 0 it
 * may queue command modeNumber + 0xB (chance percent), otherwise, if roboModeIsActive accepts activeMode, activeMode + 0xE. */
void roboUnitTickStatusEffects(BattleActor *roboActor, s32 chance)
{
    BattleUnitSide *startSide;
    BattleUnitSide *activeSide;
    BattleUnitSide *unitSide;
    BattleStats *modeStats;
    BattleStats *activeCheckStats;
    BattleStats *modeCheckStats;
    BattleStats *activeStats;
    BattleStats *startEntryStats;
    BattleStats *activeEntryStats;

    if (!(queueIsEmpty(roboActor) != 0))
    {
        return;
    }
    unitSide = roboActor->battleUnit;
    modeStats = 0;
    if (unitSide != 0)
    {
        modeStats = unitSide->stats;
    }
    if ((modeStats->modeNumber) != 0)
    {
        activeCheckStats = 0;
        if (unitSide != 0)
        {
            activeCheckStats = unitSide->stats;
        }
        if ((activeCheckStats->activeMode) == 0)
        {
            modeCheckStats = 0;
            if (unitSide != 0)
            {
                modeCheckStats = unitSide->stats;
            }
            if ((roboParamCanStartMode(roboActor, modeCheckStats->modeNumber) != 0) && (((s32) (xglSRand() % 100U)) < chance))
            {
                startSide = roboActor->battleUnit;
                startEntryStats = 0;
                if (startSide != 0)
                {
                    startEntryStats = startSide->stats;
                }
                queueRestartWithValue(roboActor, (startEntryStats->modeNumber) + 0xB);
            }
        }
        else
        {
            activeStats = 0;
            if (unitSide != 0)
            {
                activeStats = unitSide->stats;
            }
            if (roboModeIsActive(roboActor, activeStats->activeMode) != 0)
            {
                activeSide = roboActor->battleUnit;
                activeEntryStats = 0;
                if (activeSide != 0)
                {
                    activeEntryStats = activeSide->stats;
                }
                queueRestartWithValue(roboActor, (activeEntryStats->activeMode) + 0xE);
            }
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB4738);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB47E8);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB48D0);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_think", func_00AB49A0);

const char gRoboStateNameDummy[8] = "DUMMY";
const char gRoboStateNameTurnStart[16] = "TURNSTART";
const char gRoboStateNameReserverLoad[16] = "RESERVER_LOAD";
const char gRoboStateNameReserverCreate[16] = "RESERVER_CREATE";
const char gRoboStateNameWinner[8] = "WINNER";
const char gRoboStateNameNeedleWait[16] = "NEEDLE_WAIT";
const char gRoboStateNameDeadseqWait[16] = "DEADSEQ_WAIT";
const char gRoboStateNameStart[8] = "START";
const char gRoboStateNameDisable[8] = "DISABLE";

SbNativeMethod gRoboNativeMethods[32] = {
    { gRoboMethodNameAddCmd, roboVmObjectSetValue, 2 },
    { gRoboMethodNameTerminateCmd, roboVmObjectReset, 1 },
    { gRoboMethodNameDispTecList, func_00AB2000, 1 },
    { gRoboMethodNameSetTarget, roboVmUnitStoreResult, 2 },
    { gRoboMethodNameSetTargetBIC, func_00AB2A18, 2 },
    { gRoboMethodNameAddAnimaPoint, func_00AB2078, 2 },
    { gRoboMethodNameEventStart, func_00AB2148, 1 },
    { gRoboMethodNameEventEnd, roboWaitMovieScript, 0 },
    { gRoboMethodNameKaoOpen, roboVmDispatchFourArgs, 4 },
    { gRoboMethodNameKaoOpen2, roboVmDispatchKeyed, 4 },
    { gRoboMethodNameKaoWait, msgPutWait, 0 },
    { gRoboMethodNameSearchBIC, func_00AB2370, 2 },
    { gRoboMethodNameSearch, func_00AB2450, 2 },
    { gRoboMethodNameGetInstance, roboVmUnitGetValue, 1 },
    { gRoboMethodNameCheckAnima, func_00AB2B60, 2 },
    { gRoboMethodNameCheckSpecial, func_00AB2BF0, 2 },
    { gRoboMethodNameFlagOn, roboVmUnitAddFlags, 2 },
    { gRoboMethodNameDispSkillName, roboVmStartEntry, 1 },
    { gRoboMethodNameMsgOpen, roboVmSeVoiceStart, 4 },
    { gRoboMethodNameMsgWait, roboWaitSeVoiceEnabled, 0 },
    { gRoboMethodNameMsgClose, roboVmSeVoiceStop, 0 },
    { gRoboMethodNameCheckLeader, func_00AB2E90, 0 },
    { gRoboMethodNameMenuCtrl, roboUnitSetValue, 2 },
    { gRoboMethodNameTutorial, roboSavedThreadSlotGet, 0 },
    { gRoboMethodNameShowCursor, func_00AB2FC0, 2 },
    { gRoboMethodNameHideCursor, roboSeVoiceCurrentClear, 0 },
    { gRoboMethodNameMapRotXY, roboSetAngles, 2 },
    { gRoboMethodNameSpecialFlag, roboVmSelectOrderUnit, 1 },
    { gRoboMethodNameIsManual, roboUnitIsActive, 1 },
    { gRoboMethodNameSetAlpha, roboUnitSetRatio, 2 },
    { gRoboMethodNameDamageKind, roboStateTableInit, 0 },
    { 0, 0, 0 },
};

const char *gRoboStateNames[10] = {
    gRoboStateNameDisable,
    gRoboStateNameStart,
    gRoboStateNameDeadseqWait,
    gRoboStateNameNeedleWait,
    gRoboStateNameWinner,
    gRoboStateNameReserverCreate,
    gRoboStateNameReserverLoad,
    gRoboStateNameTurnStart,
    gRoboStateNameDummy,
    0,
};
