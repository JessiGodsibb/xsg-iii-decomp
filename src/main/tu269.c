#include "common.h"
#include "main/xgl_2.h"

typedef int s32;

typedef float f32;

void _CurMatrixSet(Matrix4 *matrix);
void _CurSetViewScaleTrans(Vector4 *scale, Vector4 *translation);
XglCamera *xglStudioSelectGetActiveCamera(int studio_index);

void xglStudioSetActiveCameraMatrices(void) {
    XglCamera *camera;

    camera = xglStudioSelectGetActiveCamera(0);
    _CurMatrixSet(&camera->volume[0].viewMatrix);
    _CurSetViewScaleTrans(&camera->screen.screenScale, &camera->screen.screenOffset);
}

s32 _CurRotTransPersClipScreen(ScreenVector4 *screenOut, const Vector4 *point);

s32 xglProjectPointToScreen(f32 *outX, f32 *outY, const Vector4 *vertex)
{
  ScreenVector4 screenPosition;
  f32 screenX;
  f32 screenY;
  f32 offscreenCoord;

  if (_CurRotTransPersClipScreen(&screenPosition, vertex) != 0)
  {
    offscreenCoord = 0.0f;
    *outY = 0.0f;
    /* kept: the always-true block decides the store order of the clipped path */
    if (1)
    {
      *outX = offscreenCoord;
    }
    return 0;
  }
  screenX = screenPosition.x * 0.0625f + (-1792.0f);
  screenY = screenPosition.y * 0.0625f + (-1824.0f);
  *outX = screenX;
  *outY = screenY;
  return 1;
}

/* Projects a vertex with the same clip test as xglProjectPointToScreen but keeps the
 * raw GS screen units (no 1/16 scale or centre offset); both outputs are 0 when clipped.
 * Caller: scratchWindowRectsSet in tu295.c stores the result as a scratch window point. */
s32 xglProjectPointToGsScreen(f32 *outX, f32 *outY, const Vector4 *vertex) {
    ScreenVector4 screenPosition;

    if (_CurRotTransPersClipScreen(&screenPosition, vertex) != 0) {
        f32 offscreenCoord = 0.0f;
        *outY = 0.0f;
        *outX = offscreenCoord;
        return 0;
    }
    *outX = screenPosition.x;
    *outY = screenPosition.y;
    return 1;
}
