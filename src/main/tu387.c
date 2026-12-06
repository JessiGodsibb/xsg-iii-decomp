#include "common.h"
#include "shared.h"
#include "main/tu175.h"
typedef signed char s8;
typedef int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned short u16;
#include "main/njPlane.h"
#include "main/njString.h"

/* Advances the flag byte of voice slot voiceSlot (D_00402858) to stage: stage 0 clears it, stage 1 needs an idle byte,
   stage 2 needs bit 0x2 and not 0x8, stage 3 needs bit 0x4. Each step sets its bit (0x2, 0x4, 0x8) and 0x1.
   Returns 1 when the step was taken. */
s32 seVoiceSlotAdvance(s32 voiceSlot, s32 stage) {
    extern s8 D_00402858[];
    s32 stepTaken = 0;

    switch (stage) {
    case 1:
        if (D_00402858[voiceSlot] == 0) {
            D_00402858[voiceSlot] |= 0x2;
            if (!(D_00402858[voiceSlot] & 0x1)) {
                D_00402858[voiceSlot] |= 0x1;
            }
            stepTaken = 1;
        }
        break;
    case 2:
        if ((D_00402858[voiceSlot] & 0x2) && !(D_00402858[voiceSlot] & 0x8)) {
            D_00402858[voiceSlot] |= 0x4;
            if (!(D_00402858[voiceSlot] & 0x1)) {
                D_00402858[voiceSlot] |= 0x1;
            }
            stepTaken = 1;
        }
        break;
    case 3:
        if (D_00402858[voiceSlot] & 0x4) {
            D_00402858[voiceSlot] |= 0x8;
            if (!(D_00402858[voiceSlot] & 0x1)) {
                D_00402858[voiceSlot] |= 0x1;
            }
            stepTaken = 1;
        }
        break;
    case 0:
        D_00402858[voiceSlot] = 0;
        stepTaken = 1;
        break;
    }
    return stepTaken;
}

/* A sound object (0x2B0 bytes): text box geometry, two planes and the njString record. Set up by
   seObjectSetupFromSettings through seSoundObjectInit, seSoundObjectLayout and seSoundObjectDraw. */
typedef struct SeSoundObject {
    s32 boxX;                   /* 0x000 */
    s32 boxY;                   /* 0x004 */
    s32 boxWidth;               /* 0x008 */
    s32 boxHeight;              /* 0x00C */
    s32 unk_010;                /* 0x010: colour word 0x00FFFF00 stored by seSoundObjectInit */
    s32 lineCount;              /* 0x014 */
    u8 unk_018[0x8];
    NjPlane plane0;             /* 0x020 */
    u8 unk_0A0[0x40];
    NjPlane plane1;             /* 0x0E0 */
    u8 unk_160[0x40];
    u8 textRecord[0x100];       /* 0x1A0: the njString record */
    s32 soundSetting31;         /* 0x2A0: setting id 0x31, stored by seObjectSetSetting31 when nonzero */
    u8 unk_2A4[0xC];
} SeSoundObject;

void njPlaneInit(NjPlane *plane);
void njPlaneSetTintWord(NjPlane *plane, u64 value);
void njStringReset(void *entry);
void seSoundObjectInit(SeSoundObject *soundObject);

/* Resets a sound object: box origin and size, colour word, both planes and the njString record
   (style flags 12, zoom 15 x 15, word20 22). */
void seSoundObjectInit(SeSoundObject *soundObject) {
    NjString *textString;

    soundObject->unk_010 = 0x00FFFF00;
    soundObject->boxHeight = 0;
    soundObject->boxWidth = 0;
    soundObject->boxY = 0;
    soundObject->boxX = 0;
    njPlaneInit(&soundObject->plane0);
    njPlaneSetTintWord(&soundObject->plane0, 0x734F4240);
    njPlaneInit(&soundObject->plane1);
    njPlaneSetTintWord(&soundObject->plane1, 0x73AA8D87);
    textString = (NjString *) soundObject->textRecord;
    njStringReset(textString);
    njStringSetFlags(textString, 12);
    njStringSetZoom(textString, 15, 15);
    njStringSetWord20(textString, 22);
    soundObject->lineCount = 0;
}

