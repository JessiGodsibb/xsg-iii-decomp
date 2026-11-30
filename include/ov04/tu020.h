#ifndef INCLUDE_OV04_TU020_H
#define INCLUDE_OV04_TU020_H

#include "shared.h"

/* The OV04 text table: entry n is the string at gTextData + gTextOffsets[n]. */
extern int *gTextOffsets;
extern unsigned char *gTextData;
/* The default position of each entry; below -1022 there is none (-2048: centred). */
extern s16 *gTextDefaultX;
extern s16 *gTextDefaultY;
#define OV04_TEXT(entry) ((char *) (gTextData + gTextOffsets[entry]))

/* Functions of ov04/tu020.c that other OV04 files call. */
int func_00AA2D28(char *text, s16 kind, s16 x, s16 y, s16 actor, s16 transform, Vector4 *world,
                  Vector4 *screen, f32 scale, signed char flag, int color);
void messageSlotsReset(s16 selection);
int func_00AA3998(char *script);
void messageCloseKind(s16 kind);
int messageShowEntry(s16 entry, s16 kind, s16 x, s16 y, s16 actor, s16 transform, Vector4 *world,
                     Vector4 *screen, f32 scale, signed char flag, int color);
void ov04CallEntryRoutine(s16 entryId);
s16 messageFindKind(s16 kind);
void screenDefaultsSet(void);

void func_00AA3C68(void);

void soundBankLoad(int bank, s16 fileNumber, signed char loaded);

#endif
