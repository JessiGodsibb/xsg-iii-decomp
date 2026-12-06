#include "common.h"
#include "main/tu054.h"
#include "main/control_entry.h"
#include "main/xgl_font.h"
#include "main/tu055.h"
#include "main/runtime.h"

#define CD_READ_QUEUE_SIZE 64 /* entries per channel in gXglCdReadQueue */
#define CD_READ_ALL_CHANNELS 3 /* unit value meaning "search channels 0..2" */

extern void *memset(void *destination, int value, unsigned int count);
static struct CdFileRequest gXglCdReadQueue[3][64];
static int gXglCdReadQueueTail[4];
static int gXglCdReadQueueHead[4];
static int gXglCdReadQueuedCount[4];

void xglCdReadQueueClear(void) {
    memset(gXglCdReadQueue, 0, sizeof(gXglCdReadQueue));
    memset(gXglCdReadQueueTail, 0, CD_READ_ALL_CHANNELS * sizeof(int));
    memset(gXglCdReadQueueHead, 0, CD_READ_ALL_CHANNELS * sizeof(int));
    memset(gXglCdReadQueuedCount, 0, CD_READ_ALL_CHANNELS * sizeof(int));
}

typedef int s32;
void xglCdFileRequestClear(struct CdFileRequest *fileRequest) {
    memset(fileRequest, 0, sizeof(CdFileRequest));
}

s32 xglCdReadQueueAdd(struct CdFileRequest *fileRequest);
char *strncpy(char *destination, const char *source, s32 count);

s32 xglCdReadRecordPrepare(struct CdFileRequest *fileRequest) {
    strncpy(fileRequest->name, fileRequest->path, sizeof(fileRequest->name));
    fileRequest->name[sizeof(fileRequest->name) - 1] = 0;
    if (xglCdGetAlignedFileSize(fileRequest->name) < 0) {
        return 0;
    }
    return xglCdReadQueueAdd(fileRequest);
}


void *xglCdReadRecordAllocate(struct CdFileRequest *fileRequest) {
    s32 fileSize;
    void *fileBuffer;

    fileSize = xglCdGetAlignedFileSize(fileRequest->path);
    if (fileSize < 0) {
        return 0;
    }
    fileBuffer = poolBlockAlloc(fileSize);
    if (fileBuffer == 0) {
        return 0;
    }
    fileRequest->fileBuffer = fileBuffer;
    if (xglCdReadRecordPrepare(fileRequest) != 0) {
        return fileBuffer;
    }
    poolBlockFree(fileBuffer);
    return 0;
}

/* Pumps the CD control loop while xglCdReadQueuedCount(channel) reports queued requests; debugPrint selects the
   on-screen debug line and sleep, otherwise the CD control thread runs. callback, if set, is called first. */
void xglCdControlThread(void);
s32 xglCdReadQueuedCount(s32 slot);

void xglCdWaitQueueDrain(s32 channel, s32 debugPrint, void (*callback)(s32)) {
    s32 remaining;

    for (;;) {
        remaining = xglCdReadQueuedCount(channel);
        if (remaining == 0) {
            break;
        }
        if (callback != 0) {
            callback(remaining);
        }
        if (debugPrint != 0) {
            xglFontDebugPrintf(0xF0, 0x20, "%2d", remaining);
            xglSleep();
        } else {
            xglCdControlThread();
        }
    }
}


s32 xglCdGetAlignedFileSize(const char *path) {
    s32 fileSize;

    fileSize = xglCdGetFileSizeForward(path);
    if (fileSize >= 0) {
        fileSize = (fileSize + 0x7FF) & ~0x7FF;
    }
    return fileSize;
}

s32 xglCdGetFileSize(const char *path);

s32 xglCdGetFileSizeForward(const char *path) {
    return xglCdGetFileSize(path);
}

/* Drops the queued requests of one channel (slot 0..2) or of all three (slot 3), then cancels the read in
   progress; returns the number of requests dropped. The unsigned switch selector forces the dispatch order. */
extern void xglCdReadCancel(int immediate);
s32 func_001B6018(s32 slot) {
    s32 count;
    switch ((unsigned int)slot) {
    case 0: case 1: case 2:
        count = gXglCdReadQueuedCount[slot];
        gXglCdReadQueueHead[slot] = gXglCdReadQueueTail[slot];
        gXglCdReadQueuedCount[slot] = 0;
        break;
    case 3:
        count = func_001B6018(0);
        count += func_001B6018(1);
        count += func_001B6018(2);
        break;
    default:
        return 0;
    }
    xglCdReadCancel(1);
    return count;
}


