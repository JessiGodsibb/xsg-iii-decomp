#ifndef INCLUDE_MAIN_TU143_H
#define INCLUDE_MAIN_TU143_H

typedef int s32;

/* The six setup words of one record (unk_00 to unk_14). */
typedef struct SlotSetupParams {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
    s32 unk_0C;
    s32 unk_10;
    s32 unk_14;
} SlotSetupParams;

/* Stores one setup record (kind 1 to 12) into the slot's preset block. givenParams says which optional words
   were given; kind 1 does nothing. */
s32 slotPresetApplySetup(s32 slotNumber, s32 kind, SlotSetupParams *setupParams, SlotSetupParams *givenParams);

/* Returns the record size for each kind (4, 5, 6 or 8); 0 for an unknown kind. */
s32 slotSetupRecordSize(s32 reserved, s32 kind);

#endif /* INCLUDE_MAIN_TU143_H */
