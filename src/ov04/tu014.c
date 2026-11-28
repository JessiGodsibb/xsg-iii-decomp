/*
 * OV04 original TU 14: 0x00a9d408..0x00a9dd40 (8 functions)
 */
#include "common.h"
#include "main/sound_driver.h"
#include "ov04/board.h"
#include "ov04/tu014.h"

INCLUDE_ASM("asm/nonmatchings/ov04/tu014", func_00A9D408);

extern s16 D_00AA7768[];
extern s16 D_00AA77C8[];

/* Clears the 48 halfwords of D_00AA7768 and the four 11-halfword rows of D_00AA77C8 (row stride 0x16). */
void resetHalfwordTables(void)
{
  s32 i;
  s32 row;
  s32 columnIndex;
  s16 *cell;
  s16 *row_base;

  cell = D_00AA7768;
  cell = cell + 47;
  for (i = 0; i < 48; i++)
  {
    *cell = 0;
    cell -= 1;
  }

  row = 0;
  row_base = D_00AA77C8;
  do
  {
    columnIndex = 0xA;
    cell = row_base + 10;
    do
    {
      columnIndex -= 1;

      *cell = 0;
      cell -= 1;
    }
    while (columnIndex >= 0);
    row += 1;
    row_base += 11;
  }
  while (row < 4);
}


/* Plays a sound through func_00A9D770; banks 0 and 1 stay silent while modeBits 0x200 is set. */
s32 soundPlay(s16 actorIndex, s16 bank, s32 track)
{
    if ((gScreenModeControlStorage.modeBits & 0x200) && (bank == 0 || bank == 1)) {
        return -1;
    }
    return func_00A9D770(actorIndex, bank, track);
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu014", func_00A9D770);

void actorSoundReleaseChannel(s16 actorIndex, s16 channel)
{
    MovingActorSlot *actor;
    MovingActorSlot *source;
    s32 i;
    s32 j;

    source = &gMovingActorSlots.slots[actorIndex];
    actor = gMovingActorSlots.slots;
    for (i = 0; i < 4; i++, actor++) {
        if (actor->voiceHandle == source->soundHandles[channel]) {
            actor->voiceHandle = -1;
        }
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
            if (actorIndex == i && j == channel) {
                continue;
            }
            if (gMovingActorSlots.slots[i].soundHandles[j] == source->soundHandles[channel]) {
                gMovingActorSlots.slots[i].soundHandles[j] = -1;
            }
        }
    }
}

void actorSoundReleaseHandle(s16 handle)
{
    MovingActorSlot *actor;
    s32 i;
    s32 j;

    actor = gMovingActorSlots.slots;
    for (i = 0; i < 4; i++, actor++) {
        if (actor->voiceHandle == handle) {
            actor->voiceHandle = -1;
        }
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
            if (gMovingActorSlots.slots[i].soundHandles[j] == handle) {
                gMovingActorSlots.slots[i].soundHandles[j] = -1;
            }
        }
    }
}

s32 seVoiceStartDriver(s32 voice);

void actorVoicePlay(s16 actorIndex, s16 sound)
{
    MovingActorSlot *actor;
    s32 voice;
    s32 i;
    s32 j;

    actor = &gMovingActorSlots.slots[actorIndex];
    voice = -1;
    if (gScreenModeControlStorage.modeBits & 0x200) {
        return;
    }
    if (actor->id < 0) {
        return;
    }
    switch (actor->id) {
    case 0: voice = sound + 0xBF; break;
    case 1: voice = sound + 0xCF; break;
    case 2: voice = sound + 0xDF; break;
    case 3: voice = sound + 0xEF; break;
    }
    if (D_00AA77C8[actor->id * 11 + sound] >= 2) {
        return;
    }
    D_00AA77C8[actor->id * 11 + sound]++;
    if (voice == -1) {
        return;
    }
    if (actor->voiceHandle != -1) {
        func_0018F098(actor->voiceHandle);
    }
    actor->voiceHandle = seVoiceStartDriver(voice);
    for (i = 0; i < 4; i++) {
        if (actorIndex != i && gMovingActorSlots.slots[i].voiceHandle == actor->voiceHandle) {
            gMovingActorSlots.slots[i].voiceHandle = -1;
        }
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
            if (gMovingActorSlots.slots[i].soundHandles[j] == actor->voiceHandle) {
                gMovingActorSlots.slots[i].soundHandles[j] = -1;
            }
        }
    }
}


void soundCueByKind(s16 cueGroup, s16 voiceOffset) {
    s32 voiceHandle;

    voiceHandle = -1;
    switch (cueGroup) {                                 /* irregular */
    case 0:
        voiceHandle = voiceOffset + 0xBF;
        break;
    case 1:
        voiceHandle = voiceOffset + 0xCF;
        break;
    case 2:
        voiceHandle = voiceOffset + 0xDF;
        break;
    case 3:
        voiceHandle = voiceOffset + 0xEF;
        break;
    }
    if (voiceHandle != -1) {
        seVoiceStartDriver(voiceHandle);
    }
}
