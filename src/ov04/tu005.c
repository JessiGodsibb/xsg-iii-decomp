/*
 * OV04 original TU 5: 0x00a8deb0..0x00a90940 (14 functions)
 */
#include "common.h"
#include "main/sound_driver.h"
#include "ov04/board.h"
#include "ov04/option_state.h"
#include "ov04/placed_record.h"
#include "ov04/get_019.h"
#include "ov04/tu002.h"
#include "ov04/tu004.h"
#include "ov04/tu005.h"
#include "ov04/tu013.h"
#include "ov04/main_calls.h"
#include "ov04/tu006.h"
#include "ov04/tu008.h"
#include "ov04/tu015.h"
#include "ov04/tu014.h"
#include "ov04/tu018.h"
#include "ov04/tu020.h"
#include "ov04/pad.h"
#include "ov04/tu009.h"
#include "ov04/tu011.h"
#include "ov04/tu001.h"
#include "ov04/tu022.h"

typedef short s16;
typedef int s32;
typedef float f32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef signed char s8;


void screenModeClear(void)
{
    gScreenModeControlStorage.screenMode = 0;
    gScreenModeControlStorage.countdownTicks = 0;
    backgroundGridReset();
}


void screenTitleDelayTick(void)
{
    if (gScreenModeControlStorage.countdownTicks++ >= 60) {
        titleScreenOpen();
    }
}


void screenModeSetup(void)
{
    messageSlotsReset(-1);
    gScreenModeControlStorage.messageLogTargetScale = 0;
    recordTextShowEntry(0x380, 0x2A, 0x20, 0x140, 0x20, 1.0f, 0, -1);
    gScreenModeControlStorage.screenMode = 1;
    gScreenModeControlStorage.modeBits |= 0x800000;
    gScreenModeControlStorage.countdownTicks = 0;
}


void screenExitUpdate(void)
{
    s16 recordNumber;

    recordNumber = Get_Rnd(0, 12) + 42;
    placedRecordSetScale(recordNumber, Get_Rnd(50, 200) / 100.0f, 4.0f);
    if (gScreenModeControlStorage.countdownTicks == 90) {
        boardLoadStart(99, 0);
        actorTableRemoveRange(-1, -1);
        backgroundModelSet(-1);
        setGlobalVec3(0.0f, 0.0f, 0.0f);
    }
    if (gScreenModeControlStorage.countdownTicks == 135) {
        ov04SetValueNotifyB(22);
        placedRecordFadeOutRange(0, 125);
    }
    if (gScreenModeControlStorage.countdownTicks++ >= 180) {
        gScreenModeControlStorage.screenMode = 38;
    }
}

void screenCountdownStart(s16 countdownTicks)
{
    gScreenModeControlStorage.screenMode = 2;
    gScreenModeControlStorage.countdownTicks = countdownTicks;
}


void screenCountdownTick(void)
{
    u16 remaining;
    s32 remainingAsSigned;
    unsigned int countdownStep;

    remaining = gScreenModeControlStorage.countdownTicks;
    countdownStep = 1;
    gScreenModeControlStorage.countdownTicks -= countdownStep;
    remainingAsSigned = remaining << 0x10;
    if (remainingAsSigned <= 0)
    {
        titleScreenOpen();
        ov04SetValueNotifyA(0x14);
    }
}