void njPlaneSetOffset(NjPlane *plane, f32 x, f32 y);
void njPlaneSetOrigin(NjPlane *plane, f32 x, f32 y);
s32 njStringCountLines(s32 value);
s32 njStringLayoutAll(NjString *string);
void seSoundObjectLayout(SeSoundObject *soundObject, s32 secondSoundSetting);

/* Lays out the second sound object for a nonzero setting: counts the text, sizes the box from the text width and the
   line count, centres it on the 512x448 screen and places both planes and the text. */
void seSoundObjectLayout(SeSoundObject *soundObject, s32 secondSoundSetting) {
    extern s32 gSeTextBoxDefaults[];

    if (secondSoundSetting == 0) {
        return;
    }
    njStringSetCounter((NjString *) soundObject->textRecord, secondSoundSetting);
    soundObject->lineCount = njStringCountLines(secondSoundSetting);
    /* kept: the default row loads are overwritten below; removing them changes the emitted code. */
    if (soundObject->lineCount >= 2) {
        soundObject->boxX = gSeTextBoxDefaults[4];
        soundObject->boxY = gSeTextBoxDefaults[5];
        soundObject->boxWidth = gSeTextBoxDefaults[6];
        soundObject->boxHeight = gSeTextBoxDefaults[7];
    } else {
        soundObject->boxX = gSeTextBoxDefaults[0];
        soundObject->boxY = gSeTextBoxDefaults[1];
        soundObject->boxWidth = gSeTextBoxDefaults[2];
        soundObject->boxHeight = gSeTextBoxDefaults[3];
    }
    soundObject->boxWidth = njStringLayoutAll((NjString *) soundObject->textRecord) + 32;
    soundObject->boxX = (512 - soundObject->boxWidth) / 2;
    soundObject->boxHeight = 22 * soundObject->lineCount + 26;
    soundObject->boxY = (448 - soundObject->boxHeight) / 2;
    njPlaneSetOffset(&soundObject->plane0, soundObject->boxX, soundObject->boxY);
    njPlaneSetOffset(&soundObject->plane1, (soundObject->boxX + 4), (soundObject->boxY + 4));
    njStringSetPosition((NjString *) soundObject->textRecord, (soundObject->boxX + 17),
                        (soundObject->boxY + 24));
    njPlaneSetOrigin(&soundObject->plane0, soundObject->boxWidth, soundObject->boxHeight);
    njPlaneSetOrigin(&soundObject->plane1, (soundObject->boxWidth - 7), 18.0f);
}

typedef struct SeChannel {
    s32 capacity;
    s32 channelHandle;
} SeChannel;

typedef struct SeChannelPool {
    u8 unk_00[0x10];
    SeChannel channels[11];
} SeChannelPool;

/* The sound state embeds the soundContext gSeSoundContext at offset 0x70 (seSystemInit). */
#define offsetof(type, field) ((u32) &((type *) 0)->field)

typedef struct SeSoundState {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
    s32 pendingValue;           /* 0x0C */
    u8 unk_10[0x58];
    void (*voiceUpdate)(void);  /* 0x68 */
    void (*driverPoll)(void);   /* 0x6C */
    u8 soundContext[0x458];     /* 0x70 */
    s32 unk_4C8;
    s32 unk_4CC;
    s32 unk_4D0;
    u8 unk_4D4[0x38];
    s32 enabled;                /* 0x50C */
} SeSoundState;

#define gSoundState (*(SeSoundState *) ((void *) gSeSoundContext - offsetof(SeSoundState, soundContext)))
/* The channel table gSeChannelPoolStorage (seInitChannels); each function declares it as an unsized extern. */
#define gSeChannelPool (*(SeChannelPool *) gSeChannelPoolStorage)

/* A voice status record returned by seVoiceStatusGet; voiceStartFlags bit 0x20 and 0x40 select the voice start path. */
typedef struct SeVoiceState {
    s32 unk_00;
    u16 voiceStartFlags;
} SeVoiceState;

