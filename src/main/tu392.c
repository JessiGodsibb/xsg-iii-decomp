#include "common.h"
#include "main/tu174.h"
#include "shared.h"
#include "main/tu175.h"
typedef signed char s8;
typedef int s32;
#include "main/xc_decode.h"
#include "main/tu105.h"
#include "main/njPlane.h"
#include "main/njString.h"
#include "main/tu162.h"

int sbNativeOwnerAdd(const char *name, SbNativeMethod *methods);
void scriptRegisterNatives(void);
extern SbNativeMethod talkNativeTable[];
extern SbNativeMethod g2pathNativeTable[];
extern SbNativeMethod segNativeTable[];

/* .sdata of this file (0x69D7B8-0x69D7D0): the module names of scriptRegisterNatives. */
/*
 * Registers three native groups with the script VM: "talk" (table 0x3ec868),
 * "g2path" (table 0x3ec8f0) and "seg" (table 0x3ec918); the group names sit at
 * "seg", "database" and "modelviewer".
 */
void scriptRegisterNatives(void)
{
    sbNativeOwnerAdd("seg", talkNativeTable);
    sbNativeOwnerAdd("database", g2pathNativeTable);
    sbNativeOwnerAdd("modelviewer", segNativeTable);
}

#define offsetof(type, field) ((u32) &((type *) 0)->field)
#define CONTAINER_OF(member, type, field) ((type *) ((void *) (member) - offsetof(type, field)))

/* One of the 3 plane objects of the state block (gPlaneObject, stride 0x810): positions, the flags and the text planes. */
typedef struct PlaneObjectSlot {
    NjPlane plane;
    u8 unmodeled_80[0x40];
} PlaneObjectSlot;

typedef struct PlaneObject {
    f32 positionX;
    f32 positionY;
    u8 unk_08[0x10 - 0x08];
    f32 unk_10;
    f32 unk_14;
    u8 unk_18[0x20 - 0x18];
    f32 unk_20;
    f32 unk_24;
    u8 unk_28[0x30 - 0x28];
    s8 cursorRow;
    u8 unk_31[0x100 - 0x31];
    PlaneObjectSlot planeSlots[5];
    u8 strings[3][0x100];
    u8 unk_7C0[0x800 - 0x7C0];
    s32 isLeftShifted;
    s8 flags;
    u8 unk_805[0x810 - 0x805];
} PlaneObject;

/* One of the 15 voice records (0x10 bytes each, from +0x1870): the bytes +0x0C and +0x0D are the flags. */
typedef struct VoiceRecord {
    u8 voiceKind;
    u8 unk_01[3];
    s32 stringLimitA;
    s32 stringLimitB;
    s8 flagC;
    s8 flagD;
    u8 unk_0E[2];
} VoiceRecord;

typedef struct SoundDriver {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
    s32 unk_0C;
    s32 unk_10;
    s32 unk_14;
    s32 unk_18;
    s32 unk_1C;
    s32 unk_20;
    s32 unk_24;
    s32 unk_28;
    s32 unk_2C;
    s32 unk_30;
    s32 unk_34;
    u8 unk_38[0x8];
    PlaneObject planeObjects[3];
    VoiceRecord voiceRecords[15];
    f32 cachedPositionA[2];
    u8 unk_1968[0x1970 - 0x1968];
    f32 cachedPositionB[2];
    u8 unk_1978[0x1980 - 0x1978];
    NjString textLayoutString;
    u8 unk_1A88[0x1A90 - 0x1A88];
    NjPlane textLayoutPlaneA;
    u8 unk_1B10[0x1B50 - 0x1B10];
    NjPlane textLayoutPlaneB;
    u8 unk_1BD0[0x1C10 - 0x1BD0];
    f32 layoutX;
    f32 layoutY;
    u8 unk_1C18[0x1C20 - 0x1C18];
    f32 layoutMarginA;
    f32 layoutMarginB;
    u8 unk_1C28[0x1C30 - 0x1C28];
    u8 layoutStrings[3][0x100];
    s32 setupStep;
    s32 pollStatus;
    s32 planeRecordIndex[3];
    s32 voiceIndexList[15];
    s32 largePoolBuffer;
    s32 smallPoolBuffer;
    s32 loadState;
    s32 lastSelectedRecord;
    s32 loadedRecordValue;
    s8 activePlaneIndex;
    s8 voiceRecordPhase;
    s8 selectedRecordIndex;
    s8 selectedVoiceSlot;
    s8 activeVoiceCount;
    u8 unk_1F99[0x1FC0 - 0x1F99];
} SoundDriver;

typedef struct PlaneObjectView {
    f32 positionX;
    f32 positionY;
    u8 unk_08[0x10 - 0x08];
    f32 unk_10;
    f32 unk_14;
    u8 unk_18[0x20 - 0x18];
    f32 unk_20;
    f32 unk_24;
    u8 unk_28[0x800 - 0x28];
    s32 isLeftShifted;
    u8 unk_804[0x810 - 0x804];
} PlaneObjectView;

typedef struct PlaneSlot {
    NjPlane plane;
    u8 unk_80[0x40];
} PlaneSlot;

typedef struct PlaneObjectThird {
    f32 positionX;
    f32 positionY;
    u8 unk_08[0x30 - 0x08];
    s8 cursorRow;
    u8 unk_31[0x100 - 0x31];
    PlaneSlot planeSlots[5];
    u8 strings[3][0x100];
    u8 unk_7C0[0x800 - 0x7C0];
    s32 isLeftShifted;
    s8 flags;
} PlaneObjectThird;

typedef enum LoadedRecordSlot {
    LOADED_RECORD_SLOT_NONE = 0
} LoadedRecordSlot;

typedef struct SoundDriverOther {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
    s32 unk_0C;
    s32 unk_10;
    s32 unk_14;
    s32 unk_18;
    s32 unk_1C;
    s32 unk_20;
    s32 unk_24;
    s32 unk_28;
    s32 unk_2C;
    s32 unk_30;
    s32 unk_34;
    u8 unk_38[0x8];
    PlaneObjectView planeObjects[3];
    VoiceRecord voiceRecords[15];
    u8 unk_1960[0x1F30 - 0x1960];
    s32 unk_1F30;
    s32 pollStatus;
    s32 unk_1F38[3];
    u8 unk_1F44[0x1F80 - 0x1F44];
    s32 largePoolBuffer;
    s32 smallPoolBuffer;
    s32 unk_1F88;
    LoadedRecordSlot unk_1F8C;
    s32 loadedRecordValue;
    s8 unk_1F94;
    s8 unk_1F95;
    s8 selectedRecordIndex;
    s8 unk_1F97;
    u8 unk_1F98[0x1FC0 - 0x1F98];
} SoundDriverOther;

static s32 gSoundFlagA;
static s32 gSoundFlagB;
static s32 gSoundFlagC;
extern SoundDriver gSoundDriver[];
s32 memPoolAlloc(s32);
s32 messageTextGet(s32);
void seVoiceStatusReset(void);
void sineWavesReset(void);
void func_002D6180(void);
void stateSendTablePacket();
s32 soundTableValueGet();
void func_002D67C0(void);
s32 memset();
void xglPadSetRepeat(int port, unsigned short mask, int delay, int interval);

void soundDriverInit(void) {
    gSoundDriver[0].setupStep = 4;
    gSoundDriver[0].planeRecordIndex[1] = 1;
    gSoundDriver[0].planeRecordIndex[2] = 2;
    gSoundDriver[0].selectedRecordIndex = 0;
    gSoundDriver[0].voiceRecordPhase = 0;
    gSoundDriver[0].activePlaneIndex = 0;
    gSoundDriver[0].planeRecordIndex[0] = 0;
    gSoundDriver[0].selectedVoiceSlot = 0;
    gSoundDriver[0].largePoolBuffer = memPoolAlloc(0x54000);
    gSoundDriver[0].smallPoolBuffer = memPoolAlloc(0x20000);
    stateSendTablePacket();
    gSoundDriver[0].unk_00 = 0x10;
    gSoundDriver[0].unk_04 = soundTableValueGet(4);
    gSoundDriver[0].unk_08 = 0x40;
    gSoundDriver[0].unk_0C = soundTableValueGet(3);
    gSoundDriver[0].unk_10 = 0x20;
    gSoundDriver[0].unk_14 = soundTableValueGet(2);
    gSoundDriver[0].unk_18 = 8;
    gSoundDriver[0].unk_1C = soundTableValueGet(1);
    gSoundDriver[0].unk_20 = 4;
    gSoundDriver[0].unk_28 = 2;
    gSoundDriver[0].unk_24 = 0;
    gSoundDriver[0].unk_2C = messageTextGet(0x23);
    gSoundDriver[0].unk_30 = 1;
    gSoundDriver[0].unk_34 = 0;
    func_002D67C0();
    memset(gSoundDriver[0].voiceRecords, 0, 0xF0);
    func_002D6180();
    sineWavesReset();
    gSoundDriver[0].lastSelectedRecord = 0;
    xglPadSetRepeat(0, 0xF00C, 0xA, 3);
    seVoiceStatusReset();
    gSoundDriver[0].pollStatus = 0;
    gSoundFlagA = 0;
    gSoundFlagB = 0;
    gSoundFlagC = 0;
}

