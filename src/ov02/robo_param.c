/*
 * OV02 original TU 76: 0x00aa6518..0x00aa7010 (24 functions)
 */
#include "common.h"
#include "main/tu176.h"
#include "ov02/tu071.h"

/* The actor key and the saveStateIndexGet range (first, one past the last) for which roboParamPointsAreFixed returns 1, so that
 * roboParamAdjustCurrent leaves the points alone. */
#define ROBO_FIXED_POINTS_KEY 0xD
#define ROBO_FIXED_POINTS_STATE_FIRST 0xBC
#define ROBO_FIXED_POINTS_STATE_END 0xC0

/* First entries of the two per-stat runs in the record of ov02GetExpRecord (roboKeyRecordStat, roboKeyRecordSecondStat). */
#define ROBO_KEY_RECORD_STAT_FIRST 0x24
#define ROBO_KEY_RECORD_SECOND_STAT_FIRST 0x28

/* Unprototyped: roboParamAdjustCurrent passes a second argument that the definition does not take. */
s32 roboParamCurrentModeCost();
s32 roboParamPointsAreFixed(BattleActor *actor);

void roboParamAdjustCurrent(BattleActor *actor, s32 delta) {
    s32 clampedStat;
    s32 statCap;
    BattleUnitSide *actorUnit;
    BattleUnitSide *capUnit;
    BattleUnitSide *clampedUnit;
    BattleStats *modifiedStats;
    BattleStats *originalStats;
    BattleStats *checkedStats;
    BattleStats *capStats;
    BattleStats *zeroedStats;
    BattleStats *cappedStats;

    if (roboParamPointsAreFixed(actor) == 0) {
        actorUnit = actor->battleUnit;
        modifiedStats = 0;
        if (actorUnit != 0) {
            modifiedStats = actorUnit->stats;
        }
        originalStats = 0;
        if (actorUnit != 0) {
            originalStats = actorUnit->stats;
        }
        checkedStats = 0;
        modifiedStats->currentPoints = originalStats->currentPoints + delta;
        if (actorUnit != 0) {
            checkedStats = actorUnit->stats;
        }
        if (checkedStats->currentPoints < 0) {
            zeroedStats = 0;
            if (actorUnit != 0) {
                zeroedStats = actorUnit->stats;
            }
            zeroedStats->currentPoints = 0;
            return;
        }
        statCap = roboParamCurrentModeCost(actor, modifiedStats);
        capUnit = actor->battleUnit;
        capStats = 0;
        if (capUnit != 0) {
            capStats = capUnit->stats;
        }
        if (statCap < capStats->currentPoints) {
            clampedStat = roboParamCurrentModeCost(actor);
            clampedUnit = actor->battleUnit;
            cappedStats = 0;
            if (clampedUnit != 0) {
                cappedStats = clampedUnit->stats;
            }
            cappedStats->currentPoints = clampedStat;
        }
    }
}

s32 roboModeCostGet(BattleActor *unusedActor, s32 modeNumber);

s32 roboParamCurrentModeCost(BattleActor *actor)
{
    BattleStats *battleStats;

    battleStats = actor->battleUnit != 0 ? actor->battleUnit->stats : 0;
    return roboModeCostGet(actor, battleStats->unk_8A);
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_param", func_00AA6620);

void roboParamAddGauge(BattleActor *actor, s32 delta) {
    s32 gauge;

    gauge = actor->gauge + delta;
    actor->gauge = gauge;
    if (gauge < 0) {
        actor->gauge = 0;
        return;
    }
    if (gauge >= 0x65) {
        actor->gauge = 0x64;
    }
}

s32 roboKeyTableGet(s32);

void roboParamTouchKey(BattleActor *actor) {
    roboKeyTableGet(actor->battle_key);
}

s16 *ov02GetExpRecord(s32);

s16 roboKeyRecordStat(BattleActor *actor, s32 statNumber) {
    s16 *keyRecord;
    BattleUnitSide *actorUnit;
    BattleStats *battleStats;

    keyRecord = ov02GetExpRecord(actor->battle_key);
    if (keyRecord != 0) {
        return keyRecord[statNumber + ROBO_KEY_RECORD_STAT_FIRST];
    }
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->stats;
    }
    return battleStats->fallbackValue;
}

