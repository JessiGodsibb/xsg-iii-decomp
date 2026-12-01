/*
 * OV02 original TU 40: 0x00a8e120..0x00a8e830 (10 functions)
 */
#include "common.h"
#include "main/tu065.h"
#include "ov02/tu040.h"
#include "ov02/tu030.h"
#include "ov02/mons_slot.h"
#include "ov02/tu000.h"
#include "shared.h"
#include "main/tu176.h"
#include "main/battle_shared.h"

extern s32 bgmNativeTable;
extern s32 bgmModuleName;
s32 sbNativeOwnerAdd(s32 *, s32 *);

void bgmInit(void) {
    sbNativeOwnerAdd(&bgmModuleName, &bgmNativeTable);
    bgmResetState();
}

void bgmInitEntry(void) {
    bgmInit();
}

extern f32 unitTblCachedFloat;
extern s32 bgmIndex;

void bgmResetState(void) {
    unitTblCachedFloat = 0.0f;
    bgmIndex = 0;
}

s32 *partyRecordTableGet(void) {
    return partyRecordTable;
}

s32 *enemyRecordTableGet(void) {
    return enemyRecordTable;
}

/* The 0x40-byte block copied into the party record table: four 0x10-byte entries. */
typedef struct PartyRecordEntry {
    int unk_00;
    int unk_04;
    int unk_08;
    int unk_0C;
} PartyRecordEntry;

typedef struct PartyRecordTable {
    PartyRecordEntry entries[4];
} PartyRecordTable;

/* The 0x60-byte block copied into the enemy record table: six 0x10-byte entries. 4-aligned like the
 * party block; the copy is large enough that GCC emits a loop with an alignment test (ld/sd fast
 * path, ldl/ldr fallback). */
typedef struct EnemyRecordEntry {
    int unk_00;
    int unk_04;
    int unk_08;
    int unk_0C;
} EnemyRecordEntry;

typedef struct EnemyRecordTable {
    EnemyRecordEntry entries[6];
} EnemyRecordTable;

extern PartyRecordTable gPartyRecordDefaults;

extern EnemyRecordTable gEnemyRecordDefaults;

void formationTablesInit(void) {
    *(PartyRecordTable *)partyRecordTableGet() = gPartyRecordDefaults;
    *(EnemyRecordTable *)enemyRecordTableGet() = gEnemyRecordDefaults;
}

typedef struct BlockEntry {
    u8 ids[5];
    s8 unk_05;
    u8 unk_06;
} BlockEntry;

extern s32 gFormationCandidates[];


BlockEntry *ov02BlockEntryGet(s32 entryNumber);

void *memset(void *, int, u32);

s32 formationPickEntry(void)
{
    EnemyRecordEntry *records;
    BlockEntry *entry;
    s32 count;
    s32 rank;
    s32 i;
    s32 j;
    s32 k;
    s32 found;
    s32 entryNumber;

    count = 0;
    records = (EnemyRecordEntry *) enemyRecordTableGet();
    memset(gFormationCandidates, 0, 0x100);
    for (i = 0; i < 5; i++) {
        records[i].unk_00 = 0;
    }
    rank = 0;
    if ((u32) GAME_LOOP_BLOCK->activeHandle > 0x1010000) {
        rank = GAME_LOOP_BLOCK->activeHandle - 0x1010000;
    }
    for (i = 1; i < 0x191; i++) {
        entry = ov02BlockEntryGet(i);
        found = 1;
        if (entry->ids[0] == gSbThreadBlock.unk_00 && (entry->unk_06 == 0 || entry->unk_06 == rank)) {
            for (j = 0; j < 5 && found; j++) {
                if (entry->ids[j] != 0) {
                    for (k = 0; k < gSbThreadBlock.unk_04; k++) {
                        if (entry->ids[j] == gSbThreadBlock.unk_08[k]) {
                            break;
                        }
                    }
                    if (k >= gSbThreadBlock.unk_04) {
                        found = 0;
                    }
                }
            }
            if (found && count < 0x40) {
                gFormationCandidates[count++] = i;
            }
        }
    }
    if (count <= 0) {
        for (i = 0; i < gSbThreadBlock.unk_04; i++) {
        }
        records[0].unk_00 = gSbThreadBlock.unk_00;
        return 0;
    }
    entryNumber = gFormationCandidates[rnd(count - 1)];
    entry = ov02BlockEntryGet(entryNumber);
    for (i = 0; i < 5; i++) {
        records[i].unk_00 = entry->ids[i];
    }
    advanceBlockGet()->blockEntryNumber = entryNumber;
    return entry->unk_05;
}

struct FormationRecord;
void formationPlaceRecords(struct FormationRecord *records, s32 side, s32 count);

void formationBuild(void)
{
    PartyRecordEntry *records;
    s32 count;
    s32 i;

    records = (PartyRecordEntry *) partyRecordTableGet();
    count = battleRosterEntryIdCountGet(0);
    if (count < 0) {
        count = 0;
    } else {
        count = (count >= 4) ? 3 : count;
    }
    for (i = 0; i < count; i++) {
        records[i].unk_00 = battleRosterEntryIdGet(i, 0);
    }
    formationPlaceRecords((struct FormationRecord *) partyRecordTableGet(), 0, 3);
    formationPlaceRecords((struct FormationRecord *) enemyRecordTableGet(), 1, 5);
}

/* One formation record (16 bytes). */
typedef struct FormationRecord {
    s32 entryId;                        /* +0x00 */
    s32 x;                              /* +0x04 */
    s32 z;                              /* +0x08 */
    float facing;                       /* +0x0C */
} FormationRecord;

typedef struct FormationEntry {
    unsigned char unmodeled_00[0x18];
    short width;                        /* +0x18 */
    unsigned short flags;               /* +0x1A */
} FormationEntry;

FormationEntry *batUnitRecordGet(s32 entryId);

void formationPlaceRecords(FormationRecord *records, s32 side, s32 count)
{
    s32 previous;
    s32 widest;
    s32 offset;
    s32 i;
    s32 gap;
    float facing;

    previous = 0;
    widest = 0;
    offset = 0;
    for (i = 0; i < count; i++) {
        if (records[i].entryId != 0 && records[i].entryId != 0xAA) {
            s32 width = batUnitRecordGet(records[i].entryId)->width;
            if (previous == 0) {
                records[i].x = 0;
            } else {
                gap = formationEntryGap(records[i].entryId);
                gap += offset;
                gap += width + previous;
                records[i].x = gap;
                offset = gap;
            }
            previous = width;
            if (widest < previous) {
                widest = previous;
            }
        }
    }
    if (side == 0) {
        facing = (battleStartModeGet() & 2) ? 0.0f : PI_F;
        widest += 250;
    } else {
        facing = (battleStartModeGet() & 1) ? PI_F : 0.0f;
        widest = -widest - 250;
    }
    offset /= 2;
    for (i = 0; i < count; i++) {
        if (records[i].entryId != 0) {
            records[i].facing = facing;
            if (records[i].entryId != 0xAA) {
                records[i].z = widest;
                records[i].x -= offset;
            } else {
                records[i].x = 0;
                records[i].z = -2000;
            }
        }
    }
}

s32 formationEntryGap(s32 entryId)
{
    s32 result;

    switch (batUnitRecordGet(entryId)->flags & 0x300) {
    case 0x100:
        result = 0x15E;
        break;
    case 0x200:
        result = 0x1C2;
        break;
    case 0x300:
        result = 0x258;
        break;
    default:
        result = 0x96;
        break;
    }
    return result;
}
