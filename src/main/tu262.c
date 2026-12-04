#include "common.h"
#include "main/find_native_method.h"
#include "shared.h"
#include "main/xgl_2.h"
#include "main/xenoActor.h"
#include "main/undulate.h"

typedef signed char s8;

typedef unsigned char u8;

typedef int s32;

typedef struct SlotSetup {
    s32 value;
    s32 byte5;
    s32 byte4;
    s32 flag;
    u8 unk_10[44];
} SlotSetup;

typedef float f32;

typedef struct CameraTrack {
    u8 flags;             /* 0x00: bit 0 orbit (channel 3), bit 1 vector (channel 2) */
    s8 kind2;             /* 0x01: kind of channel 2 */
    s8 kind3;             /* 0x02: kind of channel 3 */
    s8 kind0;             /* 0x03: kind of channel 0 */
    s8 kind1;             /* 0x04: kind of channel 1 */
    u8 unk_05[11];        /* 0x05 */
    Vector4 vectorA;      /* 0x10 */
    Vector4 vectorB;      /* 0x20 */
    f32 limit2;           /* 0x30 */
    f32 timer2;           /* 0x34 */
    u8 unk_38[8];         /* 0x38 */
    Vector4 orbitSource;  /* 0x40 */
    Vector4 orbitTarget;  /* 0x50 */
    f32 limit3;           /* 0x60 */
    f32 timer3;           /* 0x64 */
    u8 unk_68[8];         /* 0x68 */
    Vector4 orbitPosition; /* 0x70 */
    Vector4 lerpStart;    /* 0x80; lerpStart.w at 0x8C */
    Vector4 lerpEnd;      /* 0x90; lerpEnd.w at 0x9C */
    f32 lerp0Start;       /* 0xA0 */
    f32 lerp0End;         /* 0xA4 */
    f32 limit0;           /* 0xA8 */
    f32 timer0;           /* 0xAC */
    f32 lerp1Start;       /* 0xB0 */
    f32 lerp1End;         /* 0xB4 */
    f32 limit1;           /* 0xB8 */
    f32 timer1;           /* 0xBC */
} CameraTrack;

extern CameraTrack cameraTable[];
extern void *D_003E3358[];
extern void *D_003E3354[];
extern unsigned char cameraStagingVector[];
extern f32 D_0054F2DC;
extern void *gCameraSourcePointers[];
void slotSetupMode1(s32 slotIndex, s32 setupValue, SlotSetup *setup);
void floatLerp(void *dst, f32 a, f32 b, f32 t);
f32 cameraCurveProgress(s32 curveKind, f32 elapsedFrames, f32 durationFrames);
void vector3fLerp(Vector4 *dst, Vector4 *a, Vector4 *b, f32 t);
void cameraAnglesLerp(void *camera, Vector4 *a, Vector4 *b, f32 t);
void cameraOrbitPosition(Vector4 *outPosition, const Vector4 *pivotPosition, const Vector4 *orbitAngles);
void cameraAnglesBetween(void *camera, void *vector, void *source);
void *memset(void *s, int c, unsigned int n);
f32 sinf(f32 x);

