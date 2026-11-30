#ifndef INCLUDE_OV04_LIBC_H
#define INCLUDE_OV04_LIBC_H

#include "shared.h"

/* The C library functions OV04 calls. */
char *strcpy(char *dest, const char *source);
unsigned int strlen(const char *text);
float sinf(float angle);
float cosf(float angle);
float atan2f(float y, float x);
double pow(double base, double exponent);
/* Appends source to destination (the C library strcat; called by its address because GCC expands strcat). */
char *func_0030E3D0(char *destination, const char *source);


float sqrtf(float value);

void *memset(void *destination, int value, unsigned int size);

#endif
