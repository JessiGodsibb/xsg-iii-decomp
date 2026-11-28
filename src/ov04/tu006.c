/*
 * OV04 original TU 6: 0x00a90940..0x00a974e0 (38 functions)
 */
#include "common.h"
#include "ov04/screen_mode_control.h"
#include "ov04/option_state.h"
#include "ov04/get_019.h"
#include "ov04/libc.h"
#include "ov04/tu002.h"
#include "ov04/tu004.h"
#include "ov04/tu005.h"
#include "ov04/tu006.h"
#include "ov04/tu008.h"
#include "ov04/tu014.h"
#include "ov04/tu020.h"

typedef int s32;
typedef long long s64;

extern s64 gMovieAutoSelectFlags;
extern u16 gPadDataPressed[];
extern s16 D_00AADE0A;

void pauseMenuOpen(void);

void gsFlagBlockBSet(s32 enabled);
void screenCountdownStart(s16 countdownTicks);

extern signed char gMasterCodeActive;

/* The text table: D_00ABCEA0 + D_00ABCE90[entry] is the text of entry. */
void func_00A864A8(s16);
void func_00A86C40(s16);
void func_00A95758(void);
s16 func_00A96B80(s16, s16, s16, s16, signed char);
s32 boardLacksKindC(void);
void func_00A87A98(void);
void func_00A886B0(s16);
void func_00A94188(s16 screenMode);
unsigned int colorScale(unsigned int color, f32 scale);
void stepStateSetFirstTag(TextStep *step, s32 tag);
void ov04EnterMode24(void);
void testPlayPauseMenuUpdate(void);
void ov04EnterMode20(void);
void ov04EnterMode21(void);
void ov04EnterMode23(void);

extern unsigned char D_00AA4B60[];
extern unsigned char D_00AA4C08[];
void func_00AA3EF0(s16 stage, unsigned char *text, s16 length);
void func_00AA40B0(s16 stage, unsigned char *text, s16 length);
s32 indexBitTestSecond(s16 bitIndex);
void indexBitSetSecond(s16 bitIndex);
void func_00A9D408(s16 stage);
s32 func_00A92B68(s16 mode);

void func_00A90940(s16 screenMode);
void func_00A91330(s16 screenMode, s16 group);
void stageStartMenuOpen(void);
void resultMenuOpen(void);

void func_00A8CBB0(s16 source, s16 stage);
extern unsigned char D_00AA4EE8[];
extern unsigned char D_00AA4FE8[];
extern unsigned char D_00ABDD18[];

extern s32 *D_00ABCE90;
extern unsigned char *D_00ABCEA0;

INCLUDE_ASM("asm/nonmatchings/ov04/tu006", func_00A90940);

/* The stage group menu: a group opens the stage menu of the current mode; cancel goes back. */
void stageGroupMenuUpdate(void)
{
    s16 record;
    s16 choice;
    s16 entry;
    s32 count;
    s32 spacing;
    Vector4 position;

    if (Get_Rnd(0, 1) == 0) {
        record = Get_Rnd(0, 9) + 0x2A;
        recordSetScaleXY(record, Get_Rnd(50, 150) / 100.0f, 4.0f);
    }
    if (gMasterCodeActive == 1) {
        count = 10;
        spacing = 32;
    } else {
        count = gScreenModeControlStorage.unlockedStages == 8 ? 9 : 7;
        spacing = gScreenModeControlStorage.unlockedStages == 8 ? 34 : 40;
    }
    choice = func_00A96B80(-0x10, 0x38, 1, count, 1);
    switch (choice) {
    case -2:
        break;
    case -1:
        switch (gScreenModeControlStorage.screenMode) {
        case 6:
            func_00A8F780();
            menuCursorInit(1);
            break;
        case 11:
            pauseMenuOpen();
            menuCursorInit(1);
            break;
        case 15:
            stageStartMenuOpen();
            menuCursorInit(1);
            break;
        case 19:
            resultMenuOpen();
            menuCursorInit(1);
            break;
        case 28:
        case 30:
            editorMenuOpen();
            menuCursorInit(1);
            break;
        }
        break;
    case -3:
        messageCloseKind(0xC);
        entry = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.soundTestIndex];
        position.x = gScreenModeControlStorage.textX[entry] + gScreenModeControlStorage.textWidth[entry] - 20.0f;
        position.y = gScreenModeControlStorage.soundTestIndex * spacing + 100.0f + 20.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        if (!gMasterCodeActive && ((count == 7 && gScreenModeControlStorage.soundTestIndex == 6) ||
            (count == 9 && gScreenModeControlStorage.soundTestIndex == 8))) {
            messageShowEntry(0x197, 0xC, 0x120, 0x60, -1, -1, 0, &position, 1.0f, 0, -1);
        } else {
            if (gScreenModeControlStorage.unlockedStages <= gScreenModeControlStorage.soundTestIndex) {
                messageShowEntry(0x199 + gScreenModeControlStorage.soundTestIndex, 0xC, 0x120, 0x60, -1, -1, 0, &position, 1.0f, 0, -1);
            } else {
                messageShowEntry(0x18F + gScreenModeControlStorage.soundTestIndex, 0xC, 0x120, 0x60, -1, -1, 0, &position, 1.0f, 0, -1);
            }
        }
        break;
    default:
        gScreenModeControlStorage.selectedStageGroup = choice;
        if (!gMasterCodeActive && ((count == 7 && gScreenModeControlStorage.soundTestIndex == 6) ||
            (count == 9 && gScreenModeControlStorage.soundTestIndex == 8))) {
            gScreenModeControlStorage.selectedStageGroup = 8;
        } else if (gScreenModeControlStorage.unlockedStages <= gScreenModeControlStorage.soundTestIndex) {
            soundPlay(-1, 5, 3);
            return;
        }
        switch (gScreenModeControlStorage.screenMode) {
        case 6:
            func_00A91330(7, gScreenModeControlStorage.selectedStageGroup);
            break;
        case 11:
            func_00A91330(12, gScreenModeControlStorage.selectedStageGroup);
            break;
        case 15:
            func_00A91330(16, gScreenModeControlStorage.selectedStageGroup);
            break;
        case 19:
            func_00A91330(20, gScreenModeControlStorage.selectedStageGroup);
            break;
        case 28:
            func_00A91330(29, gScreenModeControlStorage.selectedStageGroup);
            break;
        case 30:
            func_00A91330(31, gScreenModeControlStorage.selectedStageGroup);
            break;
        }
        menuCursorInit(0);
        if (gScreenModeControlStorage.selectedStageGroup == gScreenModeControlStorage.stageNumber / 10) {
            gScreenModeControlStorage.soundTestIndex = gScreenModeControlStorage.stageNumber % 10;
        } else {
            gScreenModeControlStorage.soundTestIndex = 0;
        }
        break;
    }
    if (choice >= -1) {
        messageCloseKind(8);
        messageCloseKind(0xC);
        placedRecordFadeOutRange(0x2A, 0x33);
    }
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu006", func_00A91330);

