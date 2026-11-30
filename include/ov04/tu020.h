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

extern s16 *gTextAlignments; /* 1 right-aligned text, 2 right and up, 3 up (messageShowEntry) */

/* The files the loading screen reads, in the order of gOv04ResourcePaths: the text table, the font, the effect table,
   then a model and a texture for each board cell kind. */
#define OV04_RESOURCE_COUNT 107
#define OV04_RESOURCE_MODEL(kind) (3 + (kind) * 2)
#define OV04_RESOURCE_TEXTURE(kind) (4 + (kind) * 2)
extern void *gOv04Resources[OV04_RESOURCE_COUNT];
extern const char *gOv04ResourcePaths[OV04_RESOURCE_COUNT];

/* Functions of ov04/tu020.c that other OV04 files call. */
int messageShow(char *text, s16 kind, s16 x, s16 y, s16 actor, s16 transform, Vector4 *world,
                  Vector4 *screen, f32 scale, signed char flag, int color);
void messageSlotsReset(s16 selection);
void messageLogAdd(char *text);
void messageCloseKind(s16 kind);
int messageShowEntry(s16 entry, s16 kind, s16 x, s16 y, s16 actor, s16 transform, Vector4 *world,
                     Vector4 *screen, f32 scale, signed char flag, int color);
void ov04CallEntryRoutine(s16 entryId);
s16 messageFindKind(s16 kind);
void screenDefaultsSet(void);

void messageLogInit(void);

void soundBankLoad(int bank, s16 fileNumber, signed char loaded);
void ov04MainLoop(void);
void loadingScreenRun(void);
void boardPlayUpdate(void);
void messageTableUpdate(void);
void messageLogUpdate(void);
void messageTableClear(void);

#endif
