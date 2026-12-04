/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_RUNTIME_H
#define INCLUDE_MAIN_RUNTIME_H

/* Declarations owned by main/runtime (library code kept as original-byte asm). */

/* Most callers use this form; a few TUs declare it with other argument lists. */
int sprintf(char *destination, const char *format, ...);
int printf(const char *format, ...);
unsigned int strlen(const char *text);
char *strcpy(char *destination, const char *source);
void *memset(void *destination, int value, unsigned int count);

/* Library functions identified from their code: bcopy (0x30C130), strcasecmp (0x30E2F8) and strcmp (0x30E68C). */
void bcopy(void *source, void *destination, int size);
int strcasecmp(const char *a, const char *b);
int strcmp(const char *a, const char *b);

#endif
