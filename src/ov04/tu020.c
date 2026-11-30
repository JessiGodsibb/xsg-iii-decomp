/*
 * OV04 original TU 20: 0x00aa0c00..0x00aa3d40 (17 functions)
 */
#include "common.h"
#include "ov04/board.h"
#include "ov04/tu020.h"
#include "ov04/tu021.h"
#include "ov04/tu022.h"
#include "ov04/main_calls.h"
#include "main/xgl_2.h"
#include "main/xgl_cd.h"
#include "main/xgl_render.h"
#include "ov04/effect_record.h"
#include "ov04/get_019.h"
#include "ov04/libc.h"
#include "ov04/option_state.h"
#include "ov04/pad.h"
#include "ov04/placed_record.h"
#include "ov04/tu001.h"
#include "ov04/tu002.h"
#include "ov04/tu003.h"
#include "ov04/tu004.h"
#include "ov04/tu005.h"
#include "ov04/tu006.h"
#include "ov04/tu007.h"
#include "ov04/tu008.h"
#include "ov04/tu010.h"
#include "ov04/tu011.h"
#include "ov04/tu013.h"
#include "ov04/tu014.h"
#include "ov04/tu018.h"
#include "main/sound_driver.h"
#include "main/tu065.h"
#include "main/xgl_debug_file_004.h"
#include "main/xgl_font.h"
#include "ov04/tu000.h"
#include "ov04/tu009.h"
#include "ov04/tu016.h"

void ov04CdReadQueueInit(void) {
    func_001B64D8(0xE00000, 0x01200000);
    xglCdReadQueueClear();
    func_001B6BD8();
    ov04MainLoop();
}

