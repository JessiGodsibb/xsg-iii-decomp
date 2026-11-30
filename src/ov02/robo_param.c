/*
 * OV02 original TU 76: 0x00aa6518..0x00aa7010 (24 functions)
 */
#include "common.h"
#include "main/tu176.h"
#include "ov02/robo_param.h"

typedef struct RoboActor RoboActor;

/* The robo actor passed to the functions of this file. */
struct RoboActor {
    u8 unk_00[0xA0];
    RoboBattleUnit *battleUnit;                     /* +0xA0 */
    u8 unk_A4[0xAC - 0xA4];
    s32 key;                            /* +0xAC */
    u8 unk_B0[0xB8 - 0xB0];
    s32 debugValue;                         /* +0xB8 */
    s32 behaviorFlags;                          /* +0xBC */
    u8 unk_C0[0xDC - 0xC0];
    s32 active;                         /* +0xDC */
    s32 gauge;                          /* +0xE0: 0..100 */
    u8 unk_E4[0x244 - 0xE4];
    s32 modeInitialState;                      /* +0x244 */
    s32 modeEffectHandle;                     /* +0x248 */
    s32 modeActive;                       /* +0x24C */
};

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
s32 roboParamPointsAreFixed(RoboActor *actor);

void roboParamAdjustCurrent(RoboActor *actor, s32 delta) {
    s32 clampedStat;
    s32 statCap;
    RoboBattleUnit *actorUnit;
    RoboBattleUnit *capUnit;
    RoboBattleUnit *clampedUnit;
    RoboBattleStats *modifiedStats;
    RoboBattleStats *originalStats;
    RoboBattleStats *checkedStats;
    RoboBattleStats *capStats;
    RoboBattleStats *zeroedStats;
    RoboBattleStats *cappedStats;

    if (roboParamPointsAreFixed(actor) == 0) {
        actorUnit = actor->battleUnit;
        modifiedStats = 0;
        if (actorUnit != 0) {
            modifiedStats = actorUnit->battleStats;
        }
        originalStats = 0;
        if (actorUnit != 0) {
            originalStats = actorUnit->battleStats;
        }
        checkedStats = 0;
        modifiedStats->currentPoints = originalStats->currentPoints + delta;
        if (actorUnit != 0) {
            checkedStats = actorUnit->battleStats;
        }
        if (checkedStats->currentPoints < 0) {
            zeroedStats = 0;
            if (actorUnit != 0) {
                zeroedStats = actorUnit->battleStats;
            }
            zeroedStats->currentPoints = 0;
            return;
        }
        statCap = roboParamCurrentModeCost(actor, modifiedStats);
        capUnit = actor->battleUnit;
        capStats = 0;
        if (capUnit != 0) {
            capStats = capUnit->battleStats;
        }
        if (statCap < capStats->currentPoints) {
            clampedStat = roboParamCurrentModeCost(actor);
            clampedUnit = actor->battleUnit;
            cappedStats = 0;
            if (clampedUnit != 0) {
                cappedStats = clampedUnit->battleStats;
            }
            cappedStats->currentPoints = clampedStat;
        }
    }
}

s32 roboModeCostGet(RoboActor *unusedActor, s32 modeNumber);

