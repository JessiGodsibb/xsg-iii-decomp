/*
 * OV02 original TU 40: 0x00a8e120..0x00a8e830 (10 functions)
 */
#include "common.h"
#include "main/tu065.h"
#include "ov02/formation_records.h"
#include "ov02/battle_turn_order.h"
#include "ov02/mons_slot.h"
#include "ov02/battle_advance.h"
#include "shared.h"
#include "main/tu176.h"
#include "main/battle_shared.h"
#include "ov02/battle_data_records.h"
#include "main/find_native_method.h"

extern SbNativeMethod bgmNativeTable[];
extern const char bgmModuleName[8];
s32 sbNativeOwnerAdd(const char *, SbNativeMethod *);

/* Registers the BGM module name and native table with sbNativeOwnerAdd, then resets the BGM state. */
void bgmInit(void) {
    sbNativeOwnerAdd(bgmModuleName, bgmNativeTable);
    bgmResetState();
}

void bgmInitEntry(void) {
    bgmInit();
}

extern f32 unitTblCachedFloat;
extern s32 bgmIndex;

/* Zeroes the cached angle float and the background music index. */
void bgmResetState(void) {
    unitTblCachedFloat = 0.0f;
    bgmIndex = 0;
}

/* Returns the party formation record table. */
FormationRecord *partyRecordTableGet(void) {
    return (FormationRecord *) partyRecordTable;
}

/* Returns the enemy formation record table. */
FormationRecord *enemyRecordTableGet(void) {
    return (FormationRecord *) enemyRecordTable;
}

/* The whole tables, copied from their defaults. The enemy copy is large enough that GCC emits a loop with an alignment test
 * (ld/sd fast path, ldl/ldr fallback). */
typedef struct PartyRecordTable {
    FormationRecord partyRecords[PARTY_RECORD_COUNT];
} PartyRecordTable;

typedef struct EnemyRecordTable {
    FormationRecord enemyRecords[ENEMY_RECORD_COUNT];
} EnemyRecordTable;

extern PartyRecordTable gPartyRecordDefaults;

extern EnemyRecordTable gEnemyRecordDefaults;

/* Copies the default party and enemy records into the two formation tables. */
void formationTablesInit(void) {
    *(PartyRecordTable *)partyRecordTableGet() = gPartyRecordDefaults;
    *(EnemyRecordTable *)enemyRecordTableGet() = gEnemyRecordDefaults;
}

/* Scan and candidate limits of formationPickEntry. */
#define BLOCK_ENTRY_ID_COUNT 5
#define BLOCK_ENTRY_SCAN_END 0x191
#define FORMATION_CANDIDATE_MAX 0x40
#define FORMATION_CANDIDATE_BYTES 0x100
/* Party slots placed by formationBuild, and the party size from which only FORMATION_PARTY_SLOTS are kept. */
#define FORMATION_PARTY_SLOTS 3

static s32 gFormationCandidates[64];

void *memset(void *destination, int value, unsigned int count);

/* Picks the formation entry of the next enemy: a block whose lead key matches gSbThreadBlock and whose unit keys are all
 * listed in gSbThreadBlock, chosen at random from the candidates. Returns the entry's unk_05, or 0 without a candidate. */
