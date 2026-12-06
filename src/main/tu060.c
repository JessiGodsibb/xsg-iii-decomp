#include "common.h"
#include "main/game_over_059.h"
#include "main/tu054.h"
#include "main/tu055.h"
#include "main/xc_decode.h"
#include "main/tu061.h"
#include "main/tu065.h"
#include "main/tu067.h"
#include "main/rg_dispmodel.h"
#include "main/tu177.h"
#include "main/tu178.h"
#include "main/tu060.h"
#include "main/tu100.h"
#include "main/runtime.h"
#include "main/tu176.h"
#include "main/control_entry.h"


/* Register/tag words written through func_001B9198 and looked up through poolBlockFindByTag (the 0xCF.. command space). */
#define HW_STATUS_TAG 0xCF801000          /* hardware-status word */
#define HW_STATUS_READY_VALUE 0x020B0001  /* value func_001B9198 writes to ask whether the hardware is ready */
#define ROSTER_SLOT_ENTRY0_TAG 0xCF010100  /* | slot: the slot's first record word */
#define ROSTER_SLOT_SELECT_A_TAG 0xCF010200 /* | slotBase: the slot's first selector */
#define ROSTER_SLOT_SELECT_B_TAG 0xCF010201 /* | slotBase: the slot's second selector */
#define ROSTER_SLOT_ENTRY1_TAG 0xCF020000  /* | slot: the slot's second record word */

typedef int s32;

typedef signed char s8;
extern s32 gSaveBitmapA[];

extern unsigned char gSaveFlagBytes[];

extern s32 gSaveWordTable[];

extern s32 gSaveBitmapB[];

extern s32 gSaveStateIndex;

void *memset(void *destination, int value, unsigned int count);

/* Object whose position stateSave copies. Its 0x24 field points at a sub-object that also supplies one float. */
typedef struct PositionObject {
    u8 unk_00[0x24];
    struct StateSubobject *subobject;   /* 0x24 */
    u8 unk_28[0x40 - 0x28];
    f32 x;                              /* 0x40 */
    f32 y;                              /* 0x44 */
    f32 z;                              /* 0x48 */
} PositionObject;

typedef struct StateSubobject {
    u8 unk_00[0x54];
    f32 w;                              /* 0x54 */
} StateSubobject;

/* The MPEG name format "fs_%s_%s", then the profile names tu064.c points into this block at +0x10, +0x18, +0x28, +0x38 and +0x40. */
const char D_005310A0[72] =
    "fs_%s_%s\0\0\0\0\0\0\0\0"
    "Camera\0\0"
    "ActorDoit\0\0\0\0\0\0\0"
    "ActorDisp\0\0\0\0\0\0\0"
    "Effect\0\0"
    "Talk\0\0\0\0";

void clearSaveTables(void) {
    gSaveStateIndex = 0;
    memset(gSaveBitmapA, 0, 0x80);
    memset(gSaveFlagBytes, 0, 0x20);
    memset(gSaveWordTable, 0, 0x200);
    memset(gSaveBitmapB, 0, 0x80);
    memset(gInventoryTable, 0, 0x6C0);
    gInventoryMoney = 0;
}

s32 saveStateIndexGet(void) {
    return gSaveStateIndex;
}

s32 saveStateIndexSet(s32 saveStateIndex) {
    s32 storedIndex;

    storedIndex = saveStateIndex;
    gSaveStateIndex = storedIndex;
    return storedIndex;
}

s32 bitmapTestBit(s32 bitIndex)
{
  unsigned int masked;
  s32 adjusted;
  adjusted = bitIndex;
  if (bitIndex < 0)
  {
    adjusted = bitIndex + 0x1F;
  }
  masked = gSaveBitmapA[adjusted >> 5] & (1 << bitIndex);
  return masked != 0;
}

s32 bitmapSetBit(s32 bitIndex, s32 newBit) {
    s32 *bitmapWord;
    s32 adjusted;
    s32 bitmapWordIndex;
    s32 updatedWord;
    s32 bitInWord;
    s32 bitValue;

    adjusted = bitIndex;
    if (bitIndex < 0) {
        adjusted = bitIndex + 0x1F;
    }
    bitValue = newBit & 1;
    bitmapWordIndex = adjusted >> 5;
    bitInWord = bitIndex - (bitmapWordIndex << 5);
    bitmapWord = gSaveBitmapA + bitmapWordIndex;
    updatedWord = (*bitmapWord & ~(1 << bitInWord)) | (bitValue << bitInWord);
    *bitmapWord = updatedWord;
    return bitValue;
}

