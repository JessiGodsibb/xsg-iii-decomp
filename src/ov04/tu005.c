/*
 * OV04 original TU 5: 0x00a8deb0..0x00a90940 (14 functions)
 */
#include "common.h"
#include "main/sound_driver.h"
#include "main/tu007.h"
#include "ov04/board.h"
#include "ov04/option_state.h"
#include "ov04/placed_record.h"
#include "ov04/get_019.h"
#include "ov04/tu002.h"
#include "ov04/tu004.h"
#include "ov04/tu005.h"
#include "ov04/tu006.h"
#include "ov04/tu008.h"
#include "ov04/tu014.h"
#include "ov04/tu018.h"
#include "ov04/tu020.h"

typedef short s16;
typedef int s32;
typedef float f32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef signed char s8;
void backgroundGridReset(void);


void screenModeClear(void)
{
    gScreenModeControlStorage.screenMode = 0;
    gScreenModeControlStorage.countdownTicks = 0;
    backgroundGridReset();
}


void func_00A8DED8(void)
{
    if (gScreenModeControlStorage.countdownTicks++ >= 60) {
        func_00A8E110();
    }
}


void screenModeSetup(void)
{
    messageSlotsReset(-1);
    gScreenModeControlStorage.unk_17C = 0;
    func_00A989B0(0x380, 0x2A, 0x20, 0x140, 0x20, 0, -1, 1.0f);
    gScreenModeControlStorage.screenMode = 1;
    gScreenModeControlStorage.modeBits |= 0x800000;
    gScreenModeControlStorage.countdownTicks = 0;
}

void backgroundModelSet(s16 value);
void setGlobalVec3(f32 x, f32 y, f32 z);
void ov04SetValueNotifyB(s16 value);

void func_00A8DF98(void)
{
    s16 recordNumber;

    recordNumber = Get_Rnd(0, 12) + 42;
    recordSetScaleXY(recordNumber, Get_Rnd(50, 200) / 100.0f, 4.0f);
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

void ov04SetValueNotifyA(s16 value);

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
        func_00A8E110();
        ov04SetValueNotifyA(0x14);
    }
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu005", func_00A8E110);

#define PAD_L2 0x0001
#define PAD_R2 0x0002
#define PAD_L1 0x0004
#define PAD_R1 0x0008
#define PAD_TRIANGLE 0x0010
#define PAD_CIRCLE 0x0020
#define PAD_CROSS 0x0040
#define PAD_SQUARE 0x0080
#define PAD_SELECT 0x0100
#define PAD_START 0x0800
#define PAD_UP 0x1000
#define PAD_RIGHT 0x2000
#define PAD_DOWN 0x4000
#define PAD_LEFT 0x8000

/* Button and pad bits above the held halfword when the pad halfwords are read as one doubleword. */
#define PAD_PRESSED(buttons) ((buttons) << 16)

#define SCREEN_MODE_SOUND_TEST 0x10000000

#define COUNTDOWN_ENDED -1
#define COUNTDOWN_FRAMES 60

/* Bits of gOptionWords.flags that the cheat codes toggle. */
#define OPTION_STAGE_ONMEMORY 0x2000
#define OPTION_EDIT_UNLIMITED 0x4000
#define OPTION_MASTER_CODE 0x8000

#define FIRST_UNLOCK_STEP_ENTRY 0x1BF
#define SOUND_TEST_ENTRY 0x30B
#define SOUND_TEST_TRACKS 53
#define SOUND_TEST_MUSIC_TRACKS 43
#define UNLOCK_STEP_COUNT 26

extern struct PadRecord D_4B3470[2]; /* both controller ports */
extern s16 gWaveColorPatterns[][3];
extern s16 gSoundTestTracks[][2];
extern s8 gCheatCodesEnabled;
extern s8 gMasterCodeActive;
extern s32 D_00AADE14;