s32 soundTableValueGet(s32 subtableIndex);
void sineWavesAdvance();
void seVoiceStatusUpdateFromPad();
void mcClearSetupStatus();
void planeObjectLoadTableRecord(void);
void stateObjectSetup(void);
void func_002D3F70(void);
void func_002D4130(void);
void soundDriverStepPlaneRecords(void);
void func_002D4710(void);
s32 helpBarTextSet(s32);

/* Per-frame sound update: the sine waves, the poll flags, then the step of the current pollStatus. */
void func_002D3D38(void) {
    sineWavesAdvance();
    seVoiceStatusUpdateFromPad();
    func_002D3F70();
    switch (gSoundDriver[0].pollStatus) {
    case 0:
        mcClearSetupStatus();
        keyGuideAddEntry(gSoundDriver[0].unk_00, gSoundDriver[0].unk_04);
        keyGuideAddEntry(gSoundDriver[0].unk_08, gSoundDriver[0].unk_0C);
        keyGuideAddEntry(gSoundDriver[0].unk_10, gSoundDriver[0].unk_14);
        keyGuideAddEntry(gSoundDriver[0].unk_28, gSoundDriver[0].unk_2C);
        keyGuideAddEntry(gSoundDriver[0].unk_30, gSoundDriver[0].unk_34);
        keyGuideCommit();
        func_002D4130();
        func_002D4710();
        break;
    case 1:
        soundDriverStepPlaneRecords();
        break;
    case 2:
        mcClearSetupStatus();
        keyGuideAddEntry(gSoundDriver[0].unk_00, gSoundDriver[0].unk_04);
        keyGuideAddEntry(gSoundDriver[0].unk_08, gSoundDriver[0].unk_0C);
        keyGuideAddEntry(gSoundDriver[0].unk_18, gSoundDriver[0].unk_1C);
        keyGuideAddEntry(gSoundDriver[0].unk_20, gSoundDriver[0].unk_24);
        keyGuideAddEntry(gSoundDriver[0].unk_28, gSoundDriver[0].unk_2C);
        keyGuideAddEntry(gSoundDriver[0].unk_30, gSoundDriver[0].unk_34);
        keyGuideCommit();
        stateObjectSetup();
        break;
    case 3:
        planeObjectLoadTableRecord();
        break;
    }
    ((void (*)(s32)) helpBarTextSet)(soundTableValueGet(0));
    sheetSetIndex(gSoundDriver[0].loadedRecordValue);
}

extern u8 D_00402858[];
extern s32 gSoundUpdateMode[];
s32 xglFontFlush();
void func_002D4578(void);
s32 func_002D48C8();
void stateRefreshTables();

void frameStateUpdate(void) {
    switch (gSoundUpdateMode[0]) {
    case 1:
        func_002D4578();
        break;
    case 3:
        func_002D48C8();
        break;
    }
    if (D_00402858[0] & 8) {
        stateRefreshTables();
    }
    xglFontFlush();
}

s32 memPoolFree(s32);

void releaseStateBuffers(void) {
    gSoundDriver[0].loadState = 0;
    memPoolFree(gSoundDriver[0].largePoolBuffer);
    memPoolFree(gSoundDriver[0].smallPoolBuffer);
    helpBarTextSet(0);
}

typedef struct VoiceStatusHalves {
    u16 statusBits00;
    u16 statusBits02;
    u16 voiceFlags;
    u16 statusBits06;
} VoiceStatusHalves;

VoiceStatusHalves *seVoiceStatusGet(void);
void func_002D4230(void);
void func_002D42D8(void);
void func_002D6478(void);
s32 stateStatusPoll(void);
void func_002D6598(void);
void func_002D6678(void);

/* Sets gSoundFlagA/B/C from the voice status bits and clears the D_00402858 flag 0x08 when it is done. */
void func_002D3F70(void) {
    s32 flagByte;
    s32 pollStatus;
    s32 setupBase;
    s32 setupStep;
    s32 polled;
    s32 flagA;

    gSoundFlagA = 0;
    flagByte = D_00402858[0];
    gSoundFlagB = 0;
    gSoundFlagC = 0;
    if ((flagByte & 8) != 0) {
        if ((seVoiceStatusGet()->voiceFlags & 0x20) == 0) {
            return;
        }
        D_00402858[0] = D_00402858[0] & 0xF7;
        return;
    }
    pollStatus = gSoundDriver[0].pollStatus;
    setupBase = (s32) gSoundDriver;
    if (pollStatus == 1) {
        setupBase = gSoundDriver[0].setupStep;
        if (setupBase == pollStatus) {
            goto flagsTail;
        }
        if (setupBase != 3) {
            func_002D4230();
            func_002D42D8();
        }
    }
    setupStep = gSoundDriver[0].setupStep;
    switch (setupStep) {
    case 1:
    case 3:
        goto flagsTail;
    default:
        goto flagsSetupOther;
    }
flagsSetupOther:
    if ((seVoiceStatusGet()->voiceFlags & 0x20) != 0) {
        func_002D6478();
    }
    if ((seVoiceStatusGet()->voiceFlags & 0x40) != 0) {
        polled = stateStatusPoll();
        flagA = gSoundFlagA;
        if (polled != 0) {
            flagA = 1;
        }
        gSoundFlagA = flagA;
    }
flagsTail:
    if ((seVoiceStatusGet()->voiceFlags & 0x10) != 0) {
        gSoundFlagA = 1;
    }
    func_002D6598();
    if ((seVoiceStatusGet()->voiceFlags & 4) != 0) {
        func_002D6678();
    }
    if ((seVoiceStatusGet()->voiceFlags & 2) != 0) {
        gSoundFlagB = 1;
    }
    if (((seVoiceStatusGet()->voiceFlags & 1) & 0xFFFF) == 0) {
        return;
    }
    gSoundFlagC = 1;
}

s32 soundFlagAIsSet(void) {
    return gSoundFlagA != 0;
}

s32 soundFlagBIsSet(void) {
    return gSoundFlagB != 0;
}

s32 soundFlagCIsSet(void) {
    return gSoundFlagC != 0;
}

extern f32 gPlaneBasePosition[];

void func_002D4A10(PlaneObject *planeObject);
void planeObjectSetPosition(PlaneObject *planeObject, f32 positionX, f32 positionY);

void func_002D4C50(PlaneObject *planeObject, s32 recordIndex);

/* Setup step 1 of the sound driver: the three plane objects, their positions and their record indices. */
void func_002D4130(void) {
    f32 planeX;

    func_002D4A10(&gSoundDriver[0].planeObjects[0]);
    planeX = 520.0f;
    func_002D4A10(&gSoundDriver[0].planeObjects[1]);
    func_002D4A10(&gSoundDriver[0].planeObjects[2]);
    gSoundDriver[0].planeObjects[0].isLeftShifted = 1;
    gSoundDriver[0].voiceRecordPhase = gSoundDriver[0].selectedRecordIndex;
    gSoundDriver[0].planeObjects[1].isLeftShifted = 0;
    gSoundDriver[0].planeObjects[2].isLeftShifted = 0;
    gSoundDriver[0].activePlaneIndex = 0;
    planeObjectSetPosition(&gSoundDriver[0].planeObjects[0], planeX, gPlaneBasePosition[1]);
    planeObjectSetPosition(&gSoundDriver[0].planeObjects[1], planeX, gPlaneBasePosition[3]);
    planeObjectSetPosition(&gSoundDriver[0].planeObjects[2], planeX, gPlaneBasePosition[5]);
    func_002D4C50(&gSoundDriver[0].planeObjects[0], 0);
    func_002D4C50(&gSoundDriver[0].planeObjects[1], 1);
    func_002D4C50(&gSoundDriver[0].planeObjects[2], 2);
    gSoundDriver[0].pollStatus = 1;
}

void seVoiceStartDefault(unsigned int handle);

static inline void voiceCounterStep(void) {
    gSoundDriver[0].activePlaneIndex--;
    if (gSoundDriver[0].activePlaneIndex < 0) {
        gSoundDriver[0].activePlaneIndex = 0;
        gSoundDriver[0].voiceRecordPhase--;
        if (gSoundDriver[0].voiceRecordPhase < 0) {
            gSoundDriver[0].voiceRecordPhase = 14;
        }
    }
}

/* Voice status 0x1000: starts voice 1 and steps the plane slot back when the slot's record is free. */
void func_002D4230(void) {
    VoiceStatusHalves *status;

    status = seVoiceStatusGet();
    if (status->voiceFlags & 0x1000) {
        if (gSoundDriver[0].planeRecordIndex[gSoundDriver[0].activePlaneIndex] == 0) {
            if (seVoiceStatusGet()->statusBits02 & 0x1000) {
                seVoiceStartDefault(1);
                voiceCounterStep();
            }
        } else {
            seVoiceStartDefault(1);
            voiceCounterStep();
        }
    }
}

static inline void voiceCounterAdvance(void) {
    gSoundDriver[0].activePlaneIndex++;
    if (gSoundDriver[0].activePlaneIndex >= 3) {
        gSoundDriver[0].activePlaneIndex = 2;
        gSoundDriver[0].voiceRecordPhase++;
        if (gSoundDriver[0].voiceRecordPhase >= 15) {
            gSoundDriver[0].voiceRecordPhase = 0;
        }
    }
}