/* Per-frame camera track update: advances the active timers in CameraTrack and applies their lerps. */
void cameraTracksUpdate(void) {
    Vector4 orbitVector;
    SlotSetup setup;
    f32 frameDelta;
    f32 value;
    f32 blend;
    void *camera;
    f32 savedZ;
    s32 orbitFlags;

    blend = 0.0f;
    /* kept: the frame delta field (0x5F4) of the camera returned by xglStudioGetCamera2 has no struct yet. */
    frameDelta = *(f32 *) ((u8 *) ((void *(*) (s32 cameraIndex)) xglStudioGetCamera2)(0) + 0x5F4);

    if (cameraTable->limit0 != 0.0f) {
        if (cameraTable->timer0 < cameraTable->limit0) {
            cameraTable->timer0 += frameDelta;
        }
        value = cameraCurveProgress(cameraTable->kind0, cameraTable->timer0,
                              cameraTable->limit0);
        floatLerp(D_003E3358[0], cameraTable->lerp0Start,
                  cameraTable->lerp0End, value);
        if (cameraTable->limit0 <= cameraTable->timer0) {
            cameraTable->limit0 = 0.0f;
        }
    }
    if (cameraTable->limit1 != 0.0f) {
        if (cameraTable->timer1 < cameraTable->limit1) {
            cameraTable->timer1 += frameDelta;
        }
        value = cameraCurveProgress(cameraTable->kind1, cameraTable->timer1,
                              cameraTable->limit1);
        /* kept: the destination is the 8-byte offset of D_003E3354[0]; the typed view changes the call order. */
        floatLerp((u8 *) D_003E3354[0] + 8, cameraTable->lerp1Start,
                  cameraTable->lerp1End, value);
        if (cameraTable->limit1 <= cameraTable->timer1) {
            cameraTable->limit1 = 0.0f;
        }
    }
    if (cameraTable->limit2 != 0.0f) {
        if (cameraTable->timer2 < cameraTable->limit2) {
            cameraTable->timer2 += frameDelta;
        }
        value = cameraCurveProgress(cameraTable->kind2, cameraTable->timer2,
                              cameraTable->limit2);
        if (cameraTable->flags & 2) {
            vector3fLerp((Vector4 *) cameraStagingVector, &cameraTable->vectorA,
                         &cameraTable->vectorB, value);
        } else {
            camera = gCameraSourcePointers[1];
            savedZ = ((f32 *) camera)[2];
            cameraAnglesLerp(camera, &cameraTable->vectorA,
                          &cameraTable->vectorB, value);
            ((f32 *) gCameraSourcePointers[1])[2] = savedZ;
        }
        if (cameraTable->limit2 <= cameraTable->timer2) {
            cameraTable->limit2 = 0.0f;
        }
        if (cameraTable->kind2 == 8) {
            blend = value;
        }
    }
    if (cameraTable->limit3 != 0.0f) {
        if (cameraTable->timer3 < cameraTable->limit3) {
            cameraTable->timer3 += frameDelta;
        }
        value = cameraCurveProgress(cameraTable->kind3, cameraTable->timer3,
                              cameraTable->limit3);
        orbitFlags = cameraTable->flags;
        if (orbitFlags & 1) {
            cameraAnglesLerp(&orbitVector, &cameraTable->lerpStart,
                          &cameraTable->lerpEnd, value);
            floatLerp(&orbitVector.w, cameraTable->lerpStart.w,
                      cameraTable->lerpEnd.w, value);
            cameraOrbitPosition(gCameraSourcePointers[0], &cameraTable->orbitPosition,
                                &orbitVector);
        } else {
            vector3fLerp(gCameraSourcePointers[0], &cameraTable->orbitSource,
                         &cameraTable->orbitTarget, value);
        }
        if (cameraTable->limit3 <= cameraTable->timer3) {
            cameraTable->limit3 = 0.0f;
        }
        if (cameraTable->kind3 == 8) {
            blend = value;
        }
    }
    if (cameraTable->flags & 2) {
        cameraAnglesBetween(gCameraSourcePointers[1], cameraStagingVector, gCameraSourcePointers[0]);
    }
    if (blend != 0.0f) {
        memset(&setup, 0, 60);
        setup.value = (s32) (sinf(blend * D_0054F2DC) * 75.0f);
        slotSetupMode1(0x20, 4, &setup);
    }
}

typedef short s16;

/* The object transform block: the fields the functions below read and write. */
typedef struct ObjectTransform {
    f32 position[4];    /* 0x00: x, y, z; objectApplyAxisFlags copies the axis values here */
    f32 pitch;          /* 0x10: written by xglVectorToAngles */
    f32 yaw;            /* 0x14: written by xglVectorToAngles */
    f32 copiedValue;   /* 0x18: copied from sourceValue */
    f32 angleScale;     /* 0x1C: set to 1.0f by xglVectorToAngles */
    u8 unk_20[0x10];    /* 0x20 */
    f32 targetPosition[4]; /* 0x30 */
    f32 pitchLimits[2]; /* 0x40 */
    f32 yawLimits[2];   /* 0x48 */
    u8 axisXEnabled;    /* 0x50 */
    u8 axisYEnabled;    /* 0x51 */
    u8 axisZEnabled;    /* 0x52 */
    u8 unk_53;          /* 0x53 */
    f32 axisX;          /* 0x54 */
    f32 axisY;          /* 0x58 */
    f32 axisZ;          /* 0x5C */
    f32 velocity[4];    /* 0x60 */
    f32 rotation[2];    /* 0x70: pitch, yaw */
    f32 sourceValue;    /* 0x78 */
    u8 unk_7C[4];       /* 0x7C */
    f32 offsetZ;        /* 0x80 */
    s16 advanceMode;    /* 0x84 */
} ObjectTransform;

/* A block whose first word says whether it is in use; the other two words are offsets from its start. */
typedef struct OffsetBlockHeader {
    s32 inUse;          /* 0x00 */
    s32 firstOffset;    /* 0x04 */
    s32 secondOffset;   /* 0x08 */
} OffsetBlockHeader;

void cameraTablesClear(void) {
    memset(cameraTable, 0, 0xC0);
    memset(cameraStagingVector, 0, 0x10);
}

typedef struct CameraTable {
    u8 flags;  /* 0x00: bit 0 is set or cleared by the camera updates */
    u8 index0; /* 0x01 */
    u8 index2; /* 0x02 */
    u8 index;  /* 0x03 */
    u8 index1; /* 0x04 */
    u8 unk_05[0xB];
    DoublewordVector4 copy10; /* 0x10 */
    Vector4 value;            /* 0x20 */
    f32 blendWeight;          /* 0x30 */
    f32 cleared34;            /* 0x34 */
    u8 unk_38[0x8];
    Vector4 slotCopy; /* 0x40 */
    Vector4 angles;   /* 0x50 */
    f32 flagValue2;   /* 0x60 */
    f32 cleared2;     /* 0x64 */
    u8 unk_68[0x8];
    DoublewordVector4 copy70; /* 0x70 */
    Vector4 delta80;          /* 0x80 */
    Vector4 delta90;          /* 0x90 */
    f32 cameraFloatCopy;      /* 0xA0 */
    f32 slotValue;            /* 0xA4 */
    f32 flagValue;            /* 0xA8 */
    f32 cleared;              /* 0xAC */
    f32 cameraFloatCopy1;     /* 0xB0 */
    f32 slotValue1;           /* 0xB4 */
    f32 flagValue1;           /* 0xB8 */
    f32 cleared1;             /* 0xBC */
} CameraTable;

