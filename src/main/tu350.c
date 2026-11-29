#include "common.h"

#include "shared.h"

/* Map probe transform record: the mode word at 0x24 and a scale at 0x28. */
typedef struct MapProbeTransform {
    u8 unmodeled_00[0x24];
    u32 modeWord;
    f32 scale;
} MapProbeTransform;

extern u8 gUndulateVectorFlags[];
f32 xglSin(f32);
f32 xglCos(f32);

typedef int s32;

#include "main/tu348.h"
#include "main/tu350.h"

void func_002A6038(Vector4 *dst, Vector4 *src, MapProbeTransform *probe, s32 flag);

/* Writes dst from src by the mode word of probe: a rotated-offset fan when bits 8-11 are set,
 * a scaled fraction for low nibbles below 4, otherwise the vector path of undulatePointTransform. */
void func_002A6038(Vector4 *dst, Vector4 *src, MapProbeTransform *probe, s32 flag) {
    u32 mode = probe->modeWord;
    s32 stepIndex;
    s32 vectorIndex;
    f32 angle;
    f32 weight;
    f32 fraction;
    f32 amplitude;
    f32 cosine;
    f32 z;
    f32 scale;

    if ((mode & 0xFFFF0000) == 0x10000) {
        if (mode & 0xF00) {
            stepIndex = ((mode >> 8) & 0xF) - 1;
            weight = 0.5f;
            if ((mode & 0xF) != 0) {
                weight = mode & 0xF;
            }
            angle = (((-stepIndex) * 45.0f) + 180.0f) * 3.1415927f / 180.0f;
            amplitude = src->w;
            amplitude = amplitude * weight;
            dst->x = src->x + xglSin(angle) * amplitude;
            cosine = xglCos(angle);
            z = src->z;
            z = z + cosine * amplitude;
            dst->y = 0;
        } else if ((mode & 0xF) < 4) {
            scale = probe->scale;
            if ((mode & 3) != 0) {
                fraction = 1.0f - (mode & 3) * scale;
            } else {
                fraction = 1.0f - scale * 0.5f;
            }
            dst->x = src->x * fraction;
            z = src->z * fraction;
            dst->y = 0;
        } else {
            vectorIndex = (mode >> 4) & 0xF;
            if (flag == 0 && (gUndulateVectorFlags[vectorIndex] & 4) == 0) {
                dst->x = src->x * probe->scale;
                z = src->z * probe->scale;
                dst->z = z;
                dst->y = 0;
                return;
            }
            undulatePointTransform(dst, dst, vectorIndex);
            return;
        }
    } else {
        dst->x = src->x * probe->scale;
        z = src->z * probe->scale;
        dst->z = z;
        dst->y = 0;
        return;
    }
    dst->z = z;
}

void mapProbeFlagOn(Vector4 *dst, Vector4 *src, MapProbeTransform *probe) {
    func_002A6038(dst, src, probe, 1);
}

void mapProbeFlagOff(Vector4 *dst, Vector4 *src, MapProbeTransform *probe) {
    func_002A6038(dst, src, probe, 0);
}
