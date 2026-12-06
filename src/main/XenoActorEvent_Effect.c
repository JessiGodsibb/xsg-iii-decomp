#include "common.h"
#include "quadword.h"
#include "main/xenoActor.h"
#include "main/assert_fail.h"
#include "main/xgl_2.h"
#include "main/TiMotionSolver.h"
#include "main/XenoActorEvent.h"

/* One value of the scratchpad block at 0x70000000 (the effect work area). */
#define SEF_SCRATCHPAD(type, offset) (*(type *) (0x70000000 + (offset)))

void *memset(void *dest, s32 value, u32 size);
void sprintf();
char *strcpy();
s32 xenoActorEventClassifyId(s32 id);
s32 xglCdGetFileSize();
s32 xglCdServiceIfPending(void);
typedef struct XenoActorSlotBlock {
    u8 unk_00[0x48];
    s32 slots[16];
} XenoActorSlotBlock;

/* Stores value in the first empty slot of block (16 slots); does nothing when all are full. kept: the goto spelling decides the emitted branch order (loops do not match). */
void xenoActorSlotBlockAdd(XenoActorSlotBlock *block, s32 handleValue) {
    s32 i;
    s32 *slotCursor;

    slotCursor = block->slots;
    i = 0;
    goto check;
next:
    i++;
    if (i >= 16) {
        return;
    }
    slotCursor = (s32 *) (i * 4 + (s32) block + 72);
check:
    if (*slotCursor != 0) {
        goto next;
    }
    *slotCursor = handleValue;
}

typedef struct XenoActorEffectGroup {
    u8 unk_00[0x10];
    u8 unk_10[0x10];
    u8 unk_20[0x10];
    float unk_30;
    float unk_34;
    float unk_38;
    u8 unk_3C[0x4];
    float unk_40;
    u8 unk_44[0x4];
    s32 effectHandles[16];
} XenoActorEffectGroup;

s32 sefEffectObjectIsFlagged(s32 effectHandle);
void sefEffectHandleRelease(s32 effectHandle);
void sefLinkedObjectSetPosition(s32 effectHandle, void *group);
void sefLinkedObjectSetRotation(s32 effectHandle, void *source);
void func_001EAA98(s32 effectHandle, void *source);
void func_001EAB00(s32 effectHandle, void *vector);
void objectSetLinkedValue(s32 effectHandle, s32 value);
void sefLinkedObjectSetLinkedFloat(s32 effectHandle, float value);

/* Updates each live effect handle of the group: releases handles that no longer exist, then pushes the group's position, rotation, vectors and linked values to the rest. */
void xenoActorEffectGroupUpdate(XenoActorEffectGroup *group) {
    s32 handleIndex;
    s32 *handleSlot;
    s32 effectHandle;
    float valueSum;

    for (handleIndex = 15, handleSlot = group->effectHandles; handleIndex >= 0; handleIndex--, handleSlot++) {
        effectHandle = *handleSlot;
        if (effectHandle == 0) {
            continue;
        }
        if (sefEffectObjectIsFlagged(effectHandle) == 0) {
            sefEffectHandleRelease(effectHandle);
            *handleSlot = 0;
            continue;
        }
        sefLinkedObjectSetPosition(effectHandle, group);
        sefLinkedObjectSetRotation(effectHandle, group->unk_10);
        func_001EAA98(effectHandle, group->unk_20);
        func_001EAB00(effectHandle, &group->unk_30);
        valueSum = group->unk_30 + group->unk_34 + group->unk_38;
        if (valueSum <= 0.0001f) {
            objectSetLinkedValue(effectHandle, 0);
        } else {
            objectSetLinkedValue(effectHandle, 1);
        }
        if (xenoActorEventIsReadyFlagSet() != 0) {
            sefLinkedObjectSetLinkedFloat(effectHandle, group->unk_40 + group->unk_40);
        } else {
            sefLinkedObjectSetLinkedFloat(effectHandle, group->unk_40);
        }
    }
}