void seObjectSetSetting31(SeSoundObject *soundObject, s32 pendingSoundSetting31) {
    if (pendingSoundSetting31 != 0) {
        soundObject->soundSetting31 = pendingSoundSetting31;
    }
}

void xglFontFlush(void);
void fontQueueColorState(s32 mask);
void xglFontFreeBuffer(void);
s32 xglFontDrawRightAlignedHalfCell(s32 baseX, s32 baseY, s32 glyphKind, s32 glyphIndex);
void njPlaneDrawBoxBlend(NjPlane *plane, s32 a1, s32 a2, s32 a3);
void njPlaneSubmitGsRecords(NjPlane *plane);
void njStringDraw(void *string);
void xglFontQueueLineFlat(u64 start, u64 end, u64 color);
void seSoundObjectDraw(SeSoundObject *soundObject);

/* Draws the text panel of a sound object: the two planes, one bar per line (lineCount rows, 22 px apart) and the
   right-aligned value cell. */
void seSoundObjectDraw(SeSoundObject *soundObject) {
    DoublewordVector4 barStart;
    DoublewordVector4 barEnd;
    f32 rowScreenY;
    s32 rowsDrawn;
    s32 rowOffset;
    s32 boxY;
    s32 fontCellY;

    xglFontFlush();
    rowsDrawn = 0;
    njPlaneDrawBoxBlend(&soundObject->plane0, 34, 0x734F4240, 0);
    njPlaneSubmitGsRecords(&soundObject->plane1);
    barStart.vector.x = (soundObject->boxX + 4);
    barEnd.vector.x = (soundObject->boxX + 4) + (f32) soundObject->boxWidth - 8.0f;
    if (soundObject->lineCount > 0) {
        rowOffset = 0;
        do {
            rowScreenY = soundObject->boxY + rowOffset + 24;
            rowsDrawn++;
            rowOffset += 22;
            barEnd.vector.y = rowScreenY;
            barStart.vector.y = rowScreenY;
            xglFontQueueLineFlat(barStart.words[0], barEnd.words[0], 0x8078635F);
        } while (rowsDrawn < soundObject->lineCount);
    }
    fontQueueColorState(0x80562E2D);
    boxY = soundObject->boxY;
    fontCellY = boxY << 4;
    xglFontFreeBuffer();
    fontCellY = (fontCellY + 29288) & 0xFFF8;
    xglFontDrawRightAlignedHalfCell(32760, fontCellY, soundObject->soundSetting31, 16);
    njStringDraw(&soundObject->textRecord);
}

char *strcpy(char *, const char *);
s32 seGetChannelHandle(s32);
void strcat(char *, s32);

/* Copies labelText into labelBuffer, then passes labelBuffer and the handle of sound channel channelIndex + 53 to strcat.
   channelIndex is clamped to 4; a negative one copies only. */
void seChannelLabelCopy(char *labelBuffer, const char *labelText, s32 channelIndex) {
    if (channelIndex >= 5) {
        channelIndex = 4;
    }
    strcpy(labelBuffer, labelText);
    if (channelIndex < 0) {
        return;
    }
    strcat(labelBuffer, seGetChannelHandle(channelIndex + 53));
}

void *memset(void *, s32, s32);

void seVoiceFlagBitsClear(void) {
    extern u8 D_00402858[];
    memset(&D_00402858, 0, 0x200);
}

static s32 gSeEnabled[1613];

s32 seIsEnabled(void) {
    return gSeEnabled[0] != 0;
}

s32 seReturnFalse(void) {
    return 0;
}

void seNoop(void) {

}

typedef struct SeVoiceEntry {
    s16 bank;
    s16 sound;
} SeVoiceEntry;

typedef struct SeVoiceTable {
    u8 unmodeled_00[0x7C];
    s32 voiceCount;
    u8 unmodeled_80[0x508];
    SeVoiceEntry voiceEntries[1];
} SeVoiceTable;

typedef struct SeVoiceThresholds {
    u8 unmodeled_00[0x3C];
    s32 baseThreshold;
    s32 midThreshold;
    s32 highThreshold;
    u8 unmodeled_48[0x88];
} SeVoiceThresholds;