u8 saveFlagByteGet(s32 flagNumber) {
    return gSaveFlagBytes[flagNumber & 0x1F];
}

s32 saveFlagByteSet(s32 flagNumber, s32 storedFlagByte) {
    gSaveFlagBytes[flagNumber & 0x1F] = storedFlagByte;
    return storedFlagByte & 0xFF;
}

/* Tests one bit of gSaveWordTable. useSecondHalf selects the upper 0x100-byte half. Byte-offset form is required for codegen match. */
s32 func_001B8B58(s32 bitIndex, s32 useSecondHalf) {
    s32 adjusted;
    s32 byteOffset;
    unsigned int masked;

    adjusted = bitIndex;
    if (bitIndex < 0) {
        adjusted = bitIndex + 0x1F;
    }
    byteOffset = (adjusted >> 5) * 4 + (useSecondHalf != 0 ? 0x100 : 0);
    masked = *(s32 *)((u8 *)gSaveWordTable + byteOffset) & (1 << bitIndex);
    return masked != 0;
}

/* Sets one bit of gSaveWordTable and returns the stored bit. useSecondHalf selects the upper 0x100-byte half. */
s32 func_001B8BA0(s32 bitIndex, s32 useSecondHalf, s32 newBit) {
    s32 adjusted;
    s32 bitValue;
    s32 byteOffset;
    s32 bitInWord;
    s32 updatedWord;
    s32 *bitmapWord;
    adjusted = bitIndex;
    if (bitIndex < 0) {
        adjusted = bitIndex + 0x1F;
    }
    bitValue = newBit & 1;
    byteOffset = (adjusted >> 5) * 4 + (useSecondHalf != 0 ? 0x100 : 0);
    bitInWord = bitIndex - ((adjusted >> 5) << 5);
    bitmapWord = (s32 *)((u8 *)gSaveWordTable + byteOffset);
    updatedWord = (*bitmapWord & ~(1 << bitInWord)) | (bitValue << bitInWord);
    *bitmapWord = updatedWord;
    return bitValue;
}

void clearSaveWordTable(void)
{
  s32 i;
  s32 *cursor;
  cursor = gSaveWordTable;
  cursor += 127;
  for (i = 0; i < 64; i++)
  {
    *cursor = 0;
    cursor -= 1;
  }

}

s32 bitmapSecondTestBit(s32 bitIndex)
{
  s32 adjusted;
  s32 zero;
  adjusted = bitIndex;
  if (bitIndex < 0)
  {
    adjusted = bitIndex + 0x1F;
  }
  zero = 0;
  return (gSaveBitmapB[adjusted >> 5] & (1 << bitIndex)) != zero;
}

s32 bitmapSecondSetBit(s32 bitIndex, s32 newBit) {
    s32 *bitmapWord;
    s32 adjusted;
    s32 bitmapWordIndex;
    s32 updatedWord;
    s32 bitInWord;
    s32 bitValue;

    adjusted = bitIndex;
    if (bitIndex < 0) {
        adjusted = bitIndex + 0x1F;
    }
    bitValue = newBit & 1;
    bitmapWordIndex = adjusted >> 5;
    bitInWord = bitIndex - (bitmapWordIndex << 5);
    bitmapWord = gSaveBitmapB + bitmapWordIndex;
    updatedWord = (*bitmapWord & ~(1 << bitInWord)) | (bitValue << bitInWord);
    *bitmapWord = updatedWord;
    return bitValue;
}

int itemCountGet(int category, int itemId)
{
  s32 count;
  if (category == INVENTORY_KIND_MONEY)
  {
    return gInventoryMoney;
  }
  count = gInventoryTable[itemId + (category * INVENTORY_CATEGORY_CAPACITY)];
  return count;
}

#define INVENTORY_COUNT_MAX    99