const unsigned char gEffectNameZero[8] = { 0 };
extern char *gEsdFilePrefixes[];

/* Builds the ESD path into destination: a group directory (number / 100 * 100 under the prefix of index) and the file esd/<directory><prefix><number>_<part>.esd. */
void xenoActorEventEsdPath(char *destination, s32 index, s32 number, s32 partNumber) {
    char groupDirectory[16];

    groupDirectory[0] = gEffectNameZero[0];
    memset(groupDirectory + 1, 0, 15);
    sprintf(
        groupDirectory, "%s%03d/", gEsdFilePrefixes[index], (number / 100) * 100);
    sprintf(
        destination, "esd/%s%s%03d_%03d.esd", groupDirectory, gEsdFilePrefixes[index], number, partNumber);
}

typedef struct XglCdBlockStream_250A30 {
    u8 unk_0000[0x1850];
    u8 cachedFilePath[0x84];
    XenoActorTable *currentActorRecord;
    u8 unk_18D8[0x2634];
    s32 unk_3F0C;
    u8 unk_3F10[0x10];
    s32 unk_3F20;
    s32 status224;
    u8 unk_3F28[0x8];
    s32 unk_3F30;
    u8 unk_3F34[0x4];
    s32 unk_3F38;
    u8 unk_3F3C[0x8];
    s32 unk_3F44;
    u8 unk_3F48[0x4];
    s32 cdDriveStatus;
    s32 cdDriveReadyStatus;
    u8 unk_3F54[0x204];
    s32 cachedFileSize;
} XglCdBlockStream_250A30;

#define gXglCdBlockStream_250A30 (*(XglCdBlockStream_250A30 *) gXglCdBlockStreamStorage)

s32 func_0030C108(s32);
s32 testLoadFile(s32 *loadedSize, void *buffer);
s32 srsSetEffectHandleValueResult();

typedef struct XenoActorTemplateBlock {
    u8 bytes[33];
} XenoActorTemplateBlock;

const char D_00539488[40] = "host0:/home/xeno/work/_particle/";

/* Loads the effect file named by path into the scratchpad, links it to an effect handle keyed by the group and part numbers, and adds its size to unk_3F44; logs when the file is missing. */
void xenoActorEventLoadEffectFile(const char *path, s32 *loadedSize) {
    s32 sizeBefore;
    s32 groupNumber;
    s32 partNumber;
    s32 effectKey;
    s32 loadResult;
    XenoActorTemplateBlock *templateBlock;

    sizeBefore = *loadedSize;
    memset(&SEF_SCRATCHPAD(void, 0x0), 0, 64);
    strcpy(&SEF_SCRATCHPAD(char, 0x0), path);
    templateBlock = &SEF_SCRATCHPAD(XenoActorTemplateBlock, 0x0);
    ((char *) templateBlock)[5] = 0;
    groupNumber = func_0030C108(0x70000002);
    partNumber = func_0030C108(0x70000006);
    *templateBlock = *(XenoActorTemplateBlock *) D_00539488;
    xenoActorEventEsdPath(&SEF_SCRATCHPAD(char, 0x20), 2, groupNumber, partNumber);
    loadResult = testLoadFile(loadedSize, &SEF_SCRATCHPAD(void, 0x0));
    if (loadResult != 0) {
        effectKey = (groupNumber << 12) | partNumber;
        srsSetEffectHandleValueResult(loadResult, effectKey | 0x20000000, 0, (s32) templateBlock);
        gXglCdBlockStream_250A30.unk_3F44 += *loadedSize - sizeBefore;
    } else {
        debugLogSourcePosition("XenoActorEvent_Effect.euc.c", 181, "effect no file %s\n");
    }
}

