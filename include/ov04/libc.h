/* header_harvest: hand-maintained (no TU of the harvest generates it; the sources include it directly). */
#ifndef INCLUDE_OV04_LIBC_H
#define INCLUDE_OV04_LIBC_H

#include "shared.h"
#include "main/runtime.h"

/* The C library functions OV04 calls. */
void exit(int status) __attribute__((noreturn));
char *strcpy(char *dest, const char *source);
float sinf(float angle);
float cosf(float angle);
float atan2f(float y, float x);
double pow(double base, double exponent);
char *strcat(char *destination, const char *source);

#endif
