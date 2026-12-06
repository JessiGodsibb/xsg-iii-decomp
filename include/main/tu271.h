#ifndef INCLUDE_MAIN_TU271_H
#define INCLUDE_MAIN_TU271_H

typedef unsigned char u8;

typedef int s32;

/* Font state: redrawFlags at +0x00, pendingCount at +0x38. */
typedef struct FontRecord {
    s32 redrawFlags;
    u8 unk_04[0x38 - 0x04];
    s32 pendingCount;
} FontRecord;

#endif /* INCLUDE_MAIN_TU271_H */
