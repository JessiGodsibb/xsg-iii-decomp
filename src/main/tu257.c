#include "common.h"
#include "shared.h"

#include "main/tu105.h"

typedef int s32;
s32 objectMarkPending();

s32 cameraSlotReset(void) {
    objectMarkPending();
    return 1;
}

s32 cameraStateIsReady(void) {
    return 1;
}

s32 cameraStateIsDone(void) {
    return 1;
}

int scriptCameraSetSlot();
int scriptCameraSetSlotById();
int scriptObjectActivate();
int scriptObjectClear();
int scriptObjectSetIndex();
int scriptObjectSetCount();
int scriptCameraSetPosition();
int scriptCameraSetAngleYZ();
int scriptCameraSetAngleXYZ();
int scriptCameraSetLength();
int scriptCameraLockX();
int scriptCameraLockY();
int scriptCameraLockZ();
int scriptCameraSetAct();
int scriptCameraSetLimit();
int scriptCameraSetPerspective();
int scriptCameraSetFront();
int sbNativeObjectSetStateByte();
int scriptCameraSetFocusA();
int scriptCameraSetFocusB();
int sbNativeCameraLoadResource();
int scriptCameraSetRotZ();
int scriptCameraConfig();

SbNativeMethod gCameraNativeTable[28] = {
    { "DefMov", scriptCameraSetSlot, { 2, 0, 0, 0 } },
    { "Mov", scriptCameraSetSlotById, { 4, 0, 0, 0 } },
    { "Start", scriptObjectActivate, { 2, 0, 0, 0 } },
    { "Exit", scriptObjectClear, { 0, 0, 0, 0 } },
    { "Line", scriptObjectSetIndex, { 1, 0, 0, 0 } },
    { "CamID", scriptObjectSetCount, { 1, 0, 0, 0 } },
    { "Pos", scriptCameraSetPosition, { 3, 0, 0, 0 } },
    { "AngYZ", scriptCameraSetAngleYZ, { 2, 0, 0, 0 } },
    { "AngXYZ", scriptCameraSetAngleXYZ, { 3, 0, 0, 0 } },
    { "Len", scriptCameraSetLength, { 1, 0, 0, 0 } },
    { "LockX", scriptCameraLockX, { 1, 0, 0, 0 } },
    { "LockY", scriptCameraLockY, { 1, 0, 0, 0 } },
    { "LockZ", scriptCameraLockZ, { 1, 0, 0, 0 } },
    { "Act", scriptCameraSetAct, { 3, 0, 0, 0 } },
    { "Limit", scriptCameraSetLimit, { 4, 0, 0, 0 } },
    { "Pers", scriptCameraSetPerspective, { 1, 0, 0, 0 } },
    { "Front", scriptCameraSetFront, { 1, 0, 0, 0 } },
    { "Mode", sbNativeObjectSetStateByte, { 1, 0, 0, 0 } },
    { "FocusA", scriptCameraSetFocusA, { 5, 0, 0, 0 } },
    { "FocusB", scriptCameraSetFocusB, { 5, 0, 0, 0 } },
    { "Chgid", sbNativeCameraLoadResource, { 1, 0, 0, 0 } },
    { "RotZ", scriptCameraSetRotZ, { 1, 0, 0, 0 } },
    { "Cfcam", scriptCameraConfig, { 0, 0, 0, 0 } },
    { "MovSignal", cameraSlotReset, { 0, 0, 0, 0 } },
    { "MovBlur", cameraStateIsReady, { 2, 0, 0, 0 } },
    { "Focus", cameraStateIsDone, { 0, 0, 0, 0 } },
    { 0, 0, { 0, 0, 0, 0 } },
    { 0, 0, { 0, 0, 0, 0 } },
};

void cameraRegisterNativeOwner(void) {
    sbNativeOwnerAdd("cam", gCameraNativeTable);
}