/* Stores a clamped item count (0..99); category INVENTORY_KIND_MONEY stores the money (0..99999999). */
int itemCountSet(int category, int itemId, int count)
{
    if (count < 0) {
        count = 0;
    }
    if (category == INVENTORY_KIND_MONEY) {
        if (count > INVENTORY_MONEY_MAX) {
            count = INVENTORY_MONEY_MAX;
        }
        gInventoryMoney = count;
        return count;
    }
    if (count > INVENTORY_COUNT_MAX) {
        count = INVENTORY_COUNT_MAX;
    }
    if (gInventoryTable[itemId + category * INVENTORY_CATEGORY_CAPACITY] < count) {
        xglMcAgedEntriesPush(category, itemId);
    }
    gInventoryTable[itemId + category * INVENTORY_CATEGORY_CAPACITY] = count;
    return (s8)count;
}

#define RUNTIME_ROSTER_MAX_ENTRIES 3   /* GameLoopBlock.rosterIds capacity */

/*
 * Accessor for the runtime storage. Each inlined use yields a fresh pointer value, which is what
 * keeps the original's separate base registers and its per-iteration reload of the count.
 */
static inline GameLoopBlock *gameLoopRuntimeStorageGet(void)
{
    return GAME_LOOP_BLOCK;
}

/* Caches up to three ids of the current battle roster and finds the slot of the cursor entry. */
void func_001B8DB8(void)
{
    s32 i;
    s32 cursorEntryId;
    GameLoopBlock *storage;

    /* The entry count shares the index variable (one callee-saved register in the original). */
    i = battleCurrentRosterEntryCountGet();
    gameLoopRuntimeStorageGet()->rosterCount =
        (i <= RUNTIME_ROSTER_MAX_ENTRIES) ? i : RUNTIME_ROSTER_MAX_ENTRIES;
    for (i = 0; i < gameLoopRuntimeStorageGet()->rosterCount; i++) {
        gameLoopRuntimeStorageGet()->rosterIds[i] = battleCurrentRosterEntryIdGet(i);
    }

    cursorEntryId = battleCurrentRosterCursorEntryIdGet();
    storage = GAME_LOOP_BLOCK;
    storage->cursorEntryId = cursorEntryId;
    storage->rosterSlot = 0;
    for (i = 0; i < gameLoopRuntimeStorageGet()->rosterCount; i++) {
        storage = gameLoopRuntimeStorageGet();
        if (storage->rosterIds[i] == storage->cursorEntryId) {
            storage->rosterSlot = i;
            break;
        }
    }
}

/* Rebuilds the queue of resolved block slots in the game-loop runtime block: every non-zero first key of the state
 * block's committed triples is resolved and the results are appended to the queue, counted by queueCount. */
void func_001B8EB0(void) {
    GameStateBlock *state;
    EffectLookupLists *lists;
    s32 i;

    state = stateBlockGet();
    lists = &state->committedRecord;
    {
        /* separate pointer locals for the clear and the append: the original
         * materialises the storage address independently in each place */
        GameLoopBlock *clearTarget = GAME_LOOP_BLOCK;

        clearTarget->queueCount = 0;
    }
    for (i = 0; i < lists->tripleCount; i++) {
        s32 slot = lists->tripleKeysA[i];

        if (slot != 0) {
            s32 result = func_001B5D30(slot);

            if (result != 0) {
                GameLoopBlock *storage = GAME_LOOP_BLOCK;
                u16 n = storage->queueCount;

                storage->queueCount = n + 1;
                storage->queue[(s16)n] = result;
            }
        }
    }
}

s32 func_001B9198(s32 address, s32 value);

s32 hwStatusReady(void) {
    return func_001B9198(HW_STATUS_TAG, HW_STATUS_READY_VALUE) != 0;
}

/* Partial view of the record func_A982F0 returns: only the two halfwords this function reads. */
typedef struct RosterSlotRecord {
    u8 unk_00[0x40];
    s16 slotSelectA;                    /* 0x40: non-zero selects gameOverSlotAt */
    s16 slotSelectB;                    /* 0x42: non-zero selects gameOverSlotAt */
} RosterSlotRecord;

RosterSlotRecord *func_A982F0(s32 id);

/*
 * Writes every cached roster entry to its hardware registers; returns 1 when every write succeeded.
 * Every storage access goes through gameLoopRuntimeStorageGet(), as the original reloads the
 * storage address for the loop test, the id walk and the cursor read.
 */
