/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_TU063_H
#define INCLUDE_OV02_TU063_H

/* The key interpolation record of ov02/tu063 (BattleActor.vectorRows). */

#include "shared.h"

/* 0x30 bytes, cleared whole by vectorRowsZero. */
typedef struct VectorRows {
    Vector4 current;                    /* +0x00: starts as a copy of the initial vector */
    void *keys;                         /* +0x10 */
    int keyCount;                       /* +0x14 */
    int unk_18;
    float scale;                        /* +0x1C */
    int unk_20;
    unsigned char unk_24[0x30 - 0x24];
} VectorRows;

void vectorRowsZero(VectorRows *rows);
void vectorRowsInit(VectorRows *rows, void *keys, int keyCount, const Vector4 *initial, float scale);

#endif
