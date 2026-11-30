/*
 * OV02 original TU 67: 0x00a9e738..0x00a9ff28 (23 functions)
 */
#include "common.h"
#include "quadword.h"
#include "vu0_macro.h"
#include "shared.h"
#include "main/xgl_camera.h"
#include "ov02/tu067.h"

typedef signed char s8;
typedef int s32;
typedef float f32;
typedef unsigned char u8;
typedef unsigned short u16;

s32 sbBaseBlockIdGet(void);
void *memset(void *dest, s32 value, s32 size);
s32 soundRecordGetLevel(SoundRecord *soundRecord);
extern const char gSoundRecordAssertFile[];
extern const char gSoundRecordAssertMessage[];
void assertFailed(const char *message, const char *file, int line);

/* Clears one sound record, then loads the four vectors from +0xB0 on from gDefaultSpringOffset. */
void soundRecordReset(SoundRecord *soundRecord) {
    memset(soundRecord, 0, sizeof(SoundRecord));
    soundRecord->averageLevel = 0;
    soundRecord->remaining = 0;
    QuadwordCopy(&soundRecord->vectors[0], &gDefaultSpringOffset);
    QuadwordCopy(&soundRecord->vectors[1], &gDefaultSpringOffset);
    QuadwordCopy(&soundRecord->vectors[2], &gDefaultSpringOffset);
    QuadwordCopy(&soundRecord->vectors[3], &gDefaultSpringOffset);
}