s32 func_001B8FA0(void)
{
    s32 failureCount = 0;
    s32 i;
    s32 entryId;
    s32 address;
    s32 slotBase;
    RosterSlotRecord *slotRecord;
    GameOverTableEntry *entry;
    s32 *slotValue;
    void *payload;

    for (i = 0; i < gameLoopRuntimeStorageGet()->rosterCount; i++) {
        entryId = gameLoopRuntimeStorageGet()->rosterIds[i];
        slotRecord = func_A982F0(entryId);
        if (slotRecord == 0) {
            failureCount++;
            continue;
        }
        entry = gameOverGetEntry(entryId);
        if (entry == 0) {
            failureCount++;
            continue;
        }
        slotBase = i << 4;
        if (func_001B9198(ROSTER_SLOT_ENTRY0_TAG | i, entry->key) == 0) {
            failureCount++;
        }
        address = slotBase | ROSTER_SLOT_SELECT_A_TAG;
        if (slotRecord->slotSelectA == 0) {
            payload = poolBlockFindByTag(0, 1, address, -1);
            if (payload != 0) {
                poolBlockTagWordSet(payload, 0, 0);
            }
        } else {
            slotValue = gameOverSlotAt(slotRecord->slotSelectA);
            if (func_001B9198(address, *slotValue) == 0) {
                failureCount++;
            }
        }
        address = slotBase | ROSTER_SLOT_SELECT_B_TAG;
        if (slotRecord->slotSelectB == 0) {
            payload = poolBlockFindByTag(0, 1, address, -1);
            if (payload != 0) {
                poolBlockTagWordSet(payload, 0, 0);
            }
        } else {
            slotValue = gameOverSlotAt(slotRecord->slotSelectB);
            if (func_001B9198(address, *slotValue) == 0) {
                failureCount++;
            }
        }
        if (func_001B9198(ROSTER_SLOT_ENTRY1_TAG | i, entry->secondRecordKey) == 0) {
            failureCount++;
        }
    }

    entry = gameOverGetEntry(gameLoopRuntimeStorageGet()->cursorEntryId);
    if (entry == 0) {
        failureCount++;
    } else {
        if (func_001B9198(POOL_TAG_ROSTER_CURSOR_PAYLOAD, entry->cursorPayloadKey) == 0) {
            failureCount++;
        }
    }
    return failureCount == 0;
}

/* Queue a command block that sets the pool block at `address` to `value`, unless it already holds it. */
s32 func_001B9198(s32 address, s32 value) {
    XcLoadCommand command;
    /* a named local (not a literal) keeps the constant in v0 as the original does */
    int mode = 3;
    void *payload;

    if (value == 0) {
        return 1;
    }
    payload = poolBlockFindByTag(0, 1, address, -1);
    if (payload == 0) {
        return 1;
    }
    if (poolBlockTagWordGet(payload, 0) == value) {
        return 1;
    }
    xcBlockClear(&command);
    command.key = value;
    command.buffer = payload;
    command.flags = mode;
    command.channel = 0;
    return xcLoadFile(&command);
}

s32 xcLocatePayload(XcDataSection **payload, void *handle);
s32 srsReleaseEffectRecordsByResource(s32 address, s32 enable);
void xglCdWaitQueueDrain(s32 channel, s32 debugPrint, void (*callback)(s32));
void func_001C4A80(void *object);

#define SCALE_OBJECT_FLAG_ENLARGED  0x100       /* flag word bit: models drawn at 5x */
#define SCALE_RATIO_ENLARGED        5.0f
#define SCALE_RATIO_NORMAL          1.0f
#define SCALED_MODEL_KIND           0x50        /* model kind rescaled when the flag changes */

/*
 * Per-frame roster update: re-caches the roster (refreshing the cursor payload when the cursor
 * entry moved), rewrites its registers, updates the scale object and rescales every model of
 * SCALED_MODEL_KIND when its enlarged flag toggled, then polls the stream.
 */