void cameraValueApply(Vector4 *angles, s32 flag, s32 index);

/* Camera value apply: stores the angles and index, and sets flags bit 1. Saves the staging vector when mode is 0. */
void cameraValueApply(Vector4 *angles, s32 mode, s32 slotIndex) {
    CameraTable *table;

    if (mode == 0) {
        *(Vector4 *) cameraStagingVector = *angles;
        mode = 1;
    }
    table = (CameraTable *) cameraTable;
    table->copy10.words[0] = ((DoublewordVector4 *) cameraStagingVector)->words[0];
    table->copy10.words[1] = ((DoublewordVector4 *) cameraStagingVector)->words[1];
    table->value = *angles;
    table->blendWeight = mode;
    table->cleared34 = 0.0f;
    table->index0 = slotIndex;
    table->flags |= 2;
}

void cameraPendingRestore(void);
void cameraValueSelect(Vector4 *angles, s32 flag, s32 index);

/* Camera value select: flushes pending state, stores the angles and index, and clears flags bit 1. */
void cameraValueSelect(Vector4 *angles, s32 mode, s32 slotIndex) {
    cameraPendingRestore();
    if (mode == 0) {
        *(Vector4 *) gCameraSourcePointers[1] = *angles;
        mode = 1;
    }
    ((CameraTable *) cameraTable)->copy10.vector = *(Vector4 *) gCameraSourcePointers[1];
    ((CameraTable *) cameraTable)->value = *angles;
    ((CameraTable *) cameraTable)->index0 = slotIndex;
    ((CameraTable *) cameraTable)->blendWeight = mode;
    ((CameraTable *) cameraTable)->cleared34 = 0.0f;
    ((CameraTable *) cameraTable)->flags &= 0xFD;
}

typedef struct CameraTableView {
    u8 flags;  /* 0x00: bit 0 is set or cleared by the camera updates */
    u8 unk_01; /* 0x01 */
    u8 index2; /* 0x02 */
    u8 index;  /* 0x03 */
    u8 index1; /* 0x04 */
    u8 unk_05[0x1B];
    Vector4 value;   /* 0x20 */
    f32 blendWeight; /* 0x30 */
    u8 unk_34[0xC];
    Vector4 slotCopy; /* 0x40 */
    Vector4 angles;   /* 0x50 */
    f32 flagValue2;   /* 0x60 */
    f32 cleared2;     /* 0x64 */
    u8 unk_68[0x38];
    f32 cameraFloatCopy;  /* 0xA0 */
    f32 slotValue;        /* 0xA4 */
    f32 flagValue;        /* 0xA8 */
    f32 cleared;          /* 0xAC */
    f32 cameraFloatCopy1; /* 0xB0 */
    f32 slotValue1;       /* 0xB4 */
    f32 flagValue1;       /* 0xB8 */
    f32 cleared1;         /* 0xBC */
} CameraTableView;

void cameraValueUpdate(Vector4 *angles, s32 flag, s32 index);

/* Camera value update: stores the slot copy and angles, and clears flags bit 0. */
void cameraValueUpdate(Vector4 *angles, s32 mode, s32 slotIndex) {
    CameraTableView *table;

    cameraPendingRestore();
    table = (CameraTableView *) cameraTable;
    if (mode == 0) {
        *(Vector4 *) gCameraSourcePointers[0] = *angles;
        mode = 1;
    }
    table->slotCopy = *(Vector4 *) gCameraSourcePointers[0];
    table->angles = *angles;
    table->index2 = slotIndex;
    table->flags &= 0xFE;
    table->flagValue2 = mode;
    table->cleared2 = 0.0f;
}

typedef struct CameraTableAlt {
    u8 flags;  /* 0x00: bit 0 is set or cleared by the camera updates */
    u8 unk_01; /* 0x01 */
    u8 index2; /* 0x02 */
    u8 index;  /* 0x03 */
    u8 index1; /* 0x04 */
    u8 unk_05[0x1B];
    Vector4 value;   /* 0x20 */
    f32 blendWeight; /* 0x30 */
    u8 unk_34[0xC];
    Vector4 slotCopy; /* 0x40 */
    Vector4 angles;   /* 0x50 */
    f32 flagValue2;   /* 0x60 */
    f32 cleared2;     /* 0x64 */
    u8 unk_68[0x8];
    DoublewordVector4 copy70; /* 0x70 */
    Vector4 delta80;          /* 0x80 */
    Vector4 delta90;          /* 0x90 */
    f32 cameraFloatCopy;      /* 0xA0 */
    f32 slotValue;            /* 0xA4 */
    f32 flagValue;            /* 0xA8 */
    f32 cleared;              /* 0xAC */
    f32 cameraFloatCopy1;     /* 0xB0 */
    f32 slotValue1;           /* 0xB4 */
    f32 flagValue1;           /* 0xB8 */
    f32 cleared1;             /* 0xBC */
} CameraTableAlt;

