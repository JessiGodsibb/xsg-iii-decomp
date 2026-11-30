#ifndef INCLUDE_OV04_MAIN_CALLS_H
#define INCLUDE_OV04_MAIN_CALLS_H

#include "shared.h"
#include "main/tu045.h"
#include "main/tu055.h"
#include "main/control_entry.h"
#include "main/tu278.h"

struct XenoActor;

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

#endif