void func_001B9228(void)
{
    GameLoopBlock *storage = GAME_LOOP_BLOCK;
    s32 oldCursor = storage->cursorEntryId;
    s32 oldSlot = storage->rosterSlot;
    s32 changed = 0;
    void *payload;
    XcDataSection *header;
    s32 *object;
    s32 oldFlags;
    s32 newFlags;
    f32 oldRatio;
    f32 newRatio;
    RgDispModel *block;

    func_001B8DB8();
    if (oldCursor != storage->cursorEntryId || oldSlot != storage->rosterSlot) {
        changed = 1;
    }
    if (changed) {
        payload = poolBlockFindByTag(0, 1, POOL_TAG_ROSTER_CURSOR_PAYLOAD, -1);
        if (payload != 0) {
            xcLocatePayload(&header, payload);
            if (header->headerWord0C != 0) {
                srsReleaseEffectRecordsByResource((s32)header + header->headerWord08, 1);
            }
        }
    }
    func_001B8FA0();
    xglCdWaitQueueDrain(0, 0, 0);
    storage = GAME_LOOP_BLOCK;
    object = storage->scaleObject;
    if (object != 0) {
        oldFlags = object[0];
        func_001C4A80(object);
        newFlags = storage->scaleObject[0];
        if (((oldFlags ^ newFlags) & SCALE_OBJECT_FLAG_ENLARGED) != 0) {
            /* The walk cursor is reset before the ratios, matching the original's schedule. */
            block = 0;
            oldRatio = (oldFlags & SCALE_OBJECT_FLAG_ENLARGED) ? SCALE_RATIO_ENLARGED : SCALE_RATIO_NORMAL;
            newRatio = (newFlags & SCALE_OBJECT_FLAG_ENLARGED) ? SCALE_RATIO_ENLARGED : SCALE_RATIO_NORMAL;
            while ((block = RgDispModelNextByKind(SCALED_MODEL_KIND, block)) != 0) {
                block->halfScale0 = block->halfScale0 * (newRatio / oldRatio);
                block->halfScale1 = block->halfScale1 * (newRatio / oldRatio);
            }
        }
    }
    func_001B9850();
    vmStreamPoll(0);
    poolBlockWalkReport();
}

/* Returns the save-table block base plus one payload word (0 when the index is 0), or 0 when the index or block is unavailable. */
s32 func_001B93C0(s32 index) {
    void *base;
    s32 value;

    if ((u32)index >= 0x19) {
        return 0;
    }
    base = poolBlockFindByTag(0, 1, HW_STATUS_TAG, -1);
    if (base == 0) {
        return 0;
    }
    value = (index != 0) ? ((s32 *)base)[index] : 0;
    value += 0x80;
    return (s32)base + value;
}

extern unsigned char gFontBuffer[];
/* Pick the font command id for the current save-state index and queue it unless the
 * runtime storage already holds it. `forceDefault` resets the stored id first. */
s32 func_001B9438(s32 forceDefault) {
    XcLoadCommand command;
    s32 id;
    s32 index;

    index = saveStateIndexGet();
    if (index < 0x74) {
        id = 0x9000001;
    } else if (index < 0x15B) {
        id = 0x9000002;
    } else if (index < 0x178) {
        id = 0x9000003;
    } else {
        id = 0x9000002;
    }
    if (forceDefault != 0) {
        /* separate pointer locals per block: the original computes the storage address twice */
        GameLoopBlock *resetStorage = GAME_LOOP_BLOCK;

        resetStorage->lastCommandId = 0;
        id = 0x9000001;
    }
    {
        GameLoopBlock *storage = GAME_LOOP_BLOCK;

        if (storage->lastCommandId != id) {
            storage->lastCommandId = id;
            xcBlockClear(&command);
            command.channel = 2;
            command.key = id;
            command.buffer = gFontBuffer;
            return xcLoadFile(&command);
        }
    }
    return 0;
}

s32 rndRollKind(s32 rollKind) {
    s32 rndTableIndex;
    s32 rolled;
    s32 rollValue;

    rolled = 0;
    rndTableIndex = rollKind + 0x40;
    if (rollKind - 1 < 0xAU) {
        if (rollKind == 0xA) {
            rollValue = itemCountGet(8, 0x31);
        } else {
            if (itemCountGet(2, rndTableIndex) != 0) {
                return 1;
            }
            rollValue = equipItemIsWorn(rollKind, 2, rndTableIndex);
        }
        rolled = rollValue != 0;
        return rolled;
    }
    return rolled;
}

/* gKeyRollRecords: {key, value, rollKind} triples, ended by a zero key. */
extern s32 gKeyRollRecords[];

/* Look up `key` in gKeyRollRecords; return the record value
 * when the roll passes (or none is needed), else the key itself. */
s32 func_001B9590(s32 key) {
    s32 *rec = gKeyRollRecords;
    s32 *flagWords = &GAME_LOOP_BLOCK->loopFlags;
    /* mask in a local keeps the constant in a callee-saved register as the original does */
    s32 mask = LOOP_SUBFLAG_ROLL_BYPASS;

    while (rec[0] != 0) {
        if (rec[0] != key) {
            rec += 3;
            continue;
        }
        if (rec[2] == 0 || rndRollKind(rec[2]) != 0 || (flagWords[1] & mask)) {
            return rec[1];
        }
        break;
    }
    return key;
}