float xglPointLength(Vector4 *a, Vector4 *b);
void cameraValueSample(Vector4 *angles, s32 flag, s32 index);

/* Camera value sample: runs the update path, sets flags bit 0 and fills the look-at and angle deltas with their lengths. */
void cameraValueSample(Vector4 *angles, s32 mode, s32 slotIndex) {
    CameraTableAlt *table;

    table = (CameraTableAlt *) cameraTable;
    cameraValueUpdate(angles, mode, slotIndex);
    table->flags |= 1;
    table->copy70.words[0] = ((DoublewordVector4 *) cameraStagingVector)->words[0];
    table->copy70.words[1] = ((DoublewordVector4 *) cameraStagingVector)->words[1];
    cameraAnglesBetween(&table->delta80, (const Vector4 *) cameraStagingVector, &table->slotCopy);
    cameraAnglesBetween(&table->delta90, (const Vector4 *) cameraStagingVector, &table->angles);
    table->delta80.w = xglPointLength(&table->slotCopy, (Vector4 *) cameraStagingVector);
    table->delta90.w = xglPointLength(&table->angles, (Vector4 *) cameraStagingVector);
}

typedef struct CameraTableLocal {
    u8 unk_00[0x3];
    u8 index; /* 0x03 */
    u8 unk_04[0x1C];
    Vector4 value;   /* 0x20 */
    f32 blendWeight; /* 0x30 */
    u8 unk_34[0x6C];
    f32 cameraFloatCopy; /* 0xA0 */
    f32 slotValue;       /* 0xA4 */
    f32 flagValue;       /* 0xA8 */
    f32 cleared;         /* 0xAC */
} CameraTableLocal;

void cameraBlendSet(s32 flag, s32 index, f32 value);

/* Camera blend: stores the blend value and its float copy in the table. */
void cameraBlendSet(s32 mode, s32 slotIndex, f32 value) {
    cameraPendingRestore();
    if (mode == 0) {
        *(f32 *) gCameraSourcePointers[2] = value;
        mode = 1;
    }
    ((CameraTableLocal *) cameraTable)->cameraFloatCopy = *(f32 *) gCameraSourcePointers[2];
    ((CameraTableLocal *) cameraTable)->index = slotIndex;
    ((CameraTableLocal *) cameraTable)->slotValue = value;
    ((CameraTableLocal *) cameraTable)->flagValue = mode;
    ((CameraTableLocal *) cameraTable)->cleared = 0.0f;
}

typedef struct CameraTableOther {
    u8 unk_00[0x3];
    u8 index;  /* 0x03 */
    u8 index1; /* 0x04 */
    u8 unk_05[0x1B];
    Vector4 value;   /* 0x20 */
    f32 blendWeight; /* 0x30 */
    u8 unk_34[0x6C];
    f32 cameraFloatCopy;  /* 0xA0 */
    f32 slotValue;        /* 0xA4 */
    f32 flagValue;        /* 0xA8 */
    f32 cleared;          /* 0xAC */
    f32 cameraFloatCopy1; /* 0xB0 */
    f32 slotValue1;       /* 0xB4 */
    f32 flagValue1;       /* 0xB8 */
    f32 cleared1;         /* 0xBC */
} CameraTableOther;

typedef struct CameraFloatBlock {
    u8 unk_00[0x8];
    f32 value; /* 0x08 */
} CameraFloatBlock;

void cameraFadeSet(s32 flag, s32 index, f32 value);

/* Camera fade: stores the fade value and its float copy in the table. */
void cameraFadeSet(s32 mode, s32 slotIndex, f32 value) {
    cameraPendingRestore();
    if (mode == 0) {
        ((CameraFloatBlock *) gCameraSourcePointers[1])->value = value;
        mode = 1;
    }
    ((CameraTableOther *) cameraTable)->cameraFloatCopy1 =
        ((CameraFloatBlock *) gCameraSourcePointers[1])->value;
    ((CameraTableOther *) cameraTable)->index1 = slotIndex;
    ((CameraTableOther *) cameraTable)->slotValue1 = value;
    ((CameraTableOther *) cameraTable)->flagValue1 = mode;
    ((CameraTableOther *) cameraTable)->cleared1 = 0.0f;
}

typedef struct CameraTableSecond {
    u8 unk_00[0x20];
    Vector4 value;   /* 0x20 */
    f32 blendWeight; /* 0x30 */
} CameraTableSecond;

/* Stores the angles into the table value, and into the staging vector while the blend weight is 0. */
void func_00265638(Vector4 *angles) {
    CameraTableSecond *table = (CameraTableSecond *) cameraTable;

    if (table->blendWeight == 0.0f) {
        *(Vector4 *) cameraStagingVector = *angles;
    }
    table->value = *angles;
}

void cameraTablesClear();

void cameraTablesReset(void) {
    cameraTablesClear();
}

extern s32 cameraIndexedValueTable[];

/* kept: cameraHandle is the address of the source that sdv.c passes as an int; the cast restores the pointer the cameraValue* helpers take. */
void cameraIndexedApply(s32 cameraHandle, s32 cameraValue, s32 cameraValueIndex) {
    cameraValueApply((Vector4 *) cameraHandle, cameraValue, cameraIndexedValueTable[cameraValueIndex]);
}

