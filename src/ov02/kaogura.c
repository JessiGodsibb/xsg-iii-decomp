/*
 * Original TU 65 of the battle overlay: 0x00a9d888..0x00a9e668 (31 functions)
 */
#include "common.h"
#include "main/runtime.h"
#include "main/sound_driver.h"
#include "main/tu054.h"
#include "main/xgl_jpeg.h"
#include "ov02/kaogura.h"
#include "main/assert_fail.h"
#include "main/xgl_debug_file_004.h"
#include "main/xgl_2.h"
#include "main/xgl_matrix_stack.h"

typedef signed char s8;

typedef int s32;

typedef short s16;

typedef unsigned int u32;

typedef unsigned char u8;

/* One sound slot record: 0x90 bytes. gSoundSlots is the slot table. */
#define SOUND_SLOT_SIZE 0x90
#define SOUND_SLOT_COUNT 2

/* One entry of gSoundSlotPlacements: the slot's model transform. */
typedef struct SoundSlotPlacement {
    Vector4 translation;
    Vector4 rotation;            /* x: yaw (xglMatrixStackRotY), y: pitch (xglMatrixStackRotX) */
} SoundSlotPlacement;

/* The gSoundSlotPlacements index the SOUND_SLOT_FLAG_* flags of soundSlotStart select. */
enum {
    SOUND_SLOT_PLACEMENT_CENTER,
    SOUND_SLOT_PLACEMENT_LEFT,
    SOUND_SLOT_PLACEMENT_RIGHT
};

typedef struct SoundSlotRecord {
    float matrix[4][4];          /* +0x00 */
    Vector4 unk_40;              /* +0x40 */
    s32 inUse;                   /* +0x50 */
    const SoundSlotImage *image; /* +0x54: cleared by soundSlotEnable */
    const char **captionName;     /* +0x58: written by soundSlotSetCaptionName */
    s32 tag;                     /* +0x5C: written by soundSlotSetTag */
    u8 *jpegBytes;                /* +0x60: file buffer of the CD read, decoded by soundSlotJpegReadDone */
    u8 *decodedBuffer;            /* +0x64: JpegDecodeControl.decodedBuffer */
    s32 enabled;                  /* +0x68: set by soundSlotEnable */
    s32 playState;                /* +0x6C: 2 and 3 count as finished (soundSlotIsFinished) */
    s32 timer;                    /* +0x70: compared with the limit while playState is 1 */
    s32 unk_74;                   /* +0x74 */
    s32 unk_78;                   /* +0x78 */
    f32 unk_7C;                   /* +0x7C */
    f32 unk_80;                   /* +0x80 */
    f32 unk_84;                   /* +0x84: float argument of soundSlotJpegLoad */
    u8 unk_88[SOUND_SLOT_SIZE - 0x88];
} SoundSlotRecord;

/* gSoundSlots, 0x140 bytes: the two slot records, then the state of the work buffer read. */
typedef struct SoundTable {
    SoundSlotRecord slotRecords[SOUND_SLOT_COUNT]; /* +0x00 */
    u8 *workBuffer;                     /* +0x120 */
    s32 startConfirmState;              /* +0x124: 1 becomes 2 in soundConfirmStart */
    s32 unk_128;                  /* +0x128: cleared by soundStateReset */
    s32 sampleAverage;            /* +0x12C: written by soundAverageSamples */
    s32 paused;                   /* +0x130: written by soundSetPaused */
    u8 unk_134[0x140 - 0x134];
} SoundTable;

