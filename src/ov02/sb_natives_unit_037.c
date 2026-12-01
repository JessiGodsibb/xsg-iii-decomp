#include "common.h"
#include "ov02/tu065.h"
#include "ov02/tu017.h"
#include "ov02/sb_natives_unit_037.h"
#include "ov02/tu071.h"
#include "shared.h"

struct SbThread;

extern int bgmIndex;

typedef int s32;
int vmArgGet(struct SbThread *call, int index);

s32 sbNativeIndexForward(struct SbThread *call) {
    int forwardedIndex;
    forwardedIndex = vmArgGet(call, 1);
    formActionKeysAdd(forwardedIndex);
    return 1;
}

BattleStats *battleEntrySlot(int slot);

void formActionKeysAdd(s32 index)
{
    switch (index) {
    case 1:
        ov02ActionKeyAdd(13, 0x17);
        ov02ActionKeyAdd(14, 0x1A);
        ov02ActionKeyAdd(15, 0x1D);
        ov02ActionKeyAdd(16, 0x20);
        battleEntrySlot(13)->modeNumber = 2;
        battleEntrySlot(14)->modeNumber = 2;
        battleEntrySlot(15)->modeNumber = 2;
        battleEntrySlot(16)->modeNumber = 2;
        break;
    case 2:
        ov02ActionKeyAdd(13, 0x18);
        ov02ActionKeyAdd(14, 0x1B);
        ov02ActionKeyAdd(15, 0x1E);
        ov02ActionKeyAdd(16, 0x21);
        battleEntrySlot(13)->modeNumber = 3;
        battleEntrySlot(14)->modeNumber = 3;
        battleEntrySlot(15)->modeNumber = 3;
        battleEntrySlot(16)->modeNumber = 3;
        break;
    case 3:
        ov02ActionKeyAdd(2, 6);
        return;
    case 4:
        ov02ActionKeyAdd(5, 15);
    }
}

int sbNativeSlotFlagsSet(struct SbThread *call)
{
    int entry;

    switch (vmArgGet(call, 1)) {
    case 1:
        entry = 0x41;
        break;
    case 2:
        entry = 0x42;
        break;
    case 3:
        entry = 0x43;
        break;
    case 4:
        entry = 0x44;
        break;
    default:
        return 1;
    }
    ov02SlotFlagSet(1, entry);
    ov02SlotFlagSet(2, entry);
    ov02SlotFlagSet(3, entry);
    ov02SlotFlagSet(4, entry);
    ov02SlotFlagSet(5, entry);
    ov02SlotFlagSet(6, entry);
    ov02SlotFlagSet(7, entry);
    return 1;
}

int vmArgGet(struct SbThread *thread, int argIndex);

int bgmPlay(struct SbThread *call)
{
    bgmIndex = vmArgGet(call, 1);
    return 1;
}

/* Returns the background music index that bgmPlay stored. */
int bgmIndexGet(void) {
    return bgmIndex;
}

void func_0018FAC8(int value);

int sbNativeValueForward(struct SbThread *call)
{
    func_0018FAC8(vmArgGet(call, 1));
    return 1;
}

s32 soundSlotStartNumbered(s32 slot, s32 entry);
s32 soundSlotSetVolume(s32 slot, s32 volume, s32 mode);

s32 sbNativeSoundSlot0Play(struct SbThread *call) {
    int entryKey;
    int soundEntry;
    entryKey = vmArgGet(call, 1);
    soundEntry = vmKeyedEntryGet(call, entryKey);
    soundSlotStartNumbered(0, soundEntry);
    soundSlotSetVolume(0, 0x7F, 0xF);
    return 1;
}

s32 sbNativeSoundSlot1Play(struct SbThread *call) {
    int entryKey;
    int soundEntry;
    entryKey = vmArgGet(call, 1);
    soundEntry = vmKeyedEntryGet(call, entryKey);
    soundSlotStartNumbered(1, soundEntry);
    soundSlotSetVolume(1, 0x7F, 0);
    return 1;
}

s32 soundSlotStatus(s32 slot);

s32 sbNativeSoundSlot1Wait(s32 unused_arg0, s32 *done) {
    if ((soundSlotStatus(1) - 5) >= 2U) {
        *done = 1;
    }
    return 1;
}

void sceneMaskSet(int value);
int vmKeyedEntryGet(struct SbThread *thread, int value);
void func_00A9DFB0(int a, int b, int *c, int d);
extern int gRunEffEntry;

int runEffSet(struct SbThread *call)
{
    sceneMaskSet(0);
    gRunEffEntry = vmKeyedEntryGet(call, vmArgGet(call, 1));
    func_00A9DFB0(0, 0, &gRunEffEntry, 0);
    return 1;
}

s32 func_00A9DA28();
s32 runEffWait(s32 unused_arg0, s32 *done) {
    func_00A9DA28();
    if (soundSlotsAllFree() == 0) {
        *done = 1;
    } else {
        sceneMaskSet(1);
    }
    return 1;
}

#include "main/xenoActor.h"
#include "main/xgl_2.h"

struct BattleUnitPartial {
    unsigned char unmodeled_00[0x2b4];
    struct XenoActor *actor;
};

struct BattleUnitPartial *unitTblEntryGet(int index);

int batScale(struct SbThread *call)
{
    struct BattleUnitPartial *battleUnit;
    float scale;

    battleUnit = unitTblEntryGet(vmArgGet(call, 1));
    scale = vmArgGet(call, 2) / 100.0f;
    ((Vector4Elements *)&battleUnit->actor->scale)->component[0] = scale;
    ((Vector4Elements *)&battleUnit->actor->scale)->component[1] = scale;
    ((Vector4Elements *)&battleUnit->actor->scale)->component[2] = scale;
    return 1;
}
