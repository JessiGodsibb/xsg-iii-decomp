/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU051_H
#define INCLUDE_MAIN_TU051_H

/* Declarations of src/main/tu051.c used by other TUs. */

typedef struct HeapOverviewRecord {
    unsigned char unk_00[0x04];
    int packetDataOffset;
    unsigned char unk_08[0x40 - 0x08];
    unsigned char packetBase[0];
} HeapOverviewRecord;

void monitorSetupRun(HeapOverviewRecord *overview);

#endif
