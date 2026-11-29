/*
 * OV04 original TU 22: 0x00aa4248..0x00aa4484 (3 functions)
 */
#include "common.h"
#include "main/tu054.h"
#include "main/xc_decode.h"

typedef short s16;
typedef int s32;

typedef struct CdFileReadSlot {
    s16 state;
    unsigned char unmodeled_02[2];
    void *result;
    XcLoadCommand load; /* +0x08: channel, file key, buffer */
    struct CdFileRequest fileReadRecord;
} CdFileReadSlot;

extern CdFileReadSlot xglCdReadFileTable[];
void xglCdFileRequestClear(struct CdFileRequest *fileReadRecord);

void xglCdReadFileTableClear(void) {
    CdFileReadSlot *fileReadSlot;
    s32 slotNumber;

    fileReadSlot = xglCdReadFileTable;
    for (slotNumber = 0; slotNumber < 4; slotNumber++) {
        fileReadSlot->load.channel = 0;
        fileReadSlot->load.key = 0;
        fileReadSlot->load.buffer = 0;
        fileReadSlot->load.completionCallback = 0;
        fileReadSlot->state = 0;
        fileReadSlot->result = 0;
        xglCdFileRequestClear(&fileReadSlot->fileReadRecord);
        fileReadSlot++;
    }
}

void *xglCdReadRecordAllocate(struct CdFileRequest *record);
s32 func_001B60B8(s32 mode);

void cdReadSlotsUpdate(void)
{
    s32 i;
    s32 j;
    CdFileReadSlot *slot;

    for (i = 0; i < 4; i++) {
        slot = &xglCdReadFileTable[i];
        switch (slot->state) {
        case 0:
        case 3:
        case 4:
            break;
        case 1:
            for (j = 0; j < 4; j++) {
                if (xglCdReadFileTable[j].state == 2) {
                    break;
                }
            }
            if (j == 4) {
                if (i != 2) {
                    /* The original checks the buffer field address for null. */
                    if (&slot->load.buffer == 0) {
                        slot->result = (void *) func_001B7190(&slot->load);
                    } else {
                        func_001B70F0(&slot->load);
                        slot->result = slot->load.buffer;
                    }
                } else {
                    slot->result = xglCdReadRecordAllocate(&slot->fileReadRecord);
                }
                slot->state = 2;
            }
            break;
        case 2:
            if (func_001B60B8(0) == 0) {
                slot->state = 3;
            }
            break;
        }
    }
}

extern const char *D_00AA9258[];

void cdReadSlotStart(s16 slotNumber, s32 fileNumber, void *buffer)
{
    CdFileReadSlot *slot;

    slot = &xglCdReadFileTable[slotNumber];
    if (slotNumber != 2) {
        slot->load.key = fileNumber;
        slot->load.buffer = buffer;
        slot->load.channel = 0;
        slot->load.completionCallback = 0;
    } else {
        xglCdFileRequestClear(&slot->fileReadRecord);
        slot->fileReadRecord.path = D_00AA9258[fileNumber];
    }
    slot->result = 0;
    slot->state = 1;
}
