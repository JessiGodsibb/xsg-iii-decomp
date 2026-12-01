#ifndef INCLUDE_OV02_TU003_H
#define INCLUDE_OV02_TU003_H

/* The record block entries and slots ov02/tu003 works on, also walked by ov02/tu078. */

#include "ov02/tu071.h"

/* Link record of a unit: its handler kind byte (+8) selects the handler. */
typedef struct BattleUnitLink {
    unsigned char unk_00[8];
    signed char battleHandlerKind;
} BattleUnitLink;

/* A source entry of the record block (fields at their original offsets). */
typedef struct RoboRecordEntry {
    BattleUnitSide *unit;               /* 0x00 */
    unsigned char unmodeled_04[0x4];
    BattleUnitLink *battleHandlerLink;  /* 0x08: read by battleUnitSetValueByKind */
    int unk_0C;                         /* 0x0C */
    unsigned char unmodeled_10[0x20];
} RoboRecordEntry;

/* A target slot of the record block. */
typedef struct RoboActorSlot {
    BattleUnitSide *unit;               /* 0x00 */
    unsigned char unmodeled_04[0xC];
    int flags;                          /* 0x10 */
    int unk_14;                         /* 0x14 */
    unsigned char unmodeled_18[0x38];
} RoboActorSlot;

void battleUnitSetValueByKind(RoboRecordEntry *entry, RoboActorSlot *slot);

#endif /* INCLUDE_OV02_TU003_H */
