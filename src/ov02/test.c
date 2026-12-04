/*
 * Original TU 97: 0x00ab6770..0x00ab78e8 (26 functions)
 */
#include "common.h"
#include "ov02/robo_battle.h"
#include "ov02/robo.h"
#include "ov02/robo_battle_table.h"
#include "ov02/battle_noop_callbacks.h"

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB6770);

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB67E0);

typedef int s32;
typedef float f32;
typedef unsigned char u8;

/* Robo unit record: the slot index at +0xE4. */
struct RoboCommandUnit {
    unsigned char unk_00[0xE4];
    int primarySlot;
};

/* Robo unit slot: three float fields at +0x24, +0x34 and +0x44. */
struct RoboUnitDisplacement {
    unsigned char unk_00[0x24];
    f32 offsetX;
    unsigned char unk_28[0xC];
    f32 offsetY;
    unsigned char unk_38[0xC];
    f32 offsetZ;
};

/* Does nothing. */
void battleHookNoop(void) {

}

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB6848);

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB6938);

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB69F0);

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB6B40);

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB6BF0);

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB6D28);

extern int gRoboStartupStage[];
int xglCdReadQueuedCount();
void poolBlockFree();
#include "main/xc_decode.h"
void runWithStateBlockOnce();
void xglSleep();

/* Loads the three robo startup files into the pool once the startup stage is 2, waits for the disc
 * reads, then frees the handles. The original frees the first handle twice and never frees the second one
 * (kept). */
void roboRunStartupRequests(void) {
    XcLoadCommand startupCommand;
    void *firstStartupHandle;
    void *thirdStartupHandle;

    if (gRoboStartupStage[0] == 2) {
        xcBlockClear(&startupCommand);
        startupCommand.key = 0x09010001;
        firstStartupHandle = xcLoadToPool(&startupCommand);
        xcBlockClear(&startupCommand);
        startupCommand.key = 0x09010002;
        xcLoadToPool(&startupCommand);
        xcBlockClear(&startupCommand);
        startupCommand.key = 0x09000004;
        thirdStartupHandle = xcLoadToPool(&startupCommand);
        while (xglCdReadQueuedCount(3) > 0) {
            xglSleep();
        }
        runWithStateBlockOnce(1);
        poolBlockFree(firstStartupHandle);
        poolBlockFree(firstStartupHandle);
        poolBlockFree(thirdStartupHandle);
    }
}

/* Starts the next battle round. */
void roboUnitListReset(void) {
    roboBattleRoundStart();
}

/* Does nothing. */
void roboSlotNoop(void) {

}

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB7210);

extern char gTestSourceFile[];
int battleActorPostResetEvents(void *unitActor);
void publishEntryRecords(void);

/* Posts the reset events and status effects of every battle unit, then publishes the entry records. */
void roboUnitsRefreshActors(void) {
    int battleUnitIndex;
    BattleActor *unitActor;

    battleAlwaysReady();
    for (battleUnitIndex = 0; battleUnitIndex < ROBO_BATTLE_UNIT_COUNT; battleUnitIndex++) {
        unitActor = roboBattleUnitGet(battleUnitIndex, gTestSourceFile, 0x59C);
        if (battleActorHasUnitHandle(unitActor) != 0) {
            battleActorPostResetEvents(unitActor);
            battleActorSpawnStatusEffects(unitActor);
        }
    }
    publishEntryRecords();
}

int func_00AA1928();

/* Clears the offsets of the primary slot of the current unit to zero. */
f32 roboCurrentUnitDisplacementClear(void) {
    struct RoboCommandUnit *currentCommandUnit;
    struct RoboUnitDisplacement *primarySlotDisplacement;
    int currentUnitId;

    currentUnitId = func_00AA1928();
    currentCommandUnit = roboBattleUnitGet(currentUnitId, gTestSourceFile, 0x5AA);
    primarySlotDisplacement = roboBattleUnitGet(currentCommandUnit->primarySlot, gTestSourceFile, 0x5AB);
    if (primarySlotDisplacement != 0) {
        primarySlotDisplacement->offsetZ = 0.0f;
        primarySlotDisplacement->offsetY = 0.0f;
        primarySlotDisplacement->offsetX = 0.0f;
    }
    return 0.0f;
}

/* Sets the offsets of the primary slot of the current unit to 30 on each axis. */
void roboCurrentUnitDisplacementSetFixed(void)
{
    struct RoboCommandUnit *currentCommandUnit;
    struct RoboUnitDisplacement *primarySlotDisplacement;
    int currentUnitId;

    currentUnitId = func_00AA1928();
    currentCommandUnit = roboBattleUnitGet(currentUnitId, gTestSourceFile, 0x5B7);
    primarySlotDisplacement = roboBattleUnitGet(currentCommandUnit->primarySlot, gTestSourceFile, 0x5B8);
    if (primarySlotDisplacement != 0)
    {
        primarySlotDisplacement->offsetZ = 30.0f;
        primarySlotDisplacement->offsetY = 30.0f;
        primarySlotDisplacement->offsetX = 30.0f;
    }
}

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB73F0);

/* The studio flag block at gStudioHoldState: sceneHoldFlag and cameraHoldFlag are toggled by the functions below. */
struct StudioHoldState {
    unsigned char unk_00[0x28];
    int sceneHoldFlag;
    int cameraHoldFlag;
};

/* The studio camera: the value at +0x04 is set to 4 when the camera hold is released. */
struct StudioCamera {
    unsigned char unk_00[0x4];
    int cameraState;
};

extern struct StudioHoldState gStudioHoldState[];
struct StudioCamera *xglStudioGetCamera2(int);

/* Toggles the camera hold; releasing it sets the camera state to 4. */
void studioToggleCameraHold(void)
{
    struct StudioHoldState *holdState;
    int isCameraHeld;

    holdState = gStudioHoldState;
    isCameraHeld = (holdState->cameraHoldFlag) == 0;
    holdState->cameraHoldFlag = isCameraHeld;
    if (isCameraHeld == 0)
    {
        xglStudioGetCamera2(0)->cameraState = 4;
    }
}

void soundSlotStop(int soundSlotNumber);

/* Stops sound slot 0. */
void studioReleaseSoundHold(void) {
    soundSlotStop(0);
}

/* Toggles the scene hold flag. */
void studioToggleSceneHold(void)
{
    struct StudioHoldState *holdState;

    holdState = gStudioHoldState;
    holdState->sceneHoldFlag = (holdState->sceneHoldFlag) == 0;
}

/* Does nothing. */
void studioUpdateNoop(void) {

}

/* Does nothing. */
void studioStepNoop(void) {

}

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB74D0);

/* Does nothing. */
void studioExitNoop(void) {

}

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB7538);

INCLUDE_ASM("asm/nonmatchings/ov02/test", func_00AB7848);
