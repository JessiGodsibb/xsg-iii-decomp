#ifndef INCLUDE_OV04_MAIN_CALLS_H
#define INCLUDE_OV04_MAIN_CALLS_H

#include "shared.h"
#include "main/tu045.h"
#include "main/tu055.h"
#include "main/control_entry.h"
#include "main/tu278.h"
#include "main/xgl_2.h"
#include "main/xgl_render.h"

struct XenoActor;

extern XglRenderStateBlock D_004C8390;

Vector4 *MMathNormalizeVector2(Vector4 *outVector, const Vector4 *inputVector);

int seVoiceStartDriver(int voice);
void XenoActorRelease(struct XenoActor *actor);
/* Finds the payload of a loaded resource file; *payload points at its header. */
int xcLocatePayload(void *payload, void *source);
void XenoActorResetSolverBodies(struct XenoActor *actor);
void gsFlagBlockASet(int enabled);
void gsFlagBlockBSet(int enabled);

void pxySetColorScale(Vector4 *color);
void xglMatrixStackUnit(void);
void xglMatrixStackTrans(const Vector4 *vector);
void xglMatrixStackRotZ(float angle);
void xglMatrixStackRotY(float angle);
void xglMatrixStackRotX(float angle);
void xglMatrixStackScale(const Vector4 *vector);
void xglMatrixStackSave(float matrix[4][4]);
void nmlModelSetStoredFlag(XglLightSet *storedFlag);
void nmlModelSetStencil(int stencil);
void nmlModelSetTransparency(float transparency);
void nmlModelSetZwrite(int zwrite);
void nmlModelSetDrawMatrix(Matrix4 matrix);
void nmlModelSetTexture(TxyBlock *block);
void pxySetAnimTime(float time);
int pxySubmitModel(PxyModelHeader *modelHeader);

void stepStateSetSecondaryScale(TextStep *textStep, f32 secondaryScale);

struct XenoActor *func_0028D670(void);
int XenoActorRebuildBuffers(struct XenoActor *actor);
void XenoActorSetChannelValue(struct XenoActor *actor, float channelValue);
void XenoActorSetMode(struct XenoActor *actor, int motionSlot);
void XenoActorPushMatrix(struct XenoActor *actor);

int xglCdGetFileSize(const char *path);
/* The C library memmove by its use (overlapping copy in boardLoadStageFile; not sure). */
void *func_0030CFA4(void *destination, const void *source, unsigned int size);

/* Not named in main yet. By their use: sceRemove, sceOpen and sceWrite (not sure). */
int func_002EA7B0(const char *path);
int func_002E9518(const char *path, int flags, int mode);
int func_002E9DD0(int descriptor, const void *data, unsigned int size);
int sceClose(int descriptor);

float func_00303DF0(float value);

float I2F(int integer);
float xglSin(float angle);
float xglCos(float angle);
void cameraSetLookAt(const Vector4 *lookAtPos);
void cameraComputeAngles(Vector4 *fromPos);
void gsFadeBandDrawA(void);
void gsFadeOverlayDrawB(void);
void xglRenderClearFrame(void);
void xglFontQueueTextureBind(void *fontBuffer);
void fontQueueDepthTest(int depthTest);
void fontQueueColorState(int mask);
void xglFontSetColorIndex(int index);
void xglFontSetColorScale(int scale);
int xglFontGetColorIndex(void);
void xglDirectQueueSubmitRef(void);
void xglDirectQueueDefer(int sendFlag, int key);
XglCamera *xglStudioSelectGetActiveCamera(int studio_index);
void movieSetFlagByte(const char *name, const char *file, int value);
void blendStateResetMode(TextStep *step, s32 mode);
s32 xglCdReadQueueClear(void);
s32 func_001B64D8(s32, s32);
void func_001B6BD8(void);
void xglPadSetRepeat(int port, int mask, int delay, int interval);
void xglPacketInitDoubleBuffer(u32 packetBase, u32 packetHalfSize, float reservePercent);
unsigned char *XenoActorPoolInitDefault(void);
void tiGlobalCollClearHandle(void);
void xglCullingMapClear(void);
void xglRenderIoBegin(void);
void xglRenderClearDepth(void);
void xglRenderDispEnvFlagSet(void);
void xglRenderGlobalFadeReset(void);
void xglRenderLockClear(void);
void xglStudioReset(void);
void xglStudioMainCameraInit(void);
unsigned short xglFontGetFlags(void);
void xglCameraInit(XglCamera *camera);
void xglCameraMove(XglCamera *camera);
void xglCameraSetPadPort(XglCamera *camera, int port);
void setCurrentStudio(int studio);
void movieBegin(void);
void movieShutdown(void);
void movieStepIfActive(void);
void gsFlagBlockAClear(void);
void gsFlagBlockBClear(void);
u8 stateExchangeOn(void);
u8 stateExchangeOff(void);
void pxyEnableFlag8(void);
s32 soundMasterVolumeSet(s32 volume);
void soundWorkSource(s32 soundSlot, s32 packetData, s32 packetSize);
void func_0018FAC8(int value);
u32 func_0018F7E8(u32 count);
void func_002911C0(void);
void func_002912B0(void);
void Vibration_Stop(void);
void cameraSyncMove(void);
void xglFontSetFlags(int fontFlags);
void cameraActiveIndexSet(s32 activeIndex);
int xglCdServiceIfPending(void);
void func_0018E940(int id, void *bankAddress);
int func_0018EBE8(int id);
void stepStateSetRectFixed(TextStep *textStep, f32 left, f32 top, f32 right, f32 bottom);
void textStepSetPosition(void *textStep, Vector4 *position);
void textStepUpdateFrame(void *textStep);
void textStepInitDefaults(TextStep *step);
void blendStateSetModeFlag(TextStep *step, int flag);
void stepStateSetup(TextStep *step, char *text, int mode);
void stepStateSetBaseScale(TextStep *step, f32 scale);
void textStepGetScaledOffset(f32 *width, f32 *height, TextStep *step);
void stepStateSetFirstTag(TextStep *step, int tag);

#endif