void cameraIndexedSelect(s32 cameraHandle, s32 cameraValue, s32 cameraValueIndex) {
    cameraValueSelect((Vector4 *) cameraHandle, cameraValue, cameraIndexedValueTable[cameraValueIndex]);
}

void cameraIndexedUpdate(s32 cameraHandle, s32 cameraValue, s32 cameraValueIndex) {
    cameraValueUpdate((Vector4 *) cameraHandle, cameraValue, cameraIndexedValueTable[cameraValueIndex]);
}

void cameraIndexedSample(s32 cameraHandle, s32 cameraValue, s32 cameraValueIndex) {
    cameraValueSample((Vector4 *) cameraHandle, cameraValue, cameraIndexedValueTable[cameraValueIndex]);
}

void cameraIndexedBlend(s32 cameraHandle, s32 cameraValueIndex, f32 weight) {
    cameraBlendSet(cameraHandle, cameraIndexedValueTable[cameraValueIndex], weight);
}

void cameraIndexedFade(s32 cameraHandle, s32 cameraValueIndex, f32 amount) {
    cameraFadeSet(cameraHandle, cameraIndexedValueTable[cameraValueIndex], amount);
}

extern s32 cameraActiveIndexCmd[];
s32 scratchpadSendCmd23Mode0();

void cameraActiveIndexSet(s32 activeIndex) {
    cameraActiveIndexCmd[0] = activeIndex;
    scratchpadSendCmd23Mode0(cameraActiveIndexCmd);
}

void objectUpdateAngles();

void objectApplyAxisFlags(ObjectTransform *transform) {
    f32 x;
    f32 y;
    f32 z;

    if (transform->axisXEnabled != 0) {
        x = transform->axisX;
        transform->position[0] = x;
    }
    if (transform->axisYEnabled != 0) {
        y = transform->axisY;
        transform->position[1] = y;
    }
    if (transform->axisZEnabled != 0) {
        z = transform->axisZ;
        transform->position[2] = z;
    }
    objectUpdateAngles(transform);
}

s32 cameraAnglesWrapPi(void *);
s32 xglVectorToAngles(void *angles, void *from, void *base, void *pitchLimits, void *yawLimits);
void cameraSourcesCopyFromObject(ObjectTransform *transform);

void objectUpdateAngles(ObjectTransform *transform) {
    void *angles;

    angles = &transform->pitch;
    xglVectorToAngles(angles, transform->targetPosition, transform->position, transform->pitchLimits, transform->yawLimits);
    cameraAnglesWrapPi(angles);
    cameraSourcesCopyFromObject(transform);
}

typedef struct CameraSourceSlots {
    DoublewordAlignedVector4 *lookAt; /* 0x00 */
    DoublewordAlignedVector4 *angles; /* 0x04 */
    f32 *scalar;                      /* 0x08 */
} CameraSourceSlots;

typedef struct CameraSourceBlock {
    DoublewordAlignedVector4 first;  /* 0x00 */
    DoublewordAlignedVector4 second; /* 0x10 */
    f32 scalar;                      /* 0x20 */
} CameraSourceBlock;

/* Copies the object source block (two vectors and a scalar) into the camera source pointers. */
void cameraSourcesCopyFromObject(ObjectTransform *transform) {
    CameraSourceBlock *source = (CameraSourceBlock *) transform;

    *(*(CameraSourceSlots *) &gCameraSourcePointers).lookAt = source->first;
    *(*(CameraSourceSlots *) &gCameraSourcePointers).angles = source->second;
    *(*(CameraSourceSlots *) &gCameraSourcePointers).scalar = source->scalar;
}

extern f32 D_003E3810[4];
void xglStudioSetActiveCameraMatrices(void);
void xglVectorScaleAdd(Vector4 *out, Vector4 *base, Vector4 *direction, f32 scale);
s32 _CurRotTransPersClipScreen(ScreenVector4 *screenOut, const Vector4 *point);

typedef struct CameraSource {
    f32 x;     /* 0x00 */
    u8 byte4;  /* 0x04 */
    u8 byte5;  /* 0x05 */
    u8 count;  /* 0x06 */
    u8 unk_07; /* 0x07 */
    f32 z;     /* 0x08 */
} CameraSource;

void func_00265A78(s32 from, s32 to, CameraSource *source, s32 flag);