/* Fixed work memory below the overlay: a file buffer and a decode buffer per slot, then the confirm read's buffer. */
#define SOUND_SLOT0_FILE_ADDRESS 0x00A58000
#define SOUND_SLOT1_FILE_ADDRESS 0x00A5BC00
#define SOUND_SLOT0_DECODE_ADDRESS 0x00A5F800
#define SOUND_SLOT1_DECODE_ADDRESS 0x00A6F800
#define SOUND_WORK_BUFFER_ADDRESS 0x00A7F800
/* Camera window rectangles: the whole 512x448 frame, and the horizontal band set by cameraWindowSetBand. */
#define CAMERA_WINDOW_WIDTH 0x200
#define CAMERA_WINDOW_HEIGHT 0x1C0
#define CAMERA_BAND_TOP 0x45
#define CAMERA_BAND_BOTTOM 0x17B
/* soundSlotRecord.playState: 1 is timed (the timer runs against its limit), 2 a requested stop and 3 a released slot;
 * soundSlotIsFinished counts 2 and 3 as finished. */
#define SOUND_SLOT_VOICE 1

#define SOUND_PLAY_STATE_RELEASED 3
/* gSoundSlots.startConfirmState: 1 while the confirm read runs, 2 once soundConfirmStart has run. */
#define SOUND_CONFIRM_IDLE 0

/* Slot 1 is the voice slot: soundPlayMovieTrack and soundSetPaused play and pause it. */

static SoundTable gSoundSlots;
extern s32 gSoundFlag;

/* Read-only tables of this TU (read by asm functions and by the C ones below), in address order. */
const SoundSlotPlacement gSoundSlotPlacements[3] = {
    { { 0.0f, 1.5f, -10.0f, 1.0f }, { 0.0f, 0.34906587f, 0.0f, 0.0f } },
    { { -2.79999995f, 0.0f, -10.0f, 1.0f }, { 0.261799395f, 0.0f, 0.0f, 0.0f } },
    { { 2.79999995f, 0.0f, -10.0f, 1.0f }, { -0.261799395f, 0.0f, 0.0f, 0.0f } }
};

const f32 gSoundSlotKeyframeTriples[36] = {
    0.5f, 0.00999999978f, 1.0f, 0.75f, 0.00999999978f, 1.0f,
    1.0f, 0.0149999997f, 1.0f, 1.25f, 0.0199999996f, 1.0f,
    1.5f, 0.0250000004f, 1.0f, 1.20000005f, 0.100000001f, 0.5f,
    1.10000002f, 0.5f, 0.699999988f, 1.0f, 0.800000012f, 0.800000012f,
    1.0f, 0.899999976f, 0.899999976f, 1.0f, 0.939999998f, 1.0f,
    1.0f, 0.980000019f, 1.0f, 1.0f, 1.0f, 1.0f
};

const f32 gSoundSlotColourKeys[16] = {
    1.0f, 1.0f, 1.0f, 1.0f, 0.699999988f, 0.800000012f, 1.0f, 0.600000024f,
    0.600000024f, 1.0f, 0.400000006f, 0.400000006f, 1.0f, 0.200000003f, 0.200000003f, 0.0f
};

typedef struct GifAdTexInfo {
    s32 values[6];
} GifAdTexInfo;

const GifAdTexInfo gSoundSlotTextureSize = { { 0, 0, 256, 128, 0, 0 } };

const char gSoundCaptionControlCodes[120] = "$bg3;$prop1;$han1;$xx0,24;$xx1,8;$xx2,0;$xx6,1;$alpha0,2,0,2,0,0x80;$shadow+1,+1,01000000;$col707070;\x12" "\x10" "\x10" "";

const DoublewordVector4 gSoundSlotDefaultRect = { { 0.0f, 0.0f, 0.300000012f, 1.0f } };

void xglCameraSetWindow(struct XglCamera *camera, s32 left, s32 top, s32 right, s32 bottom);

void soundSlotSetState(SoundSlotRecord *soundSlot, s32 newPlayState) {
    soundSlot->timer = 0;
    soundSlot->playState = newPlayState;
}

