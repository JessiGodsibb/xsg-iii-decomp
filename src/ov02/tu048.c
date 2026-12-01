/*
 * OV02 original TU 48: 0x00a92c88..0x00a936b8 (28 functions)
 */
#include "common.h"
#include "main/xc_decode.h"
#include "main/tu176.h"
#include "ov02/tu014.h"
#include "ov02/mons_slot.h"
#include "ov02/tu048.h"
#include "ov02/tu003.h"
#include "ov02/tu060.h"

/* 8-byte sound table record: the id is the only word this TU reads. */
typedef struct SoundSlotEntry {
    s32 id;                             /* +0x00 */
    s32 value;                          /* +0x04 */
} SoundSlotEntry;

/* One 8-byte slot record of the driver state: the id and the handle of the running slot. */
typedef struct SoundBankSlot {
    s32 id;                             /* +0x00 */
    void *bank;                         /* +0x04: the loaded bank, null when the slot is free */
} SoundBankSlot;

/* Sound driver state block (0x40 bytes), cleared by soundSlotSystemInit. */
typedef struct SoundDriverState {
    SoundBankSlot slots[8];           /* +0x00 */
} SoundDriverState;

/* The sound slot halfword of a unit pool entry at +0xDA (past what tu060.h claims). */
typedef struct UnitPoolSoundSlot {
    unsigned char unmodeled_00[0xDA];
    short soundSlot;                    /* +0xDA */
} UnitPoolSoundSlot;
#define unitPoolSoundSlot(unit) (((UnitPoolSoundSlot *) (unit)->lookupKeyRecord)->soundSlot)

/* Sound request record read by unitSoundStartRecord. */
typedef struct SoundRequest {
    unsigned char unmodeled_00[7];
    unsigned char playMode;             /* +0x07 */
    unsigned char unmodeled_08[0x14];
    signed char number;                 /* +0x1C */
} SoundRequest;

extern s32 gSoundSlotHandles[8];
extern SoundDriverState gSoundDriverState;
extern s32 gCurrentSoundSlot;
extern s32 D_00AC340C;
extern SoundSlotEntry gSoundCurrentSlots[];
extern SoundSlotEntry gSoundHandleSlots[];
extern SoundSlotEntry gSoundVoiceSlots[];
extern s32 gCurrentSoundId;
extern s32 gSoundAlternateToggle;
int func_0018EC68(s32 soundId);

void soundSlotTableClear(void) {
    extern void *memset(void *, int, unsigned int);
    memset(&gSoundSlotHandles, 0, 0x20);
}

void func_0018FAC8(int value);
void soundSlotSystemReset(void)
{
    s32 i;

    for (i = 3; i < 8; i++) {
        gSoundSlotHandles[i] = 0;
    }
    for (i = 0; i < 3; i++) {
        if (gSoundSlotHandles[i] != battleRosterEntryIdGet(i, battleCurrentRosterIndexGet())) {
            gSoundSlotHandles[i] = 0;
        }
    }
    soundSlotSystemInit();
    func_0018FAC8(1);
}

s32 soundSlotClaim(s32 key, void *bank) {
    s32 start;
    s32 end;
    s32 i;

    if (key < 0x12) {
        start = 0;
        end = 2;
    } else {
        start = 3;
        end = 5;
    }
    for (i = start; i <= end; i++) {
        if (gSoundSlotHandles[i] == key) {
            return i;
        }
    }
    for (i = start; i <= end; i++) {
        if (gSoundSlotHandles[i] == 0) {
            gSoundSlotHandles[i] = key;
            gSoundDriverState.slots[i].id = gSoundHandleSlots[i].id;
            gSoundDriverState.slots[i].bank = bank;
            return i;
        }
    }
    return -1;
}

void soundSlotHandleClear(s32 soundSlot) {
    if ((soundSlot != -1) && (soundSlot < 8)) {
        gSoundSlotHandles[soundSlot] = 0;
    }
}

void soundSlotStop(s32 index);
void soundSlotSetDriverParam(s32 index, s32 value);
void soundDriverSetEnable(s32 unusedArg, s32 flag);

void soundSlotSystemInit(void) {
    extern void *memset(void *, int, unsigned int);
    memset(&gSoundDriverState, 0, 0x40);
    gCurrentSoundSlot = 0;
    D_00AC340C = 0;
    soundSlotStop(1);
    soundSlotVoiceStop(6, 1);
    soundDriverSetEnable(0, 0);
    soundSlotSetDriverParam(1, 1);
}

void func_0018E940(int id, void *bankAddress);