typedef struct XglCdBlockStream_250BB0 {
    u8 unk_0000[0x1850];
    u8 cachedFilePath[0x84];
    XenoActorTable *currentActorRecord;
    u8 unk_18D8[0x2634];
    s32 unk_3F0C;
    u8 unk_3F10[0x10];
    s32 unk_3F20;
    s32 status224;
    u8 unk_3F28[0x8];
    s32 unk_3F30;
    u8 unk_3F34[0x4];
    s32 unk_3F38;
    u8 unk_3F3C[0x8];
    s32 unk_3F44;
    u8 unk_3F48[0x4];
    s32 cdDriveStatus;
    s32 cdDriveReadyStatus;
    u8 unk_3F54[0x204];
    s32 cachedFileSize;
} XglCdBlockStream_250BB0;

#define gXglCdBlockStream_250BB0 (*(XglCdBlockStream_250BB0 *) gXglCdBlockStreamStorage)

s32 xglCdReadFile();

typedef struct XenoActorTemplateWord {
    u8 bytes[4];
} XenoActorTemplateWord;

extern const char D_00550CD8[];

/* Reads the CD file named by path at the current end of loadedSize, registers it as an effect handle keyed by the group and part numbers and grows loadedSize by its padded size; logs when the file is missing. */
void xenoActorEventLoadEffectCd(const char *path, s32 *loadedSize) {
    s32 sizeBefore;
    s32 groupNumber;
    s32 partNumber;
    s32 fileOffset;
    s32 fileSize;
    s32 registerResult;
    XenoActorTemplateWord *templateWords;

    templateWords = &SEF_SCRATCHPAD(XenoActorTemplateWord, 0x0);
    sizeBefore = *loadedSize;
    memset(templateWords, 0, 64);
    strcpy((char *) templateWords, path);
    ((char *) templateWords)[5] = 0;
    groupNumber = func_0030C108(0x70000002);
    partNumber = func_0030C108(0x70000006);
    *templateWords = *(XenoActorTemplateWord *) D_00550CD8;
    xenoActorEventEsdPath(&SEF_SCRATCHPAD(char, 0x3), 2, groupNumber, partNumber);
    fileOffset = *loadedSize;
    fileSize = xglCdGetFileSize(templateWords);
    if (fileSize > 0) {
        *loadedSize = (*loadedSize + fileSize + 63) & ~63;
        xglCdReadFile(templateWords, fileOffset, 0, 0);
        while (xglCdServiceIfPending() != 0) {
        }
        registerResult = srsSetEffectHandleValueResult(fileOffset, (groupNumber << 12) | partNumber | 0x20000000, 0);
        if (registerResult == 0) {
            debugLogSourcePosition("XenoActorEvent_Effect.euc.c", 241, "failed regist effect\n");
        }
        gXglCdBlockStream_250BB0.unk_3F44 += *loadedSize - sizeBefore;
    } else {
        debugLogSourcePosition("XenoActorEvent_Effect.euc.c", 247, "effect no file %s\n", templateWords);
    }
}

typedef struct XenoActorEffectRef {
    u8 unmodeled_00[0x4];
    s32 offset;
} XenoActorEffectRef;

/* Registers the effect named by name at effectBase + ref->offset (nothing when the offset is 0); logs when the registration fails. */
void xenoActorEventRegisterEffect(s32 effectBase, XenoActorEffectRef *effectRef, const char *name) {
    s32 effectOffset;
    s32 effectAddress;
    s32 groupNumber;
    s32 partNumber;
    s32 registerResult;

    effectOffset = effectRef->offset;
    effectAddress = effectBase + effectOffset;
    if (effectOffset == 0) {
        return;
    }
    memset(&SEF_SCRATCHPAD(void, 0x0), 0, 64);
    strcpy(&SEF_SCRATCHPAD(char, 0x0), name);
    (&SEF_SCRATCHPAD(u8, 0x0))[5] = 0;
    groupNumber = func_0030C108(0x70000002);
    partNumber = func_0030C108(0x70000006);
    registerResult = srsSetEffectHandleValueResult(effectAddress, (groupNumber << 12) | partNumber | 0x20000000, 0);
    if (registerResult == 0) {
        debugLogSourcePosition("XenoActorEvent_Effect.euc.c", 288, "failed regist effect\n");
    }
}