void soundAverageSamples(s32 unused_arg0, s32 unused_arg1, s16 *samples) {
    SoundTable *soundTable;
    s16 *sampleCursor;
    s16 runningAverage;
    s16 sampleValue;
    s32 sampleIndex;
    u32 sampleSum;
    s32 scaledSum;

    soundTable = &gSoundSlots;
    runningAverage = samples[0];
    sampleCursor = samples + 1;
    for (sampleIndex = 0; sampleIndex < 7; sampleIndex++) {
        sampleValue = *sampleCursor;
        sampleCursor += 1;
        sampleSum = runningAverage + sampleValue;
        scaledSum = (sampleSum + (sampleSum >> 0x1F)) << 0xF;
        runningAverage = scaledSum >> 0x10;
    }

    soundTable->sampleAverage = runningAverage;
}

extern void *memset(void *destination, int value, unsigned int count);
void soundGroupOffSetFlag(void);
/* void: with an s32 return the buffer stores of soundSlotsInit are scheduled differently (6 words). */
void soundVoiceSetSampleCallback(s32 value, void (*callback)(s32, s32, s16 *), s32 zeroB);
extern s32 gSoundVoices[];

void soundSlotsInit(void) {
    memset(&gSoundSlots, 0, sizeof(SoundTable));
    gSoundSlots.slotRecords[0].jpegBytes = (u8 *) SOUND_SLOT0_FILE_ADDRESS;
    gSoundSlots.slotRecords[1].jpegBytes = (u8 *) SOUND_SLOT1_FILE_ADDRESS;
    gSoundSlots.slotRecords[0].decodedBuffer = (u8 *) SOUND_SLOT0_DECODE_ADDRESS;
    gSoundSlots.slotRecords[1].decodedBuffer = (u8 *) SOUND_SLOT1_DECODE_ADDRESS;
    gSoundSlots.workBuffer = (u8 *) SOUND_WORK_BUFFER_ADDRESS;
    soundVoiceSetSampleCallback(gSoundVoices[4], soundAverageSamples, 0);
    gSoundFlag = 1;
}

void soundSlotsShutdown(void) {
    soundGroupOffSetFlag();
    soundVoiceSetSampleCallback(gSoundVoices[4], 0, 0);
}

/* CD read callback set up by soundSlotJpegLoad: callbackParam is the slot; decodes the JPEG image just read. */
void soundSlotJpegReadDone(void *argument) {
    CdFileRequest *fileRequest = argument;
    JpegDecodeControl decodeControl;
    SoundSlotRecord *soundSlot;
    u8 *jpegBytes;

    soundSlot = (SoundSlotRecord *) fileRequest->callbackParam;
    soundSlot->enabled = 1;
    memset(&decodeControl, 0, sizeof(JpegDecodeControl));
    /* jpegBytes is read before decodedBuffer is stored: two direct member assignments differ by 2 words. */
    jpegBytes = soundSlot->jpegBytes;
    decodeControl.decodedBuffer = soundSlot->decodedBuffer;
    decodeControl.jpegBytes = jpegBytes;
    xglJpegDecode(&decodeControl);
    seVoiceStartDefault(0x27);
}

void soundConfirmStart(void *unused) {
    if (gSoundSlots.startConfirmState == SOUND_SLOT_VOICE) {
        gSoundSlots.startConfirmState = SOUND_SLOT_COUNT;
    }
}

#include "gs.h"

typedef long long s64;

void soundPlayMovieTrack(const char **voiceName);
s32 soundSlotsAllFree(void);
int soundSlotStatus(int soundSlotNumber);
void caption_begin(s8 *text);
s32 soundVoiceSlotStatusActive(s32 value);
void captionTableReset(void);

/* Returns the record of sound slot index in soundTable. */
static inline SoundSlotRecord *soundSlotAt(SoundTable *soundTable, s32 slotNumber) {
    return &soundTable->slotRecords[slotNumber];
}

/* Per-frame update of gSoundSlots: starts the caption of workBuffer, samples the voice level into
 * unk_128, and updates the tags of the in-use slots once every slot is idle and the voice is done. */