s32 seVoiceThresholdsLoad(SeVoiceThresholds *record, s32 bank, s32 sound);
extern s32 gSeChannelPoolStorage[];
s32 masterFlagValueGet(void);

#define gSeVoiceTable (*(SeVoiceTable *) gSeChannelPoolStorage)

/* Refreshes the flag bytes D_00402858[1..voiceCount] from the master flag value and each voice's thresholds: at the high
   or mid threshold it sets 0x8 or 0x4 (and 0x1), at the base it sets 0x2, and a voice without thresholds clears its byte. */
void seVoiceFlagsUpdate(void) {
    extern u8 D_00402858[];
    SeVoiceThresholds voiceThresholds;
    s32 masterFlagValue;
    s32 voiceIndex;

    masterFlagValue = masterFlagValueGet();
    for (voiceIndex = 1; voiceIndex < gSeVoiceTable.voiceCount + 1; voiceIndex++) {
        if (seVoiceThresholdsLoad(&voiceThresholds, gSeVoiceTable.voiceEntries[voiceIndex].bank, gSeVoiceTable.voiceEntries[voiceIndex].sound) != 0) {
            if (voiceThresholds.baseThreshold >= 0) {
                if (voiceThresholds.highThreshold > 0 && masterFlagValue >= voiceThresholds.highThreshold) {
                    s32 voiceFlags = D_00402858[voiceIndex] | 8;
                    D_00402858[voiceIndex] = voiceFlags;
                    if (!(voiceFlags & 1)) {
                        D_00402858[voiceIndex] = voiceFlags | 1;
                    }
                } else if (voiceThresholds.midThreshold > 0 && masterFlagValue >= voiceThresholds.midThreshold) {
                    s32 voiceFlags = D_00402858[voiceIndex] | 4;
                    D_00402858[voiceIndex] = voiceFlags;
                    if (!(voiceFlags & 1)) {
                        D_00402858[voiceIndex] = voiceFlags | 1;
                    }
                } else if (!(masterFlagValue < voiceThresholds.baseThreshold)) {
                    s32 voiceFlags = D_00402858[voiceIndex];
                    if (!(voiceFlags & 2)) {
                        if (!(voiceFlags & 1)) {
                            D_00402858[voiceIndex] = voiceFlags | 1;
                        }
                    }
                    D_00402858[voiceIndex] |= 2;
                }
            }
        } else {
            D_00402858[voiceIndex] = 0;
        }
    }
}

void seInitChannels(void);
void seVoiceStatusReset(void);
s32 seChannelBankClear();
s32 seSendBufferInit();
s32 seIopTransferBufferAlloc();
s32 jpegBuffersAlloc();
void sineWavesReset(void);
void xglPadSetRepeat(int port, unsigned short mask, int delay, int interval);

void seSystemInit(void)
{
    extern s32 gSeSoundContext[];
    extern s32 func_002CA268();
    SeSoundState *soundState;
    xglPadSetRepeat(0, 0xF00C, 0xA, 3);
    seVoiceStatusReset();
    jpegBuffersAlloc();
    seSendBufferInit();
    seIopTransferBufferAlloc();
    soundState = &gSoundState;
    seChannelBankClear(gSeSoundContext);
    sineWavesReset();
    soundState->unk_4C8 = 0;
    soundState->unk_00 = 0;
    soundState->unk_04 = 0;
    soundState->unk_08 = 0;
    /* kept: the do-while(0) keeps the unk_4D0 store where the match needs it. */
    do { soundState->unk_4D0 = 0; } while (0);
    soundState->unk_4CC = 0;
    seInitChannels();
    func_002CA268();
}

s32 messageTextGet(s32);

