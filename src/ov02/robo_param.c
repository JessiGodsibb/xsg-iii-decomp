/*
 * OV02 original TU 76: 0x00aa6518..0x00aa7160 (25 functions)
 */
#include "common.h"
#include "main/tu176.h"
#include "ov02/tu071.h"
#include "ov02/tu009.h"
#include "ov02/tu050.h"
#include "ov02/tu047.h"
#include "ov02/tu017.h"
#include "ov02/tu057.h"
#include "ov02/tu074.h"
#include "ov02/robo_param.h"
#include "main/assert_fail.h"
#include "ov02/robo_battle.h"
#include "ov02/robo_battle_table.h"
#include "ov02/tu090.h"
#include "ov02/tu081.h"
#include "main/runtime.h"

/* The type of its definition in main/xgl_2.c; not declared in xgl_2.h: that header redefines the struct XglCamera of
 * main/tu237.h, and main/filter.c needs a u32 declaration (1 byte differs with this one). */
unsigned short xglSRand(void);

/* The actor key and the saveStateIndexGet range (first, one past the last) for which roboParamPointsAreFixed returns 1, so that
 * roboParamAdjustCurrent leaves the points alone. */
#define ROBO_FIXED_POINTS_KEY 0xD
#define ROBO_FIXED_POINTS_STATE_FIRST 0xBC
#define ROBO_FIXED_POINTS_STATE_END 0xC0

/* Unprototyped: roboParamAdjustCurrent passes a second argument that the definition does not take. */
s32 roboParamCurrentModeCost();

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

    battleStats = ROBO_ACTOR_STATS(actor);
    return roboModeCostGet(actor, battleStats->modeNumber);
}

/* The current points of one level (BattleStats.currentPoints / ROBO_POINTS_PER_LEVEL is the level). */
#define ROBO_POINTS_PER_LEVEL 100
/* Entries of gRoboAnimaPointBaseTable ("s_anAnimaPointBaseTable" in its range assert), the base points gained at each
 * level. */
#define ROBO_ANIMA_BASE_LEVEL_COUNT 4

extern s32 gRoboAnimaPointBaseTable[];
extern const char gRoboBaseLevelAssert[];
extern const char gRoboPointBonusMessage[];
extern const char gRoboParamSourceFile[];
extern const char gRoboTechAssert[];
extern const s32 gRoboModeChanceBonus[4]; /* indexed by BattleStats.activeMode */

void roboParamAddAnimaPoints(BattleActor *actor, s32 amount) {
    s32 level;
    s32 rate;
    s32 base;
    s32 scale;
    s32 bonus;
    s32 points;
    s32 delta;

    roboModeCostGet(actor, 3); /* the result is not used */
    level = ROBO_ACTOR_STATS(actor)->currentPoints / ROBO_POINTS_PER_LEVEL;
    if (amount > 0 && ROBO_ACTOR_STATS(actor)->activeMode <= 0 && ROBO_ACTOR_STATS(actor)->modeNumber != 0) {
        if ((u32) level >= ROBO_ANIMA_BASE_LEVEL_COUNT) {
            assertFailed(gRoboBaseLevelAssert, gRoboParamSourceFile, 0x57);
        }
        rate = ROBO_ACTOR_STATS(actor)->currentPoints * 2 / 3 + 100;
        base = gRoboAnimaPointBaseTable[level];
        scale = 100;
        if (unitPoolBonusGet(actor->battleUnit, 0xD, 1, &bonus) != 0) {
            scale = bonus + 100;
            func_001936F0(gRoboParamSourceFile, 0x65, gRoboPointBonusMessage, bonus, scale);
        }
        /* A separate statement: with the sum written as the call argument, after the points read, 49 words differ. */
        delta = base + amount * scale / rate / 100;
        points = ROBO_ACTOR_STATS(actor)->currentPoints;
        roboParamAdjustCurrent(actor, delta);
        if (points / ROBO_POINTS_PER_LEVEL < ROBO_ACTOR_STATS(actor)->currentPoints / ROBO_POINTS_PER_LEVEL) {
            if (ROBO_ACTOR_STATS(actor)->currentPoints == roboParamCurrentModeCost(actor)) {
                seStartDefaultVoice(0x22);
            } else {
                seStartDefaultVoice(0x21);
            }
        }
    }
}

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

s16 *roboParamTouchKey(BattleActor *actor) {
    return roboKeyTableGet(actor->battle_key);
}