void soundCaptionSlotsUpdate(void) {
    SoundTable *soundTable;
    SoundSlotRecord *soundSlot;
    s32 voiceSlotStatus;
    s32 allIdle;
    s32 slotIndex;
    s32 voiceLevel;
    f32 scaleX;
    f32 scaleY;
    f32 fade;

    soundTable = &gSoundSlots;
    allIdle = 1;
    voiceSlotStatus = soundSlotStatus(SOUND_SLOT_VOICE);
    if (soundTable->paused != 0) {
        return;
    }
    for (slotIndex = 0; slotIndex < SOUND_SLOT_COUNT; slotIndex++) {
        if (soundSlotAt(soundTable, slotIndex)->inUse != 0 &&
            soundSlotAt(soundTable, slotIndex)->playState == 0) {
            allIdle = 0;
            break;
        }
    }
    if (soundTable->startConfirmState == SOUND_SLOT_COUNT) {
        caption_begin((char *) soundTable->workBuffer);
        soundTable->startConfirmState = 3;
    }
    if (soundTable->startConfirmState == 3 && soundVoiceSlotStatusActive(voiceSlotStatus) != 0) {
        voiceLevel = soundVoiceGetLevel(gSoundVoices[4]);
        soundTable->unk_128 = voiceLevel * 30 / 100;
    }
    if (allIdle != 0 && soundVoiceSlotStatusActive(voiceSlotStatus) == 0) {
        for (slotIndex = 0; slotIndex < SOUND_SLOT_COUNT; slotIndex++) {
            soundSlot = &soundTable->slotRecords[slotIndex];
            if (soundSlot->inUse != 0) {
                if (soundSlot->tag & 0x1000) {
                    soundSlot->tag = (soundSlot->tag & ~0x1000) | 0x400;
                }
                if (soundSlot->playState == SOUND_SLOT_VOICE && (soundSlot->tag & 0x10000) == 0) {
                    soundSlotSetState(soundSlot, SOUND_SLOT_COUNT);
                }
            }
        }
        captionTableReset();
    }
    soundSlotsAllFree();
    soundSlot = soundTable->slotRecords;
    for (slotIndex = 0; slotIndex < SOUND_SLOT_COUNT; slotIndex++, soundSlot++) {
        if (soundSlot->inUse != 0 && soundSlot->enabled == 1) {
            if (soundSlot->playState == 0) {
                if (soundSlot->timer < 12) {
                    scaleX = gSoundSlotKeyframeTriples[soundSlot->timer * 3];
                    scaleY = (&gSoundSlotKeyframeTriples[1])[soundSlot->timer * 3];
                    fade = (&gSoundSlotKeyframeTriples[2])[soundSlot->timer * 3];
                    soundSlot->unk_40.x = scaleX;
                    soundSlot->unk_40.y = scaleY;
                    soundSlot->unk_7C = fade;
                } else if (soundTable->startConfirmState != SOUND_SLOT_VOICE) {
                    soundPlayMovieTrack(soundSlot->captionName);
                    soundSlot->unk_40.z = 1.0f;
                    soundSlot->unk_40.y = 1.0f;
                    soundSlot->unk_40.x = 1.0f;
                    soundSlot->unk_7C = 1.0f;
                    soundSlotSetState(soundSlot, SOUND_SLOT_VOICE);
                }
            } else if (soundSlot->playState == SOUND_SLOT_COUNT) {
                if (soundSlot->timer < 5) {
                    scaleX = gSoundSlotColourKeys[soundSlot->timer * 3];
                    scaleY = (&gSoundSlotColourKeys[1])[soundSlot->timer * 3];
                    fade = (&gSoundSlotColourKeys[2])[soundSlot->timer * 3];
                    soundSlot->unk_40.x = scaleX;
                    soundSlot->unk_40.y = scaleY;
                    soundSlot->unk_7C = fade;
                } else {
                    soundSlotSetState(soundSlot, SOUND_PLAY_STATE_RELEASED);
                    soundSlot->inUse = 0;
                }
            }
            soundSlot->timer++;
        }
    }
}

s32 soundSlotStatus(s32 slotNumber);