/* Voice status 0x4000: starts voice 1 and steps the plane slot forward when the slot's record is free. */
void func_002D42D8(void) {
    VoiceStatusHalves *status;

    status = seVoiceStatusGet();
    if (status->voiceFlags & 0x4000) {
        if (gSoundDriver[0].planeRecordIndex[gSoundDriver[0].activePlaneIndex] == 14) {
            if (seVoiceStatusGet()->statusBits02 & 0x4000) {
                seVoiceStartDefault(1);
                voiceCounterAdvance();
            }
        } else {
            seVoiceStartDefault(1);
            voiceCounterAdvance();
        }
    }
}

s32 axisStepToLimit(PlaneObject *planeObject);
void stateObjectResetX(PlaneObject *planeObject);
void voiceTableRecordRead(s32 *voiceRecordWords, s32 voiceIndex);

void soundDriverStepPlaneRecords(void) {
    s32 recordWords[12];
    s32 phase;
    u8 selected;

    ((SoundDriverOther *) &gSoundDriver)[0].planeObjects[0].isLeftShifted = 0;
    ((SoundDriverOther *) &gSoundDriver)[0].planeObjects[1].isLeftShifted = 0;
    ((SoundDriverOther *) &gSoundDriver)[0].planeObjects[2].isLeftShifted = 0;
    ((SoundDriverOther *) &gSoundDriver)[0]
        .planeObjects[gSoundDriver[0].activePlaneIndex]
        .isLeftShifted = 1;
    phase = gSoundDriver[0].voiceRecordPhase;
    ((SoundDriverOther *) &gSoundDriver)[0].unk_1F38[0] = phase;
    if (phase >= 15) {
        ((SoundDriverOther *) &gSoundDriver)[0].unk_1F38[0] = phase - 15;
    }
    ((SoundDriverOther *) &gSoundDriver)[0].unk_1F38[1] = phase + 1;
    if (phase + 1 >= 15) {
        ((SoundDriverOther *) &gSoundDriver)[0].unk_1F38[1] = phase - 14;
    }
    ((SoundDriverOther *) &gSoundDriver)[0].unk_1F38[2] = phase + 2;
    if (phase + 2 >= 15) {
        ((SoundDriverOther *) &gSoundDriver)[0].unk_1F38[2] = phase - 13;
    }
    selected = ((SoundDriverOther *) &gSoundDriver)[0]
                   .unk_1F38[gSoundDriver[0].activePlaneIndex];
    gSoundDriver[0].selectedRecordIndex = selected;
    if ((s8) selected != gSoundDriver[0].lastSelectedRecord) {
        sineWavesReset();
    }
    func_002D4C50(&((SoundDriverOther *) &gSoundDriver)[0].planeObjects[0],
                                 ((SoundDriverOther *) &gSoundDriver)[0].unk_1F38[0]);
    func_002D4C50(&((SoundDriverOther *) &gSoundDriver)[0].planeObjects[1],
                                 ((SoundDriverOther *) &gSoundDriver)[0].unk_1F38[1]);
    func_002D4C50(&((SoundDriverOther *) &gSoundDriver)[0].planeObjects[2],
                                 ((SoundDriverOther *) &gSoundDriver)[0].unk_1F38[2]);
    if (gSoundDriver[0].setupStep == 1) {
        if (axisStepToLimit(&((SoundDriverOther *) &gSoundDriver)[0].planeObjects[0]) != 0) {
            if (axisStepToLimit(&((SoundDriverOther *) &gSoundDriver)[0].planeObjects[1]) != 0) {
                if (axisStepToLimit(&((SoundDriverOther *) &gSoundDriver)[0].planeObjects[2]) != 0) {
                    gSoundDriver[0].setupStep = 2;
                }
            }
        }
    }
    if (gSoundDriver[0].setupStep == 3) {
        if (axisStepToLimit(&((SoundDriverOther *) &gSoundDriver)[0].planeObjects[0]) != 0) {
            if (axisStepToLimit(&((SoundDriverOther *) &gSoundDriver)[0].planeObjects[1]) != 0) {
                if (axisStepToLimit(&((SoundDriverOther *) &gSoundDriver)[0].planeObjects[2]) != 0) {
                    gSoundDriver[0].setupStep = 4;
                    gSoundDriver[0].pollStatus = 2;
                }
            }
        }
    }
    stateObjectResetX(&((SoundDriverOther *) &gSoundDriver)[0].planeObjects[0]);
    stateObjectResetX(&((SoundDriverOther *) &gSoundDriver)[0].planeObjects[1]);
    stateObjectResetX(&((SoundDriverOther *) &gSoundDriver)[0].planeObjects[2]);
    voiceTableRecordRead(recordWords,
                                        gSoundDriver[0].selectedRecordIndex);
    ((SoundDriverOther *) &gSoundDriver)[0].unk_1F8C =
        gSoundDriver[0].selectedRecordIndex;
    gSoundDriver[0].loadedRecordValue = recordWords[5];
}

extern PlaneObject gPlaneObject[];
s32 xglFontGetStateMask();
s32 xglFontGetColorIndex();
void soundPlaneObjectDraw();
void xglFontFreeBuffer();
s32 xglFontSetColorIndex(s32 colorIndex);
u8 sineWaveValue32(void);
void fontDrawRotatedSpriteU143(s16 *position, s32 mode, s32 width, s32 height);
void stateObjectInitPlane(PlaneObject *planeObject);
void func_002D5658(PlaneObject *planeObject);
extern f32 gSoundPanelPositions[];

void func_002D4578(void) {
    s16 position[4];
    s32 stateMask;
    s32 colorIndex;

    stateMask = xglFontGetStateMask();
    colorIndex = xglFontGetColorIndex();
    soundPlaneObjectDraw(&gPlaneObject[0]);
    soundPlaneObjectDraw(&((PlaneObjectView *) &gPlaneObject)[1]);
    soundPlaneObjectDraw(&((PlaneObjectView *) &gPlaneObject)[2]);
    xglFontFlush();
    stateObjectInitPlane(&gPlaneObject[0]);
    stateObjectInitPlane(&((PlaneObjectView *) &gPlaneObject)[1]);
    stateObjectInitPlane(&((PlaneObjectView *) &gPlaneObject)[2]);
    position[0] = ((s32) gSoundPanelPositions[0] << 4) + 28664;
    position[1] = ((s32) gSoundPanelPositions[1] << 4) + 29176;
    position[2] = ((s32) gSoundPanelPositions[2] << 4) + 28664;
    position[3] = ((s32) gSoundPanelPositions[3] << 4) + 29176;
    xglFontFreeBuffer();
    xglFontSetColorIndex(0x00FFFF02);
    fontQueueColorState((s32) ((((u64) (u8) sineWaveValue32()) << 24) | 0x00804848));
    fontDrawRotatedSpriteU143(position, 0, 256, 256);
    fontDrawRotatedSpriteU143(&position[2], 2, 256, 256);
    fontQueueColorState(0x5A71802F);
    func_002D5658(&gPlaneObject[0]);
    func_002D5658(&((PlaneObjectView *) &gPlaneObject)[1]);
    func_002D5658(&((PlaneObjectView *) &gPlaneObject)[2]);
    fontQueueColorState(stateMask);
    xglFontSetColorIndex(colorIndex);
}

/* Setup step 1: the plane object positions and the -49.9 start offsets, then setupStep = 1. */
void func_002D4710(void) {
    f32 zero;

    gSoundDriver[0].planeObjects[0].unk_20 = gPlaneBasePosition[0] - 20.0f;
    gSoundDriver[0].planeObjects[1].unk_20 = gPlaneBasePosition[2];
    gSoundDriver[0].planeObjects[2].unk_20 = gPlaneBasePosition[4];
    gSoundDriver[0].planeObjects[0].unk_24 = gPlaneBasePosition[1];
    gSoundDriver[0].planeObjects[1].unk_24 = gPlaneBasePosition[3];
    gSoundDriver[0].planeObjects[2].unk_24 = gPlaneBasePosition[5];
    gSoundDriver[0].planeObjects[0].unk_10 = -49.9f;
    zero = 0.0f;
    gSoundDriver[0].planeObjects[1].unk_10 = -49.9f;
    gSoundDriver[0].planeObjects[2].unk_10 = -49.9f;
    gSoundDriver[0].planeObjects[2].unk_14 = zero;
    gSoundDriver[0].planeObjects[1].unk_14 = zero;
    gSoundDriver[0].planeObjects[0].unk_14 = zero;
    gSoundDriver[0].setupStep = 1;
}