PositionObject *RgDispModelFindByKey(s32 mode);

s32 stateSave(StateSaveImage *saveImage) {
    PositionObject *positionObject;
    s32 savedIndex;
    s32 savedCount;

    positionObject = RgDispModelFindByKey(0);
    memset(saveImage, 0, 0xA40);
    saveImage->saveTag = (s16) GAME_LOOP_BLOCK->valueSlotId;
    if (positionObject != 0) {
        saveImage->positionX = positionObject->x;
        saveImage->positionY = positionObject->y;
        saveImage->positionZ = positionObject->z;
        saveImage->positionW = positionObject->subobject->w;
    }
    savedIndex = gSaveStateIndex;
    saveImage->saveStateIndex = savedIndex;
    bcopy(gSaveBitmapA, saveImage->bitmapA, 0x80);
    bcopy(gSaveFlagBytes, saveImage->saveFlagBytes, 0x20);
    bcopy(gSaveWordTable, saveImage->saveWordTable, 0x200);
    bcopy(gSaveBitmapB, saveImage->bitmapB, 0x80);
    bcopy(gInventoryTable, saveImage->inventoryTable, 0x6C0);
    savedCount = gInventoryMoney;
    saveImage->money = savedCount;
    bcopy(D_0031A560, saveImage->tail, 0x44);
    return 1;
}

s32 stateRestore(StateSaveImage *saveImage) {
    s32 savedIndex;
    s32 savedCount;

    savedIndex = saveImage->saveStateIndex;
    gSaveStateIndex = savedIndex;
    bcopy(saveImage->bitmapA, gSaveBitmapA, 0x80);
    bcopy(saveImage->saveFlagBytes, gSaveFlagBytes, 0x20);
    bcopy(saveImage->saveWordTable, gSaveWordTable, 0x200);
    bcopy(saveImage->bitmapB, gSaveBitmapB, 0x80);
    bcopy(saveImage->inventoryTable, gInventoryTable, 0x6C0);
    savedCount = saveImage->money;
    gInventoryMoney = savedCount;
    bcopy(saveImage->tail, D_0031A560, 0x44);
    return 1;
}

s32 ioRpcQueryValue(s32 queryValue);
void ioRpcSendNotify(void);

/* Reset the game-loop runtime state that tracks RPC query results and per-session flags. */
s32 func_001B97F0(void) {
    GameLoopBlock *s = GAME_LOOP_BLOCK;

    ioRpcSendNotify();
    s->firstStreamAddress = ioRpcQueryValue(0x40800);
    s->streamAddress = ioRpcQueryValue(0x1E800);
    s->firstStreamSize = 0;
    s->streamSize = 0;
    /* store order 0x1A0 before 0x198 reproduces the original scheduling */
    s->secondStreamName[0] = 0;
    s->firstStreamName[0] = 0;
    return 1;
}

/* Stream loader (the 0x001B9850 onwards): state kept in gGameLoopRuntimeStorage (struct in main/tu065.h). */
extern char *vmStreamHandles[];

s32 seBankBusy(s32 mode);
s32 ioRpcFetchBlock(s32 source, s32 target, s32 size);
s32 func_001B9BF0(void);

#define STREAM_PATH_BUFFER 0x980800
#define STREAM_FIRST_DEST 0x990000
#define SOUND_BANK_STREAM 0x110
/* sound_driver.c declares the bank address as a pointer; this file passes it as s32. */
void seBankInstall(s32 soundId, s32 bankAddress);
s32 vmHandleTableGet(u32 streamNumber);

#define STREAM_PATH_TYPE 0x5010000
#define CD_CHANNEL_STREAM 2
#define STREAM_LOAD_BUFFER 0x9D8000

char *strcpy(char *dst, const char *src);
s32 ioRpcPostRecord(s32 command, s32 firstOperand, s32 secondOperand);
#define STREAM_SECOND_DEST 0xA50000
#define STREAM_MPEG_NAME 0x980C00

/* Requests the CD read of the stream named in the state block (first slot) and of the MPEG
   audio companion (second slot) when they changed, then posts each loaded record. */