void soundSetPaused(s32 paused) {
    SoundTable *soundTable = &gSoundSlots;

    if (soundSlotStatus(SOUND_SLOT_VOICE) != 0) {
        if (paused != 0) {
            soundSlotSetPause(SOUND_SLOT_VOICE, 1);
        } else {
            soundSlotSetPause(SOUND_SLOT_VOICE, 0);
        }
    }
    soundTable->paused = paused;
}

/* Frame of soundSlotsDrawFrame: the texture-size copy, the GS packet, two saved matrices and the default rect. */
typedef struct GifQuad {
    float x0;
    float y0;
    float x1;
    float y1;
    u8 color[4];
    u8 pad[12];
} GifQuad;

typedef struct GifAdRectPrim {
    float left;
    float top;
    float right;
    float bottom;
    s16 offsetX;
    s16 offsetY;
    s16 extentX;
    s16 extentY;
    u8 color[4];
    GifAdTexInfo *texInfo;
} GifAdRectPrim;

extern u8 gSoundSlotTextureDescriptors[];
void gsPacketBegin(void);
void gsPacketResetContextState(void);
void gsPacketAddAD(s64 gsRegister, s64 gsRegisterValue);
void gsPacketEnd(void);
void gsTextureTransfer(const u8 *descriptor, u8 *buffer);
void gifAdDrawRectPrim(void *quad, void *matrix);
void captionPlayIndex(s32 index);
void xglFontPrint(int x, int y, unsigned int color, const char *text);
void xglMatrixStackScale(const Vector4 *vector);

/* Draws each sound slot that is in use, enabled and has an image: a textured quad transformed by the camera, the slot's
 * matrix, its scale and its translation. The caption control codes are drawn while startConfirmState is 3. */
