#include "common.h"

typedef int s32;

struct SbThread;
s32 vmArgGet(struct SbThread *thread, s32 argIndex);
void cameraSlotSetState(s32 slot, s32 value);

s32 scriptCameraSetSlot(struct SbThread *vm) {
    s32 cameraSlotIndex;
    s32 cameraSlotState;

    cameraSlotIndex = vmArgGet(vm, 1);
    cameraSlotState = vmArgGet(vm, 2);
    cameraSlotSetState(cameraSlotIndex, cameraSlotState);
    return 1;
}

void cameraSlotSetStateById(s32 kind, s32 id, s32 slot, s32 value);

s32 scriptCameraSetSlotById(struct SbThread *vm) {
    s32 cameraEntryKind;
    s32 cameraEntryId;
    s32 cameraSlotIndex;
    s32 cameraSlotState;

    cameraEntryKind = vmArgGet(vm, 1) - 1;
    cameraEntryId = vmArgGet(vm, 2) - 1;
    cameraSlotIndex = vmArgGet(vm, 3);
    cameraSlotState = vmArgGet(vm, 4);
    cameraSlotSetStateById(cameraEntryKind, cameraEntryId, cameraSlotIndex, cameraSlotState);
    return 1;
}

void cameraScriptActivate(s32 index, s32 mode);

s32 scriptObjectActivate(struct SbThread *vm) {
    s32 cameraEntryIndex;
    s32 activeObjectMode;

    cameraEntryIndex = vmArgGet(vm, 1) - 1;
    activeObjectMode = vmArgGet(vm, 2);
    cameraScriptActivate(cameraEntryIndex, activeObjectMode);
    return 1;
}

void cameraScriptClear(void);

s32 scriptObjectClear(void) {
    cameraScriptClear();
    return 1;
}

void objectSetScriptIndex(s32 index);

s32 scriptObjectSetIndex(struct SbThread *vm) {
    s32 activeObjectSlot;

    activeObjectSlot = vmArgGet(vm, 1);
    objectSetScriptIndex(activeObjectSlot - 1);
    return 1;
}

void objectSetScriptCount(s32 count);

s32 scriptObjectSetCount(struct SbThread *vm) {
    s32 value;

    value = vmArgGet(vm, 1);
    objectSetScriptCount(value);
    return 1;
}

double func_00309EE0(double value, double factor);
float func_0030A4E0(double value);
void objectSetVecA(float x, float y, float z);

/* Native "Pos": camera position from three script values, each scaled by 0.01. */
s32 scriptCameraSetPosition(struct SbThread *vm) {
    float x;
    float y;
    float z;

    x = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 1), 0.01));
    y = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 2), 0.01));
    z = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 3), 0.01));
    objectSetVecA(x, y, z);
    return 1;
}

void cameraScriptSetAngleYZ(float first, float second);

/* Native "AngYZ": two scaled angles, Y then Z. */
s32 scriptCameraSetAngleYZ(struct SbThread *vm) {
    float angleY;
    float angleZ;

    angleY = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 1), 0.01));
    angleZ = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 2), 0.01));
    cameraScriptSetAngleYZ(angleY, angleZ);
    return 1;
}

void cameraScriptSetAngles(float first, float second, float third);

/* Native "AngXYZ": three scaled angles, X then Y then Z. */
s32 scriptCameraSetAngleXYZ(struct SbThread *vm) {
    float angleX;
    float angleY;
    float angleZ;

    angleX = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 1), 0.01));
    angleY = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 2), 0.01));
    angleZ = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 3), 0.01));
    cameraScriptSetAngles(angleX, angleY, angleZ);
    return 1;
}

void cameraScriptSetLevel(float level);

/* Native "Len": one scaled length, passed to cameraScriptSetLevel. */
s32 scriptCameraSetLength(struct SbThread *vm) {
    float length;

    length = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 1), 0.01));
    cameraScriptSetLevel(length);
    return 1;
}

void objectEnableValueA(float value);

/* Native "LockX": one scaled value passed to objectEnableValueA. */
s32 scriptCameraLockX(struct SbThread *vm) {
    float lockValue;

    lockValue = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 1), 0.01));
    objectEnableValueA(lockValue);
    return 1;
}

void objectEnableValueB(float value);

/* Native "LockY": one scaled value passed to objectEnableValueB. */
s32 scriptCameraLockY(struct SbThread *vm) {
    float lockValue;

    lockValue = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 1), 0.01));
    objectEnableValueB(lockValue);
    return 1;
}

void objectEnableValueC(float value);

/* Native "LockZ": one scaled value passed to objectEnableValueC. */
s32 scriptCameraLockZ(struct SbThread *vm) {
    float lockValue;

    lockValue = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 1), 0.01));
    objectEnableValueC(lockValue);
    return 1;
}

void objectSetVecB(float x, float y, float z);

/* Native "Act": three scaled values passed to objectSetVecB. */
s32 scriptCameraSetAct(struct SbThread *vm) {
    float x;
    float y;
    float z;

    x = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 1), 0.01));
    y = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 2), 0.01));
    z = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 3), 0.01));
    objectSetVecB(x, y, z);
    return 1;
}

void cameraScriptSetRotationB(float first, float second, float third, float fourth);