s32 func_001B9850(void) {
    struct CdFileRequest request;
    GameStateBlock *state = stateBlockGet();
    char *streamName;
    s32 handle;
    /* Assigned once: a single-assignment pointer lets the scheduler keep the flag word apart
       from the request on the stack (re-assigning it, as the second slot would, does not). */
    GameLoopBlock *runtime = GAME_LOOP_BLOCK;

    xglCdFileRequestClear(&request);
    request.channel = CD_CHANNEL_STREAM;
    request.path = (const char *) STREAM_PATH_BUFFER;
    /* The stream names are the second and third effect records of the committed lists. */
    streamName = (char *) &state->committedRecord.effectRecords[1];
    runtime->loopFlags &= ~LOOP_FLAG_STREAM_LOADED;
    if (*streamName == 0) {
        runtime->firstStreamName[0] = 0;
    } else if (strcmp(streamName, runtime->firstStreamName) != 0) {
        func_001B6FF8((char *) STREAM_PATH_BUFFER, STREAM_PATH_TYPE, streamName);
        request.fileBuffer = (void *) STREAM_FIRST_DEST;
        if (xglCdReadRecordPrepare(&request) != 0) {
            strcpy(runtime->firstStreamName, streamName);
            runtime->firstStreamSize = xglCdGetFileSizeForward((char *) STREAM_PATH_BUFFER);
            xglCdWaitQueueDrain(CD_CHANNEL_STREAM, 1, 0);
            ioRpcPostRecord(runtime->firstStreamAddress, (s32) request.fileBuffer, runtime->firstStreamSize);
        }
    } else {
        runtime->loopFlags |= LOOP_FLAG_STREAM_LOADED;
    }
    if (*streamName != 0) {
        /* A second pointer for the companion slot: the original re-derives the block address here. */
        GameLoopBlock *companion = GAME_LOOP_BLOCK;

        handle = vmHandleTableGet(companion->cursorEntryId) /* the cursor entry id doubles as the stream handle index */;
        if (handle != 0) {
            sprintf((void *) STREAM_MPEG_NAME, D_005310A0, handle, (s32) streamName);
            if (strcmp((char *) STREAM_MPEG_NAME, companion->secondStreamName) != 0) {
                func_001B6FF8((char *) STREAM_PATH_BUFFER, STREAM_PATH_TYPE, (char *) STREAM_MPEG_NAME);
                request.fileBuffer = (void *) STREAM_SECOND_DEST;
                if (xglCdReadRecordPrepare(&request) != 0) {
                    strcpy(companion->secondStreamName, (char *) STREAM_MPEG_NAME);
                    companion->streamSize = xglCdGetFileSizeForward((char *) STREAM_PATH_BUFFER);
                    xglCdWaitQueueDrain(CD_CHANNEL_STREAM, 1, 0);
                    ioRpcPostRecord(companion->streamAddress, (s32) request.fileBuffer, companion->streamSize);
                }
            }
        }
    }
    return 1;
}

s32 vmHandleTableGet(u32 streamNumber) {
    if (!(streamNumber < 0x12U)) {
        return 0;
    }
    return (s32) vmStreamHandles[streamNumber];
}

s32 vmStreamPoll(s32 resetRequested)
{
  GameLoopBlock *vmStream = GAME_LOOP_BLOCK;
  XcDataSection *fetchedPayload;
  s32 ready;
  void *fetchRequestId;
  ready = vmStream->firstStreamName[0] != 0;
  if ((vmStream->streamSize != 0) && (ready != 0))
  {
    ioRpcFetchBlock(vmStream->streamAddress, STREAM_SECOND_DEST, vmStream->streamSize);
    soundBankTagsSet(STREAM_SECOND_DEST, 0, (signed char *) vmStream->firstStreamName);
    while (seBankBusy(7) > 0)
    {
      xglSleep();
    }

  }
  if (resetRequested != 0)
  {
    func_001B9BF0();
  }
  fetchRequestId = poolBlockFindByTag(0, 1, POOL_TAG_ROSTER_CURSOR_PAYLOAD, -1);
  if (fetchRequestId != 0)
  {
    poolBlockTagWordGet(fetchRequestId, 0);
    if (((xcLocatePayload(&fetchedPayload, fetchRequestId) != 0) && (fetchedPayload->contentSize != 0)) && (ready != 0))
    {
      soundBankTagsSet(0, (s32) ((s8 *) fetchedPayload + fetchedPayload->contentOffset),
                       (signed char *) GAME_LOOP_BLOCK->firstStreamName);
      while (seBankBusy(0xE) > 0)
      {
        xglSleep();
      }

    }
  }
  return 1;
}

