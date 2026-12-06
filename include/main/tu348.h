/* header_harvest: hand-maintained (no TU of the harvest generates it; the sources include it directly). */
#ifndef INCLUDE_MAIN_TU348_H
#define INCLUDE_MAIN_TU348_H

#include "shared.h"

/* Undulate point vectors (defined in tu348.c). */
void undulatePointTransform(Vector4 *outVector, Vector4 *inputVector, s32 pointIndex);

#endif /* INCLUDE_MAIN_TU348_H */