/* Setup step 3: the text plane object positions (the 520 / 49.9 layout values), then setupStep = 3. */
void func_002D4788(void) {
    f32 left;
    f32 top;
    f32 right;
    f32 y0;
    f32 y1;
    f32 y2;

    right = 520.0f;
    left = 49.9f;
    top = 0.0f;
    y0 = gPlaneBasePosition[1];
    y1 = gPlaneBasePosition[3];
    y2 = gPlaneBasePosition[5];
    gSoundDriver[0].planeObjects[0].unk_20 = right;
    gSoundDriver[0].planeObjects[1].unk_20 = right;
    gSoundDriver[0].planeObjects[0].unk_10 = left;
    gSoundDriver[0].planeObjects[1].unk_10 = left;
    gSoundDriver[0].planeObjects[2].unk_14 = top;
    gSoundDriver[0].planeObjects[1].unk_14 = top;
    gSoundDriver[0].planeObjects[2].unk_20 = right;
    gSoundDriver[0].planeObjects[0].unk_24 = y0;
    gSoundDriver[0].planeObjects[1].unk_24 = y1;
    gSoundDriver[0].planeObjects[2].unk_24 = y2;
    gSoundDriver[0].planeObjects[2].unk_10 = left;
    gSoundDriver[0].planeObjects[0].unk_14 = top;
    gSoundDriver[0].setupStep = 3;
}

void func_002D4A10();
void func_002D4C50();
void func_002D58D0();
void func_002D5C80();

void stateObjectSetup(void) {
    PlaneObject *planeObject;
    SoundDriver *soundDriver;

    planeObject = gPlaneObject;
    soundDriver = CONTAINER_OF(planeObject, SoundDriver, planeObjects);
    func_002D4A10(planeObject);
    soundDriver->planeObjects[0].isLeftShifted = 1;
    planeObjectSetPosition(planeObject, gPlaneBasePosition[0], gPlaneBasePosition[1]);
    func_002D4C50(planeObject, soundDriver->selectedRecordIndex);
    func_002D58D0();
    func_002D5C80();
    soundDriver->pollStatus = 3;
}

void voiceRecordBegin();
void voiceRecordEnd();
void voiceTableRecordRead();

void planeObjectLoadTableRecord(void) {
    PlaneObject *planeObject;
    SoundDriver *soundDriver;
    s32 voiceRecordWords[0xC];
    s32 loadedRecordValue;

    voiceRecordBegin();
    planeObject = gPlaneObject;
    soundDriver = CONTAINER_OF(planeObject, SoundDriver, planeObjects);
    func_002D4C50(planeObject, soundDriver->selectedRecordIndex);
    voiceRecordEnd();
    voiceTableRecordRead(voiceRecordWords, soundDriver->selectedRecordIndex);
    loadedRecordValue = voiceRecordWords[7];
    soundDriver->loadedRecordValue = loadedRecordValue;
}

void soundPlaneObjectDraw(PlaneObjectThird *planeObject);
void func_002D59E0(void);
void func_002D5E28(void);

/* Draws the title strings and the sine-faded sprites of the sound panel (setup step 3 frames). */
s32 func_002D48C8(void) {
    s16 position[4];
    s32 stateMask;
    s32 colorIndex;

    soundPlaneObjectDraw(&gSoundDriver[0].planeObjects[0]);
    func_002D59E0();
    func_002D5E28();
    stateMask = xglFontGetStateMask();
    colorIndex = xglFontGetColorIndex();
    position[0] = (((s32) gSoundPanelPositions[4] << 4) + 28664);
    position[1] = (((s32) gSoundPanelPositions[5] << 4) + 29176);
    position[2] = (((s32) gSoundPanelPositions[6] << 4) + 28664);
    position[3] = (((s32) gSoundPanelPositions[7] << 4) + 29176);
    xglFontFreeBuffer();
    xglFontSetColorIndex(0x00FFFF02);
    fontQueueColorState((s32) ((((u64) (s32) (128 - sineWaveValue32())) << 24) | 0x00804848));
    fontDrawRotatedSpriteU143(position, 3, 272, 272);
    fontDrawRotatedSpriteU143(&position[2], 1, 272, 272);
    fontQueueColorState(stateMask);
    return xglFontSetColorIndex(colorIndex);
}

void stateObjectBegin(void) {

}

void stateObjectEnd(void) {

}

s32 njPlaneSetOrigin(s32 *, f32, f32);
void njStringReset(void *string);
void njStringSetTint(void *string, u64 colour);
s32 njPlaneInit();

/* Initialises one plane object: its position, the four plane slots (origins and tints) and the three string blocks. */
void func_002D4A10(PlaneObject *planeObject) {
    f32 zero;
    NjPlane *planeSlot0;
    NjPlane *planeSlot1;
    NjPlane *planeSlot2;
    NjPlane *planeSlot3;
    NjPlane *planeSlot4;
    u8 *stringA;
    u8 *stringB;
    u8 *stringC;

    planeSlot3 = &planeObject->planeSlots[3].plane;
    planeSlot0 = &planeObject->planeSlots[0].plane;
    planeSlot1 = &planeObject->planeSlots[1].plane;
    stringA = planeObject->strings[0];
    stringB = planeObject->strings[1];
    planeSlot2 = &planeObject->planeSlots[2].plane;
    zero = 0.0f;
    planeObject->positionY = zero;
    planeObject->positionX = zero;
    njPlaneInit(planeSlot3);
    njPlaneSetTint(planeSlot3, zero, zero, zero);
    njPlaneSetOrigin(planeSlot3, 75.0f, 65.0f);
    planeSlot4 = &planeObject->planeSlots[4].plane;
    njPlaneInit(planeSlot4);
    njPlaneSetOrigin(planeSlot4, 71.0f, 61.0f);
    njPlaneInit(planeSlot0);
    njPlaneSetTint(planeSlot0, zero, zero, zero);
    njPlaneSetOrigin(planeSlot0, 26.0f, 10.0f);
    njPlaneInit(planeSlot1);
    njPlaneSetTint(planeSlot1, zero, zero, zero);
    njPlaneSetOrigin(planeSlot1, 26.0f, 10.0f);
    njPlaneInit(planeSlot2);
    njPlaneSetTint(planeSlot2, zero, zero, zero);
    njPlaneSetOrigin(planeSlot2, 26.0f, 10.0f);
    njStringReset(planeObject->strings[0]);
    njStringSetTint(planeObject->strings[0], 0x80808080);
    njStringSetZoom((NjString *) planeObject->strings[0], 0xF, 0xF);
    njStringSetFlags((NjString *) planeObject->strings[0], 0xC);
    njStringReset(planeObject->strings[1]);
    njStringSetTint(planeObject->strings[1], 0x80808080);
    njStringSetZoom((NjString *) planeObject->strings[1], 0xF, 0xF);
    njStringSetFlags((NjString *) planeObject->strings[1], 0xC);
    stringC = planeObject->strings[2];
    njStringReset(stringC);
    njStringSetTint(stringC, 0x80808080);
    njStringSetZoom((NjString *) stringC, 0xE, 0xE);
    njStringSetFlags((NjString *) stringC, 0xC);
    planeObject->isLeftShifted = 0;
    planeObject->flags = 0;
}

void planeObjectSetPosition(PlaneObject *planeObject, f32 positionX, f32 positionY) {
    planeObject->positionX = positionX;
    planeObject->positionY = positionY;
}

extern unsigned char D_00403AF0[];

/* Copies one voice record into a plane object: its cursor row, the two string limits and the flags 1, 2 and 4. */
void func_002D4C50(PlaneObject *planeObject, s32 recordIndex) {
    planeObject->cursorRow = gSoundDriver[0].voiceRecords[recordIndex].voiceKind;
    njStringSetCounter((NjString *) planeObject->strings[0], gSoundDriver[0].voiceRecords[recordIndex].stringLimitA);
    njStringSetCounter((NjString *) planeObject->strings[1], gSoundDriver[0].voiceRecords[recordIndex].stringLimitB);
    planeObject->flags = 0;
    if (((s8 *) D_00403AF0)[recordIndex] != 0) {
        planeObject->flags = 1;
    }
    if (gSoundDriver[0].voiceRecords[recordIndex].flagC != 0) {
        planeObject->flags |= 2;
    }
    if (gSoundDriver[0].voiceRecords[recordIndex].flagD != 0) {
        planeObject->flags |= 4;
    }
}

extern s32 gPlaneResetMode[];

void stateObjectResetX(PlaneObject *planeObject) {
    if (gPlaneResetMode[0] == 2) {
        if (planeObject->isLeftShifted != 0) {
            planeObjectSetPosition(planeObject, gPlaneBasePosition[0] - 20.0f, planeObject->positionY);
        } else {
            planeObjectSetPosition(planeObject, gPlaneBasePosition[0], planeObject->positionY);
        }
    }
    planeObjectSetPosition(planeObject, planeObject->positionX, planeObject->positionY);
}

extern s32 D_00550F10[];

extern s32 D_00550F18[];

s32 njPlaneDrawGlyph();

#define GS_COORD(v) ((((v) + 0x700) << 4) - 8)



s32 xglFontDrawStringScaled(s32 startX, s32 startY, s8 *text, s32 scale);
s32 xglFontDrawRightAligned16(s32 x, s32 y, s32 text, s32 size);
void fontQueueRectTwoColors(FontRect *rect, u32 first, u32 second, u32 nibbles);
void statePlaneDrawCursor(s32 cursorX, s32 cursorY, s32 selected);
void njPlaneTintVectorSetRgba(void *frame, s32 a, s32 b, s32 c, s32 d);
void xglFontQueueLineScaled(u64 start, u64 end, void *frame);
s32 commandStatByKind(s32 a, s32 b);
void xglDirectQueueAppendTextureTrans(s32 value);
void njStringDraw(NjString *string);
s32 njPlaneSetOffset(s32 *, f32, f32);
s32 njPlaneSubmitGsRecords();