/* Places the two camera sources on screen when their offsets exceed 0.05 and records each in func_00265A78. */
void func_002658B8(Vector4 *origin, CameraSource *leftSource, CameraSource *rightSource) {
    Vector4 dir;
    Vector4 orbit;
    Vector4 v1;
    Vector4 v2;
    ScreenVector4 s1;
    ScreenVector4 s2;

    dir = *((Vector4 **) &D_003E3354)[0];
    dir.w = -1.0f;
    /* kept: D_003E3810 is the f32[4] data symbol (defined below), read here as the Vector4 the callee takes */
    cameraOrbitPosition(&orbit, (const Vector4 *) D_003E3810, &dir);
    xglStudioSetActiveCameraMatrices();
    if (0.05f < __builtin_fabsf(leftSource->x)) {
        xglVectorScaleAdd(&v1, &orbit, origin, leftSource->x - leftSource->z);
        xglVectorScaleAdd(&v2, &orbit, origin, leftSource->x);
        if (_CurRotTransPersClipScreen(&s1, &v1) == 0 && _CurRotTransPersClipScreen(&s2, &v2) == 0) {
            func_00265A78(s2.z, s1.z, leftSource, 1);
        }
    }
    if (0.05f < __builtin_fabsf(rightSource->x)) {
        xglVectorScaleAdd(&v1, &orbit, origin, rightSource->x);
        xglVectorScaleAdd(&v2, &orbit, origin, rightSource->x + rightSource->z);
        if (_CurRotTransPersClipScreen(&s1, &v1) == 0 && _CurRotTransPersClipScreen(&s2, &v2) == 0) {
            func_00265A78(s1.z, s2.z, rightSource, 0);
        }
    }
}

/* Emits the camera slot setups for one source, interpolating from the screen depth "from" to "to" over count steps. */
void func_00265A78(s32 from, s32 to, CameraSource *source, s32 flag) {
    SlotSetup setup;
    SlotSetup tmp;
    s32 base;
    s32 i;
    s32 count;
    f32 fdiff;
    f32 fto;
    CameraSource *src;
    f32 t;

    src = source;
    memset(&tmp, 0, 60);
    tmp.byte5 = src->byte5;
    fdiff = (f32) (from - to);
    if (flag != 0) {
        base = 33;
    } else {
        base = 43;
    }
    tmp.byte4 = src->byte4;
    tmp.flag = flag;
    count = src->count;
    setup = tmp;
    i = 0;
    if (count != 0) {
        fto = (f32) to;
        do {
            if (src->count < 2) {
                t = 1.0f;
            } else {
                t = (f32) i / (f32) (count - 1);
            }
            setup.value = (s32) (fdiff * t + fto);
            slotSetupMode1(base + i, 21, &setup);
            i++;
        } while (i < (count = src->count));
    }
}

s32 mapProbeSpanHit(void *, s16, void *, void *, f32);
s32 xglFontDebugPrintAt(s32, s32, void *);
void objectApplyAxisFlags();

void objectAdvanceToTarget(ObjectTransform *transform) {
    f32 copiedValue;
    void *targetPosition;

    targetPosition = transform->targetPosition;
    __asm__ __volatile__("lqc2 vf20, 0(%0)\n\tlqc2 vf21, 0(%1)\n\tvadd.xyzw vf20, vf20, vf21\n\tsqc2 vf20, 0(%0)" :  : "r"(targetPosition), "r"(transform->velocity) : "memory");
    if ( mapProbeSpanHit(transform, transform->advanceMode, targetPosition, transform->rotation, transform->offsetZ) == 0) {
        /* JP: ID見失った
         * EN: Lost track of ID. */
        xglFontDebugPrintAt(0x28, 0x32, "ID\270\253\274\272\244\303\244\277");
    }
    copiedValue = transform->sourceValue;
    transform->copiedValue = copiedValue;
    objectApplyAxisFlags(transform);
}

/* JP: カメラ座標を見失いました。
 * EN: Lost track of the camera position. */
const unsigned char D_00530CD0[32] = "\xa5\xab\xa5\xe1\xa5\xe9\xba\xc2\xc9\xb8\xa4\xf2\xb8\xab\xbc\xba\xa4\xa4\xa4\xde\xa4\xb7\xa4\xbf\xa1\xa3";

s32 mapProbeObjectReset();

void cameraAuxReset(void) {
    mapProbeObjectReset();
}

INCLUDE_ASM("asm/main/nonmatchings/tu262", func_00265CB0);

extern SbNativeMethod D_003E3F00[];
extern unsigned char D_005508A8[];
s32 sbNativeOwnerAdd();

void cameraNativesRegister(void) {
    sbNativeOwnerAdd(D_005508A8, D_003E3F00);
}

void cameraNativesRegister();
void cameraActorFalloffReset(void);
void cameraOffsetSet(f32 x, f32 y);

void cameraInitModule(void) {
    cameraOffsetSet(0.31f, 0.62f);
    cameraActorFalloffReset();
    cameraNativesRegister();
}

typedef struct DispModelSlot {
    unsigned char unk_00[0x24];
    XenoActor *actor;
} DispModelSlot;

DispModelSlot *RgDispModelNextByKind(s32 kindMask, DispModelSlot *previous);
DispModelSlot *RgDispModelFindByKey(s32 mode);
extern signed char gCameraModeState[];
f32 cameraActorFalloff(void *actorPos, void *refPos);

/* Per-frame: for each actor in display class 0x8006 with draw flag 0x20000, stores its falloff in unmodeled_098. */
void cameraActorFalloffUpdate(void) {
    DispModelSlot *slot;
    XenoActor *refActor;
    XenoActor *actor;

    slot = 0;
    if (gCameraModeState[0] == -1) {
        return;
    }
    refActor = RgDispModelFindByKey(0)->actor;
    if (refActor == 0) {
        return;
    }
    for (;;) {
        slot = RgDispModelNextByKind(0x8006, slot);
        if (slot == 0) {
            break;
        }
        actor = slot->actor;
        if ((actor->drawFlags & 0x20000) != 0) {
            actor->unmodeled_098 = cameraActorFalloff(&actor->position, &refActor->position);
        }
    }
}