/* The game: loads everything, then runs the title and one screen function per frame until screen mode 38. */
void ov04MainLoop(void)
{
    XglCamera *camera;
    s32 i;
    s32 index;

    gCheatCodesEnabled = 0;
    xglPadSetRepeat(-1, 0xF00F, 5, 1);
    xglPacketInitDoubleBuffer(0x01B00000, 0x200000, 50.0f);
    XenoActorPoolInitDefault();
    tiGlobalCollClearHandle();
    xglRenderLockClear();
    xglCullingMapClear();
    xglRenderIoBegin();
    xglCdReadFileTableClear();
    boardClear(-1);
    for (i = 0; i < 100; i++) {
        gScreenModeControlStorage.stageCacheLoaded[i] = 0;
    }
    optionStateLoad();
    movieBegin();
    gsFlagBlockAClear();
    gsFlagBlockBClear();
    func_0018FAC8(3);
    soundMasterVolumeSet(0x8000);
    messageLogInit();
    initPlacedRecordTable();
    soundBankLoad(4, 0, 0);
    soundPlay(-1, 4, 0);
    loadingScreenRun();
    for (i = 0; i < 4; i++) {
        D_4B3470[0].axisDeadZone[i] = 24;
        D_4B3470[1].axisDeadZone[i] = 24;
    }

    do {
        xglRenderClearDepth();
        gEnvFlags.color.red = 0;
        gEnvFlags.color.green = 0;
        gEnvFlags.color.blue = 0;
        gEnvFlags.color.alpha = 0x80;
        xglRenderDispEnvFlagSet();
        xglStudioReset();
        for (index = 0; index < 4; index++) {
            setCurrentStudio(index);
            xglStudioMainCameraInit();
            camera = xglStudioGetCamera2(0);
            camera->cameraState = 2;
            xglCameraSetPadPort(camera, 0);
            camera = xglStudioGetCamera2(1);
            xglCameraInit(camera);
            xglCameraMove(camera);
            xglCameraSetPadPort(camera, 0);
            camera->cameraState = 2;
        }

        xglRenderIoBegin();
        stateExchangeOn();
        xglStudioGetCamera2(0)->cameraState = 4;
        gScreenModeControlStorage.pulseTimer = 0;
        gScreenModeControlStorage.modeBits = 0;
        gScreenModeControlStorage.unk_2246[0] = 0;
        gScreenModeControlStorage.unk_2246[1] = 0;
        gScreenModeControlStorage.unk_2246[2] = 0;
        gScreenModeControlStorage.unk_2246[3] = 0;
        gScreenModeControlStorage.unk_2246[4] = 0;
        gScreenModeControlStorage.boardOrigin.vector.x = 0.0f;
        gScreenModeControlStorage.boardOrigin.vector.y = 0.0f;
        gScreenModeControlStorage.boardOrigin.vector.z = 0.0f;
        gScreenModeControlStorage.boardOrigin.vector.w = 1.0f;
        gScreenModeControlStorage.cameraFocus.vector.x = 9.5f;
        gScreenModeControlStorage.cameraFocus.vector.y = gScreenModeControlStorage.boardOrigin.vector.y;
        gScreenModeControlStorage.cameraFocus.vector.z = 9.5f;
        gScreenModeControlStorage.cameraFocus.vector.w = 1.0f;
        gScreenModeControlStorage.cameraSmoothedFocus = gScreenModeControlStorage.cameraFocus;
        gScreenModeControlStorage.liftTravel = 7;
        gScreenModeControlStorage.cameraFocusTarget.vector.x = 9.5f;
        gScreenModeControlStorage.cameraFocusTarget.vector.y = 3.5f;
        gScreenModeControlStorage.cameraFocusTarget.vector.z = 9.5f;
        gScreenModeControlStorage.cameraFocusTarget.vector.w = 1.0f;
        gScreenModeControlStorage.cameraDistanceTarget = 30.0f;
        gScreenModeControlStorage.cameraPitchTarget = -0.5f;
        gScreenModeControlStorage.cameraYawTarget = 0.28f;
        gScreenModeControlStorage.cameraDistance = 30.0f;
        gScreenModeControlStorage.cameraDistanceHome = -1.0f;
        gScreenModeControlStorage.cameraPitch = -0.7853982f;
        gScreenModeControlStorage.cameraYaw = 0.0f;
        gScreenModeControlStorage.cachedCellEntry = 0;
        gScreenModeControlStorage.boardLoadState = 0;
        gScreenModeControlStorage.boardLoadTimer = 0;
        gScreenModeControlStorage.music = gScreenModeControlStorage.soundHandle = gScreenModeControlStorage.nextKind
            = gScreenModeControlStorage.fadeFrame = -1;
        gScreenModeControlStorage.unk_0128 = 0;
        gScreenModeControlStorage.speedLevel = 0;
        gScreenModeControlStorage.spawnDelayTicks = 0;
        messageLogInit();
        messageTableClear();
        actorTableReset();
        transformPoolInit();
        initPlacedRecordTable();
        Vibration_Stop();
        globalVec3Reset();
        boardLoadStageFile(0, 99);
        boardModelsCreate(0);
        backgroundGridReset();
        ov04SlotsClearLower();
        ov04InitEntryDefaults();
        ov04SetValueNotifyA(60);
        soundWorkSource(0, 0xA2E392, func_0018F7E8(2));
        func_001B6AB0();
        screenModeClear();

        do {
            if ((D_4B3470[0].heldAndPressed & (PAD_SELECT | PAD_PRESSED(PAD_START)))
                == (PAD_SELECT | PAD_PRESSED(PAD_START))) {
                if ((D_4B3470[0].held & PAD_L2) && (D_4B3470[0].held & PAD_R2)
                    && gMasterCodeActive == 1) {
                    D_4B3470[0].pressed = 0;
                    messageSlotsReset(-1);
                    placedRecordFadeOutRange(0, 125);
                    screenCountdownStart(10);
                    gScreenModeControlStorage.boardLoadState = 0;
                }
            }
            if ((D_4B3470[0].heldAndPressed & PAD_SOFT_RESET) == PAD_SOFT_RESET) {
                D_4B3470[0].pressed = 0;
                messageSlotsReset(-1);
                placedRecordFadeOutRange(0, 125);
                gScreenModeControlStorage.screenMode = 38;
                gScreenModeControlStorage.modeBits |= 0x100000;
            }
            if (gMasterCodeActive == 1 && (D_4B3470[1].pressed & PAD_SELECT)) {
                if (gOptionWords.flags & 0x100) {
                    gOptionWords.flags &= ~0x100;
                    recordTextShow("NORMAL MODE!", 91, 86, 256, 31, 1.0f, 0, 120);
                } else {
                    gOptionWords.flags |= 0x100;
                    recordTextShow("PHOTO MODE!", 91, 96, 256, 31, 1.0f, 0, 120);
                }
            }
            if ((D_4B3470[0].held & PAD_L2) && (D_4B3470[0].held & PAD_R2)) {
                if ((D_4B3470[0].pressed & PAD_CROSS) && gCheatCodesEnabled == 1) {
                    switch (gMasterCodeActive) {
                    case 1:
                        gMasterCodeActive = 0;
                        gOptionWords.flags |= OPTION_MASTER_CODE;
                        recordTextShow("RETAIL MODE!", 91, 86, 256, 31, 1.0f, 0, 120);
                        break;
                    case 0:
                        gMasterCodeActive = 1;
                        gOptionWords.flags |= OPTION_MASTER_CODE;
                        optionUnlocksUpdate(1);
                        recordTextShow("DEBUG MODE!", 91, 96, 256, 31, 1.0f, 0, 120);
                        break;
                    }
                }
            }
            switch (gMasterCodeActive) {
            case 1:
                xglFontSetFlags(xglFontGetFlags() & 0xFFFD);
                stateExchangeOn();
                break;
            case 0:
                xglFontSetFlags(xglFontGetFlags() & 0xFFFD);
                stateExchangeOn();
                break;
            }
            xglRenderLockClear();
            pxyEnableFlag8();
            resetHalfwordTables();
            switch (gScreenModeControlStorage.screenMode) {
            case 0:
                screenTitleDelayTick();
                break;
            case 1:
                screenExitUpdate();
                break;
            case 2:
                screenCountdownTick();
                break;
            case 3:
                screenModePadDisplayUpdate();
                break;
            case 4:
                mainMenuUpdate();
                break;
            case 5:
                helpMenuUpdate();
                break;
            case 6:
            case 11:
            case 15:
            case 19:
            case 28:
            case 30:
                stageGroupMenuUpdate();
                break;
            case 7:
            case 12:
            case 16:
            case 20:
            case 29:
            case 31:
                stageMenuUpdate();
                break;
            case 10:
                pauseMenuUpdate();
                break;
            case 13:
                stageReadyUpdate();
                break;
            case 14:
                stageStartMenuUpdate();
                break;
            case 18:
                resultMenuUpdate();
                break;
            case 9:
            case 17:
            case 21:
                boardPlayUpdate();
                break;
            case 22:
                characterSelectUpdate();
                break;
            case 23:
                optionMenuUpdate();
                break;
            case 25:
                boardEditorUpdate();
                break;
            case 26:
                editorMenuUpdate();
                break;
            case 27:
                editorToolsMenuUpdate();
                break;
            case 32:
                ov04Mode20Update();
                break;
            case 33:
                ov04Mode21Update();
                break;
            case 34:
                boardTitleInputUpdate();
                break;
            case 35:
                editorHelpUpdate();
                break;
            case 36:
                helpPagesUpdate();
                break;
            case 37:
                screenContinueOnButton();
                break;
            }
            if ((gScreenModeControlStorage.modeBits & 0x20) && !(gScreenModeControlStorage.previousModeBits & 0x20)) {
                placedRecordSetup(106, 77, 470, 32, 1.0f, 0, -1);
                recordSetOffsetXY(106, 127.0f, 8.0f);
            }
            if (!(gScreenModeControlStorage.modeBits & 0x20) && (gScreenModeControlStorage.previousModeBits & 0x20)) {
                placedRecordFadeOutRange(106, 106);
            }
            if (gScreenModeControlStorage.pulseTimer == 60) {
                placedRecordFadeOutRange(26, 41);
            }
            switch (gScreenModeControlStorage.backgroundEnabled) {
            case -1:
                if (gScreenModeControlStorage.backgroundFrame-- <= 0) {
                    gScreenModeControlStorage.backgroundEnabled = 0;
                }
                break;
            case 1:
                if (gScreenModeControlStorage.backgroundFrame++ >= 60) {
                    gScreenModeControlStorage.backgroundEnabled = 0;
                }
                break;
            }
            gGridColor[0] = floatApproach(gGridColor[0], gGridColorTarget[0], 12.0f);
            gGridColor[1] = floatApproach(gGridColor[1], gGridColorTarget[1], 12.0f);
            gGridColor[2] = floatApproach(gGridColor[2], gGridColorTarget[2], 12.0f);
            boardLoadUpdate();
            lightSetApproachTarget();
            backgroundFadeUpdate();
            boardCameraUpdate();
            if (gMasterCodeActive == 1) {
                actorTableNoopReset();
            }
            backgroundGridDraw();
            transformPoolUpdateDraw();
            actorTableUpdate();
            func_002911C0();
            func_002912B0();
            movieStepIfActive();
            D_004C8390.finalPacketCallbacks[10] = (XglRenderFadeCallback) placedRecordsDraw;
            cdReadSlotsUpdate();
            messageLogUpdate();
            messageTableUpdate();
            cameraSyncMove();
            xglSleep();
            gScreenModeControlStorage.previousModeBits = gScreenModeControlStorage.modeBits;
            gScreenModeControlStorage.frameParity = (gScreenModeControlStorage.frameParity + 1) % 2;
        } while (gScreenModeControlStorage.screenMode != 38);

        optionStateSave();
        soundSlotsReset();
        func_0018F1D0();
        xglSleep();
    } while (gScreenModeControlStorage.screenMode != 38);

    for (index = 0; index < 5; index++) {
        func_001B6798(gScreenModeControlStorage.modelBuffers[index]);
        func_001B6798(gScreenModeControlStorage.motionBuffers[index]);
    }
    for (index = 0; index < OV04_RESOURCE_COUNT; index++) {
        func_001B6798(gOv04Resources[index]);
    }
    D_004C8390.finalPacketCallbacks[10] = 0;
    xglRenderGlobalFadeReset();
    tiGlobalCollClearHandle();
    stateExchangeOff();
    XenoActorPoolInitDefault();
    xglCullingMapClear();
    xglRenderLockClear();
    xglPacketInitDoubleBuffer(0xB00000, 0x180000, 50.0f);
    xglSleep();
    xglSleep();
    movieShutdown();
    if (gScreenModeControlStorage.modeBits & 0x100000) {
        sefFlagSetBit26();
    }
}

