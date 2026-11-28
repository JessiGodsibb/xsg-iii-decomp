#include "common.h"

#include "shared.h"
extern const char gEffcamNamePers[8];
extern const char gEffcamNamePosCircle[16];
extern const char gEffcamNameAngZ[8];
extern const char gEffcamNameAngXY[8];
extern const char gEffcamNameLookAct[8];
extern const char gEffcamNameLook[8];
typedef int s32;

s32 vmArgGet(s32 vm, s32 argIndex);
void cameraValueApply(Vector4 *angles, s32 a, s32 b);
float func_0030A4E0(double value);
double func_00309EE0(double lhs, double rhs);

typedef float f32;

/* Effect camera native "Look" (gEffcamNativeTable in tu252.c): three values scaled by 0.01 form the angle vector, then cameraValueApply gets it with flag and index. */
s32 effcamNativeLook(s32 vm) {
    DoublewordAlignedVector4 angles;
    DoublewordAlignedVector4 scaledValues;
    s32 effcamFlag;
    s32 effcamIndex;

    scaledValues.x = func_0030A4E0(func_00309EE0((f32) vmArgGet(vm, 1), 0.01));
    scaledValues.y = func_0030A4E0(func_00309EE0((f32) vmArgGet(vm, 2), 0.01));
    scaledValues.z = func_0030A4E0(func_00309EE0((f32) vmArgGet(vm, 3), 0.01));
    scaledValues.w = 1.0f;
    angles = scaledValues;
    effcamFlag = vmArgGet(vm, 4);
    effcamIndex = vmArgGet(vm, 5);
    cameraValueApply(&angles, effcamFlag, effcamIndex);
    return 1;
}

typedef struct SbActorRecord {
    unsigned char unmodeled_00[0x14];
    f32 positionYOffset; /* +0x14 */
    unsigned char unmodeled_18[0x20 - 0x18];
    DoublewordAlignedVector4 position; /* +0x20 */
} SbActorRecord;

s32 rgDispModelGetActorId(void);

/* Effect camera native "LookAct": the actor record of the given id gives the position (+Y offset), then cameraValueApply gets it with effcamFlag and effcamIndex. */
s32 effcamNativeLookAct(s32 vm) {
    DoublewordAlignedVector4 position;
    SbActorRecord *actor;
    s32 effcamFlag;
    s32 effcamIndex;

    /* the original call passes the actor key; the definition is src/main/tu103.c:64 */
    actor = (SbActorRecord *) ((s32 (*)(s32 key)) rgDispModelGetActorId)(vmArgGet(vm, 1));
    position = actor->position;
    position.y = position.y + actor->positionYOffset;
    effcamFlag = vmArgGet(vm, 2);
    effcamIndex = vmArgGet(vm, 3);
    cameraValueApply(&position, effcamFlag, effcamIndex);
    return 1;
}

void cameraValueSelect(Vector4 *vector, s32 a, s32 b);

/* Effect camera native "AngXY": two values scaled by 0.01 and converted to radians give x and y of the angle vector (z = 0), then cameraValueSelect gets it. */
s32 effcamNativeAngXY(s32 vm) {
    DoublewordAlignedVector4 angles;
    DoublewordAlignedVector4 scaledValues;
    s32 effcamFlag;
    s32 effcamIndex;

    scaledValues.x = func_0030A4E0(func_00309EE0(func_00309EE0((f32) vmArgGet(vm, 1), 0.01), 0.017453279346227646));
    scaledValues.y = func_0030A4E0(func_00309EE0(func_00309EE0((f32) vmArgGet(vm, 2), 0.01), 0.017453279346227646));
    scaledValues.z = 0.0f;
    scaledValues.w = 1.0f;
    angles = scaledValues;
    effcamFlag = vmArgGet(vm, 3);
    effcamIndex = vmArgGet(vm, 4);
    cameraValueSelect(&angles, effcamFlag, effcamIndex);
    return 1;
}

s32 cameraFadeSet(f32 value, s32 a, s32 b);

/* Effect camera native "AngZ": one value scaled by 0.01 and converted to radians is passed to cameraFadeSet. */
s32 effcamNativeAngZ(s32 vm) {
    f32 angleZ;
    s32 effcamFlag;
    s32 effcamIndex;

    angleZ = func_0030A4E0(func_00309EE0(func_00309EE0((f32) vmArgGet(vm, 1), 0.01), 0.017453279346227646));
    effcamFlag = vmArgGet(vm, 2);
    effcamIndex = vmArgGet(vm, 3);
    cameraFadeSet(angleZ, effcamFlag, effcamIndex);
    return 1;
}

void cameraValueUpdate(Vector4 *vector, s32 a, s32 b);

/* Effect camera native "Pos": three values scaled by 0.01 form the position vector, then cameraValueUpdate gets it with effcamFlag and effcamIndex. */
s32 effcamNativePos(s32 vm) {
    DoublewordAlignedVector4 angles;
    DoublewordAlignedVector4 scaledValues;
    s32 effcamFlag;
    s32 effcamIndex;

    scaledValues.x = func_0030A4E0(func_00309EE0((f32) vmArgGet(vm, 1), 0.01));
    scaledValues.y = func_0030A4E0(func_00309EE0((f32) vmArgGet(vm, 2), 0.01));
    scaledValues.z = func_0030A4E0(func_00309EE0((f32) vmArgGet(vm, 3), 0.01));
    scaledValues.w = 1.0f;
    angles = scaledValues;
    effcamFlag = vmArgGet(vm, 4);
    effcamIndex = vmArgGet(vm, 5);
    cameraValueUpdate(&angles, effcamFlag, effcamIndex);
    return 1;
}

void cameraValueSample(Vector4 *vector, s32 a, s32 b);

/* Effect camera native "PosCircle": three values scaled by 0.01 form the vector, then cameraValueSample gets it with effcamFlag and effcamIndex. */
s32 effcamNativePosCircle(s32 vm) {
    DoublewordAlignedVector4 angles;
    DoublewordAlignedVector4 scaledValues;
    s32 effcamFlag;
    s32 effcamIndex;

    scaledValues.x = func_0030A4E0(func_00309EE0((f32) vmArgGet(vm, 1), 0.01));
    scaledValues.y = func_0030A4E0(func_00309EE0((f32) vmArgGet(vm, 2), 0.01));
    scaledValues.z = func_0030A4E0(func_00309EE0((f32) vmArgGet(vm, 3), 0.01));
    scaledValues.w = 1.0f;
    angles = scaledValues;
    effcamFlag = vmArgGet(vm, 4);
    effcamIndex = vmArgGet(vm, 5);
    cameraValueSample(&angles, effcamFlag, effcamIndex);
    return 1;
}

const char gEffcamNamePers[8] = "Pers";

const char gEffcamNamePosCircle[16] = "PosCircle";

const char gEffcamNameAngZ[8] = "AngZ";

const char gEffcamNameAngXY[8] = "AngXY";

const char gEffcamNameLookAct[8] = "LookAct";

const char gEffcamNameLook[8] = "Look";

s32 cameraBlendSet(s32, s32, f32);

s32 sbNativeSetScaledPair(s32 vm) {
    f32 blendWeight;
    s32 cameraHandle;
    s32 blendValue;

    blendWeight = vmArgGet(vm, 1) * 0.0174532793f;
    cameraHandle = vmArgGet(vm, 2);
    blendValue = vmArgGet(vm, 3);
    cameraBlendSet(cameraHandle, blendValue, blendWeight);
    return 1;
}
