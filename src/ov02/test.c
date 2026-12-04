/*
 * Original TU 97: 0x00ab6770..0x00ab78e8 (26 functions)
 */
#include "common.h"
#include "ov02/robo_battle.h"
#include "ov02/robo.h"
#include "ov02/robo_battle_table.h"
#include "ov02/battle_noop_callbacks.h"

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB6770);

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB67E0);

typedef int s32;
typedef float f32;
typedef unsigned char u8;

/* Robo unit record: the slot index at +0xE4. */
struct RoboCommandUnit {
    unsigned char unk_00[0xE4];
    int primarySlot;
};

/* Robo unit slot: three float fields at +0x24, +0x34 and +0x44. */
struct RoboUnitDisplacement {
    unsigned char unk_00[0x24];
    f32 offsetX;
    unsigned char unk_28[0xC];
    f32 offsetY;
    unsigned char unk_38[0xC];
    f32 offsetZ;
};

/* Does nothing. */
void battleHookNoop(void) {

}

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB6848);

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB6938);

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB69F0);

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB6B40);

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB6BF0);

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB6D28);

extern int gRoboStartupStage[];
int xglCdReadQueuedCount();
void poolBlockFree();
#include "main/xc_decode.h"
void runWithStateBlockOnce();
void xglSleep();

/* Loads the three robo startup files into the pool once the startup stage is 2, waits for the disc
 * reads, then frees the handles. The original frees the first handle twice and never frees the second one
 * (kept). */
void roboRunStartupRequests(void) {
    XcLoadCommand startupCommand;
    void *firstStartupHandle;
    void *thirdStartupHandle;

    if (gRoboStartupStage[0] == 2) {
        xcBlockClear(&startupCommand);
        startupCommand.key = 0x09010001;
        firstStartupHandle = xcLoadToPool(&startupCommand);
        xcBlockClear(&startupCommand);
        startupCommand.key = 0x09010002;
        xcLoadToPool(&startupCommand);
        xcBlockClear(&startupCommand);
        startupCommand.key = 0x09000004;
        thirdStartupHandle = xcLoadToPool(&startupCommand);
        while (xglCdReadQueuedCount(3) > 0) {
            xglSleep();
        }
        runWithStateBlockOnce(1);
        poolBlockFree(firstStartupHandle);
        poolBlockFree(firstStartupHandle);
        poolBlockFree(thirdStartupHandle);
    }
}

/* Starts the next battle round. */
void roboUnitListReset(void) {
    roboBattleRoundStart();
}

/* Does nothing. */
void roboSlotNoop(void) {

}

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB7210);

extern const char gTestSourceFile[];
int battleActorPostResetEvents(void *unitActor);
void publishEntryRecords(void);

/* Posts the reset events and status effects of every battle unit, then publishes the entry records. */
void roboUnitsRefreshActors(void) {
    int battleUnitIndex;
    BattleActor *unitActor;

    battleAlwaysReady();
    for (battleUnitIndex = 0; battleUnitIndex < ROBO_BATTLE_UNIT_COUNT; battleUnitIndex++) {
        unitActor = roboBattleUnitGet(battleUnitIndex, gTestSourceFile, 0x59C);
        if (battleActorHasUnitHandle(unitActor) != 0) {
            battleActorPostResetEvents(unitActor);
            battleActorSpawnStatusEffects(unitActor);
        }
    }
    publishEntryRecords();
}

int func_00AA1928();

/* Clears the offsets of the primary slot of the current unit to zero. */
f32 roboCurrentUnitDisplacementClear(void) {
    struct RoboCommandUnit *currentCommandUnit;
    struct RoboUnitDisplacement *primarySlotDisplacement;
    int currentUnitId;

    currentUnitId = func_00AA1928();
    currentCommandUnit = roboBattleUnitGet(currentUnitId, gTestSourceFile, 0x5AA);
    primarySlotDisplacement = roboBattleUnitGet(currentCommandUnit->primarySlot, gTestSourceFile, 0x5AB);
    if (primarySlotDisplacement != 0) {
        primarySlotDisplacement->offsetZ = 0.0f;
        primarySlotDisplacement->offsetY = 0.0f;
        primarySlotDisplacement->offsetX = 0.0f;
    }
    return 0.0f;
}

