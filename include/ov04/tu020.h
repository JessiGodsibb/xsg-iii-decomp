#ifndef INCLUDE_OV04_TU020_H
#define INCLUDE_OV04_TU020_H

#include "shared.h"

/* The OV04 text table: entry n is the string at D_00ABCEA0 + D_00ABCE90[n]. */
extern int *D_00ABCE90;
extern unsigned char *D_00ABCEA0;

/* Functions of ov04/tu020.c that other OV04 files call. */
int func_00AA2D28(unsigned char *text, s16 kind, s16 x, s16 y, s16 actor, s16 transform, Vector4 *world,
                  Vector4 *screen, f32 scale, signed char flag, int color);
void messageSlotsReset(s16 selection);
int func_00AA3998(unsigned char *script);
void messageCloseKind(s16 kind);
int messageShowEntry(s16 entry, s16 kind, s16 x, s16 y, s16 actor, s16 transform, Vector4 *world,
                     Vector4 *screen, f32 scale, signed char flag, int color);
void ov04CallEntryRoutine(s16 entryId);
s16 messageFindKind(s16 kind);
void screenDefaultsSet(void);

void func_00AA3C68(void);

void func_00AA22F0(int bank, s16 fileNumber, signed char loaded);

#endif