/* Loads the OV04 files, the four characters and, when stages stay in memory, the stages, showing the messages that are
   unlocked so far. */
void loadingScreenRun(void)
{
    struct CdFileRequest request;
    char path[] = "mg1\\com\\Stage\\Stage_0000.BMP";
    s16 order[4];
    s16 index = 2;
    s16 phase = 0;
    s16 state = 0;
    s16 board = -1;
    unsigned char *fileBoard = (unsigned char *) gSpareBoard;
    BoardImage *buffer;
    s16 cueCount;
    s32 running;
    s32 i;
    s32 ready;

    cameraActiveIndexSet(0);
    gOptionWords.flags |= 0x200;
    xglCdFileRequestClear(&request);
    cueCount = 0;
    for (i = 0; i < OV04_RESOURCE_COUNT; i++) {
        gOv04Resources[i] = 0;
    }
    fileBoard += 0x1B36; /* the board in a stage file */
    buffer = gSpareBoard;
    for (i = 0; i < 5; i++) {
        gScreenModeControlStorage.modelBuffers[i] = func_001B6520(0x82000);
        gScreenModeControlStorage.motionBuffers[i] = func_001B6520(0x10000);
    }
    gScreenModeControlStorage.pulseTimer = 0;
    gScreenModeControlStorage.unlockStep = 0;
    request.path = gOv04ResourcePaths[0];
    xglGetLanguageCode((char *) request.path + 4);
    gOv04Resources[0] = xglCdReadRecordAllocate(&request);
    xglFontDebugPrintf(4, 4, "Load:%s", request.path);
    while (func_001B60B8(0) != 0) {
        xglSleep();
    }
    gTextOffsets = gOv04Resources[0];
    gTextAlignments = (s16 *) (gTextOffsets + 0x400);
    gTextDefaultX = (s16 *) (gTextOffsets + 0x600);
    gTextDefaultY = (s16 *) (gTextOffsets + 0x800);
    gTextData = (unsigned char *) (gTextOffsets + 0xA00);
    textTemplatesInit();
    request.path = gOv04ResourcePaths[1];
    xglGetLanguageCode((char *) request.path + 4);
    gOv04Resources[1] = xglCdReadRecordAllocate(&request);
    xglFontDebugPrintf(4, 4, "Load:%s", request.path);
    while (func_001B60B8(0) != 0) {
        xglSleep();
    }
    for (i = 0; i < 4; i++) {
        order[i] = i;
    }
    for (i = 0; i < 4; i++) {
        s16 first = Get_Rnd(0, 3);
        s16 second = Get_Rnd(0, 3);
        s16 saved = order[first];

        order[first] = order[second];
        order[second] = saved;
    }
    running = 1;
    ov04CallEntryRoutine(0x1BB);
    recordTextShowEntry(0x37B, 16, 64, 128, 32, 0.8f, 0, -1);
    do {
        switch (state) {
        case 0:
            switch (phase) {
            case 0:
                request.path = gOv04ResourcePaths[index];
                state = 1;
                gOv04Resources[index] = xglCdReadRecordAllocate(&request);
                break;
            case 1:
                state = 1;
                cdReadSlotStart(0, CHARACTER_FILES(gOptionWords.characterIndex[index]).modelFile,
                    gScreenModeControlStorage.modelBuffers[index]);
                cdReadSlotStart(1, CHARACTER_FILES(gOptionWords.characterIndex[index]).motionFile,
                    gScreenModeControlStorage.motionBuffers[index]);
                cdReadSlotStart(2, gOptionWords.characterIndex[index] + 1, 0);
                break;
            case 2:
                if (gScreenModeControlStorage.stageCacheLoaded[index] == 1) {
                    index++;
                } else {
                    board = index + 2;
                    path[20] = index / 100 + '0';
                    path[21] = index / 10 % 10 + '0';
                    path[23] = index % 10 + '0';
                    if (index % 45 == 0 && cueCount < 4) {
                        soundCueByKind(order[cueCount], Get_Rnd(1, 10));
                        cueCount++;
                    }
                    if (xglCdGetFileSize(path) <= 0) {
                        index++;
                    } else {
                        xglCdReadFile(path, gSpareBoard, 2, (CdCompletionCallback *) 1);
                        state = 1;
                    }
                }
                break;
            }
        case 1:
            switch (phase) {
            case 0:
                xglFontDebugPrintf(4, 4, "Load:%s", request.path);
                if (func_001B60B8(0) == 0) {
                    index++;
                    state = 0;
                    if (index >= OV04_RESOURCE_COUNT) {
                        phase++;
                        index = 0;
                        running = phase < 3;
                    }
                }
                break;
            case 1:
                xglFontDebugPrintf(4, 4, "Load Char:%8d", gOptionWords.characterIndex[index]);
                cdReadSlotsUpdate();
                if (xglCdReadFileTable[0].state == 3 && xglCdReadFileTable[1].state == 3
                    && xglCdReadFileTable[2].state == 3) {
                    actorFilesLoad(index, -1, -1, 1);
                    switch (index) {
                    case 0:
                        soundBankLoad(10, -1, 1);
                        gScreenModeControlStorage.modeBits &= ~0x1000;
                        break;
                    case 1:
                        soundBankLoad(11, -1, 1);
                        gScreenModeControlStorage.modeBits &= ~0x2000;
                        break;
                    case 2:
                        soundBankLoad(12, -1, 1);
                        gScreenModeControlStorage.modeBits &= ~0x4000;
                        break;
                    case 3:
                        soundBankLoad(13, -1, 1);
                        gScreenModeControlStorage.modeBits &= ~0x8000;
                        break;
                    }
                    index++;
                    state = 0;
                    if (index >= 4) {
                        phase++;
                        index = 0;
                        /* The original checks the phase after the code of the last case. */
                        if (gOptionWords.flags & OPTION_STAGE_ONMEMORY) {
                            goto checkRunning;
                        }
                        phase = 3;
                        running = phase < 3;
                    }
                }
                break;
            case 2:
                xglFontDebugPrintf(4, 4, "Load Stage:%s", path);
                if (xglCdServiceIfPending() == 0) {
                    func_0030CFA4(gSpareBoard, fileBoard, sizeof(BoardImage));
                    gEntryCellTable[board] = *buffer;
                    gScreenModeControlStorage.stageCacheLoaded[index] = 1;
                    index++;
                    state = 0;
                    if (index >= 100) {
                        phase++;
                        index = 0;
                        running = phase < 3;
                    }
                }
                break;
            checkRunning:
                running = phase < 3;
                break;
            }
            break;
        }
        if (phase > 0 || (phase == 0 && index >= 16)) {
            if (gScreenModeControlStorage.pulseTimer % 30 == 0) {
                ready = 0;
                for (; gScreenModeControlStorage.unlockStep < 24; gScreenModeControlStorage.unlockStep++) {
                    switch (gScreenModeControlStorage.unlockStep) {
                    case 0:
                        if (!(gOptionWords.flags & 0x80)) {
                            ready = 1;
                        }
                        break;
                    case 1:
                    case 2:
                        if (gOptionWords.flags & 0x80) {
                            ready = 1;
                        }
                        break;
                    case 3:
                    case 4:
                        if (gScreenModeControlStorage.unlockedStages == 1) {
                            ready = 1;
                        }
                        break;
                    case 5:
                        if (gScreenModeControlStorage.unlockedStages == 2) {
                            ready = 1;
                        }
                        break;
                    case 6:
                        if (gScreenModeControlStorage.unlockedStages == 3) {
                            ready = 1;
                        }
                        break;
                    case 7:
                        if (gScreenModeControlStorage.unlockedStages == 4) {
                            ready = 1;
                        }
                        break;
                    case 8:
                        if (gScreenModeControlStorage.unlockedStages == 5) {
                            ready = 1;
                        }
                        break;
                    case 9:
                        if (gScreenModeControlStorage.unlockedStages == 6) {
                            ready = 1;
                        }
                        break;
                    case 10:
                        if (gScreenModeControlStorage.unlockedStages == 1) {
                            ready = 1;
                        }
                        break;
                    case 11:
                        if (gScreenModeControlStorage.unlockedStages == 2) {
                            ready = 1;
                        }
                        break;
                    case 12:
                        if (gScreenModeControlStorage.unlockedStages == 3) {
                            ready = 1;
                        }
                        break;
                    case 13:
                        if (gScreenModeControlStorage.unlockedStages == 4) {
                            ready = 1;
                        }
                        break;
                    case 14:
                        if (gScreenModeControlStorage.unlockedStages == 5) {
                            ready = 1;
                        }
                        break;
                    default:
                        ready = 1;
                        break;
                    }
                    if (ready == 1) {
                        ov04CallEntryRoutine(0x1BF + gScreenModeControlStorage.unlockStep++);
                        voicePlay(-1, 1, intMaxCapped(20.0 - __builtin_fabs(20 - gScreenModeControlStorage.unlockStep), 0, 20));
                        break;
                    }
                }
            }
            gScreenModeControlStorage.pulseTimer++;
        }
        if (Get_Rnd(0, 0) == 0) {
            recordSetScaleXY(Get_Rnd(0, 12) + 16, Get_Rnd(70, 200) / 200.0f, 4.0f);
        }
        messageLogUpdate();
        placedRecordsDraw();
        movieStepIfActive();
        xglSleep();
    } while (running);
    gEffectRecordBase = gOv04Resources[2];
}

