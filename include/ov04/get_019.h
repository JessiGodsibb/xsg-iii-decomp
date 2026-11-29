#ifndef INCLUDE_OV04_GET_019_H
#define INCLUDE_OV04_GET_019_H

#include "shared.h"

/* Functions of ov04/get_019.c that other OV04 files call. */
int Get_Rnd(int minimum, int maximum);
float Get_ParaboraValue(short arcStepIndex, int arcStepCount, float arcStartValue, float arcEndValue, float height);

#endif
