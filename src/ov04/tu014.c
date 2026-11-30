/*
 * OV04 original TU 14: 0x00a9d408..0x00a9dd40 (8 functions)
 */
#include "common.h"
#include "main/sound_driver.h"
#include "ov04/board.h"
#include "ov04/tu014.h"
#include "ov04/main_calls.h"
#include "main/tu060.h"
#include "ov04/tu013.h"
#include "ov04/tu020.h"

/* When all ten stages of a group are cleared, marks its movie as seen and gives its reward (not sure what it is). */
void stageGroupClearReward(s16 stage)
{
    s32 group = stage / 10;
    s16 first;

    if (group >= 6 || !(gScreenModeControlStorage.modeBits & 0x400000)) {
        return;
    }
    first = stage / 10 * 10;
    if (indexBitRangeAllSet(first, first + 9) != 0) {
        switch (group) {
        case 0:
            movieSetFlagByte(OV04_TEXT(0x370), OV04_TEXT(0x36A), 1);
            func_001B8D08(0, 0x25, Get_Rnd_001B8CD0(0, 0x25) + 1);
            func_001B8D08(8, 6, 1);
            break;
        case 1:
            movieSetFlagByte(OV04_TEXT(0x371), OV04_TEXT(0x36B), 1);
            func_001B8D08(0, 0x26, Get_Rnd_001B8CD0(0, 0x26) + 1);
            break;
        case 2:
            movieSetFlagByte(OV04_TEXT(0x372), OV04_TEXT(0x36C), 1);
            func_001B8D08(0, 0x27, Get_Rnd_001B8CD0(0, 0x27) + 1);
            break;
        case 3:
            movieSetFlagByte(OV04_TEXT(0x373), OV04_TEXT(0x36D), 1);
            func_001B8D08(2, 0x44, Get_Rnd_001B8CD0(2, 0x44) + 1);
            break;
        case 4:
            movieSetFlagByte(OV04_TEXT(0x374), OV04_TEXT(0x36E), 1);
            func_001B8D08(1, 0x5F, Get_Rnd_001B8CD0(1, 0x5F) + 1);
            break;
        case 5:
            movieSetFlagByte(OV04_TEXT(0x375), OV04_TEXT(0x36F), 1);
            func_001B8D08(3, 0x72, Get_Rnd_001B8CD0(3, 0x72) + 1);
            break;
        }
    }
}

extern s16 gVoiceStartCounts[];
extern s16 D_00AA77C8[4][11];

/* Clears the 48 halfwords of gVoiceStartCounts and the four 11-halfword rows of D_00AA77C8 (row stride 0x16). */
void resetHalfwordTables(void)
{
  s32 i;
  s32 row;
  s32 columnIndex;
  s16 *cell;
  s16 *row_base;

  cell = gVoiceStartCounts;
  cell = cell + 47;
  for (i = 0; i < 48; i++)
  {
    *cell = 0;
    cell -= 1;
  }

  row = 0;
  row_base = D_00AA77C8[0];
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

/* Plays a sound through voicePlay; banks 0 and 1 stay silent while modeBits 0x200 is set. */
int soundPlay(s16 actorIndex, s16 bank, int track)
{
    if ((gScreenModeControlStorage.modeBits & 0x200) && (bank == 0 || bank == 1)) {
        return -1;
    }
    return voicePlay(actorIndex, bank, track);
}

extern s16 gVoiceChannels[];

/* Starts a voice of one of the six banks, at most two of each per frame, and remembers it for the actor (bank 0). */
int voicePlay(s16 actorIndex, s16 bank, int track)
{
    s32 voice = -1;
    s32 handle;

    switch (bank) {
    case 0:
        voice = track + 0x3F;
        break;
    case 1:
        voice = track + 0x4B;
        break;
    case 2:
        voice = track + 0x5F;
        break;
    case 3:
        voice = track + 0x65;
        break;
    case 4:
        voice = track + 0x70;
        break;
    case 5:
        voice = track;
        break;
    }
    if (bank >= 0 && bank < 4) {
        if (gVoiceStartCounts[voice - 0x40] >= 2) {
            return -1;
        }
        gVoiceStartCounts[voice - 0x40]++;
    }
    if (voice == -1) {
        return -1;
    }
    if (bank == 0) {
        if (gVoiceChannels[track - 1] != 0) {
            if (gMovingActorSlots.slots[actorIndex].soundHandles[gVoiceChannels[track - 1]] > 0) {
                func_0018F098(gMovingActorSlots.slots[actorIndex].soundHandles[gVoiceChannels[track - 1]]);
            }
        }
        gMovingActorSlots.slots[actorIndex].soundHandles[gVoiceChannels[track - 1]] = handle = seVoiceStartDriver(voice);
        actorSoundReleaseChannel(actorIndex, track - 1);
    } else {
        handle = seVoiceStartDriver(voice);
        actorSoundReleaseHandle(handle);
    }
    return handle;
}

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
    if (D_00AA77C8[actor->id][sound] >= 2) {
        return;
    }
    D_00AA77C8[actor->id][sound]++;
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