typedef struct ActorWithField98 {
    unsigned char unk_00[0x98];
    f32 unmodeled_098;
} ActorWithField98;

typedef struct DispModelActorSlot {
    unsigned char unk_00[0x24];
    ActorWithField98 *actor;
} DispModelActorSlot;

/* Resets unmodeled_098 to 1.0 on every actor in display class 0x8006. */
void cameraActorFalloffReset(void) {
    DispModelActorSlot *slot;

    slot = 0;
    for (;;) {
        slot = ((DispModelActorSlot * (*) (s32 kindMask, DispModelActorSlot * previous))
                    RgDispModelNextByKind)(0x8006, slot);
        if (slot == 0) {
            break;
        }
        slot->actor->unmodeled_098 = 1.0f;
    }
}

extern f32 cameraOffset[];

void cameraOffsetSet(f32 x, f32 y) {
    cameraOffset[0] = x;
    cameraOffset[1] = y;
}

typedef struct CameraSlotPointers {
    DoublewordAlignedVector4 *lookAt;
    DoublewordAlignedVector4 *angles;
    f32 *cameraFloatSlot;
} CameraSlotPointers;

/* Returns a 0..1 falloff for an actor position, from the near (cameraOffset[0]) and far (cameraOffset[1]) distances around the look-at point. */
f32 cameraActorFalloff(void *actorPos, void *refPos) {
    f32 refDistance;
    f32 nearDistance;
    f32 farDistance;
    f32 distance;

    refDistance = xglPointLength((*(CameraSlotPointers *) &gCameraSourcePointers).lookAt, refPos);
    farDistance = refDistance;
    farDistance = farDistance * cameraOffset[1];
    nearDistance = refDistance * cameraOffset[0];
    distance = xglPointLength((*(CameraSlotPointers *) &gCameraSourcePointers).lookAt, actorPos);
    if (distance == 0.0f) {
        return 0.0f;
    }
    if (farDistance == nearDistance) {
        return 0.0f;
    }
    if (distance <= nearDistance) {
        return 0.0f;
    }
    if (farDistance <= distance) {
        return 1.0f;
    }
    return (distance - nearDistance) / (farDistance - nearDistance);
}

extern s32 cameraPendingFlag;

void cameraPendingClear(void) {
    cameraPendingFlag = 0;
}

extern f32 D_005513B8;
DoublewordAlignedVector4 D_0055A860;
DoublewordAlignedVector4 D_0055A870;

/* Restores the saved camera look-at and angles when a save is pending, then clears the pending flag. */
void cameraPendingRestore(void) {
    if (cameraPendingFlag == 0) {
        return;
    }
    *(*(CameraSlotPointers *) &gCameraSourcePointers).lookAt = D_0055A860;
    *(*(CameraSlotPointers *) &gCameraSourcePointers).angles = D_0055A870;
    *(*(CameraSlotPointers *) &gCameraSourcePointers).cameraFloatSlot = D_005513B8;
    cameraPendingFlag = 0;
}

/* Saves the camera look-at, angles and float slot unless a save is already pending, and sets the pending flag. */
void cameraPendingSave(void) {
    Vector4 *savedPos;
    Vector4 *savedAngles;

    if (cameraPendingFlag != 0) {
        return;
    }
    savedPos = &D_0055A860;
    *savedPos = *(*(CameraSlotPointers *) &gCameraSourcePointers).lookAt;
    savedAngles = &D_0055A870;
    *savedAngles = *(*(CameraSlotPointers *) &gCameraSourcePointers).angles;
    cameraPendingFlag = 1;
    D_005513B8 = *(*(CameraSlotPointers *) &gCameraSourcePointers).cameraFloatSlot;
}

extern s32 cameraAllocationHandle;

void cameraWorkBufferAlloc(void) {
    /* kept: cameraAllocationHandle is an s32 global (data type not changed) */
    cameraAllocationHandle = (s32) func_002A6FA8(0xC00, -1);
}

INCLUDE_ASM("asm/main/nonmatchings/tu262", func_002660B8);

typedef struct OffsetBlockList {
    s32 inUse;      /* 0x00 */
    s32 offsets[0]; /* 0x04 */
} OffsetBlockList;

typedef struct OffsetBlockWords {
    s32 inUse;        /* 0x00 */
    s32 firstOffset;  /* 0x04 */
    s32 secondOffset; /* 0x08 */
    s32 thirdOffset;  /* 0x0C */
} OffsetBlockWords;

/* Returns the entry at index of an offset block, or 0 when the block, index or entry is unused. */
void *func_00266208(OffsetBlockList *block, s32 index) {
    OffsetBlockWords *entry;

    if (block == 0) {
        return 0;
    }
    if (block->inUse == 0) {
        return 0;
    }
    if (index < 0) {
        return 0;
    }
    if (index >= block->inUse) {
        return 0;
    }
    entry = (OffsetBlockWords *) ((u8 *) block + block->offsets[index]);
    if (entry->inUse == 0) {
        return 0;
    }
    return entry;
}