void soundSlotsDrawFrame(void) {
    GifAdTexInfo texInfo;
    GifQuad colorQuad;
    GifAdRectPrim rectPrim;
    Matrix4 savedMatrix;
    Matrix4 unitSavedMatrix;
    DoublewordVector4 defaultRect;
    SoundSlotRecord *soundSlot;
    struct XglCamera *camera;
    SoundTable *soundTable;
    s32 slotIndex;
    s32 alpha;
    f32 fade;
    f32 level;
    s32 colorRed;
    s32 colorGreen;
    u64 rectHi;

    texInfo = gSoundSlotTextureSize;
    soundTable = &gSoundSlots;
    camera = xglStudioGetCamera2(0);
    if (soundTable->startConfirmState == 3) {
        xglFontPrint(0, 0, 0xFFFFFF, gSoundCaptionControlCodes);
        captionPlayIndex(soundTable->unk_128);
    }
    gsPacketBegin();
    gsPacketResetContextState();
    gsPacketAddAD(GS_ZBUF_1, GS_SET_ZBUF(0, GS_PSMZ24, 1));
    gsPacketAddAD(GS_TEST_1, GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, 1));
    gsPacketEnd();

    for (slotIndex = 0; slotIndex < SOUND_SLOT_COUNT; slotIndex++) {
        soundSlot = &soundTable->slotRecords[slotIndex];
        if (soundSlot->inUse != 0 && soundSlot->enabled == 1 && soundSlot->image != 0) {
            /* kept: the zero-index stores and the arithmetic on soundSlot decide the register allocation. */
            defaultRect.words[0] = gSoundSlotDefaultRect.words[0];
            colorGreen = 0x40 + (((s32) soundSlot->image & 0xFF) >> 8);
            colorRed = 0x20 + (((s32) soundSlot & 0xFF) >> 8);
            colorQuad.color[0] = colorRed;
            rectHi = gSoundSlotDefaultRect.words[1];
            fade = soundSlot->unk_7C;
            level = soundSlot->unk_80;
            alpha = level * fade;
            defaultRect.words[1] = rectHi;
            colorQuad.x0 = -1.0f;
            colorQuad.y0 = 1.0f;
            colorQuad.x1 = 1.0f;
            colorQuad.y1 = -1.0f;
            colorQuad.color[1] = colorGreen;
            (&colorQuad.x0)[((((s32) soundSlot + 4) & 0xFF) >> 8)] = -1.0f;
            (&colorQuad.y0)[((((s32) soundSlot + 5) & 0xFF) >> 8)] = 1.0f;
            (&colorQuad.x1)[((((s32) soundSlot + 6) & 0xFF) >> 8)] = 1.0f;
            (&colorQuad.y1)[((((s32) soundSlot + 7) & 0xFF) >> 8)] = -1.0f;
            /* kept: the empty do/while(0) decides the emitted order. */
            do {
            } while (0);
            colorQuad.color[2] = 0x80;
            (&defaultRect.words[1])[((((s32) soundSlot + 2) & 0xFF) >> 8)] = rectHi;
            rectHi = (&defaultRect.words[1])[((alpha & 0xFF) >> 8)];
            defaultRect.words[1] = rectHi;
            (&colorQuad.color[1])[((((s32) soundSlot + 3) & 0xFF) >> 8)] = colorGreen;
            colorQuad.color[3] = alpha;
            rectPrim.left = -1.0f;
            rectPrim.top = 1.0f;
            rectPrim.right = 1.0f;
            rectPrim.bottom = -1.0f;
            rectPrim.offsetX = 0;
            rectPrim.offsetY = 0;
            rectPrim.extentX = 0x80;
            (&colorQuad.color[0])[((((s32) soundSlot + 1) & 0xFF) >> 8)] = colorRed;
            rectPrim.extentY = 0x80;
            /* kept: the empty do/while(0) decides the emitted order. */
            do {
            } while (0);
            rectPrim.color[3] = alpha;
            rectPrim.color[0] = 0x80;
            rectPrim.color[1] = 0x80;
            rectPrim.color[2] = 0x80;
            rectPrim.texInfo = &texInfo;
            xglMatrixStackUnit();
            xglMatrixStackMul(camera->travel.transform.rows);
            xglMatrixStackMul(soundSlot->matrix);
            xglMatrixStackScale(&soundSlot->unk_40);
            xglMatrixStackSave(unitSavedMatrix);
            xglMatrixStackTrans(&defaultRect.vector);
            xglMatrixStackSave(savedMatrix);
            gsPacketBegin();
            gsTextureTransfer(gSoundSlotTextureDescriptors, soundSlot->decodedBuffer);
            gifAdDrawRectPrim(&rectPrim, savedMatrix);
            gsPacketEnd();
        }
    }
}

extern const SoundSlotPlacement gSoundSlotPlacements[];
/* indexed by SOUND_SLOT_PLACEMENT_* */
static char gSoundSlotPathBuffer[128];
static char gSoundSlotLanguageCode[16];
int xglCdGetFileSize(const char *path);
void soundSlotJpegLoad(SoundSlotRecord *soundSlot, const char *path, f32 value);
void soundSlotEnable(SoundSlotRecord *soundSlot);
void soundConfirmLoad(const char *path);