s16 roboKeyRecordSecondStat(BattleActor *actor, s32 statNumber) {
    s16 *keyRecord;

    keyRecord = ov02GetExpRecord(actor->battle_key);
    if (keyRecord != 0) {
        return keyRecord[statNumber + ROBO_KEY_RECORD_SECOND_STAT_FIRST];
    }
    return 0;
}

s32 ov02ChunkedEntryGet();

void roboParamTouchEntry(void) {
    ov02ChunkedEntryGet();
}

s32 func_00A92900(BattleUnitSide *actorUnit, s32 kind, s32 subKind, s32 *bonus);

s32 roboParamGetScaledValue(BattleActor *actor) {
    s32 bonus;
    s32 scale;
    BattleStats *battleStats;
    s32 scaled;
    BattleUnitSide *actorUnit;

    scale = 0xF;
    if (func_00A92900(actor->battleUnit, 0xD, 2, &bonus) != 0) {
        scale = bonus + 0xF;
    }
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->stats;
    }
    scaled = battleStats->currentCap * scale;
    return scaled / 100;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_param", func_00AA69A8);

s32 saveStateIndexGet(void);

s32 roboParamPointsAreFixed(BattleActor *actor) {
    s32 saveIndex;

    saveIndex = saveStateIndexGet();
    if (actor->battle_key == ROBO_FIXED_POINTS_KEY && saveIndex >= ROBO_FIXED_POINTS_STATE_FIRST
        && saveIndex < ROBO_FIXED_POINTS_STATE_END) {
        return 1;
    }
    return 0;
}

s32 roboParamCanStartMode(BattleActor *actor, s32 modeNumber) {
    BattleStats *battleStats;
    s32 cost;

    if (roboParamPointsAreFixed(actor) == 0) {
        battleStats = actor->battleUnit != 0 ? actor->battleUnit->stats : 0;
        if (battleStats->activeMode == 0) {
            cost = roboModeCostGet(actor, modeNumber);
            battleStats = actor->battleUnit != 0 ? actor->battleUnit->stats : 0;
            if (battleStats->currentPoints >= cost) {
                return 1;
            }
        }
    }
    return 0;
}

extern s32 gRoboModeCostTable[];

s32 roboModeCostGet(BattleActor *unusedActor, s32 modeNumber) {
    return gRoboModeCostTable[modeNumber];
}

s32 ov02ActionEntryGet(s32);
s32 func_00A87C18(s32);
s32 func_00A97168(BattleUnitSide *actorUnit, s32 value, s32 id);

void roboParamApplyId(BattleActor *actor, s32 id) {
    s32 actionValue;

    actor->modeActive = 0;
    func_00A87C18(actor->battle_key);
    actionValue = ov02ActionEntryGet(id);
    func_00A97168(actor->battleUnit, actionValue, id);
}

s32 roboModeIsActive(BattleActor *actor, s32 mode) {
    if (actor->modeActive != 0
        && (actor->battleUnit != 0 ? actor->battleUnit->stats : 0)->activeMode > 0
        && (actor->battleUnit != 0 ? actor->battleUnit->stats : 0)->activeMode < 4
        && (actor->battleUnit != 0 ? actor->battleUnit->stats : 0)->activeMode == mode
        && roboKeyRecordStat(actor, mode - 1) != 0) {
        return 1;
    }
    return 0;
}

u32 xglSRand();

s32 roboParamRollScore(BattleActor *actor) {
    u32 random;
    BattleUnitSide *actorUnit;
    BattleStats *battleStats;

    random = xglSRand();
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->stats;
    }
    return ((0x64 - battleStats->rollBias) * actor->gauge) + (random % 9U) + 1;
}

void roboParamSetActive(BattleActor *actor, s32 isActive) {
    s32 effectHandle;

    if (isActive != 0) {
        actor->active = 1;
        effectHandle = battleRosterEntryIdIndexGet(actor->battle_key);
        battleRosterCursorSet(effectHandle, 1);
        return;
    }
    actor->active = 0;
}

void *memset(void *destination, s32 value, u32 count);

void roboActorModeClear(BattleActor *actor) {
    BattleUnitSide *actorUnit;
    BattleStats *battleStats;

    memset(&actor->modeWaitCount, 0, 0xC); /* modeWaitCount, modeSefHandle and modeActive */
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->stats;
    }
    battleStats->activeMode = 0;
}

/* One 8-byte entry of the mode table gRoboModeInitialTable: the mode's frame count (BattleActor.modeWaitCount), then four
 * bytes read nowhere. */
