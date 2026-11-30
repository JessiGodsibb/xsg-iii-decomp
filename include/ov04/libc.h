#ifndef INCLUDE_OV04_LIBC_H
#define INCLUDE_OV04_LIBC_H

#include "shared.h"
#include "main/runtime.h"

/* The C library functions OV04 calls. */
void func_0030C160(int status) __attribute__((noreturn));
char *strcpy(char *dest, const char *source);
float sinf(float angle);
float cosf(float angle);
float atan2f(float y, float x);
double pow(double base, double exponent);
char *strcat(char *destination, const char *source);

#endif