void soundSlotStart(s32 slotNumber, const SoundSlotImage *image, const char **captionName, s32 soundFlags)
{
    SoundSlotRecord *soundSlot = &gSoundSlots.slotRecords[slotNumber];
    const Vector4 *rotation;
    u32 placementOffset;
    s32 placement;

    soundSlot->inUse = 1;
    soundSlot->tag = soundFlags;
    soundSlot->image = image;
    soundSlot->captionName = captionName;
    soundSlot->playState = 0;
    soundSlot->timer = 0;
    soundSlot->unk_40.x = 1.0f;
    soundSlot->unk_40.y = 0.0f;
    soundSlot->unk_40.z = 1.0f;
    soundSlot->unk_40.w = 1.0f;
    soundSlot->unk_7C = 1.0f;
    soundSlot->unk_80 = 100.0f;
    soundSlot->unk_84 = 80.0f;
    soundSlot->unk_74 = 0;
    soundSlot->unk_78 = 2;

    if (soundFlags & SOUND_SLOT_FLAG_LEFT) {
        placement = SOUND_SLOT_PLACEMENT_LEFT;
    } else if (soundFlags & SOUND_SLOT_FLAG_RIGHT) {
        placement = SOUND_SLOT_PLACEMENT_RIGHT;
    } else {
        placement = SOUND_SLOT_PLACEMENT_CENTER;
    }

    xglMatrixStackUnit();
    /* A byte offset advanced in place: &gSoundSlotPlacements[placement].translation / .rotation was compiled and keeps
     * the same 118 words but adds 16 to the table address and swaps s0/s1 (12 words). */
    placementOffset = placement * sizeof(SoundSlotPlacement);
    xglMatrixStackTrans((const Vector4 *) ((const u8 *) gSoundSlotPlacements + placementOffset));
    placementOffset += sizeof(Vector4);
    rotation = (const Vector4 *) ((const u8 *) gSoundSlotPlacements + placementOffset);
    xglMatrixStackRotY(rotation->x);
    xglMatrixStackRotX(rotation->y);
    xglMatrixStackSave(soundSlot->matrix);

    if (image != 0) {
        sprintf(gSoundSlotPathBuffer, "bat\\bat_face\\%s.jpg", image->name);
        soundSlotJpegLoad(soundSlot, gSoundSlotPathBuffer, image->unk_04);
    } else {
        soundSlotEnable(soundSlot);
    }
    if (captionName != 0) {
        xglGetLanguageCode(gSoundSlotLanguageCode);
        sprintf(gSoundSlotPathBuffer, "mov/%s/bat/%s.txt", gSoundSlotLanguageCode, *captionName);
        if (xglCdGetFileSize(gSoundSlotPathBuffer) > 0) {
            soundConfirmLoad(gSoundSlotPathBuffer);
        } else {
            captionTableReset();
        }
    }
}

static char gMoviePlayBuffer[128];

void soundPlayMovieTrack(const char **voiceName) {
    if (voiceName != 0) {
        sprintf(gMoviePlayBuffer, "bat_voice\\%s", *voiceName);
        soundSlotStartNumbered(SOUND_SLOT_VOICE, gMoviePlayBuffer);
    }
}

void soundStopPrimarySlot(void) {
    soundSlotStop(SOUND_SLOT_VOICE);
}

s32 soundVoiceSlotStatusActive(s32 value) {
    if (value == 5 || value == 0 || value == 6) {
        return 0;
    }
    return 1;
}

void soundSlotJpegLoad(SoundSlotRecord *soundSlot, const char *path, f32 value) {
    CdFileRequest cdRequest;

    soundSlot->unk_84 = value;
    soundSlot->enabled = 0;
    xglCdFileRequestClear(&cdRequest);
    cdRequest.path = path;
    cdRequest.fileBuffer = soundSlot->jpegBytes;
    cdRequest.callback = soundSlotJpegReadDone;
    cdRequest.callbackParam = (int) soundSlot;
    cdRequest.channel = 0;
    if (xglCdReadRecordPrepare(&cdRequest) == 0) {
        assertFailed("bSuccess", "kaogura.euc.c", 0x2B2);
    }
}

void soundSlotEnable(SoundSlotRecord *soundSlot) {
    soundSlot->image = 0;
    soundSlot->enabled = 1;
}

void cameraWindowSetBand(s32 flag);

/* Reads path into the work buffer; soundConfirmStart is the completion callback. */
void soundConfirmLoad(const char *path) {
    CdFileRequest cdRequest;

    gSoundSlots.startConfirmState = SOUND_SLOT_VOICE;
    gSoundSlots.unk_128 = 0;
    cameraWindowSetBand(1);
    xglCdFileRequestClear(&cdRequest);
    cdRequest.path = path;
    cdRequest.fileBuffer = gSoundSlots.workBuffer;
    cdRequest.callback = soundConfirmStart;
    cdRequest.callbackParam = (int) &gSoundSlots;
    cdRequest.channel = 0;
    caption_begin(0);
    if (xglCdReadRecordPrepare(&cdRequest) == 0) {
        assertFailed("bSuccess", "kaogura.euc.c", 0x2D3);
    }
}