typedef struct RoboModeInitial {
    s32 waitCount;                      /* +0x00 */
    s32 unk_04;                         /* +0x04 */
} RoboModeInitial;

extern RoboModeInitial gRoboModeInitialTable[];
extern const char gRoboParamSourceFile[];
extern const char gRoboModeNumberAssert[];
extern const char gRoboModeNumberAssertFormat[];
s32 func_001936A8();
s32 func_00A940E8();
s32 func_00AA1300();
s32 battleActorPostResetEvents();
s32 func_00AA5B20();
void roboParamAdjustCurrent();
s32 roboModeCostGet(BattleActor *unusedActor, s32 modeNumber);

void roboActorModeStart(BattleActor *actor, s32 modeNumber) {
    s32 waitCount;
    s32 actorId;
    u32 zeroBasedMode;
    BattleUnitSide *actorUnit;
    BattleStats *battleStats;
    s32 delta;
    s32 effectHandle;

    zeroBasedMode = modeNumber - 1;
    if (zeroBasedMode >= 3U) {
        actorId = func_00AA1300(actor);
        func_001936A8(gRoboModeNumberAssert, gRoboParamSourceFile, 0x125, gRoboModeNumberAssertFormat, actorId, actor->messageParam, modeNumber);
    }
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->stats;
    }
    battleStats->activeMode = modeNumber;
    waitCount = gRoboModeInitialTable[modeNumber].waitCount;
    actor->modeActive = 1;
    actor->modeWaitCount = waitCount;
    func_00A940E8(actorUnit, 0, -1);
    func_00A940E8(actor->battleUnit, 1, -1);
    battleActorPostResetEvents(actor);
    effectHandle = battleActorSpawnEvent(actor, 0, ROBO_EFFECT_CATEGORY, 0x14);
    actor->modeSefHandle = effectHandle;
    if (!(actor->actorFlags & 0x40000)) {
        delta = roboModeCostGet(actor, modeNumber);
        roboParamAdjustCurrent(actor, -delta);
    }
    func_00AA5B20(actor, 0x1C, 0, 0);
}

s32 sefEffectHandleRelease(s32);
void roboActorModeClear();

void roboActorModeEnd(BattleActor *actor) {
    s32 effectHandle;
    BattleUnitSide *actorUnit;
    BattleStats *battleStats;

    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->stats;
    }
    if (battleStats->activeMode <= 0) {
        return;
    }
    effectHandle = actor->modeSefHandle;
    if (effectHandle != 0) {
        sefEffectHandleRelease(effectHandle);
    }
    roboActorModeClear(actor);
}

void roboModeEffectRelease(BattleActor *actor) {
    s32 effectHandle;
    BattleUnitSide *actorUnit;

    actorUnit = actor->battleUnit;
    if ((actorUnit != 0) && (actorUnit->motionActor != 0)) {
        effectHandle = actor->modeSefHandle;
        if (effectHandle != 0) {
            sefEffectHandleRelease(effectHandle);
            actor->modeSefHandle = 0;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_param", func_00AA6E88);

s32 func_00AA6F08(BattleActor *actor)
{
    BattleUnitSide *actorUnit;
    BattleStats *battleStats;

    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->stats;
    }
    if (battleStats->unk_8E == 3 || actor->active != 0) {
        return 1;
    }
    return 0;
}

void *roboBattleUnitGet(u32 index, const char *caller_file, s32 caller_line);
s32 battleActorHasUnitHandle(BattleActor *actor);

s32 roboParamSumMatching(s32 bonusKind, s32 bonusSubKind, s32 *bonusTotal) {
    s32 bonus;
    s32 playerIndex;
    s32 visitedPlayers;
    s32 bonusSum;
    s32 anyMatch;
    BattleActor *actor;

    visitedPlayers = 0;
    bonusSum = 0;
    anyMatch = 0;
    do {
        playerIndex = visitedPlayers;
        visitedPlayers += 1;
        actor = roboBattleUnitGet(playerIndex, gRoboParamSourceFile, 0x185);
        if ((battleActorHasUnitHandle(actor) != 0) && (func_00A92900(actor->battleUnit, bonusKind, bonusSubKind, &bonus) != 0)) {
            anyMatch = 1;
            bonusSum += bonus;
        }
    } while (visitedPlayers < 4);
    if (bonusTotal != 0) {
        *bonusTotal = bonusSum;
    }
    return anyMatch;
}
