#include "common.h"
#include "shared.h"
#include "main/game_over_059.h"
#include "main/tu065.h"
#include "main/tu060.h"
#include "main/runtime.h"

extern unsigned char gGameOverSourceRecord[];

extern GameOverTableEntry D_00319990[];
extern GameOverTableEntry D_00552108;   /* scratch entry returned by gameOverGetEntry */
extern s32 D_00527940[];
/* Overlay callees; no header owns them yet. */
s32 func_A86A18(s32 slot);
s32 func_A86B08(s32 slot);


void gameOverCopyRecord(void) {
    bcopy(gGameOverSourceRecord, D_0031A560, GAME_OVER_RECORD_SIZE);
}

/* Returns the value for a slot: a random-roll override, the table value, or the fallback.
   Slot 0 passes the range check and indexes [-1], as in the original. */
s32 func_001B5B78(s32 slot) {
    unsigned int index = slot - 1;
    s32 result;

    if ((unsigned int)slot > GAME_OVER_SLOT_COUNT) {
        return 0;
    }
    if ((GAME_LOOP_BLOCK->loopFlags & LOOP_FLAG_RANDOM_ROLL) && rndRollKind(slot) != 0) {
        return D_00527940[index];
    }
    if (func_A86A18(slot) != 0) {
        return D_00527940[index];
    }
    result = func_A86B08(slot);
    if (result != 0) {
        return result;
    }
    return D_0031A560[index];
}

/* Sets a slot value. Slot 0 passes the range check and writes [-1], as in the original. */
s32 func_001B5C38(unsigned int slot, s32 value) {
    unsigned int index = slot - 1;
    if (slot > GAME_OVER_SLOT_COUNT) {
        return 0;
    }
    D_0031A560[index] = value;
    return 1;
}

/* Returns the 12-byte table entry for a 1-based id; ids 1..12 return a scratch copy with the key set from func_001B5B78. */
GameOverTableEntry *gameOverGetEntry(s32 id) {
    if ((unsigned int)(id - 1) >= GAME_OVER_ENTRY_COUNT) {
        return 0;
    }
    if (id < GAME_OVER_FIRST_STATIC_ID) {
        D_00552108 = D_00319990[id - 1];
        D_00552108.key = func_001B5B78(id);
        return &D_00552108;
    }
    return &D_00319990[id - 1];
}

extern s32 gGameOverSlotTable[];

void *gameOverSlotAt(s32 slotNumber) {
    return &gGameOverSlotTable[slotNumber - 1];
}

/* Returns the 1-based id of the table entry with this key, or 0. */
s32 func_001B5D30(s32 key) {
    s32 i;

    for (i = 0; i < GAME_OVER_ENTRY_COUNT; i++) {
        if (D_00319990[i].key == key) {
            return i + 1;
        }
    }
    return 0;
}

typedef struct GameOverRecord {
    u8 unk_00[0x1A];
    u16 flags;                  /* 0x1A */
} GameOverRecord;
GameOverRecord *func_00A841D0(s32 id);
/* Tests flag 0x800 of the record with this id; 0 when there is no record. */
s32 func_001B5D70(s32 id) {
    GameOverRecord *record;

    record = func_00A841D0(id);
    if (record == 0) {
        return 0;
    }
    return (record->flags >> 11) & 1; /* bit 0x800 of the record flags */
}

void cameraActorFalloffUpdate(void);
void cameraActorFalloffReset(void);

void gameOverStepPair(void) {
    cameraActorFalloffUpdate();
    cameraActorFalloffReset();
}