/* Native "Limit": four scaled values passed to cameraScriptSetRotationB. */
s32 scriptCameraSetLimit(struct SbThread *vm) {
    float limitA;
    float limitB;
    float limitC;
    float limitD;

    limitA = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 1), 0.01));
    limitB = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 2), 0.01));
    limitC = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 3), 0.01));
    limitD = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 4), 0.01));
    cameraScriptSetRotationB(limitA, limitB, limitC, limitD);
    return 1;
}

void cameraScriptSetAngle30(float value);

/* Native "Pers": one scaled value passed to cameraScriptSetAngle30. */
s32 scriptCameraSetPerspective(struct SbThread *vm) {
    cameraScriptSetAngle30(func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 1), 0.01)));
    return 1;
}

void cameraScriptSetRadius(float radius);

/* Native "Front": one scaled value passed to cameraScriptSetRadius. */
s32 scriptCameraSetFront(struct SbThread *vm) {
    cameraScriptSetRadius(func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 1), 0.01)));
    return 1;
}

void objectSetActiveState(s32 value);

s32 sbNativeObjectSetStateByte(struct SbThread *vm) {
    s32 scriptStateCode;

    scriptStateCode = vmArgGet(vm, 1);
    objectSetActiveState(scriptStateCode);
    return 1;
}

void cameraScriptSetParamSlot(s32 cameraParamSlot, s32 byte4, s32 byte5, s32 byte6, float paramValue, float paramExtra);

/* Native "FocusA": sets camera parameter slot 0 from five script arguments. */
s32 scriptCameraSetFocusA(struct SbThread *vm) {
    float paramValue;
    float paramExtra;
    unsigned char byte4;
    unsigned char byte5;
    unsigned char byte6;

    paramValue = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 1), 0.01));
    byte4 = vmArgGet(vm, 2);
    byte5 = vmArgGet(vm, 3);
    paramExtra = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 4), 0.01));
    byte6 = vmArgGet(vm, 5);
    /* the original call passes (slot, value, byte4, byte5, byte6, extra); the definition is src/main/tu258.c:54 */
    ((void (*)(s32, float, s32, s32, s32, float)) cameraScriptSetParamSlot)(0, paramValue, byte4, byte5, byte6, paramExtra);
    return 1;
}

/* Native "FocusB": sets camera parameter slot 1 from five script arguments. */
s32 scriptCameraSetFocusB(struct SbThread *vm) {
    float paramValue;
    float paramExtra;
    unsigned char byte4;
    unsigned char byte5;
    unsigned char byte6;

    paramValue = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 1), 0.01));
    byte4 = vmArgGet(vm, 2);
    byte5 = vmArgGet(vm, 3);
    paramExtra = func_0030A4E0(func_00309EE0((float) vmArgGet(vm, 4), 0.01));
    byte6 = vmArgGet(vm, 5);
    /* the original call passes (slot, value, byte4, byte5, byte6, extra); the definition is src/main/tu258.c:54 */
    ((void (*)(s32, float, s32, s32, s32, float)) cameraScriptSetParamSlot)(1, paramValue, byte4, byte5, byte6, paramExtra);
    return 1;
}

void cameraLoadResource(s32 resource_id);

s32 sbNativeCameraLoadResource(struct SbThread *vm) {
    s32 cameraResourceId;

    cameraResourceId = vmArgGet(vm, 1);
    cameraLoadResource(cameraResourceId);
    return 1;
}

void cameraSetFloatState(float cameraFloatNudge);

/* Native "RotZ": one script value scaled by 0.01 and then by a degrees-to-radians factor. */
void scriptCameraSetRotZ(struct SbThread *vm) {
    cameraSetFloatState(
        func_0030A4E0(func_00309EE0(func_00309EE0((float) vmArgGet(vm, 1), 0.01), 0.017453279346227646)));
}

struct CameraModeFlags {
    unsigned char cameraModeValueSet;
    unsigned char cameraModeValue;
    unsigned char unmodeled_02[2];
};

s32 VM_PLUGIN_CNT_GET();
void cameraSetMode(s32 mode);
void cameraTablesClear(void);
void func_00260FD0(struct CameraModeFlags *flags);
static struct CameraModeFlags D_005513A8;

/* Native "Cfcam": sets the camera mode and its optional value (D_005513A8);
   mode -1 also clears the camera tables. */
s32 scriptCameraConfig(struct SbThread *vm) {
    s32 cameraMode;

    if ((VM_PLUGIN_CNT_GET() <= 0) || (VM_PLUGIN_CNT_GET(vm) >= 4)) {
        return 0;
    }
    cameraMode = vmArgGet(vm, 1);
    cameraSetMode(cameraMode);
    if (cameraMode == -1) {
        cameraTablesClear();
    }
    if (VM_PLUGIN_CNT_GET(vm) >= 3) {
        D_005513A8.cameraModeValueSet = vmArgGet(vm, 3);
    } else {
        D_005513A8.cameraModeValueSet = 0;
    }
    if (D_005513A8.cameraModeValueSet != 0) {
        D_005513A8.cameraModeValue = vmArgGet(vm, 2);
    } else {
        D_005513A8.cameraModeValue = 0;
    }
    func_00260FD0(&D_005513A8);
    return 1;
}