void soundCueByKind(s16 cueGroup, s16 voiceOffset);
f32 Get_ParaboraValue(s16 arcStepIndex, s32 arcStepCount, f32 arcStartValue, f32 arcEndValue, f32 height);
void boardLiftsUpdate(void);
void buttonHistoryPush(s16 button);
s32 buttonHistoryMatches(const char *code);
void recordTextShow(char *text, s16 record, s16 x, s16 y, s16 width, f32 scale, signed char flags, s16 frames);
void ov04SlotsClearUpper(void);
void func_00A9D1A0(s32 enable);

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
        gPlacedRecordTable[10].currentY = Get_ParaboraValue(gScreenModeControlStorage.waveStep % 32, 32, 174.0f, 174.0f, -64.0f);
        waveDistance = 16 - gScreenModeControlStorage.waveStep;
        if (waveDistance < 0.0) {
            waveDistance = -waveDistance;
        }
        gPlacedRecordTable[10].pulseScale = waveDistance * 0.1f / 16 + 0.9f;
        gScreenModeControlStorage.waveStep = (gScreenModeControlStorage.waveStep + 1) % 32;
        recordSetScaleXY(Get_Rnd(0, 16) + 42, Get_Rnd(50, 150) / 125.0f, 4.0f);
        recordSetScaleXY(Get_Rnd(0, 16) + 42, Get_Rnd(50, 150) / 125.0f, 4.0f);
    }
    boardLiftsUpdate();
    gScreenModeControlStorage.pulseTimer++;
    if ((gScreenModeControlStorage.modeBits & SCREEN_MODE_SOUND_TEST) && gScreenModeControlStorage.pulseTimer % 120 == 0) {
        for (; gScreenModeControlStorage.unlockStep < UNLOCK_STEP_COUNT; gScreenModeControlStorage.unlockStep++) {
            switch (gScreenModeControlStorage.unlockStep) {
            case 0:
                if (!(D_00AADE14 & 0x80)) {
                    announcementReady = 1;
                }
                break;
            case 1:
            case 2:
                if (D_00AADE14 & 0x80) {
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
    if (D_4B3470[0].pressed & PAD_SELECT) {
        ov04CallEntryRoutine(Get_Rnd(0, 28) + 0x1D9);
        gScreenModeControlStorage.unlockStep = UNLOCK_STEP_COUNT;
    }
#define PRESS_RECORD(port, button, index) \
    if (D_4B3470[port].pressed & (button)) { \
        gPlacedRecordTable[index].pulseScale = 2.0f; \
        recordSetScaleXY(index, 1.0f, 4.0f); \
    }
#define PRESS_CODE_RECORD(button, index) \
    if (D_4B3470[0].pressed & (button)) { \
        gPlacedRecordTable[index].pulseScale = 2.0f; \
        recordSetScaleXY(index, 1.0f, 4.0f); \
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
        if (D_4B3470[0].pressed & PAD_UP) {
            gScreenModeControlStorage.soundTestIndex = (gScreenModeControlStorage.soundTestIndex + SOUND_TEST_TRACKS - 1) % SOUND_TEST_TRACKS;
            ov04CallEntryRoutine(gScreenModeControlStorage.soundTestIndex + SOUND_TEST_ENTRY);
        }
        if (D_4B3470[0].pressed & PAD_DOWN) {
            gScreenModeControlStorage.soundTestIndex = (gScreenModeControlStorage.soundTestIndex + 1) % SOUND_TEST_TRACKS;
            ov04CallEntryRoutine(gScreenModeControlStorage.soundTestIndex + SOUND_TEST_ENTRY);
        }
        if (gScreenModeControlStorage.soundTestIndex < SOUND_TEST_MUSIC_TRACKS) {
            if (D_4B3470[0].heldAndPressed & PAD_PRESSED(PAD_CIRCLE | PAD_CROSS)) {
                func_0018F098(gScreenModeControlStorage.soundTestHandle);
                gScreenModeControlStorage.soundTestHandle = func_00A9D770(-1, gSoundTestTracks[gScreenModeControlStorage.soundTestIndex][0],
                                                                   gSoundTestTracks[gScreenModeControlStorage.soundTestIndex][1]);
            }
            if (D_4B3470[0].heldAndPressed & PAD_PRESSED(PAD_TRIANGLE | PAD_SQUARE)) {
                func_0018F098(gScreenModeControlStorage.soundTestHandle);
            }
        } else {
            if (D_4B3470[0].pressed & PAD_CIRCLE) {
                soundCueByKind(0, gScreenModeControlStorage.soundTestIndex - SOUND_TEST_MUSIC_TRACKS + 1);
            }
            if (D_4B3470[0].pressed & PAD_CROSS) {
                soundCueByKind(1, gScreenModeControlStorage.soundTestIndex - SOUND_TEST_MUSIC_TRACKS + 1);
            }
            if (D_4B3470[0].pressed & PAD_TRIANGLE) {
                soundCueByKind(2, gScreenModeControlStorage.soundTestIndex - SOUND_TEST_MUSIC_TRACKS + 1);
            }
            if (D_4B3470[0].pressed & PAD_SQUARE) {
                soundCueByKind(3, gScreenModeControlStorage.soundTestIndex - SOUND_TEST_MUSIC_TRACKS + 1);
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
            gScreenModeControlStorage.soundTestIndex = 0;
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
            func_00A9D1A0(1);
            recordTextShow("MASTER CODE ON!", 0x54, 0x4C, 0x40, 0x18, 0.75f, 0, 0x78);
        }
    }
    if (D_4B3470[0].pressed & PAD_START) {
        func_00A8F780();
        menuCursorInit(0);
        placedRecordFadeOutRange(0, 14);
        placedRecordFadeOutRange(42, 73);
    }
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu005", func_00A8F780);

INCLUDE_ASM("asm/nonmatchings/ov04/tu005", func_00A8F928);

INCLUDE_ASM("asm/nonmatchings/ov04/tu005", func_00A8FBD8);

INCLUDE_ASM("asm/nonmatchings/ov04/tu005", func_00A8FE30);

INCLUDE_ASM("asm/nonmatchings/ov04/tu005", func_00A90348);

INCLUDE_ASM("asm/nonmatchings/ov04/tu005", func_00A90478);