/* Opens the title screen (screen 3): closes the old texts and scatters the fifteen title records. */
void titleScreenOpen(void)
{
    s32 i = 0;

    messageCloseKind(18);
    messageCloseKind(21);
    messageCloseKind(29);
    placedRecordFadeOutRange(74, 83);
    placedRecordFadeOutRange(42, 73);
    placedRecordFadeOutRange(107, 125);
    ov04SlotsClearUpper();
    gsFlagBlockASet(0);
    soundDefaultSlotReset();
    for (; i < 7; i++) {
        {
            s16 x = Get_Rnd(-256, 768);
            s16 y = Get_Rnd(-128, 640);
            placedRecordSetup(i, 9, x, y, 4.0f, 0, -1);
        }
    }
    {
        s16 x = Get_Rnd(-256, 768);
        s16 y = Get_Rnd(-128, 640);
        placedRecordSetup(7, 0, x, y, 4.0f, 0, -1);
    }
    {
        s16 x = Get_Rnd(-256, 768);
        s16 y = Get_Rnd(-128, 640);
        placedRecordSetup(8, 1, x, y, 4.0f, 0, -1);
    }
    {
        s16 x = Get_Rnd(-256, 768);
        s16 y = Get_Rnd(-128, 640);
        placedRecordSetup(9, 2, x, y, 4.0f, 0, -1);
    }
    {
        s16 x = Get_Rnd(-256, 768);
        s16 y = Get_Rnd(-128, 640);
        placedRecordSetup(10, 3, x, y, 4.0f, 0, -1);
    }
    {
        s16 x = Get_Rnd(-256, 768);
        s16 y = Get_Rnd(-128, 640);
        placedRecordSetup(11, 5, x, y, 4.0f, 0, -1);
    }
    {
        s16 x = Get_Rnd(-256, 768);
        s16 y = Get_Rnd(-128, 640);
        placedRecordSetup(12, 6, x, y, 4.0f, 0, -1);
    }
    {
        s16 x = Get_Rnd(-256, 768);
        s16 y = Get_Rnd(-128, 640);
        placedRecordSetup(13, 7, x, y, 4.0f, 0, -1);
    }
    {
        s16 x = Get_Rnd(-256, 768);
        s16 y = Get_Rnd(-128, 640);
        placedRecordSetup(14, 8, x, y, 4.0f, 0, -1);
    }
    for (i = 0; i < 15; i++) {
        placedRecordSetScale(i, 1.0f, 8.0f);
        placedRecordSetAlpha(i, 128.0f, Get_Rnd(4, 32));
    }
    placedRecordSetTarget(0, 165, 150, 4.0f, 4.0f);
    placedRecordSetTarget(1, 120, 171, 4.0f, 4.0f);
    placedRecordSetTarget(2, 210, 171, 4.0f, 4.0f);
    placedRecordSetTarget(3, 255, 192, 4.0f, 4.0f);
    placedRecordSetTarget(4, 300, 213, 4.0f, 4.0f);
    placedRecordSetTarget(5, 390, 213, 4.0f, 4.0f);
    placedRecordSetTarget(6, 345, 234, 4.0f, 4.0f);
    placedRecordSetTarget(7, 54, 172, 4.0f, 4.0f);
    placedRecordSetTarget(8, 139, 172, 4.0f, 4.0f);
    placedRecordSetTarget(9, 219, 172, 4.0f, 4.0f);
    placedRecordSetTarget(10, 298, 174, 4.0f, 4.0f);
    placedRecordSetTarget(11, 375, 172, 4.0f, 4.0f);
    placedRecordSetTarget(12, 422, 172, 4.0f, 4.0f);
    placedRecordSetTarget(13, 472, 172, 4.0f, 4.0f);
    placedRecordSetTarget(14, 370, 203, 4.0f, 4.0f);
    recordTextShowEntry(0x37A, 42, 40, 320, 24, 0.75f, 0, -1);
    messageLogInit();
    soundPlay(-1, 2, 3);
    gScreenModeControlStorage.screenMode = 3;
    gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_SOUND_TEST;
    gScreenModeControlStorage.countdownTicks = gScreenModeControlStorage.unlockStep = gScreenModeControlStorage.waveStep = 0;
}


#define COUNTDOWN_ENDED -1
#define COUNTDOWN_FRAMES 60


#define FIRST_UNLOCK_STEP_ENTRY 0x1BF
#define SOUND_TEST_ENTRY 0x30B
#define SOUND_TEST_TRACKS 53
#define SOUND_TEST_MUSIC_TRACKS 43
#define UNLOCK_STEP_COUNT 26

extern s16 gWaveColorPatterns[][3];
extern s16 gSoundTestTracks[][2];


/* One frame of the pad-display screen: runs the countdown, colours and waves the button records, steps the lifts
 * (boardLiftsUpdate), announces unlocks, pulses the record of each pressed button, runs the sound test and checks the
 * cheat codes typed with the pad (FREE ALL STAGE, NOW SOUND TEST, EDIT LIMITED/UNLIMITED, SECRET STAGE,
 * STAGE RAPIDLOAD/ONMEMORY, MASTER CODE). START leaves the screen. */