/* Byte-addressed entry list: firstActorEntryOffset (0x34) is a byte offset from the list head. */
typedef struct XenoActorEntryList {
    u8 unk_00[0x34];
    s32 firstActorEntryOffset;
} XenoActorEntryList;

/* Entry: 0x60 bytes of fixed fields, then actorPayloadSize bytes of payload; the next entry follows both. */
typedef struct XenoActorEntry {
    u8 unk_00[0x14];
    s32 actorPayloadSize;
} XenoActorEntry;

#define BYTE_OFFSET(base, off) ((u8 *) (base) + (off))

void *xenoActorEventTableGetEntry(void *actorListHead, u32 entriesToSkip)
{
  int fixedEntrySize;
  u32 walkedCount;
  void *firstActorEntry;
  void *currentActorEntry;
  XenoActorEntry *steppedEntry;
  XenoActorEntryList *actorList;
  actorList = actorListHead;
  walkedCount = 0;
  firstActorEntry = BYTE_OFFSET(actorList, actorList->firstActorEntryOffset);
  currentActorEntry = firstActorEntry;
  if (entriesToSkip != 0)
  {
    fixedEntrySize = 0x60;
    do
    {
      walkedCount += 1;
      steppedEntry = currentActorEntry;
      currentActorEntry = BYTE_OFFSET(BYTE_OFFSET(currentActorEntry, fixedEntrySize), steppedEntry->actorPayloadSize);
    }
    while (walkedCount < entriesToSkip);
  }
  return currentActorEntry;
}

typedef struct XenoActorEffectTable {
    u8 unk_00[0x30];
    u32 entryCount;
} XenoActorEffectTable;

typedef struct XenoActorEffectEntry {
    u8 unk_00[0x18];
    s32 unk_18;
    u8 unk_1C[0x4];
    s32 unk_20;
    s32 unk_24;
} XenoActorEffectEntry;

typedef struct XenoActorEffectSlot {
    float unk_00[16];
    float unk_40;
    u8 flag44;
    u8 unk_45;
    u16 unk_46;
    u8 unk_48[0x48];
} XenoActorEffectSlot;

typedef struct XenoActorSpawnRequest {
    XenoCdActorSlot *effectResult;
    s32 unk_04;
    s32 unk_08;
    u8 unk_0C[0x20];
    s32 indexWord;
    u8 unk_30[0x0A];
    s16 unk_3A;
    u8 unk_3C[0x04];
    u8 slotCopy[0x40];
} XenoActorSpawnRequest;

union XenoActorEffectFrame {
    float out[16];
    struct {
        u8 pad[32];
        XenoActorSpawnRequest request;
    } req;
};

typedef struct XenoActorEffectObject {
    u8 unk_00[0x90];
    u32 flags : 32;
    u8 unk_94[0x460 - 0x94];
    u64 unk_460;
    u64 unk_468;
    u64 unk_470;
    u64 unk_478;
    u64 unk_480;
    u64 unk_488;
    u64 unk_490;
    u64 unk_498;
    u64 unk_4A0;
    u64 unk_4A8;
} XenoActorEffectObject;

XenoCdActorSlot *xenoCdActorSlotFind(s32 id);
void sefEffectSetStop();
s32 sefSpawnEffectFromRequest();
void sefRunEffectFrames(s32 effectHandle, float frames, float scale);
s32 xenoActorEventIsReadyFlagSet(void);
void xenoActorSlotBlockAdd(XenoActorSlotBlock *block, s32 value);
void xenoActorEffectGroupUpdate(XenoActorEffectGroup *group);