/* Sets the offsets of the primary slot of the current unit to 30 on each axis. */
void roboCurrentUnitDisplacementSetFixed(void)
{
    struct RoboCommandUnit *currentCommandUnit;
    struct RoboUnitDisplacement *primarySlotDisplacement;
    int currentUnitId;

    currentUnitId = func_00AA1928();
    currentCommandUnit = roboBattleUnitGet(currentUnitId, gTestSourceFile, 0x5B7);
    primarySlotDisplacement = roboBattleUnitGet(currentCommandUnit->primarySlot, gTestSourceFile, 0x5B8);
    if (primarySlotDisplacement != 0)
    {
        primarySlotDisplacement->offsetZ = 30.0f;
        primarySlotDisplacement->offsetY = 30.0f;
        primarySlotDisplacement->offsetX = 30.0f;
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB73F0);

/* The studio flag block at gStudioHoldState: sceneHoldFlag and cameraHoldFlag are toggled by the functions below. */
struct StudioHoldState {
    unsigned char unk_00[0x28];
    int sceneHoldFlag;
    int cameraHoldFlag;
};

/* The studio camera: the value at +0x04 is set to 4 when the camera hold is released. */
struct StudioCamera {
    unsigned char unk_00[0x4];
    int cameraState;
};

extern int gStudioHoldState[];
struct StudioCamera *xglStudioGetCamera2(int);

/* Toggles the camera hold; releasing it sets the camera state to 4. */
void studioToggleCameraHold(void)
{
    struct StudioHoldState *holdState;
    int isCameraHeld;

    holdState = gStudioHoldState;
    isCameraHeld = (holdState->cameraHoldFlag) == 0;
    holdState->cameraHoldFlag = isCameraHeld;
    if (isCameraHeld == 0)
    {
        xglStudioGetCamera2(0)->cameraState = 4;
    }
}

void soundSlotStop(int soundSlotNumber);

/* Stops sound slot 0. */
void studioReleaseSoundHold(void) {
    soundSlotStop(0);
}

/* Toggles the scene hold flag. */
void studioToggleSceneHold(void)
{
    struct StudioHoldState *holdState;

    holdState = gStudioHoldState;
    holdState->sceneHoldFlag = (holdState->sceneHoldFlag) == 0;
}

/* Does nothing. */
void studioUpdateNoop(void) {

}

/* Does nothing. */
void studioStepNoop(void) {

}

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB74D0);

/* Does nothing. */
void studioExitNoop(void) {

}

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB7538);

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB7848);

/* A text row: a string and the id it stands for. */
struct OvTextRow {
    const char *text;
    int id;
};

/* A text block: an index into rows, a title, the row table, and two callbacks. */
struct OvTextBlock {
    int selectedRow;
    const char *title;
    const struct OvTextRow *rows;
    int rowCount;
    void (*onEnter)();
    void (*onExit)();
};

void tu356HeadEmpty();
void func_002AB8D8();

extern const struct OvTextRow gHitRows[];
extern const char gForcedEvadeText[];
extern const char gForcedGuardText[];
extern const char gNormalText[];
extern const char gHitTitleText[];
extern const struct OvTextRow gEncounterRows[];
extern const char gEnRearAttackText[];
extern const char gPcRearAttackText[];
extern const char gPcFirstStrikeText[];
extern const char gEncounterTitleText[];
extern const struct OvTextRow gMvsSelectRows[];
extern const char gLastInCategoryText[];
extern const char gFirstInCategoryText[];
extern const char gMvsSelectTitleText[];
extern const struct OvTextRow gFullHpAtStartRows[];
extern const char gOffText[];
extern const char gOnText[];
extern const char gFullHpAtStartTitleText[];
extern const struct OvTextRow gPcPlusOneRows[];
extern const char gOnExceptAgingText[];
extern const char gPcPlusOneTitleText[];
extern const struct OvTextRow gControlRows[];
extern const char gAllOnAlertText[];
extern const char gAllControlledText[];
extern const char gControlAllyText[];
extern const char gControlTitleText[];
extern const struct OvTextRow gLinkRateRows[];
extern const char gAlwaysLinkText[];
extern const char gLinkRateTitleText[];
extern const struct OvTextRow gAnimaAwakeningRows[];
extern const char gAnimaFestivalText[];
extern const char gAnimaAwakeningTitleText[];
extern const struct OvTextRow gCursorMemoryRows[];
extern const char gCursorMemoryTitleText[];
extern const struct OvTextRow gSubtitlesRows[];
extern const char gSubtitlesTitleText[];
extern const struct OvTextRow gEnemyAddRows[];
extern const char gEnemyAdd4Text[];
extern const char gEnemyAdd3Text[];
extern const char gEnemyAdd2Text[];
extern const char gEnemyAdd1Text[];
extern const char gNoneText[];
extern const char gEnemyAddTitleText[];
extern const struct OvTextRow gMainLoopRows[];
extern const char gResultScreenOnText[];
extern const char gAgingAutoText[];
extern const char gResultScreenOffText[];
extern const char gMainLoopTitleText[];
extern const char gListCountAssertText[];
extern const char gTestSourceFile[];
extern const char gMemModuleName[];
extern const char gDebugInitFunctionName[];
extern const char gDebugExitFunctionName[];
extern const char gNameAndTagFormat[];
extern const char gLoopCountFormat[];
extern const char gResidentReloadText[];