void screenModePadDisplayUpdate(void)
{
    s16 colorPattern;
    PlacedRecord *colorRecord;
    double waveDistance;
    s32 buttonRecordIndex;
    s32 announcementReady = 0;
    s32 codeButtonPressed = 0;

    gTransformPool->slots[4].kind = -1;
    if (gScreenModeControlStorage.countdownTicks == 10) {
        soundCueByKind(Get_Rnd(0, 3), 1);
    }
    if (gScreenModeControlStorage.countdownTicks != COUNTDOWN_ENDED) {
        if (gScreenModeControlStorage.countdownTicks++ >= COUNTDOWN_FRAMES) {
            boardLoadStart(intMaxCapped(gScreenModeControlStorage.unlockedStages, 1, 6) + 0x5C, 1);
            gScreenModeControlStorage.modeBits |= 0x300;
            gScreenModeControlStorage.countdownTicks = COUNTDOWN_ENDED;
            gScreenModeControlStorage.screenMode = 3;
            colorPattern = Get_Rnd(0, 7);
            colorRecord = gPlacedRecordTable;
            for (buttonRecordIndex = 0; buttonRecordIndex < 15; buttonRecordIndex++, colorRecord++) {
                colorRecord->targetColor.vector.x = 160 - (160 - gWaveColorPatterns[colorPattern][0]) * buttonRecordIndex / 15;
                colorRecord->targetColor.vector.y = 160 - (160 - gWaveColorPatterns[colorPattern][1]) * buttonRecordIndex / 15;
                colorRecord->targetColor.vector.z = 160 - (160 - gWaveColorPatterns[colorPattern][2]) * buttonRecordIndex / 15;
                colorRecord->colorSpeed.vector.x = 8.0f;
                colorRecord->colorSpeed.vector.y = 8.0f;
                colorRecord->colorSpeed.vector.z = 8.0f;
            }
        }
    } else {
        gPlacedRecordTable[10].currentY = Get_ParaboraValue(174.0f, 174.0f, gScreenModeControlStorage.waveStep % 32, 32, -64.0f);
        waveDistance = 16 - gScreenModeControlStorage.waveStep;
        if (waveDistance < 0.0) {
            waveDistance = -waveDistance;
        }
        gPlacedRecordTable[10].pulseScale = waveDistance * 0.1f / 16 + 0.9f;
        gScreenModeControlStorage.waveStep = (gScreenModeControlStorage.waveStep + 1) % 32;
        placedRecordSetScale(Get_Rnd(0, 16) + 42, Get_Rnd(50, 150) / 125.0f, 4.0f);
        placedRecordSetScale(Get_Rnd(0, 16) + 42, Get_Rnd(50, 150) / 125.0f, 4.0f);
    }
    boardLiftsUpdate();
    gScreenModeControlStorage.pulseTimer++;
    if ((gScreenModeControlStorage.modeBits & SCREEN_MODE_SOUND_TEST) && gScreenModeControlStorage.pulseTimer % 120 == 0) {
        for (; gScreenModeControlStorage.unlockStep < UNLOCK_STEP_COUNT; gScreenModeControlStorage.unlockStep++) {
            switch (gScreenModeControlStorage.unlockStep) {
            case 0:
                if (!(gOptionWords.flags & 0x80)) {
                    announcementReady = 1;
                }
                break;
            case 1:
            case 2:
                if (gOptionWords.flags & 0x80) {
                    announcementReady = 1;
                }
                break;
            case 3:
            case 4:
                if (gScreenModeControlStorage.unlockedStages == 1) {
                    announcementReady = 1;
                }
                break;
            case 5:
                if (gScreenModeControlStorage.unlockedStages == 2) {
                    announcementReady = 1;
                }
                break;
            case 6:
                if (gScreenModeControlStorage.unlockedStages == 3) {
                    announcementReady = 1;
                }
                break;
            case 7:
                if (gScreenModeControlStorage.unlockedStages == 4) {
                    announcementReady = 1;
                }
                break;
            case 8:
                if (gScreenModeControlStorage.unlockedStages == 5) {
                    announcementReady = 1;
                }
                break;
            case 9:
                if (gScreenModeControlStorage.unlockedStages == 6) {
                    announcementReady = 1;
                }
                break;
            default:
                announcementReady = 1;
                break;
            }
            if (announcementReady == 1) {
                ov04CallEntryRoutine(FIRST_UNLOCK_STEP_ENTRY + gScreenModeControlStorage.unlockStep++);
                break;
            }
        }
    }
    if (PadData[0].pressed & PAD_SELECT) {
        ov04CallEntryRoutine(Get_Rnd(0, 28) + 0x1D9);
        gScreenModeControlStorage.unlockStep = UNLOCK_STEP_COUNT;
    }
#define PRESS_RECORD(port, button, index) \
    if (PadData[port].pressed & (button)) { \
        gPlacedRecordTable[index].pulseScale = 2.0f; \
        placedRecordSetScale(index, 1.0f, 4.0f); \
    }
#define PRESS_CODE_RECORD(button, index) \
    if (PadData[0].pressed & (button)) { \
        gPlacedRecordTable[index].pulseScale = 2.0f; \
        placedRecordSetScale(index, 1.0f, 4.0f); \
        buttonHistoryPush(button); \
        codeButtonPressed = 1; \
    }
    PRESS_CODE_RECORD(PAD_TRIANGLE, 0);
    PRESS_CODE_RECORD(PAD_CROSS, 1);
    PRESS_CODE_RECORD(PAD_SQUARE, 2);
    PRESS_CODE_RECORD(PAD_CIRCLE, 3);
    PRESS_CODE_RECORD(PAD_UP, 4);
    PRESS_CODE_RECORD(PAD_DOWN, 5);
    PRESS_RECORD(0, PAD_LEFT, 6);
    PRESS_RECORD(0, PAD_RIGHT, 7);
    PRESS_CODE_RECORD(PAD_L1, 8);
    PRESS_RECORD(0, PAD_L2, 9);
    PRESS_CODE_RECORD(PAD_R1, 10);
    PRESS_CODE_RECORD(PAD_R2, 11);
    PRESS_CODE_RECORD(PAD_SELECT, 12);
    PRESS_RECORD(1, PAD_TRIANGLE, 2);
    PRESS_RECORD(1, PAD_CROSS, 3);
    PRESS_RECORD(1, PAD_SQUARE, 4);
    PRESS_RECORD(1, PAD_CIRCLE, 5);
    PRESS_RECORD(1, PAD_UP, 6);
    PRESS_RECORD(1, PAD_DOWN, 7);
    PRESS_RECORD(1, PAD_LEFT, 8);
    PRESS_RECORD(1, PAD_RIGHT, 9);
    PRESS_RECORD(1, PAD_L1, 10);
    PRESS_RECORD(1, PAD_L2, 11);
    PRESS_RECORD(1, PAD_R1, 12);
    PRESS_RECORD(1, PAD_R2, 13);
    PRESS_RECORD(1, PAD_SELECT, 14);
#undef PRESS_RECORD
#undef PRESS_CODE_RECORD
    if (gScreenModeControlStorage.modeBits & SCREEN_MODE_SOUND_TEST) {
        if (PadData[0].pressed & PAD_UP) {
            gScreenModeControlStorage.menuCursor = (gScreenModeControlStorage.menuCursor + SOUND_TEST_TRACKS
                                                    - 1) % SOUND_TEST_TRACKS;
            ov04CallEntryRoutine(gScreenModeControlStorage.menuCursor + SOUND_TEST_ENTRY);
        }
        if (PadData[0].pressed & PAD_DOWN) {
            gScreenModeControlStorage.menuCursor = (gScreenModeControlStorage.menuCursor + 1) % SOUND_TEST_TRACKS;
            ov04CallEntryRoutine(gScreenModeControlStorage.menuCursor + SOUND_TEST_ENTRY);
        }
        if (gScreenModeControlStorage.menuCursor < SOUND_TEST_MUSIC_TRACKS) {
            if (PadData[0].heldAndPressed & PAD_PRESSED(PAD_CIRCLE | PAD_CROSS)) {
                func_0018F098(gScreenModeControlStorage.soundTestHandle);
                gScreenModeControlStorage.soundTestHandle =
                    voicePlay(-1, gSoundTestTracks[gScreenModeControlStorage.menuCursor][0],
                                  gSoundTestTracks[gScreenModeControlStorage.menuCursor][1]);
            }
            if (PadData[0].heldAndPressed & PAD_PRESSED(PAD_TRIANGLE | PAD_SQUARE)) {
                func_0018F098(gScreenModeControlStorage.soundTestHandle);
            }
        } else {
            if (PadData[0].pressed & PAD_CIRCLE) {
                soundCueByKind(0, gScreenModeControlStorage.menuCursor - SOUND_TEST_MUSIC_TRACKS + 1);
            }
            if (PadData[0].pressed & PAD_CROSS) {
                soundCueByKind(1, gScreenModeControlStorage.menuCursor - SOUND_TEST_MUSIC_TRACKS + 1);
            }
            if (PadData[0].pressed & PAD_TRIANGLE) {
                soundCueByKind(2, gScreenModeControlStorage.menuCursor - SOUND_TEST_MUSIC_TRACKS + 1);
            }
            if (PadData[0].pressed & PAD_SQUARE) {
                soundCueByKind(3, gScreenModeControlStorage.menuCursor - SOUND_TEST_MUSIC_TRACKS + 1);
            }
        }
    }
    if (codeButtonPressed == 1 && gCheatCodesEnabled == 1) {
        if (buttonHistoryMatches("LRLRLR88224466Z") == 1) {
            soundCueByKind(0, 3);
            ov04SlotsClearUpper();
            gScreenModeControlStorage.unlockedStages = 6;
            recordTextShow("FREE ALL STAGE!", 0x54, 0x4C, 0x40, 0x18, 0.75f, 0, 0x78);
            ov04CallEntryRoutine(0x236);
        }
        if (buttonHistoryMatches("UDLR8246Z") == 1) {
            soundCueByKind(0, 4);
            gScreenModeControlStorage.modeBits |= SCREEN_MODE_SOUND_TEST;
            recordTextShow("NOW SOUND TEST!", 0x54, 0x4C, 0x40, 0x18, 0.75f, 0, 0x78);
            gScreenModeControlStorage.menuCursor = 0;
            gScreenModeControlStorage.unlockStep = UNLOCK_STEP_COUNT;
            ov04CallEntryRoutine(0x233);
            ov04CallEntryRoutine(SOUND_TEST_ENTRY);
        }
        if (buttonHistoryMatches("4646LRLR4646LRLRZ") == 1) {
            if (gOptionWords.flags & OPTION_EDIT_UNLIMITED) {
                soundCueByKind(1, 2);
                gOptionWords.flags &= ~OPTION_EDIT_UNLIMITED;
                recordTextShow("EDIT LIMITED!", 0x54, 0x64, 0x40, 0x18, 0.75f, 0, 0x78);
                ov04CallEntryRoutine(0x238);
            } else {
                soundCueByKind(1, 1);
                gOptionWords.flags |= OPTION_EDIT_UNLIMITED;
                recordTextShow("EDIT UNLIMITED!", 0x54, 0x4C, 0x40, 0x18, 0.75f, 0, 0x78);
                ov04CallEntryRoutine(0x237);
            }
        }
        if (buttonHistoryMatches("UUDDLRLR62") == 1) {
            soundCueByKind(1, 7);
            gScreenModeControlStorage.unlockedStages = intMaxCapped(gScreenModeControlStorage.unlockedStages, 0, 8);
            recordTextShow("SECRET STAGE!", 0x54, 0x64, 0x40, 0x18, 0.75f, 0, 0x78);
        }
        if (buttonHistoryMatches("2648LLLLRRRRZ") == 1) {
            if (gOptionWords.flags & OPTION_STAGE_ONMEMORY) {
                soundCueByKind(1, 6);
                gOptionWords.flags &= ~OPTION_STAGE_ONMEMORY;
                recordTextShow("STAGE RAPIDLOAD!", 0x54, 0x40, 0x40, 0x18, 0.75f, 0, 0x78);
                ov04CallEntryRoutine(0x234);
            } else {
                soundCueByKind(0, 5);
                gOptionWords.flags |= OPTION_STAGE_ONMEMORY;
                recordTextShow("STAGE ONMEMORY!", 0x54, 0x4C, 0x40, 0x18, 0.75f, 0, 0x78);
                ov04CallEntryRoutine(0x235);
            }
        }
        if (buttonHistoryMatches("882264U8U4U2U6D8D4D2D6LRZLRZ") == 1) {
            soundCueByKind(0, 5);
            gCheatCodesEnabled = 1;
            gMasterCodeActive = 1;
            gOptionWords.flags |= OPTION_MASTER_CODE;
            optionUnlocksUpdate(1);
            recordTextShow("MASTER CODE ON!", 0x54, 0x4C, 0x40, 0x18, 0.75f, 0, 0x78);
        }
    }
    if (PadData[0].pressed & PAD_START) {
        mainMenuOpen();
        menuCursorInit(0);
        placedRecordFadeOutRange(0, 14);
        placedRecordFadeOutRange(42, 73);
    }
}