void seInitChannels(void) {
    extern s32 gSeChannelPoolStorage[];
    s32 channelOneHandle;
    s32 channelTwoHandle;
    s32 channelThreeHandle;
    s32 channelFiveHandle;
    s32 channelEightHandle;
    s32 channelNineHandle;

    gSeChannelPool.channels[0].capacity = 0x10;
    gSeChannelPool.channels[0].channelHandle = seGetChannelHandle(0x1D);
    gSeChannelPool.channels[1].capacity = 0x40;
    channelOneHandle = seGetChannelHandle(0x1C);
    gSeChannelPool.channels[2].capacity = 0x20;
    gSeChannelPool.channels[1].channelHandle = channelOneHandle;
    channelTwoHandle = seGetChannelHandle(0x1B);
    gSeChannelPool.channels[3].capacity = 8;
    gSeChannelPool.channels[2].channelHandle = channelTwoHandle;
    channelThreeHandle = seGetChannelHandle(0x21);
    gSeChannelPool.channels[5].capacity = 8;
    gSeChannelPool.channels[4].capacity = 4;
    gSeChannelPool.channels[3].channelHandle = channelThreeHandle;
    gSeChannelPool.channels[4].channelHandle = 0;
    channelFiveHandle = seGetChannelHandle(0x22);
    gSeChannelPool.channels[6].capacity = 4;
    gSeChannelPool.channels[7].capacity = 0x20;
    gSeChannelPool.channels[5].channelHandle = channelFiveHandle;
    gSeChannelPool.channels[6].channelHandle = 0;
    gSeChannelPool.channels[7].channelHandle = seGetChannelHandle(0x1F);
    gSeChannelPool.channels[8].capacity = 0x80;
    channelEightHandle = seGetChannelHandle(0x1E);
    gSeChannelPool.channels[9].capacity = 2;
    gSeChannelPool.channels[8].channelHandle = channelEightHandle;
    channelNineHandle = messageTextGet(0x23);
    gSeChannelPool.channels[9].channelHandle = channelNineHandle;
    gSeChannelPool.channels[10].capacity = 1;
    gSeChannelPool.channels[10].channelHandle = 0;
}

s32 seSendWorkAreaInit(s32 *);
s32 scriptBlockRefresh(s32 *);

void seStateRefresh(void) {
    extern s32 gSeSoundContext[];
    seSendWorkAreaInit(gSeSoundContext);
    scriptBlockRefresh(gSeSoundContext);
}

void seVoiceStatusUpdateFromPad(void);
void sineWavesAdvance(void);
SeVoiceState *seVoiceStatusGet();
s32 helpBarTextSet(s32);

/* Per-frame sound update: advances the sine waves and the voice update callback, latches the voice start flags 0x10, 0x2
   and 0x1 into unk_00, unk_04 and unk_08, and sets the pending value. */
void seFrameUpdate(void) {
    SeSoundState *soundState;
    extern s32 gSeChannelPoolStorage[];

    seVoiceStatusUpdateFromPad();
    sineWavesAdvance();
    soundState = (SeSoundState *) gSeChannelPoolStorage;
    soundState->voiceUpdate();
    if (seVoiceStatusGet()->voiceStartFlags & 0x10) {
        soundState->unk_00 = 1;
    }
    if (seVoiceStatusGet()->voiceStartFlags & 0x2) {
        soundState->unk_04 = 1;
    }
    if (seVoiceStatusGet()->voiceStartFlags & 0x1) {
        soundState->unk_08 = 1;
    }
    helpBarTextSet(soundState->pendingValue);
}

void seObjectSetupFromSettings(void);
extern s32 D_005F072C[];

/* Calls the hook in D_005F072C[0] and, when voice flag byte 0 has bit 0x1, sets up the sound object from the settings. */
void seSettingsHookUpdate(void) {
    extern u8 D_00402858[];
    extern s32 D_005F072C[];

    ((void (*)(void)) D_005F072C[0])();
    if (((s8 *) &D_00402858)[0] & 1) {
        seObjectSetupFromSettings();
    }
}

s32 seIopTransferBufferFree();
s32 jpegBuffersFree();

void seSystemShutdown(void) {
    jpegBuffersFree();
    seIopTransferBufferFree();
    helpBarTextSet(0);
}

s32 mcClearSetupStatus();