void soundPlaneObjectDraw(PlaneObjectThird *planeObject) {
    s32 stateMask;
    s32 colorIndex;
    s32 x;
    s32 y;
    f32 yFloat;
    DoublewordVector4 start;
    DoublewordVector4 end;
    u8 color[16];
    s32 record[12];
    FontRect rect;

    x = planeObject->positionX;
    y = planeObject->positionY;
    stateMask = xglFontGetStateMask();
    colorIndex = xglFontGetColorIndex();
    yFloat = y;
    rect.left = GS_COORD(x);
    rect.top = GS_COORD(y + 32);
    rect.right = GS_COORD(x + 431);
    rect.bottom = GS_COORD(y + 135);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0x73221E1D, 1);
    rect.left = GS_COORD(x + 4);
    rect.top = GS_COORD(y + 36);
    rect.right = GS_COORD(x + 216);
    rect.bottom = GS_COORD(y + 54);
    fontQueueRectTwoColors(&rect, 0x803A2823, 0x803A2823, 0x101);
    rect.left = GS_COORD(x + 216);
    rect.right = GS_COORD(x + 428);
    fontQueueRectTwoColors(&rect, 0x803A2823, 0x003A2823, 0x101);
    njPlaneSetOffset(&planeObject->planeSlots[0].plane, x + 0x187,
                                                       y + 0x2D);
    ((void (*)(NjPlane *)) njPlaneSubmitGsRecords)(&planeObject->planeSlots[0].plane);
    njPlaneSetOffset(&planeObject->planeSlots[1].plane, x + 0x187,
                                                       y + 0x3F);
    ((void (*)(NjPlane *)) njPlaneSubmitGsRecords)(&planeObject->planeSlots[1].plane);
    njPlaneSetOffset(&planeObject->planeSlots[2].plane, x + 0x187,
                                                       y + 0x51);
    njPlaneSubmitGsRecords(&planeObject->planeSlots[2].plane);
    njPlaneTintVectorSetRgba(color, 50, 55, 66, 128);
    start.vector.x = x + 107.0f;
    start.vector.y = end.vector.y = yFloat + 30.0f;
    end.vector.x = start.vector.x + 177.0f;
    xglFontQueueLineScaled(start.words[0], end.words[0], color);
    start.vector.x = x + 107.0f;
    start.vector.y = end.vector.y = yFloat + 62.0f;
    end.vector.x = start.vector.x + 177.0f;
    xglFontQueueLineScaled(start.words[0], end.words[0], color);
    start.vector.x = x + 107.0f;
    start.vector.y = end.vector.y = yFloat + 94.0f;
    end.vector.x = start.vector.x + 177.0f;
    xglFontQueueLineScaled(start.words[0], end.words[0], color);
    xglFontFreeBuffer();
    fontQueueColorState(0x80562E2D);
    xglFontDrawStringScaled(GS_COORD(x + 12) & 0xFFF8, GS_COORD(y + 38) & 0xFFF8, (s32) D_00550F10, 16);
    xglFontDrawStringScaled(GS_COORD(x + 107) & 0xFFFF, GS_COORD(y + 64) & 0xFFF8,
                            soundTableValueGet(5), 13);
    xglFontDrawStringScaled(GS_COORD(x + 107) & 0xFFFF, GS_COORD(y + 96) & 0xFFF8,
                            soundTableValueGet(6), 13);
    fontQueueColorState(0x80545934);
    xglFontDrawStringScaled(GS_COORD(x + 300) & 0xFFFF, GS_COORD(y + 76) & 0xFFFF,
                            soundTableValueGet(7), 13);
    xglFontDrawStringScaled(GS_COORD(x + 380) & 0xFFFF, GS_COORD(y + 76) & 0xFFFF, (s32) D_00550F18, 13);
    xglFontDrawStringScaled(GS_COORD(x + 300) & 0xFFFF, GS_COORD(y + 94) & 0xFFFF,
                            soundTableValueGet(8), 13);
    xglFontDrawStringScaled(GS_COORD(x + 380) & 0xFFFF, GS_COORD(y + 94) & 0xFFFF, (s32) D_00550F18, 13);
    xglFontDrawStringScaled(GS_COORD(x + 300) & 0xFFFF, GS_COORD(y + 112) & 0xFFFF,
                            soundTableValueGet(6), 13);
    xglFontDrawStringScaled(GS_COORD(x + 380) & 0xFFFF, GS_COORD(y + 112) & 0xFFFF, (s32) D_00550F18, 13);
    if (planeObject->flags == 7) {
        fontQueueColorState(0x80865CFF);
        xglFontDrawRightAligned16(GS_COORD(x + 419) & 0xFFF8, GS_COORD(y + 37) & 0xFFF8,
                                  soundTableValueGet(11), 16);
        statePlaneDrawCursor(x + 0x18B, y + 0x2F, 1);
        statePlaneDrawCursor(x + 0x18B, y + 0x41, 1);
        statePlaneDrawCursor(x + 0x18B, y + 0x53, 1);
    } else if (planeObject->flags == 0) {
        fontQueueColorState(0x80AC5B5A);
        xglFontDrawRightAligned16(GS_COORD(x + 419) & 0xFFF8, GS_COORD(y + 37) & 0xFFF8,
                                  soundTableValueGet(9), 16);
    } else {
        if (planeObject->flags & 1) {
            fontQueueColorState(0x80A8B369);
            xglFontDrawRightAligned16(GS_COORD(x + 419) & 0xFFF8, GS_COORD(y + 37) & 0xFFF8,
                                      soundTableValueGet(10), 16);
            statePlaneDrawCursor(x + 0x18B, y + 0x2F, 0);
        }
        if (planeObject->flags & 2) {
            fontQueueColorState(0x80A8B369);
            xglFontDrawRightAligned16(GS_COORD(x + 419) & 0xFFF8, GS_COORD(y + 37) & 0xFFF8,
                                      soundTableValueGet(10), 16);
            statePlaneDrawCursor(x + 0x18B, y + 0x41, 0);
        }
        if (planeObject->flags & 4) {
            fontQueueColorState(0x80A8B369);
            xglFontDrawRightAligned16(GS_COORD(x + 419) & 0xFFF8, GS_COORD(y + 37) & 0xFFF8,
                                      soundTableValueGet(10), 16);
            statePlaneDrawCursor(x + 0x18B, y + 0x53, 0);
        }
    }
    voiceTableRecordRead(record, planeObject->cursorRow - 1);
    njStringSetPosition((NjString *) planeObject->strings[0], x + 109, y + 42);
    if (planeObject->flags & 1) {
        njStringSetCounter((NjString *) planeObject->strings[0], record[2]);
    } else {
        njStringSetCounter((NjString *) planeObject->strings[0], soundTableValueGet(9));
    }
    njStringDraw((NjString *) planeObject->strings[0]);
    njStringSetPosition((NjString *) planeObject->strings[1], x + 109, y + 74);
    if (planeObject->flags & 4) {
        njStringSetCounter((NjString *) planeObject->strings[1], commandStatByKind(record[3], record[4]));
    } else {
        njStringSetCounter((NjString *) planeObject->strings[1], soundTableValueGet(9));
    }
    njStringDraw((NjString *) planeObject->strings[1]);
    njStringSetPosition((NjString *) planeObject->strings[2], x + 28, y + 3);
    njStringSetCounter((NjString *) planeObject->strings[2], record[1]);
    njStringDraw((NjString *) planeObject->strings[2]);
    njPlaneSetOffset(&planeObject->planeSlots[3].plane, x + 13, y + 29);
    ((void (*)(NjPlane *)) njPlaneSubmitGsRecords)(&planeObject->planeSlots[3].plane);
    ((void (*)(NjPlane *, f32, f32)) njPlaneSetOffset)(&planeObject->planeSlots[4].plane, x + 15, y + 31);
    if (planeObject->flags & 1) {
        if (gSoundDriver[0].loadState >= 2) {
            xglDirectQueueAppendTextureTrans(gSoundDriver[0].smallPoolBuffer);
            njPlaneDrawGlyph(&planeObject->planeSlots[4].plane, planeObject->cursorRow - 1, 2);
        }
    } else {
        xglFontFreeBuffer();
        fontQueueColorState(0x80545934);
        xglFontDrawStringScaled(GS_COORD(x + 17) & 0xFFF8, GS_COORD(y + 87) & 0xFFF8,
                                soundTableValueGet(9), 13);
    }
    fontQueueColorState(stateMask);
    xglFontSetColorIndex(colorIndex);
}

s32 njPlaneSetTintWord();

void stateObjectInitPlane(PlaneObject *planeObject) {
    s32 planeTransform[0x30];

    if (planeObject->isLeftShifted == 0) {
        njPlaneInit(&planeTransform[0]);
        njPlaneSetOffset(&planeTransform[0], planeObject->positionX, planeObject->positionY);
        njPlaneSetOrigin(&planeTransform[0], 431.0f, 103.0f);
        njPlaneSetTintWord(&planeTransform[0], 0x40000000);
        njPlaneSubmitGsRecords(&planeTransform[0]);
    }
}