/* Opens the main menu (screen 4): its title record, six entries (the first and the last in their own colours). */
void mainMenuOpen(void)
{
    s32 i;

    messageCloseKind(0x13);
    messageCloseKind(0xD);
    placedRecordFadeOutRange(0x6B, 0x7D);
    recordTextShowEntry(0x37C, 0x10, 0x20, 0x40, 0x1F, 1.0f, 0, -1);
    gScreenModeControlStorage.menuTexts[0] = messageShowEntry(0x25A, 1, 0x30, 0x64, -1, -1, 0, 0, 2.0f, 0, 0x80272F5F);
    gScreenModeControlStorage.menuTextColors[0] = 0x80272F5F;
    for (i = 1; i < 6; i++) {
        gScreenModeControlStorage.menuTexts[i] =
            messageShowEntry(0x25A + i, 1, 0x30, 0x64 + i * 0x28, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
    }
    gScreenModeControlStorage.menuTexts[6] = messageShowEntry(0x260, 1, 0x30, 0x154, -1, -1, 0, 0, 2.0f, 0, 0x808F5F00);
    gScreenModeControlStorage.menuTextColors[6] = 0x808F5F00;
    gScreenModeControlStorage.menuTexts[7] = -1;
    gScreenModeControlStorage.screenMode = 4;
    gsFlagBlockBSet(1);
}

void helpMenuOpen(void);

void mainMenuUpdate(void)
{
    s32 choice;
    s16 record;
    Vector4 popupPosition;

    gTransformPool->slots[0].kind = -1;
    gTransformPool->slots[1].kind = -1;
    gTransformPool->slots[3].kind = -1;
    gScreenModeControlStorage.modeBits &= ~0x20;
    if (Get_Rnd(0, 0) == 0) {
        record = Get_Rnd(0, 9) + 16;
        placedRecordSetScale(record, Get_Rnd(50, 150) / 100.0f, 4.0f);
    }
    choice = menuCursorUpdate(16, 56, 1, 7, 1);
    switch (choice) {
    case -3:
    {
        s32 text;
        messageCloseKind(12);
        text = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        popupPosition.y = gScreenModeControlStorage.menuCursor * 40.0f + 20.0f + 100.0f;
        popupPosition.x = gScreenModeControlStorage.textX[text] + gScreenModeControlStorage.textWidth[text] - 20.0f;
        popupPosition.z = 0.0f;
        popupPosition.w = 1.0f;
        messageShowEntry(gScreenModeControlStorage.menuCursor + 0x261, 12, 224, 192,
            -1, -1, 0, &popupPosition, 1.0f, 0, -1);
        break;
    }
    case 0:
        stageGroupMenuOpen(6);
        gScreenModeControlStorage.modeBits |= 2;
        menuCursorInit(1);
        break;
    case 1:
        characterSelectOpen();
        menuCursorInit(1);
        gsFlagBlockBSet(0);
        break;
    case 2:
        boardEditorOpen(1);
        gsFlagBlockBSet(0);
        break;
    case 3:
        optionMenuOpen(gScreenModeControlStorage.screenMode);
        menuCursorInit(1);
        break;
    case 4:
        helpMenuOpen();
        menuCursorInit(1);
        break;
    case -1:
    case 5:
        titleScreenOpen();
        gsFlagBlockBSet(0);
        break;
    case 6:
        screenModeSetup();
        gsFlagBlockBSet(0);
        break;
    }
    if (choice >= -1) {
        placedRecordFadeOutRange(16, 25);
        messageCloseKind(0);
        messageCloseKind(1);
        messageCloseKind(12);
    }
}

extern int gCharacterSelectColors[];

void characterSelectOpen(void)
{
    s32 i;
    s32 j;

    messageShowEntry(0x268, 19, 16, 16, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (i = 0; i < 4; i++) {
        gScreenModeControlStorage.menuTexts[i] = messageShowEntry(0x269 + i, 19, 48, 60 + i * 80,
            -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
    }
    for (j = 0; j < 4; j++) {
        gScreenModeControlStorage.menuTexts[j + 5] = messageShowEntry(gOptionWords.characterIndex[j] + 0x340,
            19, 64, 100 + j * 80, -1, -1, 0, 0, 2.0f, 0, gCharacterSelectColors[j]);
        gScreenModeControlStorage.menuTextColors[j + 5] = gCharacterSelectColors[j];
    }
    messageShowEntry(0x26D, 13, 200, 368, -1, -1, 0, 0, 2.0f, 0, 0x6C3F3F5F);
    actorTableRemoveRange(-1, -1);
    boardLoadStart(Get_Rnd(0, 2) + 90, 1);
    gScreenModeControlStorage.modeBits |= 0x100;
    gScreenModeControlStorage.modeBits &= ~0x200;
    gScreenModeControlStorage.modeBits &= ~0x40;
    gScreenModeControlStorage.modeBits |= 0x20;
    gScreenModeControlStorage.screenMode = 22;
    gScreenModeControlStorage.menuColumn = 1;
    gScreenModeControlStorage.menuCursor = 0;
}

void characterSelectUpdate(void)
{
    s32 choice;
    s32 keepOpen;
    s16 direction;
    s32 i;
    s32 actor;
    s32 character;
    s32 j;
    void *modelFile;
    void *motionFile;

    modelFile = 0;
    motionFile = 0;
    if (actorTableCountActive() < 4) {
        return;
    }
    if (++gScreenModeControlStorage.pulseTimer % 10 == 0) {
        actorTableExpireLongest();
    }
    gScreenModeControlStorage.menuColumn = 1;
    if (xglCdReadFileTable[1].state == 0) {
        choice = menuCursorUpdate(16, 56, 3, 4, 1);
        /* keepOpen is set both before and after the switch: with only the first, GCC merges the two identical
           call blocks; with only the second, it keeps the compare in another register. */
        keepOpen = choice < -1;
        switch (choice) {
        case -3:
        case -2:
            break;
        case -1:
            mainMenuOpen();
            menuCursorInit(1);
            break;
        default:
            mainMenuOpen();
            menuCursorInit(1);
            break;
        }
        keepOpen = choice < -1;
    } else {
        keepOpen = 1;
    }
    if (gScreenModeControlStorage.menuCursor < 4 &&
        (gScreenModeControlStorage.menuColumn == 0 || gScreenModeControlStorage.menuColumn == 2)) {
        direction = gScreenModeControlStorage.menuColumn - 1;
        for (;;) {
            gOptionWords.characterIndex[gScreenModeControlStorage.menuCursor] =
                (gOptionWords.characterIndex[gScreenModeControlStorage.menuCursor] + direction + 21) % 21;
            if (indexBitTest(gOptionWords.characterIndex[gScreenModeControlStorage.menuCursor]) != 1) {
                continue;
            }
            for (character = 0; character < 4; character++) {
                if (gScreenModeControlStorage.menuCursor != character &&
                    gOptionWords.characterIndex[gScreenModeControlStorage.menuCursor] == gOptionWords.characterIndex[character]) {
                    break;
                }
            }
            if (character == 4) {
                break;
            }
        }
        messageSlotsReset(gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor + 5]);
        gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor + 5] =
            messageShowEntry(gOptionWords.characterIndex[gScreenModeControlStorage.menuCursor] + 0x340,
                19, 64, gScreenModeControlStorage.menuCursor * 80 + 100, -1, -1, 0, 0, 2.0f, 0,
                gScreenModeControlStorage.menuTextColors[gScreenModeControlStorage.menuCursor + 5]);
        for (actor = 0; actor < 4; actor++) {
            if (gMovingActorSlots.slots[actor].id == gScreenModeControlStorage.menuCursor) {
                actorTableStartCharacterSwap(actor);
                break;
            }
        }
        for (i = 0; i < 5; i++) {
            for (j = 0; j < 4; j++) {
                if (gScreenModeControlStorage.modelBuffers[i] == gActorFiles[j].dataA) {
                    break;
                }
            }
            if (j == 4) {
                modelFile = gScreenModeControlStorage.modelBuffers[i];
                break;
            }
        }
        for (i = 0; i < 5; i++) {
            for (j = 0; j < 4; j++) {
                if (gScreenModeControlStorage.motionBuffers[i] == gActorFiles[j].dataB) {
                    break;
                }
            }
            if (j == 4) {
                motionFile = gScreenModeControlStorage.motionBuffers[i];
                break;
            }
        }
        cdReadSlotStart(0, CHARACTER_FILES(gOptionWords.characterIndex[gScreenModeControlStorage.menuCursor]).modelFile, modelFile);
        cdReadSlotStart(1, CHARACTER_FILES(gOptionWords.characterIndex[gScreenModeControlStorage.menuCursor]).motionFile, motionFile);
        cdReadSlotStart(2, gOptionWords.characterIndex[gScreenModeControlStorage.menuCursor] + 1, 0);
    }
    if (!keepOpen) {
        messageCloseKind(19);
        messageCloseKind(13);
        gScreenModeControlStorage.modeBits &= ~0x20;
    }
}

/* Opens the menu of screen 5: a title and nine entries, each with a long text. Not sure it is the help. */
void helpMenuOpen(void)
{
    s32 i;

    messageCloseKind(0x13);
    messageCloseKind(0xD);
    messageShowEntry(0x270, 0xF, 0x50, 0x18, -1, -1, 0, 0, 2.0f, 4, 0x80005F2F);
    for (i = 0; i < 9; i++) {
        gScreenModeControlStorage.menuTexts[i] =
            messageShowEntry(0x271 + i, 0xE, 0x20, 0x58 + i * 0x24, -1, -1, 0, 0, 2.0f, 0, 0x802F4F5F);
        gScreenModeControlStorage.menuTextColors[i] = 0x802F4F5F;
    }
    gScreenModeControlStorage.menuTexts[9] = -1;
    gScreenModeControlStorage.screenMode = 5;
    gScreenModeControlStorage.countdownTicks = -1;
    gsFlagBlockBSet(1);
}

void helpMenuUpdate(void)
{
    s32 choice;
    s32 record;
    Vector4 popupPosition;

    gScreenModeControlStorage.modeBits &= ~0x20;
    if (gScreenModeControlStorage.countdownTicks != -1) {
        if (PadData[0].heldAndPressed & PAD_PRESSED(PAD_CIRCLE | PAD_CROSS)) {
            messageCloseKind(15);
            messageCloseKind(26);
            helpMenuOpen();
            menuCursorInit(1);
        }
        return;
    }
    choice = menuCursorUpdate(16, 56, 1, 9, 1);
    switch (choice) {
    case -1:
        mainMenuOpen();
        gsFlagBlockBSet(0);
        menuCursorInit(1);
        break;
    case -3:
        messageCloseKind(16);
        record = gScreenModeControlStorage.menuTexts[gScreenModeControlStorage.menuCursor];
        popupPosition.x = gScreenModeControlStorage.textX[record] + gScreenModeControlStorage.textWidth[record] - 20.0f;
        popupPosition.y = gScreenModeControlStorage.menuCursor * 36.0f + 20.0f + 88.0f;
        popupPosition.z = 0.0f;
        popupPosition.w = 1.0f;
        messageShowEntry(gScreenModeControlStorage.menuCursor + 0x27A, 16, 288, 320,
            -1, -1, 0, &popupPosition, 1.0f, 0, -1);
        break;
    case 0:
        messageShowEntry(0x1A3, 26, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 0;
        break;
    case 1:
        messageShowEntry(0x1A4, 26, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 1;
        break;
    case 2:
        messageShowEntry(0x1A5, 26, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 2;
        break;
    case 3:
        messageShowEntry(0x1A6, 26, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 3;
        break;
    case 4:
        messageShowEntry(0x1AC, 26, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 4;
        break;
    case 5:
        messageShowEntry(0x1AD, 26, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 5;
        break;
    case 6:
        messageShowEntry(0x1AE, 26, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 6;
        break;
    case 7:
        messageShowEntry(0x1AF, 26, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 7;
        break;
    case 8:
        messageShowEntry(0x1B0, 26, 16, 64, -1, -1, 0, 0, 1.0f, 5, 0x802F4F5F);
        gScreenModeControlStorage.countdownTicks = 8;
        break;
    }
    if (choice >= -1) {
        if (choice == -1) {
            messageCloseKind(15);
        }
        messageCloseKind(14);
        messageCloseKind(16);
    }
}