s32 formationPickEntry(void)
{
    FormationRecord *enemyRecords;
    BlockEntry *candidateBlock;
    s32 candidateCount;
    s32 rank;
    s32 i;
    s32 j;
    s32 k;
    s32 allIdsListed;
    s32 entryNumber;

    candidateCount = 0;
    enemyRecords = enemyRecordTableGet();
    memset(gFormationCandidates, 0, FORMATION_CANDIDATE_BYTES);
    for (i = 0; i < 5; i++) {
        enemyRecords[i].entryId = 0;
    }
    rank = 0;
    if ((u32) GAME_LOOP_BLOCK->activeHandle > 0x1010000) {
        rank = GAME_LOOP_BLOCK->activeHandle - 0x1010000;
    }
    for (i = 1; i < BLOCK_ENTRY_SCAN_END; i++) {
        candidateBlock = battleBlockEntryGet(i);
        allIdsListed = 1;
        if (candidateBlock->ids[0] == gSbThreadBlock.unk_00 && (candidateBlock->unk_06 == 0 || candidateBlock->unk_06 == rank)) {
            for (j = 0; j < BLOCK_ENTRY_ID_COUNT && allIdsListed; j++) {
                if (candidateBlock->ids[j] != 0) {
                    for (k = 0; k < gSbThreadBlock.unk_04; k++) {
                        if (candidateBlock->ids[j] == gSbThreadBlock.unk_08[k]) {
                            break;
                        }
                    }
                    if (k >= gSbThreadBlock.unk_04) {
                        allIdsListed = 0;
                    }
                }
            }
            if (allIdsListed && candidateCount < FORMATION_CANDIDATE_MAX) {
                gFormationCandidates[candidateCount++] = i;
            }
        }
    }
    if (candidateCount <= 0) {
        /* An empty loop, as in the original. */
        for (i = 0; i < gSbThreadBlock.unk_04; i++) {
        }
        enemyRecords[0].entryId = gSbThreadBlock.unk_00;
        return 0;
    }
    entryNumber = gFormationCandidates[rnd(candidateCount - 1)];
    candidateBlock = battleBlockEntryGet(entryNumber);
    for (i = 0; i < BLOCK_ENTRY_ID_COUNT; i++) {
        enemyRecords[i].entryId = candidateBlock->ids[i];
    }
    advanceBlockGet()->blockEntryNumber = entryNumber;
    return candidateBlock->unk_05;
}

void formationPlaceRecords(FormationRecord *sideRecords, s32 side, s32 sideCount);

/* Fills the party and enemy records from the roster, then places both sides. */
void formationBuild(void)
{
    FormationRecord *partyRecords;
    s32 rosterCount;
    s32 i;

    partyRecords = partyRecordTableGet();
    rosterCount = battleRosterEntryIdCountGet(0);
    if (rosterCount < 0) {
        rosterCount = 0;
    } else {
        rosterCount = (rosterCount >= PARTY_RECORD_COUNT) ? FORMATION_PARTY_SLOTS : rosterCount;
    }
    for (i = 0; i < rosterCount; i++) {
        partyRecords[i].entryId = battleRosterEntryIdGet(i, 0);
    }
    formationPlaceRecords(partyRecordTableGet(), 0, FORMATION_PARTY_SLOTS);
    formationPlaceRecords(enemyRecordTableGet(), 1, 5);
}

/* Places the records of one side: x steps out by the previous width and gap, the facing and z follow the side and the
 * battle start mode, and entry 0xAA gets x 0 and z -2000. side 0 is the party, 1 the enemies. */