/* Starts loading the first stream into its destination unless nothing is queued or it is already loaded. */
/* The runtime block is read through the global directly: a local pointer changes the base register allocation. */
s32 func_001B9B88(s32 forceReload) {
    if (GAME_LOOP_BLOCK->firstStreamSize == 0) {
        return 1;
    }
    if (forceReload == 0 && (GAME_LOOP_BLOCK->loopFlags & LOOP_FLAG_STREAM_LOADED)) {
        return 1;
    }
    ioRpcFetchBlock(GAME_LOOP_BLOCK->firstStreamAddress, STREAM_FIRST_DEST, GAME_LOOP_BLOCK->firstStreamSize);
    seBankInstall(SOUND_BANK_STREAM, STREAM_FIRST_DEST);
    return 1;
}

/* pathBuffer is held in a register across the calls, as in the original. */
s32 func_001B9BF0(void) {
    struct CdFileRequest request;
    char *pathBuffer = (char *) STREAM_PATH_BUFFER;
    GameStateBlock *state = stateBlockGet();
    char *streamName;

    xglCdFileRequestClear(&request);
    request.channel = CD_CHANNEL_STREAM;
    request.path = pathBuffer;
    request.fileBuffer = (void *) STREAM_LOAD_BUFFER;
    streamName = (char *) &state->committedRecord.effectRecords[2];
    if (*streamName != 0) {
        func_001B6FF8(pathBuffer, STREAM_PATH_TYPE, streamName);
        if (xglCdReadRecordPrepare(&request) != 0) {
            xglCdWaitQueueDrain(2, 1, 0);
            seBankInstall(SOUND_BANK_STREAM, (s32) request.fileBuffer);
            return 1;
        }
    }
    return 0;
}

/* Data of the stream loader and the key-roll table (their externs are above). */
s32 gKeyRollRecords[] = {
    0x02000001, 0x02000007, 1,
    0x02000002, 0x02000007, 1,
    0x02000003, 0x02000007, 1,
    0x02000004, 0x02000007, 1,
    0x02000005, 0x02000007, 1,
    0x02000006, 0x02000007, 1,
    0x02000008, 0x02000007, 1,
    0x02000009, 0x02000007, 1,
    0x0200000c, 0x02000007, 1,
    0x0200000e, 0x02000007, 1,
    0x02000010, 0x02000017, 5,
    0x02000011, 0x02000017, 5,
    0x02000012, 0x02000017, 5,
    0x02000013, 0x02000017, 5,
    0x02000014, 0x02000017, 5,
    0x02000015, 0x02000017, 5,
    0x02000016, 0x02000017, 5,
    0x02000018, 0x02000019, 3,
    0x0200001a, 0x0200001c, 7,
    0x0200001b, 0x0200001c, 7,
    0x0200001e, 0x02000020, 2,
    0x0200001f, 0x02000020, 2,
    0x02000021, 0x02000022, 6,
    0x02000023, 0x02000022, 6,
    0x02000024, 0x02000025, 4,
    0x02000026, 0x02000045, 10,
    0x02000027, 0x02000045, 10,
    0x02000028, 0x02000045, 10,
    0, 0, 0,
};

/* Stream names of the second data section (tu282.c); the NULL entries have no stream. */
extern char D_00550908[];
extern char D_005508F0[];
extern char D_005508F8[];
extern char D_00550900[];
extern char D_00550910[];
extern char D_00550918[];
extern char D_00550920[];
extern char D_00550928[];
extern char D_00550930[];
extern char D_00550938[];
extern char D_00550940[];
extern char D_00550948[];
extern char D_00550950[];
extern char D_00550958[];

char *vmStreamHandles[] = {
    0,
    D_00550958,
    D_00550950,
    D_00550948,
    D_00550940,
    D_00550938,
    D_00550930,
    D_00550928,
    D_00550920,
    D_00550918,
    D_00550910,
    0,
    0,
    D_00550908,
    D_00550900,
    D_005508F8,
    D_005508F0,
    0,
};

u16 gDecodeSlotWords[] = { 0, 0 };

s32 gSaveStateIndex = 0;
int gInventoryMoney = 0;
char D_00550968[4] = "AI";
