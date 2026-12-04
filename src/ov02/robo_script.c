/*
 * Original TU 91: 0x00ab1a40..0x00ab2f40 (35 functions)
 */
#include "common.h"
#include "ov02/robo.h"
#include "ov02/robo_cmd.h"
#include "main/assert_fail.h"
#include "ov02/kaogura.h"
#include "ov02/robo_menu.h"
#include "ov02/robo_battle.h"

typedef int s32;
typedef signed char s8;
typedef unsigned char u8;

s32 sbNativeBufferGet(s32);

/* Returns the native buffer 1, which holds the robo script image. */
s32 roboScriptLoadImage(void) {
    return sbNativeBufferGet(1);
}
s32 sbRunThreads();
s32 sbImageLinkImports(s32);
s32 sbStartImage(s32);

/* Links the image's imports, starts the image and runs its threads; a failed link asserts. */
void roboScriptStart(void) {
    extern const char gRoboScriptSourceFile[];
    s32 imageId;

    imageId = roboScriptLoadImage();
    if (sbImageLinkImports(imageId) == 0) {
        assertFailed("bSuccess", gRoboScriptSourceFile, 0x3B);
    }
    sbStartImage(imageId);
    sbRunThreads();
}

/* Runs the robo script threads. */
void roboScriptRunThreads(void) {
    sbRunThreads();
}

s32 sbThreadsRelease(s32);

/* Releases the threads of the robo script image. */
void roboScriptReleaseThreads(void) {
    s32 imageId;

    imageId = roboScriptLoadImage();
    sbThreadsRelease(imageId);
}

/* Strings of the robo script: source file name, the assert text and the sound and unit format strings. */
const char gRoboScriptSourceFile[24] = "robo_script.euc.c";
const char gRoboScriptRoboName[8] = "pRobo";
/* JP: uno:%d インスタンス取得に失敗しました
 * EN: uno:%d failed to get the instance */
const char gRoboScriptUnitMissingFormat[40] ="uno:%d \245\244\245\363\245\271\245\277\245\363\245\271\274\350\306\300\244\313\274\272\307\324\244\267\244\336\244\267\244\277";
/* JP: インスタンス取得に失敗しました
 * EN: Failed to get the instance */
const char gRoboScriptInstanceMissingMessage[32] ="\245\244\245\363\245\271\245\277\245\363\245\271\274\350\306\300\244\313\274\272\307\324\244\267\244\336\244\267\244\277";
/* JP: 検索に失敗 group:%d type:%d
 * EN: Search failed: group:%d type:%d */
const char gRoboScriptSearchFailedFormat[40] ="\270\241\272\367\244\313\274\272\307\324 group:%d type:%d";

INCLUDE_ASM("asm/nonmatchings/ov02/robo_script", func_00AB1AE8);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_script", func_00AB1B80);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_script", func_00AB1C48);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_script", func_00AB1CA0);

/* Orders two actors by hp: -1 when the first has less hp, 1 when it has more, else 0. The stats are read a
 * second time after the first test (kept: the reload decides the emitted code). */