extern void *gLoadedSoundBank;

/* Loads sound bank `bank` + 0x100 from OV04 file `fileNumber` (or, when `loaded` is set, from the data already at
   gLoadedSoundBank) and waits until the sound driver has taken it. */
void soundBankLoad(int bank, s16 fileNumber, signed char loaded)
{
    struct CdFileRequest request;
    void *data;

    if (!loaded) {
        xglCdFileRequestClear(&request);
        request.path = gOv04FileNames[fileNumber];
        data = xglCdReadRecordAllocate(&request);
        while (func_001B60B8(0) != 0) {
            xglSleep();
        }
    } else {
        data = gLoadedSoundBank;
    }
    func_0018E940(bank + 0x100, data);
    while (func_0018EBE8(bank + 0x100) > 0) {
        xglSleep();
    }
    func_001B6798(data);
}

extern s16 gSpawnRateLevels[32];
extern s16 gSpawnDelayMinimums[12];
extern s16 gSpawnDelayMaximums[12];

/* One frame of a board being played: the spawns, the lift speed, the cheats and the pause and result menus. */
void boardPlayUpdate(void)
{
    s32 port;

    hudUpdateTimer();
    ov04ScriptUpdate();
    if (gScreenModeControlStorage.inputDelayTicks > 0) {
        gScreenModeControlStorage.inputDelayTicks--;
    }
    if ((gScreenModeControlStorage.modeBits & SCREEN_MODE_PAUSED) || gScreenModeControlStorage.inputDelayTicks > 0) {
        return;
    }
    if (gMasterCodeActive == 1 && (D_4B3470[1].pressed & PAD_UP)) {
        actorTableSpawn(-1, 1);
    }
    if (gScreenModeControlStorage.screenMode != 17 && gScreenModeControlStorage.screenMode != 18
        && !(gScreenModeControlStorage.modeBits & 8)) {
        if (--gScreenModeControlStorage.spawnDelayTicks <= 0 || actorTableCountActive() <= 0) {
            actorTableSpawn(-1, 1);
            gScreenModeControlStorage.spawnRateIndex = gScreenModeControlStorage.spawnedCount;
            if (gScreenModeControlStorage.spawnRateIndex >= 32) {
                gScreenModeControlStorage.spawnRateIndex = 31;
            }
            gScreenModeControlStorage.spawnDelayTicks = Get_Rnd(gSpawnDelayMinimums[gSpawnRateLevels[gScreenModeControlStorage.spawnRateIndex]],
                gSpawnDelayMaximums[gSpawnRateLevels[gScreenModeControlStorage.spawnRateIndex]]);
        }
    }
    if (gScreenModeControlStorage.screenMode != 21) {
        stageCheckGameOver();
    }
    gScreenModeControlStorage.speedLevel = 0;
    if (!(gScreenModeControlStorage.modeBits & SCREEN_MODE_DEMO_INPUT)) {
        for (port = 0; port < 2; port++) {
            if (D_4B3470[port].held & PAD_L1) {
                gScreenModeControlStorage.speedLevel++;
            }
            if (D_4B3470[port].held & PAD_L2) {
                gScreenModeControlStorage.speedLevel++;
            }
            if ((D_4B3470[port].pressed & PAD_R1) || (D_4B3470[port].pressed & PAD_R2)
                || ((gOptionWords.flags & 0x1000)
                    && ((D_4B3470[port].pressed & PAD_UP) || (D_4B3470[port].pressed & PAD_DOWN)
                        || (D_4B3470[port].pressed & PAD_LEFT) || (D_4B3470[port].pressed & PAD_RIGHT)))) {
                actorTableExpireLongest();
            }
        }
    }
    if (gScreenModeControlStorage.demoButtons & PAD_L2) {
        gScreenModeControlStorage.speedLevel += 2;
    }
    if (gScreenModeControlStorage.speedLevel > 2) {
        gScreenModeControlStorage.speedLevel = 2;
    }
    if (gScreenModeControlStorage.comboTimer != -1) {
        if (gScreenModeControlStorage.comboTimer-- <= 0) {
            hudShowComboMessage();
        }
    }
    if (gMasterCodeActive == 1 && (D_4B3470[0].held & PAD_L1) && (D_4B3470[0].held & PAD_L2)
        && (D_4B3470[0].heldAndPressed & (PAD_R1 | PAD_R2 | PAD_PRESSED(PAD_TRIANGLE)))
               == (PAD_R1 | PAD_R2 | PAD_PRESSED(PAD_TRIANGLE))) {
        gScreenModeControlStorage.screenMode = 21;
        gScreenModeControlStorage.countdownTicks = 0;
        soundPlay(-1, 2, 2);
        placedRecordFadeOutRange(42, 73);
        recordTextShow("CHEAT CLEAR", 42, 96, 320, 30, 1.0f, 0, -1);
        recordTextShowEntry(0x389, 58, 408, 378, 16, 0.5f, 0, -1);
        recordTextShowEntry(0x38A, 63, 408, 398, 16, 0.5f, 0, -1);
        recordTextShowEntry(0x38B, 68, 400, 418, 16, 0.5f, 0, -1);
    }
    if (gMasterCodeActive == 1 && (D_4B3470[0].held & PAD_L1) && (D_4B3470[0].held & PAD_L2)
        && (D_4B3470[0].heldAndPressed & (PAD_R1 | PAD_R2 | PAD_PRESSED(PAD_SQUARE)))
               == (PAD_R1 | PAD_R2 | PAD_PRESSED(PAD_SQUARE))) {
        gScreenModeControlStorage.countdownTicks = 0;
        soundPlay(-1, 2, 3);
        placedRecordFadeOutRange(42, 73);
        recordTextShow("CHEAT OVER", 42, 111, 320, 30, 1.0f, 0, -1);
        recordTextShowEntry(0x389, 58, 408, 378, 16, 0.5f, 0, -1);
        recordTextShowEntry(0x38A, 63, 408, 398, 16, 0.5f, 0, -1);
        recordTextShowEntry(0x38B, 68, 400, 418, 16, 0.5f, 0, -1);
        hudChangeDisplayCount(-gScreenModeControlStorage.displayCount);
        actorTableRemoveRange(-1, -1);
        stageCheckGameOver();
    }
    if (gMasterCodeActive == 1 && (D_4B3470[0].held & PAD_L1) && (D_4B3470[0].held & PAD_L2)
        && (D_4B3470[0].heldAndPressed & (PAD_R1 | PAD_R2 | PAD_PRESSED(PAD_CIRCLE)))
               == (PAD_R1 | PAD_R2 | PAD_PRESSED(PAD_CIRCLE))) {
        hudAddProgress(1);
    }
    if (gScreenModeControlStorage.screenMode != 21 && gScreenModeControlStorage.screenMode != 17) {
        if ((D_4B3470[0].pressed & PAD_START) || (D_4B3470[1].pressed & PAD_START)) {
            ov04CallEntryRoutine(0x1BD);
            gScreenModeControlStorage.modeBits |= SCREEN_MODE_PAUSED;
            ov04EnterModeD();
        } else if (D_4B3470[0].pressed & PAD_SELECT) {
            gScreenModeControlStorage.modeBits |= SCREEN_MODE_PAUSED;
            pauseMenuOpen();
            menuCursorInit(0);
        }
    }
    switch (gScreenModeControlStorage.screenMode) {
    case 17:
        if ((D_4B3470[0].pressed & PAD_START) || gScreenModeControlStorage.countdownTicks++ >= 120) {
            if (gScreenModeControlStorage.modeBits & 4) {
                boardEditorOpen(1);
                menuCursorInit(0);
                break;
            }
            stageStartMenuOpen();
            menuCursorInit(0);
        }
        recordSetScaleXY(Get_Rnd(0, 16) + 58, Get_Rnd(25, 75) / 100.0f, 4.0f);
        recordSetScaleXY(Get_Rnd(0, 16) + 58, Get_Rnd(25, 75) / 100.0f, 4.0f);
        break;
    case 21:
        gScreenModeControlStorage.countdownTicks++;
        if (D_4B3470[0].pressed & PAD_START) {
            if (gScreenModeControlStorage.modeBits & 4) {
                boardEditorOpen(1);
                menuCursorInit(0);
                break;
            }
            gScreenModeControlStorage.resultRows[0] = bestTimeInsert(gScreenModeControlStorage.stageNumber, gScreenModeControlStorage.pulseTimer);
            gScreenModeControlStorage.resultRows[1] = bestScoreInsert(gScreenModeControlStorage.stageNumber,
                gScreenModeControlStorage.displayCount + gScreenModeControlStorage.progressCount);
            messageCloseKind(0x1D);
            resultMenuOpen();
            menuCursorInit(0);
        }
        recordSetScaleXY(Get_Rnd(0, 16) + 58, Get_Rnd(25, 75) / 100.0f, 4.0f);
        recordSetScaleXY(Get_Rnd(0, 16) + 58, Get_Rnd(25, 75) / 100.0f, 4.0f);
        break;
    default:
        gScreenModeControlStorage.pulseTimer++;
        break;
    }
}