/* Sum of the queued-request counts: one channel for slot 0..2, all three channels for any other slot. */
s32 xglCdReadQueuedCount(s32 slot) {
    s32 total;
    s32 i;

    if ((unsigned int)slot < 3) {
        return gXglCdReadQueuedCount[slot];
    }
    total = 0;
    for (i = 0; i < 3; i++) {
        total += gXglCdReadQueuedCount[i];
    }
    return total;
}


/* Returns 1 when a queued request (after the one currently being read) carries
 * the nonzero key, searching one channel or, for CD_READ_ALL_CHANNELS, all three. */
int xglCdReadQueueContains(int unit, int key) {
    int remaining;
    int head;
    struct CdFileRequest *request;

    switch ((unsigned int)unit) {
    case 0: case 1: case 2:
        remaining = gXglCdReadQueuedCount[unit];
        head = gXglCdReadQueueHead[unit];
        for (remaining--; remaining > 0; remaining--) {
            request = &gXglCdReadQueue[unit][head];
            /* Separate increment and wrap: the combined (head + 1) & mask form
             * allocates a second register for the incremented index. */
            head++;
            head &= CD_READ_QUEUE_SIZE - 1;
            if (request->requestKey != 0 && request->requestKey == key) {
                return 1;
            }
        }
        break;
    case CD_READ_ALL_CHANNELS:
        if (xglCdReadQueueContains(0, key) || xglCdReadQueueContains(1, key) || xglCdReadQueueContains(2, key)) {
            return 1;
        }
        break;
    }
    return 0;
}

s32 xglCdReadQueueService(void);

s32 xglCdReadQueueAdd(struct CdFileRequest *fileRequest) {
    extern s32 xglCdReadQueueService();
    s32 *queuedCountPtr;
    s32 *head_ptr;
    s32 next_head;
    s32 channel;
    s32 nextQueuedCount;
    s32 head;

    if (xglCdReadQueuedCount(fileRequest->channel) == 0x40) {
        return 0;
    }
    channel = fileRequest->channel;
    head = gXglCdReadQueueTail[channel];
    bcopy(fileRequest, &gXglCdReadQueue[channel][head], sizeof(CdFileRequest));
    head_ptr = &gXglCdReadQueueTail[fileRequest->channel];
    queuedCountPtr = &gXglCdReadQueuedCount[fileRequest->channel];
    next_head = (*head_ptr + 1) & (CD_READ_QUEUE_SIZE - 1);
    nextQueuedCount = *queuedCountPtr + 1;
    *head_ptr = next_head;
    *queuedCountPtr = nextQueuedCount;
    if (xglCdReadQueuedCount(3) < 2) {
        xglCdReadQueueService();
    }
    return 1;
}

s32 xglCdReadQueueService(void) {
    s32 started;

    started = xglCdReadChannelNext(2);
    if (started == 0) {
        started = xglCdReadChannelNext(0);
        if (started == 0) {
            started = xglCdReadChannelNext(1);
        }
    }
    return started;
}

extern void func_001B6418(int event, int value, int tag);
extern void xglCdSetReadTag(int value);
extern int xglCdReadFile(const char *name, void *fileBuffer, int mode, void (*notify)(int, int, int));

int xglCdReadChannelNext(int channel)
{
    int *head;
    struct CdFileRequest *fileRequest;

    if (xglCdReadQueuedCount(channel) == 0) {
        return 0;
    }
    head = &gXglCdReadQueueHead[channel];
    fileRequest = &gXglCdReadQueue[channel][*head];
    xglCdSetReadTag((channel << 16) | *head);
    xglCdReadFile(fileRequest->name, fileRequest->fileBuffer, 1, func_001B6418);
    *head = (*head + 1) & (CD_READ_QUEUE_SIZE - 1);
    return 1;
}

/* CD read completion handler: for event 4 (read done) runs the request's callback, drops one queued request
   of its channel and starts the next one. tag packs the channel (high half) and the queue slot (low half).
   The request is looked up inside the count check, which fixes the register allocation. */
void func_001B6418(int event, int value, int tag) {
    if (event == 3) {
        return;
    }
    if (event < 4) {
        return;
    }
    if (event == 4) {
        int channel = tag >> 16;
        int index = tag & 0xFFFF;

        if (gXglCdReadQueuedCount[channel] > 0) {
            struct CdFileRequest *fileRequest = &gXglCdReadQueue[channel][index];

            if (fileRequest->callback != 0) {
                fileRequest->callback(fileRequest);
            }
            gXglCdReadQueuedCount[channel]--;
        }
        xglCdReadQueueService();
    }
}

/* .bss, autobss: the uninitialized data of this file, in address order. */
static struct CdFileRequest gXglCdReadQueue[3][64];
static int gXglCdReadQueueTail[4];
static int gXglCdReadQueueHead[4];
static int gXglCdReadQueuedCount[4];