const struct OvTextRow gHitRows[3] = {
    { gNormalText, 0 },
    { gForcedGuardText, 2 },
    { gForcedEvadeText, 3 }
};

/* JP: 強制回避
 * EN: Forced evasion */
const char gForcedEvadeText[16] = "\266\257\300\251\262\363\310\362";

/* JP: 強制ガード
 * EN: Forced guard */
const char gForcedGuardText[16] = "\266\257\300\251\245\254\241\274\245\311";

/* JP: 通常
 * EN: Normal */
const char gNormalText[8] = "\304\314\276\357";

/* JP: ヒット
 * EN: Hit */
const char gHitTitleText[8] = "\245\322\245\303\245\310";

const struct OvTextRow gEncounterRows[4] = {
    { gNormalText, 0 },
    { gPcFirstStrikeText, 1 },
    { gPcRearAttackText, 2 },
    { gEnRearAttackText, 3 }
};

/* JP: ENが背後をとった
 * EN: EN took the rear position (enemy side) */
const char gEnRearAttackText[24] = "EN\244\254\307\330\270\345\244\362\244\310\244\303\244\277";

/* JP: PCが背後をとった
 * EN: PC took the rear position */
const char gPcRearAttackText[24] = "PC\244\254\307\330\270\345\244\362\244\310\244\303\244\277";

/* JP: PCが先制をとった
 * EN: PC took the first strike */
const char gPcFirstStrikeText[24] = "PC\244\254\300\350\300\251\244\362\244\310\244\303\244\277";

/* JP: エンカウント
 * EN: Encounter */
const char gEncounterTitleText[16] = "\245\250\245\363\245\253\245\246\245\363\245\310";

const struct OvTextRow gMvsSelectRows[3] = {
    { gNormalText, 0 },
    { gFirstInCategoryText, 1 },
    { gLastInCategoryText, 2 }
};

/* JP: 各カテゴリーの最後
 * EN: Last of each category */
const char gLastInCategoryText[24] = "\263\306\245\253\245\306\245\264\245\352\241\274\244\316\272\307\270\345";

/* JP: 各カテゴリーの最初
 * EN: First of each category */
const char gFirstInCategoryText[24] = "\263\306\245\253\245\306\245\264\245\352\241\274\244\316\272\307\275\351";

/* JP: MVS選択
 * EN: MVS selection */
const char gMvsSelectTitleText[8] = "MVS\301\252\302\362";

const struct OvTextRow gFullHpAtStartRows[2] = {
    { gOnText, 1 },
    { gOffText, 0 }
};

const char gOffText[8] = "OFF";

const char gOnText[8] = "ON";

/* JP: 開始時に体力全快
 * EN: Full HP at start */
const char gFullHpAtStartTitleText[24] = "\263\253\273\317\273\376\244\313\302\316\316\317\301\264\262\367";

const struct OvTextRow gPcPlusOneRows[2] = {
    { gOnExceptAgingText, 1 },
    { gOffText, 0 }
};