/* Spawns or updates every effect of the current table (up to 64): copies its 16-float block into the slot, builds the spawn request, classifies the effect by its ee%03d_%03d name and updates an existing object or spawns one (mode 1 skips spawning). */
void xenoActorEventSpawnEffects(s32 mode) {
    XenoActorEffectEntry *effectEntry;
    XenoActorEffectSlot *effectSlot;
    union XenoActorEffectFrame spawnFrame;
    char effectName[16];
    u8 *payloadCursor;
    u64 *slotQuadwords;
    s32 entryIndex;
    s32 effectHandle;
    s32 effectKind;
    s32 objectFlagWord;
    s32 flag44Value;

    entryIndex = 0;
    if (((XenoActorEffectTable *) gXglCdBlockStream.currentActorRecord)->entryCount == 0) {
        return;
    }
    do {
        /* kept: the local 1 compared with mode decides the emitted compare (the literal form does not match). */
        s32 one = 1;
        if (entryIndex >= 64) {
            debugLogSourcePosition("XenoActorEvent_Effect.euc.c", 331, "not enough effect buffer !!\n");
        } else {
            effectEntry =
                (XenoActorEffectEntry *) xenoActorEventTableGetEntry(gXglCdBlockStream.currentActorRecord, entryIndex);
            if (effectEntry == 0) {
                assertFailed("pElemEff", "XenoActorEvent_Effect.euc.c", 337);
            }
            effectSlot = (XenoActorEffectSlot *) ((u8 *) &gXglCdBlockStream + 0x1B00 + entryIndex * 144);
            payloadCursor = (u8 *) effectEntry + 0x60;
            tiMotionReadAnimatedValues(spawnFrame.out, &payloadCursor, gXglCdBlockStream.unk_3F20, 15);
            flag44Value = 0.0f < spawnFrame.out[9];
            effectSlot->unk_46 = (s32) spawnFrame.out[10];
            effectSlot->flag44 = flag44Value;
            effectSlot->unk_00[0] = spawnFrame.out[0];
            effectSlot->unk_00[1] = spawnFrame.out[1];
            effectSlot->unk_00[2] = spawnFrame.out[2];
            effectSlot->unk_00[3] = 1.0f;
            effectSlot->unk_00[4] = spawnFrame.out[3];
            effectSlot->unk_00[5] = spawnFrame.out[4];
            effectSlot->unk_00[6] = spawnFrame.out[5];
            effectSlot->unk_00[7] = 1.0f;
            effectSlot->unk_00[8] = spawnFrame.out[6];
            effectSlot->unk_00[9] = spawnFrame.out[7];
            effectSlot->unk_00[10] = spawnFrame.out[8];
            effectSlot->unk_00[11] = 1.0f;
            effectSlot->unk_40 = spawnFrame.out[11];
            effectSlot->unk_00[12] = spawnFrame.out[12];
            effectSlot->unk_00[13] = spawnFrame.out[13];
            effectSlot->unk_00[14] = spawnFrame.out[14];
            effectSlot->unk_00[15] = 1.0f;
            sefEffectSetStop(&spawnFrame.req.request);
            spawnFrame.req.request.indexWord = (effectEntry->unk_20 << 12) | effectEntry->unk_24 | 0x20000000;
            spawnFrame.req.request.unk_04 = 0;
            spawnFrame.req.request.unk_08 = 0;
            spawnFrame.req.request.unk_3A = 0;
            QuadwordCopy(spawnFrame.req.request.slotCopy, effectSlot);
            QuadwordCopy(spawnFrame.req.request.slotCopy + 16, (u8 *) effectSlot + 16);
            QuadwordCopy(spawnFrame.req.request.slotCopy + 32, (u8 *) effectSlot + 32);
            QuadwordCopy(spawnFrame.req.request.slotCopy + 48, (u8 *) effectSlot + 48);
            if (effectEntry->unk_18 >= 0) {
                spawnFrame.req.request.effectResult = xenoCdActorSlotFind(effectEntry->unk_18);
            } else {
                spawnFrame.req.request.effectResult = 0;
            }
            ((int (*)(char *destination, const char *format, ...)) sprintf)(
                effectName, "ee%03d_%03d", effectEntry->unk_20, effectEntry->unk_24);
            effectKind = xenoActorEventClassifyId((s32) effectName);
            slotQuadwords = (u64 *) effectSlot;
            switch (effectKind) {
            case 1: {
                XenoActorEffectObject *effect = (XenoActorEffectObject *) spawnFrame.req.request.effectResult;
                if (effect != 0) {
                    objectFlagWord = effect->flags & 0xFFF7FFFF;
                    effect->flags = objectFlagWord;
                    effect->unk_460 = slotQuadwords[0];
                    effect->unk_468 = slotQuadwords[1];
                    effect->unk_480 = slotQuadwords[2];
                    effect->unk_488 = slotQuadwords[3];
                    effect->unk_4A0 = slotQuadwords[4];
                    effect->unk_4A8 = slotQuadwords[5];
                    if (effectSlot->flag44 != 0) {
                        effect->flags = objectFlagWord | 0x80000;
                    }
                }
            } break;
            case 2: {
                XenoActorEffectObject *effect = (XenoActorEffectObject *) spawnFrame.req.request.effectResult;
                if (effect != 0 && effectSlot->flag44 != 0) {
                    if (effect->flags & 0x100000) {
                        effect->unk_470 = slotQuadwords[0];
                        effect->unk_478 = slotQuadwords[1];
                        effect->unk_490 = slotQuadwords[2];
                        effect->unk_498 = slotQuadwords[3];
                    } else {
                        effect->unk_460 = slotQuadwords[0];
                        effect->unk_468 = slotQuadwords[1];
                        effect->unk_480 = slotQuadwords[2];
                        effect->unk_488 = slotQuadwords[3];
                        effect->flags = effect->flags | 0x100000;
                    }
                }
            } break;
            case 0:
            default: {
                if (effectSlot->flag44 != 0) {
                    one = 1;
                    if (mode != one) {
                        effectHandle = sefSpawnEffectFromRequest(&spawnFrame.req.request);
                        if (effectHandle != 0) {
                            /* kept: the effect slot record is also the slot block the helper takes */
                            xenoActorSlotBlockAdd((XenoActorSlotBlock *) effectSlot, effectHandle);
                            if (effectSlot->unk_46 != 0) {
                                sefRunEffectFrames(effectHandle, (float) effectSlot->unk_46, 4.0f);
                            }
                            sefLinkedObjectSetLinkedFloat(effectHandle, effectSlot->unk_40);
                            if (xenoActorEventIsReadyFlagSet() != 0) {
                                sefLinkedObjectSetLinkedFloat(effectHandle, effectSlot->unk_40 + effectSlot->unk_40);
                            }
                        } else {
                            debugLogSourcePosition("XenoActorEvent_Effect.euc.c", 469,
                                          "*** failed craete effect %d %d\n", effectEntry->unk_20, effectEntry->unk_24);
                        }
                    }
                }
                /* kept: the effect slot record is also the effect group the helper takes */
                xenoActorEffectGroupUpdate((XenoActorEffectGroup *) effectSlot);
            }
            }
        }
        entryIndex++;
    } while (entryIndex < ((XenoActorEffectTable *) gXglCdBlockStream.currentActorRecord)->entryCount);
}

const char D_00550CC0[8] = "ee";
const char D_00550CC8[8] = "ce";
const char D_00550CD0[8] = "pe";
const char D_00550CD8[8] = "ef\\";

char *gEsdFilePrefixes[] = { D_00550CD0, D_00550CC8, D_00550CC0, 0 };