void *blockGetFirstEntry(OffsetBlockHeader *offsetBlock) {
    if (offsetBlock->inUse == 0) {
        return 0;
    }
    return (u8 *) offsetBlock + offsetBlock->firstOffset;
}

void *blockGetSecondEntry(OffsetBlockHeader *offsetBlock) {
    if (offsetBlock->inUse == 0) {
        return 0;
    }
    return (u8 *) offsetBlock + offsetBlock->secondOffset;
}

/* Returns the third offset entry of an in-use block with at least 3 entries, or 0. */
void *func_00266288(OffsetBlockWords *offsetBlock) {
    if (offsetBlock->inUse == 0) {
        return 0;
    }
    if (offsetBlock->inUse < 3) {
        return 0;
    }
    return (u8 *) offsetBlock + offsetBlock->thirdOffset;
}

extern signed char gObjectPendingFlag[];
unsigned char D_0055A880[16];

/* Eases a position toward the stored copy D_0055A880 by 0.25 and stores the result back into both. */
void func_002662B0(Vector4 *position) {
    if (gObjectPendingFlag[0] == -1) {
        (*(Vector4 *) &D_0055A880) = *position;
    }
    vector3fLerp(position, (Vector4 *) &D_0055A880, position, 0.25f);
    (*(Vector4 *) &D_0055A880) = *position;
}

s32 cameraModeChanged(void);
extern f32 D_005513BC;

/* Eases a value toward the camera float slot by 0.2; mode 0 is linear, other modes wrap within [start, end]. */
void func_00266358(f32 *value, s32 mode, f32 start, f32 end) {
    f32 span;
    f32 diff;
    f32 rem;
    f32 offset;

    if (cameraModeChanged() != 0) {
        D_005513BC = *value;
    }
    if (mode == 0) {
        floatLerp(value, D_005513BC, *value, 0.2f);
    } else {
        span = end - start;
        diff = *value - D_005513BC;
        if (__builtin_fabsf(diff) < span * 0.5f) {
            floatLerp(value, D_005513BC, *value, 0.2f);
        } else {
            rem = span - __builtin_fabsf(diff);
            offset = rem * 0.2f;
            if (0.0f < diff) {
                *value = D_005513BC - offset;
            } else {
                *value = D_005513BC + offset;
            }
            while (*value < start) {
                *value = *value + span;
            }
            while (end < *value) {
                *value = *value - span;
            }
        }
    }
    D_005513BC = *value;
}

typedef struct CameraEntryView {
    u8 kind;               /* 0x00 */
    u8 unmodeled_01[0x93]; /* 0x01 */
    s16 value94;           /* 0x94 */
} CameraEntryView;

void *cameraGetEntry(s32 index);

/* Returns 1 when the two camera mode entries differ in kind or value94, 0 when they match. */
s32 cameraModeChanged(void) {
    CameraEntryView *first;
    CameraEntryView *second;

    if (gCameraModeState[2] == gCameraModeState[1]) {
        return 0;
    }
    if (gCameraModeState[2] == -1) {
        return 1;
    }
    first = cameraGetEntry(gCameraModeState[2]);
    second = cameraGetEntry(gCameraModeState[1]);
    if (first->kind != second->kind) {
        return 1;
    }
    return first->value94 != second->value94;
}

void objectAdvanceAndAim(ObjectTransform *transform) {
    void *targetPosition;

    targetPosition = transform->targetPosition;
    __asm__ __volatile__("lqc2 vf20, 0(%0)\n\tlqc2 vf21, 0(%1)\n\tvadd.xyzw vf20, vf20, vf21\n\tsqc2 vf20, 0(%0)" :  : "r"(targetPosition), "r"(transform->velocity) : "memory");
    objectUpdateAngles(transform);
}

s32 xglPointAddRotatedOffset(void *, void *, void *, f32);

void objectAdvanceRotated(ObjectTransform *transform) {
    f32 copiedValue;
    void *targetPosition;

    targetPosition = transform->targetPosition;
    __asm__ __volatile__("lqc2 vf20, 0(%0)\n\tlqc2 vf21, 0(%1)\n\tvadd.xyzw vf20, vf20, vf21\n\tsqc2 vf20, 0(%0)" :  : "r"(targetPosition), "r"(transform->velocity) : "memory");
    xglPointAddRotatedOffset(transform, targetPosition, transform->rotation, transform->offsetZ);
    copiedValue = transform->sourceValue;
    transform->copiedValue = copiedValue;
    objectApplyAxisFlags(transform);
}

CameraTrack cameraTable[1] = { 0 };

unsigned char cameraStagingVector[16] = { 0 };

s32 cameraIndexedValueTable[6] = { 1, 3, 5, 4, 0, 0 };

s32 cameraActiveIndexCmd[6] = { 0, 0, 0, 0, 128, 0 };

f32 D_003E3810[4] = { 0.0f, 0.0f, 0.0f, 1.0f };

f32 cameraOffset[4] = { 0.31f, 0.62f, 0.0f, 0.0f };

s32 cameraPendingFlag = 0;

s32 cameraAllocationHandle = 0;