/* JP: ON(エージング以外、3人出撃時のみ)
 * EN: ON (except aging; only with 3 deployed) */
const char gOnExceptAgingText[40] = "ON(\245\250\241\274\245\270\245\363\245\260\260\312\263\260\241\2423\277\315\275\320\267\342\273\376\244\316\244\337)";

/* JP: PCを+1
 * EN: PC +1 */
const char gPcPlusOneTitleText[8] = "PC\244\362+1";

const struct OvTextRow gControlRows[4] = {
    { gNormalText, 0 },
    { gControlAllyText, 1 },
    { gAllControlledText, 2 },
    { gAllOnAlertText, 3 }
};

/* JP: 全員警戒
 * EN: All on alert */
const char gAllOnAlertText[16] = "\301\264\260\367\267\331\262\374";

/* JP: 全員操作
 * EN: All controlled */
const char gAllControlledText[16] = "\301\264\260\367\301\340\272\356";

/* JP: 味方を操作
 * EN: Control allies */
const char gControlAllyText[16] = "\314\243\312\375\244\362\301\340\272\356";

/* JP: 操作
 * EN: Control */
const char gControlTitleText[8] = "\301\340\272\356";

const struct OvTextRow gLinkRateRows[2] = {
    { gNormalText, 0 },
    { gAlwaysLinkText, 1 }
};

/* JP: 必ず連携が発生
 * EN: Link always occurs */
const char gAlwaysLinkText[16] = "\311\254\244\272\317\242\267\310\244\254\310\257\300\270";

/* JP: 連携発生率
 * EN: Link occurrence rate */
const char gLinkRateTitleText[16] = "\317\242\267\310\310\257\300\270\316\250";

const struct OvTextRow gAnimaAwakeningRows[2] = {
    { gNormalText, 0 },
    { gAnimaFestivalText, 1 }
};

/* JP: アニマ祭り(常に最大値&必殺技無限)
 * EN: Anima festival (always max, unlimited special attacks) */
const char gAnimaFestivalText[40] = "\245\242\245\313\245\336\272\327\244\352(\276\357\244\313\272\307\302\347\303\315&\311\254\273\246\265\273\314\265\270\302)";

/* JP: アニマ覚醒
 * EN: Anima awakening */
const char gAnimaAwakeningTitleText[16] = "\245\242\245\313\245\336\263\320\300\303";

const struct OvTextRow gCursorMemoryRows[2] = {
    { gOnText, 0 },
    { gOffText, 1 }
};

/* JP: カーソル記憶
 * EN: Cursor memory */
const char gCursorMemoryTitleText[16] = "\245\253\241\274\245\275\245\353\265\255\262\261";

const struct OvTextRow gSubtitlesRows[2] = {
    { gOnText, 1 },
    { gOffText, 0 }
};

/* JP: 字幕
 * EN: Subtitles */
const char gSubtitlesTitleText[8] = "\273\372\313\353";

const struct OvTextRow gEnemyAddRows[5] = {
    { gNoneText, 0 },
    { gEnemyAdd1Text, 1 },
    { gEnemyAdd2Text, 2 },
    { gEnemyAdd3Text, 3 },
    { gEnemyAdd4Text, 4 }
};

const char gEnemyAdd4Text[8] = "4";

const char gEnemyAdd3Text[8] = "3";

const char gEnemyAdd2Text[8] = "2";

const char gEnemyAdd1Text[8] = "1";

/* JP: 無し
 * EN: None */
const char gNoneText[8] = "\314\265\244\267";

/* JP: エネミー追加
 * EN: Enemy add */
const char gEnemyAddTitleText[16] = "\245\250\245\315\245\337\241\274\304\311\262\303";

const struct OvTextRow gMainLoopRows[3] = {
    { gResultScreenOffText, 0 },
    { gAgingAutoText, 1 },
    { gResultScreenOnText, 2 }
};

/* JP: リザルト画面有り
 * EN: Result screen on */
const char gResultScreenOnText[24] = "\245\352\245\266\245\353\245\310\262\350\314\314\315\255\244\352";

/* JP: エージング(全自動&リザルト画面無し)
 * EN: Aging (fully automatic, no result screen) */
const char gAgingAutoText[40] = "\245\250\241\274\245\270\245\363\245\260(\301\264\274\253\306\260&\245\352\245\266\245\353\245\310\262\350\314\314\314\265\244\267)";