s32 roboParamCurrentModeCost(RoboActor *actor)
{
    RoboBattleStats *battleStats;

    battleStats = actor->battleUnit != 0 ? actor->battleUnit->battleStats : 0;
    return roboModeCostGet(actor, battleStats->unk_8A);
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_param", func_00AA6620);

void roboParamAddGauge(RoboActor *actor, s32 delta) {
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

void roboParamTouchKey(RoboActor *actor) {
    roboKeyTableGet(actor->key);
}

s16 *ov02GetExpRecord(s32);

s16 roboKeyRecordStat(RoboActor *actor, s32 statNumber) {
    s16 *keyRecord;
    RoboBattleUnit *actorUnit;
    RoboBattleStats *battleStats;

    keyRecord = ov02GetExpRecord(actor->key);
    if (keyRecord != 0) {
        return keyRecord[statNumber + ROBO_KEY_RECORD_STAT_FIRST];
    }
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->battleStats;
    }
    return battleStats->fallbackValue;
}

s16 roboKeyRecordSecondStat(RoboActor *actor, s32 statNumber) {
    s16 *keyRecord;

    keyRecord = ov02GetExpRecord(actor->key);
    if (keyRecord != 0) {
        return keyRecord[statNumber + ROBO_KEY_RECORD_SECOND_STAT_FIRST];
    }
    return 0;
}

s32 ov02ChunkedEntryGet();

void roboParamTouchEntry(void) {
    ov02ChunkedEntryGet();
}

s32 func_00A92900(RoboBattleUnit *actorUnit, s32 kind, s32 subKind, s32 *bonus);

s32 roboParamGetScaledValue(RoboActor *actor) {
    s32 bonus;
    s32 scale;
    RoboBattleStats *battleStats;
    s32 scaled;
    RoboBattleUnit *actorUnit;

    scale = 0xF;
    if (func_00A92900(actor->battleUnit, 0xD, 2, &bonus) != 0) {
        scale = bonus + 0xF;
    }
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->battleStats;
    }
    scaled = battleStats->currentCap * scale;
    return scaled / 100;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_param", func_00AA69A8);

s32 saveStateIndexGet(void);

s32 roboParamPointsAreFixed(RoboActor *actor) {
    s32 saveIndex;

    saveIndex = saveStateIndexGet();
    if (actor->key == ROBO_FIXED_POINTS_KEY && saveIndex >= ROBO_FIXED_POINTS_STATE_FIRST
        && saveIndex < ROBO_FIXED_POINTS_STATE_END) {
        return 1;
    }
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_param", func_00AA6A58);

extern s32 gRoboModeCostTable[];

s32 roboModeCostGet(RoboActor *unusedActor, s32 modeNumber) {
    return gRoboModeCostTable[modeNumber];
}

s32 ov02ActionEntryGet(s32);
s32 func_00A87C18(s32);
s32 func_00A97168(RoboBattleUnit *actorUnit, s32 value, s32 id);

void roboParamApplyId(RoboActor *actor, s32 id) {
    s32 actionValue;

    actor->modeActive = 0;
    func_00A87C18(actor->key);
    actionValue = ov02ActionEntryGet(id);
    func_00A97168(actor->battleUnit, actionValue, id);
}

s32 roboModeIsActive(RoboActor *actor, s32 mode) {
    if (actor->modeActive != 0
        && (actor->battleUnit != 0 ? actor->battleUnit->battleStats : 0)->activeMode > 0
        && (actor->battleUnit != 0 ? actor->battleUnit->battleStats : 0)->activeMode < 4
        && (actor->battleUnit != 0 ? actor->battleUnit->battleStats : 0)->activeMode == mode
        && roboKeyRecordStat(actor, mode - 1) != 0) {
        return 1;
    }
    return 0;
}

u32 xglSRand();

s32 roboParamRollScore(RoboActor *actor) {
    u32 random;
    RoboBattleUnit *actorUnit;
    RoboBattleStats *battleStats;

    random = xglSRand();
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->battleStats;
    }
    return ((0x64 - battleStats->rollBias) * actor->gauge) + (random % 9U) + 1;
}

void roboParamSetActive(RoboActor *actor, s32 isActive) {
    s32 effectHandle;

    if (isActive != 0) {
        actor->active = 1;
        effectHandle = battleRosterEntryIdIndexGet(actor->key);
        battleRosterCursorSet(effectHandle, 1);
        return;
    }
    actor->active = 0;
}

void *memset(void *destination, s32 value, u32 count);

void roboActorModeClear(RoboActor *actor) {
    RoboBattleUnit *actorUnit;
    RoboBattleStats *battleStats;

    memset(&actor->modeInitialState, 0, 0xC);
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->battleStats;
    }
    battleStats->activeMode = 0;
}