/* The stage menu (ten stages of the selected group, three columns): a stage starts or loads it. */
void stageMenuUpdate(void)
{
    s16 record;
    s16 stage;
    s16 entry;
    s16 choice;
    /* Vector4 alone changes store scheduling; retain the transform union. */
    TransformPosition position;

    if (Get_Rnd(0, 1) == 0) {
        record = Get_Rnd(0, 9);
        recordSetScaleXY(record, Get_Rnd(50, 150) / 100.0f, 4.0f);
    }
    choice = func_00A96B80(-0x40, 0x38, 3, 10, 1);
    switch (choice) {
    case -2:
        break;
    case -1:
        switch (gScreenModeControlStorage.screenMode) {
        case 7:
            func_00A90940(6);
            menuCursorInit(1);
            break;
        case 12:
            func_00A90940(11);
            menuCursorInit(1);
            break;
        case 16:
            func_00A90940(15);
            menuCursorInit(1);
            break;
        case 20:
            func_00A90940(19);
            menuCursorInit(1);
            break;
        case 29:
            func_00A90940(28);
            menuCursorInit(1);
            break;
        case 31:
            editorMenuOpen();
            menuCursorInit(1);
            break;
        }
        break;
    case -3:
        messageCloseKind(0xC);
        entry = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.soundTestIndex];
        position.vector.x = gScreenModeControlStorage.textX[entry] + gScreenModeControlStorage.textWidth[entry] - 20.0f;
        position.vector.y = gScreenModeControlStorage.soundTestIndex * 32.0f + 20.0f + 100.0f;
        position.vector.z = 0.0f;
        position.vector.w = 1.0f;
        switch (gScreenModeControlStorage.menuColumn) {
        case 0:
            messageShowEntry(0xC7 + gScreenModeControlStorage.selectedStageGroup * 10 + gScreenModeControlStorage.soundTestIndex,
                0xC, 0x120, 0x60, -1, -1, 0, &position.vector, 1.0f, 0, -1);
            break;
        case 1:
            func_00AA3EF0(gScreenModeControlStorage.selectedStageGroup * 10 + gScreenModeControlStorage.soundTestIndex, D_00AA4EE8, 0x3D);
            func_00AA2D28(D_00AA4EE8, 0xC, 0x130, 0x60, -1, -1, 0, &position.vector, 1.0f, 0, -1);
            break;
        case 2:
            func_00AA40B0(gScreenModeControlStorage.selectedStageGroup * 10 + gScreenModeControlStorage.soundTestIndex, D_00AA4FE8, 0x3D);
            func_00AA2D28(D_00AA4FE8, 0xC, 0x130, 0x60, -1, -1, 0, &position.vector, 1.0f, 0, -1);
            break;
        }
        break;
    default:
        stage = gScreenModeControlStorage.selectedStageGroup * 10 + choice / 3;
        switch (gScreenModeControlStorage.screenMode) {
        case 7:
        case 12:
        case 16:
        case 20:
            if (func_00A8D1B0(-1, stage) == 1) {
                boardLoadStart(stage, 1);
                gsFlagBlockBSet(0);
            } else {
                func_00AA3998(D_00ABDD18);
            }
            break;
        case 29:
            if (func_00A8D1B0(-1, stage) == 1) {
                boardLoadStart(stage, 0);
                editorMenuOpen();
                menuCursorInit(1);
                gsFlagBlockBSet(0);
            } else {
                func_00AA3998(D_00ABDD18);
            }
            break;
        case 31:
            func_00A8CBB0(0, stage);
            editorMenuOpen();
            menuCursorInit(1);
            break;
        }
        break;
    }
    if (choice >= -1) {
        messageCloseKind(9);
        messageCloseKind(0xC);
        placedRecordFadeOutRange(0, 9);
    }
}