/* JP: リザルト画面無し
 * EN: Result screen off */
const char gResultScreenOffText[24] = "\245\352\245\266\245\353\245\310\262\350\314\314\314\265\244\267";

/* JP: メインループ
 * EN: Main loop */
const char gMainLoopTitleText[16] = "\245\341\245\244\245\363\245\353\241\274\245\327";

const char gListCountAssertText[48] = "pFix->nListNum < (int)NUM_OF(pFix->anList)";

const char gTestSourceFile[16] = "test.euc.c";

const char gMemModuleName[8] = "mem";

const char gDebugInitFunctionName[16] = "DebugInit()";

const char gDebugExitFunctionName[32] = "DebugExit::XenoActorDestroy()";

const char gNameAndTagFormat[8] = "%s [%s]";

const char gLoopCountFormat[24] = "Loop:%d(W:%d L:%d)";

/* JP: 常駐リソース読み直し
 * EN: Reload resident resources */
const char gResidentReloadText[24] = "\276\357\303\363\245\352\245\275\241\274\245\271\306\311\244\337\304\276\244\267";

/* One block from 0xAB83A0: gStudioHoldState, gRoboStartupStage and gBattleArmedTriggerRequest are labels inside it (the
   last two are not 8-aligned, so they cannot be objects of their own). */
typedef struct StudioStartupBlock {
    s32 unk00;
    s32 unk04;
    int studioHoldState[3];             /* +0x08: gStudioHoldState */
    int roboStartupStage[8];            /* +0x14: gRoboStartupStage */
    s32 armedTriggerRequest[5];         /* +0x34: gBattleArmedTriggerRequest */
} StudioStartupBlock;

StudioStartupBlock gStudioStartupBlock = { 0, 0, { 0 }, { 0 }, { 0, 1, 0, 0, 0 } };

struct OvTextBlock gHitMenuBlock = { 0, gHitTitleText, gHitRows, 3, tu356HeadEmpty, func_002AB8D8 };

struct OvTextBlock gEncounterMenuBlock = { 0, gEncounterTitleText, gEncounterRows, 4, tu356HeadEmpty, func_002AB8D8 };

struct OvTextBlock gMvsSelectMenuBlock = { 0, gMvsSelectTitleText, gMvsSelectRows, 3, tu356HeadEmpty, func_002AB8D8 };

struct OvTextBlock gFullHpAtStartMenuBlock = { 0, gFullHpAtStartTitleText, gFullHpAtStartRows, 2, tu356HeadEmpty, func_002AB8D8 };

struct OvTextBlock gPcPlusOneMenuBlock = { 1, gPcPlusOneTitleText, gPcPlusOneRows, 2, tu356HeadEmpty, func_002AB8D8 };

struct OvTextBlock gControlMenuBlock = { 0, gControlTitleText, gControlRows, 4, tu356HeadEmpty, func_002AB8D8 };

struct OvTextBlock gLinkRateMenuBlock = { 0, gLinkRateTitleText, gLinkRateRows, 2, tu356HeadEmpty, func_002AB8D8 };

struct OvTextBlock gAnimaAwakeningMenuBlock = { 0, gAnimaAwakeningTitleText, gAnimaAwakeningRows, 2, tu356HeadEmpty, func_002AB8D8 };

struct OvTextBlock gCursorMemoryMenuBlock = { 0, gCursorMemoryTitleText, gCursorMemoryRows, 2, tu356HeadEmpty, func_002AB8D8 };

struct OvTextBlock gSubtitlesMenuBlock = { 0, gSubtitlesTitleText, gSubtitlesRows, 2, tu356HeadEmpty, func_002AB8D8 };

struct OvTextBlock gEnemyAddMenuBlock = { 0, gEnemyAddTitleText, gEnemyAddRows, 5, tu356HeadEmpty, func_002AB8D8 };

struct OvTextBlock gMainLoopMenuBlock = { 0, gMainLoopTitleText, gMainLoopRows, 3, tu356HeadEmpty, func_002AB8D8 };

s32 gStudioHoldTiming[2] = { 60, 2 };

s32 gStudioTimerSlots[4] = { 0 };