void fontDrawPanelFrame(u16 *pos, s32 a, s32 b);

void func_002D5658(PlaneObject *planeObject) {
    u16 queuePos[2];
    s32 savedStateMask;
    s32 savedColorIndex;

    savedStateMask = xglFontGetStateMask();
    savedColorIndex = xglFontGetColorIndex();
    if (planeObject->isLeftShifted != 0) {
        /* kept: explicit x/y screen-coordinate formula; the fontGs helpers change the schedule. */
        queuePos[0] = ((s32) planeObject->positionX << 4) + 0x6FF8;
        queuePos[1] = ((s32) planeObject->positionY << 4) + 0x71F8;
        fontQueueColorState(
            (s32) ((u64) (s32) (sineWaveValue32() + 64) << 24 | 0x71802F));
        fontDrawPanelFrame(queuePos, 6896, 1648);
    }
    fontQueueColorState(savedStateMask);
    xglFontSetColorIndex(savedColorIndex);
}

s32 njPlaneSetLevel(s32 *, f32);
s32 njPlaneSetMode();

void statePlaneDrawCursor(s32 cursorX, s32 cursorY, s32 selected)
{
  s32 transformA[0x30];
  s32 transformB[0x30];
  int alphaB;
  int alphaA;
  u32 randomA;
  u32 randomB;
  njPlaneInit(&transformB[0]);
  njPlaneSetOrigin(&transformB[0], 18.0f, 6.0f);
  njPlaneSetOffset(&transformB[0], cursorX, cursorY);
  njPlaneInit(&transformA[0]);
  njPlaneSetMode(&transformA[0], 0x20);
  njPlaneSetOrigin(&transformA[0], 38.0f, 20.0f);
  njPlaneSetOffset(&transformA[0], cursorX - 0xB, cursorY - 7);
  if (selected != 0)
  {
    njPlaneSetTint(&transformA[0], 95.0f, 255.0f, 227.0f);
    randomA = sineWaveValue32();
    njPlaneSetLevel(&transformA[0], 0x20 - (alphaA = (randomA >> 2) & 0xFF));
    njPlaneDrawGlyph(&transformB[0], 0x1D, 0);
  }
  else
  {
    njPlaneSetTint(&transformA[0], 128.0f, 137.0f, 249.0f);
    randomB = sineWaveValue32();
    alphaB = (randomB >> 2) & 0xFF;
    njPlaneSetLevel(&transformA[0], 0x20 - alphaB);
    njPlaneDrawGlyph(&transformB[0], 0x1E, 0);
  }
  njPlaneDrawGlyph(&transformA[0], 0x1F, 0);
}

void njStringResetWindow(NjString *string);

/* Sets up the text layout block: its string and its two planes, and the cached origins of the text panel. */
void func_002D58D0(void) {
    NjString *string;
    NjPlane *planeA;
    NjPlane *planeB;

    string = &gSoundDriver[0].textLayoutString;
    planeA = &gSoundDriver[0].textLayoutPlaneA;
    planeB = &gSoundDriver[0].textLayoutPlaneB;
    njStringResetWindow(string);
    njStringSetZoomB(string, 15, 15);
    njStringSetFlagsB(string, 100);
    njStringSetVisibleLineSpan(string, 5);
    njPlaneInit(planeA);
    njPlaneSetOrigin(planeA, 124.0f, 140.0f);
    njPlaneSetTint(planeA, 0.0f, 0.0f, 0.0f);
    njPlaneInit(planeB);
    ((void (*)(NjPlane *plane, f32 originX, f32 originY)) njPlaneSetOrigin)(planeB, 122.0f, 136.0f);
    gSoundDriver[0].cachedPositionA[0] = 41.0f;
    gSoundDriver[0].cachedPositionA[1] = 176.0f;
    gSoundDriver[0].cachedPositionB[0] = 56.0f;
    gSoundDriver[0].cachedPositionB[1] = 179.0f;
    njStringSetPositionB(string, 55.0f, 194.0f);
}

void voiceRecordBegin(void) {

}

static __inline__ s32 fontGsX(s32 x) {
    return x * 16 + 0x6FF8;
}

static __inline__ s32 fontGsY(s32 y) {
    return y * 16 + 0x71F8;
}

typedef struct Vec2F {
    f32 x;
    f32 y;
} Vec2F;

typedef union Vec2FBits {
    Vec2F pair;
    u64 bits;
} Vec2FBits;

/* Draws the text layout panel: its frame and lines, the sound table title and the layout text planes. */
void func_002D59E0(void) {
    s32 i;
    s32 xs;
    s32 ys;
    s32 textX;
    s32 textY;
    Vec2F vecA;
    Vec2F vecB;
    FontRect box;
    u8 frame[16];
    s32 recordWords[12];
    u32 stateMask;
    u32 colorIndex;
    s32 value;

    voiceTableRecordRead(recordWords, gSoundDriver[0].selectedRecordIndex);
    xs = (s32) gSoundDriver[0].cachedPositionA[0];
    ys = (s32) gSoundDriver[0].cachedPositionA[1];
    box.left = fontGsX(xs);
    box.top = fontGsY(ys);
    box.bottom = fontGsY(ys + 137);
    box.right = fontGsX(xs + 294);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&box, 2, 0x73221E1D, 1);
    njPlaneTintVectorSetRgba(frame, 50, 55, 66, 128);
    for (i = 0; i < 6; i++) {
        vecA.x = gSoundDriver[0].cachedPositionA[0] + 3.0f;
        vecB.y = gSoundDriver[0].cachedPositionA[1] + 16.0f + (float) i * 22.0f;
        vecB.x = (gSoundDriver[0].cachedPositionA[0] + 294.0f) - 3.0f;
        vecA.y = vecB.y;
        xglFontQueueLineScaled(((Vec2FBits *) &vecA)->bits, ((Vec2FBits *) &vecB)->bits, frame);
    }
    stateMask = xglFontGetStateMask();
    colorIndex = xglFontGetColorIndex();
    xglFontFreeBuffer();
    fontQueueColorState(0x80562E2D);
    value = soundTableValueGet(12);
    textX = (s32) gSoundDriver[0].cachedPositionB[0];
    textY = (s32) gSoundDriver[0].cachedPositionB[1];
    xglFontDrawStringScaled(fontGsX(textX) & 0xfff8, fontGsY(textY) & 0xfff8, value, 14);
    fontQueueColorState(stateMask);
    ((void (*)(u32 index)) xglFontSetColorIndex)(colorIndex);
    /* kept: the 16-bit word at +0x106 is past NjString's last named field (njString.h has none there). */
    *(s16 *) ((u8 *) &gSoundDriver[0].textLayoutString + 0x106) = -1;
    njStringSetText(&gSoundDriver[0].textLayoutString, recordWords[6]);
    njStringDrawWindow(&gSoundDriver[0].textLayoutString);
    njPlaneSetOffset(&gSoundDriver[0].textLayoutPlaneA, gSoundDriver[0].cachedPositionA[0] + 307.0f,
                     gSoundDriver[0].cachedPositionA[1]);
    njPlaneSubmitGsRecords(&gSoundDriver[0].textLayoutPlaneA);
    njPlaneSetOffset(&gSoundDriver[0].textLayoutPlaneB, gSoundDriver[0].cachedPositionA[0] + 307.0f + 1.0f,
                     gSoundDriver[0].cachedPositionA[1] + 2.0f);
    if (gSoundDriver[0].loadState == 5) {
        xglDirectQueueAppendTextureTrans(gSoundDriver[0].largePoolBuffer);
        njPlaneDrawGlyph(&gSoundDriver[0].textLayoutPlaneB, gSoundDriver[0].selectedRecordIndex, 1);
    }
}

extern s32 D_00550F20[];

/* Sets the layout origins and the three layout strings (title, counter and value). */
void func_002D5C80(void) {
    f32 yOffset;

    gSoundDriver[0].layoutX = 178.0f;
    gSoundDriver[0].layoutY = 322.0f;
    gSoundDriver[0].layoutMarginA = 233.0f;
    gSoundDriver[0].layoutMarginB = 324.0f;
    yOffset = 18.0f;
    njStringReset((NjString *) gSoundDriver[0].layoutStrings[0]);
    njStringSetFlags((NjString *) gSoundDriver[0].layoutStrings[0], 524);
    njStringSetTint((NjString *) gSoundDriver[0].layoutStrings[0], 0x80808080u);
    njStringSetPosition((NjString *) gSoundDriver[0].layoutStrings[0],
                        gSoundDriver[0].layoutX + 71.0f, gSoundDriver[0].layoutY + yOffset);
    njStringReset((NjString *) gSoundDriver[0].layoutStrings[1]);
    njStringSetFlags((NjString *) gSoundDriver[0].layoutStrings[1], 12);
    njStringSetTint((NjString *) gSoundDriver[0].layoutStrings[1], 0x80808080u);
    njStringSetPosition((NjString *) gSoundDriver[0].layoutStrings[1],
                        gSoundDriver[0].layoutX + 74.0f, gSoundDriver[0].layoutY + yOffset);
    njStringSetZoom((NjString *) gSoundDriver[0].layoutStrings[1], 8, 16);
    njStringSetCounter((NjString *) gSoundDriver[0].layoutStrings[1], (s32) D_00550F20);
    njStringReset((NjString *) gSoundDriver[0].layoutStrings[2]);
    njStringSetFlags((NjString *) gSoundDriver[0].layoutStrings[2], 12);
    njStringSetTint((NjString *) gSoundDriver[0].layoutStrings[2], 0x80808080u);
    njStringSetPosition((NjString *) gSoundDriver[0].layoutStrings[2],
                        gSoundDriver[0].layoutX + 84.0f, gSoundDriver[0].layoutY + yOffset);
    njStringSetCounter((NjString *) gSoundDriver[0].layoutStrings[2], soundTableValueGet(14));
}