/* One 8-byte entry of the mode table gRoboModeInitialTable: the state the mode starts from, then four bytes read nowhere. */
typedef struct RoboModeInitial {
    s32 initialState;                          /* +0x00 */
    s32 unk_04;                         /* +0x04 */
} RoboModeInitial;

extern RoboModeInitial gRoboModeInitialTable[];
extern unsigned char gRoboParamSourceFile[];
extern unsigned char gRoboModeNumberAssert[];
extern unsigned char gRoboModeNumberAssertFormat[];
s32 func_001936A8();
s32 func_00A940E8();
s32 func_00AA1300();
s32 func_00AA4780();
s32 battleActorPostResetEvents();
s32 func_00AA5B20();
void roboParamAdjustCurrent();
s32 roboModeCostGet(RoboActor *unusedActor, s32 modeNumber);

void roboActorModeStart(RoboActor *actor, s32 modeNumber) {
    s32 initialState;
    s32 actorId;
    u32 zeroBasedMode;
    RoboBattleUnit *actorUnit;
    RoboBattleStats *battleStats;
    s32 delta;
    s32 effectHandle;

    zeroBasedMode = modeNumber - 1;
    if (zeroBasedMode >= 3U) {
        actorId = func_00AA1300(actor);
        func_001936A8(gRoboModeNumberAssert, gRoboParamSourceFile, 0x125, gRoboModeNumberAssertFormat, actorId, actor->debugValue, modeNumber);
    }
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->battleStats;
    }
    battleStats->activeMode = modeNumber;
    initialState = gRoboModeInitialTable[modeNumber].initialState;
    actor->modeActive = 1;
    actor->modeInitialState = initialState;
    func_00A940E8(actorUnit, 0, -1);
    func_00A940E8(actor->battleUnit, 1, -1);
    battleActorPostResetEvents(actor);
    effectHandle = func_00AA4780(actor, 0, 0x136, 0x14);
    actor->modeEffectHandle = effectHandle;
    if (!(actor->behaviorFlags & 0x40000)) {
        delta = roboModeCostGet(actor, modeNumber);
        roboParamAdjustCurrent(actor, -delta);
    }
    func_00AA5B20(actor, 0x1C, 0, 0);
}

s32 sefEffectHandleRelease(s32);
void roboActorModeClear();

void roboActorModeEnd(RoboActor *actor) {
    s32 effectHandle;
    RoboBattleUnit *actorUnit;
    RoboBattleStats *battleStats;

    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->battleStats;
    }
    if (battleStats->activeMode <= 0) {
        return;
    }
    effectHandle = actor->modeEffectHandle;
    if (effectHandle != 0) {
        sefEffectHandleRelease(effectHandle);
    }
    roboActorModeClear(actor);
}

void roboModeEffectRelease(RoboActor *actor) {
    s32 effectHandle;
    RoboBattleUnit *actorUnit;

    actorUnit = actor->battleUnit;
    if ((actorUnit != 0) && (actorUnit->motionActor != 0)) {
        effectHandle = actor->modeEffectHandle;
        if (effectHandle != 0) {
            sefEffectHandleRelease(effectHandle);
            actor->modeEffectHandle = 0;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_param", func_00AA6E88);

s32 func_00AA6F08(RoboActor *actor)
{
    RoboBattleUnit *actorUnit;
    RoboBattleStats *battleStats;

    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->battleStats;
    }
    if (battleStats->unk_8E == 3 || actor->active != 0) {
        return 1;
    }
    return 0;
}

void *roboBattleUnitGet(u32 index, const char *caller_file, s32 caller_line);
s32 battleActorHasUnitHandle(RoboActor *actor);

s32 roboParamSumMatching(s32 bonusKind, s32 bonusSubKind, s32 *bonusTotal) {
    s32 bonus;
    s32 playerIndex;
    s32 visitedPlayers;
    s32 bonusSum;
    s32 anyMatch;
    RoboActor *actor;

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