/* The screen state moved by a byte offset: the original adds the index to the address before the array. */
static inline ScreenModeControl *screenModeControlAt(s32 offset)
{
    return (ScreenModeControl *) ((u8 *) &gScreenModeControlStorage + offset);
}

/* Places the open messages at their actor, transform or position and draws them, except in photo mode. */
void messageTableUpdate(void)
{
    s32 index;

    if (!(gOptionWords.flags & 0x100)) {
        for (index = 0; index < 32; index++) {
            s16 actor = gScreenModeControlStorage.messageTable.messageActor[index];

            if (actor != -1 && gMovingActorSlots.slots[actor].id != -1) {
                TransformPosition position;

                position = gMovingActorSlots.slots[actor].position;
                position.vector.y += gMovingActorSlots.slots[actor].extent.vector.y;
                textStepSetPosition(&gScreenModeControlStorage.messageTable.messages[index].step,
                    &position.vector);
            } else {
                s16 transform = screenModeControlAt(index * sizeof(s16))->messageTable.messageTransform[0];

                if (transform != -1) {
                    textStepSetPosition(&gScreenModeControlStorage.messageTable.messages[index].step,
                        &gTransformPool->slots[transform].position.vector);
                } else if (screenModeControlAt(index * sizeof(MessagePosition))->messageTable.messagePosition[0].vector.w == 1.0f) {
                    textStepSetPosition(&gScreenModeControlStorage.messageTable.messages[index].step,
                        &gScreenModeControlStorage.messageTable.messagePosition[index].vector);
                } else if (screenModeControlAt(index * sizeof(MessagePosition))->messageTable.messagePosition[0].vector.w == 2.0f) {
                    textStepSetPosition(&gScreenModeControlStorage.messageTable.messages[index].step,
                        &gScreenModeControlStorage.messageTable.messagePosition[index].vector);
                }
            }
            stepStateSetRectFixed(&gScreenModeControlStorage.messageTable.messages[index].step,
                gScreenModeControlStorage.textX[index], gScreenModeControlStorage.textY[index],
                gScreenModeControlStorage.textX[index] + gScreenModeControlStorage.textWidth[index],
                gScreenModeControlStorage.textY[index] + gScreenModeControlStorage.textHeight[index]);
            textStepUpdateFrame(&gScreenModeControlStorage.messageTable.messages[index].step);
        }
    }
}

