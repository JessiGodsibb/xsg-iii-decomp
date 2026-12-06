#include "common.h"
#include "shared.h"
#include "main/tu057.h"
#include "main/tu065.h"
#include "main/tu067.h"
#include "main/xgl_2.h"
#include "main/control_entry.h"
#include "main/pxy_profile_037.h"
#include "main/runtime.h"
#include "main/xgl_font.h"

#include "quadword.h"
#include "vu0_macro.h"

/* slotSetupMode0 arguments used under LOOP_FLAG_SLOT_SETUP. */
#define GAME_LOOP_SLOT_INDEX 0xA0
#define GAME_LOOP_SLOT_SETUP_VALUE 0x22
/* GameLoopBlock.displayFlags bit: apply the GIF state timings. */
#define GAME_LOOP_DISPLAY_FLAG_TIMINGS 1

extern const char *D_0055096C;
extern const char *D_00550970;
extern const char *D_00550974;
extern const char *D_00550978;
extern const char *D_0055097C;
extern const char *D_00550980;
extern const char *D_0055098C;
extern signed char gVsyncsPerFrame;

/* Callees of the game loop (prototypes as their owning TUs declare them, or as far as known). */
int soundWaitAndInitSlots(void);
void synopsisShow(void);
void sbNativeValueSlotReset(void);
void sbNativeValueSlotSet(int nativeStateRoutine, int repeatRequest);
void soundCueUpdate(void);
int sbNativeValueSlotRun(void);
void gameLoopStartMenuUpdate(void);
void func_001BB0B8(void);
void func_001BB348(void);
int gameRuntimeFullReset(void);
int slotSetupMode0(int slotIndex, int setupValue, int valueCount);
void pxySetTexMapDropAll(void);
void XenoActorSetShadowPlanes(float a, float b);
void pxySetHeaderScanEnabled(int mode);
void pxySetSyncMode(int mode);
void pxySetColorScale(Vector4 *color);
void pxyEnableFlag8(void);
void movieStepIfActive(void);
void cameraActorFalloffUpdate(void);
float pxyProfileEndMs(const char *name);
void XenoActorDisp(void);
XglCamera *xglStudioGetActiveCamera(void);
void VibrationEngine(void);
Vector4 *MMathCalcDirVector(Vector4 *outVector, const Vector4 *fromPoint, const Vector4 *toPoint);
Matrix4 *MMathRotateMatrixY(Matrix4 *outMatrix, Matrix4 *matrix, float angle);
Matrix4 *MMathInvertAffineMatrix(Matrix4 *outMatrix, float *inputMatrix);
void gifStateSetTimings(int first, int second, int third);
void gifStateResetTimings(void);
void func_001BF8F0(void);
void sbRunThreads(void);
void mapFlagStepAll(void);
void slotRunCallbacks(void);
void RgDispModelReleaseAll(void);
void XenoActorDoit(void);
void cameraUpdateFrame(void);
void distanceModelFrameDriver(void);
void func_001BF970(void);
void sefFrameUpdate(void);
float pxyProfileGetMsUnchecked(const char *name);

void Game(void) {
    GameLoopBlock *runtime;

    xglSleep();
    runtime = GAME_LOOP_BLOCK;
    runtime->loopFlags = 0;
    gVsyncsPerFrame = 2;
    synopsisShow();
    if (runtime->loopFlags & LOOP_FLAG_BIT26) {
        return;
    }
    sbNativeValueSlotReset();
    sbNativeValueSlotSet((int) gameRuntimeFullReset, 0);
    while (xglSleep(), sbNativeValueSlotRun()) {
        /* Reassigned each frame; the second set also keeps the pointer's base unknown to the scheduler. */
        runtime = GAME_LOOP_BLOCK;
        if (runtime->loopFlags & LOOP_FLAG_FRAME_ENABLED) {
            soundDriverUpdate();
            soundCueUpdate();
            if (runtime->loopFlags & LOOP_FLAG_SCENE_ENABLED) {
                pxyProfileClearEntries();
                gameLoopStartMenuUpdate();
                func_001BB0B8();
                func_001BB348();
            }
        }
    }
    soundWaitAndInitSlots();
}

/* Each call keeps its VU0 result in its own 16-byte stack slot, which gives the original's frame layout. */
static inline float GameLoopSin(float angle) {
    Vector4 result;

    Vu0Sin(result.x, angle);
    return result.x;
}

static inline float GameLoopCos(float angle) {
    Vector4 result;

    Vu0Cos(result.x, angle);
    return result.x;
}

