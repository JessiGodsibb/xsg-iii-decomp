/*
 * OV04 original TU 6: 0x00a90940..0x00a974e0 (38 functions)
 */
#include "common.h"
#include "ov04/screen_mode_control.h"
#include "ov04/option_state.h"
#include "ov04/placed_record.h"
#include "ov04/effect_record.h"
#include "ov04/get_019.h"
#include "ov04/libc.h"
#include "ov04/tu002.h"
#include "ov04/tu004.h"
#include "ov04/tu005.h"
#include "ov04/tu006.h"
#include "ov04/tu008.h"
#include "ov04/tu007.h"
#include "ov04/tu014.h"
#include "ov04/tu020.h"
#include "ov04/pad.h"
#include "ov04/tu003.h"
#include "ov04/tu011.h"
#include "ov04/tu012.h"
#include "ov04/tu013.h"
#include "ov04/tu021.h"
#include "ov04/main_calls.h"

typedef int s32;
typedef long long s64;


void pauseMenuOpen(void);


extern signed char gMasterCodeActive;

/* The text table: D_00ABCEA0 + D_00ABCE90[entry] is the text of entry. */
void boardTitleInputOpen(void);
s16 menuCursorUpdate(s16, s16, s16, s16, signed char);
void stepStateSetFirstTag(TextStep *step, s32 tag);
void ov04EnterMode24(void);
void testPlayPauseMenuUpdate(void);
void ov04EnterMode20(void);
void ov04EnterMode21(void);

extern unsigned char D_00AA4B60[];
extern unsigned char D_00AA4C08[];
s32 stageMilestoneCheck(signed char mode);

void stageStartMenuOpen(void);
void resultMenuOpen(void);

extern unsigned char D_00AA4EE8[];
extern unsigned char D_00AA4FE8[];
extern unsigned char D_00ABDD18[];