s32 roboActorCompareOrder(BattleActor **firstBattleUnitSlot, BattleActor **secondBattleUnitSlot)
{
  BattleUnitSide *secondUnitSide;
  BattleUnitSide *firstUnitSide;
  BattleStats *secondStatsReloaded;
  BattleActor *secondBattleUnit;
  s32 firstHp;
  BattleStats *firstStats;
  BattleStats *firstStatsReloaded;
  BattleStats *secondStats;
  firstStats = 0;
  secondBattleUnit = *secondBattleUnitSlot;
  firstUnitSide = (*firstBattleUnitSlot)->battleUnit;
  if (firstUnitSide != 0)
  {
    firstStats = firstUnitSide->stats;
  }
  secondUnitSide = secondBattleUnit->battleUnit;
  secondStats = 0;
  if (secondUnitSide != 0)
  {
    secondStats = secondUnitSide->stats;
  }
  if (!(firstStats->hp >= secondStats->hp))
  {
    return -1;
  }
  firstStatsReloaded = 0;
  if (firstUnitSide != 0)
  {
    firstStatsReloaded = firstUnitSide->stats;
  }
  secondStatsReloaded = 0;
  if (secondUnitSide != 0)
  {
    secondStatsReloaded = secondUnitSide->stats;
  }
  firstHp = firstStatsReloaded->hp;
  return secondStatsReloaded->hp < firstHp;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_script", func_00AB1D58);

/* Orders two actors by rollBias (the rank): -1 when the first is lower, 1 when it is higher, else 0. */
s32 roboActorCompareRank(BattleActor **firstBattleUnitSlot, BattleActor **secondBattleUnitSlot)
{
  BattleUnitSide *secondUnitSide;
  BattleUnitSide *firstUnitSide;
  BattleStats *secondStatsReloaded;
  BattleActor *secondBattleUnit;
  BattleStats *firstStats;
  BattleStats *firstStatsReloaded;
  BattleStats *secondStats;
  firstStats = 0;
  firstUnitSide = (*firstBattleUnitSlot)->battleUnit;
  secondBattleUnit = *secondBattleUnitSlot;
  if (firstUnitSide != 0)
  {
    firstStats = firstUnitSide->stats;
  }
  secondUnitSide = secondBattleUnit->battleUnit;
  secondStats = 0;
  if (secondUnitSide != 0)
  {
    secondStats = secondUnitSide->stats;
  }
  if (!(firstStats->rollBias >= secondStats->rollBias))
  {
    return -1;
  }
  firstStatsReloaded = 0;
  if (firstUnitSide != 0)
  {
    firstStatsReloaded = firstUnitSide->stats;
  }
  secondStatsReloaded = 0;
  if (secondUnitSide != 0)
  {
    secondStatsReloaded = secondUnitSide->stats;
  }
  return firstStatsReloaded->rollBias > secondStatsReloaded->rollBias;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_script", func_00AB1E28);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_script", func_00AB1E90);

s32 vmArgGet(s32 thread, s32 argIndex);

BattleActor *roboCurrentBattleUnitGet(s32 unitId);

/* VM native: pushes the value (second argument) onto the unit's queue; asserts when the unit is missing. */
s32 roboVmObjectSetValue(s32 thread) {
    extern const char gRoboScriptSourceFile[];
    s32 queuedValue;
    s32 unitId;
    BattleActor *battleUnit;

    unitId = vmArgGet(thread, 1);
    queuedValue = vmArgGet(thread, 2);
    battleUnit = roboCurrentBattleUnitGet(unitId);
    if (battleUnit == 0) {
        func_00193730(gRoboScriptRoboName, gRoboScriptSourceFile, 0x100, gRoboScriptUnitMissingFormat, unitId);
    } else {
        queuePush(battleUnit, queuedValue);
    }
    return 1;
}

/* VM native: asserts that the unit's queue is not empty and flags it; asserts when the unit is missing. */
s32 roboVmObjectReset(s32 thread) {
    extern const char gRoboScriptSourceFile[];
    s32 unitId;
    BattleActor *battleUnit;

    unitId = vmArgGet(thread, 1);
    battleUnit = roboCurrentBattleUnitGet(unitId);
    if (battleUnit == 0) {
        func_00193730(gRoboScriptRoboName, gRoboScriptSourceFile, 0x115, gRoboScriptUnitMissingFormat, unitId);
    } else {
        queueAssertNotEmptyAndFlag(battleUnit);
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_script", func_00AB2000);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_script", func_00AB2078);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_script", func_00AB2148);

s32 entryStopWait(s32);
s32 func_00AB4CD0(s32);
s32 scWaitParseMovieScript();

/* Wait callback: done once the movie script has finished parsing; until then it stops the entry wait. */
s32 roboWaitMovieScript(s32 thread, s32 *done) {
    if (scWaitParseMovieScript() == 0) {
        *done = 1;
    } else {
        entryStopWait(1);
        func_00AB4CD0(0);
    }
    return 1;
}

const SoundSlotImage *roboScriptApplySecond();
const char **roboScriptApplyThird();

/* VM native: starts a sound slot with the first, fourth arguments as given and the second and third
 * resolved by roboScriptApplySecond and roboScriptApplyThird. */
s32 roboVmDispatchFourArgs(s32 thread) {
    const SoundSlotImage *appliedSecond;
    s32 thirdArg;
    s32 secondArg;
    s32 fourthArg;
    s32 firstArg;
    const char **appliedThird;

    firstArg = vmArgGet(thread, 1);
    secondArg = vmArgGet(thread, 2);
    thirdArg = vmArgGet(thread, 3);
    fourthArg = vmArgGet(thread, 4);
    appliedSecond = roboScriptApplySecond(secondArg);
    appliedThird = roboScriptApplyThird(thirdArg);
    soundSlotStart(firstArg, appliedSecond, appliedThird, fourthArg);
    return 1;
}

extern const char *roboKeyedEntryArg[];
s32 vmKeyedEntryGet();

/* VM native: like roboVmDispatchFourArgs, but the third argument is a keyed entry stored in roboKeyedEntryArg. */
s32 roboVmDispatchKeyed(s32 thread) {
    s32 keyedEntry;
    s32 secondArg;
    s32 firstArg;
    s32 fourthArg;
    s32 entryKey;
    const SoundSlotImage *appliedSecond;

    firstArg = vmArgGet(thread, 1);
    secondArg = vmArgGet(thread, 2);
    entryKey = vmArgGet(thread, 3);
    keyedEntry = vmKeyedEntryGet(thread, entryKey);
    fourthArg = vmArgGet(thread, 4);
    roboKeyedEntryArg[0] = (const char *) keyedEntry;
    appliedSecond = roboScriptApplySecond(secondArg);
    soundSlotStart(firstArg, appliedSecond, roboKeyedEntryArg, fourthArg);
    return 1;
}

s32 movieStopAll();

/* Wait callback: done once no sound slot is busy. */
s32 msgPutWait(s32 thread, s32 *done) {
    if (soundSlotsAllFree() == 0) {
        *done = 1;
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_script", func_00AB2370);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_script", func_00AB2450);


/* VM native: stores the battle slot of the target unit (second argument) into the unit's unitIndex; asserts
 * when the target is missing. */
s32 roboVmUnitStoreResult(s32 thread) {
    extern const char gRoboScriptSourceFile[];
    s32 unitId;
    s32 targetUnitId;
    s32 targetBattleSlot;
    BattleActor *battleUnit;
    BattleActor *targetBattleUnit;

    unitId = vmArgGet(thread, 1);
    targetUnitId = vmArgGet(thread, 2);
    battleUnit = roboCurrentBattleUnitGet(unitId);
    if (battleUnit != 0) {
        targetBattleUnit = roboCurrentBattleUnitGet(targetUnitId);
        if (targetBattleUnit == 0) {
            /* JP: uno:%d ターゲットが見つかりません
             * EN: uno:%d: target not found (the expression name is "pTarget") */
            func_00193730("pTarget", gRoboScriptSourceFile, 0x2A4, "uno:%d \245\277\241\274\245\262\245\303\245\310\244\254\270\253\244\304\244\253\244\352\244\336\244\273\244\363", targetUnitId);
        }
        targetBattleSlot = roboBattleUnitSlot(targetBattleUnit);
        battleUnit->unitIndex = targetBattleSlot;
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_script", func_00AB2A18);


/* VM native: returns the battle slot of the unit; asserts and returns -1 when the unit is missing. */
s32 roboVmUnitGetValue(s32 thread) {
    extern const char gRoboScriptSourceFile[];
    BattleActor *battleUnit;
    s32 unitId;

    unitId = vmArgGet(thread, 1);
    battleUnit = roboCurrentBattleUnitGet(unitId);
    if (battleUnit != 0) {
        return roboBattleUnitSlot(battleUnit);
    }
    /* JP: インスタンス取得に失敗 uno:%d
     * EN: Failed to get the instance uno:%d */
    func_001936F0(gRoboScriptSourceFile, 0x2D9,"\245\244\245\363\245\271\245\277\245\363\245\271\274\350\306\300\244\313\274\272\307\324 uno:%d", unitId);
    return -1;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_script", func_00AB2B60);

INCLUDE_ASM("asm/nonmatchings/ov02/robo_script", func_00AB2BF0);

/* VM native: ORs the flags (second argument) into the unit's actorFlags; asserts when the unit is missing. */
s32 roboVmUnitAddFlags(s32 thread) {
    extern const char gRoboScriptSourceFile[];
    s32 addedFlags;
    s32 unitId;
    s32 combinedFlags;
    BattleActor *battleUnit;

    unitId = vmArgGet(thread, 1);
    addedFlags = vmArgGet(thread, 2);
    battleUnit = roboCurrentBattleUnitGet(unitId);
    if (battleUnit == 0) {
        func_00193730(gRoboScriptRoboName, gRoboScriptSourceFile, 0x318, gRoboScriptUnitMissingFormat, unitId);
    } else {
        combinedFlags = battleUnit->actorFlags | addedFlags;
        battleUnit->actorFlags = combinedFlags;
    }
    return 1;
}

/* VM native: starts the keyed entry for the unit (-1: no target unit). */
s32 roboVmStartEntry(s32 thread) {
    s32 keyedEntry;
    s32 unitId;
    BattleActor *targetBattleUnit;
    s32 entryKey;

    targetBattleUnit = 0;
    unitId = vmArgGet(thread, 1);
    entryKey = vmArgGet(thread, 2);
    keyedEntry = vmKeyedEntryGet(thread, entryKey);
    if (unitId != -1) {
        targetBattleUnit = roboCurrentBattleUnitGet(unitId);
    }
    battleEntryStartWithMode((const char *) keyedEntry, targetBattleUnit, 0);
    return 1;
}

s32 func_002C3590();
s32 seVoiceEnable();

/* VM native: starts the se voice with the keyed entry, then enables se voice. The fourth argument is read and
 * ignored (kept: the read is part of the original's sequence). */
s32 roboVmSeVoiceStart(s32 thread) {
    s32 keyedEntry;
    s32 secondArg;
    s32 firstArg;
    s32 entryKey;

    firstArg = vmArgGet(thread, 1);
    secondArg = vmArgGet(thread, 2);
    entryKey = vmArgGet(thread, 3);
    keyedEntry = vmKeyedEntryGet(thread, entryKey);
    vmArgGet(thread, 4);
    func_002C3590(firstArg, secondArg, keyedEntry);
    seVoiceEnable();
    return 1;
}

s32 seVoiceIsEnabled();

/* Wait callback: done once se voice is enabled. */
s32 roboWaitSeVoiceEnabled(s32 thread, s32 *done) {
    if (seVoiceIsEnabled() != 0) {
        *done = 1;
    }
    return 1;
}

s32 seVoiceDisable();

/* VM native: disables se voice. */
s32 roboVmSeVoiceStop(void) {
    seVoiceDisable();
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/ov02/robo_script", func_00AB2E90);

/* Keyed entry argument of roboVmDispatchKeyed: two pointers, zero until a keyed call. */
const char *roboKeyedEntryArg[2];