/* Opens a message in a free slot and returns the slot, -1 when there is none. With an actor, a transform, a world or a
   screen position the message follows it. flag: 1 and 2 not sure, 4 centred. */
int messageShow(char *text, s16 kind, s16 x, s16 y, s16 actor, s16 transform, Vector4 *world,
                  Vector4 *screen, f32 scale, signed char flag, int color)
{
    s16 slot;

    for (slot = 0; slot < 32; slot++) {
        if (gScreenModeControlStorage.messageTable.messageActive[slot] == 0) {
            break;
        }
    }
    if (slot == 32) {
        return -1;
    }
    if (color == -1) {
        color = 0x6C2F4F5F;
    }
    textStepInitDefaults(&gScreenModeControlStorage.messageTable.messages[slot].step);
    if (flag & 2) {
        blendStateSetModeFlag(&gScreenModeControlStorage.messageTable.messages[slot].step, 1);
    } else {
        blendStateSetModeFlag(&gScreenModeControlStorage.messageTable.messages[slot].step, 0);
    }
    /* Taking the address of the step keeps the original address computation (also below). */
    (&gScreenModeControlStorage.messageTable.messages[slot].step)->textFlags |= 1;
    if (flag & 1) {
        (&gScreenModeControlStorage.messageTable.messages[slot].step)->textFlags |= 0x300;
    }
    stepStateSetup(&gScreenModeControlStorage.messageTable.messages[slot].step, text, 0);
    stepStateSetBaseScale(&gScreenModeControlStorage.messageTable.messages[slot].step, scale);
    if (color != -1) {
        stepStateSetFirstTag(&gScreenModeControlStorage.messageTable.messages[slot].step, color);
    }
    if (actor == -1 && transform == -1 && world == 0 && screen == 0) {
        (&gScreenModeControlStorage.messageTable.messages[slot].step)->textFlags |= 2;
    }
    gScreenModeControlStorage.messageTable.messageActor[slot] = -1;
    gScreenModeControlStorage.messageTable.messageTransform[slot] = -1;
    gScreenModeControlStorage.messageTable.messagePosition[slot].components[3] = 0.0f;
    if (actor != -1) {
        gScreenModeControlStorage.messageTable.messageActor[slot] = actor;
        gScreenModeControlStorage.messageTable.messageTransform[slot] = -1;
        gScreenModeControlStorage.messageTable.messagePosition[slot].components[3] = 0.0f;
    }
    if (transform != -1) {
        gScreenModeControlStorage.messageTable.messageActor[slot] = -1;
        gScreenModeControlStorage.messageTable.messageTransform[slot] = transform;
        gScreenModeControlStorage.messageTable.messagePosition[slot].components[3] = 0.0f;
    }
    if (world != 0) {
        gScreenModeControlStorage.messageTable.messageActor[slot] = -1;
        gScreenModeControlStorage.messageTable.messagePosition[slot].vector = *world;
        gScreenModeControlStorage.messageTable.messageTransform[slot] = -1;
        gScreenModeControlStorage.messageTable.messagePosition[slot].components[3] = 1.0f;
    }
    if (screen != 0) {
        gScreenModeControlStorage.messageTable.messagePosition[slot].vector = *screen;
        gScreenModeControlStorage.messageTable.messageActor[slot] = -1;
        gScreenModeControlStorage.messageTable.messageTransform[slot] = -1;
        gScreenModeControlStorage.messageTable.messagePosition[slot].components[3] = 2.0f;
        (&gScreenModeControlStorage.messageTable.messages[slot].step)->textFlags |= 0x400;
    }
    gScreenModeControlStorage.messageTable.messageActive[slot] = 1;
    gScreenModeControlStorage.messageTable.messageKind[slot] = kind;
    gScreenModeControlStorage.textX[slot] = x;
    gScreenModeControlStorage.textY[slot] = y;
    textStepGetScaledOffset(&gScreenModeControlStorage.textWidth[slot], &gScreenModeControlStorage.textHeight[slot],
                            &gScreenModeControlStorage.messageTable.messages[slot].step);
    if (flag & 4) {
        gScreenModeControlStorage.textX[slot] = (512.0f - gScreenModeControlStorage.textWidth[slot]) * 0.5f;
    }
    return slot;
}