void voiceRecordEnd(void) {

}

/* Draws the layout panel: its frame, the two rules, the sound table title and the three layout strings. */
void func_002D5E28(void) {
    Vec2F vecA;
    Vec2F vecB;
    FontRect box;
    u8 frame[16];
    u32 stateMask;
    u32 colorIndex;
    s32 value;
    s32 xs;
    s32 ys;
    s32 textX;
    s32 textY;

    xs = (s32) gSoundDriver[0].layoutX;
    ys = (s32) gSoundDriver[0].layoutY;
    box.left = fontGsX(xs);
    box.top = fontGsY(ys);
    box.bottom = fontGsY(ys + 50);
    box.right = fontGsX(xs + 156);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&box, 2, 0x73221E1D, 1);
    njPlaneTintVectorSetRgba(frame, 50, 55, 66, 128);
    vecA.x = gSoundDriver[0].layoutX + 3.0f;
    vecB.y = gSoundDriver[0].layoutY + 17.0f;
    vecB.x = (gSoundDriver[0].layoutX + 156.0f) - 3.0f;
    vecA.y = vecB.y;
    xglFontQueueLineScaled(((Vec2FBits *) &vecA)->bits, ((Vec2FBits *) &vecB)->bits, frame);
    vecB.y = gSoundDriver[0].layoutY + 39.0f;
    vecA.y = gSoundDriver[0].layoutY + 39.0f;
    xglFontQueueLineScaled(((Vec2FBits *) &vecA)->bits, ((Vec2FBits *) &vecB)->bits, frame);
    stateMask = xglFontGetStateMask();
    colorIndex = xglFontGetColorIndex();
    xglFontFreeBuffer();
    fontQueueColorState(0x80562E2D);
    value = soundTableValueGet(13);
    textX = (s32) gSoundDriver[0].layoutMarginA;
    textY = (s32) gSoundDriver[0].layoutMarginB;
    xglFontDrawStringScaled(fontGsX(textX) & 0xfff8, fontGsY(textY) & 0xfff8, value, 16);
    fontQueueColorState(stateMask);
    xglFontSetColorIndex(colorIndex);
    njStringDrawNumber((NjString *) gSoundDriver[0].layoutStrings[0], gSoundDriver[0].selectedRecordIndex + 1);
    njStringDraw((NjString *) gSoundDriver[0].layoutStrings[1]);
    njStringDraw((NjString *) gSoundDriver[0].layoutStrings[2]);
}

void soundTableClear(void)
{
  s32 i;
  u8 *cursor;
  unsigned char *soundTableBytes;
  soundTableBytes = D_00403AF0;
  cursor = soundTableBytes + 0xE;
  for (i = 0; i < 15; i++)
  {
    *cursor = 0;
    cursor -= 1;
  }
}

void soundTableByteSet(s32 soundTableIndex, s32 soundTableValue) {
    D_00403AF0[soundTableIndex] = soundTableValue;
}

s8 soundTableByteGet(s32 soundTableIndex) {
    return D_00403AF0[soundTableIndex];
}

void voiceFlagCClear(void)
{
  s32 i;
  SoundDriver *soundDriver;
  u8 *cursor;
  soundDriver = gSoundDriver;
  cursor = &soundDriver->voiceRecords[14].flagC;
  for (i = 0; i < 15; i++)
  {
    *cursor = 0;
    cursor -= sizeof(VoiceRecord);
  }
}

extern s8 gVoiceRecordFlagC[];

void voiceFlagCSet(s32 voiceIndex, s32 voiceFlagValue) {
    gVoiceRecordFlagC[voiceIndex * 0x10] = voiceFlagValue;
}

s8 voiceFlagCGet(s32 voiceIndex) {
    return gVoiceRecordFlagC[voiceIndex * 0x10];
}

void voiceFlagDClear(void)
{
  s32 i;
  SoundDriver *soundDriver;
  u8 *cursor;
  soundDriver = gSoundDriver;
  cursor = &soundDriver->voiceRecords[14].flagD;
  for (i = 0; i < 15; i++)
  {
    *cursor = 0;
    cursor -= sizeof(VoiceRecord);
  }
}

extern s8 gVoiceRecordFlagD[];

void voiceFlagDSet(s32 voiceIndex, s32 voiceFlagValue) {
    gVoiceRecordFlagD[voiceIndex * 0x10] = voiceFlagValue;
}

s8 voiceFlagDGet(s32 voiceIndex) {
    return gVoiceRecordFlagD[voiceIndex * 0x10];
}

void soundTableClear();
void voiceFlagCClear();
void voiceFlagDClear();

void soundTablesClearAll(void) {
    soundTableClear();
    voiceFlagCClear();
    voiceFlagDClear();
}

void soundTableReset(void) {
    memset(D_00403AF0, 0, 0xF);
}

s32 rollHitAny(s32, s32);

/* Refreshes the 15 voice records from the sound table: the next-record link, the two flags and the flag byte of the table. */
void func_002D6180(void) {
    s32 voiceRecordWords[12];
    s32 i;
    s32 next;
    s32 offset;
    SoundDriver *driver;
    VoiceRecord *record;

    driver = gSoundDriver;
    for (i = 0; i < 15; i = next) {
        next = i + 1;
        voiceTableRecordRead(voiceRecordWords, i);
        offset = i * 16 + 0x1870;
        record = (VoiceRecord *) (offset + (int) driver);
        record->voiceKind = next;
        if (rollHitAny(8, i + 5) != 0) {
            record->flagC = 1;
        } else {
            record->flagC = 0;
        }
        /* kept: the flagD byte is addressed from driver + i * 16 (+0x187D); the record pointer form changes codegen. */
        if (rollHitAny(voiceRecordWords[3], voiceRecordWords[4]) != 0) {
            ((s8 *) driver + i * 16)[0x187D] = 1;
        } else {
            ((s8 *) driver + i * 16)[0x187D] = 0;
        }
    }
    if (func_002D6270() != 0) {
        if (!(D_00402858[0] & 0x10)) {
            D_00402858[0] = D_00402858[0] | 0x18;
        }
    }
}

/* Lists the voices whose table byte and both record flags are set; returns 1 when all 15 are listed. */
s32 func_002D6270(void) {
    s32 i;
    s32 count;
    s32 offset;
    s32 *list;
    SoundDriver *driver;
    s32 *base4;

    base4 = &gSoundDriver[0].unk_04;
    list = base4 + 2000;
    driver = (SoundDriver *) (base4 - 1);
    count = 0;
    for (i = 0, offset = 0x1870; i < 15; i++, offset += 16) {
        SoundDriver *voices = gSoundDriver;

        if ((s8) D_00403AF0[i] != 0 && ((VoiceRecord *) (offset + (int) voices))->flagC != 0 &&
            ((VoiceRecord *) (offset + (int) voices))->flagD != 0) {
            *list++ = i;
            count++;
        }
        driver->activeVoiceCount = count;
    }
    return gSoundDriver[0].activeVoiceCount == 15;
}


static unsigned char gSoundTableData[10240];
void xglCdWaitQueueDrain();
void xcBlockClear(void *block);

void stateSendTablePacket(void) {
    XcLoadCommand packet;

    xcBlockClear(&packet);
    packet.key = 0x09000009;
    packet.buffer = gSoundTableData;
    xcLoadFile(&packet);
    xglCdWaitQueueDrain(0, 0, 0);
}

s32 tableGetWord();
s32 func_002C7C50();

void voiceTableRecordRead(s32 *voiceRecordWords, s32 voiceIndex) {
    u8 *voiceTable;
    s32 voiceOffset;

    voiceTable = &gSoundTableData[tableGetWord(gSoundTableData, 1)];
    voiceOffset = voiceIndex * 0xC;
    voiceRecordWords[1] = func_002C7C50(voiceTable, voiceOffset + 1);
    voiceRecordWords[2] = func_002C7C50(voiceTable, voiceOffset + 2);
    voiceRecordWords[3] = tableGetWord(voiceTable, voiceOffset + 3);
    voiceRecordWords[4] = tableGetWord(voiceTable, voiceOffset + 4);
    voiceRecordWords[5] = func_002C7C50(voiceTable, voiceOffset + 5);
    voiceRecordWords[6] = func_002C7C50(voiceTable, voiceOffset + 6);
    voiceRecordWords[7] = func_002C7C50(voiceTable, voiceOffset + 7);
    voiceRecordWords[8] = func_002C7C50(voiceTable, voiceOffset + 8);
}

