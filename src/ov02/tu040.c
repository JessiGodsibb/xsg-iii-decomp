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
#include "ov02/tu009.h"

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

FormationRecord *partyRecordTableGet(void) {
    return (FormationRecord *) partyRecordTable;
}

FormationRecord *enemyRecordTableGet(void) {
    return (FormationRecord *) enemyRecordTable;
}

/* The whole tables, copied from their defaults. The enemy copy is large enough that GCC emits a loop with an alignment test
 * (ld/sd fast path, ldl/ldr fallback). */
typedef struct PartyRecordTable {
    FormationRecord entries[PARTY_RECORD_COUNT];
} PartyRecordTable;

typedef struct EnemyRecordTable {
    FormationRecord entries[ENEMY_RECORD_COUNT];
} EnemyRecordTable;

extern PartyRecordTable gPartyRecordDefaults;

extern EnemyRecordTable gEnemyRecordDefaults;

void formationTablesInit(void) {
    *(PartyRecordTable *)partyRecordTableGet() = gPartyRecordDefaults;
    *(EnemyRecordTable *)enemyRecordTableGet() = gEnemyRecordDefaults;
}

extern s32 gFormationCandidates[];

void *memset(void *destination, int value, unsigned int count);

s32 formationPickEntry(void)
{
    FormationRecord *records;
    BlockEntry *entry;
    s32 count;
    s32 rank;
    s32 i;
    s32 j;
    s32 k;
    s32 found;
    s32 entryNumber;

    count = 0;
    records = enemyRecordTableGet();
    memset(gFormationCandidates, 0, 0x100);
    for (i = 0; i < 5; i++) {
        records[i].entryId = 0;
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
        /* An empty loop, as in the original. */
        for (i = 0; i < gSbThreadBlock.unk_04; i++) {
        }
        records[0].entryId = gSbThreadBlock.unk_00;
        return 0;
    }
    entryNumber = gFormationCandidates[rnd(count - 1)];
    entry = ov02BlockEntryGet(entryNumber);
    for (i = 0; i < 5; i++) {
        records[i].entryId = entry->ids[i];
    }
    advanceBlockGet()->blockEntryNumber = entryNumber;
    return entry->unk_05;
}

void formationPlaceRecords(FormationRecord *records, s32 side, s32 count);

void formationBuild(void)
{
    FormationRecord *records;
    s32 count;
    s32 i;

    records = partyRecordTableGet();
    count = battleRosterEntryIdCountGet(0);
    if (count < 0) {
        count = 0;
    } else {
        count = (count >= 4) ? 3 : count;
    }
    for (i = 0; i < count; i++) {
        records[i].entryId = battleRosterEntryIdGet(i, 0);
    }
    formationPlaceRecords(partyRecordTableGet(), 0, 3);
    formationPlaceRecords(enemyRecordTableGet(), 1, 5);
}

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
            s32 width = batUnitRecordGet(records[i].entryId)->percent;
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

    switch (batUnitRecordGet(entryId)->motionFlags & 0x300) {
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