s32 soundSlotLoadNext(void) {
    s32 found;
    void *bank;

    found = 0;
    if (gCurrentSoundSlot < 8) {
        do {
            bank = gSoundDriverState.slots[gCurrentSoundSlot].bank;
            if (bank != 0) {
                func_0018E940(gSoundDriverState.slots[gCurrentSoundSlot].id, bank);
                gCurrentSoundSlot++;
                found = 1;
                break;
            }
            gCurrentSoundSlot++;
        } while (gCurrentSoundSlot < 8);
    }
    if (found == 0) {
        soundSlotSetDriverParam(1, 0);
        soundDriverSetEnable(0, 1);
        return 1;
    }
    return 0;
}

s32 func_0018EBE8();

s32 soundSlotCurrentIdle(void) {
    return func_0018EBE8(gSoundCurrentSlots[gCurrentSoundSlot].id) == 0;
}

s32 soundSlotLoadUpdate(void) {
    s32 ready = 0;

    switch (D_00AC340C) {
    case 0:
        if (soundSlotLoadNext() != 0) {
            D_00AC340C = 2;
        } else {
            D_00AC340C = 1;
        }
        break;
    case 1:
        if (soundSlotCurrentIdle() != 0) {
            D_00AC340C = 0;
        }
        break;
    case 2:
        ready = 1;
        break;
    }

    return ready;
}

void unitSoundSlotAssign(BattleUnit *battleUnit, s32 soundKind) {
    s32 soundSlot;

    soundSlot = soundSlotClaim(battleUnit->lookupKeyRecord->lookupKey, (void *) soundKind);
    if (soundSlot != -1) {
        unitPoolSoundSlot(battleUnit) = soundSlot;
    }
}

void unitSoundSlotRelease(BattleUnit *battleUnit) {
    s32 soundSlot;

    soundSlot = unitPoolSoundSlot(battleUnit);
    func_0018EC68(gSoundHandleSlots[soundSlot].id);
    soundSlotHandleClear(soundSlot);
}

void soundSlotStateSet(void *currentValue) {
    SoundDriverState *driverState = &gSoundDriverState;

    driverState->slots[6].id = gCurrentSoundId;
    driverState->slots[6].bank = currentValue;
}

void soundSlotReleaseCurrent(void) {
    soundSlotVoiceStop(6, 1);
    func_0018EC68(gCurrentSoundId);
}

void soundSlotLoadEvent(void *bank) {
    gSoundDriverState.slots[7].id = gSoundHandleSlots[7].id;
    gSoundDriverState.slots[7].bank = bank;
    gSoundSlotHandles[7] = 1;
}

void soundSlotStopEvent(void) {
    s32 *base;
    s32 *slot;

    base = gSoundSlotHandles;
    slot = base + 7;
    if (*slot != 0) {
        soundSlotVoiceStop(7, 1);
        func_0018EC68(gSoundHandleSlots[7].id);
        *slot = 0;
    }
}

void seVoiceStartDefault();

void seVoiceStartDefaultCall(void) {
    seVoiceStartDefault();
}

s32 seVoiceStartDriver(s32 handle);

void soundSlotVoiceStart(s32 soundSlot, s32 idOffset) {
    if (soundSlot != -1) {
        if (soundSlot < 8) {
            seVoiceStartDriver(gSoundVoiceSlots[soundSlot].id + idOffset - 1);
        }
    }
}

/* As in main/sound_driver.h; this unit calls seVoiceStartDefault without its argument, so it cannot
 * include the header. */
void func_0018F098(int id);

void soundSlotVoiceStop(s32 soundSlot, s32 idOffset) {
    if (soundSlot != -1) {
        if (soundSlot < 8) {
            func_0018F098(gSoundVoiceSlots[soundSlot].id + idOffset - 1);
        }
    }
}

void unitSoundSlotStart(BattleUnit *battleUnit, s32 number) {
    u32 numberIndex;

    numberIndex = number - 1;
    if (numberIndex < 0x11U) {
        soundSlotVoiceStart(unitPoolSoundSlot(battleUnit), number);
    }
}

void unitSoundStartRecord(BattleUnit *battleUnit, SoundRequest *soundRequest) {
    s32 playMode;

    playMode = soundRequest->playMode;
    if (playMode < 2U) {
        unitSoundSlotStart(battleUnit, soundRequest->number);
        return;
    }
    soundSlotVoiceStart(6, 1);
}

void soundSlotStartIfFlag(void) {
    if (gSoundSlotHandles[7] != 0) {
        soundSlotVoiceStart(7, 1);
    }
}

void soundSlotStartNumbered(s32 index, s32 number);

