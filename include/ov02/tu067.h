/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_TU067_H
#define INCLUDE_OV02_TU067_H

/* The sound records of ov02/tu067 (also filled by tu078). */

#include "shared.h"

/* Word 0 of a sound record: the base block id (sbBaseBlockIdGet), or its bytes. */
typedef union SoundRecordHead {
    int baseBlockId;
    unsigned char headerByteArray[4];   /* bytes[3] is the record's table index */
} SoundRecordHead;

/* Word 4 of a sound record: a gain as a float, or the raw word, or its halfwords. */
typedef union SoundRecordGain {
    int rawBits;
    float gain;
    unsigned short halves[2];           /* half[1] is read as the table index */
} SoundRecordGain;

/* The 0x18-byte request moveScriptParamInit fills; tu078 builds one on the stack and hands it to moveScriptStart. */
typedef struct MoveScriptParam {
    int baseBlockId;                    /* 0x00: sbBaseBlockIdGet */
    int gain;                           /* 0x04 */
    int playbackMode;                   /* 0x08: moveScriptStart accepts -1..10 */
    const Vector4 *from;                /* 0x0C: moveScriptStart looks from here ... */
    const Vector4 *to;                  /* 0x10: ... to here */
    float volume;                       /* 0x14 */
} MoveScriptParam;

/* One sound record (0x130 bytes): fields used by ov02 tu067. */
typedef struct MoveScriptPlayer {
    SoundRecordHead head;               /* 0x00 */
    SoundRecordGain gainOrIndex;        /* 0x04 */
    unsigned char unk_08[0x20 - 0x08];
    Vector4 unk_20;                     /* +0x20: subtracted from a vector by moveScriptUpdateVectors */
    unsigned char unk_30[0x70 - 0x30];
    Matrix4 unk_70;                     /* +0x70: transform applied by moveScriptUpdateVectors */
    Vector4 vectors[4];                 /* 0xB0: four copies of gDefaultSpringOffset */
    unsigned char unk_F0[0x114 - 0xF0];
    unsigned char *remaining;           /* 0x114: byte counter, read through the pointer */
    unsigned char unk_118[8];
    float threshold;                    /* 0x120 */
    int playbackState;                  /* 0x124 */
    int active;                         /* 0x128 */
    int averageLevel;                   /* 0x12C: the running average written by tu065 */
} MoveScriptPlayer;

void moveScriptParamInit(MoveScriptParam *request, int playbackMode, int gain, const Vector4 *from, const Vector4 *to, float volume);
void moveScriptPlayerReset(MoveScriptPlayer *soundRecord);
void moveScriptAdvance(MoveScriptPlayer *soundRecord, float delta);
int moveScriptStart(MoveScriptPlayer *soundRecord, const MoveScriptParam *request);

#endif /* INCLUDE_OV02_TU067_H */