s32 soundTableValueGet(s32 subtableIndex) {
    s32 subtableOffset;
    subtableOffset = tableGetWord(gSoundTableData, 3);
    return func_002C7C50(&gSoundTableData[subtableOffset], subtableIndex);
}

/* Poll status 1 with the plane 0 flags 7: starts voice 2, refreshes the layout and selects the record in the voice list. */
void func_002D6478(void) {
    s32 i;
    s8 selectedIndex;
    SoundDriver *driver;

    driver = &gSoundDriver[0];

    if (driver->pollStatus == 1) {
        if (driver->planeObjects[driver->activePlaneIndex].flags == 7) {
            seVoiceStartDefault(2);
            func_002D4788();
            selectedIndex = driver->selectedRecordIndex;
            if (driver->voiceIndexList[0] == selectedIndex) {
                driver->selectedVoiceSlot = 0;
            } else {
                i = 0;
            scanVoiceList:
                i++;
                if (i < 15) {
                    if (gSoundDriver[0].voiceIndexList[i] == gSoundDriver[0].selectedRecordIndex) {
                        gSoundDriver[0].selectedVoiceSlot = i;
                        return;
                    }
                    goto scanVoiceList;
                }
            }
        } else {
            return seVoiceStartDefault(3);
        }
    }
}

s32 stateStatusPoll(void)
{
  seVoiceStartDefault(6);
  if (gSoundDriver[0].pollStatus == 1)
  {
    return 1;
  }
  if (gSoundDriver[0].pollStatus == 3)
  {
    gSoundDriver[0].pollStatus = 0;
  }
  return 0;
}

/* Voice status 8 with the voice list: steps the selected slot to the next voice (wrapping on the last one). */
void func_002D6598(void) {
    VoiceStatusHalves *status;

    status = seVoiceStatusGet();
    if (status->voiceFlags & 8) {
        if (gSoundDriver[0].pollStatus == 3) {
            if (gSoundDriver[0].selectedVoiceSlot == gSoundDriver[0].activeVoiceCount - 1) {
                status = seVoiceStatusGet();
                if (status->statusBits02 & 8) {
                    seVoiceStartDefault(1);
                    gSoundDriver[0].selectedVoiceSlot = 0;
                }
            } else {
                seVoiceStartDefault(1);
                gSoundDriver[0].selectedVoiceSlot = gSoundDriver[0].selectedVoiceSlot + 1;
                if (gSoundDriver[0].activeVoiceCount - 1 < gSoundDriver[0].selectedVoiceSlot) {
                    gSoundDriver[0].selectedVoiceSlot = gSoundDriver[0].activeVoiceCount - 1;
                }
            }
            gSoundDriver[0].selectedRecordIndex = gSoundDriver[0].voiceIndexList[gSoundDriver[0].selectedVoiceSlot];
        }
    }
}

/* Voice status 4 with the voice list: steps the selected slot to the previous voice (wrapping on the first one). */
void func_002D6678(void) {
    VoiceStatusHalves *status;

    status = seVoiceStatusGet();
    if (status->voiceFlags & 4) {
        if (gSoundDriver[0].pollStatus == 3) {
            if (gSoundDriver[0].selectedVoiceSlot == 0) {
                status = seVoiceStatusGet();
                if (status->statusBits02 & 4) {
                    seVoiceStartDefault(1);
                    gSoundDriver[0].selectedVoiceSlot = gSoundDriver[0].activeVoiceCount - 1;
                }
            } else {
                seVoiceStartDefault(1);
                gSoundDriver[0].selectedVoiceSlot = gSoundDriver[0].selectedVoiceSlot - 1;
                if (gSoundDriver[0].selectedVoiceSlot < 0) {
                    gSoundDriver[0].selectedVoiceSlot = 0;
                }
            }
            gSoundDriver[0].selectedRecordIndex = gSoundDriver[0].voiceIndexList[gSoundDriver[0].selectedVoiceSlot];
        }
    }
}

typedef struct SoundStep SoundStep;

struct SoundStep {
    s32 state;
    u8 unk_04[0xC];
    SoundStep *next;
};

void func_002D6828(void);

/* Completion callback of the sound table loads: moves the load step on (1 -> 2 starts the large pool load, 3 -> 4 -> 5). */
void func_002D6740(SoundStep *step) {
    s32 stepState;

    step = step->next;
    stepState = step->state;
    if (stepState == 1) {
        step->state = 2;
        stepState = 2;
    }
    if (stepState == 3) {
        step->state = 4;
        stepState = 4;
    }
    switch (stepState) {
    case 2:
        func_002D6828();
        break;
    case 4:
        step->state = 5;
        break;
    }
}

/* Starts the small pool sound load (key 0x09010007); the load state goes to 1. */
void func_002D67C0(void) {
    XcLoadCommand command;

    gSoundDriver[0].loadState = 1;
    xcBlockClear(&command);
    command.key = 0x09010007;
    command.buffer = (void *) gSoundDriver[0].smallPoolBuffer;
    command.completionCallback = func_002D6740;
    command.callbackParam = &gSoundDriver[0].loadState;
    xcLoadFile(&command);
}

/* Starts the large pool sound load (key 0x09010006); the load state goes to 3. */
void func_002D6828(void) {
    XcLoadCommand command;

    gSoundDriver[0].loadState = 3;
    xcBlockClear(&command);
    command.key = 0x09010006;
    command.buffer = (void *) gSoundDriver[0].largePoolBuffer;
    command.completionCallback = func_002D6740;
    command.callbackParam = &gSoundDriver[0].loadState;
    xcLoadFile(&command);
}

s32 seSoundObjectInit();
s32 seSoundObjectLayout();
s32 seObjectSetSetting31();
s32 seSoundObjectDraw();

void stateRefreshTables(void) {
    s32 refreshBuffer[0xAC];

    seSoundObjectInit(&refreshBuffer[0]);
    seObjectSetSetting31(&refreshBuffer[0], soundTableValueGet(0xF));
    seSoundObjectLayout(&refreshBuffer[0], soundTableValueGet(0x10));
    seSoundObjectDraw(&refreshBuffer[0]);
}

extern const s32 D_0053DC38[30];

/* Counts the voices that pass the table byte and both record tests (the D_0053DC38 pairs). */
s32 func_002D68E0(void) {
    s32 count = 0;
    s32 index = 0;

    index = count;
    for (; index < 15; index++) {
        if ((s8) D_00403AF0[index] > 0) {
            if (rollHitAny(8, index + 5) != 0) {
                if (rollHitAny(D_0053DC38[2 * index], D_0053DC38[2 * index + 1]) != 0) {
                    count++;
                }
            }
        }
    }
    return count;
}

SoundDriver gSoundDriver[1];
/* .data of this file (0x403AB0-0x403B00): the plane base positions and the sound table bytes. */
/* The native method names (njPlane.c's .rodata holds the strings) and the three tables of scriptRegisterNatives. */
extern const char D_0053DBE8[];
extern const char D_0053DBF8[];
extern const char D_0053DC08[];
extern const char D_0053DC10[];
int sbNativeMpegPlay();
int sbNativeTableFlagMark();
int sbNativeTableByteRead();
int sbStatusFlag10Test();
int sbNativeIndexedCall();
int sbStatusLevelGet();

SbNativeMethod talkNativeTable[] = {
    { D_0053DC08, sbNativeMpegPlay, 2 },
    { D_0053DBF8, sbNativeTableByteRead, 1 },
    { D_0053DBE8, sbStatusFlag10Test, 0 },
    { 0, 0, 0 },
};

SbNativeMethod g2pathNativeTable[] = {
    { D_0053DC10, sbNativeIndexedCall, 2 },
    { D_0053DBE8, sbStatusLevelGet, 0 },
    { 0, 0, 0 },
};

SbNativeMethod segNativeTable[] = {
    { D_0053DC10, sbNativeTableFlagMark, 2 },
    { 0, 0, 0 },
};

f32 gPlaneBasePosition[8] = {
    41.0f, 63.0f, 41.0f, 166.0f, 41.0f, 269.0f, 0.0f, 0.0f
};

f32 gSoundPanelPositions[8] = {
    248.0f, 45.0f, 248.0f, 373.0f, 15.0f, 181.0f, 480.0f, 181.0f
};

unsigned char D_00403AF0[16] = { 0 };

/* .sdata of this file (0x550F10-0x550F28): the sound table constants of soundPlaneObjectDraw and func_002D5C80. */
s32 D_00550F10[1] = { 42 };

s32 D_00550F18[1] = { 58 };

s32 D_00550F20[1] = { 47 };

/* .rodata of this file (0x53DC38-0x53DCB0): the table of func_002D68E0. */
const s32 D_0053DC38[30] = {
    3, 10, 5, 16, 8, 4, 1, 56,
    8, 2, 8, 3, 3, 32, 3, 109,
    8, 1, 2, 6, 3, 119, 1, 7,
    3, 108, 3, 120, 1, 18
};