void soundSlotStartPrimary(s32 soundId) {
    soundSlotStartNumbered(1, soundId);
}

s32 soundSlotStatus(s32 slot);

s32 soundSlotPrimaryActive(void) {
    u32 primarySlotStatus;

    primarySlotStatus = soundSlotStatus(1) - 1;
    return primarySlotStatus < 4U;
}

extern char *gSoundNamePrefix;
extern char *gSoundNameKeyTable[];
extern char *gSoundNameKindTable[];
extern char D_00AB8C48[];
extern char D_00AB8C50[];
extern char gSoundNameSuffixCommon[];
extern char gSoundNameSuffixHighRoll[];
extern char gSoundNameBuffer[];
char *strcpy(char *dst, const char *src);
char *func_0030E3D0(char *dst, const char *src);
int unitIsAtQuarter(BattleUnit *unit);
char *unitSoundNameGet(BattleUnit *battleUnit, int soundKind)
{
    char *suffix;
    short key;
    int roll;
    u32 zeroBasedKey;
    u32 zeroBasedKind;

    key = battleUnit->lookupKeyRecord->lookupKey;
    zeroBasedKey = key - 1;
    if (zeroBasedKey >= 10) {
        return 0;
    }
    zeroBasedKind = soundKind - 1;
    if (zeroBasedKind >= 14) {
        return 0;
    }
    strcpy(gSoundNameBuffer, gSoundNamePrefix);
    func_0030E3D0(gSoundNameBuffer, gSoundNameKeyTable[key]);
    if (key == 5) {
        if (func_00A86AC0() != 0) {
            suffix = D_00AB8C48;
        } else {
            suffix = D_00AB8C50;
        }
        func_0030E3D0(gSoundNameBuffer, suffix);
    }
    func_0030E3D0(gSoundNameBuffer, gSoundNameSuffixCommon);
    func_0030E3D0(gSoundNameBuffer, gSoundNameKindTable[soundKind]);
    if (soundKind == 1) {
        roll = rnd(100);
        if (roll >= 81) {
            suffix = gSoundNameSuffixHighRoll;
        } else if (roll >= 51) {
            suffix = D_00AB8C48;
        } else {
            suffix = D_00AB8C50;
        }
        func_0030E3D0(gSoundNameBuffer, suffix);
    } else if (soundKind == 2) {
        if (unitIsAtQuarter(battleUnit) != 0) {
            suffix = D_00AB8C48;
        } else {
            suffix = D_00AB8C50;
        }
        func_0030E3D0(gSoundNameBuffer, suffix);
    }
    return gSoundNameBuffer;
}

void unitSoundPlay(BattleUnit *battleUnit, s32 soundKind) {
    char *text;

    text = unitSoundNameGet(battleUnit, soundKind);
    if (text != 0) {
        soundSlotStartPrimary((s32) text);
    }
}

void unitSoundPlay(BattleUnit *battleUnit, s32 soundKind);
s32 unitTblGet(s32 side, BattleUnit ***table);

void unitSoundPlayRandom(s32 soundKind)
{
    s32 sideUnitCount;
    s32 *sideUnitCountPtr;
    BattleUnit **sideUnits;
    BattleUnit *pickedUnit;

    sideUnitCount = unitTblGet(0, &sideUnits);
    do
    {
        do
        {
            pickedUnit = sideUnits[rnd((*(sideUnitCountPtr = &sideUnitCount)) - 1)];
        }
        while (pickedUnit == 0);
    }
    while (pickedUnit->targetingFlags & 0x8000);
    unitSoundPlay(pickedUnit, soundKind);
}

void soundToggleReset(void) {
    gSoundAlternateToggle = 0;
}

s32 soundSlotAlternateStart(void) {
    s32 nextToggle;

    soundSlotVoiceStart(6, gSoundAlternateToggle + 2);
    nextToggle = (gSoundAlternateToggle + 1) & 1;
    gSoundAlternateToggle = nextToggle;
    return nextToggle;
}

extern char gUnitSoundName[];

void unitSoundPlayNamed(BattleUnit *battleUnit, CombatCommand *param) {
    s32 kind;
    s32 value;

    kind = param->values[3];
    if (kind != 0) {
        value = kind;
        if (battleUnit->lookupKeyRecord->lookupKey == 5) {
            value = (func_00A86AC0() != 0) ? (value + 3) : value;
        }
        value += 0x5200000;
        strcpy(gUnitSoundName, gSoundNamePrefix);
        func_0030E3D0(gUnitSoundName, func_001B6DA0(value));
        soundSlotStartPrimary((s32) gUnitSoundName);
    }
}
