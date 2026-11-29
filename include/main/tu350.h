#ifndef INCLUDE_MAIN_TU350_H
#define INCLUDE_MAIN_TU350_H

#include "shared.h"

/* Map probe transforms (defined in tu350.c). */
struct MapProbeTransform;

void mapProbeFlagOn(Vector4 *dst, Vector4 *src, struct MapProbeTransform *probe);
void mapProbeFlagOff(Vector4 *dst, Vector4 *src, struct MapProbeTransform *probe);

#endif /* INCLUDE_MAIN_TU350_H */