void stageGroupMenuOpen(s16 screenMode)
{
    s32 spacing;
    s32 count;
    s32 index;
    s32 text;

    if (gMasterCodeActive == 1) {
        count = 10;
        spacing = 32;
    } else {
        count = (gScreenModeControlStorage.unlockedStages == 8) ? 8 : 6;
        spacing = (gScreenModeControlStorage.unlockedStages == 8) ? 34 : 40;
    }
    messageShowEntry(0x26E, 8, 96, 32, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (index = 0; index < count && gEffectRecordBase->groupTexts[index][0] != 0; index++) {
        text = func_00AA2D28(gEffectRecordBase->groupTexts[index], 8, index * 8 + 32,
            index * spacing + 100, -1, -1, 0, 0, 2.0f, 0, 0x80272F5F);
        gScreenModeControlStorage.menuTexts[index] = text;
        gScreenModeControlStorage.menuTextColors[index] = 0x80272F5F;
        if (index >= gScreenModeControlStorage.unlockedStages) {
            /* The message index is the s16 the text functions take. */
            stepStateSetSecondaryScale(&gScreenModeControlStorage.messageTable.messages[(s16) text].step, 0.75f);
            {
                s16 randomX = Get_Rnd(0, 512);
                s16 randomY = Get_Rnd(0, 448);

                placedRecordSetup(index + 42, 74, randomX, randomY, 4.0f, 0, -1);
            }
            recordSetScaleXY(index + 42, 1.0f, 8.0f);
            recordSetOffsetXY(index + 42, 255.0f, Get_Rnd(4, 32));
            setRecordPosition(index + 42, index * 8 + 20, index * spacing + 116, 4.0f, 4.0f);
            gScreenModeControlStorage.menuTextColors[index] = 0x60272F5F;
        }
        if (indexBitRangeAllSet(index * 10, index * 10 + 9) == 1) {
            stepStateSetFirstTag(
                &gScreenModeControlStorage.messageTable.messages[gScreenModeControlStorage.menuTexts[index]].step,
                0x70275F5F);
            stepStateSetSecondaryScale(
                &gScreenModeControlStorage.messageTable.messages[gScreenModeControlStorage.menuTexts[index]].step,
                0.875f);
            {
                s16 randomX = Get_Rnd(0, 512);
                s16 randomY = Get_Rnd(0, 448);

                placedRecordSetup(index + 42, 73, randomX, randomY, 4.0f, 0, -1);
            }
            recordSetScaleXY(index + 42, 1.0f, 8.0f);
            recordSetOffsetXY(index + 42, 255.0f, Get_Rnd(4, 32));
            setRecordPosition(index + 42, index * 8 + 20, index * spacing + 116, 4.0f, 4.0f);
            gScreenModeControlStorage.menuTextColors[index] = 0x70275F5F;
        }
    }
    gScreenModeControlStorage.menuTexts[index] = -1;
    if (!gMasterCodeActive) {
        /* spacing * index (not index * spacing) for the original operand order. */
        gScreenModeControlStorage.menuTexts[index] = func_00AA2D28(gEffectRecordBase->groupTexts[8],
            8, index * 8 + 32, spacing * index + 100, -1, -1, 0, 0, 2.0f, 0, 0x80272F5F);
        gScreenModeControlStorage.menuTextColors[index] = 0x80272F5F;
        gScreenModeControlStorage.menuTexts[index + 1] = -1;
    }
    gEffectRecordBase->pairCount = index;
    gScreenModeControlStorage.countdownTicks = 0;
    gScreenModeControlStorage.returnScreenMode = gScreenModeControlStorage.screenMode;
    gScreenModeControlStorage.screenMode = screenMode;
    gsFlagBlockBSet(1);
}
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
    choice = menuCursorUpdate(-0x10, 0x38, 1, count, 1);
    switch (choice) {
    case -2:
        break;
    case -1:
        switch (gScreenModeControlStorage.screenMode) {
        case 6:
            mainMenuOpen();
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
        entry = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.x = gScreenModeControlStorage.textX[entry] + gScreenModeControlStorage.textWidth[entry] - 20.0f;
        position.y = gScreenModeControlStorage.menuCursor * spacing + 100.0f + 20.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        if (!gMasterCodeActive && ((count == 7 && gScreenModeControlStorage.menuCursor == 6) ||
            (count == 9 && gScreenModeControlStorage.menuCursor == 8))) {
            messageShowEntry(0x197, 0xC, 0x120, 0x60, -1, -1, 0, &position, 1.0f, 0, -1);
        } else {
            if (gScreenModeControlStorage.unlockedStages <= gScreenModeControlStorage.menuCursor) {
                messageShowEntry(0x199 + gScreenModeControlStorage.menuCursor, 0xC, 0x120, 0x60, -1, -1, 0, &position,
                                 1.0f, 0, -1);
            } else {
                messageShowEntry(0x18F + gScreenModeControlStorage.menuCursor, 0xC, 0x120, 0x60, -1, -1, 0, &position,
                                 1.0f, 0, -1);
            }
        }
        break;
    default:
        gScreenModeControlStorage.selectedStageGroup = choice;
        if (!gMasterCodeActive && ((count == 7 && gScreenModeControlStorage.menuCursor == 6) ||
            (count == 9 && gScreenModeControlStorage.menuCursor == 8))) {
            gScreenModeControlStorage.selectedStageGroup = 8;
        } else if (gScreenModeControlStorage.unlockedStages <= gScreenModeControlStorage.menuCursor) {
            soundPlay(-1, 5, 3);
            return;
        }
        switch (gScreenModeControlStorage.screenMode) {
        case 6:
            stageMenuOpen(7, gScreenModeControlStorage.selectedStageGroup);
            break;
        case 11:
            stageMenuOpen(12, gScreenModeControlStorage.selectedStageGroup);
            break;
        case 15:
            stageMenuOpen(16, gScreenModeControlStorage.selectedStageGroup);
            break;
        case 19:
            stageMenuOpen(20, gScreenModeControlStorage.selectedStageGroup);
            break;
        case 28:
            stageMenuOpen(29, gScreenModeControlStorage.selectedStageGroup);
            break;
        case 30:
            stageMenuOpen(31, gScreenModeControlStorage.selectedStageGroup);
            break;
        }
        menuCursorInit(0);
        if (gScreenModeControlStorage.selectedStageGroup == gScreenModeControlStorage.stageNumber / 10) {
            gScreenModeControlStorage.menuCursor = gScreenModeControlStorage.stageNumber % 10;
        } else {
            gScreenModeControlStorage.menuCursor = 0;
        }
        break;
    }
    if (choice >= -1) {
        messageCloseKind(8);
        messageCloseKind(0xC);
        placedRecordFadeOutRange(0x2A, 0x33);
    }
}

void stageMenuOpen(s32 screenModeArg, s32 groupArg)
{
    /* The do/while (0) only gives the code layout of the original. */
    do {
    /* Narrow the input copies locally to preserve the entry scheduling. */
    s16 group = groupArg;
    s16 screenMode = screenModeArg;
    char text[8];
    unsigned char *number;
    unsigned char *base;
    s32 index;
    /* A byte offset preserves the original cached-board address setup. */
    s32 cacheOffset;
    s32 last;
    s16 stage;
    ScreenModeControl *screen;
    __builtin_memcpy(text, D_00ABDD08, 4);

    screen = &gScreenModeControlStorage;
    if (group == -1) {
        screen->selectedStageGroup = screen->stageNumber / 10;
    } else {
        screen->selectedStageGroup = group;
    }
    base = D_00AA5130[0];
    for (index = 0, last = 9, cacheOffset = 80 * sizeof(BoardImage), number = base + 1;
         index < 10; cacheOffset += sizeof(BoardImage), number += sizeof(D_00AA5130[0]), index++) {
        D_00AA5130[index][0] = 0;
        strcpy(D_00AA5130[index], text);
        D_00AA5130[index][0] = index == last ? '1' : ' ';
        if (index != last) {
            D_00AA5130[index][1] = index + '1';
        } else {
            *number = '0';
        }
        if (gEffectRecordBase->groupCounts[gScreenModeControlStorage.selectedStageGroup] - 1 < index) {
            func_0030E3D0(D_00AA5130[index], D_00ABDD10);
        } else if (gScreenModeControlStorage.selectedStageGroup != 8) {
            func_0030E3D0(D_00AA5130[index], D_00ABCEA0 +
                D_00ABCE90[gScreenModeControlStorage.selectedStageGroup * 10 + index + 99]);
        } else {
            func_0030E3D0(D_00AA5130[index], ((BoardImage *) ((u8 *) gEntryCellTable + cacheOffset))[2].title);
        }
    }
    func_00AA2D28(gEffectRecordBase->groupTexts[gScreenModeControlStorage.selectedStageGroup],
        9, 28, 52, -1, -1, 0, 0, 2.0f, 0, 0x80005F2F);
    for (index = 0; index < 10; index++) {
        text[6] = index + '1';
        stage = gScreenModeControlStorage.selectedStageGroup * 10 + index;
        if ((unsigned short) stage < 5 || stage == 10 || stage == 11 || stage == 12 || stage == 14 || stage == 13) {
            gScreenModeControlStorage.menuTexts[index] = func_00AA2D28(D_00AA5130[index], 9,
                index * 8 + 40, index * 32 + 100, -1, -1, 0, 0, 2.0f, 0, 0x80273F5F);
            gScreenModeControlStorage.menuTextColors[index] = 0x80273F5F;
            if (indexBitTestSecond(gScreenModeControlStorage.selectedStageGroup * 10 + index) == 1) {
                stepStateSetSecondaryScale(&gScreenModeControlStorage.messageTable.messages[
                    gScreenModeControlStorage.menuTexts[index]].step, 0.75f);
                {
                    s16 randomX = Get_Rnd(0, 512);
                    s16 randomY = Get_Rnd(0, 448);

                    placedRecordSetup(index, 73, randomX, randomY, 4.0f, 0, -1);
                }
                recordSetScaleXY(index, 1.0f, 8.0f);
                recordSetOffsetXY(index, 255.0f, Get_Rnd(4, 32));
                setRecordPosition(index, index * 8 + 20, index * 32 + 116, 4.0f, 4.0f);
                gScreenModeControlStorage.menuTextColors[index] = 0x70273F5F;
            }
        } else {
            gScreenModeControlStorage.menuTexts[index] = func_00AA2D28(D_00AA5130[index], 9,
                index * 8 + 40, index * 32 + 100, -1, -1, 0, 0, 2.0f, 0, 0x80272F5F);
            gScreenModeControlStorage.menuTextColors[index] = 0x80272F5F;
            if (indexBitTestSecond(gScreenModeControlStorage.selectedStageGroup * 10 + index) == 1) {
                stepStateSetSecondaryScale(&gScreenModeControlStorage.messageTable.messages[
                    gScreenModeControlStorage.menuTexts[index]].step, 0.75f);
                {
                    s16 randomX = Get_Rnd(0, 512);
                    s16 randomY = Get_Rnd(0, 448);

                    placedRecordSetup(index, 73, randomX, randomY, 4.0f, 0, -1);
                }
                recordSetScaleXY(index, 1.0f, 8.0f);
                recordSetOffsetXY(index, 255.0f, Get_Rnd(4, 32));
                setRecordPosition(index, index * 8 + 20, index * 32 + 116, 4.0f, 4.0f);
                gScreenModeControlStorage.menuTextColors[index] = 0x60272F5F;
            }
        }
    }
    gScreenModeControlStorage.menuTexts[index] = -1;
    gScreenModeControlStorage.countdownTicks = 0;
    gScreenModeControlStorage.returnScreenMode = gScreenModeControlStorage.screenMode;
    gScreenModeControlStorage.screenMode = screenMode;
    if (gScreenModeControlStorage.selectedStageGroup >= 10) {
        gScreenModeControlStorage.selectedStageGroup = 0;
    }
    gScreenModeControlStorage.stageMenuCount = gEffectRecordBase->groupCounts[
        gScreenModeControlStorage.selectedStageGroup];
    gsFlagBlockBSet(1);
    } while (0);
}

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
    choice = menuCursorUpdate(-0x40, 0x38, 3, 10, 1);
    switch (choice) {
    case -2:
        break;
    case -1:
        switch (gScreenModeControlStorage.screenMode) {
        case 7:
            stageGroupMenuOpen(6);
            menuCursorInit(1);
            break;
        case 12:
            stageGroupMenuOpen(11);
            menuCursorInit(1);
            break;
        case 16:
            stageGroupMenuOpen(15);
            menuCursorInit(1);
            break;
        case 20:
            stageGroupMenuOpen(19);
            menuCursorInit(1);
            break;
        case 29:
            stageGroupMenuOpen(28);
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
        entry = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.vector.x = gScreenModeControlStorage.textX[entry] + gScreenModeControlStorage.textWidth[entry] - 20.0f;
        position.vector.y = gScreenModeControlStorage.menuCursor * 32.0f + 20.0f + 100.0f;
        position.vector.z = 0.0f;
        position.vector.w = 1.0f;
        switch (gScreenModeControlStorage.menuColumn) {
        case 0:
            messageShowEntry(0xC7 + gScreenModeControlStorage.selectedStageGroup * 10
                             + gScreenModeControlStorage.menuCursor,
                0xC, 0x120, 0x60, -1, -1, 0, &position.vector, 1.0f, 0, -1);
            break;
        case 1:
            func_00AA3EF0(gScreenModeControlStorage.selectedStageGroup * 10 + gScreenModeControlStorage.menuCursor,
                          D_00AA4EE8, 0x3D);
            func_00AA2D28(D_00AA4EE8, 0xC, 0x130, 0x60, -1, -1, 0, &position.vector, 1.0f, 0, -1);
            break;
        case 2:
            func_00AA40B0(gScreenModeControlStorage.selectedStageGroup * 10 + gScreenModeControlStorage.menuCursor,
                          D_00AA4FE8, 0x3D);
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
            if (boardLoadStageFile(-1, stage) == 1) {
                boardLoadStart(stage, 1);
                gsFlagBlockBSet(0);
            } else {
                func_00AA3998(D_00ABDD18);
            }
            break;
        case 29:
            if (boardLoadStageFile(-1, stage) == 1) {
                boardLoadStart(stage, 0);
                editorMenuOpen();
                menuCursorInit(1);
                gsFlagBlockBSet(0);
            } else {
                func_00AA3998(D_00ABDD18);
            }
            break;
        case 31:
            boardSaveStageFile(0, stage);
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
    if (stageMilestoneCheck(1) == 0) {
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

void resultMenuUpdate(void)
{
    /* Union reads preserve the original cursor-load scheduling. */
    union CursorAccess {
        s16 value;
    };
    s32 count;
    s16 red;
    s16 green;
    s16 blue;
    unsigned char *color;
    int *colorBase;
    s32 choice;
    s32 entry;
    Vector4 position;

    if (gScreenModeControlStorage.countdownTicks == 0) {
        count = 3;
    } else {
        count = 1;
    }
    /* The original addresses colour words from waveStep at +0x0C, with a +0x50 offset. */
    colorBase = &gScreenModeControlStorage.waveStep;
    color = (u8 *) ((count * (int) sizeof(int) + 0x50) + (u32) colorBase);
    red = color[0];
    green = color[1];
    blue = color[2];
    red = red + (191 - red) * __builtin_fabs((double) (127 - gScreenModeControlStorage.colorPulseFrame)) * 0.0078125;
    green = green + (191 - green) * __builtin_fabs((double) (127 - gScreenModeControlStorage.colorPulseFrame)) * 0.0078125;
    blue = blue + (191 - blue) * __builtin_fabs((double) (127 - gScreenModeControlStorage.colorPulseFrame)) * 0.0078125;
    if (gScreenModeControlStorage.menuTexts[count] != -1) {
        stepStateSetFirstTag(&gScreenModeControlStorage.messageTable.messages[gScreenModeControlStorage.menuTexts[count]].step,
            ((blue << 16) + (green << 8) + red) |
            (colorBase[((union CursorAccess *) &gScreenModeControlStorage.menuCursor)->value + 20] & 0xFF000000));
    }
    if (gScreenModeControlStorage.menuTexts[count + 1] != -1) {
        stepStateSetFirstTag(&gScreenModeControlStorage.messageTable.messages[gScreenModeControlStorage.menuTexts[count + 1]].step,
            ((blue << 16) + (green << 8) + red) |
            (colorBase[((union CursorAccess *) &gScreenModeControlStorage.menuCursor)->value + 20] & 0xFF000000));
    }
    choice = menuCursorUpdate(-0x10, 0x38, 1, count, 0);
    switch (choice) {
    case -3:
        messageCloseKind(0xC);
        entry = gScreenModeControlStorage.menuTexts[
            ((union CursorAccess *) &gScreenModeControlStorage.menuCursor)->value];
        position.y = ((union CursorAccess *) &gScreenModeControlStorage.menuCursor)->value * 40.0f + 20.0f + 280.0f;
        position.x = gScreenModeControlStorage.textX[entry] + gScreenModeControlStorage.textWidth[entry] - 20.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        if (count == 3) {
            messageShowEntry(0x287 + ((union CursorAccess *) &gScreenModeControlStorage.menuCursor)->value,
                0xC, 0x110, 0x130, -1, -1, 0, &position, 1.0f, 0, -1);
        } else {
            messageShowEntry(0x28B, 0xC, 0x110, 0x130, -1, -1, 0, &position, 1.0f, 0, -1);
        }
        break;
    case -2:
        break;
    case -1:
        break;
    case 0:
        if (stageMilestoneCheck(0) == 0) {
            boardLoadStart(gScreenModeControlStorage.stageNumber + 1, 1);
            gsFlagBlockBSet(0);
        }
        break;
    case 1:
        stageMenuOpen(20, -1);
        menuCursorInit(0);
        break;
    case 2:
        titleScreenOpen();
        gsFlagBlockBSet(0);
        break;
    }
    if (choice >= 0) {
        messageCloseKind(4);
        messageCloseKind(0xC);
        placedRecordFadeOutRange(0x6B, 0x7D);
    }
}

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

    choice = menuCursorUpdate(-0x10, 0x38, 1,
        D_00ABCEA0[D_00ABCE90[0x12B + gScreenModeControlStorage.stageNumber]] == 'N' ? 3 : 4, 0);
    switch (choice) {
    case -3:
        messageCloseKind(0xC);
        entry = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.x = gScreenModeControlStorage.textX[entry] + gScreenModeControlStorage.textWidth[entry] - 20.0f;
        position.y = gScreenModeControlStorage.menuCursor * 40.0f + 200.0f + 20.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        if (gScreenModeControlStorage.menuCursor != 3) {
            messageShowEntry(0x292 + gScreenModeControlStorage.menuCursor, 0xC, 0x100, 0xE0, -1, -1, 0, &position,
                             1.0f, 0, -1);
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
        stageMenuOpen(0x10, -1);
        menuCursorInit(0);
        break;
    case 2:
        titleScreenOpen();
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

/* 1 when the cleared stage ends a group or the game, or unlocks one; with mode 0 also shows its texts (screen 37). */
s32 stageMilestoneCheck(signed char mode)
{
    s32 result;
    s16 stage;

    result = 0;
    /* The do/while (0) is not in the logic: without it GCC schedules the prologue saves and the first constants
       differently from the original. */
    do {
        stage = gScreenModeControlStorage.stageNumber;
        if (stage == 89) {
            if (mode == 0) {
                recordTextShowEntry(0x38F, 0x1A, 0x1F, 0xC0, 0x1E, 1.0f, 0, -1);
                recordTextShowEntry(0x390, 0x2A, 0x54, 0xE0, 0x14, 0.6f, 0, -1);
                messageShowEntry(0x30A, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
            }
            result = 1;
        } else if (gScreenModeControlStorage.modeBits & 0x400000) {
            if (indexBitRangeAllSet(0, 59) == 1) {
                if (mode == 0) {
                    recordTextShowEntry(0x391, 0x1A, 0x1F, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x392, 0x2A, 0x54, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x303, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                }
                result = 1;
            } else if (indexBitRangeAllSet(0, 49) == 1 && gScreenModeControlStorage.stageNumber < 50) {
                if (mode == 0) {
                    recordTextShowEntry(0x393, 0x1A, 0x1F, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x394, 0x2A, 0x5E, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x304, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                    gScreenModeControlStorage.unlockedStages = 6;
                }
                result = 1;
            } else if (indexBitRangeAllSet(gScreenModeControlStorage.stageNumber - gScreenModeControlStorage.stageNumber % 10,
                gScreenModeControlStorage.stageNumber - gScreenModeControlStorage.stageNumber % 10 + 9) == 0) {
                if (gScreenModeControlStorage.stageNumber % 10 == 9) {
                    if (mode == 0) {
                        recordTextShowEntry(0x395, 0x1A, 0x6A, 0xC0, 0x1E, 1.0f, 0, -1);
                        recordTextShowEntry(0x396, 0x2A, 0x72, 0xE0, 0x14, 0.6f, 0, -1);
                        messageShowEntry(0x309, 0x21, 0x50, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                    }
                    result = 1;
                }
            } else if (indexBitRangeAllSet(0, gScreenModeControlStorage.unlockedStages * 10 - 1) == 0) {
                if (mode == 0) {
                    recordTextShowEntry(0x397, 0x1A, 0x1F, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x398, 0x2A, 0x5E, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x305, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                }
                result = 1;
            } else if (gScreenModeControlStorage.unlockedStages * 10 - 1 <= gScreenModeControlStorage.stageNumber / 10 * 10 + 9) {
                if (mode == 0) {
                    recordTextShowEntry(0x399, 0x1A, 0x1F, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x39A, 0x2A, 0x4A, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x306, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                }
                result = 1;
            } else if (indexBitRangeAllSet(gScreenModeControlStorage.stageNumber - gScreenModeControlStorage.stageNumber % 10,
                gScreenModeControlStorage.stageNumber - gScreenModeControlStorage.stageNumber % 10 + 9) == 1) {
                if (mode == 0) {
                    recordTextShowEntry(0x39B, 0x1A, 0x1F, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x39C, 0x2A, 0x5E, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x305, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                }
                result = 1;
            }
        } else if (gScreenModeControlStorage.stageNumber % 10 == 9) {
            if (indexBitRangeAllSet(gScreenModeControlStorage.stageNumber - gScreenModeControlStorage.stageNumber % 10,
                gScreenModeControlStorage.stageNumber - gScreenModeControlStorage.stageNumber % 10 + 9) == 0) {
                if (mode == 0) {
                    recordTextShowEntry(0x39D, 0x1A, 0x4C, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x39E, 0x2A, 0x5E, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x307, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                }
                result = 1;
            } else if (indexBitRangeAllSet(0, gScreenModeControlStorage.unlockedStages * 10 - 1) == 0) {
                if (mode == 0) {
                    recordTextShowEntry(0x39F, 0x1A, 0x4C, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x3A0, 0x2A, 0x5E, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x305, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                }
                result = 1;
            } else if (gScreenModeControlStorage.stageNumber >= gScreenModeControlStorage.unlockedStages * 10 - 1) {
                if (mode == 0) {
                    recordTextShowEntry(0x3A1, 0x1A, 0x4C, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x3A2, 0x2A, 0x4A, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x308, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                }
                result = 1;
            } else {
                if (mode == 0) {
                    recordTextShowEntry(0x3A3, 0x1A, 0x4C, 0xC0, 0x1E, 1.0f, 0, -1);
                    recordTextShowEntry(0x3A4, 0x2A, 0x72, 0xE0, 0x14, 0.6f, 0, -1);
                    messageShowEntry(0x308, 0x21, 0x28, 0x118, -1, -1, 0, 0, 2.0f, 5, 0x741F343F);
                }
                result = 1;
            }
        }
        if (mode == 0) {
            gScreenModeControlStorage.screenMode = 0x25;
            gScreenModeControlStorage.countdownTicks = 0;
            if (result == 1) {
                soundPlay(-1, 2, 4);
                soundDefaultSlotReset();
                gsFlagBlockBSet(1);
                placedRecordFadeOutRange(0x4A, 0x52);
                soundCueByKind(Get_Rnd(0, 3), 5);
            }
        }
    } while (0);

    return result;
}

/* Waits for the confirm or start button, then closes the screen and starts a 120-frame countdown. */
void screenContinueOnButton(void)
{
    if (D_4B3470[0].heldAndPressed & PAD_PRESSED(PAD_START | PAD_CIRCLE)) {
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
    choice = menuCursorUpdate(-0x10, 0x38, 1, gMasterCodeActive == 1 ? 7 : 6, 1);
    switch (choice) {
    case -1:
        gScreenModeControlStorage.screenMode = 9;
        gsFlagBlockBSet(0);
        gScreenModeControlStorage.modeBits &= ~1;
        break;
    case -3:
        messageCloseKind(0xC);
        entry = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.x = gScreenModeControlStorage.textX[entry] + gScreenModeControlStorage.textWidth[entry] - 16.0f;
        position.y = gScreenModeControlStorage.menuCursor * 40.0f + 20.0f + 100.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        messageShowEntry(0x29D + gScreenModeControlStorage.menuCursor, 0xC, 0xE0, 0xC0, -1, -1, 0, &position, 1.0f, 0,
                         -1);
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
        stageMenuOpen(0xC, -1);
        menuCursorInit(0);
        break;
    case 3:
        optionMenuOpen(gScreenModeControlStorage.screenMode);
        menuCursorInit(1);
        break;
    case 4:
        ov04EnterMode24();
        menuCursorInit(1);
        break;
    case 5:
        titleScreenOpen();
        gsFlagBlockBSet(0);
        break;
    case 6:
        boardEditorOpen(1);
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

    choice = menuCursorUpdate(-0x10, 0x38, 1, 5, 1);
    switch (choice) {
    case -3:
        messageCloseKind(0xC);
        entry = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.x = gScreenModeControlStorage.textX[entry] + gScreenModeControlStorage.textWidth[entry] - 16.0f;
        position.y = gScreenModeControlStorage.menuCursor * 40.0f + 20.0f + 100.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        messageShowEntry(0x2AA + gScreenModeControlStorage.menuCursor, 0xC, 0xF0, 0xC0, -1, -1, 0, &position, 1.0f, 0,
                         -1);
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
            boardPlayStart();
            gScreenModeControlStorage.modeBits |= 4;
            gsFlagBlockBSet(0);
        }
        break;
    case 2:
        optionMenuOpen(gScreenModeControlStorage.screenMode);
        menuCursorInit(1);
        break;
    case 3:
        ov04EnterMode24();
        menuCursorInit(1);
        break;
    case 4:
        boardEditorOpen(1);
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
  recordTextShowEntry(0x389, 0x2A, 0x150, 0x160, 0x20, 1.0f, 0, -1);
  recordTextShowEntry(0x38A, 0x2F, 0x150, 0x180, 0x20, 1.0f, 0, -1);
  recordTextShowEntry(0x38B, 0x34, 0x130, 0x1A2, 0x20, 1.0f, 0, -1);
  soundPlay(-1, 5, 0x1A);
}

extern unsigned char D_00AA4CB0[];

/* Screen 13, before and between play: the buttons assign the lift lanes to their controller, the camera moves
   freely; start restores the saved assignments and starts play. */
void stageReadyUpdate(void)
{
    u16 buttons[4] = {PAD_CIRCLE, PAD_CROSS, PAD_TRIANGLE, PAD_SQUARE};
    s16 record;
    s32 port;
    s32 lane;
    s32 changed = 0;
    s32 sum;
    f32 scaleDivisor = 100.0f;

    record = Get_Rnd(0, 16) + 42;
    recordSetScaleXY(record, Get_Rnd(50, 150) / scaleDivisor, 4.0f);
    record = Get_Rnd(0, 16) + 42;
    recordSetScaleXY(record, Get_Rnd(50, 150) / scaleDivisor, 4.0f);
    record = Get_Rnd(0, 8) + 74;
    recordSetScaleXY(record, Get_Rnd(50, 150) / 200.0f, 4.0f);
    if (D_4B3470[0].rightY > 0 || D_4B3470[0].rightX != 0
        || D_4B3470[0].leftY > 0 || D_4B3470[0].leftX != 0) {
        gScreenModeControlStorage.modeBits &= ~0x40;
    }
    for (port = 0; port < 2; port++) {
        s32 pressed = D_4B3470[port].pressed;

        for (lane = 0; lane < 4; lane++) {
            if (pressed & buttons[lane]) {
                gScreenModeControlStorage.liftPad[lane] = port;
                D_00AA4CB0[16 + lane * 8] = port + '1';
                gOptionWords.liftPad[lane] = port;
                if (gScreenModeControlStorage.countdownTicks == 0) {
                    gScreenModeControlStorage.countdownTicks = 1;
                }
                changed = 1;
            }
        }
    }
    if (changed == 1) {
        sum = gScreenModeControlStorage.liftPad[0] + gScreenModeControlStorage.liftPad[1]
            + gScreenModeControlStorage.liftPad[2] + gScreenModeControlStorage.liftPad[3];
        if (sum == 0 || sum == 4) {
            gScreenModeControlStorage.modeBits &= ~0x200000;
            globalVec3SetPreset(gScreenModeControlStorage.stageNumber / 10);
        } else {
            gScreenModeControlStorage.modeBits |= 0x200000;
            gScreenModeControlStorage.score[1] = 0;
            gScreenModeControlStorage.score[0] = 0;
            setGlobalVec3(127.0f, 127.0f, 127.0f);
        }
    }
    if (gScreenModeControlStorage.countdownTicks == 1) {
        func_00AA2D28(D_00AA4CB0, 30, 16, 48, -1, -1, 0, 0, 2.0f, 4, 0x802F4F5F);
        for (lane = 0; lane < 4; lane++) {
            gScreenModeControlStorage.liftPad[lane] = port;
            D_00AA4CB0[16 + lane * 8] = gOptionWords.liftPad[lane] + '1';
            if (gScreenModeControlStorage.countdownTicks == 0) {
                gScreenModeControlStorage.countdownTicks = 1;
            }
        }
        gScreenModeControlStorage.countdownTicks = 2;
    }
    if ((D_4B3470[0].heldAndPressed & (PAD_R2 | PAD_R1)) == (PAD_R2 | PAD_R1)) {
        transformSlotSetup(4, 44, &gScreenModeControlStorage.cameraFocus.vector, 0.5f);
        gTransformPool->slots[4].position.vector.w = 1.0f;
    } else {
        gTransformPool->slots[4].kind = -1;
    }
    if ((D_4B3470[0].pressed & PAD_SELECT) || (D_4B3470[1].pressed & PAD_SELECT)) {
        ov04CallEntryRoutine(Get_Rnd(0, 28) + 0x1D9);
    }
    if ((D_4B3470[0].pressed & PAD_START) || (D_4B3470[1].pressed & PAD_START)) {
        gScreenModeControlStorage.modeBits &= ~1;
        gScreenModeControlStorage.screenMode = 9;
        gScreenModeControlStorage.modeBits &= ~0x40;
        messageCloseKind(30);
        placedRecordFadeOutRange(42, 58);
        {
            s32 padIndex;

            for (padIndex = 0; padIndex < 4; padIndex++) {
                gScreenModeControlStorage.liftPad[padIndex] = gOptionWords.liftPad[padIndex];
            }
        }
        soundPlay(-1, 5, 26);
        gTransformPool->slots[4].kind = -1;
        gScreenModeControlStorage.inputDelayTicks = 20;
    }
}


/* Opens the options screen: the ten option names and their current values. */
void optionMenuOpen(s16 screenMode)
{
    s32 i;
    s32 padIndex;
    s32 option;
    s16 *valueText;
    signed char *pad;

    messageShowEntry(0x2AF, 3, 128, 8, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (i = 0; i < 10; i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(i + 0x2B1, 3, 16, 48 + i * 32, -1, -1, 0, 0, 2.0f, 0,
                                                                  0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
    }
    gScreenModeControlStorage.menuTexts[i] = -1;
    messageShowEntry(0x2B0, 13, 288, 248, -1, -1, 0, 0, 2.0f, 0, 0x803F3F5F);
    if (gOptionWords.flags & 0x200) {
        if (gOptionWords.flags & 0x400) {
            option = 1;
        } else {
            option = 0;
        }
    } else {
        option = 2;
    }
    gScreenModeControlStorage.optionValueTexts[0] = messageShowEntry(gOptionWords.reverseCameraX + 0x2C5,
        3, 224, 48, -1, -1, 0, 0, 2.0f, 0, -1);
    gScreenModeControlStorage.optionValueTexts[1] = messageShowEntry(gOptionWords.reverseCameraY + 0x2C5,
        3, 224, 80, -1, -1, 0, 0, 2.0f, 0, -1);
    gScreenModeControlStorage.optionValueTexts[2] = messageShowEntry(gOptionWords.cameraSpeed + 0x2C7,
        3, 224, 112, -1, -1, 0, 0, 2.0f, 0, -1);
    gScreenModeControlStorage.optionValueTexts[3] = messageShowEntry(
        gOptionWords.confirmButton != PAD_CIRCLE ? 0x2CB : 0x2CA, 3, 224, 144, -1, -1, 0, 0, 2.0f, 0, -1);
    gScreenModeControlStorage.optionValueTexts[4] = messageShowEntry(gOptionWords.flags & 0x1000 ? 0x2CD : 0x2CC,
        3, 224, 176, -1, -1, 0, 0, 2.0f, 0, -1);
    gScreenModeControlStorage.optionValueTexts[5] = messageShowEntry(option + 0x2CE,
        3, 224, 208, -1, -1, 0, 0, 2.0f, 0, -1);
    valueText = &gScreenModeControlStorage.optionValueTexts[6];
    pad = gOptionWords.liftPad;
    for (padIndex = 0; padIndex < 4; padIndex++) {
        *valueText++ = messageShowEntry(*pad++ + 0x2D1, 3, 224, 240 + padIndex * 32, -1, -1, 0, 0, 2.0f, 0, -1);
    }
    if (screenMode != -1) {
        gScreenModeControlStorage.returnScreenMode = gScreenModeControlStorage.screenMode;
    }
    gScreenModeControlStorage.screenMode = 23;
    gsFlagBlockBSet(1);
}

void optionMenuUpdate(void)
{
    s16 choice;
    s16 entry;
    s32 setting;
    Vector4 position;

    gScreenModeControlStorage.modeBits &= ~0x40;
    choice = menuCursorUpdate(-16, 56, 1, 10, 1);
    if (D_4B3470[0].pressed & PAD_TRIANGLE) {
        switch (gScreenModeControlStorage.menuCursor) {
        case 0:
            gOptionWords.reverseCameraX = 0;
            messageSlotsReset(gScreenModeControlStorage.optionValueTexts[0]);
            gScreenModeControlStorage.optionValueTexts[0] =
                messageShowEntry(gOptionWords.reverseCameraX + 0x2C5, 3, 224, 48,
                -1, -1, 0, 0, 2.0f, 0, -1);
            soundPlay(-1, 5, 2);
            break;
        case 1:
            gOptionWords.reverseCameraY = 0;
            messageSlotsReset(gScreenModeControlStorage.optionValueTexts[1]);
            gScreenModeControlStorage.optionValueTexts[1] =
                messageShowEntry(gOptionWords.reverseCameraY + 0x2C5, 3, 224, 80,
                -1, -1, 0, 0, 2.0f, 0, -1);
            soundPlay(-1, 5, 2);
            break;
        case 2:
            gOptionWords.cameraSpeed = 1;
            messageSlotsReset(gScreenModeControlStorage.optionValueTexts[2]);
            gScreenModeControlStorage.optionValueTexts[2] =
                messageShowEntry(gOptionWords.cameraSpeed + 0x2C7, 3, 224, 112,
                -1, -1, 0, 0, 2.0f, 0, -1);
            soundPlay(-1, 5, 2);
            break;
        case 3:
            gOptionWords.confirmButton = 0x20;
            gScreenModeControlStorage.cancelButtons = 0x40;
            messageSlotsReset(gScreenModeControlStorage.optionValueTexts[3]);
            gScreenModeControlStorage.optionValueTexts[3] = messageShowEntry(0x2CA, 3, 224, 144,
                -1, -1, 0, 0, 2.0f, 0, -1);
            soundPlay(-1, 5, 2);
            break;
        case 4:
            gOptionWords.flags |= 0x1000;
            messageSlotsReset(gScreenModeControlStorage.optionValueTexts[4]);
            gScreenModeControlStorage.optionValueTexts[4] = messageShowEntry(0x2CD, 3, 224, 176,
                -1, -1, 0, 0, 2.0f, 0, -1);
            soundPlay(-1, 5, 2);
            break;
        case 5:
            gOptionWords.flags |= 0x200;
            gOptionWords.flags &= ~0x400;
            messageSlotsReset(gScreenModeControlStorage.optionValueTexts[5]);
            gScreenModeControlStorage.optionValueTexts[5] = messageShowEntry(0x2CE, 3, 224, 208,
                -1, -1, 0, 0, 2.0f, 0, -1);
            soundPlay(-1, 5, 2);
            break;
        case 6:
        case 7:
        case 8:
        case 9:
            gOptionWords.liftPad[gScreenModeControlStorage.menuCursor - 6] = 0;
            messageSlotsReset(gScreenModeControlStorage.optionValueTexts[gScreenModeControlStorage.menuCursor]);
            gScreenModeControlStorage.optionValueTexts[gScreenModeControlStorage.menuCursor] =
                messageShowEntry(0x2D1, 3, 224, gScreenModeControlStorage.menuCursor * 32 + 48,
                    -1, -1, 0, 0, 2.0f, 0, -1);
            soundPlay(-1, 5, 2);
            break;
        }
        return;
    }
    switch (choice) {
    case -1:
        if (gScreenModeControlStorage.returnScreenMode == 4) {
            mainMenuOpen();
            menuCursorInit(1);
        }
        if (gScreenModeControlStorage.returnScreenMode == 10) {
            pauseMenuOpen();
            menuCursorInit(1);
        }
        if (gScreenModeControlStorage.returnScreenMode == 26) {
            editorMenuOpen();
            menuCursorInit(1);
        }
        break;
    case -3:
        messageCloseKind(12);
        entry = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.x = gScreenModeControlStorage.textX[entry] + gScreenModeControlStorage.textWidth[entry] - 20.0f;
        position.y = gScreenModeControlStorage.menuCursor * 32.0f + 20.0f + 48.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        messageShowEntry(gScreenModeControlStorage.menuCursor + 0x2BB, 12, 144, 376,
            -1, -1, 0, &position, 1.0f, 0, -1);
        break;
    case 0:
        gOptionWords.reverseCameraX = gOptionWords.reverseCameraX != 1;
        messageSlotsReset(gScreenModeControlStorage.optionValueTexts[0]);
        gScreenModeControlStorage.optionValueTexts[0] =
            messageShowEntry(gOptionWords.reverseCameraX + 0x2C5, 3, 224, 48,
            -1, -1, 0, 0, 2.0f, 0, -1);
        break;
    case 1:
        gOptionWords.reverseCameraY = gOptionWords.reverseCameraY != 1;
        messageSlotsReset(gScreenModeControlStorage.optionValueTexts[1]);
        gScreenModeControlStorage.optionValueTexts[1] =
            messageShowEntry(gOptionWords.reverseCameraY + 0x2C5, 3, 224, 80,
            -1, -1, 0, 0, 2.0f, 0, -1);
        break;
    case 2:
        gOptionWords.cameraSpeed = (gOptionWords.cameraSpeed + 1) % 3;
        messageSlotsReset(gScreenModeControlStorage.optionValueTexts[2]);
        gScreenModeControlStorage.optionValueTexts[2] = messageShowEntry(gOptionWords.cameraSpeed + 0x2C7, 3, 224, 112,
            -1, -1, 0, 0, 2.0f, 0, -1);
        break;
    case 3:
        gScreenModeControlStorage.cancelButtons = gOptionWords.confirmButton == 0x20 ? 0x20 : 0x40;
        gOptionWords.confirmButton = gOptionWords.confirmButton == 0x20 ? 0x40 : 0x20;
        messageSlotsReset(gScreenModeControlStorage.optionValueTexts[3]);
        gScreenModeControlStorage.optionValueTexts[3] =
            messageShowEntry(gOptionWords.confirmButton != 0x20 ? 0x2CB : 0x2CA, 3, 224, 144,
            -1, -1, 0, 0, 2.0f, 0, -1);
        break;
    case 4:
        if (gOptionWords.flags & 0x1000) {
            gOptionWords.flags &= ~0x1000;
        } else {
            gOptionWords.flags |= 0x1000;
        }
        messageSlotsReset(gScreenModeControlStorage.optionValueTexts[4]);
        gScreenModeControlStorage.optionValueTexts[4] =
            messageShowEntry((gOptionWords.flags & 0x1000) ? 0x2CD : 0x2CC, 3, 224, 176,
            -1, -1, 0, 0, 2.0f, 0, -1);
        break;
    case 5:
        if (gOptionWords.flags & 0x200) {
            if (gOptionWords.flags & 0x400) {
                gOptionWords.flags &= ~0x200;
                setting = 2;
            } else {
                gOptionWords.flags |= 0x400;
                setting = 1;
            }
        } else {
            gOptionWords.flags |= 0x200;
            gOptionWords.flags &= ~0x400;
            setting = 0;
        }
        messageSlotsReset(gScreenModeControlStorage.optionValueTexts[5]);
        gScreenModeControlStorage.optionValueTexts[5] = messageShowEntry(setting + 0x2CE, 3, 224, 208,
            -1, -1, 0, 0, 2.0f, 0, -1);
        ov04CallEntryRoutine(0x2D3);
        break;
    case 6:
    case 7:
    case 8:
    case 9:
        gOptionWords.liftPad[choice - 6] = 1 - gOptionWords.liftPad[choice - 6];
        messageSlotsReset(gScreenModeControlStorage.optionValueTexts[choice]);
        gScreenModeControlStorage.optionValueTexts[choice] = messageShowEntry(
            gOptionWords.liftPad[choice - 6] + 0x2D1, 3, 224, choice * 32 + 48, -1, -1, 0, 0, 2.0f, 0, -1);
        break;
    }
    if (choice == -1 || choice == 10) {
        messageCloseKind(3);
        messageCloseKind(12);
        messageCloseKind(13);
    }
}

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

    choice = menuCursorUpdate(-0x10, 0x38, 1, gMasterCodeActive == 1 ? 8 : 6, 1);
    switch (choice) {
    case -3:
        messageCloseKind(0xC);
        entry = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.x = gScreenModeControlStorage.textX[entry] + gScreenModeControlStorage.textWidth[entry] - 20.0f;
        position.y = gScreenModeControlStorage.menuCursor * 36.0f + 20.0f + 80.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        messageShowEntry(0x2DD + gScreenModeControlStorage.menuCursor, 0xC, 0x100, 0xC0, -1, -1, 0, &position, 1.0f, 0,
                         -1);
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
            boardPlayStart();
            gScreenModeControlStorage.modeBits |= 4;
            gsFlagBlockBSet(0);
        }
        break;
    case 1:
        stageMenuOpen(0x1D, gMasterCodeActive == 1 ? -1 : 8);
        menuCursorInit(0);
        break;
    case 2:
        stageMenuOpen(0x1F, gMasterCodeActive == 1 ? -1 : 8);
        menuCursorInit(0);
        break;
    case 3:
        optionMenuOpen(gScreenModeControlStorage.screenMode);
        menuCursorInit(1);
        break;
    case 4:
        ov04EnterMode23();
        menuCursorInit(1);
        break;
    case 5:
        mainMenuOpen();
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

/* The editor tools menu: entries 3..8 call boardShift with a kind each; not sure what the first three do. */
void editorToolsMenuUpdate(void)
{
    s16 choice;
    s16 entry;
    Vector4 position;

    choice = menuCursorUpdate(-0x10, 0x38, 1, 9, 1);
    switch (choice) {
    case -1:
        gScreenModeControlStorage.screenMode = 0x19;
        effectRestartFromTable();
        gsFlagBlockBSet(0);
        break;
    case -3:
        messageCloseKind(0xC);
        entry = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        position.x = gScreenModeControlStorage.textX[entry] + gScreenModeControlStorage.textWidth[entry] - 20.0f;
        position.y = gScreenModeControlStorage.menuCursor * 36.0f + 20.0f + 80.0f;
        position.z = 0.0f;
        position.w = 1.0f;
        messageShowEntry(0x2EF + gScreenModeControlStorage.menuCursor, 0xC, 0x100, 0xC0, -1, -1, 0, &position, 1.0f, 0,
                         -1);
        gsFlagBlockBSet(0);
        break;
    case 0:
        boardTitleInputOpen();
        break;
    case 1:
        boardClear(0);
        gScreenModeControlStorage.screenMode = 0x19;
        gsFlagBlockBSet(0);
        break;
    case 2:
        actorTableRemoveRange(0, 3);
        gScreenModeControlStorage.screenMode = 0x19;
        gsFlagBlockBSet(0);
        break;
    case 3:
        boardShift(3);
        break;
    case 4:
        boardShift(1);
        break;
    case 5:
        boardShift(0);
        break;
    case 6:
        boardShift(2);
        break;
    case 7:
        boardShift(5);
        break;
    case 8:
        boardShift(4);
        break;
    }
    if (choice >= -1 && choice <= 2) {
        messageCloseKind(7);
        messageCloseKind(0xC);
    }
}

extern s16 D_00AA5270[8];

/* Opens the board title input (screen 34): two headings, three record texts and a record, and clears the queued
   records. */
void boardTitleInputOpen(void)
{
    s32 i;

    messageShowEntry(0x2F8, 0xB, 0x60, 0x18, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    messageShowEntry(0x2F9, 0xB, 0x100, 0x140, -1, -1, 0, 0, 2.0f, 4, 0x6C3F3F5F);
    recordTextShowEntry(0x38C, 0x10, 0x3C, 0x80, 0x1C, 0.75f, 0, -1);
    recordTextShowEntry(0x38D, 0x1E, 0x3C, 0xA4, 0x1C, 0.75f, 0, -1);
    recordTextShowEntry(0x38E, 0x2C, 0x3C, 0xC8, 0x1C, 0.75f, 0, -1);
    placedRecordSetup(0, 0x46, 0x3C, 0x80, 2.0f, 0x80, -1);
    for (i = 0; i < 8; i++) {
        D_00AA5270[i] = -1;
    }
    gScreenModeControlStorage.modeBits |= 0x2000000;
    gScreenModeControlStorage.menuColumn = 0;
    gScreenModeControlStorage.screenMode = 0x22;
    gScreenModeControlStorage.menuCursor = 0;
    gScreenModeControlStorage.queuedRecordCount = 0;
    gsFlagBlockBSet(1);
}

void boardTitleInputUpdate(void)
{
    unsigned char *characters = D_00ABCEA0 + D_00ABCE90[0x2FA];
    s32 moved = 0;
    s32 index;
    s16 character;
    s16 record;
    s16 glyphRecord;

    if (D_4B3470[0].repeated & PAD_LEFT) {
        gScreenModeControlStorage.menuColumn--;
        moved = 1;
    }
    if (D_4B3470[0].repeated & PAD_RIGHT) {
        gScreenModeControlStorage.menuColumn++;
        moved = 1;
    }
    if (D_4B3470[0].repeated & PAD_UP) {
        gScreenModeControlStorage.menuCursor--;
        moved = 1;
    }
    if (D_4B3470[0].repeated & PAD_DOWN) {
        gScreenModeControlStorage.menuCursor++;
        moved = 1;
    }
    if (moved == 1) {
        if (gScreenModeControlStorage.menuColumn < 0) {
            gScreenModeControlStorage.menuColumn = 13;
        }
        if (gScreenModeControlStorage.menuColumn >= 14) {
            gScreenModeControlStorage.menuColumn = 0;
        }
        if (gScreenModeControlStorage.menuCursor < 0) {
            gScreenModeControlStorage.menuCursor = 2;
        }
        if (gScreenModeControlStorage.menuCursor >= 3) {
            gScreenModeControlStorage.menuCursor = 0;
        }
        setRecordPosition(0, gScreenModeControlStorage.menuColumn * 28 + 60,
            gScreenModeControlStorage.menuCursor * 36 + 128, 4.0f, 4.0f);
        soundPlay(-1, 3, 1);
    }
    if (Get_Rnd(0, 3) == 0) {
        recordSetScaleXY(0, Get_Rnd(175, 250) / 100.0f, 4.0f);
    }
    if (D_4B3470[0].pressed & PAD_CIRCLE) {
        if (gScreenModeControlStorage.queuedRecordCount >= 8) {
            soundPlay(-1, 3, 4);
            return;
        }
        character = gScreenModeControlStorage.menuColumn + gScreenModeControlStorage.menuCursor * 14;
        glyphRecord = character + 16;
        D_00AA5270[gScreenModeControlStorage.queuedRecordCount] = character;
        record = gScreenModeControlStorage.queuedRecordCount + 1;
        gPlacedRecordTable[glyphRecord].pulseScale = 2.0f;
        recordSetScaleXY(glyphRecord, 0.75f, 4.0f);
        placedRecordSetup(record, gPlacedRecordTable[glyphRecord].kind, gPlacedRecordTable[glyphRecord].currentX,
            gPlacedRecordTable[glyphRecord].currentY, 1.0f, 0x80, -1);
        setRecordPosition(record, gScreenModeControlStorage.queuedRecordCount * 32 + 128, 256, 4.0f, 4.0f);
        gScreenModeControlStorage.queuedRecordCount++;
        soundPlay(-1, 3, 2);
        return;
    }
    if (D_4B3470[0].pressed & PAD_TRIANGLE) {
        if (gScreenModeControlStorage.queuedRecordCount <= 0) {
            soundPlay(-1, 3, 4);
            return;
        }
        D_00AA5270[--gScreenModeControlStorage.queuedRecordCount] = -1;
        placedRecordFadeOutRange(gScreenModeControlStorage.queuedRecordCount + 1, gScreenModeControlStorage.queuedRecordCount + 1);
        soundPlay(-1, 3, 3);
        return;
    }
    if (D_4B3470[0].pressed & PAD_CROSS) {
        soundPlay(-1, 5, 8);
        placedRecordFadeOutRange(0, 0);
        placedRecordFadeOutRange(16, 57);
        placedRecordFadeOutRange(1, 8);
        messageCloseKind(11);
        editorToolsMenuOpen();
        menuCursorInit(1);
        return;
    } else if (D_4B3470[0].pressed & PAD_START) {
        for (index = 0; index < 8 && D_00AA5270[index] != -1; index++) {
            gEntryCellTable->title[index] = characters[D_00AA5270[index]];
        }
        gEntryCellTable->title[index] = 0;
        soundPlay(-1, 5, 2);

        placedRecordFadeOutRange(0, 0);
        placedRecordFadeOutRange(16, 57);
        placedRecordFadeOutRange(1, 8);
        messageCloseKind(11);
        editorToolsMenuOpen();
        menuCursorInit(1);
        return;
    }
}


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

    if (D_4B3470[0].pressed & gScreenModeControlStorage.cancelButtons) {
        messageCloseKind(0x19);
        messageCloseKind(0x1A);
        pauseMenuOpen();
        menuCursorInit(1);
        return;
    }
    if (D_4B3470[0].pressed & gOptionWords.confirmButton) {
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

extern unsigned char gBoardStatusText[];
extern unsigned char gBoardCursorText[];

void editorHelpUpdate(void)
{
    s32 slot;

    if (D_4B3470[0].pressed & gScreenModeControlStorage.cancelButtons) {
        messageCloseKind(0x16);
        messageCloseKind(0x17);
        messageCloseKind(0x18);
        messageCloseKind(0x15);
        editorMenuOpen();
        menuCursorInit(1);
        return;
    }
    if (D_4B3470[0].pressed & gOptionWords.confirmButton) {
        soundPlay(-1, 5, 2);
        switch (gScreenModeControlStorage.countdownTicks) {
        case 0:
            messageCloseKind(0x17);
            messageShowEntry(0x1AD, 0x17, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
            break;
        case 1:
            messageCloseKind(0x17);
            messageShowEntry(0x1AE, 0x17, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
            break;
        case 2:
            messageCloseKind(0x17);
            messageShowEntry(0x1AF, 0x17, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
            break;
        case 3:
            messageCloseKind(0x17);
            messageShowEntry(0x1B0, 0x17, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
            break;
        case 4:
            messageCloseKind(0x16);
            messageCloseKind(0x17);
            messageShowEntry(0x1B1, 0x17, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x741F343F);
            func_00AA2D28(gBoardStatusText, 0x18, 4, 4, -1, -1, 0, 0, 2.0f, 2, 0x802F4F5F);
            func_00AA2D28(gBoardCursorText, 0x18, 4, 36, -1, -1, 0, 0, 2.0f, 2, 0x802F4F5F);
            slot = func_00AA2D28(gEntryCellTable->title, 0x18, 4, 392, -1, -1, 0, 0, 2.0f, 2, 0x802F4F5F);
            gScreenModeControlStorage.textX[slot] = 504.0f - gScreenModeControlStorage.textWidth[slot];
            effectRestartFromTable();
            break;
        case 5:
            messageCloseKind(0x16);
            messageCloseKind(0x17);
            messageCloseKind(0x18);
            messageCloseKind(0x15);
            editorMenuOpen();
            menuCursorInit(1);
            break;
        }
        gScreenModeControlStorage.countdownTicks++;
    }
}

/* The text buffer ov04ProcessEntry fills (empty when the entry was not found). */
extern char *ov04NotFoundFlagPtr;
/* Not sure: the converted and the saved copy of that text. */
extern char *D_00AA909C;
extern char *D_00AA9098;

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
    if (D_4B3470[0].heldAndPressed & PAD_PRESSED(PAD_START | PAD_CIRCLE)) {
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
    if (D_4B3470[0].heldAndPressed & PAD_PRESSED(PAD_START | PAD_CIRCLE)) {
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

/* Returns 1 when the newest pad buttons of the button history spell code, read from its last character backwards;
 * characters without a button are skipped. L / R are L1 / R1, Z is R2, S is select, U / D are up / down, and the
 * digits follow a numeric keypad over the face buttons: 8 triangle, 2 cross, 4 square, 6 circle. */
s32 buttonHistoryMatches(const char *code)
{
    unsigned int i;

    for (i = 0; i < strlen(code); i++) {
        switch (code[strlen(code) - i - 1]) {
        case 'L':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_L1) {
                return 0;
            }
            break;
        case 'R':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_R1) {
                return 0;
            }
            break;
        case 'U':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_UP) {
                return 0;
            }
            break;
        case 'D':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_DOWN) {
                return 0;
            }
            break;
        case 'Z':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_R2) {
                return 0;
            }
            break;
        case 'S':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_SELECT) {
                return 0;
            }
            break;
        case '6':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_CIRCLE) {
                return 0;
            }
            break;
        case '2':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_CROSS) {
                return 0;
            }
            break;
        case '8':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_TRIANGLE) {
                return 0;
            }
            break;
        case '4':
            if (gScreenModeControlStorage.buttonHistory[i] != PAD_SQUARE) {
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
        gScreenModeControlStorage.savedMenuCursors[i] = 0;
    }
}

/* Moves the menu cursor (step columns, count rows) and pulses the selected entry. Returns the confirmed entry, -1
   cancelled, -2 no change, -3 moved. */
s16 menuCursorUpdate(s16 x, s16 y, s16 step, s16 count, signed char wrap)
{
    s32 oldColumn;
    s16 blue;
    s32 selected;
    s32 originalColor;
    s32 oldRow;
    s32 pulse;
    s16 red;
    s16 green;
    unsigned char *color;
    s32 *colorWord;
    unsigned char *colorBase;

    oldColumn = gScreenModeControlStorage.menuColumn;
    oldRow = gScreenModeControlStorage.menuCursor;
    if (D_4B3470[0].repeated & PAD_LEFT) {
        gScreenModeControlStorage.menuColumn--;
    }
    if (D_4B3470[0].repeated & PAD_RIGHT) {
        gScreenModeControlStorage.menuColumn++;
    }
    if (D_4B3470[0].repeated & PAD_UP) {
        gScreenModeControlStorage.menuCursor--;
    }
    if (D_4B3470[0].repeated & PAD_DOWN) {
        gScreenModeControlStorage.menuCursor++;
    }
    if (gScreenModeControlStorage.menuColumn < 0) {
        gScreenModeControlStorage.menuColumn = 0;
    }
    if (gScreenModeControlStorage.menuColumn >= step) {
        gScreenModeControlStorage.menuColumn = step - 1;
    }
    if (gScreenModeControlStorage.menuCursor < 0) {
        gScreenModeControlStorage.menuCursor = D_4B3470[0].pressed & PAD_UP ? count - 1 : 0;
    }
    if (gScreenModeControlStorage.menuCursor >= count) {
        gScreenModeControlStorage.menuCursor = D_4B3470[0].pressed & PAD_DOWN ? 0 : count - 1;
    }
    if (oldColumn != gScreenModeControlStorage.menuColumn
        || oldRow != gScreenModeControlStorage.menuCursor) {
        soundPlay(-1, 5, 1);
    }
    if (oldColumn == gScreenModeControlStorage.menuColumn
        && oldRow == gScreenModeControlStorage.menuCursor) {
        if (D_4B3470[0].pressed & gOptionWords.confirmButton) {
            soundPlay(-1, 5, 2);
            return gScreenModeControlStorage.menuColumn + step * gScreenModeControlStorage.menuCursor;
        }
        if ((D_4B3470[0].pressed & gScreenModeControlStorage.cancelButtons) && wrap == 1) {
            soundPlay(-1, 5, 8);
            return -1;
        }
    }
    switch (gScreenModeControlStorage.screenMode) {
    case 4:
        gScreenModeControlStorage.savedMenuCursors[0] = gScreenModeControlStorage.menuCursor;
        break;
    case 5:
        gScreenModeControlStorage.savedMenuCursors[1] = gScreenModeControlStorage.menuCursor;
        break;
    case 22:
        gScreenModeControlStorage.savedMenuCursors[2] = gScreenModeControlStorage.menuCursor;
        break;
    case 10:
        gScreenModeControlStorage.savedMenuCursors[7] = gScreenModeControlStorage.menuCursor;
        break;
    case 14:
        gScreenModeControlStorage.savedMenuCursors[6] = gScreenModeControlStorage.menuCursor;
        break;
    case 18:
        gScreenModeControlStorage.savedMenuCursors[5] = gScreenModeControlStorage.menuCursor;
        break;
    case 23:
        gScreenModeControlStorage.savedMenuCursors[8] = gScreenModeControlStorage.menuCursor;
        break;
    case 26:
        gScreenModeControlStorage.savedMenuCursors[9] = gScreenModeControlStorage.menuCursor;
        break;
    case 27:
        gScreenModeControlStorage.savedMenuCursors[10] = gScreenModeControlStorage.menuCursor;
        break;
    case 6:
    case 11:
    case 15:
    case 19:
    case 28:
    case 30:
        gScreenModeControlStorage.savedMenuCursors[3] = gScreenModeControlStorage.menuCursor;
        break;
    case 7:
    case 12:
    case 16:
    case 20:
    case 29:
    case 31:
        gScreenModeControlStorage.savedMenuCursors[4] = gScreenModeControlStorage.menuCursor;
        break;
    }
    if (oldRow >= 0 && oldRow < count) {
        stepStateSetFirstTag(
            &gScreenModeControlStorage.messageTable.messages[gScreenModeControlStorage.menuTexts[oldRow]].step,
            gScreenModeControlStorage.menuTextColors[oldRow]);
    }
    pulse = (gScreenModeControlStorage.colorPulseFrame + 8) % 255;
    selected = gScreenModeControlStorage.menuCursor;
    /* Keep the screen-relative byte index separate so the color-field offset is added last. */
    colorBase = (unsigned char *) &gScreenModeControlStorage;
    colorBase += selected * sizeof(*colorWord);
    colorWord = ((ScreenModeControl *) colorBase)->menuTextColors;
    color = (unsigned char *) colorWord;
    blue = color[2];
    green = color[1];
    originalColor = *colorWord;
    red = color[0];
    gScreenModeControlStorage.colorPulseFrame = pulse;
    red = red + (191 - red) * __builtin_fabs((double) (127 - pulse)) * 0.0078125;
    green = green + (191 - green) * __builtin_fabs((double) (127 - pulse)) * 0.0078125;
    blue = blue + (191 - blue) * __builtin_fabs((double) (127 - pulse)) * 0.0078125;
    stepStateSetFirstTag(
        &gScreenModeControlStorage.messageTable.messages[gScreenModeControlStorage.menuTexts[selected]].step,
        ((blue << 16) + (green << 8) + red) | (originalColor & 0xFF000000));
    return oldColumn != gScreenModeControlStorage.menuColumn
        || oldRow != gScreenModeControlStorage.menuCursor ? -3 : -2;
}


void menuCursorInit(s16 mode)
{
    s32 i;
    s16 entries;
    f32 width = -1.0f;

    gScreenModeControlStorage.menuColumn = -1;
    gScreenModeControlStorage.menuCursor = -1;
    soundPlay(-1, 5, 4);
    switch (gScreenModeControlStorage.screenMode) {
    case 4:
        gScreenModeControlStorage.menuCursor = mode == 1 ? gScreenModeControlStorage.savedMenuCursors[0] : 0;
        break;
    case 5:
        gScreenModeControlStorage.menuCursor = mode == 1 ? gScreenModeControlStorage.savedMenuCursors[1] : 0;
        break;
    case 22:
        gScreenModeControlStorage.menuCursor = mode == 1 ? gScreenModeControlStorage.savedMenuCursors[2] : 0;
        break;
    case 10:
        gScreenModeControlStorage.menuCursor = mode == 1 ? gScreenModeControlStorage.savedMenuCursors[7] : 0;
        break;
    case 14:
        gScreenModeControlStorage.menuCursor = mode == 1 ? gScreenModeControlStorage.savedMenuCursors[6] : 0;
        break;
    case 18:
        gScreenModeControlStorage.menuCursor = mode == 1 ? gScreenModeControlStorage.savedMenuCursors[5] : 0;
        break;
    case 23:
        gScreenModeControlStorage.menuCursor = mode == 1 ? gScreenModeControlStorage.savedMenuCursors[8] : 0;
        break;
    case 26:
        gScreenModeControlStorage.menuCursor = mode == 1 ? gScreenModeControlStorage.savedMenuCursors[9] : 0;
        break;
    case 27:
        gScreenModeControlStorage.menuCursor = mode == 1 ? gScreenModeControlStorage.savedMenuCursors[10] : 0;
        break;
    case 6:
    case 11:
    case 15:
    case 19:
    case 28:
    case 30:
        gScreenModeControlStorage.menuCursor = mode == 1 ? gScreenModeControlStorage.savedMenuCursors[3]
            : gScreenModeControlStorage.stageGroup;
        break;
    case 7:
    case 12:
    case 16:
    case 20:
    case 29:
    case 31:
        gScreenModeControlStorage.menuCursor = mode == 1 ? gScreenModeControlStorage.savedMenuCursors[4]
            : gScreenModeControlStorage.stageNumber % 10;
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
