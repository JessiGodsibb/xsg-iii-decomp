#include "common.h"
#include "ov02/kaogura.h"
#include "ov02/exp_record.h"
#include "ov02/sb_natives_unit_037.h"
#include "ov02/robo.h"
#include "shared.h"
#include "ov02/calc.h"
#include "ov02/unit_tbl.h"

struct SbThread;

extern int bgmIndex;

int vmArgGet(struct SbThread *call, int index);
int vmKeyedEntryGet(struct SbThread *thread, int key);

/* Script command: forwards argument 1 to formActionKeysAdd. */
s32 sbNativeIndexForward(struct SbThread *call) {
    int forwardedIndex;
    forwardedIndex = vmArgGet(call, 1);
    formActionKeysAdd(forwardedIndex);
    return 1;
}

/* Form index 1 and 2 add the action keys 13 to 16 and set the mode of their battle entry slots (2 or 3); index 3 adds
 * key 2 and index 4 adds key 5. */
void formActionKeysAdd(s32 formIndex)
{
    switch (formIndex) {
    case 1:
        actionKeyAdd(13, 0x17);
        actionKeyAdd(14, 0x1A);
        actionKeyAdd(15, 0x1D);
        actionKeyAdd(16, 0x20);
        battleEntrySlot(13)->modeNumber = 2;
        battleEntrySlot(14)->modeNumber = 2;
        battleEntrySlot(15)->modeNumber = 2;
        battleEntrySlot(16)->modeNumber = 2;
        break;
    case 2:
        actionKeyAdd(13, 0x18);
        actionKeyAdd(14, 0x1B);
        actionKeyAdd(15, 0x1E);
        actionKeyAdd(16, 0x21);
        battleEntrySlot(13)->modeNumber = 3;
        battleEntrySlot(14)->modeNumber = 3;
        battleEntrySlot(15)->modeNumber = 3;
        battleEntrySlot(16)->modeNumber = 3;
        break;
    case 3:
        actionKeyAdd(2, 6);
        return;
    case 4:
        actionKeyAdd(5, 15);
    }
}

/* Script command: sets the flag number from argument 1 (1 to 4) on sound and battle slots 1 to 7; other values do
 * nothing. */
int sbNativeSlotFlagsSet(struct SbThread *call)
{
    int flagNumber;

    switch (vmArgGet(call, 1)) {
    case 1:
        flagNumber = 0x41;
        break;
    case 2:
        flagNumber = 0x42;
        break;
    case 3:
        flagNumber = 0x43;
        break;
    case 4:
        flagNumber = 0x44;
        break;
    default:
        return 1;
    }
    slotFlagSet(1, flagNumber);
    slotFlagSet(2, flagNumber);
    slotFlagSet(3, flagNumber);
    slotFlagSet(4, flagNumber);
    slotFlagSet(5, flagNumber);
    slotFlagSet(6, flagNumber);
    slotFlagSet(7, flagNumber);
    return 1;
}

/* Script command: stores argument 1 as the background music index. */
int bgmPlay(struct SbThread *call)
{
    bgmIndex = vmArgGet(call, 1);
    return 1;
}

/* Returns the background music index that bgmPlay stored. */
int bgmIndexGet(void) {
    return bgmIndex;
}

void soundSongSelect(int value);

/* Script command: passes argument 1 to soundSongSelect. */
int sbNativeValueForward(struct SbThread *call)
{
    soundSongSelect(vmArgGet(call, 1));
    return 1;
}

s32 soundSlotStartNumbered(s32 slot, s32 entry);
s32 soundSlotSetVolume(s32 slot, s32 volume, s32 mode);

/* Full volume (0x7F) on sound slot 0; the keyed entry of argument 1 starts on it. */
#define SOUND_VOLUME_FULL 0x7F

s32 sbNativeSoundSlot0Play(struct SbThread *call) {
    int entryKey;
    int soundEntry;
    entryKey = vmArgGet(call, 1);
    soundEntry = vmKeyedEntryGet(call, entryKey);
    soundSlotStartNumbered(0, soundEntry);
    soundSlotSetVolume(0, SOUND_VOLUME_FULL, 0xF);
    return 1;
}

/* Script command: starts the keyed entry of argument 1 on sound slot 1 at full volume. */
s32 sbNativeSoundSlot1Play(struct SbThread *call) {
    int entryKey;
    int soundEntry;
    entryKey = vmArgGet(call, 1);
    soundEntry = vmKeyedEntryGet(call, entryKey);
    soundSlotStartNumbered(1, soundEntry);
    soundSlotSetVolume(1, SOUND_VOLUME_FULL, 0);
    return 1;
}

s32 soundSlotStatus(s32 slot);

/* Wait step: done once the status of sound slot 1 is outside 5 to 6. */
s32 sbNativeSoundSlot1Wait(s32 unused_arg0, s32 *done) {
    if ((soundSlotStatus(1) - 5) >= 2U) {
        *done = 1;
    }
    return 1;
}

void sceneMaskSet(int value);
/* An int holding the caption name pointer: declared as const char *, runEffSet saves one more register (8 bytes). */
extern int gRunEffEntry;

/* Script command: clears the scene mask, stores the keyed entry of argument 1 in gRunEffEntry and starts it on sound
 * slot 0. */
int runEffSet(struct SbThread *call)
{
    sceneMaskSet(0);
    gRunEffEntry = vmKeyedEntryGet(call, vmArgGet(call, 1));
    soundSlotStart(0, 0, (const char **) &gRunEffEntry, 0);
    return 1;
}

s32 soundCaptionSlotsUpdate();
/* Wait step for runEffSet: done when no sound slot is busy; until then the scene mask stays set. */
s32 runEffWait(s32 unused_arg0, s32 *done) {
    soundCaptionSlotsUpdate();
    if (soundSlotsAllFree() == 0) {
        *done = 1;
    } else {
        sceneMaskSet(1);
    }
    return 1;
}

#include "main/xenoActor.h"
#include "main/xgl_2.h"

/* Script command: scales unit argument 1 on x, y and z by argument 2 percent. */
int batScale(struct SbThread *call)
{
    BattleUnit *battleUnit;
    float scale;

    battleUnit = unitTblEntryGet(vmArgGet(call, 1));
    scale = vmArgGet(call, 2) / 100.0f;
    ((Vector4Elements *)&battleUnit->motionActor->scale)->component[0] = scale;
    ((Vector4Elements *)&battleUnit->motionActor->scale)->component[1] = scale;
    ((Vector4Elements *)&battleUnit->motionActor->scale)->component[2] = scale;
    return 1;
}

/* .bss: the uninitialized data of this file, in address order. */
int bgmIndex;
