#ifndef INCLUDE_OV04_TU022_H
#define INCLUDE_OV04_TU022_H

#include "shared.h"
#include "main/tu054.h"
#include "main/xc_decode.h"

/* One of the four slots of xglCdReadFileTable (cdReadSlotStart / cdReadSlotsUpdate). */
typedef struct CdFileReadSlot {
    s16 state;
    u8 unmodeled_02[2];
    void *result;
    XcLoadCommand load;            /* 0x08 */
    struct CdFileRequest fileReadRecord;
} CdFileReadSlot;

extern CdFileReadSlot xglCdReadFileTable[];

void cdReadSlotsUpdate(void);
void cdReadSlotStart(s16 slotNumber, int fileNumber, void *buffer);

/* The main CD functions OV04 calls. */
int func_001B60B8(int mode);

/* The file names of the OV04 files, by file number. */
extern const char *gOv04FileNames[];
void xglCdReadFileTableClear(void);

#endif