void func_001BB0B8(void) {
    GameLoopBlock *runtime;
    GameLoopBlock *timings;
    XglCamera *camera;
    Vector4Elements target;
    int loopFlags;

    VibrationEngine();
    runtime = GAME_LOOP_BLOCK;
    loopFlags = runtime->loopFlags;
    /* The local and the member are mixed on purpose: using only one of the two in this test does not match. */
    if ((loopFlags & LOOP_FLAG_START_MENU_OPEN) && !(runtime->loopFlags & LOOP_FLAG_STEP_FRAME)) {
        return;
    }

    /* Aim point: the camera position plus the unit view vector built from its pitch (x) and yaw (y). */
    camera = xglStudioGetActiveCamera();
    runtime->camera = camera;
    target.component[0] = -GameLoopSin(camera->travel.rotation.y) * GameLoopCos(camera->travel.rotation.x);
    target.component[1] = GameLoopSin(camera->travel.rotation.x);
    target.component[2] = -GameLoopCos(camera->travel.rotation.y) * GameLoopCos(camera->travel.rotation.x);
    /* component[3] is never written, as in the original. */
    Vu0SefAddVectorXYZ(&target, &target, &camera->travel.position);
    MMathCalcDirVector(&runtime->viewDirection, &camera->travel.position, &target.vector);
    QuadwordCopyMatrixT0(runtime->viewMatrix, runtime->camera->volume[0].viewMatrix);
    MMathRotateMatrixY(&runtime->rotationMatrix, 0, runtime->camera->travel.rotation.y);
    MMathInvertAffineMatrix(&runtime->inverseViewMatrix, (float *) runtime->viewMatrix);
    pxySetHeaderScanEnabled(1);
    if (runtime->displayFlags & GAME_LOOP_DISPLAY_FLAG_TIMINGS) {
        gifStateSetTimings(1, 0x80, 1);
    } else {
        gifStateResetTimings();
    }
    func_001BF8F0();
    /* A second pointer taken after the draw setup: reassigning runtime instead changes the register allocation. */
    timings = GAME_LOOP_BLOCK;
    if (timings->loopFlags & LOOP_FLAG_RUN_SCRIPTS) {
        sbRunThreads();
    }
    mapFlagStepAll();
    pxyProfileBegin(D_0055096C);
    slotRunCallbacks();
    timings->aiMs = pxyProfileEndMs(D_0055096C);
    pxyProfileBegin(D_0055098C);
    RgDispModelReleaseAll();
    timings->objMs = pxyProfileEndMs(D_0055098C);
    pxyProfileBegin(D_00550974);
    XenoActorDoit();
    timings->actorMs = pxyProfileEndMs(D_00550974);
    pxyProfileBegin(D_00550970);
    cameraUpdateFrame();
    timings->cameraMs = pxyProfileEndMs(D_00550970);
    distanceModelFrameDriver();
    func_001BF970();
    pxyProfileBegin(D_0055097C);
    sefFrameUpdate();
    timings->effectMs = pxyProfileEndMs(D_0055097C);
    timings->pxyFlushMs = pxyProfileGetMsUnchecked("pxyFlush");
}

void func_001BB348(void) {
    GameLoopBlock *runtime = GAME_LOOP_BLOCK;

    int loopFlags = runtime->loopFlags;

    if (loopFlags & LOOP_FLAG_SLOT_SETUP) {
        /* slotSetupMode0 takes the address of the script parameter slots as an int. */
        slotSetupMode0(GAME_LOOP_SLOT_INDEX, GAME_LOOP_SLOT_SETUP_VALUE, (int) runtime->scriptParamSlots);
        loopFlags = runtime->loopFlags;
    }
    if (loopFlags & LOOP_FLAG_DROP_TEX_MAPS) {
        pxySetTexMapDropAll();
    }
    XenoActorSetShadowPlanes(runtime->unk_1E8, runtime->unk_1EC);
    pxySetHeaderScanEnabled(1);
    pxySetSyncMode(2);
    pxySetColorScale(&stateBlockGet()->vector850);
    pxyEnableFlag8();
    pxyProfileBegin(D_00550980);
    movieStepIfActive();
    cameraActorFalloffUpdate();
    runtime->talkMs = pxyProfileEndMs(D_00550980);
    pxyProfileBegin(D_00550978);
    XenoActorDisp();
    runtime->actorDispMs = pxyProfileEndMs(D_00550978);
}

void func_001BB418(void) {
    GameLoopBlock *runtime = GAME_LOOP_BLOCK;
    char text[32];

    if (runtime->subFlags & LOOP_SUBFLAG_SHOW_PROFILE) {
        sprintf(text, "\022\010\020actor  %4.1f", runtime->actorMs);
        xglFontDebugPrintf(8, 0x1E, text);
        sprintf(text, "\022\010\020disp   %4.1f", runtime->actorDispMs + runtime->pxyFlushMs);
        xglFontDebugPrintf(8, 0x28, text);
        sprintf(text, "\022\010\020camera %4.1f", runtime->cameraMs);
        xglFontDebugPrintf(8, 0x32, text);
        sprintf(text, "\022\010\020AI     %4.1f", runtime->aiMs);
        xglFontDebugPrintf(8, 0x3C, text);
        sprintf(text, "\022\010\020effect %4.1f", runtime->effectMs);
        xglFontDebugPrintf(8, 0x46, text);
        sprintf(text, "\022\010\020talk   %4.1f", runtime->talkMs);
        xglFontDebugPrintf(8, 0x50, text);
        sprintf(text, "\022\010\020obj    %4.1f", runtime->objMs);
        xglFontDebugPrintf(8, 0x5A, text);
    }
}

/* Profile labels of tu060.c (block D_005310A0 at +0x10 "Camera", +0x18 "ActorDoit", +0x28 "ActorDisp", +0x38 "Effect",
 * +0x40 "Talk") and the "AI" label before them, then the "Obj" label of this TU. */
extern const char D_005310A0[];
extern char D_00550968[];

const char *D_0055096C = D_00550968;
const char *D_00550970 = D_005310A0 + 0x10;
const char *D_00550974 = D_005310A0 + 0x18;
const char *D_00550978 = D_005310A0 + 0x28;
const char *D_0055097C = D_005310A0 + 0x38;
const char *D_00550980 = D_005310A0 + 0x40;
/* A profile name slot left empty; nothing reads it. */
const char *D_00550984 = 0;
char D_00550988[] = "Obj";
const char *D_0055098C = D_00550988;