void formationPlaceRecords(FormationRecord *sideRecords, s32 side, s32 sideCount)
{
    s32 previous;
    s32 widest;
    s32 centerOffset;
    s32 i;
    s32 gap;
    float facing;

    previous = 0;
    widest = 0;
    centerOffset = 0;
    for (i = 0; i < sideCount; i++) {
        if (sideRecords[i].entryId != 0 && sideRecords[i].entryId != 0xAA) {
            s32 width = batUnitRecordGet(sideRecords[i].entryId)->percent;
            if (previous == 0) {
                sideRecords[i].x = 0;
            } else {
                gap = formationEntryGap(sideRecords[i].entryId);
                gap += centerOffset;
                gap += width + previous;
                sideRecords[i].x = gap;
                centerOffset = gap;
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
    centerOffset /= 2;
    for (i = 0; i < sideCount; i++) {
        if (sideRecords[i].entryId != 0) {
            sideRecords[i].facing = facing;
            if (sideRecords[i].entryId != 0xAA) {
                sideRecords[i].z = widest;
                sideRecords[i].x -= centerOffset;
            } else {
                sideRecords[i].x = 0;
                sideRecords[i].z = -2000;
            }
        }
    }
}

/* Returns the gap that formationPlaceRecords adds before an entry, by the size bits (0x300) of its motion flags. */
s32 formationEntryGap(s32 entryId)
{
    s32 gap;

    switch (batUnitRecordGet(entryId)->motionFlags & 0x300) {
    case 0x100:
        gap = 0x15E;
        break;
    case 0x200:
        gap = 0x1C2;
        break;
    case 0x300:
        gap = 0x258;
        break;
    default:
        gap = 0x96;
        break;
    }
    return gap;
}

/* Native method table of the BGM module: name, function, argument count; a null name ends it. */
int VPadDisable();
int VPadEnable();
int VPadSet();
int batScale();
int batSetLight();
int battleContextTailGet();
int bgmPlay();
int cdChannelPollFlag();
int initLight();
int overlayBlockEnable();
int partsHide();
int partsShow();
int runEffSet();
int runEffWait();
int runtimeSetFog();
int sbNativeArgPairApply();
int sbNativeArgPairApplyAlt();
int sbNativeArgPairCall();
int sbNativeArgTripleCall();
int sbNativeBoostGaugeByteSet();
int sbNativeCommandUsable();
int sbNativeFindUnit();
int sbNativeFlagReset();
int sbNativeFlagSetByKey();
int sbNativeIndexForward();
int sbNativePickTarget();
int sbNativeRandom();
int sbNativeRandomFacing();
int sbNativeRecordPointsAdd();
int sbNativeSeVoicePlay();
int sbNativeSeVoiceStop();
int sbNativeSetColor();
int sbNativeSideIsOnly();
int sbNativeSlotFlagsSet();
int sbNativeSoundSlot0Play();
int sbNativeSoundSlot1Play();
int sbNativeSoundSlot1Wait();
int sbNativeSrsPrepare();
int sbNativeSrsSpawn();
int sbNativeSuspendEnter();
int sbNativeSuspendLeave();
int sbNativeUnitCommand();
int sbNativeUnitFlagTest();
int sbNativeUnitLiveNumRead();
int sbNativeUnitRefresh();
int sbNativeUnitRefreshPhase();
int sbNativeUnitReset();
int sbNativeUnitSetMode();
int sbNativeUnitSetupPhase();
int sbNativeUnitStatApply();
int sbNativeUnitStatBitsUpdate();
int sbNativeUnitStatFlagSet();
int sbNativeUnitStatRowMask();
int sbNativeUnitTryEffect();
int sbNativeUnitTryEffectQuiet();
int sbNativeValueForward();
int sbNativeVoiceBusy();
int sbNativeVoicePosition();
int sbSavedThreadSlotGet();
int seVoiceClearCurrent();

SbNativeMethod bgmNativeTable[61] = {
    { "thinkG", sbNativeUnitRefresh, 1 },
    { "thinkDmgG", sbNativeUnitReset, 1 },
    { "thinkSet", sbNativeUnitCommand, 4 },
    { "tgtGet", sbNativePickTarget, 2 },
    { "tgtBicGet", sbNativeFindUnit, 3 },
    { "tgtBicOnlyChk", sbNativeSideIsOnly, 2 },
    { "unitParaGet", sbNativeArgPairCall, 2 },
    { "unitParaSet", sbNativeArgTripleCall, 3 },
    { "tecParaGet", sbNativeArgPairApply, 2 },
    { "partyParaGet", sbNativeArgPairApplyAlt, 2 },
    { "partyParaSet", sbNativeBoostGaugeByteSet, 3 },
    { "thinkChk", sbNativeCommandUsable, 3 },
    { "statGet", sbNativeUnitStatRowMask, 2 },
    { "statSet", sbNativeUnitStatApply, 3 },
    { "statClr", sbNativeUnitStatFlagSet, 3 },
    { "boost", sbNativeUnitTryEffect, 2 },
    { "boostChk", sbNativeUnitTryEffectQuiet, 2 },
    { "boostAct", sbNativeUnitFlagTest, 1 },
    { "statBadProtect", sbNativeUnitStatBitsUpdate, 3 },
    { "spAdd", sbNativeRecordPointsAdd, 2 },
    { "rnd", sbNativeRandom, 1 },
    { "VPadEnable", VPadEnable, 0 },
    { "VPadDisable", VPadDisable, 0 },
    { "VPadSet", VPadSet, 1 },
    { "msgOn", sbNativeFlagSetByKey, 1 },
    { "msgOff", sbNativeFlagReset, 0 },
    { "msgOpen", sbNativeSeVoicePlay, 3 },
    { "msgWait", sbNativeVoiceBusy, 0 },
    { "msgClose", sbNativeSeVoiceStop, 0 },
    { "tutorial", sbSavedThreadSlotGet, 0 },
    { "showCursor", sbNativeVoicePosition, 2 },
    { "hideCursor", seVoiceClearCurrent, 0 },
    { "setFog", runtimeSetFog, 8 },
    { "initLight", initLight, 0 },
    { "setLight", batSetLight, 1 },
    { "mapAngle", sbNativeRandomFacing, 2 },
    { "mapColor", sbNativeSetColor, 3 },
    { "learnSPset", sbNativeIndexForward, 1 },
    { "learnElset", sbNativeSlotFlagsSet, 1 },
    { "mapFieldType", bgmPlay, 1 },
    { "sndMode", sbNativeValueForward, 1 },
    { "bgm", sbNativeSoundSlot0Play, 1 },
    { "adxPlay", sbNativeSoundSlot1Play, 1 },
    { "adxWait", sbNativeSoundSlot1Wait, 0 },
    { "caption", runEffSet, 1 },
    { "captionWait", runEffWait, 0 },
    { "scale", batScale, 2 },
    { "rainLoad", sbNativeSrsPrepare, 0 },
    { "rainLoadWait", cdChannelPollFlag, 0 },
    { "rain", sbNativeSrsSpawn, 0 },
    { "rainOff", overlayBlockEnable, 0 },
    { "faceSet", sbNativeUnitSetupPhase, 2 },
    { "eneSet", battleContextTailGet, 0 },
    { "partsHide", partsHide, 2 },
    { "partsShow", partsShow, 2 },
    { "cinemaOn", sbNativeSuspendEnter, 0 },
    { "cinemaOff", sbNativeSuspendLeave, 0 },
    { "motSet", sbNativeUnitSetMode, 2 },
    { "motGet", sbNativeUnitRefreshPhase, 1 },
    { "liveGet", sbNativeUnitLiveNumRead, 1 },
    { 0, 0, 0 },
};

/* Name of the BGM native owner. */
const char bgmModuleName[8] = "bat";

/* Default party formation records, copied by formationTablesInit. */
PartyRecordTable gPartyRecordDefaults = {
    {
        { 5, 0, 0, 0.0f },
        { 7, 0, 0, 0.0f },
        { 4, 0, 0, 0.0f },
        { 0, 0, 0, 0.0f },
    }
};

/* Default enemy formation records, copied by formationTablesInit. */
EnemyRecordTable gEnemyRecordDefaults = {
    {
        { 20, 0, 0, 0.0f },
        { 21, 0, 0, 0.0f },
        { 0, 0, 0, 0.0f },
        { 0, 0, 0, 0.0f },
        { 0, 0, 0, 0.0f },
        { 0, 0, 0, 0.0f },
    }
};

/* .bss: the uninitialized data of this file, in address order. */
static s32 gFormationCandidates[64];