s16 roboKeyRecordStat(BattleActor *actor, s32 statNumber) {
    Ov02ExpRecord *keyRecord;
    BattleUnitSide *actorUnit;
    BattleStats *battleStats;

    keyRecord = ov02GetExpRecord(actor->battle_key);
    if (keyRecord != 0) {
        return keyRecord->actionKeys[statNumber];
    }
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->stats;
    }
    return battleStats->fallbackValue;
}

s16 roboKeyRecordSecondStat(BattleActor *actor, s32 statNumber) {
    Ov02ExpRecord *keyRecord;

    keyRecord = ov02GetExpRecord(actor->battle_key);
    if (keyRecord != 0) {
        return keyRecord->actionCounts[statNumber].sv;
    }
    return 0;
}

CombatCommand *roboParamTouchEntry(s32 entryNumber) {
    return ov02ChunkedEntryGet(entryNumber);
}

s32 roboParamGetScaledValue(BattleActor *actor) {
    s32 bonus;
    s32 scale;
    BattleStats *battleStats;
    s32 scaled;
    BattleUnitSide *actorUnit;

    scale = 0xF;
    if (unitPoolBonusGet(actor->battleUnit, 0xD, 2, &bonus) != 0) {
        scale = bonus + 0xF;
    }
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->stats;
    }
    scaled = battleStats->maxHp * scale;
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
        battleStats = ROBO_ACTOR_STATS(actor);
        if (battleStats->activeMode == 0) {
            cost = roboModeCostGet(actor, modeNumber);
            battleStats = ROBO_ACTOR_STATS(actor);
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

void roboParamApplyId(BattleActor *actor, s32 id) {
    CombatCommand *command;

    actor->modeActive = 0;
    ov02ActionCountIncrement(actor->battle_key, id);
    command = ov02ActionEntryGet(id);
    battleCountersAddAction(actor->battleUnit, command, id);
}

s32 roboModeIsActive(BattleActor *actor, s32 mode) {
    if (actor->modeActive != 0
        && ROBO_ACTOR_STATS(actor)->activeMode > 0
        && ROBO_ACTOR_STATS(actor)->activeMode < 4
        && ROBO_ACTOR_STATS(actor)->activeMode == mode
        && roboKeyRecordStat(actor, mode - 1) != 0) {
        return 1;
    }
    return 0;
}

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
extern const char gRoboModeNumberAssert[];
extern const char gRoboModeNumberAssertFormat[];
s32 battleActorPostResetEvents();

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
        actorId = roboBattleUnitSlot(actor);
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
    calcStatReset(actorUnit, 0, -1);
    calcStatReset(actor->battleUnit, 1, -1);
    battleActorPostResetEvents(actor);
    effectHandle = battleActorSpawnEvent(actor, 0, ROBO_EFFECT_CATEGORY, 0x14);
    actor->modeSefHandle = effectHandle;
    if (!(actor->actorFlags & 0x40000)) {
        delta = roboModeCostGet(actor, modeNumber);
        roboParamAdjustCurrent(actor, -delta);
    }
    battleActorStateSet(actor, 0x1C, 0, 0);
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
        if ((battleActorHasUnitHandle(actor) != 0) && (unitPoolBonusGet(actor->battleUnit, bonusKind, bonusSubKind, &bonus) != 0)) {
            anyMatch = 1;
            bonusSum += bonus;
        }
    } while (visitedPlayers < 4);
    if (bonusTotal != 0) {
        *bonusTotal = bonusSum;
    }
    return anyMatch;
}

/* The percent chance roboAttackSeqUpdateBonus rolls against: the mode bonus of every player unit plus the chance
 * bonus of every queued tech; 0 unless the actor is the player's. */
void roboAttackBonusChanceGet(BattleActor *actor, s32 *chance) {
    s32 modeSum = 0;
    s32 techSum = 0;
    s32 index;
    BattleActor *unit;
    CombatCommand *tech;

    if (roboCurrentIsPlayer(actor) == 0) {
        *chance = 0;
        return;
    }
    for (index = 0; index < ROBO_BATTLE_PLAYER_COUNT; index++) {
        unit = roboBattleUnitGet(index, gRoboParamSourceFile, 0x1A3);
        if (battleActorHasUnitHandle(unit) != 0) {
            modeSum += gRoboModeChanceBonus[ROBO_ACTOR_STATS(unit)->activeMode];
        }
    }
    for (index = 0; index < actor->commandCount; index++) {
        tech = roboParamTouchEntry(queueGetTechNumber(actor, actor->commands[index]));
        if (tech == 0) {
            assertFailed(gRoboTechAssert, gRoboParamSourceFile, 0x1AE);
        }
        techSum += tech->unk_10;
    }
    *chance = modeSum + techSum;
}