int messageShowEntry(s16 entry, s16 kind, s16 x, s16 y, s16 actor, s16 transform,
    Vector4 *world, Vector4 *screen, f32 scale, signed char flag, int color)
{
    s32 offset = gTextOffsets[entry];
    s32 slot;

    if (gTextDefaultX[entry] >= -1022) {
        x = gTextDefaultX[entry];
    }
    if (gTextDefaultY[entry] >= -1022) {
        y = gTextDefaultY[entry];
    }
    slot = messageShow(gTextData + offset, kind, x, y, actor, transform,
        world, screen, scale, flag, color);
    if (gTextDefaultX[entry] == -2048) {
        gScreenModeControlStorage.textX[slot] = (512.0f - gScreenModeControlStorage.textWidth[slot]) * 0.5f;
        return slot;
    }
    switch (gTextAlignments[entry]) {
    case 1:
        gScreenModeControlStorage.textX[slot] -= gScreenModeControlStorage.textWidth[slot];
        break;
    case 2:
        gScreenModeControlStorage.textX[slot] -= gScreenModeControlStorage.textWidth[slot];
        gScreenModeControlStorage.textY[slot] -= gScreenModeControlStorage.textHeight[slot];
        break;
    case 3:
        gScreenModeControlStorage.textY[slot] -= gScreenModeControlStorage.textHeight[slot];
        break;
    }
    return slot;
}

/* Resets one message slot, or all 32 when selection is -1. */
void messageSlotsReset(s16 selection)
{
    s32 first;
    s32 last;
    s32 index;

    if (selection == -1) {
        first = 0;
        last = 31;
    } else {
        first = selection;
        last = selection;
    }
    for (index = first; index <= last; index++) {
        blendStateResetMode(&gScreenModeControlStorage.messageTable.messages[index].step, 0);
        gScreenModeControlStorage.messageTable.messageActive[index] = 0;
    }
}

void messageCloseKind(s16 kind)
{
    s32 index;

    for (index = 0; index <= 32; index++) {
        if (gScreenModeControlStorage.messageTable.messageKind[index] == kind
            && gScreenModeControlStorage.messageTable.messageActive[index] == 1) {
            blendStateResetMode(&gScreenModeControlStorage.messageTable.messages[index].step, 0);
            gScreenModeControlStorage.messageTable.messageActive[index] = 0;
        }
    }
}

s16 messageFindKind(s16 kind)
{
    s32 index;

    for (index = 0; index <= 32; index++) {
        if (gScreenModeControlStorage.messageTable.messageKind[index] == kind
            && gScreenModeControlStorage.messageTable.messageActive[index] == 1) {
            return index;
        }
    }
    return -1;
}

void messageTableClear(void)
{
    s32 index;

    for (index = 0; index < 32; index++) {
        gScreenModeControlStorage.messageTable.messageActive[index] = 0;
        gScreenModeControlStorage.messageTable.messageActor[index] = -1;
        gScreenModeControlStorage.messageTable.messageTransform[index] = -1;
        gScreenModeControlStorage.messageTable.messagePosition[index].vector.x =
            gScreenModeControlStorage.messageTable.messagePosition[index].vector.y =
            gScreenModeControlStorage.messageTable.messagePosition[index].vector.z =
            gScreenModeControlStorage.messageTable.messagePosition[index].vector.w = 0.0f;
    }
}