void cameraWindowSetFull(s32 flag);

void captionTableReset(void) {
    gSoundSlots.startConfirmState = SOUND_CONFIRM_IDLE;
    gSoundSlots.unk_128 = 0;
    cameraWindowSetFull(0);
    caption_begin(0);
}

void soundStopPrimarySlot();

void soundSlotRequestStop(s32 soundSlotNumber) {
    SoundSlotRecord *soundSlot;

    soundSlot = &gSoundSlots.slotRecords[soundSlotNumber];
    if ((soundSlot->inUse != 0) && (soundSlot->playState != SOUND_SLOT_COUNT)) {
        soundStopPrimarySlot();
        soundSlotSetState(soundSlot, SOUND_SLOT_COUNT);
    }
}

void soundSlotSetTag(s32 soundSlotNumber, s32 tag) {
    gSoundSlots.slotRecords[soundSlotNumber].tag = tag;
}

void soundSlotRelease(s32 soundSlotNumber) {
    SoundSlotRecord *soundSlot;

    soundSlot = &gSoundSlots.slotRecords[soundSlotNumber];
    soundSlotSetState(soundSlot, SOUND_PLAY_STATE_RELEASED);
    soundSlot->inUse = 0;
}

/* Returns inUse (+0x50), not the tag member (+0x5C) that soundSlotSetTag writes. */
s32 soundSlotGetInUse(s32 soundSlotNumber) {
    return gSoundSlots.slotRecords[soundSlotNumber].inUse;
}

s32 soundSlotIsFinished(s32 soundSlotNumber, s32 timerLimit) {
    s32 playState;
    u32 stateMinusTwo;
    SoundSlotRecord *soundSlot;

    soundSlot = &gSoundSlots.slotRecords[soundSlotNumber];
    playState = soundSlot->playState;
    stateMinusTwo = playState - 2;
    if ((stateMinusTwo < 2U) || ((playState == SOUND_SLOT_VOICE) && (soundSlot->timer >= timerLimit))) {
        return 1;
    }
    return 0;
}

s32 soundSlotsAllFree(void)
{
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < SOUND_SLOT_COUNT; slotIndex++) {
        if (gSoundSlots.slotRecords[slotIndex].inUse != 0) {
            return 0;
        }
    }
    return 1;
}

void soundSlotSetCaptionName(s32 soundSlotNumber, const char **captionName) {
    gSoundSlots.slotRecords[soundSlotNumber].captionName = captionName;
}

void soundResetPlayback(void) {
    gSoundSlots.slotRecords[0].captionName = 0;
    gSoundSlots.slotRecords[1].captionName = 0;
    soundStopPrimarySlot();
}

void soundFlagClear();

void soundGroupOnClearFlag(void) {
    cameraWindowSetBand(1);
    soundFlagClear();
}

void soundFlagSet();

void soundGroupOffSetFlag(void) {
    cameraWindowSetFull(1);
    soundFlagSet();
}

void cameraWindowSetBand(s32 flag) {
    struct XglCamera *camera;

    if (flag != 0 || gSoundFlag != 0) {
        camera = xglStudioSelectGetActiveCamera(0);
        xglCameraSetWindow(camera, 0, CAMERA_BAND_TOP, CAMERA_WINDOW_WIDTH, CAMERA_BAND_BOTTOM);
    }
}

void cameraWindowSetFull(s32 flag) {
    struct XglCamera *camera;

    if (flag != 0 || gSoundFlag != 0) {
        camera = xglStudioSelectGetActiveCamera(0);
        xglCameraSetWindow(camera, 0, 0, CAMERA_WINDOW_WIDTH, CAMERA_WINDOW_HEIGHT);
    }
}

void soundFlagSet(void) {
    gSoundFlag = 1;
}

void soundFlagClear(void) {
    gSoundFlag = 0;
}

s32 gSoundFlag = 1;