void seChannelsResetWithAux(void) {
    extern s32 gSeChannelPoolStorage[];

    mcClearSetupStatus();
    keyGuideAddEntry(gSeChannelPool.channels[0].capacity, gSeChannelPool.channels[0].channelHandle);
    keyGuideAddEntry(gSeChannelPool.channels[1].capacity, gSeChannelPool.channels[1].channelHandle);
    keyGuideAddEntry(gSeChannelPool.channels[2].capacity, gSeChannelPool.channels[2].channelHandle);
    keyGuideAddEntry(gSeChannelPool.channels[9].capacity, gSeChannelPool.channels[9].channelHandle);
    keyGuideAddEntry(gSeChannelPool.channels[10].capacity, gSeChannelPool.channels[10].channelHandle);
    keyGuideCommit();
}

/* The same sound state with the two voice callbacks stored as words (seInitContextRebind, seInitTimingAndCallbacks, seInitPanelAndCallbacks); kept
   apart from SeSoundState: the field types decide the emitted order of the (s32) callback stores. */
typedef struct SeSoundStateWords {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
    u8 unk_0C[0x5C];
    s32 voiceUpdateWord;        /* 0x68 */
    s32 driverPollWord;         /* 0x6C */
    u8 soundContext[0x458];
    s32 unk_4C8;
    s32 unk_4CC;
    s32 unk_4D0;
} SeSoundStateWords;

#define gSoundStateWords (*(SeSoundStateWords *) ((void *) gSeSoundContext - offsetof(SeSoundStateWords, soundContext)))

void seVoiceEnvelopeBindContext(s32 *);
void seVoiceEnvelopePanelOpen(void);
void counterRangeCapture(void);
void func_002CA2C8(void);
void seDriverPoll(void);
s32 gSeSoundContext[52];

/* Sound init stage 3: resets the channels with aux, binds the context, runs two setups, installs func_002CA2C8 and
   seDriverPoll as the voice update and driver poll callbacks, and marks the state enabled. */
void func_002CA268(void) {
    SeSoundState *soundState;

    seChannelsResetWithAux();
    seVoiceEnvelopeBindContext(gSeSoundContext);
    seVoiceEnvelopePanelOpen();
    counterRangeCapture();
    soundState = &gSoundState;
    soundState->voiceUpdate = func_002CA2C8;
    soundState->driverPoll = seDriverPoll;
    soundState->enabled = 1;
}

void seVoiceStartDefault(unsigned int channelHandle);
void seVoiceEnvelopeUpdate();
s32 seVoiceEnvelopeReadCapturedStep(void);
void counterRangeClearBounds(void);
void seInitContextRebind(void);

/* Voice update callback (installed by func_002CA268): captures the counter range, then starts voice 2 (flag 0x20) or
   voice 8 (flag 0x40) and clears the matching state words. */
void func_002CA2C8(void) {
    SeVoiceState *voiceStatus;

    counterRangeCapture();
    gSeChannelPoolStorage[3] = seGetChannelHandle(16);
    voiceStatus = seVoiceStatusGet();
    if (voiceStatus->voiceStartFlags & 0x20) {
        seVoiceStartDefault(2);
        gSeChannelPoolStorage[1931] = seVoiceEnvelopeReadCapturedStep();
        seInitContextRebind();
        counterRangeClearBounds();
        seVoiceEnvelopeUpdate();
        gSeChannelPoolStorage[323] = 0;
    } else if (seVoiceStatusGet()->voiceStartFlags & 0x40) {
        seVoiceStartDefault(8);
        gSeChannelPoolStorage[0] = 1;
        gSeChannelPoolStorage[323] = 0;
    }
}

s32 seVoiceEnvelopeBarsDraw();

void seDriverPoll(void) {
    seVoiceEnvelopeBarsDraw();
}

void seChannelsResetBase(void) {
    extern s32 gSeChannelPoolStorage[];

    mcClearSetupStatus();
    keyGuideAddEntry(gSeChannelPool.channels[0].capacity, gSeChannelPool.channels[0].channelHandle);
    keyGuideAddEntry(gSeChannelPool.channels[1].capacity, gSeChannelPool.channels[1].channelHandle);
    keyGuideAddEntry(gSeChannelPool.channels[2].capacity, gSeChannelPool.channels[2].channelHandle);
    keyGuideCommit();
}