/* Moves and draws the lines of the message log, except in photo mode. */
void messageLogUpdate(void)
{
    s32 i;
    s16 last;
    s32 j;
    s32 below;
    MessageLogLine *line;
    f32 position[2];
    f32 width;
    f32 height;
    f32 fade;
    s16 step;

    if (gOptionWords.flags & 0x100) {
        return;
    }
    gScreenModeControlStorage.messageLogX = floatApproach(gScreenModeControlStorage.messageLogX, gScreenModeControlStorage.messageLogTargetX, 8.0f);
    gScreenModeControlStorage.messageLogY = floatApproach(gScreenModeControlStorage.messageLogY, gScreenModeControlStorage.messageLogTargetY, 8.0f);
    gScreenModeControlStorage.messageLogScale = floatApproach(gScreenModeControlStorage.messageLogScale, gScreenModeControlStorage.messageLogTargetScale, 4.0f);
    gScreenModeControlStorage.unk_170 = floatApproach(gScreenModeControlStorage.unk_170, gScreenModeControlStorage.unk_174, 4.0f);
    if (gScreenModeControlStorage.messageLogTimer-- <= 1) {
        gScreenModeControlStorage.messageLogTimer = 0;
        gScreenModeControlStorage.messageLogTargetY = 512.0f;
    }
    for (i = 0; i < 8; i++) {
        line = &gScreenModeControlStorage.messageLog[i];
        if (line->state == -1) {
            continue;
        }
        if (line->rowStep != -1) {
            step = line->rowStep;
            line->rowStep++;
            line->extent.z = line->extent.w + (line->rowTo - line->extent.w) * step / line->rowDuration;
            if (step >= line->rowDuration) {
                line->rowStep = line->rowDuration = -1;
            }
        }
        if (line->scaleStep != -1) {
            line->scaleX = Get_ParaboraValue(1.0f, 1.0f, line->scaleStep, line->scaleDuration, 1.25f);
            line->scaleY = Get_ParaboraValue(1.0f, 1.0f, line->scaleStep, line->scaleDuration, 1.25f);
            if (line->scaleStep++ >= line->scaleDuration) {
                line->scaleStep = line->scaleDuration = -1;
            }
        }
        if (line->extent.z + line->scaleY < 0.0f) {
            line->state = -1;
        }
    }
    last = (gScreenModeControlStorage.messageLogNext + 7) % 8;
    gScreenModeControlStorage.messageLog[last].top = gScreenModeControlStorage.messageLog[last].extent.z - gScreenModeControlStorage.messageLog[last].scaleY;
    for (j = 1; j < 8; j++) {
        i = (gScreenModeControlStorage.messageLogNext - j + 7) % 8;
        below = (gScreenModeControlStorage.messageLogNext - j + 8) % 8;
        line = &gScreenModeControlStorage.messageLog[i];
        line->top = gScreenModeControlStorage.messageLog[below].top - gScreenModeControlStorage.messageLog[i].scaleY;
    }
    for (i = 0; i < 8; i++) {
        line = &gScreenModeControlStorage.messageLog[i];
        if (line->state == -1) {
            continue;
        }
        if (line->top + line->scaleY <= gScreenModeControlStorage.messageLogScroll) {
            continue;
        }
        if (gScreenModeControlStorage.messageLogScroll + gScreenModeControlStorage.messageLogRows <= line->top) {
            continue;
        }
        position[0] = gScreenModeControlStorage.messageLogX;
        position[1] = gScreenModeControlStorage.messageLogY
            - gScreenModeControlStorage.messageLogRows * gScreenModeControlStorage.messageLogScale * 30.0f * 0.5f
            + line->top * 30.0f * gScreenModeControlStorage.messageLogScale - gScreenModeControlStorage.messageLogScroll;
        width = line->extent.x * line->scaleX * gScreenModeControlStorage.messageLogScale * 0.75f;
        height = line->extent.y * line->scaleY * gScreenModeControlStorage.messageLogScale - 8.0f;
        fade = 1.0f;
        if (line->top + line->scaleY < gScreenModeControlStorage.messageLogScroll + 1.0f) {
            fade = 1.0f - (gScreenModeControlStorage.messageLogScroll + 1.0f - (line->top + line->scaleY));
        }
        stepStateSetSecondaryScale(&line->step, fade);
        stepStateSetRectFixed(&line->step, position[0], position[1], position[0] + width, position[1] + height);
        if (gOptionWords.flags & 0x200) {
            if (gOptionWords.flags & 0x400) {
                stepStateSetFirstTag(&line->step, 0x363F3F5F);
            } else {
                stepStateSetFirstTag(&line->step, 0x6C3F3F5F);
            }
            textStepUpdateFrame(&line->step);
        }
    }
}

/* Adds text (up to the first backslash) to the message log and moves the other lines up by one row. */
void messageLogAdd(char *text)
{
    MessageLogLine *line = &gScreenModeControlStorage.messageLog[gScreenModeControlStorage.messageLogNext];
    s16 length = strlen(text) / 2;
    s32 i;
    f32 row;

    if (length <= 0) {
        return;
    }
    strcpy(line->text, text);
    textStepInitDefaults(&line->step);
    line->state = 0;
    blendStateSetModeFlag(&line->step, 0);
    for (i = 0; i < strlen(line->text); i++) {
        if (line->text[i] == '\\') {
            line->text[i] = 0;
            break;
        }
    }
    line->step.textFlags |= 1;
    stepStateSetup(&line->step, line->text, 0);
    stepStateSetBaseScale(&line->step, 4.0f);
    textStepGetScaledOffset(&line->extent.x, &line->extent.y, &line->step);
    stepStateSetFirstTag(&line->step, 0x6C3F3F5F);
    line->extent.w = 4.0f;
    line->rowTo = 3.0f;
    line->rowStep = 0;
    line->rowDuration = 8;
    line->scaleStep = 0;
    line->scaleDuration = 30;
    row = 3.0f;
    for (i = 1; i < 8; i++) {
        s32 index = (gScreenModeControlStorage.messageLogNext - i + 8) % 8;

        if (gScreenModeControlStorage.messageLog[index].state != -1) {
            row -= 1.0f;
            gScreenModeControlStorage.messageLog[index].extent.w = gScreenModeControlStorage.messageLog[index].extent.z;
            gScreenModeControlStorage.messageLog[index].rowTo = row;
            gScreenModeControlStorage.messageLog[index].rowStep = 0;
            gScreenModeControlStorage.messageLog[index].rowDuration = 8;
        }
    }
    screenDefaultsSet();
    gScreenModeControlStorage.messageLogNext = (gScreenModeControlStorage.messageLogNext + 1) % 8;
    messageLogUpdate();
}

void ov04CallEntryRoutine(s16 entryId) {
    messageLogAdd(OV04_TEXT(entryId));
}

void screenDefaultsSet(void)
{
    gScreenModeControlStorage.messageLogTimer = 0x12C;
    gScreenModeControlStorage.messageLogTargetX = 8.0f;
    gScreenModeControlStorage.messageLogTargetY = 408.0f;
}

/* Empties the message log. */
void messageLogInit(void)
{
    MessageLogLine *slot;
    s16 index;

    gScreenModeControlStorage.unk_170 = 0.0f;
    slot = gScreenModeControlStorage.messageLog;
    gScreenModeControlStorage.messageLogX = 512.0f;
    gScreenModeControlStorage.messageLogY = 448.0f;
    gScreenModeControlStorage.messageLogTargetX = 8.0f;
    gScreenModeControlStorage.messageLogTargetY = 408.0f;
    gScreenModeControlStorage.messageLogScale = 3.0f;
    gScreenModeControlStorage.messageLogRows = 4.0f;
    gScreenModeControlStorage.unk_130 = 0;
    gScreenModeControlStorage.messageLogNext = 0;
    gScreenModeControlStorage.messageLogTargetScale = 1.0f;
    gScreenModeControlStorage.unk_174 = 0.0f;
    gScreenModeControlStorage.messageLogScroll = 0.0f;
    for (index = 0; index < 8; index++, slot++) {
        slot->state = -1;
        slot->extent.x = 0.0f;
        slot->extent.y = 0.0f;
        slot->extent.w = slot->rowTo = 0.0f;
        slot->rowStep = slot->rowDuration = -1;
        slot->scaleStep = slot->scaleDuration = -1;
        slot->scaleX = slot->scaleY = 1.0f;
        slot->text[0] = 0;
    }
}