/* Opens the result screen of the stage just played: its title, two texts of the stage, the record marks and the
   menu; sets the stage's bit in the second bitmap (indexBitSetSecond). */
void resultMenuOpen(void)
{
    s32 i;
    s32 count;
    Vector4 position;

    placedRecordFadeOutRange(0x2A, 0x49);
    messageCloseKind(0x12);
    messageCloseKind(0x15);
    messageCloseKind(0x11);
    messageShowEntry(0x283, 4, 0x60, 0x10, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    func_00AA3EF0(gScreenModeControlStorage.stageNumber, D_00AA4B60, 0x3D);
    func_00AA40B0(gScreenModeControlStorage.stageNumber, D_00AA4C08, 0x3D);
    func_00AA2D28(D_00AA4B60, 4, 0x60, 0x48, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
    func_00AA2D28(D_00AA4C08, 4, 0x130, 0x48, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
    if (!indexBitTestSecond(gScreenModeControlStorage.stageNumber)) {
        gScreenModeControlStorage.modeBits |= 0x400000;
    }
    indexBitSetSecond(gScreenModeControlStorage.stageNumber);
    func_00A9D408(gScreenModeControlStorage.stageNumber);
    if (func_00A92B68(1) == 0) {
        for (i = 0; i < 3; i++) {
            gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x284 + i, 4, 0x30, 0x118 + i * 0x28, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
            gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
        }
        gScreenModeControlStorage.menuTexts[i] = -1;
        gScreenModeControlStorage.countdownTicks = 0;
        count = 3;
    } else {
        gScreenModeControlStorage.menuTexts[0] = messageShowEntry(0x28A, 4, 0x30, 0x118, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[0] = 0x802F4F5F;
        gScreenModeControlStorage.menuTexts[1] = -1;
        gScreenModeControlStorage.countdownTicks = 1;
        count = 1;
    }
    if (gScreenModeControlStorage.resultRows[0] >= 0) {
        position.x = 112.0f;
        position.y = gScreenModeControlStorage.resultRows[0] * 32.0f + 120.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        gScreenModeControlStorage.menuTexts[count] = messageShowEntry(0x28C, 4, 8, 0xE8, -1, -1, 0, &position, 1.0f, 0, 0x6C000F3F);
        gScreenModeControlStorage.menuTextColors[count] = 0x6C000F3F;
        gScreenModeControlStorage.menuTexts[count + 1] = -1;
        soundPlay(-1, 2, gScreenModeControlStorage.resultRows[0] == 0 ? 5 : 6);
    }
    if (gScreenModeControlStorage.resultRows[1] >= 0) {
        position.x = 312.0f;
        position.y = gScreenModeControlStorage.resultRows[1] * 32.0f + 120.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        gScreenModeControlStorage.menuTexts[count + 1] = messageShowEntry(0x28C, 4, 0xD0, 0xE8, -1, -1, 0, &position, 1.0f, 0, 0x6C000F3F);
        gScreenModeControlStorage.menuTextColors[count + 1] = 0x6C000F3F;
        gScreenModeControlStorage.menuTexts[count + 2] = -1;
        soundPlay(-1, 2, gScreenModeControlStorage.resultRows[1] == 0 ? 5 : 6);
    }
    gScreenModeControlStorage.screenMode = 0x12;
    gsFlagBlockBSet(1);
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu006", func_00A92240);

/* Opens the menu shown before a stage (screen 0x0E); the fourth entry is only there for some stages. */
void stageStartMenuOpen(void)
{
    s32 i;

    placedRecordFadeOutRange(0x2A, 0x49);
    messageShowEntry(0x28D, 5, 0x60, 0x84, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (i = 0; i < 3; i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x28E + i, 5, 0x30, 0xC8 + i * 0x28, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
    }
    /* Not sure: the fourth entry is left out when the stage text starts with 'N'. */
    if (D_00ABCEA0[D_00ABCE90[0x12B + gScreenModeControlStorage.stageNumber]] == 'N') {
        gScreenModeControlStorage.menuTexts[3] = -1;
    } else {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x28E + i, 5, 0x30, 0xC8 + i * 0x28, -1, -1, 0, 0, 2.0f, 0, 0x80272F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x80272F5F;
        gScreenModeControlStorage.menuTexts[4] = -1;
    }
    gScreenModeControlStorage.screenMode = 0xE;
    gScreenModeControlStorage.countdownTicks = 0;
    gsFlagBlockBSet(1);
}

/* The menu before a stage: start it, back to the stage menu, leave, or show a random hint. */
void stageStartMenuUpdate(void)
{
    s16 choice;
    s16 entry;
    Vector4 position;

    choice = func_00A96B80(-0x10, 0x38, 1, D_00ABCEA0[D_00ABCE90[0x12B + gScreenModeControlStorage.stageNumber]] == 'N' ? 3 : 4, 0);
    switch (choice) {
    case -3:
        messageCloseKind(0xC);
        entry = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.soundTestIndex];
        position.x = gScreenModeControlStorage.textX[entry] + gScreenModeControlStorage.textWidth[entry] - 20.0f;
        position.y = gScreenModeControlStorage.soundTestIndex * 40.0f + 200.0f + 20.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        if (gScreenModeControlStorage.soundTestIndex != 3) {
            messageShowEntry(0x292 + gScreenModeControlStorage.soundTestIndex, 0xC, 0x100, 0xE0, -1, -1, 0, &position, 1.0f, 0, -1);
        } else {
            messageShowEntry(0x12B + gScreenModeControlStorage.stageNumber, 0xC, 0xE8, 0xE0, -1, -1, 0, &position, 1.0f, 0, -1);
        }
        break;
    case 0:
        boardLoadStart(gScreenModeControlStorage.stageNumber, 1);
        gsFlagBlockBSet(0);
        gScreenModeControlStorage.modeBits |= 0x10000;
        break;
    case 1:
        func_00A91330(0x10, -1);
        menuCursorInit(0);
        break;
    case 2:
        func_00A8E110();
        gsFlagBlockBSet(0);
        break;
    case 3:
        choice = -2;
        ov04CallEntryRoutine(Get_Rnd(0, 0x1C) + 0x1D9);
        break;
    }
    if (choice >= 0) {
        messageCloseKind(5);
        messageCloseKind(0xC);
        placedRecordFadeOutRange(0x6B, 0x7D);
        gsFlagBlockBSet(0);
    }
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu006", func_00A92B68);

/* Waits for the confirm or start button, then closes the screen and starts a 120-frame countdown. */
void screenContinueOnButton(void)
{
    if (gMovieAutoSelectFlags & 0x8200000) {
        messageCloseKind(0x21);
        placedRecordFadeOutRange(0x1A, 0x29);
        placedRecordFadeOutRange(0x2A, 0x49);
        soundPlay(-1, 5, 2);
        screenCountdownStart(0x78);
        gsFlagBlockBSet(0);
    }
}

void testPlayPauseMenuOpen(void);

/* Opens the pause menu (screen 0x0A); while test playing an edited board, the test play version. */
void pauseMenuOpen(void)
{
    s32 lane;
    s32 i;

    for (lane = 0; lane < 4; lane++) {
        gScreenModeControlStorage.liftPad[lane] = gOptionWords.liftPad[lane];
    }
    if (gScreenModeControlStorage.modeBits & 4) {
        testPlayPauseMenuOpen();
        return;
    }
    messageShowEntry(0x295, 2, 0x80, 0x30, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (i = 0; i < (gMasterCodeActive == 1 ? 7 : 6); i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x296 + i, 2, 0x30, 0x64 + i * 0x28, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
    }
    gScreenModeControlStorage.menuTexts[i] = -1;
    gScreenModeControlStorage.screenMode = 0xA;
    soundPlay(-1, 5, 0x1A);
    gsFlagBlockBSet(1);
}

/* The pause menu: continue, retry, stage select, leave and three more entries (a seventh with the master code). */
void pauseMenuUpdate(void)
{
    s16 choice;
    s16 entry;
    Vector4 position;

    if (gScreenModeControlStorage.modeBits & 4) {
        testPlayPauseMenuUpdate();
        return;
    }
    choice = func_00A96B80(-0x10, 0x38, 1, gMasterCodeActive == 1 ? 7 : 6, 1);
    switch (choice) {
    case -1:
        gScreenModeControlStorage.screenMode = 9;
        gsFlagBlockBSet(0);
        gScreenModeControlStorage.modeBits &= ~1;
        break;
    case -3:
        messageCloseKind(0xC);
        entry = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.soundTestIndex];
        position.x = gScreenModeControlStorage.textX[entry] + gScreenModeControlStorage.textWidth[entry] - 16.0f;
        position.y = gScreenModeControlStorage.soundTestIndex * 40.0f + 20.0f + 100.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        messageShowEntry(0x29D + gScreenModeControlStorage.soundTestIndex, 0xC, 0xE0, 0xC0, -1, -1, 0, &position, 1.0f, 0, -1);
        break;
    case 0:
        gScreenModeControlStorage.screenMode = 9;
        gScreenModeControlStorage.modeBits &= ~1;
        break;
    case 1:
        boardLoadStart(gScreenModeControlStorage.stageNumber, 1);
        gsFlagBlockBSet(0);
        gScreenModeControlStorage.modeBits |= 0x10000;
        break;
    case 2:
        func_00A91330(0xC, -1);
        menuCursorInit(0);
        break;
    case 3:
        func_00A94188(gScreenModeControlStorage.screenMode);
        menuCursorInit(1);
        break;
    case 4:
        ov04EnterMode24();
        menuCursorInit(1);
        break;
    case 5:
        func_00A8E110();
        gsFlagBlockBSet(0);
        break;
    case 6:
        func_00A886B0(1);
        break;
    }
    if (choice >= -1) {
        messageCloseKind(2);
        messageCloseKind(0xC);
        gsFlagBlockBSet(0);
        if (choice == -1 || choice == 0) {
            gScreenModeControlStorage.inputDelayTicks = 20;
        }
    }
}

/* Opens the pause menu of a test play (an edited board). */
void testPlayPauseMenuOpen(void)
{
    s32 i;

    messageShowEntry(0x2A4, 2, 0x80, 0x30, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (i = 0; i < 5; i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x2A5 + i, 2, 0x30, 0x64 + i * 0x28, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
    }
    gScreenModeControlStorage.menuTexts[i] = -1;
    gScreenModeControlStorage.screenMode = 0xA;
    soundPlay(-1, 5, 0x1A);
    gsFlagBlockBSet(1);
}

/* The pause menu of a test play: continue, restart the test (if the board has a kind C cell) and three more entries. */
void testPlayPauseMenuUpdate(void)
{
    s16 choice;
    s16 entry;
    Vector4 position;

    choice = func_00A96B80(-0x10, 0x38, 1, 5, 1);
    switch (choice) {
    case -3:
        messageCloseKind(0xC);
        entry = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.soundTestIndex];
        position.x = gScreenModeControlStorage.textX[entry] + gScreenModeControlStorage.textWidth[entry] - 16.0f;
        position.y = gScreenModeControlStorage.soundTestIndex * 40.0f + 20.0f + 100.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        messageShowEntry(0x2AA + gScreenModeControlStorage.soundTestIndex, 0xC, 0xF0, 0xC0, -1, -1, 0, &position, 1.0f, 0, -1);
        break;
    case -1:
    case 0:
        gScreenModeControlStorage.screenMode = 9;
        gsFlagBlockBSet(0);
        gScreenModeControlStorage.modeBits &= ~1;
        break;
    case 1:
        if (boardLacksKindC() != 1) {
            gScreenModeControlStorage.screenMode = 9;
            actorTableRemoveRange(-1, -1);
            func_00A87A98();
            gScreenModeControlStorage.modeBits |= 4;
            gsFlagBlockBSet(0);
        }
        break;
    case 2:
        func_00A94188(gScreenModeControlStorage.screenMode);
        menuCursorInit(1);
        break;
    case 3:
        ov04EnterMode24();
        menuCursorInit(1);
        break;
    case 4:
        func_00A886B0(1);
        break;
    }
    if (choice >= -1) {
        messageCloseKind(2);
        messageCloseKind(0xC);
        gsFlagBlockBSet(0);
        if (choice == -1 || choice == 0) {
            gScreenModeControlStorage.inputDelayTicks = 20;
        }
    }
}


void ov04EnterModeD(void)
{
  gScreenModeControlStorage.screenMode = 0xD;
  gScreenModeControlStorage.countdownTicks = 0;
  func_00A989B0(0x389, 0x2A, 0x150, 0x160, 0x20, 0, -1, 1.0f);
  func_00A989B0(0x38A, 0x2F, 0x150, 0x180, 0x20, 0, -1, 1.0f);
  func_00A989B0(0x38B, 0x34, 0x130, 0x1A2, 0x20, 0, -1, 1.0f);
  soundPlay(-1, 5, 0x1A);
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu006", func_00A93C88);

INCLUDE_ASM("asm/nonmatchings/ov04/tu006", func_00A94188);

INCLUDE_ASM("asm/nonmatchings/ov04/tu006", func_00A94560);

/* Opens the board editor menu (screen 0x1A). */
void editorMenuOpen(void)
{
    s32 i;

    messageCloseKind(0x12);
    messageCloseKind(0x15);
    messageShowEntry(0x2D4, 6, 0x60, 0x18, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (i = 0; i < (gMasterCodeActive == 1 ? 8 : 6); i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x2D5 + i, 6, 0x18, 0x50 + i * 0x24, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
    }
    gScreenModeControlStorage.menuTexts[i] = -1;
    gScreenModeControlStorage.screenMode = 0x1A;
    gScreenModeControlStorage.modeBits |= 0x2000000;
    gsFlagBlockBSet(1);
}

/* The board editor menu: test play (if the board has a kind C cell), the two stage lists, the board text, mode 21
   and three more entries. */
void editorMenuUpdate(void)
{
    s16 choice;
    s16 entry;
    Vector4 position;

    choice = func_00A96B80(-0x10, 0x38, 1, gMasterCodeActive == 1 ? 8 : 6, 1);
    switch (choice) {
    case -3:
        messageCloseKind(0xC);
        entry = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.soundTestIndex];
        position.x = gScreenModeControlStorage.textX[entry] + gScreenModeControlStorage.textWidth[entry] - 20.0f;
        position.y = gScreenModeControlStorage.soundTestIndex * 36.0f + 20.0f + 80.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        messageShowEntry(0x2DD + gScreenModeControlStorage.soundTestIndex, 0xC, 0x100, 0xC0, -1, -1, 0, &position, 1.0f, 0, -1);
        break;
    case -1:
        gScreenModeControlStorage.screenMode = 0x19;
        effectRestartFromTable();
        gsFlagBlockBSet(0);
        break;
    case 0:
        if (boardLacksKindC() == 1) {
            gScreenModeControlStorage.screenMode = 0x19;
            effectRestartFromTable();
            gsFlagBlockBSet(0);
        } else {
            gScreenModeControlStorage.screenMode = 9;
            gScreenModeControlStorage.modeBits |= 0x10000;
            actorTableRemoveRange(0, 3);
            func_00A87A98();
            gScreenModeControlStorage.modeBits |= 4;
            gsFlagBlockBSet(0);
        }
        break;
    case 1:
        func_00A91330(0x1D, gMasterCodeActive == 1 ? -1 : 8);
        menuCursorInit(0);
        break;
    case 2:
        func_00A91330(0x1F, gMasterCodeActive == 1 ? -1 : 8);
        menuCursorInit(0);
        break;
    case 3:
        func_00A94188(gScreenModeControlStorage.screenMode);
        menuCursorInit(1);
        break;
    case 4:
        ov04EnterMode23();
        menuCursorInit(1);
        break;
    case 5:
        func_00A8F780();
        menuCursorInit(1);
        break;
    case 6:
        ov04EnterMode20();
        menuCursorInit(0);
        break;
    case 7:
        ov04EnterMode21();
        menuCursorInit(0);
        break;
    }
    if (choice >= -1) {
        messageCloseKind(6);
        messageCloseKind(0xC);
    }
}

/* Opens the editor tools menu (screen 0x1B), nine entries in four colour groups. */
void editorToolsMenuOpen(void)
{
    s32 i;

    messageCloseKind(0x12);
    messageCloseKind(0x15);
    messageShowEntry(0x2E5, 7, 0x60, 0x18, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (i = 0; i < 3; i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x2E6 + i, 7, 0x18, 0x50 + i * 0x24, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
    }
    for (i = 3; i < 5; i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x2E6 + i, 7, 0x18, 0x50 + i * 0x24, -1, -1, 0, 0, 2.0f, 0, 0x8027274F);
        gScreenModeControlStorage.menuTextColors[i] = 0x8027274F;
    }
    for (i = 5; i < 7; i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x2E6 + i, 7, 0x18, 0x50 + i * 0x24, -1, -1, 0, 0, 2.0f, 0, 0x804F2727);
        gScreenModeControlStorage.menuTextColors[i] = 0x804F2727;
    }
    for (i = 7; i < 9; i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x2E6 + i, 7, 0x18, 0x50 + i * 0x24, -1, -1, 0, 0, 2.0f, 0, 0x80274F27);
        gScreenModeControlStorage.menuTextColors[i] = 0x80274F27;
    }
    gScreenModeControlStorage.menuTexts[i] = -1;
    gScreenModeControlStorage.screenMode = 0x1B;
    gScreenModeControlStorage.modeBits |= 0x2000000;
    gsFlagBlockBSet(1);
}

/* The editor tools menu: entries 3..8 call func_00A86C40 with a kind each; not sure what the first three do. */
void editorToolsMenuUpdate(void)
{
    s16 choice;
    s16 entry;
    Vector4 position;

    choice = func_00A96B80(-0x10, 0x38, 1, 9, 1);
    switch (choice) {
    case -1:
        gScreenModeControlStorage.screenMode = 0x19;
        effectRestartFromTable();
        gsFlagBlockBSet(0);
        break;
    case -3:
        messageCloseKind(0xC);
        entry = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.soundTestIndex];
        position.x = gScreenModeControlStorage.textX[entry] + gScreenModeControlStorage.textWidth[entry] - 20.0f;
        position.y = gScreenModeControlStorage.soundTestIndex * 36.0f + 20.0f + 80.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        messageShowEntry(0x2EF + gScreenModeControlStorage.soundTestIndex, 0xC, 0x100, 0xC0, -1, -1, 0, &position, 1.0f, 0, -1);
        gsFlagBlockBSet(0);
        break;
    case 0:
        func_00A95758();
        break;
    case 1:
        func_00A864A8(0);
        gScreenModeControlStorage.screenMode = 0x19;
        gsFlagBlockBSet(0);
        break;
    case 2:
        actorTableRemoveRange(0, 3);
        gScreenModeControlStorage.screenMode = 0x19;
        gsFlagBlockBSet(0);
        break;
    case 3:
        func_00A86C40(3);
        break;
    case 4:
        func_00A86C40(1);
        break;
    case 5:
        func_00A86C40(0);
        break;
    case 6:
        func_00A86C40(2);
        break;
    case 7:
        func_00A86C40(5);
        break;
    case 8:
        func_00A86C40(4);
        break;
    }
    if (choice >= -1 && choice <= 2) {
        messageCloseKind(7);
        messageCloseKind(0xC);
    }
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu006", func_00A95758);

INCLUDE_ASM("asm/nonmatchings/ov04/tu006", func_00A958F8);


void ov04EnterMode24(void)
{
  messageShowEntry(0x2FC, 0x19, 0x60, 0x10, -1, -1, 0, 0, 2.0f, 4, 0x74003F2F);
  messageShowEntry(0x1A3, 0x1A, 0x10, 0x40, -1, -1, 0, 0, 1.0f, 5, -1);
  gScreenModeControlStorage.screenMode = 0x24;
  gScreenModeControlStorage.countdownTicks = 0;
}

/* Steps through the help pages with a button (page in countdownTicks); cancel goes back to the pause menu. */
void helpPagesUpdate(void)
{
    Vector4 position;

    if (gPadDataPressed[0] & gScreenModeControlStorage.cancelButtons) {
        messageCloseKind(0x19);
        messageCloseKind(0x1A);
        pauseMenuOpen();
        menuCursorInit(1);
        return;
    }
    if (gPadDataPressed[0] & D_00AADE0A) {
        soundPlay(-1, 5, 2);
        switch (gScreenModeControlStorage.countdownTicks) {
        case 0:
            messageCloseKind(0x1A);
            messageShowEntry(0x1A4, 0x1A, 0x10, 0x40, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
            break;
        case 1:
            messageCloseKind(0x1A);
            messageShowEntry(0x1A5, 0x1A, 0x10, 0x40, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
            break;
        case 2:
            messageCloseKind(0x1A);
            messageShowEntry(0x1A6, 0x1A, 0x10, 0x40, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
            break;
        case 3:
            messageCloseKind(0x19);
            messageCloseKind(0x1A);
            position.x = 160.0f;
            position.y = 24.0f;
            messageShowEntry(0x1A9, 0x19, 0x30, 0xA0, -1, -1, 0, &position, 1.0f, 1, 0x70272F5F);
            position.x = 40.0f;
            position.y = 24.0f;
            messageShowEntry(0x1A8, 0x19, 0x10, 0x50, -1, -1, 0, &position, 1.0f, 1, 0x70272F5F);
            position.x = 352.0f;
            position.y = 32.0f;
            messageShowEntry(0x1AA, 0x19, 0x100, 0x90, -1, -1, 0, &position, 1.0f, 1, 0x70272F5F);
            position.x = 248.0f;
            position.y = 24.0f;
            messageShowEntry(0x1A7, 0x19, 0xF0, 0x40, -1, -1, 0, &position, 1.0f, 1, 0x70272F5F);
            position.x = 96.0f;
            position.y = 432.0f;
            messageShowEntry(0x1AB, 0x19, 0x40, 0x100, -1, -1, 0, &position, 1.0f, 1, 0x70272F5F);
            break;
        case 4:
            messageCloseKind(0x19);
            pauseMenuOpen();
            menuCursorInit(1);
            break;
        }
        gScreenModeControlStorage.countdownTicks++;
    }
}

void ov04EnterMode23(void)
{
  messageShowEntry(0x2FB, 0x16, 0x40, 0x10, -1, -1, 0, 0, 2.0f, 4, 0x74003F2F);
  messageShowEntry(0x1AC, 0x17, 0x10, 0x40, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
  gScreenModeControlStorage.screenMode = 0x23;
  gScreenModeControlStorage.countdownTicks = 0;
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu006", func_00A96300);

/* The text buffer ov04ProcessEntry fills (empty when the entry was not found). */
extern char *ov04NotFoundFlagPtr;
/* Not sure: the converted and the saved copy of that text. */
extern char *D_00AA909C;
extern char *D_00AA9098;
void ov04ProcessEntry(s16 searchKey, char *text);
void textFormatWrapped(unsigned char *source, char *dest);
char *strcpy(char *dest, const char *source);

/* Enters screen 0x20: shows the board text read with ov04ProcessEntry, wrapped by textFormatWrapped. */
void ov04EnterMode20(void)
{
    ov04ProcessEntry(0, ov04NotFoundFlagPtr);
    if (strlen(ov04NotFoundFlagPtr) == 0) {
        messageCloseKind(0x12);
        messageCloseKind(0x15);
        messageShowEntry(0x2FD, 0xA, 0x70, 8, -1, -1, 0, 0, 1.0f, 4, 0x80005F2F);
        messageShowEntry(0x2FF, 0xA, 0x10, 0x15C, -1, -1, 0, 0, 1.0f, 4, 0x802F4F5F);
        gScreenModeControlStorage.screenMode = 0x20;
        return;
    }
    textFormatWrapped(ov04NotFoundFlagPtr, D_00AA909C);
    strcpy(D_00AA9098, ov04NotFoundFlagPtr);
    messageCloseKind(0x12);
    messageCloseKind(0x15);
    messageShowEntry(0x2FD, 0xA, 0x70, 8, -1, -1, 0, 0, 1.0f, 4, 0x80005F2F);
    func_00AA2D28(D_00AA909C, 0xA, 0x10, 0x38, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
    messageShowEntry(0x300, 0xA, 0x20, 0x15C, -1, -1, 0, 0, 1.0f, 4, 0x802F4F5F);
    gScreenModeControlStorage.screenMode = 0x20;
    gsFlagBlockBSet(1);
}

/* Screen 0x20: confirm or start goes back to the editor. */
void ov04Mode20Update(void)
{
    if (gMovieAutoSelectFlags & 0x8200000) {
        gScreenModeControlStorage.screenMode = 0x19;
        messageCloseKind(0xA);
        gsFlagBlockBSet(0);
    }
}


void ov04EnterMode21(void) {
    messageShowEntry(0x2FE, 0xB, 0x40, 0x10, -1, -1, 0, 0, 1.0f, 4, 0x74003F2F);
    messageShowEntry(0x24C, 0xB, 8, 0x40, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
    gScreenModeControlStorage.screenMode = 0x21;
    gsFlagBlockBSet(1);
}

/* Screen 0x21: confirm or start goes back to the editor. */
void ov04Mode21Update(void)
{
    if (gMovieAutoSelectFlags & 0x8200000) {
        gScreenModeControlStorage.screenMode = 0x19;
        messageCloseKind(0xB);
        gsFlagBlockBSet(0);
    }
}

void ov04SlotsClearUpper(void)
{
    s32 i;

    for (i = 31; i >= 0; i--) {
        gScreenModeControlStorage.buttonHistory[i] = 0;
    }
}

/* Pushes a pressed pad button onto the button history. */
void buttonHistoryPush(s16 button)
{
    s32 i;

    for (i = 31; i > 0; i--) {
        gScreenModeControlStorage.buttonHistory[i] = gScreenModeControlStorage.buttonHistory[i - 1];
    }
    gScreenModeControlStorage.buttonHistory[0] = button;
}

/* Returns 1 when the newest pad buttons of the button history spell code,
 * read from its last character backwards; characters without a button are
 * skipped. Not sure which pad button each letter stands for. */
s32 buttonHistoryMatches(const char *code)
{
    unsigned int i;

    for (i = 0; i < strlen(code); i++) {
        switch (code[strlen(code) - i - 1]) {
        case 'L':
            if (gScreenModeControlStorage.buttonHistory[i] != 0x4) {
                return 0;
            }
            break;
        case 'R':
            if (gScreenModeControlStorage.buttonHistory[i] != 0x8) {
                return 0;
            }
            break;
        case 'U':
            if (gScreenModeControlStorage.buttonHistory[i] != 0x1000) {
                return 0;
            }
            break;
        case 'D':
            if (gScreenModeControlStorage.buttonHistory[i] != 0x4000) {
                return 0;
            }
            break;
        case 'Z':
            if (gScreenModeControlStorage.buttonHistory[i] != 0x2) {
                return 0;
            }
            break;
        case 'S':
            if (gScreenModeControlStorage.buttonHistory[i] != 0x100) {
                return 0;
            }
            break;
        case '6':
            if (gScreenModeControlStorage.buttonHistory[i] != 0x20) {
                return 0;
            }
            break;
        case '2':
            if (gScreenModeControlStorage.buttonHistory[i] != 0x40) {
                return 0;
            }
            break;
        case '8':
            if (gScreenModeControlStorage.buttonHistory[i] != 0x10) {
                return 0;
            }
            break;
        case '4':
            if (gScreenModeControlStorage.buttonHistory[i] != 0x80) {
                return 0;
            }
            break;
        }
    }
    return 1;
}

void ov04SlotsClearLower(void)
{
    s32 i;

    for (i = 10; i >= 0; i--) {
        gScreenModeControlStorage.slots[i] = 0;
    }
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu006", func_00A96B80);

void menuCursorInit(s16 mode)
{
    s32 i;
    s16 entries;
    f32 width = -1.0f;

    gScreenModeControlStorage.menuColumn = -1;
    gScreenModeControlStorage.soundTestIndex = -1;
    soundPlay(-1, 5, 4);
    switch (gScreenModeControlStorage.screenMode) {
    case 4:
        gScreenModeControlStorage.soundTestIndex = mode == 1 ? gScreenModeControlStorage.slots[0] : 0;
        break;
    case 5:
        gScreenModeControlStorage.soundTestIndex = mode == 1 ? gScreenModeControlStorage.slots[1] : 0;
        break;
    case 22:
        gScreenModeControlStorage.soundTestIndex = mode == 1 ? gScreenModeControlStorage.slots[2] : 0;
        break;
    case 10:
        gScreenModeControlStorage.soundTestIndex = mode == 1 ? gScreenModeControlStorage.slots[7] : 0;
        break;
    case 14:
        gScreenModeControlStorage.soundTestIndex = mode == 1 ? gScreenModeControlStorage.slots[6] : 0;
        break;
    case 18:
        gScreenModeControlStorage.soundTestIndex = mode == 1 ? gScreenModeControlStorage.slots[5] : 0;
        break;
    case 23:
        gScreenModeControlStorage.soundTestIndex = mode == 1 ? gScreenModeControlStorage.slots[8] : 0;
        break;
    case 26:
        gScreenModeControlStorage.soundTestIndex = mode == 1 ? gScreenModeControlStorage.slots[9] : 0;
        break;
    case 27:
        gScreenModeControlStorage.soundTestIndex = mode == 1 ? gScreenModeControlStorage.slots[10] : 0;
        break;
    case 6:
    case 11:
    case 15:
    case 19:
    case 28:
    case 30:
        gScreenModeControlStorage.soundTestIndex = mode == 1 ? gScreenModeControlStorage.slots[3] : gScreenModeControlStorage.stageGroup;
        break;
    case 7:
    case 12:
    case 16:
    case 20:
    case 29:
    case 31:
        gScreenModeControlStorage.soundTestIndex = mode == 1 ? gScreenModeControlStorage.slots[4] : gScreenModeControlStorage.stageNumber % 10;
        break;
    }
    for (i = 0; i < 12 && gScreenModeControlStorage.menuTexts[i] != -1; i++) {
    }
    entries = i;
    if (gScreenModeControlStorage.screenMode == 4 || gScreenModeControlStorage.screenMode == 10 ||
        gScreenModeControlStorage.screenMode == 26 || gScreenModeControlStorage.screenMode == 27) {
        for (i = 0; i < entries; i++) {
            if (width <= gScreenModeControlStorage.textWidth[gScreenModeControlStorage.menuTexts[i]]) {
                width = gScreenModeControlStorage.textWidth[gScreenModeControlStorage.menuTexts[i]];
            }
        }
        for (i = 0; i < entries; i++) {
            gScreenModeControlStorage.textWidth[gScreenModeControlStorage.menuTexts[i]] = width;
        }
    }
    for (i = 0; i < entries; i++) {
        gScreenModeControlStorage.menuTextColors[i] = colorScale(gScreenModeControlStorage.menuTextColors[i],
            (entries * 1.5f - i) / (entries * 1.5f));
        stepStateSetFirstTag(&gScreenModeControlStorage.messageTable.messages[gScreenModeControlStorage.menuTexts[i]].step,
            gScreenModeControlStorage.menuTextColors[i]);
    }
}