void counterRangeSetup(void);
void counterRangeLoadBounds(void);
void seUpdateVoiceStart(void);
void seDriverUpdateVoices(void);

/* Sound init stage 2: refreshes the send state and the channel bases, binds the context, sets up the counters and
   installs seUpdateVoiceStart and seDriverUpdateVoices as the callbacks. */
void seInitContextRebind(void) {
    seStateRefresh();
    seChannelsResetBase();
    seVoiceEnvelopeBindContext(gSeSoundContext);
    counterRangeSetup();
    counterRangeLoadBounds();
    seVoiceEnvelopeUpdate();
    gSoundStateWords.voiceUpdateWord = (s32) seUpdateVoiceStart;
    gSoundStateWords.driverPollWord = (s32) seDriverUpdateVoices;
}

extern s32 gSeVoiceHandle[];
void seInitTimingAndCallbacks();
s32 seVoiceGetFlag();

void seUpdateVoiceStart(void) {
    extern u8 D_00402858[];
    extern void func_002CA268();
    s32 voiceHandle;
    char voiceFlagMask;

    seVoiceEnvelopeUpdate();
    voiceHandle = seGetChannelHandle(0x10);
    voiceFlagMask = 1;
    gSeVoiceHandle[0] = voiceHandle;
    if ((D_00402858[0]) & voiceFlagMask) {
        if ((seVoiceStatusGet()->voiceStartFlags) & 0x20) {
            seVoiceStartDefault(2);
            D_00402858[0] &= 0xFE;
        }
    } else if ((seVoiceStatusGet()->voiceStartFlags) & 0x20) {
        seVoiceStartDefault(2);
        if (seVoiceGetFlag() != 0) {
            seInitTimingAndCallbacks();
        }
    } else if ((seVoiceStatusGet()->voiceStartFlags) & 0x40) {
        seVoiceStartDefault(8);
        func_002CA268();
    }
}

s32 seVoiceEnvelopeUpdateByMode();

void seDriverUpdateVoices(void) {
    seVoiceEnvelopeUpdateByMode();
}

void seChannelsResetFirstFive(void) {
    extern s32 gSeChannelPoolStorage[];

    mcClearSetupStatus();
    keyGuideAddEntry(gSeChannelPool.channels[0].capacity, gSeChannelPool.channels[0].channelHandle);
    keyGuideAddEntry(gSeChannelPool.channels[1].capacity, gSeChannelPool.channels[1].channelHandle);
    keyGuideAddEntry(gSeChannelPool.channels[2].capacity, gSeChannelPool.channels[2].channelHandle);
    keyGuideAddEntry(gSeChannelPool.channels[3].capacity, gSeChannelPool.channels[3].channelHandle);
    keyGuideAddEntry(gSeChannelPool.channels[4].capacity, gSeChannelPool.channels[4].channelHandle);
    keyGuideCommit();
}

void timingStateSetHandle(s32);
void timingPanelsInit(void);
void timingRowsRefresh(void);
void timingFrameUpdate(void);
void func_002CA620(void);
void seDriverSyncBuffers(void);

/* Sound init stage 4: resets the first five channels, sets the timing handle, runs three steps and installs func_002CA620
   and seDriverSyncBuffers as the callbacks. */
void seInitTimingAndCallbacks(void) {
    seChannelsResetFirstFive();
    timingStateSetHandle((s32) gSeSoundContext);
    timingPanelsInit();
    timingRowsRefresh();
    timingFrameUpdate();
    gSoundStateWords.voiceUpdateWord = (s32) func_002CA620;
    gSoundStateWords.driverPollWord = (s32) seDriverSyncBuffers;
}

void seInitPanelAndCallbacks(void);

/* Voice callback: runs timingFrameUpdate, copies a status word and starts voice 2 or 8 from the voice start flags. */
void func_002CA620(void) {
    timingFrameUpdate();
    gSeChannelPoolStorage[3] = gSeChannelPoolStorage[321];
    if (seVoiceStatusGet()->voiceStartFlags & 0x20) {
        seVoiceStartDefault(2);
        seInitPanelAndCallbacks();
    } else if (seVoiceStatusGet()->voiceStartFlags & 0x40) {
        seVoiceStartDefault(8);
        seInitContextRebind();
    }
    /* kept: the trailing status test is part of the emitted code (a plain call does not match). */
    if (seVoiceStatusGet()) {
        return;
    }
}

