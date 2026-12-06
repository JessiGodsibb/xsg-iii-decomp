#include "common.h"
#include "main/xc_decode.h"
#include "main/srs.h"
#include "main/tu054.h"
#include "main/tu055.h"
#include "main/tu059.h"

typedef unsigned char u8;
typedef int s32;
typedef unsigned int u32;

s32 srsStartResourceLoad(s32, s32);

s32 func_001B86F0(s32 key);
s32 func_001B8780(s32 key, s32 value);
s32 func_001B88B0(s32 commandParam);
s32 func_001B8960(EffectLookupLists *table);
void mailboxSubmitCommandParam(CdFileRequest *request);
void mailboxSubmitCommand(CdFileRequest *request);

/* Command key bases (0xCF04xxxx); the tag words stored in field 1 of a pool block are in include/main/tu055.h. */
#define CMD_KEY_TRIPLE_A 0xCF040000
#define CMD_KEY_TRIPLE_C 0xCF040100
#define CMD_KEY_TRIPLE_B 0xCF040200
#define SRS_EFFECT_KEY_SOUND_TYPE 0x30000000

/* Submits every key of the table; returns nonzero when all submissions succeeded. */
s32 func_001B8508(EffectLookupLists *table) {
    s32 failures = 0;
    s32 i;

    for (i = 0; i < table->pairCount; i++) {
        if (func_001B86F0(table->pairKeysA[i]) == 0) {
            failures++;
        }
        if (func_001B86F0(table->pairKeysB[i]) == 0) {
            failures++;
        }
    }
    if (table->mode < 3) {
        if (table->mode != 0) {
            for (i = 0; i < table->tripleCount; i++) {
                if (table->tripleKeysA[i] != 0) {
                    if (func_001B8780(i + CMD_KEY_TRIPLE_A, table->tripleKeysA[i]) == 0) {
                        failures++;
                    }
                    if (func_001B8780(i + CMD_KEY_TRIPLE_B, table->tripleKeysB[i]) == 0) {
                        failures++;
                    }
                    if (func_001B8780(i + CMD_KEY_TRIPLE_C, table->tripleKeysC[i]) == 0) {
                        failures++;
                    }
                }
            }
        }
    }
    for (i = 0; i < table->listCountA; i++) {
        if (func_001B86F0(table->listKeysA[i]) == 0) {
            failures++;
        }
    }
    for (i = 0; i < table->matchIdCount; i++) {
        if (func_001B86F0(table->matchIds[i]) == 0) {
            failures++;
        }
    }
    if (func_001B8960(table) != 0) {
        return failures == 0;
    }
    for (i = 0; i < table->effectIndexCount; i++) {
        if (func_001B88B0(table->effectIndexes[i]) == 0) {
            failures++;
        }
    }
    return failures == 0;
}

/* Submits a type-0 command for the given key unless it is already pending; returns 0 only if no command handle was obtained. */
s32 func_001B86F0(s32 key) {
    XcLoadCommand command;
    void *commandHandle;

    if (key == 0) {
        return 1;
    }
    if (xglCdReadQueueContains(0, key) != 0) {
        return 1;
    }
    if (poolBlockFindByTag(0, 0, key, -1) != 0) {
        return 1;
    }
    xcBlockClear(&command);
    command.channel = 0;
    command.key = key;
    commandHandle = xcLoadToPool(&command);
    if (commandHandle == 0) {
        return 0;
    }
    poolBlockTagWordSet(commandHandle, 1, POOL_TAG_COMMAND_SUBMIT);
    return 1;
}

/* Submits a command that replaces the pending entry of one key with a new value; returns nonzero on success. */
s32 func_001B8780(s32 key, s32 value) {
    XcLoadCommand command;
    void *handle;
    s32 submitted;

    if (value == 0) {
        return 1;
    }
    if (xglCdReadQueueContains(0, value) != 0) {
        return 1;
    }
    handle = poolBlockFindByTag(0, 1, key, -1);
    if (handle != 0) {
        if (poolBlockTagWordGet(handle, 0) == value) {
            return 1;
        }
    } else if (poolBlockFindByTag(0, 0, value, -1) != 0) {
        return 1;
    }
    xcBlockClear(&command);
    command.channel = 0;
    command.key = value;
    handle = poolBlockFindByTag(0, 1, key, -1);
    if (handle == 0) {
        handle = xcLoadToPool(&command);
        if (handle != 0) {
            poolBlockTagWordSet(handle, 1, POOL_TAG_COMMAND_REPLACE);
        }
        submitted = handle != 0;
    } else {
        command.buffer = handle;
        command.flags = 1;
        submitted = xcLoadFile(&command);
        if (submitted != 0) {
            poolBlockTagWordSet(handle, 0, value);
        }
    }
    return submitted != 0;
}

/* Queues a CD read for an effect, completing through mailboxSubmitCommandParam. */
s32 func_001B88B0(s32 commandParam) {
    CdFileRequest fileRequest;

    const char *effectPath = (const char *)srsEffectPrepare(commandParam);
    xglCdFileRequestClear(&fileRequest);
    fileRequest.path = effectPath;
    fileRequest.callbackParam = commandParam;
    fileRequest.callback = (void (*)(void *))mailboxSubmitCommandParam;
    fileRequest.channel = 0;
    return xglCdReadRecordAllocate(&fileRequest) != 0;
}

void mailboxSubmitCommandParam(CdFileRequest *request) {
    srsStartResourceLoad((s32) request->fileBuffer, 0);
    poolBlockTagWordSet(request->fileBuffer, 1, POOL_TAG_EFFECT_PARAM);
    poolBlockTagWordSet(request->fileBuffer, 2, request->callbackParam);
}

/* Queues a CD read for the effect keyed by the table, completing through mailboxSubmitCommand. */
s32 func_001B8960(EffectLookupLists *table) {
    CdFileRequest fileRequest;

    const char *effectPath = (const char *)srsEffectPrepare(table->effectKey | SRS_EFFECT_KEY_SOUND_TYPE);
    xglCdFileRequestClear(&fileRequest);
    fileRequest.path = effectPath;
    fileRequest.callback = (void (*)(void *))mailboxSubmitCommand;
    fileRequest.channel = 0;
    return xglCdReadRecordAllocate(&fileRequest) != 0;
}

void mailboxSubmitCommand(CdFileRequest *request) {
    srsStartResourceLoad((s32) request->fileBuffer, 0);
    poolBlockTagWordSet(request->fileBuffer, 1, POOL_TAG_EFFECT);
}