void soundRecordInit(SoundRequest *request, s32 playbackMode, s32 gain, const Vector4 *from, const Vector4 *to, f32 volume) {
    s32 baseBlockId;

    memset(request, 0, sizeof(SoundRequest));
    baseBlockId = sbBaseBlockIdGet();
    request->volume = volume;
    request->gain = gain;
    request->playbackMode = playbackMode;
    request->from = from;
    request->to = to;
    request->baseBlockId = baseBlockId;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu067", func_00A9E830);

s32 soundRecordIsActive(SoundRecord *soundRecord);
extern const char gSoundRecordNullAssert[];
/* True when the record has a level, is not active and its remaining[1] is non-zero and within the threshold. */
s32 soundRecordIsReadyToActivate(SoundRecord *soundRecord) {
    if (soundRecord == 0) {
        assertFailed(gSoundRecordNullAssert, gSoundRecordAssertFile, 0xE7);
    }
    if (soundRecordGetLevel(soundRecord) != 0) {
        if (soundRecordIsActive(soundRecord) != 0) {
            return 0;
        }
        if (soundRecord->remaining[1] != 0 && (f32) soundRecord->remaining[1] <= soundRecord->threshold) {
            return 1;
        }
    }
    return 0;
}

s32 soundRecordIsActive(SoundRecord *soundRecord) {
    return soundRecord->active;
}

void soundRecordActivate(SoundRecord *soundRecord) {
    soundRecord->active = 1;
    soundRecord->playbackState = 7;
}

void xglVectorMulMat(Vector4 *destination, Matrix4 matrix, const Vector4 *vector);

void soundRecordUpdateVectors(SoundRecord *soundRecord, const Vector4 *vector1, const Vector4 *vector2,
                              const Vector4 *vector3) {
    QuadwordCopy(&soundRecord->vectors[3], &soundRecord->vectors[0]);
    xglVectorMulMat(&soundRecord->vectors[0], soundRecord->unk_70, vector1);
    xglVectorMulMat(&soundRecord->vectors[1], soundRecord->unk_70, vector3);
    Vu0SubVectorXYZ(&soundRecord->vectors[2], vector2, &soundRecord->unk_20);
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu067", func_00A9ED00);

INCLUDE_ASM("asm/nonmatchings/ov02/tu067", func_00A9EF60);

INCLUDE_ASM("asm/nonmatchings/ov02/tu067", func_00A9F190);

INCLUDE_ASM("asm/nonmatchings/ov02/tu067", func_00A9F3D8);

INCLUDE_ASM("asm/nonmatchings/ov02/tu067", func_00A9F4F0);

void soundRecordSetState(SoundRecord *soundRecord, s32 playbackState) {
    soundRecord->playbackState = playbackState;
}

extern const char gSoundRecordTotalFrameAssert[];

void soundRecordAdvance(SoundRecord *soundRecord, f32 delta) {
    if (soundRecordGetLevel(soundRecord) != 0) {
        soundRecord->threshold += delta;
        if (*soundRecord->remaining == 0) {
            assertFailed(gSoundRecordTotalFrameAssert, gSoundRecordAssertFile, 0x22C);
        }
        if ((f32) *soundRecord->remaining < soundRecord->threshold) {
            soundRecord->threshold = (f32) *soundRecord->remaining;
        }
    }
}

s32 soundRecordGetLevel(SoundRecord *soundRecord) {
    return soundRecord->averageLevel;
}

s32 soundRecordIsDrained(SoundRecord *soundRecord) {
    if (soundRecordGetLevel(soundRecord) == 0) {
        assertFailed(gSoundRecordAssertMessage, gSoundRecordAssertFile, 0x23D);
    }
    if (!(!(*soundRecord->remaining <= soundRecord->threshold))) {
        return 1;
    }
    return 0;
}

/* The move script motions, in the order of gMoveScriptMotionNames. */
typedef enum MoveScriptMotion {
    MVS_MOTION_STAND,
    MVS_MOTION_FRONT,
    MVS_MOTION_BACK,
    MVS_MOTION_RIGHT,
    MVS_MOTION_LEFT,
    MVS_MOTION_UP,
    MVS_MOTION_DOWN,
    MVS_MOTION_ATTACKEND,
    MVS_MOTION_COUNT
} MoveScriptMotion;

extern const char *gMoveScriptMotionNames[];    /* s_aszMotionName in the assert text, MVS_MOTION_COUNT names */
extern const char gMoveScriptMotionNameAssert[];

const char *moveScriptMotionNameGet(unsigned int motion) {
    if (motion >= MVS_MOTION_COUNT) {
        assertFailed(gMoveScriptMotionNameAssert, gSoundRecordAssertFile, 0x247);
    }
    return gMoveScriptMotionNames[motion];
}

s32 soundRecordClampGain(SoundRecord *soundRecord) {
    f32 gain;

    gain = soundRecord->gainOrIndex.gain;
    if (gain > 45.0f) {
        soundRecord->gainOrIndex.gain = 45.0f;
        return 1;
    }
    if (gain < 0.0f) {
        soundRecord->gainOrIndex.gain = 0.0f;
        return -1;
    }
    return 0;
}

/* The table is a run of 4-byte entries: the byte two before the entry at (index * 4). */
f32 soundRecordSampleAt(s8 *sampleTable, SoundRecord *soundRecord) {
    return (sampleTable + (soundRecord->gainOrIndex.halves[1] + soundRecord->head.headerByteArray[3]) * 4)[-2];
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu067", func_00A9F8B8);

INCLUDE_ASM("asm/nonmatchings/ov02/tu067", func_00A9FC88);

s32 soundDeadbandSign(f32 deviation) {
    if (!(!(deviation < -3.0f))) {
        return -1;
    }
    if (!(!(deviation > 3.0f))) {
        return 1;
    }
    return 0;
}

#define MVS_CATEGORY_BIT_COUNT 0x20

extern s32 gMoveScriptCategoryList[];   /* s_aCateList in the assert text: one category per flag bit */
extern const char gMoveScriptCategoryBitAssert[];

s32 moveScriptCategoryGet(unsigned int bit) {
    if (bit >= MVS_CATEGORY_BIT_COUNT) {
        assertFailed(gMoveScriptCategoryBitAssert, gSoundRecordAssertFile, 0x337);
    }
    return gMoveScriptCategoryList[bit];
}