s32 timingPanelDraw();

void seDriverSyncBuffers(void) {
    timingPanelDraw();
}

void panelStateWordSet(s32);
void panelStateReset(void);
void panelEntryRefresh(void);
void panelDecodeUpdate(void);
void seVoiceRestartUpdate(void);
void seDriverUpdateStreams(void);

/* Sound init stage 5: sets the panel state word, runs three panel steps and installs seVoiceRestartUpdate and
   seDriverUpdateStreams as the callbacks. */
void seInitPanelAndCallbacks(void) {
    panelStateWordSet((s32) gSeSoundContext);
    panelStateReset();
    panelEntryRefresh();
    panelDecodeUpdate();
    gSoundStateWords.voiceUpdateWord = (s32) seVoiceRestartUpdate;
    gSoundStateWords.driverPollWord = (s32) seDriverUpdateStreams;
}

void seInitTimingAndCallbacks(void);
s32 panelStatusByteGet(void);
s32 panelVoiceListAdvance(void);

/* Voice callback: when the panel status is 1 and a voice is pending, a start is pending; flag 0x20 then starts voice 2 or 3,
   flag 0x40 starts voice 8 and moves on to seInitTimingAndCallbacks. */
void seVoiceRestartUpdate(void) {
    s32 voiceRestartPending;

    voiceRestartPending = 0;
    panelDecodeUpdate();
    gSeChannelPoolStorage[3] = gSeChannelPoolStorage[321];
    if (panelStatusByteGet() == 1) {
        if (gSeChannelPoolStorage[1931] != 0 || gSeChannelPoolStorage[303] != 8) {
            voiceRestartPending = 1;
        }
    }
    if (seVoiceStatusGet()->voiceStartFlags & 0x20) {
        if (voiceRestartPending != 0) {
            if (panelVoiceListAdvance() != 0) {
                seVoiceStartDefault(2);
                panelEntryRefresh();
                panelDecodeUpdate();
            } else {
                seVoiceStartDefault(3);
            }
        }
    } else if (seVoiceStatusGet()->voiceStartFlags & 0x40) {
        seVoiceStartDefault(8);
        seInitTimingAndCallbacks();
    }
    /* kept: the trailing status test is part of the emitted code (a plain call does not match). */
    if (seVoiceStatusGet()) {
        return;
    }
}

s32 panelDrawKeepFontColor();

void seDriverUpdateStreams(void) {
    panelDrawKeepFontColor();
}

s32 seIsInitialized(void) {
    extern s32 gSeChannelPoolStorage[];
    return gSeChannelPoolStorage[0] != 0;
}

extern s32 gSeStarted[];

s32 seIsStarted(void) {
    return gSeStarted[0] != 0;
}

extern s32 gSeSuspended[];

s32 seIsSuspended(void) {
    return gSeSuspended[0] != 0;
}

void seObjectSetSetting31(SeSoundObject *soundObject, s32 pendingSoundSetting31);

void seObjectSetupFromSettings(void) {
    SeSoundObject soundObject;
    s32 firstSoundSetting;
    s32 secondSoundSetting;

    seSoundObjectInit(&soundObject);
    firstSoundSetting = seGetChannelHandle(0x31);
    seObjectSetSetting31(&soundObject, firstSoundSetting);
    secondSoundSetting = seGetChannelHandle(0x32);
    seSoundObjectLayout(&soundObject, secondSoundSetting);
    seSoundObjectDraw(&soundObject);
}

/* .bss, autobss: the uninitialized data of this file, in address order. */
extern s32 gSeStarted[];
extern s32 gSeSuspended[];
u32 D_005F0800[243];

unsigned int gSeTextBoxDefaults[8] = {
    65, 195, 385, 56, 65, 185, 385, 77
};

s32 gSeVoiceHandle[25];

/* .bss, autobss: the uninitialized data of this file, in address order. */
s32 gSeChannelPoolStorage[3];
