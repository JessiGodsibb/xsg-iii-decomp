/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_TU089_H
#define INCLUDE_OV02_TU089_H

#include "shared.h"

/* ov02/tu089. */

/* The name string of the battle key, as batUnitNameGet returns it. */
char *battleKeyNameGet(int battleKey);
char *stringTableEntryGet(s32 stringIndex);
/* Starts loading the result data (the payload section handed to battleActorFinishEntry). */
void battleResultActivate(void *resultData);
int RgDispModelFindByName(const char *name);

#endif
