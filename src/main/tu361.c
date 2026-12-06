#include "common.h"
#include "main/tu361.h"

s32 stateTailReset();

void sceneStateTailReset(void) {
    stateTailReset();
}

void auxSlotRegisterActor(struct XenoActor *actor, s32 channelMask);

void sceneStateFlush(struct XenoActor *actor, s32 channelMask) {
    auxSlotRegisterActor(actor, channelMask);
}

s32 markerSlotRegisterActor();

void sceneStateSettle(void) {
    markerSlotRegisterActor();
}

s32 drawPlaneBlockInit();
s32 drawSceneLayoutSetText();
s32 drawSetFlagA(s32);
s32 drawSetFlagB(s32);

void sceneStateSetup(char *text, s32 drawFlagB, s32 drawFlagA) {
    drawPlaneBlockInit();
    drawSetFlagA(drawFlagA);
    drawSetFlagB(drawFlagB);
    drawSceneLayoutSetText(text);
}

void sceneStateClear(void) {
    drawPlaneBlockInit();
    drawSceneLayoutSetText(0);
}

void seVoiceSlotBind(struct XenoActor *actor);

void sceneTableSettle(struct XenoActor *actor) {
    seVoiceSlotBind(actor);
}

s32 seVoiceSlotsReset();

void seVoiceEntriesReset(void) {
    seVoiceSlotsReset();
}

static s32 gVPadActor[65];

void vpadActorSet(s32 actor) {
    gVPadActor[0] = actor;
}

/* The state block at D_005C1240: only the cell enable flag and the cell are laid out here.
 * Its size is part of the object: keep it at 0xE80. */
typedef struct SceneState {
    u8 unk_0000[0xE60];
    s32 cellUpdateEnabled;          /* 0xE60 */
    u8 unk_E64[0xC];
    u8 cell[0x10];                  /* 0xE70, only its address is used */
} SceneState;

/* kept apart: the float plane position at 0xF30..0xF44 (not part of SceneState, see above). */
typedef struct ScenePlanePosition {
    u8 unk_0000[0xF30];
    float planeX;                   /* 0xF30 */
    float planeY;                   /* 0xF34 */
    u8 unk_F38[0x8];
    float planeLastX;               /* 0xF40 */
    float planeLastY;               /* 0xF44 */
} ScenePlanePosition;

#define scenePlaneView (*(ScenePlanePosition *) &D_005C1240)

struct Vec2 {
    float x;
    float y;
};

union PlanePos {
    double align;
    struct Vec2 v;
};

struct XenoActor {
    u8 unk_0000[0x20];
    float posX; /* 0x20 */
    u8 unk_24[0x4];
    float posZ; /* 0x28 */
};

/* kept apart: the field types decide the emitted order (an actor pointer and a union plane). */
typedef struct SceneStateActorView {
    u8 unk_0000[0xE60];
    struct XenoActor *cellUpdateEnabled; /* 0xE60 */
    u8 unk_E64[0xC];
    u8 cell[0x10]; /* 0xE70, only its address is used */
    u8 unk_E80[0xB0];
    union PlanePos plane; /* 0xF30 */
    u8 unk_F38[0x8];
    union PlanePos planeLast; /* 0xF40 */
} SceneStateActorView;

#define sceneCellActorView (*(SceneStateActorView *) &D_005C1240)

extern SceneState D_005C1240;
void njPlaneInit(void *plane);
void njPlaneSetMode(void *plane, s32 mode);

/* Clears the cell: the enable flag and the plane position, then re-inits the cell plane in mode 2. */
void sceneCellPlaneReset(void) {
    /* kept: one float zero local, not four literals, keeps a single zero register */
    float zeroPlaneCoord = 0.0f;

    D_005C1240.cellUpdateEnabled = 0;
    scenePlaneView.planeY = zeroPlaneCoord;
    scenePlaneView.planeX = zeroPlaneCoord;
    scenePlaneView.planeLastY = zeroPlaneCoord;
    scenePlaneView.planeLastX = zeroPlaneCoord;
    njPlaneInit(D_005C1240.cell);
    njPlaneSetMode(D_005C1240.cell, 2);
}

s32 XenoActorMulVector(struct XenoActor *actor, s32 kind, float *out, s32 flag);
void *xglStudioSelectGetActiveCamera(s32 index);
void _CurMatrixSet(void *matrix);
void _CurSetViewScaleTrans(void *scale, void *trans);
s32 _CurRotTransPersClipScreen(s32 *screen, float *vec);
void njPlaneSetOffset(void *plane, float x, float y);
s32 sineWaveValue16(void);
void njPlaneSetLevel(void *plane, float level);

/* Moves the cell plane to follow the enabled actor: projects its position to the screen,
 * snaps a move under 30 units on either axis back to the last position, and sets the level from the wave.
 * With the cell disabled it resets the cell through sceneCellPlaneReset. */
void sceneCellPlaneFollow(void) {
    float worldPos[4];
    s32 screenPos[2];
    u8 *camera;
    float targetX;
    float targetY;
    float delta;
    float planeY;

    if (D_005C1240.cellUpdateEnabled != 0) {
        XenoActorMulVector(D_005C1240.cellUpdateEnabled, 2, worldPos, 1);
        worldPos[0] = sceneCellActorView.cellUpdateEnabled->posX;
        worldPos[2] = sceneCellActorView.cellUpdateEnabled->posZ;
        camera = xglStudioSelectGetActiveCamera(0);
        _CurMatrixSet(camera + 1136);
        _CurSetViewScaleTrans(camera + 128, camera + 112);
        if (_CurRotTransPersClipScreen(screenPos, worldPos) == 0) {
            targetX = (float) (screenPos[0] / 16 - 1792);
            targetY = (float) (screenPos[1] / 16 - 1824);
            delta = targetX - sceneCellActorView.planeLast.v.x;
            sceneCellActorView.plane.v.x = targetX;
            sceneCellActorView.plane.v.y = targetY;
            if (delta < 0.0f) {
                delta = -delta;
            }
            if (delta < 30.0f) {
                sceneCellActorView.plane.v.x = sceneCellActorView.planeLast.v.x;
            }
            delta = sceneCellActorView.plane.v.y - sceneCellActorView.planeLast.v.y;
            if (delta < 0.0f) {
                delta = -delta;
            }
            if (delta < 30.0f) {
                sceneCellActorView.plane.v.y = sceneCellActorView.planeLast.v.y;
            }
            planeY = sceneCellActorView.plane.v.y;
            njPlaneSetOffset(D_005C1240.cell,
                             sceneCellActorView.plane.v.x - 30.0f, planeY - 16.0f);
            njPlaneSetLevel(D_005C1240.cell, (float) (128 - sineWaveValue16() * 2));
            sceneCellActorView.planeLast = sceneCellActorView.plane;
        }
    } else {
        sceneCellPlaneReset();
    }
}

s32 njPlaneDrawGlyph(void *, s32, s32);

void sceneCellUpdateIfEnabled(void)
{
  if (D_005C1240.cellUpdateEnabled != 0)
  {
    njPlaneDrawGlyph(D_005C1240.cell, 0x2A, 0);
  }
}

s32 D_005C21A4[2];
s32 sceneMaskBits[5];

/* .bss, autobss: the uninitialized data of this file, in address order. */
