#include "common.h"
#include "main/xgl_debug_file_004.h"
#include "main/runtime.h"
#include "main/tu055.h"
#include "main/tu054.h"
#include "main/xc_decode.h"
#include "main/assert_fail.h"
#include "shared.h"

void *memset(void *s, int c, unsigned int n);

#define XC_HEADER_MAGIC 0x6358

/* The header of one XC block: the magic word, a version word that must be 1, and a flag at +0x0C that selects the long payload at +0x40. */
typedef struct XcBlockEnvelope {
    u16 magic;                          /* +0x00: XC_HEADER_MAGIC */
    u16 version;                        /* +0x02 */
    s32 copyLength;                 /* +0x04: copied to the stream length */
    unsigned char unmodeled_08[4];
    s16 useLongForm;                  /* +0x0C: nonzero selects longFormPayload */
    unsigned char unmodeled_0E[2];
    unsigned char shortFormPayload[0x30];        /* +0x10: the short payload */
    unsigned char longFormPayload[0];       /* +0x40: the long payload */
} XcBlockEnvelope;

/* A stream copy request: source and destination pointers, the byte count, and the copied count written back at +0x10. */
typedef struct XcStream {
    u8 *sourceAddress;                            /* +0x00 */
    s32 copyLength;                          /* +0x04 */
    u8 *destinationAddress;                            /* +0x08 */
    s32 unk_0C; /* passed from the request to the decoder's stream; use not known */
    s32 copied;                         /* +0x10 */
} XcStream;

/* One 0x14-byte entry of the key table at D_003DFE78: a masked key, a string table indexed by the low 16 bits of a key, and the largest valid index. */
typedef struct XcKeyRecord {
    u32 key;                        /* +0x00: key bits selected by XC_KEY_ID_MASK */
    const char **indexedTable;      /* +0x04: string table; entry 0 is the key's prefix */
    const char *suffix;             /* +0x08: appended after the name; returned by func_001B6EB8 */
    s16 maxIndex;                   /* +0x0C: xcKeyRecordName accepts it, func_001B6CA8's search stops before it */
    unsigned char unmodeled_0E[2];  /* +0x0E */
    s32 appendText;                    /* +0x10: nonzero appends the packed text in func_001B6E18 */
} XcKeyRecord;

extern XcKeyRecord D_003DFE78[];

#define XC_KEY_RECORD_COUNT 0x26
#define XC_KEY_ID_MASK 0x7FFF0000
#define XC_KEY_INDEX_MASK 0xFFFF

extern const char *D_003DC5C0[];
extern const char *D_003DCB58[];
extern const char *D_003DCFC8[];

#define XC_TABLE_END 284

static char D_00557848[64];
extern const char D_005505C8[];

const char D_005505C8[4] = "";
const char D_005505D0[4] = ".t";


/* Copies the table at D_003DC5C0 into D_003DCB58 and D_003DCFC8, skipping entry 0. */
void xcLoadTablesReset(void) {
    u32 i;

    for (i = 1; i < XC_TABLE_END; i++) {
        D_003DCB58[i] = D_003DC5C0[i];
        D_003DCFC8[i] = D_003DC5C0[i];
    }
}

/* Prints the movie-play label for a key into D_00557848 via sprintf (the table string at the key and the suffix, with defaults for missing entries) and returns the buffer. */
char *func_001B6C28(u32 key) {
    char *name = (char *)xcKeyRecordName(key);
    char *extra = (char *)func_001B6EB8(key);

    sprintf(D_00557848, "\033[33m$%08X[%s%s]\033[m", key, name ? name : "Unknown", extra ? extra : D_005505C8);
    return D_00557848;
}


/* Searches the key-table records (every record when key is 0, else the one whose key matches) for a table string at index 1 or later equal to name, and returns that record key plus the index; 0 when none is found or the "NULL" check fails. */
int func_001B6CA8(const char *name, unsigned int key) {
    XcKeyRecord *record;
    s32 i;
    u32 n;

    if (name == 0) {
        return 0;
    }
    if (strcasecmp(name, "NULL") == 0) {
        return 0;
    }
    for (n = 0; n < XC_KEY_RECORD_COUNT; n++) {
        record = &D_003DFE78[n];
        if (key == 0 || record->key == key) {
            for (i = 1; i < record->maxIndex; i++) {
                if (strcmp(record->indexedTable[i], name) == 0) {
                    return record->key + i;
                }
            }
        }
    }
    return 0;
}

/* Looks up the record whose key matches the id bits of key and returns its table string at the index in the low 16 bits; 0 when key is 0, unmatched or past maxIndex. */
char *xcKeyRecordName(int key) {
    u32 id = key & XC_KEY_ID_MASK;
    s32 index = key & XC_KEY_INDEX_MASK;
    u32 i;
    XcKeyRecord *record;

    if (key == 0) {
        return 0;
    }
    for (i = 0; i < XC_KEY_RECORD_COUNT; i++) {
        record = &D_003DFE78[i];
        if (record->key == id) {
            if (record->maxIndex < index) {
                return 0;
            }
            return (char *)record->indexedTable[index];
        }
    }
    return 0;
}

static char D_00557888[64];
char *strcpy(char *destination, const char *source);
char *strcat(char *destination, const char *source);
void *xcMpeg2PlayPacked(void);

/* Copies the first string of the key record's table into D_00557888 and appends the packed text when the record flag at +0x10 is set; returns the buffer, or 0 when key is 0 or unmatched. */
char *func_001B6E18(unsigned int key) {
    u32 id = key & XC_KEY_ID_MASK;
    u32 i;
    XcKeyRecord *record = D_003DFE78;
    char *result = 0;
    char *buffer;

    if (key == 0) {
        return result;
    }
    for (i = 0; i < XC_KEY_RECORD_COUNT; i++) {
        if (record->key == id) {
            buffer = D_00557888;
            strcpy(buffer, record->indexedTable[0]);
            if (record->appendText != 0) {
                strcat(buffer, (char *)xcMpeg2PlayPacked());
            }
            return buffer;
        }
        record++;
    }
    return result;
}

/* Returns the suffix word of the key-table record whose key matches the id bits of key; 0 when key is 0 or unmatched. */
int func_001B6EB8(unsigned int key) {
    u32 id = key & XC_KEY_ID_MASK;
    u32 i;
    XcKeyRecord *record;

    if (key == 0) {
        return 0;
    }
    record = D_003DFE78;
    for (i = 0; i < XC_KEY_RECORD_COUNT; i++) {
        if (record->key == id) {
            return (int)record->suffix;
        }
        record++;
    }
    return 0;
}

/* Writes the name for key into buffer: the record's first string, the packed text when its flag at +0x10 is set, the table string at the key's low 16 bits, then the record's suffix string. Returns buffer, or 0 when key is 0, unmatched or past maxIndex. */
s32 func_001B6F18(char *buffer, s32 key) {
    s32 index = key & XC_KEY_INDEX_MASK;
    u32 i;
    XcKeyRecord *record;

    buffer[0] = 0;
    if (key == 0) {
        return 0;
    }
    record = D_003DFE78;
    for (i = 0; i < XC_KEY_RECORD_COUNT; i++) {
        if (record->key == (key & XC_KEY_ID_MASK)) {
            if (record->maxIndex < index) {
                return 0;
            }
            strcpy(buffer, record->indexedTable[0]);
            if (record->appendText != 0) {
                strcat(buffer, (char *)xcMpeg2PlayPacked());
            }
            strcat(buffer, record->indexedTable[index]);
            strcat(buffer, record->suffix);
            return (s32)buffer;
        }
        record++;
    }
    return 0;
}

/* Writes the name for key into buffer: the record's first string, the packed text when its flag at +0x10 is set, then suffix and the record's suffix string. Returns buffer, or 0 when key is 0 or unmatched or past maxIndex. */
int func_001B6FF8(char *buffer, int key, char *suffix) {
    u32 id = key & XC_KEY_ID_MASK;
    s32 index = key & XC_KEY_INDEX_MASK;
    u32 i;
    XcKeyRecord *record;

    buffer[0] = 0;
    if (key == 0) {
        return 0;
    }
    record = D_003DFE78;
    for (i = 0; i < XC_KEY_RECORD_COUNT; i++) {
        if (record->key == id) {
            if (record->maxIndex < index) {
                return 0;
            }
            strcpy(buffer, record->indexedTable[0]);
            if (record->appendText != 0) {
                strcat(buffer, (char *)xcMpeg2PlayPacked());
            }
            strcat(buffer, suffix);
            strcat(buffer, record->suffix);
            return (s32)buffer;
        }
        record++;
    }
    return 0;
}

void xcBlockClear(void *clearedBlock) {
    memset(clearedBlock, 0, 0x18);
}

void xcObjectReleaseNotify(CdFileRequest *request);
void xcRunCompletionCallback(CdFileRequest *request);

/* Queues a read of the file named by command->key into command->buffer. Returns 0 when the key has no name, else the
 * result of xglCdReadRecordPrepare. */
int xcLoadFile(XcLoadCommand *command) {
    char name[0x80];
    CdFileRequest request;

    if (func_001B6F18(name, command->key) == 0) {
        return 0;
    }
    xglCdFileRequestClear(&request);
    request.channel = command->channel;
    request.path = name;
    request.fileBuffer = command->buffer;
    request.callback = (command->flags & XC_LOAD_FLAG_RELEASE_NOTIFY) ? (void (*)(void *))xcObjectReleaseNotify
                                              : (void (*)(void *))xcRunCompletionCallback;
    request.callbackParam = command->callbackParam;
    request.requestFlags = command->flags;
    request.requestKey = command->key;
    request.ownerBuffer = (s32)command->buffer;
    request.completionCallback = command->completionCallback;
    return xglCdReadRecordPrepare(&request);
}

/* Like xcLoadFile, but into a pool block allocated for the file. Returns the block, or 0 when the name, size,
 * allocation or queueing fails. */
void *xcLoadToPool(XcLoadCommand *command) {
    char name[0x80];
    CdFileRequest request;
    void *fileBuffer;
    s32 fileSize;

    if (func_001B6F18(name, command->key) == 0) {
        return 0;
    }
    fileSize = xglCdGetAlignedFileSize(name);
    if (fileSize < 0) {
        return 0;
    }
    fileBuffer = poolBlockAlloc(fileSize);
    if (fileBuffer == 0) {
        return 0;
    }
    xglCdFileRequestClear(&request);
    request.channel = command->channel;
    request.path = name;
    request.fileBuffer = fileBuffer;
    request.callback = (void (*)(void *))xcObjectReleaseNotify;
    request.callbackParam = command->callbackParam;
    request.requestFlags = command->flags;
    request.requestKey = command->key;
    request.ownerBuffer = (s32)fileBuffer;
    request.completionCallback = command->completionCallback;
    if (xglCdReadRecordPrepare(&request) == 0) {
        poolBlockFree(fileBuffer);
        return 0;
    }
    return fileBuffer;
}

static unsigned char gXcMpeg2OutputBuffer[8];

void *xcMpeg2PlayPacked(void) {
    u32 packed;

    packed = xglGetLanguageCode(0);
    sprintf(gXcMpeg2OutputBuffer, "%c%c\\", packed, (packed >> 8) & 0xFFFF);
    return gXcMpeg2OutputBuffer;
}

void xcRunCompletionCallback(CdFileRequest *request) {
    void (*completionCallback)();

    completionCallback = request->completionCallback;
    if (completionCallback != 0) {
        completionCallback();
    }
}

void xcObjectReleaseNotify(CdFileRequest *request) {
    void (*completionCallback)();

    poolBlockTagWordSet((void *)request->ownerBuffer, 0, request->requestKey);
    completionCallback = request->completionCallback;
    if (completionCallback != 0) {
        completionCallback(request);
    }
}

s32 func_001B7480(XcStream *stream);

s32 xcLocatePayload(void **selectedPayload, XcBlockEnvelope *envelope);
s32 xcStreamCopy(XcStream *stream);
s32 xcRunDecoder(XcStream *stream);
s32 func_001B7558(XcStream *stream);
s32 func_001B7620(XcStream *stream);

#define XC_VERSION_COPY 0x0001
#define XC_VERSION_LZ_12BIT 0x0101
#define XC_VERSION_DECODER 0x0201
#define XC_VERSION_LZ_16BIT 0x0301
#define XC_VERSION_LZ_TWO_BIT 0x0401
#define XC_LZ_LITERAL_FLAG 0x80 /* flag-byte bit (MSB first) that marks a literal byte; also selects a short form */

/* XC header dispatcher: validates the envelope at request->sourceAddress, builds a local stream (payload, length, destination) and runs the decoder selected by the envelope version; the copied count goes to request->copied and the decoder's result is returned (0 for a bad header or unknown version). */
s32 func_001B7330(XcStream *request) {
    XcBlockEnvelope *envelope;
    XcStream stream;
    s32 result;

    envelope = (XcBlockEnvelope *)request->sourceAddress;
    if (envelope->magic != XC_HEADER_MAGIC) {
        return 0;
    }
    xcLocatePayload((void **)&stream.sourceAddress, envelope);
    stream.copyLength = envelope->copyLength;
    stream.destinationAddress = request->destinationAddress;
    stream.unk_0C = request->unk_0C;
    stream.copied = 0;
    switch (envelope->version) {
    case XC_VERSION_COPY:
        result = xcStreamCopy(&stream);
        break;
    case XC_VERSION_LZ_12BIT:
        result = func_001B7480(&stream);
        break;
    case XC_VERSION_DECODER:
        result = xcRunDecoder(&stream);
        break;
    case XC_VERSION_LZ_16BIT:
        result = func_001B7558(&stream);
        break;
    case XC_VERSION_LZ_TWO_BIT:
        result = func_001B7620(&stream);
        break;
    default:
        return 0;
    }
    request->copied = stream.copied;
    return result;
}

s32 xcStreamCopy(XcStream *stream) {
    s32 copyLength;
    s32 bytesRemaining;
    u8 *destinationCursor;
    u8 *sourceCursor;
    s32 copiedByte;

    copyLength = stream->copyLength;
    sourceCursor = stream->sourceAddress;
    destinationCursor = stream->destinationAddress;
    bytesRemaining = copyLength - 1;
    if (copyLength != 0) {
        do {
            copiedByte = *sourceCursor;
            sourceCursor += 1;
            bytesRemaining -= 1;
            *destinationCursor = copiedByte;
            destinationCursor += 1;
        } while (bytesRemaining != -1);
    }
    stream->copied = stream->copyLength;
    return 1;
}

/* LZ-style stream decoder with 12-bit back offsets: each flag byte gives eight items (MSB first). A set bit copies one literal byte; a clear bit reads two bytes holding a 4-bit length (high nibble, plus 3) and a 12-bit offset (0 ends the stream), then copies that many bytes from offset bytes back. The number of bytes written is stored at stream->copied. */
s32 func_001B7480(XcStream *stream) {
    u8 *source = stream->sourceAddress;
    u8 *destination = stream->destinationAddress;
    u32 flags;
    s32 offset;
    u8 *backSource;
    s32 written = 0;
    s32 bit;
    s32 length;

    for (;;) {
        flags = *source++;
        for (bit = 7; bit != -1; bit--) {
            if ((flags & XC_LZ_LITERAL_FLAG) != 0) {
                *destination++ = *source++;
                written++;
            } else {
                /* The first byte holds the length (high nibble) and the top four offset bits. */
                offset = *source++;
                length = (offset >> 4) + 3;
                offset = ((offset & 0xF) << 8) | *source++;
                if (offset == 0) {
                    stream->copied = written;
                    return 1;
                }
                written += length;
                backSource = destination - offset;
                while (length-- != 0) {
                    *destination++ = *backSource++;
                }
            }
            flags <<= 1;
        }
    }
}

s32 xcRunDecoder(XcStream *stream) {
    return func_001B7480(stream);
}

/* LZ-style stream decoder with 16-bit back offsets: each flag byte gives eight items (MSB first). A set bit copies one literal byte; a clear bit reads a count byte (0 ends the stream, otherwise length - 1) and a little-endian 16-bit offset, then copies count + 1 bytes from offset + 1 bytes back. The number of bytes written is stored at stream->copied. */
s32 func_001B7558(XcStream *stream) {
    u8 *source = stream->sourceAddress;
    u8 *destination = stream->destinationAddress;
    u32 flags;
    u32 offset;
    u8 *backSource;
    s32 written = 0;
    s32 bit;
    s32 length;

    for (;;) {
        flags = *source++;
        for (bit = 7; bit != -1; bit--) {
            if ((flags & XC_LZ_LITERAL_FLAG) != 0) {
                *destination++ = *source++;
                written++;
            } else {
                length = *source++;
                if (length == 0) {
                    stream->copied = written;
                    return 1;
                }
                offset = *source++;
                offset |= *source++ << 8;
                offset += 1;
                length++;
                written += length;
                backSource = destination - offset;
                while (length-- != 0) {
                    *destination++ = *backSource++;
                }
            }
            flags <<= 1;
        }
    }
}


/* LZ-style stream decoder with two-bit codes: each flag byte gives eight bits (MSB first). A set bit copies one literal byte. A clear bit is followed by a type bit: a set type bit reads two bytes whose high nibble plus 3 is the copy length and whose low 12 bits are the offset; a clear type bit reads a count byte (0 ends the stream, otherwise length - 1) and a little-endian 16-bit offset. The copy source is offset + 1 bytes back. The number of bytes written is stored at stream->copied. */
s32 func_001B7620(XcStream *stream) {
    u8 *source = stream->sourceAddress;
    u8 *destination = stream->destinationAddress;
    u32 flags;
    s32 offset;
    u8 *backSource;
    s32 written = 0;
    s32 bit;
    s32 length;

    for (;;) {
        flags = *source++;
        for (bit = 7; bit != -1; bit--) {
            if ((flags & XC_LZ_LITERAL_FLAG) != 0) {
                *destination++ = *source++;
                written++;
            } else {
                /* The next flag bit selects the short (12-bit offset) form. */
                flags <<= 1;
                bit--;
                if ((flags & XC_LZ_LITERAL_FLAG) != 0) {
                    /* The first byte holds the length (high nibble) and the top four offset bits. */
                    offset = *source++;
                    length = offset >> 4;
                    offset = (offset & 0xF) << 8;
                    offset |= *source++;
                    length += 3;
                } else {
                    length = *source++;
                    if (length == 0) {
                        stream->copied = written;
                        return 1;
                    }
                    offset = *source++;
                    offset |= *source++ << 8;
                    length++;
                }
                offset += 1;
                written += length;
                backSource = destination - offset;
                while (length-- != 0) {
                    *destination++ = *backSource++;
                }
            }
            flags <<= 1;
        }
    }
}


s32 xcLocatePayload(void **selectedPayload, XcBlockEnvelope *envelope)
{
  if (envelope == 0)
  {
    assertFailed("h", "xc_decode.euc.c", 0x17F);
  }
  if (envelope->magic != XC_HEADER_MAGIC)
  {
    *selectedPayload = 0;
    return 0;
  }
  *selectedPayload = (envelope->useLongForm != 0) ? envelope->longFormPayload : envelope->shortFormPayload;
  return envelope->version == 1;
}

/* .bss, autobss: the uninitialized data of this file, in address order. */
static char D_00557848[64];
static char D_00557888[64];
static unsigned char gXcMpeg2OutputBuffer[8];

/* .data: the name tables (pointers into the string pool of the other TUs) and the key records (XcKeyRecord). */
extern const char D_00528BB0[];
extern const char D_00528BA0[];
extern const char D_00528B90[];
extern const char D_00528B80[];
extern const char D_00528B70[];
extern const char D_00528B60[];
extern const char D_00528B50[];
extern const char D_00528B40[];
extern const char D_00528B30[];
extern const char D_00528B20[];
extern const char D_00528B10[];
extern const char D_00528B00[];
extern const char D_00528AF0[];
extern const char D_00528AE0[];
extern const char D_00528AD0[];
extern const char D_00528AC0[];
extern const char D_00528AB0[];
extern const char D_00528AA0[];
extern const char D_00528A90[];
extern const char D_00528A80[];
extern const char D_00528A70[];
extern const char D_00528A60[];
extern const char D_00528A50[];
extern const char D_00528A40[];
extern const char D_00528A30[];
extern const char D_00528A20[];
extern const char D_00528A10[];
extern const char D_00528A00[];
extern const char D_005289F0[];
extern const char D_005289E0[];
extern const char D_005289D0[];
extern const char D_005289C0[];
extern const char D_005289B0[];
extern const char D_005289A0[];
extern const char D_00528990[];
extern const char D_00528980[];
extern const char D_00528970[];
extern const char D_00528960[];
extern const char D_00528950[];
extern const char D_00528940[];
extern const char D_00528930[];
extern const char D_00528920[];
extern const char D_00528910[];
extern const char D_00528900[];
extern const char D_005288F0[];
extern const char D_005288E0[];
extern const char D_005288D0[];
extern const char D_005288C0[];
extern const char D_005288B0[];
extern const char D_005288A0[];
extern const char D_00528890[];
extern const char D_00528880[];
extern const char D_00528870[];
extern const char D_00528860[];
extern const char D_00528850[];
extern const char D_00528840[];
extern const char D_00528830[];
extern const char D_00528820[];
extern const char D_00528810[];
extern const char D_00528800[];
extern const char D_005287F0[];
extern const char D_005287E0[];
extern const char D_005287D0[];
extern const char D_005287C0[];
extern const char D_005287B0[];
extern const char D_005287A0[];
extern const char D_00528790[];
extern const char D_00528780[];
extern const char D_00528770[];
extern const char D_00528760[];
extern const char D_00528750[];
extern const char D_00528740[];
extern const char D_00528730[];
extern const char D_00528720[];
extern const char D_00528710[];
extern const char D_00528700[];
extern const char D_005286F0[];
extern const char D_005286E0[];
extern const char D_005286D0[];
extern const char D_005286C0[];
extern const char D_005286B0[];
extern const char D_005286A0[];
extern const char D_00528690[];
extern const char D_00528680[];
extern const char D_00528670[];
extern const char D_00528660[];
extern const char D_00528650[];
extern const char D_00528640[];
extern const char D_00528630[];
extern const char D_00528620[];
extern const char D_00528610[];
extern const char D_00528600[];
extern const char D_005285F0[];
extern const char D_005285E0[];
extern const char D_005285D0[];
extern const char D_005285C0[];
extern const char D_005285B0[];
extern const char D_005285A0[];
extern const char D_00528590[];
extern const char D_00528580[];
extern const char D_00528570[];
extern const char D_00528560[];
extern const char D_00528550[];
extern const char D_00528540[];
extern const char D_00528530[];
extern const char D_00528520[];
extern const char D_00528510[];
extern const char D_00528500[];
extern const char D_005284F0[];
extern const char D_005284E0[];
extern const char D_005284D0[];
extern const char D_005284C0[];
extern const char D_005284B0[];
extern const char D_005284A0[];
extern const char D_00528490[];
extern const char D_00528480[];
extern const char D_00528470[];
extern const char D_00528460[];
extern const char D_00528450[];
extern const char D_00528440[];
extern const char D_00528430[];
extern const char D_00528420[];
extern const char D_00528410[];
extern const char D_00528400[];
extern const char D_005283F0[];
extern const char D_005283E0[];
extern const char D_005283D0[];
extern const char D_005283C0[];
extern const char D_005283B0[];
extern const char D_005283A0[];
extern const char D_00528390[];
extern const char D_00528380[];
extern const char D_00528370[];
extern const char D_00528360[];
extern const char D_00528350[];
extern const char D_00528340[];
extern const char D_00528330[];
extern const char D_00528320[];
extern const char D_00528310[];
extern const char D_00528300[];
extern const char D_005282F0[];
extern const char D_005282E0[];
extern const char D_005282D0[];
extern const char D_005282C0[];
extern const char D_005282B0[];
extern const char D_005282A0[];
extern const char D_00528290[];
extern const char D_00528280[];
extern const char D_00528270[];
extern const char D_00528260[];
extern const char D_00528250[];
extern const char D_00528240[];
extern const char D_00528230[];
extern const char D_00528220[];
extern const char D_00528210[];
extern const char D_00528200[];
extern const char D_005281F0[];
extern const char D_005281E0[];
extern const char D_005281D0[];
extern const char D_005281C0[];
extern const char D_005281B0[];
extern const char D_005281A0[];
extern const char D_00528190[];
extern const char D_00528180[];
extern const char D_00528170[];
extern const char D_00528160[];
extern const char D_00528150[];
extern const char D_00528140[];
extern const char D_00528130[];
extern const char D_00528120[];
extern const char D_00528110[];
extern const char D_00528100[];
extern const char D_005280F0[];
extern const char D_005280E0[];
extern const char D_005280D0[];
extern const char D_005280C0[];
extern const char D_005280B0[];
extern const char D_005280A0[];
extern const char D_00528090[];
extern const char D_00528080[];
extern const char D_00528070[];
extern const char D_00528060[];
extern const char D_00528050[];
extern const char D_00528040[];
extern const char D_00528030[];
extern const char D_00528020[];
extern const char D_00528010[];
extern const char D_00528000[];
extern const char D_00527FF0[];
extern const char D_00527FE0[];
extern const char D_00527FD0[];
extern const char D_00527FC0[];
extern const char D_00527FB0[];
extern const char D_00527FA0[];
extern const char D_00527F90[];
extern const char D_00527F80[];
extern const char D_00527F70[];
extern const char D_00527F60[];
extern const char D_00527F50[];
extern const char D_00527F40[];
extern const char D_00527F30[];
extern const char D_00527F20[];
extern const char D_00527F10[];
extern const char D_00527F00[];
extern const char D_00527EF0[];
extern const char D_00527EE0[];
extern const char D_00527ED0[];
extern const char D_00527EC0[];
extern const char D_00527EB0[];
extern const char D_00527EA0[];
extern const char D_00527E90[];
extern const char D_00527E80[];
extern const char D_00527E70[];
extern const char D_00527E60[];
extern const char D_00527E50[];
extern const char D_00527E40[];
extern const char D_00527E30[];
extern const char D_00527E20[];
extern const char D_00527E10[];
extern const char D_00527E00[];
extern const char D_00527DF0[];
extern const char D_00527DE0[];
extern const char D_00527DD0[];
extern const char D_00527DC0[];
extern const char D_00527DB0[];
extern const char D_00527DA0[];
extern const char D_00527D90[];
extern const char D_00527D80[];
extern const char D_00527D70[];
extern const char D_00527D60[];
extern const char D_00527D50[];
extern const char D_00527D40[];
extern const char D_00527D30[];
extern const char D_00527D20[];
extern const char D_00527D10[];
extern const char D_00527D00[];
extern const char D_00527CF0[];
extern const char D_00527CE0[];
extern const char D_00527CD0[];
extern const char D_00527CC0[];
extern const char D_00527CB0[];
extern const char D_00527CA0[];
extern const char D_00527C90[];
extern const char D_00527C80[];
extern const char D_00527C70[];
extern const char D_00527C60[];
extern const char D_00527C50[];
extern const char D_00527C40[];
extern const char D_00527C30[];
extern const char D_00527C20[];
extern const char D_00527C10[];
extern const char D_00527C00[];
extern const char D_00527BF0[];
extern const char D_00527BE0[];
extern const char D_00527BD0[];
extern const char D_00527BC0[];
extern const char D_00527BB0[];
extern const char D_00527BA0[];
extern const char D_00527B90[];
extern const char D_00527B80[];
extern const char D_00527B70[];
extern const char D_00527B60[];
extern const char D_00527B50[];
extern const char D_00527B40[];
extern const char D_00527B30[];
extern const char D_00527B20[];
extern const char D_00527B10[];
extern const char D_00527B00[];
extern const char D_00527AF0[];
extern const char D_00527AE0[];
extern const char D_00527AD0[];
extern const char D_00527AC0[];
extern const char D_00527AB0[];
extern const char D_00527AA0[];
extern const char D_00527A90[];
extern const char D_00527A80[];
extern const char D_00527A70[];
extern const char D_00527A60[];
extern const char D_00527A50[];
extern const char D_00527A40[];
extern const char D_00527A30[];
extern const char D_00527A20[];
extern const char D_00527A10[];
extern const char D_00527A00[];
extern const char D_00528DF0[];
extern const char D_00528DE0[];
extern const char D_00528DD8[];
extern const char D_00528DD0[];
extern const char D_00528DC8[];
extern const char D_00528DC0[];
extern const char D_00528DB8[];
extern const char D_00528DB0[];
extern const char D_00528DA8[];
extern const char D_00528DA0[];
extern const char D_00528D98[];
extern const char D_00528D90[];
extern const char D_00528D88[];
extern const char D_00528D80[];
extern const char D_00528D78[];
extern const char D_00528D70[];
extern const char D_00528D68[];
extern const char D_00528D60[];
extern const char D_00528D58[];
extern const char D_00528D50[];
extern const char D_00528D48[];
extern const char D_00528D40[];
extern const char D_00528D38[];
extern const char D_00528D30[];
extern const char D_00528D28[];
extern const char D_00528D20[];
extern const char D_00528D18[];
extern const char D_00528D10[];
extern const char D_00528D08[];
extern const char D_00528D00[];
extern const char D_00528CF8[];
extern const char D_00528CF0[];
extern const char D_00528CE8[];
extern const char D_00528CE0[];
extern const char D_00528CD8[];
extern const char D_00528CD0[];
extern const char D_00528CC8[];
extern const char D_00528CC0[];
extern const char D_00528CB8[];
extern const char D_00528CB0[];
extern const char D_00528CA8[];
extern const char D_00528CA0[];
extern const char D_00528C98[];
extern const char D_00528C90[];
extern const char D_00528C88[];
extern const char D_00528C80[];
extern const char D_00528C78[];
extern const char D_00528C70[];
extern const char D_00528C68[];
extern const char D_00528C60[];
extern const char D_00528C58[];
extern const char D_00528C50[];
extern const char D_00528C48[];
extern const char D_00528C40[];
extern const char D_00528C38[];
extern const char D_00528C30[];
extern const char D_00528C28[];
extern const char D_00528C20[];
extern const char D_00528C18[];
extern const char D_00528C10[];
extern const char D_00528C08[];
extern const char D_00528C00[];
extern const char D_00528BF8[];
extern const char D_00528BF0[];
extern const char D_00528BE8[];
extern const char D_00528BE0[];
extern const char D_00528BD8[];
extern const char D_00528BD0[];
extern const char D_00528BC8[];
extern const char D_00528BC0[];
extern const char D_005502A8[];
extern const char D_00528E00[];
extern const char D_00528E10[];
extern const char D_00529250[];
extern const char D_00529240[];
extern const char D_00529230[];
extern const char D_00529220[];
extern const char D_00529210[];
extern const char D_00529200[];
extern const char D_005291F0[];
extern const char D_005291E0[];
extern const char D_005291D0[];
extern const char D_005291C0[];
extern const char D_005291B0[];
extern const char D_005291A0[];
extern const char D_00529190[];
extern const char D_00529180[];
extern const char D_00529170[];
extern const char D_00529160[];
extern const char D_00529150[];
extern const char D_00529140[];
extern const char D_00529130[];
extern const char D_00529120[];
extern const char D_00529110[];
extern const char D_00529100[];
extern const char D_005290F0[];
extern const char D_005290E0[];
extern const char D_005290D0[];
extern const char D_005290C0[];
extern const char D_005290B8[];
extern const char D_005290B0[];
extern const char D_005290A8[];
extern const char D_005290A0[];
extern const char D_00529098[];
extern const char D_00529090[];
extern const char D_00529088[];
extern const char D_00529078[];
extern const char D_00529068[];
extern const char D_00529058[];
extern const char D_00529048[];
extern const char D_00529038[];
extern const char D_00529028[];
extern const char D_00529018[];
extern const char D_00529008[];
extern const char D_00528FF8[];
extern const char D_00528FE8[];
extern const char D_00528FD8[];
extern const char D_00528FC8[];
extern const char D_00528FB8[];
extern const char D_00528FA8[];
extern const char D_00528F98[];
extern const char D_00528F88[];
extern const char D_00528F78[];
extern const char D_00528F68[];
extern const char D_00528F58[];
extern const char D_00528F48[];
extern const char D_00528F38[];
extern const char D_00528F28[];
extern const char D_00528F20[];
extern const char D_00528F18[];
extern const char D_00528F10[];
extern const char D_00528F00[];
extern const char D_00528EF0[];
extern const char D_00528EE0[];
extern const char D_00528ED0[];
extern const char D_00528EC0[];
extern const char D_00528EB0[];
extern const char D_00528EA0[];
extern const char D_00528E90[];
extern const char D_00528E80[];
extern const char D_00528E70[];
extern const char D_00528E60[];
extern const char D_00528E50[];
extern const char D_00528E40[];
extern const char D_00528E30[];
extern const char D_00528E20[];
extern const char D_00529788[];
extern const char D_00529778[];
extern const char D_00529768[];
extern const char D_00529758[];
extern const char D_00529748[];
extern const char D_00529738[];
extern const char D_00529728[];
extern const char D_00529718[];
extern const char D_00529708[];
extern const char D_005296F8[];
extern const char D_005296E8[];
extern const char D_005296D8[];
extern const char D_005296C8[];
extern const char D_005296B8[];
extern const char D_005296A8[];
extern const char D_00529698[];
extern const char D_00529688[];
extern const char D_00529678[];
extern const char D_00529668[];
extern const char D_00529658[];
extern const char D_00529648[];
extern const char D_00529638[];
extern const char D_00529628[];
extern const char D_00529618[];
extern const char D_00529608[];
extern const char D_005295F8[];
extern const char D_005295E8[];
extern const char D_005295D8[];
extern const char D_005295C8[];
extern const char D_005295B8[];
extern const char D_005295A8[];
extern const char D_00529598[];
extern const char D_00529588[];
extern const char D_00529578[];
extern const char D_00529568[];
extern const char D_00529558[];
extern const char D_00529548[];
extern const char D_00529538[];
extern const char D_00529528[];
extern const char D_00529518[];
extern const char D_00529508[];
extern const char D_005294F8[];
extern const char D_005294E8[];
extern const char D_005294D8[];
extern const char D_005294C8[];
extern const char D_005294B8[];
extern const char D_005294A8[];
extern const char D_00529498[];
extern const char D_00529488[];
extern const char D_00529478[];
extern const char D_00529468[];
extern const char D_00529458[];
extern const char D_00529448[];
extern const char D_00529438[];
extern const char D_00529428[];
extern const char D_00529418[];
extern const char D_00529408[];
extern const char D_005293F8[];
extern const char D_005293E8[];
extern const char D_005293D8[];
extern const char D_005293C8[];
extern const char D_005293B8[];
extern const char D_005293A8[];
extern const char D_005293A0[];
extern const char D_00529390[];
extern const char D_00529380[];
extern const char D_00529370[];
extern const char D_00529360[];
extern const char D_00529350[];
extern const char D_00529340[];
extern const char D_00529330[];
extern const char D_00529320[];
extern const char D_00529310[];
extern const char D_00529300[];
extern const char D_005292F0[];
extern const char D_005292E0[];
extern const char D_005292D0[];
extern const char D_005292C0[];
extern const char D_005292B0[];
extern const char D_005292A0[];
extern const char D_00529290[];
extern const char D_00529280[];
extern const char D_00529270[];
extern const char D_00529260[];
extern const char D_00529BB0[];
extern const char D_00529BA0[];
extern const char D_00529B90[];
extern const char D_00529B80[];
extern const char D_00529B70[];
extern const char D_00529B60[];
extern const char D_00529B50[];
extern const char D_00529B40[];
extern const char D_00529B30[];
extern const char D_00529B20[];
extern const char D_00529B10[];
extern const char D_00529B00[];
extern const char D_00529AF0[];
extern const char D_00529AE0[];
extern const char D_00529AD0[];
extern const char D_00529AC0[];
extern const char D_00529AB0[];
extern const char D_00529AA0[];
extern const char D_00529A90[];
extern const char D_00529A80[];
extern const char D_00529A70[];
extern const char D_00529A60[];
extern const char D_00529A50[];
extern const char D_00529A40[];
extern const char D_00529A30[];
extern const char D_00529A20[];
extern const char D_00529A10[];
extern const char D_00529A00[];
extern const char D_005299F0[];
extern const char D_005299E0[];
extern const char D_005299D0[];
extern const char D_005299C0[];
extern const char D_005299B0[];
extern const char D_005299A0[];
extern const char D_00529990[];
extern const char D_00529980[];
extern const char D_00529970[];
extern const char D_00529960[];
extern const char D_00529950[];
extern const char D_00529940[];
extern const char D_00529930[];
extern const char D_00529920[];
extern const char D_00529910[];
extern const char D_00529900[];
extern const char D_005298F0[];
extern const char D_005298E8[];
extern const char D_005298E0[];
extern const char D_005298D8[];
extern const char D_005298D0[];
extern const char D_005298C8[];
extern const char D_005298C0[];
extern const char D_005298B8[];
extern const char D_005298A8[];
extern const char D_00529898[];
extern const char D_00529888[];
extern const char D_00529878[];
extern const char D_00529868[];
extern const char D_00529858[];
extern const char D_00529848[];
extern const char D_00529838[];
extern const char D_00529828[];
extern const char D_00529818[];
extern const char D_00529808[];
extern const char D_005297F8[];
extern const char D_005297E8[];
extern const char D_005297D8[];
extern const char D_005297C8[];
extern const char D_005297B8[];
extern const char D_005297A8[];
extern const char D_00529798[];
extern const char D_0052A118[];
extern const char D_0052A108[];
extern const char D_0052A0F8[];
extern const char D_0052A0E8[];
extern const char D_0052A0D8[];
extern const char D_0052A0C8[];
extern const char D_0052A0B8[];
extern const char D_0052A0A8[];
extern const char D_0052A098[];
extern const char D_0052A088[];
extern const char D_0052A078[];
extern const char D_0052A068[];
extern const char D_0052A058[];
extern const char D_0052A048[];
extern const char D_0052A038[];
extern const char D_0052A028[];
extern const char D_0052A018[];
extern const char D_0052A008[];
extern const char D_00529FF8[];
extern const char D_00529FE8[];
extern const char D_00529FD8[];
extern const char D_00529FC8[];
extern const char D_00529FB8[];
extern const char D_00529FA8[];
extern const char D_00529F98[];
extern const char D_00529F88[];
extern const char D_00529F78[];
extern const char D_00529F68[];
extern const char D_00529F58[];
extern const char D_00529F48[];
extern const char D_00529F38[];
extern const char D_00529F28[];
extern const char D_00529F18[];
extern const char D_00529F08[];
extern const char D_00529EF8[];
extern const char D_00529EE8[];
extern const char D_00529ED8[];
extern const char D_00529EC8[];
extern const char D_00529EB8[];
extern const char D_00529EA8[];
extern const char D_00529E98[];
extern const char D_00529E88[];
extern const char D_00529E78[];
extern const char D_00529E68[];
extern const char D_00529E58[];
extern const char D_00529E48[];
extern const char D_00529E38[];
extern const char D_00529E28[];
extern const char D_00529E18[];
extern const char D_00529E08[];
extern const char D_00529DF8[];
extern const char D_00529DE8[];
extern const char D_00529DD8[];
extern const char D_00529DC8[];
extern const char D_00529DB8[];
extern const char D_00529DA8[];
extern const char D_00529D98[];
extern const char D_00529D88[];
extern const char D_00529D78[];
extern const char D_00529D68[];
extern const char D_00529D58[];
extern const char D_00529D48[];
extern const char D_00529D38[];
extern const char D_00529D28[];
extern const char D_00529D18[];
extern const char D_00529D08[];
extern const char D_00529CF8[];
extern const char D_00529CE8[];
extern const char D_00529CD8[];
extern const char D_00529CC8[];
extern const char D_00529CB8[];
extern const char D_00529CA8[];
extern const char D_00529C98[];
extern const char D_00529C88[];
extern const char D_00529C78[];
extern const char D_00529C68[];
extern const char D_00529C58[];
extern const char D_00529C48[];
extern const char D_00529C38[];
extern const char D_00529C28[];
extern const char D_00529C18[];
extern const char D_00529C08[];
extern const char D_00529C00[];
extern const char D_00529BF8[];
extern const char D_00529BF0[];
extern const char D_00529BE0[];
extern const char D_00529BD0[];
extern const char D_00529BC0[];
extern const char D_0052B9B0[];
extern const char D_0052B9A0[];
extern const char D_0052B990[];
extern const char D_0052B980[];
extern const char D_0052B970[];
extern const char D_0052B960[];
extern const char D_0052B950[];
extern const char D_0052B940[];
extern const char D_0052B930[];
extern const char D_0052B920[];
extern const char D_0052B910[];
extern const char D_0052B900[];
extern const char D_0052B8F0[];
extern const char D_0052B8E0[];
extern const char D_0052B8D0[];
extern const char D_0052B8C0[];
extern const char D_0052B8B0[];
extern const char D_0052B8A0[];
extern const char D_0052B890[];
extern const char D_0052B880[];
extern const char D_0052B870[];
extern const char D_0052B860[];
extern const char D_0052B850[];
extern const char D_0052B840[];
extern const char D_0052B830[];
extern const char D_0052B820[];
extern const char D_0052B810[];
extern const char D_0052B800[];
extern const char D_0052B7F0[];
extern const char D_0052B7E0[];
extern const char D_0052B7D0[];
extern const char D_0052B7C0[];
extern const char D_0052B7B0[];
extern const char D_0052B7A0[];
extern const char D_0052B790[];
extern const char D_0052B780[];
extern const char D_0052B770[];
extern const char D_0052B760[];
extern const char D_0052B750[];
extern const char D_0052B740[];
extern const char D_0052B730[];
extern const char D_0052B720[];
extern const char D_0052B710[];
extern const char D_0052B700[];
extern const char D_0052B6F0[];
extern const char D_0052B6E0[];
extern const char D_0052B6D0[];
extern const char D_0052B6C0[];
extern const char D_0052B6B0[];
extern const char D_0052B6A0[];
extern const char D_0052B690[];
extern const char D_0052B680[];
extern const char D_0052B670[];
extern const char D_0052B660[];
extern const char D_0052B650[];
extern const char D_0052B640[];
extern const char D_0052B630[];
extern const char D_0052B620[];
extern const char D_0052B610[];
extern const char D_0052B600[];
extern const char D_0052B5F0[];
extern const char D_0052B5E0[];
extern const char D_0052B5D0[];
extern const char D_0052B5C0[];
extern const char D_0052B5B0[];
extern const char D_0052B5A0[];
extern const char D_0052B590[];
extern const char D_0052B580[];
extern const char D_0052B570[];
extern const char D_0052B560[];
extern const char D_0052B550[];
extern const char D_0052B540[];
extern const char D_0052B530[];
extern const char D_0052B520[];
extern const char D_0052B510[];
extern const char D_0052B500[];
extern const char D_0052B4F0[];
extern const char D_0052B4E0[];
extern const char D_0052B4D0[];
extern const char D_0052B4C0[];
extern const char D_0052B4B0[];
extern const char D_0052B4A0[];
extern const char D_0052B490[];
extern const char D_0052B480[];
extern const char D_0052B470[];
extern const char D_0052B460[];
extern const char D_0052B450[];
extern const char D_0052B440[];
extern const char D_0052B430[];
extern const char D_0052B420[];
extern const char D_0052B410[];
extern const char D_0052B400[];
extern const char D_0052B3F0[];
extern const char D_0052B3E0[];
extern const char D_0052B3D0[];
extern const char D_0052B3C0[];
extern const char D_0052B3B0[];
extern const char D_0052B3A0[];
extern const char D_0052B390[];
extern const char D_0052B380[];
extern const char D_0052B370[];
extern const char D_0052B360[];
extern const char D_0052B350[];
extern const char D_0052B340[];
extern const char D_0052B330[];
extern const char D_0052B320[];
extern const char D_0052B310[];
extern const char D_0052B300[];
extern const char D_0052B2F0[];
extern const char D_0052B2E0[];
extern const char D_0052B2D0[];
extern const char D_0052B2C0[];
extern const char D_0052B2B0[];
extern const char D_0052B2A0[];
extern const char D_0052B290[];
extern const char D_0052B280[];
extern const char D_0052B270[];
extern const char D_0052B260[];
extern const char D_0052B250[];
extern const char D_0052B240[];
extern const char D_0052B230[];
extern const char D_0052B220[];
extern const char D_0052B210[];
extern const char D_0052B200[];
extern const char D_0052B1F0[];
extern const char D_0052B1E0[];
extern const char D_0052B1D0[];
extern const char D_0052B1C0[];
extern const char D_0052B1B0[];
extern const char D_0052B1A0[];
extern const char D_0052B190[];
extern const char D_0052B180[];
extern const char D_0052B170[];
extern const char D_0052B160[];
extern const char D_0052B150[];
extern const char D_0052B140[];
extern const char D_0052B130[];
extern const char D_0052B120[];
extern const char D_0052B110[];
extern const char D_0052B100[];
extern const char D_0052B0F0[];
extern const char D_0052B0E0[];
extern const char D_0052B0D0[];
extern const char D_0052B0C0[];
extern const char D_0052B0B0[];
extern const char D_0052B0A0[];
extern const char D_0052B090[];
extern const char D_0052B080[];
extern const char D_0052B070[];
extern const char D_0052B060[];
extern const char D_0052B050[];
extern const char D_0052B040[];
extern const char D_0052B030[];
extern const char D_0052B020[];
extern const char D_0052B010[];
extern const char D_0052B000[];
extern const char D_0052AFF0[];
extern const char D_0052AFE0[];
extern const char D_0052AFD0[];
extern const char D_0052AFC0[];
extern const char D_0052AFB0[];
extern const char D_0052AFA0[];
extern const char D_0052AF90[];
extern const char D_0052AF80[];
extern const char D_0052AF70[];
extern const char D_0052AF60[];
extern const char D_0052AF50[];
extern const char D_0052AF40[];
extern const char D_0052AF30[];
extern const char D_0052AF20[];
extern const char D_0052AF10[];
extern const char D_0052AF00[];
extern const char D_0052AEF0[];
extern const char D_0052AEE0[];
extern const char D_0052AED0[];
extern const char D_0052AEC0[];
extern const char D_0052AEB0[];
extern const char D_0052AEA0[];
extern const char D_0052AE90[];
extern const char D_0052AE80[];
extern const char D_0052AE70[];
extern const char D_0052AE60[];
extern const char D_0052AE50[];
extern const char D_0052AE40[];
extern const char D_0052AE30[];
extern const char D_0052AE20[];
extern const char D_0052AE10[];
extern const char D_0052AE00[];
extern const char D_0052ADF0[];
extern const char D_0052ADE0[];
extern const char D_0052ADD0[];
extern const char D_0052ADC0[];
extern const char D_0052ADB0[];
extern const char D_0052ADA0[];
extern const char D_0052AD90[];
extern const char D_0052AD80[];
extern const char D_0052AD70[];
extern const char D_0052AD60[];
extern const char D_0052AD50[];
extern const char D_0052AD40[];
extern const char D_0052AD30[];
extern const char D_0052AD20[];
extern const char D_0052AD10[];
extern const char D_0052AD00[];
extern const char D_0052ACF0[];
extern const char D_0052ACE0[];
extern const char D_0052ACD0[];
extern const char D_0052ACC0[];
extern const char D_0052ACB0[];
extern const char D_0052ACA0[];
extern const char D_0052AC90[];
extern const char D_0052AC80[];
extern const char D_0052AC70[];
extern const char D_0052AC60[];
extern const char D_0052AC50[];
extern const char D_0052AC40[];
extern const char D_0052AC30[];
extern const char D_0052AC20[];
extern const char D_0052AC10[];
extern const char D_0052AC00[];
extern const char D_0052ABF0[];
extern const char D_0052ABE0[];
extern const char D_0052ABD0[];
extern const char D_0052ABC0[];
extern const char D_0052ABB0[];
extern const char D_0052ABA0[];
extern const char D_0052AB90[];
extern const char D_0052AB80[];
extern const char D_0052AB70[];
extern const char D_0052AB60[];
extern const char D_0052AB50[];
extern const char D_0052AB40[];
extern const char D_0052AB30[];
extern const char D_0052AB20[];
extern const char D_0052AB10[];
extern const char D_0052AB00[];
extern const char D_0052AAF0[];
extern const char D_0052AAE0[];
extern const char D_0052AAD0[];
extern const char D_0052AAC0[];
extern const char D_0052AAB0[];
extern const char D_0052AAA0[];
extern const char D_0052AA90[];
extern const char D_0052AA80[];
extern const char D_0052AA70[];
extern const char D_0052AA60[];
extern const char D_0052AA50[];
extern const char D_0052AA40[];
extern const char D_0052AA30[];
extern const char D_0052AA20[];
extern const char D_0052AA10[];
extern const char D_0052AA00[];
extern const char D_0052A9F0[];
extern const char D_0052A9E0[];
extern const char D_0052A9D0[];
extern const char D_0052A9C0[];
extern const char D_0052A9B0[];
extern const char D_0052A9A0[];
extern const char D_0052A990[];
extern const char D_0052A980[];
extern const char D_0052A970[];
extern const char D_0052A960[];
extern const char D_0052A950[];
extern const char D_0052A940[];
extern const char D_0052A930[];
extern const char D_0052A920[];
extern const char D_0052A910[];
extern const char D_0052A900[];
extern const char D_0052A8F0[];
extern const char D_0052A8E0[];
extern const char D_0052A8D0[];
extern const char D_0052A8C0[];
extern const char D_0052A8B0[];
extern const char D_0052A8A0[];
extern const char D_0052A890[];
extern const char D_0052A880[];
extern const char D_0052A870[];
extern const char D_0052A860[];
extern const char D_0052A850[];
extern const char D_0052A840[];
extern const char D_0052A830[];
extern const char D_0052A820[];
extern const char D_0052A810[];
extern const char D_0052A800[];
extern const char D_0052A7F0[];
extern const char D_0052A7E0[];
extern const char D_0052A7D0[];
extern const char D_0052A7C0[];
extern const char D_0052A7B0[];
extern const char D_0052A7A0[];
extern const char D_0052A790[];
extern const char D_0052A780[];
extern const char D_0052A770[];
extern const char D_0052A760[];
extern const char D_0052A750[];
extern const char D_0052A740[];
extern const char D_0052A730[];
extern const char D_0052A720[];
extern const char D_0052A710[];
extern const char D_0052A700[];
extern const char D_0052A6F0[];
extern const char D_0052A6E0[];
extern const char D_0052A6D0[];
extern const char D_0052A6C0[];
extern const char D_0052A6B0[];
extern const char D_0052A6A0[];
extern const char D_0052A690[];
extern const char D_0052A680[];
extern const char D_0052A670[];
extern const char D_0052A660[];
extern const char D_0052A650[];
extern const char D_0052A640[];
extern const char D_0052A630[];
extern const char D_0052A620[];
extern const char D_0052A610[];
extern const char D_0052A600[];
extern const char D_0052A5F0[];
extern const char D_0052A5E0[];
extern const char D_0052A5D0[];
extern const char D_0052A5C0[];
extern const char D_0052A5B0[];
extern const char D_0052A5A0[];
extern const char D_0052A590[];
extern const char D_0052A580[];
extern const char D_0052A570[];
extern const char D_0052A560[];
extern const char D_0052A550[];
extern const char D_0052A540[];
extern const char D_0052A530[];
extern const char D_0052A520[];
extern const char D_0052A510[];
extern const char D_0052A500[];
extern const char D_0052A4F0[];
extern const char D_0052A4E0[];
extern const char D_0052A4D0[];
extern const char D_0052A4C0[];
extern const char D_0052A4B0[];
extern const char D_0052A4A0[];
extern const char D_0052A490[];
extern const char D_0052A480[];
extern const char D_0052A470[];
extern const char D_0052A460[];
extern const char D_0052A450[];
extern const char D_0052A440[];
extern const char D_0052A430[];
extern const char D_0052A420[];
extern const char D_0052A410[];
extern const char D_0052A400[];
extern const char D_0052A3F0[];
extern const char D_0052A3E0[];
extern const char D_0052A3D0[];
extern const char D_0052A3C0[];
extern const char D_0052A3B0[];
extern const char D_0052A3A0[];
extern const char D_0052A390[];
extern const char D_0052A380[];
extern const char D_0052A370[];
extern const char D_0052A360[];
extern const char D_0052A350[];
extern const char D_0052A340[];
extern const char D_0052A330[];
extern const char D_0052A320[];
extern const char D_0052A310[];
extern const char D_0052A300[];
extern const char D_0052A2F0[];
extern const char D_0052A2E0[];
extern const char D_0052A2D0[];
extern const char D_0052A2C0[];
extern const char D_0052A2B0[];
extern const char D_0052A2A0[];
extern const char D_0052A290[];
extern const char D_0052A280[];
extern const char D_0052A270[];
extern const char D_0052A260[];
extern const char D_0052A250[];
extern const char D_0052A240[];
extern const char D_0052A230[];
extern const char D_0052A220[];
extern const char D_0052A210[];
extern const char D_0052A200[];
extern const char D_0052A1F0[];
extern const char D_0052A1E0[];
extern const char D_0052A1D0[];
extern const char D_0052A1C0[];
extern const char D_0052A1B0[];
extern const char D_0052A1A0[];
extern const char D_0052A190[];
extern const char D_0052A180[];
extern const char D_0052A170[];
extern const char D_0052A160[];
extern const char D_0052A158[];
extern const char D_0052A150[];
extern const char D_0052A148[];
extern const char D_0052A140[];
extern const char D_0052A138[];
extern const char D_0052A130[];
extern const char D_0052A128[];
extern const char D_0052BEB0[];
extern const char D_0052BEA8[];
extern const char D_0052BEA0[];
extern const char D_0052BE98[];
extern const char D_0052BE90[];
extern const char D_0052BE88[];
extern const char D_0052BE80[];
extern const char D_0052BE78[];
extern const char D_0052BE70[];
extern const char D_0052BE68[];
extern const char D_0052BE60[];
extern const char D_0052BE58[];
extern const char D_0052BE50[];
extern const char D_0052BE48[];
extern const char D_0052BE40[];
extern const char D_0052BE38[];
extern const char D_0052BE30[];
extern const char D_0052BE28[];
extern const char D_0052BE20[];
extern const char D_0052BE18[];
extern const char D_0052BE10[];
extern const char D_0052BE08[];
extern const char D_0052BE00[];
extern const char D_0052BDF8[];
extern const char D_0052BDF0[];
extern const char D_0052BDE8[];
extern const char D_0052BDE0[];
extern const char D_0052BDD8[];
extern const char D_0052BDD0[];
extern const char D_0052BDC8[];
extern const char D_0052BDC0[];
extern const char D_0052BDB8[];
extern const char D_0052BDB0[];
extern const char D_0052BDA8[];
extern const char D_0052BDA0[];
extern const char D_0052BD98[];
extern const char D_0052BD90[];
extern const char D_0052BD88[];
extern const char D_0052BD80[];
extern const char D_0052BD78[];
extern const char D_0052BD70[];
extern const char D_0052BD68[];
extern const char D_0052BD60[];
extern const char D_0052BD58[];
extern const char D_0052BD50[];
extern const char D_0052BD48[];
extern const char D_0052BD40[];
extern const char D_0052BD38[];
extern const char D_0052BD30[];
extern const char D_0052BD28[];
extern const char D_0052BD20[];
extern const char D_0052BD18[];
extern const char D_0052BD10[];
extern const char D_0052BD08[];
extern const char D_0052BD00[];
extern const char D_0052BCF8[];
extern const char D_0052BCF0[];
extern const char D_0052BCE8[];
extern const char D_0052BCE0[];
extern const char D_0052BCD8[];
extern const char D_0052BCD0[];
extern const char D_0052BCC8[];
extern const char D_0052BCC0[];
extern const char D_0052BCB8[];
extern const char D_0052BCB0[];
extern const char D_0052BCA8[];
extern const char D_0052BCA0[];
extern const char D_0052BC98[];
extern const char D_0052BC90[];
extern const char D_0052BC88[];
extern const char D_0052BC80[];
extern const char D_0052BC78[];
extern const char D_0052BC70[];
extern const char D_0052BC68[];
extern const char D_0052BC60[];
extern const char D_0052BC58[];
extern const char D_0052BC50[];
extern const char D_0052BC48[];
extern const char D_0052BC40[];
extern const char D_0052BC38[];
extern const char D_0052BC30[];
extern const char D_0052BC28[];
extern const char D_0052BC20[];
extern const char D_0052BC18[];
extern const char D_0052BC10[];
extern const char D_0052BC08[];
extern const char D_0052BC00[];
extern const char D_0052BBF8[];
extern const char D_0052BBF0[];
extern const char D_0052BBE8[];
extern const char D_0052BBE0[];
extern const char D_0052BBD8[];
extern const char D_0052BBD0[];
extern const char D_0052BBC8[];
extern const char D_0052BBC0[];
extern const char D_0052BBB8[];
extern const char D_0052BBB0[];
extern const char D_0052BBA8[];
extern const char D_0052BBA0[];
extern const char D_0052BB98[];
extern const char D_0052BB90[];
extern const char D_0052BB88[];
extern const char D_0052BB80[];
extern const char D_0052BB78[];
extern const char D_0052BB70[];
extern const char D_0052BB68[];
extern const char D_0052BB60[];
extern const char D_0052BB58[];
extern const char D_0052BB50[];
extern const char D_0052BB48[];
extern const char D_0052BB40[];
extern const char D_0052BB38[];
extern const char D_0052BB30[];
extern const char D_0052BB28[];
extern const char D_0052BB20[];
extern const char D_0052BB18[];
extern const char D_0052BB10[];
extern const char D_0052BB08[];
extern const char D_0052BB00[];
extern const char D_0052BAF8[];
extern const char D_0052BAF0[];
extern const char D_0052BAE8[];
extern const char D_0052BAE0[];
extern const char D_0052BAD8[];
extern const char D_0052BAD0[];
extern const char D_0052BAC8[];
extern const char D_0052BAC0[];
extern const char D_0052BAB8[];
extern const char D_0052BAB0[];
extern const char D_0052BAA8[];
extern const char D_0052BAA0[];
extern const char D_0052BA98[];
extern const char D_0052BA90[];
extern const char D_0052BA88[];
extern const char D_0052BA80[];
extern const char D_0052BA78[];
extern const char D_0052BA70[];
extern const char D_0052BA68[];
extern const char D_0052BA60[];
extern const char D_0052BA58[];
extern const char D_0052BA50[];
extern const char D_0052BA48[];
extern const char D_0052BA40[];
extern const char D_0052BA38[];
extern const char D_0052BA30[];
extern const char D_0052BA28[];
extern const char D_0052BA20[];
extern const char D_0052BA18[];
extern const char D_0052BA10[];
extern const char D_0052BA08[];
extern const char D_0052BA00[];
extern const char D_0052B9F8[];
extern const char D_0052B9F0[];
extern const char D_0052B9E8[];
extern const char D_0052B9E0[];
extern const char D_0052B9D8[];
extern const char D_0052B9D0[];
extern const char D_0052B9C8[];
extern const char D_0052B9C0[];
extern const char D_0052BF20[];
extern const char D_0052BF10[];
extern const char D_0052BF00[];
extern const char D_0052BEF0[];
extern const char D_0052BEE0[];
extern const char D_0052BED0[];
extern const char D_0052BEC0[];
extern const char D_0052BF90[];
extern const char D_0052BF80[];
extern const char D_0052BF70[];
extern const char D_0052BF60[];
extern const char D_0052BF50[];
extern const char D_0052BF40[];
extern const char D_0052BF30[];
extern const char D_0052BFD8[];
extern const char D_0052BFD0[];
extern const char D_0052BFC8[];
extern const char D_0052BFC0[];
extern const char D_0052BFB8[];
extern const char D_0052BFB0[];
extern const char D_0052BFA0[];
extern const char D_0052C838[];
extern const char D_0052C828[];
extern const char D_0052C818[];
extern const char D_0052C808[];
extern const char D_0052C7F8[];
extern const char D_0052C7E8[];
extern const char D_0052C7D8[];
extern const char D_0052C7C8[];
extern const char D_0052C7B8[];
extern const char D_0052C7A8[];
extern const char D_0052C798[];
extern const char D_0052C788[];
extern const char D_0052C778[];
extern const char D_0052C768[];
extern const char D_0052C758[];
extern const char D_0052C748[];
extern const char D_0052C738[];
extern const char D_0052C728[];
extern const char D_0052C718[];
extern const char D_0052C708[];
extern const char D_0052C6F8[];
extern const char D_0052C6E8[];
extern const char D_0052C6D8[];
extern const char D_0052C6C8[];
extern const char D_0052C6B8[];
extern const char D_0052C6A8[];
extern const char D_0052C698[];
extern const char D_0052C688[];
extern const char D_0052C678[];
extern const char D_0052C668[];
extern const char D_0052C658[];
extern const char D_0052C648[];
extern const char D_0052C638[];
extern const char D_0052C628[];
extern const char D_0052C618[];
extern const char D_0052C608[];
extern const char D_0052C5F8[];
extern const char D_0052C5E8[];
extern const char D_0052C5D8[];
extern const char D_0052C5C8[];
extern const char D_0052C5B8[];
extern const char D_0052C5A8[];
extern const char D_0052C598[];
extern const char D_0052C588[];
extern const char D_0052C578[];
extern const char D_0052C568[];
extern const char D_0052C558[];
extern const char D_0052C548[];
extern const char D_0052C538[];
extern const char D_0052C528[];
extern const char D_0052C518[];
extern const char D_0052C508[];
extern const char D_0052C4F8[];
extern const char D_0052C4E8[];
extern const char D_0052C4D8[];
extern const char D_0052C4C8[];
extern const char D_0052C4B8[];
extern const char D_0052C4A8[];
extern const char D_0052C498[];
extern const char D_0052C488[];
extern const char D_0052C478[];
extern const char D_0052C468[];
extern const char D_0052C458[];
extern const char D_0052C448[];
extern const char D_0052C438[];
extern const char D_0052C428[];
extern const char D_0052C418[];
extern const char D_0052C408[];
extern const char D_0052C3F8[];
extern const char D_0052C3E8[];
extern const char D_0052C3D8[];
extern const char D_0052C3C8[];
extern const char D_0052C3B8[];
extern const char D_0052C3A8[];
extern const char D_0052C398[];
extern const char D_0052C388[];
extern const char D_0052C378[];
extern const char D_0052C368[];
extern const char D_0052C358[];
extern const char D_0052C348[];
extern const char D_0052C338[];
extern const char D_0052C328[];
extern const char D_0052C318[];
extern const char D_0052C308[];
extern const char D_0052C2F8[];
extern const char D_0052C2E8[];
extern const char D_0052C2D8[];
extern const char D_0052C2C8[];
extern const char D_0052C2B8[];
extern const char D_0052C2A8[];
extern const char D_0052C298[];
extern const char D_0052C288[];
extern const char D_0052C278[];
extern const char D_0052C268[];
extern const char D_0052C258[];
extern const char D_0052C248[];
extern const char D_0052C238[];
extern const char D_0052C228[];
extern const char D_0052C218[];
extern const char D_0052C208[];
extern const char D_0052C1F8[];
extern const char D_0052C1E8[];
extern const char D_0052C1D8[];
extern const char D_0052C1C8[];
extern const char D_0052C1B8[];
extern const char D_0052C1A8[];
extern const char D_0052C198[];
extern const char D_0052C188[];
extern const char D_0052C178[];
extern const char D_0052C168[];
extern const char D_0052C158[];
extern const char D_0052C148[];
extern const char D_0052C138[];
extern const char D_0052C128[];
extern const char D_0052C118[];
extern const char D_0052C108[];
extern const char D_0052C0F8[];
extern const char D_0052C0E8[];
extern const char D_0052C0D8[];
extern const char D_0052C0C8[];
extern const char D_0052C0B8[];
extern const char D_0052C0A8[];
extern const char D_0052C098[];
extern const char D_0052C088[];
extern const char D_0052C078[];
extern const char D_0052C068[];
extern const char D_0052C058[];
extern const char D_0052C048[];
extern const char D_0052C038[];
extern const char D_0052C028[];
extern const char D_0052C018[];
extern const char D_0052C008[];
extern const char D_0052BFF8[];
extern const char D_0052BFE8[];
extern const char D_0052C858[];
extern const char D_0052C848[];
extern const char D_0052DE48[];
extern const char D_0052DE38[];
extern const char D_0052DE28[];
extern const char D_0052DE18[];
extern const char D_0052DE08[];
extern const char D_0052DDF8[];
extern const char D_0052DDE8[];
extern const char D_0052DDD8[];
extern const char D_0052DDC8[];
extern const char D_0052DDB8[];
extern const char D_0052DDA8[];
extern const char D_0052DD98[];
extern const char D_0052DD88[];
extern const char D_0052DD78[];
extern const char D_0052DD68[];
extern const char D_0052DD58[];
extern const char D_0052DD48[];
extern const char D_0052DD38[];
extern const char D_0052DD28[];
extern const char D_0052DD18[];
extern const char D_0052DD08[];
extern const char D_0052DCF8[];
extern const char D_0052DCE8[];
extern const char D_0052DCD8[];
extern const char D_0052DCC8[];
extern const char D_0052DCB8[];
extern const char D_0052DCA8[];
extern const char D_0052DC98[];
extern const char D_0052DC88[];
extern const char D_0052DC78[];
extern const char D_0052DC68[];
extern const char D_0052DC58[];
extern const char D_0052DC48[];
extern const char D_0052DC38[];
extern const char D_0052DC28[];
extern const char D_0052DC18[];
extern const char D_0052DC08[];
extern const char D_0052DBF8[];
extern const char D_0052DBE8[];
extern const char D_0052DBD8[];
extern const char D_0052DBC8[];
extern const char D_0052DBB8[];
extern const char D_0052DBA8[];
extern const char D_0052DB98[];
extern const char D_0052DB88[];
extern const char D_0052DB78[];
extern const char D_0052DB68[];
extern const char D_0052DB58[];
extern const char D_0052DB48[];
extern const char D_0052DB38[];
extern const char D_0052DB28[];
extern const char D_0052DB18[];
extern const char D_0052DB08[];
extern const char D_0052DAF8[];
extern const char D_0052DAE8[];
extern const char D_0052DAD8[];
extern const char D_0052DAC8[];
extern const char D_0052DAB8[];
extern const char D_0052DAA8[];
extern const char D_0052DA98[];
extern const char D_0052DA88[];
extern const char D_0052DA78[];
extern const char D_0052DA68[];
extern const char D_0052DA58[];
extern const char D_0052DA48[];
extern const char D_0052DA38[];
extern const char D_0052DA28[];
extern const char D_0052DA18[];
extern const char D_0052DA08[];
extern const char D_0052D9F8[];
extern const char D_0052D9E8[];
extern const char D_0052D9D8[];
extern const char D_0052D9C8[];
extern const char D_0052D9B8[];
extern const char D_0052D9A8[];
extern const char D_0052D998[];
extern const char D_0052D988[];
extern const char D_0052D978[];
extern const char D_0052D968[];
extern const char D_0052D958[];
extern const char D_0052D948[];
extern const char D_0052D938[];
extern const char D_0052D928[];
extern const char D_0052D918[];
extern const char D_0052D908[];
extern const char D_0052D8F8[];
extern const char D_0052D8E8[];
extern const char D_0052D8D8[];
extern const char D_0052D8C8[];
extern const char D_0052D8B8[];
extern const char D_0052D8A8[];
extern const char D_0052D898[];
extern const char D_0052D888[];
extern const char D_0052D878[];
extern const char D_0052D868[];
extern const char D_0052D858[];
extern const char D_0052D848[];
extern const char D_0052D838[];
extern const char D_0052D828[];
extern const char D_0052D818[];
extern const char D_0052D808[];
extern const char D_0052D7F8[];
extern const char D_0052D7E8[];
extern const char D_0052D7D8[];
extern const char D_0052D7C8[];
extern const char D_0052D7B8[];
extern const char D_0052D7A8[];
extern const char D_0052D798[];
extern const char D_0052D788[];
extern const char D_0052D778[];
extern const char D_0052D768[];
extern const char D_0052D758[];
extern const char D_0052D748[];
extern const char D_0052D738[];
extern const char D_0052D728[];
extern const char D_0052D718[];
extern const char D_0052D708[];
extern const char D_0052D6F8[];
extern const char D_0052D6E8[];
extern const char D_0052D6D8[];
extern const char D_0052D6C8[];
extern const char D_0052D6B8[];
extern const char D_0052D6A8[];
extern const char D_0052D698[];
extern const char D_0052D688[];
extern const char D_0052D678[];
extern const char D_0052D668[];
extern const char D_0052D658[];
extern const char D_0052D648[];
extern const char D_0052D638[];
extern const char D_0052D628[];
extern const char D_0052D618[];
extern const char D_0052D608[];
extern const char D_0052D5F8[];
extern const char D_0052D5E8[];
extern const char D_0052D5D8[];
extern const char D_0052D5C8[];
extern const char D_0052D5B8[];
extern const char D_0052D5A8[];
extern const char D_0052D598[];
extern const char D_0052D588[];
extern const char D_0052D578[];
extern const char D_0052D568[];
extern const char D_0052D558[];
extern const char D_0052D548[];
extern const char D_0052D538[];
extern const char D_0052D528[];
extern const char D_0052D518[];
extern const char D_0052D508[];
extern const char D_0052D4F8[];
extern const char D_0052D4E8[];
extern const char D_0052D4D8[];
extern const char D_0052D4C8[];
extern const char D_0052D4B8[];
extern const char D_0052D4A8[];
extern const char D_0052D498[];
extern const char D_0052D488[];
extern const char D_0052D478[];
extern const char D_0052D468[];
extern const char D_0052D458[];
extern const char D_0052D448[];
extern const char D_0052D438[];
extern const char D_0052D428[];
extern const char D_0052D418[];
extern const char D_0052D408[];
extern const char D_0052D3F8[];
extern const char D_0052D3E8[];
extern const char D_0052D3D8[];
extern const char D_0052D3C8[];
extern const char D_0052D3B8[];
extern const char D_0052D3A8[];
extern const char D_0052D398[];
extern const char D_0052D388[];
extern const char D_0052D378[];
extern const char D_0052D368[];
extern const char D_0052D358[];
extern const char D_0052D348[];
extern const char D_0052D338[];
extern const char D_0052D328[];
extern const char D_0052D318[];
extern const char D_0052D308[];
extern const char D_0052D2F8[];
extern const char D_0052D2E8[];
extern const char D_0052D2D8[];
extern const char D_0052D2C8[];
extern const char D_0052D2B8[];
extern const char D_0052D2A8[];
extern const char D_0052D298[];
extern const char D_0052D288[];
extern const char D_0052D278[];
extern const char D_0052D268[];
extern const char D_0052D258[];
extern const char D_0052D248[];
extern const char D_0052D238[];
extern const char D_0052D228[];
extern const char D_0052D218[];
extern const char D_0052D208[];
extern const char D_0052D1F8[];
extern const char D_0052D1E8[];
extern const char D_0052D1D8[];
extern const char D_0052D1C8[];
extern const char D_0052D1B8[];
extern const char D_0052D1A8[];
extern const char D_0052D198[];
extern const char D_0052D188[];
extern const char D_0052D178[];
extern const char D_0052D168[];
extern const char D_0052D158[];
extern const char D_0052D148[];
extern const char D_0052D138[];
extern const char D_0052D128[];
extern const char D_0052D118[];
extern const char D_0052D108[];
extern const char D_0052D0F8[];
extern const char D_0052D0E8[];
extern const char D_0052D0D8[];
extern const char D_0052D0C8[];
extern const char D_0052D0B8[];
extern const char D_0052D0A8[];
extern const char D_0052D098[];
extern const char D_0052D088[];
extern const char D_0052D078[];
extern const char D_0052D068[];
extern const char D_0052D058[];
extern const char D_0052D048[];
extern const char D_0052D038[];
extern const char D_0052D028[];
extern const char D_0052D018[];
extern const char D_0052D008[];
extern const char D_0052CFF8[];
extern const char D_0052CFE8[];
extern const char D_0052CFD8[];
extern const char D_0052CFC8[];
extern const char D_0052CFB8[];
extern const char D_0052CFA8[];
extern const char D_0052CF98[];
extern const char D_0052CF88[];
extern const char D_0052CF78[];
extern const char D_0052CF68[];
extern const char D_0052CF58[];
extern const char D_0052CF48[];
extern const char D_0052CF38[];
extern const char D_0052CF28[];
extern const char D_0052CF18[];
extern const char D_0052CF08[];
extern const char D_0052CEF8[];
extern const char D_0052CEE8[];
extern const char D_0052CED8[];
extern const char D_0052CEC8[];
extern const char D_0052CEB8[];
extern const char D_0052CEA8[];
extern const char D_0052CE98[];
extern const char D_0052CE88[];
extern const char D_0052CE78[];
extern const char D_0052CE68[];
extern const char D_0052CE58[];
extern const char D_0052CE48[];
extern const char D_0052CE38[];
extern const char D_0052CE28[];
extern const char D_0052CE18[];
extern const char D_0052CE08[];
extern const char D_0052CDF8[];
extern const char D_0052CDE8[];
extern const char D_0052CDD8[];
extern const char D_0052CDC8[];
extern const char D_0052CDB8[];
extern const char D_0052CDA8[];
extern const char D_0052CD98[];
extern const char D_0052CD88[];
extern const char D_0052CD78[];
extern const char D_0052CD68[];
extern const char D_0052CD58[];
extern const char D_0052CD48[];
extern const char D_0052CD38[];
extern const char D_0052CD28[];
extern const char D_0052CD18[];
extern const char D_0052CD08[];
extern const char D_0052CCF8[];
extern const char D_0052CCE8[];
extern const char D_0052CCD8[];
extern const char D_0052CCC8[];
extern const char D_0052CCB8[];
extern const char D_0052CCA8[];
extern const char D_0052CC98[];
extern const char D_0052CC88[];
extern const char D_0052CC78[];
extern const char D_0052CC68[];
extern const char D_0052CC58[];
extern const char D_0052CC48[];
extern const char D_0052CC38[];
extern const char D_0052CC28[];
extern const char D_0052CC18[];
extern const char D_0052CC08[];
extern const char D_0052CBF8[];
extern const char D_0052CBE8[];
extern const char D_0052CBD8[];
extern const char D_0052CBC8[];
extern const char D_0052CBB8[];
extern const char D_0052CBA8[];
extern const char D_0052CB98[];
extern const char D_0052CB88[];
extern const char D_0052CB78[];
extern const char D_0052CB68[];
extern const char D_0052CB58[];
extern const char D_0052CB48[];
extern const char D_0052CB38[];
extern const char D_0052CB28[];
extern const char D_0052CB18[];
extern const char D_0052CB08[];
extern const char D_0052CAF8[];
extern const char D_0052CAE8[];
extern const char D_0052CAD8[];
extern const char D_0052CAC8[];
extern const char D_0052CAB8[];
extern const char D_0052CAA8[];
extern const char D_0052CA98[];
extern const char D_0052CA88[];
extern const char D_0052CA78[];
extern const char D_0052CA68[];
extern const char D_0052CA58[];
extern const char D_0052CA48[];
extern const char D_0052CA38[];
extern const char D_0052CA28[];
extern const char D_0052CA18[];
extern const char D_0052CA08[];
extern const char D_0052C9F8[];
extern const char D_0052C9E8[];
extern const char D_0052C9D8[];
extern const char D_0052C9C8[];
extern const char D_0052C9B8[];
extern const char D_0052C9A8[];
extern const char D_0052C998[];
extern const char D_0052C988[];
extern const char D_0052C978[];
extern const char D_0052C968[];
extern const char D_0052C958[];
extern const char D_0052C948[];
extern const char D_0052C938[];
extern const char D_0052C928[];
extern const char D_0052C918[];
extern const char D_0052C908[];
extern const char D_0052C8F8[];
extern const char D_0052C8E8[];
extern const char D_0052C8D8[];
extern const char D_0052C8C8[];
extern const char D_0052C8B8[];
extern const char D_0052C8A8[];
extern const char D_0052C898[];
extern const char D_0052C888[];
extern const char D_0052C878[];
extern const char D_0052C868[];
extern const char D_0052F328[];
extern const char D_0052F318[];
extern const char D_0052F308[];
extern const char D_0052F2F8[];
extern const char D_0052F2E8[];
extern const char D_0052F2D8[];
extern const char D_0052F2D0[];
extern const char D_0052F2C0[];
extern const char D_0052F2B0[];
extern const char D_0052F2A0[];
extern const char D_0052F290[];
extern const char D_0052F280[];
extern const char D_0052F278[];
extern const char D_0052F268[];
extern const char D_0052F258[];
extern const char D_0052F248[];
extern const char D_0052F238[];
extern const char D_0052F228[];
extern const char D_0052F218[];
extern const char D_0052F210[];
extern const char D_0052F200[];
extern const char D_0052F1F0[];
extern const char D_0052F1E8[];
extern const char D_0052F1D8[];
extern const char D_0052F1C8[];
extern const char D_0052F1B8[];
extern const char D_0052F1A8[];
extern const char D_0052F198[];
extern const char D_0052F188[];
extern const char D_0052F178[];
extern const char D_0052F168[];
extern const char D_0052F158[];
extern const char D_0052F148[];
extern const char D_0052F138[];
extern const char D_0052F128[];
extern const char D_0052F118[];
extern const char D_0052F108[];
extern const char D_0052F100[];
extern const char D_0052F0F0[];
extern const char D_0052F0E0[];
extern const char D_0052F0D8[];
extern const char D_0052F0C8[];
extern const char D_0052F0C0[];
extern const char D_0052F0B8[];
extern const char D_0052F0B0[];
extern const char D_0052F0A0[];
extern const char D_0052F090[];
extern const char D_0052F088[];
extern const char D_0052F080[];
extern const char D_0052F070[];
extern const char D_0052F060[];
extern const char D_0052F058[];
extern const char D_0052F050[];
extern const char D_0052F048[];
extern const char D_0052F038[];
extern const char D_0052F030[];
extern const char D_0052F028[];
extern const char D_0052F020[];
extern const char D_0052F018[];
extern const char D_0052F010[];
extern const char D_0052F008[];
extern const char D_0052F000[];
extern const char D_0052EFF8[];
extern const char D_0052EFF0[];
extern const char D_0052EFE8[];
extern const char D_0052EFE0[];
extern const char D_0052EFD8[];
extern const char D_0052EFD0[];
extern const char D_0052EFC8[];
extern const char D_0052EFC0[];
extern const char D_0052EFB8[];
extern const char D_0052EFB0[];
extern const char D_0052EFA8[];
extern const char D_0052EFA0[];
extern const char D_0052EF98[];
extern const char D_0052EF90[];
extern const char D_0052EF88[];
extern const char D_0052EF80[];
extern const char D_0052EF78[];
extern const char D_0052EF70[];
extern const char D_0052EF68[];
extern const char D_0052EF60[];
extern const char D_0052EF58[];
extern const char D_0052EF50[];
extern const char D_0052EF48[];
extern const char D_0052EF40[];
extern const char D_0052EF38[];
extern const char D_0052EF30[];
extern const char D_0052EF28[];
extern const char D_0052EF20[];
extern const char D_0052EF18[];
extern const char D_0052EF10[];
extern const char D_0052EF08[];
extern const char D_0052EF00[];
extern const char D_0052EEF8[];
extern const char D_0052EEF0[];
extern const char D_0052EEE8[];
extern const char D_0052EEE0[];
extern const char D_0052EED8[];
extern const char D_0052EED0[];
extern const char D_0052EEC8[];
extern const char D_0052EEC0[];
extern const char D_0052EEB8[];
extern const char D_0052EEB0[];
extern const char D_0052EEA8[];
extern const char D_0052EEA0[];
extern const char D_0052EE98[];
extern const char D_0052EE90[];
extern const char D_0052EE88[];
extern const char D_0052EE80[];
extern const char D_0052EE78[];
extern const char D_0052EE70[];
extern const char D_0052EE68[];
extern const char D_0052EE60[];
extern const char D_0052EE58[];
extern const char D_0052EE50[];
extern const char D_0052EE48[];
extern const char D_0052EE40[];
extern const char D_0052EE38[];
extern const char D_0052EE30[];
extern const char D_0052EE28[];
extern const char D_0052EE20[];
extern const char D_0052EE18[];
extern const char D_0052EE10[];
extern const char D_0052EE08[];
extern const char D_0052EE00[];
extern const char D_0052EDF8[];
extern const char D_0052EDF0[];
extern const char D_0052EDE8[];
extern const char D_0052EDE0[];
extern const char D_0052EDD8[];
extern const char D_0052EDD0[];
extern const char D_0052EDC8[];
extern const char D_0052EDC0[];
extern const char D_0052EDB8[];
extern const char D_0052EDB0[];
extern const char D_0052EDA8[];
extern const char D_0052EDA0[];
extern const char D_0052ED98[];
extern const char D_0052ED90[];
extern const char D_0052ED88[];
extern const char D_0052ED80[];
extern const char D_0052ED78[];
extern const char D_0052ED70[];
extern const char D_0052ED68[];
extern const char D_0052ED60[];
extern const char D_0052ED58[];
extern const char D_0052ED50[];
extern const char D_0052ED48[];
extern const char D_0052ED40[];
extern const char D_0052ED38[];
extern const char D_0052ED30[];
extern const char D_0052ED28[];
extern const char D_0052ED20[];
extern const char D_0052ED18[];
extern const char D_0052ED10[];
extern const char D_0052ED08[];
extern const char D_0052ED00[];
extern const char D_0052ECF0[];
extern const char D_0052ECE0[];
extern const char D_0052ECD0[];
extern const char D_0052ECC0[];
extern const char D_0052ECB0[];
extern const char D_0052ECA0[];
extern const char D_0052EC90[];
extern const char D_0052EC80[];
extern const char D_0052EC70[];
extern const char D_0052EC60[];
extern const char D_0052EC50[];
extern const char D_0052EC40[];
extern const char D_0052EC30[];
extern const char D_0052EC20[];
extern const char D_0052EC10[];
extern const char D_0052EC00[];
extern const char D_0052EBF0[];
extern const char D_0052EBE0[];
extern const char D_0052EBD0[];
extern const char D_0052EBC0[];
extern const char D_0052EBB0[];
extern const char D_0052EBA0[];
extern const char D_0052EB90[];
extern const char D_0052EB80[];
extern const char D_0052EB70[];
extern const char D_0052EB60[];
extern const char D_0052EB50[];
extern const char D_0052EB40[];
extern const char D_0052EB30[];
extern const char D_0052EB20[];
extern const char D_0052EB10[];
extern const char D_0052EB00[];
extern const char D_0052EAF0[];
extern const char D_0052EAE0[];
extern const char D_0052EAD0[];
extern const char D_0052EAC0[];
extern const char D_0052EAB0[];
extern const char D_0052EAA0[];
extern const char D_0052EA90[];
extern const char D_0052EA80[];
extern const char D_0052EA70[];
extern const char D_0052EA60[];
extern const char D_0052EA50[];
extern const char D_0052EA40[];
extern const char D_0052EA30[];
extern const char D_0052EA20[];
extern const char D_0052EA10[];
extern const char D_0052EA00[];
extern const char D_0052E9F0[];
extern const char D_0052E9E0[];
extern const char D_0052E9D0[];
extern const char D_0052E9C0[];
extern const char D_0052E9B0[];
extern const char D_0052E9A0[];
extern const char D_0052E990[];
extern const char D_0052E980[];
extern const char D_0052E970[];
extern const char D_0052E960[];
extern const char D_0052E950[];
extern const char D_0052E940[];
extern const char D_0052E930[];
extern const char D_0052E920[];
extern const char D_0052E910[];
extern const char D_0052E900[];
extern const char D_0052E8F0[];
extern const char D_0052E8E0[];
extern const char D_0052E8D0[];
extern const char D_0052E8C0[];
extern const char D_0052E8B0[];
extern const char D_0052E8A0[];
extern const char D_0052E890[];
extern const char D_0052E880[];
extern const char D_0052E870[];
extern const char D_0052E860[];
extern const char D_0052E850[];
extern const char D_0052E840[];
extern const char D_0052E830[];
extern const char D_0052E820[];
extern const char D_0052E810[];
extern const char D_0052E800[];
extern const char D_0052E7F0[];
extern const char D_0052E7E0[];
extern const char D_0052E7D0[];
extern const char D_0052E7C0[];
extern const char D_0052E7B0[];
extern const char D_0052E7A0[];
extern const char D_0052E790[];
extern const char D_0052E780[];
extern const char D_0052E770[];
extern const char D_0052E760[];
extern const char D_0052E750[];
extern const char D_0052E740[];
extern const char D_0052E730[];
extern const char D_0052E720[];
extern const char D_0052E710[];
extern const char D_0052E700[];
extern const char D_0052E6F0[];
extern const char D_0052E6E0[];
extern const char D_0052E6D0[];
extern const char D_0052E6C0[];
extern const char D_0052E6B0[];
extern const char D_0052E6A0[];
extern const char D_0052E690[];
extern const char D_0052E680[];
extern const char D_0052E670[];
extern const char D_0052E660[];
extern const char D_0052E650[];
extern const char D_0052E640[];
extern const char D_0052E630[];
extern const char D_0052E620[];
extern const char D_0052E610[];
extern const char D_0052E600[];
extern const char D_0052E5F0[];
extern const char D_0052E5E0[];
extern const char D_0052E5D0[];
extern const char D_0052E5C0[];
extern const char D_0052E5B0[];
extern const char D_0052E5A0[];
extern const char D_0052E590[];
extern const char D_0052E580[];
extern const char D_0052E570[];
extern const char D_0052E560[];
extern const char D_0052E550[];
extern const char D_0052E540[];
extern const char D_0052E530[];
extern const char D_0052E520[];
extern const char D_0052E510[];
extern const char D_0052E500[];
extern const char D_0052E4F0[];
extern const char D_0052E4E0[];
extern const char D_0052E4D0[];
extern const char D_0052E4C0[];
extern const char D_0052E4B0[];
extern const char D_0052E4A0[];
extern const char D_0052E490[];
extern const char D_0052E480[];
extern const char D_0052E470[];
extern const char D_0052E460[];
extern const char D_0052E450[];
extern const char D_0052E440[];
extern const char D_0052E430[];
extern const char D_0052E420[];
extern const char D_0052E410[];
extern const char D_0052E400[];
extern const char D_0052E3F0[];
extern const char D_0052E3E0[];
extern const char D_0052E3D0[];
extern const char D_0052E3C0[];
extern const char D_0052E3B0[];
extern const char D_0052E3A0[];
extern const char D_0052E390[];
extern const char D_0052E380[];
extern const char D_0052E370[];
extern const char D_0052E360[];
extern const char D_0052E350[];
extern const char D_0052E340[];
extern const char D_0052E330[];
extern const char D_0052E320[];
extern const char D_0052E310[];
extern const char D_0052E300[];
extern const char D_0052E2F0[];
extern const char D_0052E2E0[];
extern const char D_0052E2D0[];
extern const char D_0052E2C0[];
extern const char D_0052E2B0[];
extern const char D_0052E2A0[];
extern const char D_0052E290[];
extern const char D_0052E280[];
extern const char D_0052E270[];
extern const char D_0052E260[];
extern const char D_0052E250[];
extern const char D_0052E240[];
extern const char D_0052E230[];
extern const char D_0052E220[];
extern const char D_0052E210[];
extern const char D_0052E200[];
extern const char D_0052E1F0[];
extern const char D_0052E1E0[];
extern const char D_0052E1D0[];
extern const char D_0052E1C0[];
extern const char D_0052E1B0[];
extern const char D_0052E1A0[];
extern const char D_0052E190[];
extern const char D_0052E180[];
extern const char D_0052E170[];
extern const char D_0052E160[];
extern const char D_0052E150[];
extern const char D_0052E140[];
extern const char D_0052E130[];
extern const char D_0052E120[];
extern const char D_0052E110[];
extern const char D_0052E100[];
extern const char D_0052E0F0[];
extern const char D_0052E0E0[];
extern const char D_0052E0D0[];
extern const char D_0052E0C0[];
extern const char D_0052E0B0[];
extern const char D_0052E0A0[];
extern const char D_0052E090[];
extern const char D_0052E080[];
extern const char D_0052E070[];
extern const char D_0052E060[];
extern const char D_0052E050[];
extern const char D_0052E040[];
extern const char D_0052E030[];
extern const char D_0052E020[];
extern const char D_0052E010[];
extern const char D_0052E000[];
extern const char D_0052DFF0[];
extern const char D_0052DFE0[];
extern const char D_0052DFD0[];
extern const char D_0052DFC0[];
extern const char D_0052DFB0[];
extern const char D_0052DFA0[];
extern const char D_0052DF90[];
extern const char D_0052DF80[];
extern const char D_0052DF70[];
extern const char D_0052DF60[];
extern const char D_0052DF50[];
extern const char D_0052DF40[];
extern const char D_0052DF30[];
extern const char D_0052DF20[];
extern const char D_0052DF10[];
extern const char D_0052DF00[];
extern const char D_0052DEF0[];
extern const char D_0052DEE0[];
extern const char D_0052DED0[];
extern const char D_0052DEC0[];
extern const char D_0052DEB0[];
extern const char D_0052DEA0[];
extern const char D_0052DE90[];
extern const char D_0052DE80[];
extern const char D_0052DE70[];
extern const char D_0052DE60[];
extern const char D_0052DE50[];
extern const char D_0052F9E0[];
extern const char D_0052F9D0[];
extern const char D_0052F9C0[];
extern const char D_0052F9B0[];
extern const char D_0052F9A0[];
extern const char D_0052F990[];
extern const char D_0052F980[];
extern const char D_0052F970[];
extern const char D_0052F960[];
extern const char D_0052F950[];
extern const char D_0052F940[];
extern const char D_0052F930[];
extern const char D_0052F920[];
extern const char D_0052F910[];
extern const char D_0052F900[];
extern const char D_0052F8F0[];
extern const char D_0052F8E0[];
extern const char D_0052F8D0[];
extern const char D_0052F8C0[];
extern const char D_0052F8B0[];
extern const char D_0052F8A0[];
extern const char D_0052F890[];
extern const char D_0052F880[];
extern const char D_0052F870[];
extern const char D_0052F860[];
extern const char D_0052F850[];
extern const char D_0052F840[];
extern const char D_0052F830[];
extern const char D_0052F820[];
extern const char D_0052F810[];
extern const char D_0052F800[];
extern const char D_0052F7F0[];
extern const char D_0052F7E0[];
extern const char D_0052F7D0[];
extern const char D_0052F7C0[];
extern const char D_0052F7B0[];
extern const char D_0052F7A0[];
extern const char D_0052F790[];
extern const char D_0052F780[];
extern const char D_0052F770[];
extern const char D_0052F760[];
extern const char D_0052F750[];
extern const char D_0052F748[];
extern const char D_0052F740[];
extern const char D_0052F738[];
extern const char D_0052F730[];
extern const char D_0052F728[];
extern const char D_0052F720[];
extern const char D_0052F718[];
extern const char D_0052F710[];
extern const char D_0052F708[];
extern const char D_0052F700[];
extern const char D_0052F6F8[];
extern const char D_0052F6F0[];
extern const char D_0052F6E8[];
extern const char D_0052F6E0[];
extern const char D_0052F6D8[];
extern const char D_0052F6D0[];
extern const char D_0052F6C8[];
extern const char D_0052F6C0[];
extern const char D_0052F6B8[];
extern const char D_0052F6B0[];
extern const char D_0052F6A8[];
extern const char D_0052F6A0[];
extern const char D_0052F698[];
extern const char D_0052F690[];
extern const char D_0052F688[];
extern const char D_0052F680[];
extern const char D_0052F678[];
extern const char D_0052F670[];
extern const char D_0052F668[];
extern const char D_0052F660[];
extern const char D_0052F658[];
extern const char D_0052F650[];
extern const char D_0052F648[];
extern const char D_0052F640[];
extern const char D_0052F638[];
extern const char D_0052F630[];
extern const char D_0052F628[];
extern const char D_0052F620[];
extern const char D_0052F618[];
extern const char D_0052F610[];
extern const char D_0052F608[];
extern const char D_0052F600[];
extern const char D_0052F5F8[];
extern const char D_0052F5F0[];
extern const char D_0052F5E8[];
extern const char D_0052F5E0[];
extern const char D_0052F5D8[];
extern const char D_0052F5D0[];
extern const char D_0052F5C8[];
extern const char D_0052F5C0[];
extern const char D_0052F5B8[];
extern const char D_0052F5B0[];
extern const char D_0052F5A8[];
extern const char D_0052F5A0[];
extern const char D_0052F598[];
extern const char D_0052F590[];
extern const char D_0052F588[];
extern const char D_0052F580[];
extern const char D_0052F578[];
extern const char D_0052F570[];
extern const char D_0052F568[];
extern const char D_0052F560[];
extern const char D_0052F558[];
extern const char D_0052F550[];
extern const char D_0052F548[];
extern const char D_0052F540[];
extern const char D_0052F538[];
extern const char D_0052F530[];
extern const char D_0052F528[];
extern const char D_0052F520[];
extern const char D_0052F518[];
extern const char D_0052F510[];
extern const char D_0052F508[];
extern const char D_0052F500[];
extern const char D_0052F4F8[];
extern const char D_0052F4F0[];
extern const char D_0052F4E8[];
extern const char D_0052F4E0[];
extern const char D_0052F4D8[];
extern const char D_0052F4D0[];
extern const char D_0052F4C8[];
extern const char D_0052F4C0[];
extern const char D_0052F4B8[];
extern const char D_0052F4B0[];
extern const char D_0052F4A8[];
extern const char D_0052F4A0[];
extern const char D_0052F498[];
extern const char D_0052F490[];
extern const char D_0052F488[];
extern const char D_0052F480[];
extern const char D_0052F478[];
extern const char D_0052F470[];
extern const char D_0052F468[];
extern const char D_0052F460[];
extern const char D_0052F458[];
extern const char D_0052F450[];
extern const char D_0052F448[];
extern const char D_0052F440[];
extern const char D_0052F438[];
extern const char D_0052F430[];
extern const char D_0052F428[];
extern const char D_0052F420[];
extern const char D_0052F418[];
extern const char D_0052F410[];
extern const char D_0052F408[];
extern const char D_0052F400[];
extern const char D_0052F3F8[];
extern const char D_0052F3F0[];
extern const char D_0052F3E8[];
extern const char D_0052F3E0[];
extern const char D_0052F3D8[];
extern const char D_0052F3D0[];
extern const char D_0052F3C8[];
extern const char D_0052F3C0[];
extern const char D_0052F3B8[];
extern const char D_0052F3B0[];
extern const char D_0052F3A8[];
extern const char D_0052F3A0[];
extern const char D_0052F398[];
extern const char D_0052F390[];
extern const char D_0052F388[];
extern const char D_0052F380[];
extern const char D_0052F378[];
extern const char D_0052F370[];
extern const char D_0052F368[];
extern const char D_0052F360[];
extern const char D_0052F358[];
extern const char D_0052F350[];
extern const char D_0052F348[];
extern const char D_0052F340[];
extern const char D_0052F338[];
extern const char D_0052F330[];
extern const char D_0052FA00[];
extern const char D_0052F9F0[];
extern const char D_0052FA28[];
extern const char D_0052FA18[];
extern const char D_0052FA08[];
extern const char D_0052FA30[];
extern const char D_0052FA38[];
extern const char D_0052FC70[];
extern const char D_005505B8[];
extern const char D_005505B0[];
extern const char D_005505A8[];
extern const char D_0052FC68[];
extern const char D_005505A0[];
extern const char D_00550598[];
extern const char D_00550590[];
extern const char D_00550588[];
extern const char D_00550580[];
extern const char D_00550578[];
extern const char D_0052FC60[];
extern const char D_00550570[];
extern const char D_0052FC58[];
extern const char D_00550568[];
extern const char D_0052FC50[];
extern const char D_00550560[];
extern const char D_00550558[];
extern const char D_00550550[];
extern const char D_0052FC48[];
extern const char D_0052FC40[];
extern const char D_00550548[];
extern const char D_00550540[];
extern const char D_0052FC38[];
extern const char D_00550538[];
extern const char D_00550530[];
extern const char D_0052FC30[];
extern const char D_00550528[];
extern const char D_0052FC28[];
extern const char D_0052FC20[];
extern const char D_0052FC18[];
extern const char D_00550520[];
extern const char D_0052FC10[];
extern const char D_00550518[];
extern const char D_0052FC08[];
extern const char D_00550510[];
extern const char D_0052FC00[];
extern const char D_00550508[];
extern const char D_0052FBF8[];
extern const char D_0052FBF0[];
extern const char D_00550500[];
extern const char D_0052FBE8[];
extern const char D_0052FBE0[];
extern const char D_005504F8[];
extern const char D_005504F0[];
extern const char D_005504E8[];
extern const char D_0052FBD8[];
extern const char D_0052FBD0[];
extern const char D_005504E0[];
extern const char D_0052FBC8[];
extern const char D_005504D8[];
extern const char D_0052FBC0[];
extern const char D_005504D0[];
extern const char D_0052FBB8[];
extern const char D_0052FBB0[];
extern const char D_0052FBA8[];
extern const char D_0052FBA0[];
extern const char D_0052FB98[];
extern const char D_0052FB90[];
extern const char D_005504C8[];
extern const char D_005504C0[];
extern const char D_005504B8[];
extern const char D_005504B0[];
extern const char D_0052FB88[];
extern const char D_0052FB80[];
extern const char D_005504A8[];
extern const char D_0052FB78[];
extern const char D_0052FB70[];
extern const char D_0052FB68[];
extern const char D_0052FB60[];
extern const char D_005504A0[];
extern const char D_0052FB58[];
extern const char D_00550498[];
extern const char D_0052FB50[];
extern const char D_0052FB48[];
extern const char D_0052FB40[];
extern const char D_0052FB38[];
extern const char D_00550490[];
extern const char D_00550488[];
extern const char D_00550480[];
extern const char D_0052FB20[];
extern const char D_0052FB18[];
extern const char D_0052FB10[];
extern const char D_00550478[];
extern const char D_0052FB08[];
extern const char D_00550470[];
extern const char D_0052FB00[];
extern const char D_00550468[];
extern const char D_00550460[];
extern const char D_0052FAF8[];
extern const char D_00550458[];
extern const char D_0052FAF0[];
extern const char D_00550450[];
extern const char D_00550448[];
extern const char D_00550440[];
extern const char D_0052FAE8[];
extern const char D_00550438[];
extern const char D_00550430[];
extern const char D_0052FAE0[];
extern const char D_00550428[];
extern const char D_0052FAD8[];
extern const char D_00550420[];
extern const char D_00550418[];
extern const char D_00550410[];
extern const char D_00550408[];
extern const char D_0052FAD0[];
extern const char D_00550400[];
extern const char D_005503F8[];
extern const char D_005503F0[];
extern const char D_005503E8[];
extern const char D_005503E0[];
extern const char D_005503D8[];
extern const char D_005503D0[];
extern const char D_005503C8[];
extern const char D_0052FAC8[];
extern const char D_005503C0[];
extern const char D_005503B8[];
extern const char D_005503B0[];
extern const char D_005503A8[];
extern const char D_005503A0[];
extern const char D_0052FAC0[];
extern const char D_0052FAB8[];
extern const char D_0052FAB0[];
extern const char D_00550398[];
extern const char D_00550390[];
extern const char D_00550388[];
extern const char D_00550380[];
extern const char D_00550378[];
extern const char D_0052FAA8[];
extern const char D_00550370[];
extern const char D_00550368[];
extern const char D_00550360[];
extern const char D_00550358[];
extern const char D_00550350[];
extern const char D_00550348[];
extern const char D_00550340[];
extern const char D_00550338[];
extern const char D_00550330[];
extern const char D_00550328[];
extern const char D_00550320[];
extern const char D_00550318[];
extern const char D_00550310[];
extern const char D_00550308[];
extern const char D_00550300[];
extern const char D_005502F8[];
extern const char D_005502F0[];
extern const char D_005502E8[];
extern const char D_005502E0[];
extern const char D_005502D8[];
extern const char D_005502D0[];
extern const char D_005502C8[];
extern const char D_005502C0[];
extern const char D_005502B8[];
extern const char D_005502B0[];
extern const char D_0052FAA0[];
extern const char D_0052FA98[];
extern const char D_0052FA90[];
extern const char D_0052FA88[];
extern const char D_0052FA80[];
extern const char D_0052FA78[];
extern const char D_0052FA70[];
extern const char D_0052FA68[];
extern const char D_0052FA60[];
extern const char D_0052FA58[];
extern const char D_0052FA50[];
extern const char D_0052FA48[];
extern const char D_0052FD30[];
extern const char D_0052FD20[];
extern const char D_0052FD10[];
extern const char D_0052FD00[];
extern const char D_0052FCF0[];
extern const char D_0052FCE0[];
extern const char D_0052FCD0[];
extern const char D_0052FCC0[];
extern const char D_0052FCB0[];
extern const char D_0052FCA0[];
extern const char D_0052FC90[];
extern const char D_0052FC80[];
extern const char D_00530198[];
extern const char D_00530188[];
extern const char D_00530178[];
extern const char D_00530168[];
extern const char D_00530158[];
extern const char D_00530148[];
extern const char D_00530138[];
extern const char D_00530128[];
extern const char D_00530118[];
extern const char D_00530108[];
extern const char D_005300F8[];
extern const char D_005300E8[];
extern const char D_005300D8[];
extern const char D_005300C8[];
extern const char D_005300B8[];
extern const char D_005300A8[];
extern const char D_00530098[];
extern const char D_00530088[];
extern const char D_00530078[];
extern const char D_00530068[];
extern const char D_00530058[];
extern const char D_00530048[];
extern const char D_00530038[];
extern const char D_00530028[];
extern const char D_00530018[];
extern const char D_00530008[];
extern const char D_0052FFF8[];
extern const char D_0052FFE8[];
extern const char D_0052FFD8[];
extern const char D_0052FFC8[];
extern const char D_0052FFB8[];
extern const char D_0052FFA8[];
extern const char D_0052FF98[];
extern const char D_0052FF88[];
extern const char D_0052FF78[];
extern const char D_0052FF68[];
extern const char D_0052FF58[];
extern const char D_0052FF48[];
extern const char D_0052FF38[];
extern const char D_0052FF28[];
extern const char D_0052FF18[];
extern const char D_0052FF08[];
extern const char D_0052FEF8[];
extern const char D_0052FEE8[];
extern const char D_0052FED8[];
extern const char D_0052FEC8[];
extern const char D_0052FEB8[];
extern const char D_0052FEA8[];
extern const char D_0052FE98[];
extern const char D_0052FE88[];
extern const char D_0052FE78[];
extern const char D_0052FE68[];
extern const char D_0052FE58[];
extern const char D_0052FE48[];
extern const char D_0052FE38[];
extern const char D_0052FE28[];
extern const char D_0052FE18[];
extern const char D_0052FE08[];
extern const char D_0052FDF8[];
extern const char D_0052FDE8[];
extern const char D_0052FDD8[];
extern const char D_0052FDC8[];
extern const char D_0052FDB8[];
extern const char D_0052FDA8[];
extern const char D_0052FD98[];
extern const char D_0052FD88[];
extern const char D_0052FD78[];
extern const char D_0052FD68[];
extern const char D_0052FD58[];
extern const char D_0052FD48[];
extern const char D_005301A0[];
extern const char D_005301B0[];
extern const char D_005301B8[];
extern const char D_00530280[];
extern const char D_00530270[];
extern const char D_00530260[];
extern const char D_00530250[];
extern const char D_00530240[];
extern const char D_00530230[];
extern const char D_00530220[];
extern const char D_00530218[];
extern const char D_00530208[];
extern const char D_005301F0[];
extern const char D_005301E0[];
extern const char D_005301D0[];
extern const char D_005301C0[];
extern const char D_005302D8[];
extern const char D_005302D0[];
extern const char D_005302C0[];
extern const char D_005302B8[];
extern const char D_005302A8[];
extern const char D_00530298[];
extern const char D_00530288[];
extern const char D_005305B8[];
extern const char D_005305A8[];
extern const char D_00530598[];
extern const char D_00530588[];
extern const char D_00530578[];
extern const char D_00530568[];
extern const char D_00530558[];
extern const char D_00530548[];
extern const char D_00530538[];
extern const char D_00530528[];
extern const char D_00530518[];
extern const char D_00530508[];
extern const char D_005304F8[];
extern const char D_005304E8[];
extern const char D_005304D0[];
extern const char D_005304C0[];
extern const char D_005304B0[];
extern const char D_005304A0[];
extern const char D_00530490[];
extern const char D_00530480[];
extern const char D_00530470[];
extern const char D_00530460[];
extern const char D_00530450[];
extern const char D_00530440[];
extern const char D_00530430[];
extern const char D_00530420[];
extern const char D_00530410[];
extern const char D_00530400[];
extern const char D_005303F0[];
extern const char D_005303E0[];
extern const char D_005303C8[];
extern const char D_005303B8[];
extern const char D_005303A8[];
extern const char D_00530398[];
extern const char D_00530388[];
extern const char D_00530378[];
extern const char D_00530368[];
extern const char D_00530358[];
extern const char D_00530348[];
extern const char D_00530338[];
extern const char D_00530328[];
extern const char D_00530310[];
extern const char D_00530300[];
extern const char D_005302F0[];
extern const char D_005302E0[];
extern const char D_005305C0[];
extern const char D_00530790[];
extern const char D_00530778[];
extern const char D_00530760[];
extern const char D_00530748[];
extern const char D_00530730[];
extern const char D_00530718[];
extern const char D_00530700[];
extern const char D_005306E8[];
extern const char D_005306D0[];
extern const char D_005306B8[];
extern const char D_005306A0[];
extern const char D_00530688[];
extern const char D_00530670[];
extern const char D_00530658[];
extern const char D_00530640[];
extern const char D_00530628[];
extern const char D_00530610[];
extern const char D_005305F8[];
extern const char D_005305E0[];
extern const char D_005305C8[];
extern const char D_005307A0[];
extern const char D_005307E8[];
extern const char D_005307E0[];
extern const char D_005307D8[];
extern const char D_005307D0[];
extern const char D_005307C8[];
extern const char D_005307C0[];
extern const char D_005307B8[];
extern const char D_005307B0[];
extern const char D_005307A8[];
extern const char D_005505C0[];

const char *D_003DC5C0[284] = {
    D_00528BB0, D_00528BA0, D_00528B90, D_00528B80,
    D_00528B70, D_00528B60, D_00528B50, D_00528B40,
    D_00528B30, D_00528B20, D_00528B10, D_00528B00,
    D_00528AF0, D_00528AE0, D_00528AD0, D_00528AC0,
    D_00528AB0, D_00528AA0, D_00528A90, D_00528A80,
    D_00528A70, D_00528A60, D_00528A50, D_00528A40,
    D_00528A30, D_00528A20, D_00528A10, D_00528A00,
    D_005289F0, D_005289E0, D_005289D0, D_005289C0,
    D_005289B0, D_005289A0, D_00528990, D_00528980,
    D_00528970, D_00528960, D_00528950, D_00528940,
    D_00528930, D_00528920, D_00528910, D_00528900,
    D_005288F0, D_005288E0, D_005288D0, D_005288C0,
    D_005288B0, D_005288A0, D_00528890, D_00528880,
    D_00528870, D_00528860, D_00528850, D_00528840,
    D_00528830, D_00528820, D_00528810, D_00528800,
    D_005287F0, D_005287E0, D_005287D0, D_005287C0,
    D_005287B0, D_005287A0, D_00528790, D_00528780,
    D_00528770, D_00528760, D_00528750, D_00528740,
    D_00528730, D_00528720, D_00528710, D_00528700,
    D_005286F0, D_005286E0, D_005286D0, D_005286C0,
    D_005286B0, D_005286A0, D_00528690, D_00528680,
    D_00528670, D_00528660, D_00528650, D_00528640,
    D_00528630, D_00528620, D_00528610, D_00528600,
    D_005285F0, D_005285E0, D_005285D0, D_005285C0,
    D_005285B0, D_005285A0, D_00528590, D_00528580,
    D_00528570, D_00528560, D_00528550, D_00528540,
    D_00528530, D_00528520, D_00528510, D_00528500,
    D_005284F0, D_005284E0, D_005284D0, D_005284C0,
    D_005284B0, D_005284A0, D_00528490, D_00528480,
    D_00528470, D_00528460, D_00528450, D_00528440,
    D_00528430, D_00528420, D_00528410, D_00528400,
    D_005283F0, D_005283E0, D_005283D0, D_005283C0,
    D_005283B0, D_005283A0, D_00528390, D_00528380,
    D_00528370, D_00528360, D_00528350, D_00528340,
    D_00528330, D_00528320, D_00528310, D_00528300,
    D_005282F0, D_005282E0, D_005282D0, D_005282C0,
    D_005282B0, D_005282A0, D_00528290, D_00528280,
    D_00528270, D_00528260, D_00528250, D_00528240,
    D_00528230, D_00528220, D_00528210, D_00528200,
    D_005281F0, D_005281E0, D_005281D0, D_005281C0,
    D_005281B0, D_005281A0, D_00528190, D_00528180,
    D_00528170, D_00528160, D_00528150, D_00528140,
    D_00528130, D_00528120, D_00528110, D_00528100,
    D_005280F0, D_005280E0, D_005280D0, D_005280C0,
    D_005280B0, D_005280A0, D_00528090, D_00528080,
    D_00528070, D_00528060, D_00528050, D_00528040,
    D_00528030, D_00528020, D_00528010, D_00528000,
    D_00527FF0, D_00527FE0, D_00527FD0, D_00527FC0,
    D_00527FB0, D_00527FA0, D_00527F90, D_00527F80,
    D_00527F70, D_00527F60, D_00527F50, D_00527F40,
    D_00527F30, D_00527F20, D_00527F10, D_00527F00,
    D_00527EF0, D_00527EE0, D_00527ED0, D_00527EC0,
    D_00527EB0, D_00527EA0, D_00527E90, D_00527E80,
    D_00527E70, D_00527E60, D_00527E50, D_00527E40,
    D_00527E30, D_00527E20, D_00527E10, D_00527E00,
    D_00527DF0, D_00527DE0, D_00527DD0, D_00527DC0,
    D_00527DB0, D_00527DA0, D_00527D90, D_00527D80,
    D_00527D70, D_00527D60, D_00527D50, D_00527D40,
    D_00527D30, D_00527D20, D_00527D10, D_00527D00,
    D_00527CF0, D_00527CE0, D_00527CD0, D_00527CC0,
    D_00527CB0, D_00527CA0, D_00527C90, D_00527C80,
    D_00527C70, D_00527C60, D_00527C50, D_00527C40,
    D_00527C30, D_00527C20, D_00527C10, D_00527C00,
    D_00527BF0, D_00527BE0, D_00527BD0, D_00527BC0,
    D_00527BB0, D_00527BA0, D_00527B90, D_00527B80,
    D_00527B70, D_00527B60, D_00527B50, D_00527B40,
    D_00527B30, D_00527B20, D_00527B10, D_00527B00,
    D_00527AF0, D_00527AE0, D_00527AD0, D_00527AC0,
    D_00527AB0, D_00527AA0, D_00527A90, D_00527A80,
    D_00527A70, D_00527A60, D_00527A50, D_00527A40,
    D_00527A30, D_00527A20, D_00527A10, D_00527A00
};

const char *D_003DCA30[70] = {
    D_00528DF0, D_00528DE0, D_00528DD8, D_00528DD0,
    D_00528DC8, D_00528DC0, D_00528DB8, D_00528DB0,
    D_00528DA8, D_00528DA0, D_00528D98, D_00528D90,
    D_00528D88, D_00528D80, D_00528D78, D_00528D70,
    D_00528D68, D_00528D60, D_00528D58, D_00528D50,
    D_00528D48, D_00528D40, D_00528D38, D_00528D30,
    D_00528D28, D_00528D20, D_00528D18, D_00528D10,
    D_00528D08, D_00528D00, D_00528CF8, D_00528CF0,
    D_00528CE8, D_00528CE0, D_00528CD8, D_00528CD0,
    D_00528CC8, D_00528CC0, D_00528CB8, D_00528CB0,
    D_00528CA8, D_00528CA0, D_00528C98, D_00528C90,
    D_00528C88, D_00528C80, D_00528C78, D_00528C70,
    D_00528C68, D_00528C60, D_00528C58, D_00528C50,
    D_00528C48, D_00528C40, D_00528C38, D_00528C30,
    D_00528C28, D_00528C20, D_00528C18, D_00528C10,
    D_00528C08, D_00528C00, D_00528BF8, D_00528BF0,
    D_00528BE8, D_00528BE0, D_00528BD8, D_00528BD0,
    D_00528BC8, D_00528BC0
};

const char *D_003DCB48[2] = {
    D_005502A8, 0
};

const char *D_003DCB50[2] = {
    D_005502A8, 0
};

const char *D_003DCB58[284] = {
    D_00528E00, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0
};

const char *D_003DCFC8[284] = {
    D_00528E10, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0
};

const char *D_003DD438[74] = {
    D_00529250, D_00529240, D_00529230, D_00529220,
    D_00529210, D_00529200, D_005291F0, D_005291E0,
    D_005291D0, D_005291C0, D_005291B0, D_005291A0,
    D_00529190, D_00529180, D_00529170, D_00529160,
    D_00529150, D_00529140, D_00529130, D_00529120,
    D_00529110, D_00529100, D_005290F0, D_005290E0,
    D_005290D0, D_005290C0, D_005290B8, D_005290B0,
    D_005290A8, D_005290A0, D_00529098, D_00529090,
    D_00529088, D_00529078, D_00529068, D_00529058,
    D_00529048, D_00529038, D_00529028, D_00529018,
    D_00529008, D_00528FF8, D_00528FE8, D_00528FD8,
    D_00528FC8, D_00528FB8, D_00528FA8, D_00528F98,
    D_00528F88, D_00528F78, D_00528F68, D_00528F58,
    D_00528F48, D_00528F38, D_00528F28, D_00528F20,
    D_00528F18, D_00528F10, D_00528F00, D_00528EF0,
    D_00528EE0, D_00528ED0, D_00528EC0, D_00528EB0,
    D_00528EA0, D_00528E90, D_00528E80, D_00528E70,
    D_00528E60, D_00528E50, D_00528E40, D_00528E30,
    D_00528E20, 0
};

const char *D_003DD560[84] = {
    D_00529788, D_00529778, D_00529768, D_00529758,
    D_00529748, D_00529738, D_00529728, D_00529718,
    D_00529708, D_005296F8, D_005296E8, D_005296D8,
    D_005296C8, D_005296B8, D_005296A8, D_00529698,
    D_00529688, D_00529678, D_00529668, D_00529658,
    D_00529648, D_00529638, D_00529628, D_00529618,
    D_00529608, D_005295F8, D_005295E8, D_005295D8,
    D_005295C8, D_005295B8, D_005295A8, D_00529598,
    D_00529588, D_00529578, D_00529568, D_00529558,
    D_00529548, D_00529538, D_00529528, D_00529518,
    D_00529508, D_005294F8, D_005294E8, D_005294D8,
    D_005294C8, D_005294B8, D_005294A8, D_00529498,
    D_00529488, D_00529478, D_00529468, D_00529458,
    D_00529448, D_00529438, D_00529428, D_00529418,
    D_00529408, D_005293F8, D_005293E8, D_005293D8,
    D_005293C8, D_005293B8, D_005293A8, D_005293A0,
    D_00529390, D_00529380, D_00529370, D_00529360,
    D_00529350, D_00529340, D_00529330, D_00529320,
    D_00529310, D_00529300, D_005292F0, D_005292E0,
    D_005292D0, D_005292C0, D_005292B0, D_005292A0,
    D_00529290, D_00529280, D_00529270, D_00529260
};

const char *D_003DD6B0[70] = {
    D_00529BB0, D_00529BA0, D_00529B90, D_00529B80,
    D_00529B70, D_00529B60, D_00529B50, D_00529B40,
    D_00529B30, D_00529B20, D_00529B10, D_00529B00,
    D_00529AF0, D_00529AE0, D_00529AD0, D_00529AC0,
    D_00529AB0, D_00529AA0, D_00529A90, D_00529A80,
    D_00529A70, D_00529A60, D_00529A50, D_00529A40,
    D_00529A30, D_00529A20, D_00529A10, D_00529A00,
    D_005299F0, D_005299E0, D_005299D0, D_005299C0,
    D_005299B0, D_005299A0, D_00529990, D_00529980,
    D_00529970, D_00529960, D_00529950, D_00529940,
    D_00529930, D_00529920, D_00529910, D_00529900,
    D_005298F0, D_005298E8, D_005298E0, D_005298D8,
    D_005298D0, D_005298C8, D_005298C0, D_005298B8,
    D_005298A8, D_00529898, D_00529888, D_00529878,
    D_00529868, D_00529858, D_00529848, D_00529838,
    D_00529828, D_00529818, D_00529808, D_005297F8,
    D_005297E8, D_005297D8, D_005297C8, D_005297B8,
    D_005297A8, D_00529798
};

const char *D_003DD7C8[88] = {
    D_0052A118, D_0052A108, D_0052A0F8, D_0052A0E8,
    D_0052A0D8, D_0052A0C8, D_0052A0B8, D_0052A0A8,
    D_0052A098, D_0052A088, D_0052A078, D_0052A068,
    D_0052A058, D_0052A048, D_0052A038, D_0052A028,
    D_0052A018, D_0052A008, D_00529FF8, D_00529FE8,
    D_00529FD8, D_00529FC8, D_00529FB8, D_00529FA8,
    D_00529F98, D_00529F88, D_00529F78, D_00529F68,
    D_00529F58, D_00529F48, D_00529F38, D_00529F28,
    D_00529F18, D_00529F08, D_00529EF8, D_00529EE8,
    D_00529ED8, D_00529EC8, D_00529EB8, D_00529EA8,
    D_00529E98, D_00529E88, D_00529E78, D_00529E68,
    D_00529E58, D_00529E48, D_00529E38, D_00529E28,
    D_00529E18, D_00529E08, D_00529DF8, D_00529DE8,
    D_00529DD8, D_00529DC8, D_00529DB8, D_00529DA8,
    D_00529D98, D_00529D88, D_00529D78, D_00529D68,
    D_00529D58, D_00529D48, D_00529D38, D_00529D28,
    D_00529D18, D_00529D08, D_00529CF8, D_00529CE8,
    D_00529CD8, D_00529CC8, D_00529CB8, D_00529CA8,
    D_00529C98, D_00529C88, D_00529C78, D_00529C68,
    D_00529C58, D_00529C48, D_00529C38, D_00529C28,
    D_00529C18, D_00529C08, D_00529C00, D_00529BF8,
    D_00529BF0, D_00529BE0, D_00529BD0, D_00529BC0
};

const char *D_003DD928[398] = {
    D_0052B9B0, D_0052B9A0, D_0052B990, D_0052B980,
    D_0052B970, D_0052B960, D_0052B950, D_0052B940,
    D_0052B930, D_0052B920, D_0052B910, D_0052B900,
    D_0052B8F0, D_0052B8E0, D_0052B8D0, D_0052B8C0,
    D_0052B8B0, D_0052B8A0, D_0052B890, D_0052B880,
    D_0052B870, D_0052B860, D_0052B850, D_0052B840,
    D_0052B830, D_0052B820, D_0052B810, D_0052B800,
    D_0052B7F0, D_0052B7E0, D_0052B7D0, D_0052B7C0,
    D_0052B7B0, D_0052B7A0, D_0052B790, D_0052B780,
    D_0052B770, D_0052B760, D_0052B750, D_0052B740,
    D_0052B730, D_0052B720, D_0052B710, D_0052B700,
    D_0052B6F0, D_0052B6E0, D_0052B6D0, D_0052B6C0,
    D_0052B6B0, D_0052B6A0, D_0052B690, D_0052B680,
    D_0052B670, D_0052B660, D_0052B650, D_0052B640,
    D_0052B630, D_0052B620, D_0052B610, D_0052B600,
    D_0052B5F0, D_0052B5E0, D_0052B5D0, D_0052B5C0,
    D_0052B5B0, D_0052B5A0, D_0052B590, D_0052B580,
    D_0052B570, D_0052B560, D_0052B550, D_0052B540,
    D_0052B530, D_0052B520, D_0052B510, D_0052B500,
    D_0052B4F0, D_0052B4E0, D_0052B4D0, D_0052B4C0,
    D_0052B4B0, D_0052B4A0, D_0052B490, D_0052B480,
    D_0052B470, D_0052B460, D_0052B450, D_0052B440,
    D_0052B430, D_0052B420, D_0052B410, D_0052B400,
    D_0052B3F0, D_0052B3E0, D_0052B3D0, D_0052B3C0,
    D_0052B3B0, D_0052B3A0, D_0052B390, D_0052B380,
    D_0052B370, D_0052B360, D_0052B350, D_0052B340,
    D_0052B330, D_0052B320, D_0052B310, D_0052B300,
    D_0052B2F0, D_0052B2E0, D_0052B2D0, D_0052B2C0,
    D_0052B2B0, D_0052B2A0, D_0052B290, D_0052B280,
    D_0052B270, D_0052B260, D_0052B250, D_0052B240,
    D_0052B230, D_0052B220, D_0052B210, D_0052B200,
    D_0052B1F0, D_0052B1E0, D_0052B1D0, D_0052B1C0,
    D_0052B1B0, D_0052B1A0, D_0052B190, D_0052B180,
    D_0052B170, D_0052B160, D_0052B150, D_0052B140,
    D_0052B130, D_0052B120, D_0052B110, D_0052B100,
    D_0052B0F0, D_0052B0E0, D_0052B0D0, D_0052B0C0,
    D_0052B0B0, D_0052B0A0, D_0052B090, D_0052B080,
    D_0052B070, D_0052B060, D_0052B050, D_0052B040,
    D_0052B030, D_0052B020, D_0052B010, D_0052B000,
    D_0052AFF0, D_0052AFE0, D_0052AFD0, D_0052AFC0,
    D_0052AFB0, D_0052AFA0, D_0052AF90, D_0052AF80,
    D_0052AF70, D_0052AF60, D_0052AF50, D_0052AF40,
    D_0052AF30, D_0052AF20, D_0052AF10, D_0052AF00,
    D_0052AEF0, D_0052AEE0, D_0052AED0, D_0052AEC0,
    D_0052AEB0, D_0052AEA0, D_0052AE90, D_0052AE80,
    D_0052AE70, D_0052AE60, D_0052AE50, D_0052AE40,
    D_0052AE30, D_0052AE20, D_0052AE10, D_0052AE00,
    D_0052ADF0, D_0052ADE0, D_0052ADD0, D_0052ADC0,
    D_0052ADB0, D_0052ADA0, D_0052AD90, D_0052AD80,
    D_0052AD70, D_0052AD60, D_0052AD50, D_0052AD40,
    D_0052AD30, D_0052AD20, D_0052AD10, D_0052AD00,
    D_0052ACF0, D_0052ACE0, D_0052ACD0, D_0052ACC0,
    D_0052ACB0, D_0052ACA0, D_0052AC90, D_0052AC80,
    D_0052AC70, D_0052AC60, D_0052AC50, D_0052AC40,
    D_0052AC30, D_0052AC20, D_0052AC10, D_0052AC00,
    D_0052ABF0, D_0052ABE0, D_0052ABD0, D_0052ABC0,
    D_0052ABB0, D_0052ABA0, D_0052AB90, D_0052AB80,
    D_0052AB70, D_0052AB60, D_0052AB50, D_0052AB40,
    D_0052AB30, D_0052AB20, D_0052AB10, D_0052AB00,
    D_0052AAF0, D_0052AAE0, D_0052AAD0, D_0052AAC0,
    D_0052AAB0, D_0052AAA0, D_0052AA90, D_0052AA80,
    D_0052AA70, D_0052AA60, D_0052AA50, D_0052AA40,
    D_0052AA30, D_0052AA20, D_0052AA10, D_0052AA00,
    D_0052A9F0, D_0052A9E0, D_0052A9D0, D_0052A9C0,
    D_0052A9B0, D_0052A9A0, D_0052A990, D_0052A980,
    D_0052A970, D_0052A960, D_0052A950, D_0052A940,
    D_0052A930, D_0052A920, D_0052A910, D_0052A900,
    D_0052A8F0, D_0052A8E0, D_0052A8D0, D_0052A8C0,
    D_0052A8B0, D_0052A8A0, D_0052A890, D_0052A880,
    D_0052A870, D_0052A860, D_0052A850, D_0052A840,
    D_0052A830, D_0052A820, D_0052A810, D_0052A800,
    D_0052A7F0, D_0052A7E0, D_0052A7D0, D_0052A7C0,
    D_0052A7B0, D_0052A7A0, D_0052A790, D_0052A780,
    D_0052A770, D_0052A760, D_0052A750, D_0052A740,
    D_0052A730, D_0052A720, D_0052A710, D_0052A700,
    D_0052A6F0, D_0052A6E0, D_0052A6D0, D_0052A6C0,
    D_0052A6B0, D_0052A6A0, D_0052A690, D_0052A680,
    D_0052A670, D_0052A660, D_0052A650, D_0052A640,
    D_0052A630, D_0052A620, D_0052A610, D_0052A600,
    D_0052A5F0, D_0052A5E0, D_0052A5D0, D_0052A5C0,
    D_0052A5B0, D_0052A5A0, D_0052A590, D_0052A580,
    D_0052A570, D_0052A560, D_0052A550, D_0052A540,
    D_0052A530, D_0052A520, D_0052A510, D_0052A500,
    D_0052A4F0, D_0052A4E0, D_0052A4D0, D_0052A4C0,
    D_0052A4B0, D_0052A4A0, D_0052A490, D_0052A480,
    D_0052A470, D_0052A460, D_0052A450, D_0052A440,
    D_0052A430, D_0052A420, D_0052A410, D_0052A400,
    D_0052A3F0, D_0052A3E0, D_0052A3D0, D_0052A3C0,
    D_0052A3B0, D_0052A3A0, D_0052A390, D_0052A380,
    D_0052A370, D_0052A360, D_0052A350, D_0052A340,
    D_0052A330, D_0052A320, D_0052A310, D_0052A300,
    D_0052A2F0, D_0052A2E0, D_0052A2D0, D_0052A2C0,
    D_0052A2B0, D_0052A2A0, D_0052A290, D_0052A280,
    D_0052A270, D_0052A260, D_0052A250, D_0052A240,
    D_0052A230, D_0052A220, D_0052A210, D_0052A200,
    D_0052A1F0, D_0052A1E0, D_0052A1D0, D_0052A1C0,
    D_0052A1B0, D_0052A1A0, D_0052A190, D_0052A180,
    D_0052A170, D_0052A160, D_0052A158, D_0052A150,
    D_0052A148, D_0052A140, D_0052A138, D_0052A130,
    D_0052A128, 0
};

const char *D_003DDF60[160] = {
    D_0052BEB0, D_0052BEA8, D_0052BEA0, D_0052BE98,
    D_0052BE90, D_0052BE88, D_0052BE80, D_0052BE78,
    D_0052BE70, D_0052BE68, D_0052BE60, D_0052BE58,
    D_0052BE50, D_0052BE48, D_0052BE40, D_0052BE38,
    D_0052BE30, D_0052BE28, D_0052BE20, D_0052BE18,
    D_0052BE10, D_0052BE08, D_0052BE00, D_0052BDF8,
    D_0052BDF0, D_0052BDE8, D_0052BDE0, D_0052BDD8,
    D_0052BDD0, D_0052BDC8, D_0052BDC0, D_0052BDB8,
    D_0052BDB0, D_0052BDA8, D_0052BDA0, D_0052BD98,
    D_0052BD90, D_0052BD88, D_0052BD80, D_0052BD78,
    D_0052BD70, D_0052BD68, D_0052BD60, D_0052BD58,
    D_0052BD50, D_0052BD48, D_0052BD40, D_0052BD38,
    D_0052BD30, D_0052BD28, D_0052BD20, D_0052BD18,
    D_0052BD10, D_0052BD08, D_0052BD00, D_0052BCF8,
    D_0052BCF0, D_0052BCE8, D_0052BCE0, D_0052BCD8,
    D_0052BCD0, D_0052BCC8, D_0052BCC0, D_0052BCB8,
    D_0052BCB0, D_0052BCA8, D_0052BCA0, D_0052BC98,
    D_0052BC90, D_0052BC88, D_0052BC80, D_0052BC78,
    D_0052BC70, D_0052BC68, D_0052BC60, D_0052BC58,
    D_0052BC50, D_0052BC48, D_0052BC40, D_0052BC38,
    D_0052BC30, D_0052BC28, D_0052BC20, D_0052BC18,
    D_0052BC10, D_0052BC08, D_0052BC00, D_0052BBF8,
    D_0052BBF0, D_0052BBE8, D_0052BBE0, D_0052BBD8,
    D_0052BBD0, D_0052BBC8, D_0052BBC0, D_0052BBB8,
    D_0052BBB0, D_0052BBA8, D_0052BBA0, D_0052BB98,
    D_0052BB90, D_0052BB88, D_0052BB80, D_0052BB78,
    D_0052BB70, D_0052BB68, D_0052BB60, D_0052BB58,
    D_0052BB50, D_0052BB48, D_0052BB40, D_0052BB38,
    D_0052BB30, D_0052BB28, D_0052BB20, D_0052BB18,
    D_0052BB10, D_0052BB08, D_0052BB00, D_0052BAF8,
    D_0052BAF0, D_0052BAE8, D_0052BAE0, D_0052BAD8,
    D_0052BAD0, D_0052BAC8, D_0052BAC0, D_0052BAB8,
    D_0052BAB0, D_0052BAA8, D_0052BAA0, D_0052BA98,
    D_0052BA90, D_0052BA88, D_0052BA80, D_0052BA78,
    D_0052BA70, D_0052BA68, D_0052BA60, D_0052BA58,
    D_0052BA50, D_0052BA48, D_0052BA40, D_0052BA38,
    D_0052BA30, D_0052BA28, D_0052BA20, D_0052BA18,
    D_0052BA10, D_0052BA08, D_0052BA00, D_0052B9F8,
    D_0052B9F0, D_0052B9E8, D_0052B9E0, D_0052B9D8,
    D_0052B9D0, D_0052B9C8, D_0052B9C0, 0
};

const char *D_003DE1E0[8] = {
    D_0052BF20, D_0052BF10, D_0052BF00, D_0052BEF0,
    D_0052BEE0, D_0052BED0, D_0052BEC0, 0
};

const char *D_003DE200[8] = {
    D_0052BF90, D_0052BF80, D_0052BF70, D_0052BF60,
    D_0052BF50, D_0052BF40, D_0052BF30, 0
};

const char *D_003DE220[8] = {
    D_0052BFD8, D_0052BFD0, D_0052BFC8, D_0052BFC0,
    D_0052BFB8, D_0052BFB0, D_0052BFA0, 0
};

const char *D_003DE240[134] = {
    D_0052C838, D_0052C828, D_0052C818, D_0052C808,
    D_0052C7F8, D_0052C7E8, D_0052C7D8, D_0052C7C8,
    D_0052C7B8, D_0052C7A8, D_0052C798, D_0052C788,
    D_0052C778, D_0052C768, D_0052C758, D_0052C748,
    D_0052C738, D_0052C728, D_0052C718, D_0052C708,
    D_0052C6F8, D_0052C6E8, D_0052C6D8, D_0052C6C8,
    D_0052C6B8, D_0052C6A8, D_0052C698, D_0052C688,
    D_0052C678, D_0052C668, D_0052C658, D_0052C648,
    D_0052C638, D_0052C628, D_0052C618, D_0052C608,
    D_0052C5F8, D_0052C5E8, D_0052C5D8, D_0052C5C8,
    D_0052C5B8, D_0052C5A8, D_0052C598, D_0052C588,
    D_0052C578, D_0052C568, D_0052C558, D_0052C548,
    D_0052C538, D_0052C528, D_0052C518, D_0052C508,
    D_0052C4F8, D_0052C4E8, D_0052C4D8, D_0052C4C8,
    D_0052C4B8, D_0052C4A8, D_0052C498, D_0052C488,
    D_0052C478, D_0052C468, D_0052C458, D_0052C448,
    D_0052C438, D_0052C428, D_0052C418, D_0052C408,
    D_0052C3F8, D_0052C3E8, D_0052C3D8, D_0052C3C8,
    D_0052C3B8, D_0052C3A8, D_0052C398, D_0052C388,
    D_0052C378, D_0052C368, D_0052C358, D_0052C348,
    D_0052C338, D_0052C328, D_0052C318, D_0052C308,
    D_0052C2F8, D_0052C2E8, D_0052C2D8, D_0052C2C8,
    D_0052C2B8, D_0052C2A8, D_0052C298, D_0052C288,
    D_0052C278, D_0052C268, D_0052C258, D_0052C248,
    D_0052C238, D_0052C228, D_0052C218, D_0052C208,
    D_0052C1F8, D_0052C1E8, D_0052C1D8, D_0052C1C8,
    D_0052C1B8, D_0052C1A8, D_0052C198, D_0052C188,
    D_0052C178, D_0052C168, D_0052C158, D_0052C148,
    D_0052C138, D_0052C128, D_0052C118, D_0052C108,
    D_0052C0F8, D_0052C0E8, D_0052C0D8, D_0052C0C8,
    D_0052C0B8, D_0052C0A8, D_0052C098, D_0052C088,
    D_0052C078, D_0052C068, D_0052C058, D_0052C048,
    D_0052C038, D_0052C028, D_0052C018, D_0052C008,
    D_0052BFF8, D_0052BFE8
};

const char *D_003DE458[2] = {
    D_0052C858, D_0052C848
};

const char *D_003DE460[352] = {
    D_0052DE48, D_0052DE38, D_0052DE28, D_0052DE18,
    D_0052DE08, D_0052DDF8, D_0052DDE8, D_0052DDD8,
    D_0052DDC8, D_0052DDB8, D_0052DDA8, D_0052DD98,
    D_0052DD88, D_0052DD78, D_0052DD68, D_0052DD58,
    D_0052DD48, D_0052DD38, D_0052DD28, D_0052DD18,
    D_0052DD08, D_0052DCF8, D_0052DCE8, D_0052DCD8,
    D_0052DCC8, D_0052DCB8, D_0052DCA8, D_0052DC98,
    D_0052DC88, D_0052DC78, D_0052DC68, D_0052DC58,
    D_0052DC48, D_0052DC38, D_0052DC28, D_0052DC18,
    D_0052DC08, D_0052DBF8, D_0052DBE8, D_0052DBD8,
    D_0052DBC8, D_0052DBB8, D_0052DBA8, D_0052DB98,
    D_0052DB88, D_0052DB78, D_0052DB68, D_0052DB58,
    D_0052DB48, D_0052DB38, D_0052DB28, D_0052DB18,
    D_0052DB08, D_0052DAF8, D_0052DAE8, D_0052DAD8,
    D_0052DAC8, D_0052DAB8, D_0052DAA8, D_0052DA98,
    D_0052DA88, D_0052DA78, D_0052DA68, D_0052DA58,
    D_0052DA48, D_0052DA38, D_0052DA28, D_0052DA18,
    D_0052DA08, D_0052D9F8, D_0052D9E8, D_0052D9D8,
    D_0052D9C8, D_0052D9B8, D_0052D9A8, D_0052D998,
    D_0052D988, D_0052D978, D_0052D968, D_0052D958,
    D_0052D948, D_0052D938, D_0052D928, D_0052D918,
    D_0052D908, D_0052D8F8, D_0052D8E8, D_0052D8D8,
    D_0052D8C8, D_0052D8B8, D_0052D8A8, D_0052D898,
    D_0052D888, D_0052D878, D_0052D868, D_0052D858,
    D_0052D848, D_0052D838, D_0052D828, D_0052D818,
    D_0052D808, D_0052D7F8, D_0052D7E8, D_0052D7D8,
    D_0052D7C8, D_0052D7B8, D_0052D7A8, D_0052D798,
    D_0052D788, D_0052D778, D_0052D768, D_0052D758,
    D_0052D748, D_0052D738, D_0052D728, D_0052D718,
    D_0052D708, D_0052D6F8, D_0052D6E8, D_0052D6D8,
    D_0052D6C8, D_0052D6B8, D_0052D6A8, D_0052D698,
    D_0052D688, D_0052D678, D_0052D668, D_0052D658,
    D_0052D648, D_0052D638, D_0052D628, D_0052D618,
    D_0052D608, D_0052D5F8, D_0052D5E8, D_0052D5D8,
    D_0052D5C8, D_0052D5B8, D_0052D5A8, D_0052D598,
    D_0052D588, D_0052D578, D_0052D568, D_0052D558,
    D_0052D548, D_0052D538, D_0052D528, D_0052D518,
    D_0052D508, D_0052D4F8, D_0052D4E8, D_0052D4D8,
    D_0052D4C8, D_0052D4B8, D_0052D4A8, D_0052D498,
    D_0052D488, D_0052D478, D_0052D468, D_0052D458,
    D_0052D448, D_0052D438, D_0052D428, D_0052D418,
    D_0052D408, D_0052D3F8, D_0052D3E8, D_0052D3D8,
    D_0052D3C8, D_0052D3B8, D_0052D3A8, D_0052D398,
    D_0052D388, D_0052D378, D_0052D368, D_0052D358,
    D_0052D348, D_0052D338, D_0052D328, D_0052D318,
    D_0052D308, D_0052D2F8, D_0052D2E8, D_0052D2D8,
    D_0052D2C8, D_0052D2B8, D_0052D2A8, D_0052D298,
    D_0052D288, D_0052D278, D_0052D268, D_0052D258,
    D_0052D248, D_0052D238, D_0052D228, D_0052D218,
    D_0052D208, D_0052D1F8, D_0052D1E8, D_0052D1D8,
    D_0052D1C8, D_0052D1B8, D_0052D1A8, D_0052D198,
    D_0052D188, D_0052D178, D_0052D168, D_0052D158,
    D_0052D148, D_0052D138, D_0052D128, D_0052D118,
    D_0052D108, D_0052D0F8, D_0052D0E8, D_0052D0D8,
    D_0052D0C8, D_0052D0B8, D_0052D0A8, D_0052D098,
    D_0052D088, D_0052D078, D_0052D068, D_0052D058,
    D_0052D048, D_0052D038, D_0052D028, D_0052D018,
    D_0052D008, D_0052CFF8, D_0052CFE8, D_0052CFD8,
    D_0052CFC8, D_0052CFB8, D_0052CFA8, D_0052CF98,
    D_0052CF88, D_0052CF78, D_0052CF68, D_0052CF58,
    D_0052CF48, D_0052CF38, D_0052CF28, D_0052CF18,
    D_0052CF08, D_0052CEF8, D_0052CEE8, D_0052CED8,
    D_0052CEC8, D_0052CEB8, D_0052CEA8, D_0052CE98,
    D_0052CE88, D_0052CE78, D_0052CE68, D_0052CE58,
    D_0052CE48, D_0052CE38, D_0052CE28, D_0052CE18,
    D_0052CE08, D_0052CDF8, D_0052CDE8, D_0052CDD8,
    D_0052CDC8, D_0052CDB8, D_0052CDA8, D_0052CD98,
    D_0052CD88, D_0052CD78, D_0052CD68, D_0052CD58,
    D_0052CD48, D_0052CD38, D_0052CD28, D_0052CD18,
    D_0052CD08, D_0052CCF8, D_0052CCE8, D_0052CCD8,
    D_0052CCC8, D_0052CCB8, D_0052CCA8, D_0052CC98,
    D_0052CC88, D_0052CC78, D_0052CC68, D_0052CC58,
    D_0052CC48, D_0052CC38, D_0052CC28, D_0052CC18,
    D_0052CC08, D_0052CBF8, D_0052CBE8, D_0052CBD8,
    D_0052CBC8, D_0052CBB8, D_0052CBA8, D_0052CB98,
    D_0052CB88, D_0052CB78, D_0052CB68, D_0052CB58,
    D_0052CB48, D_0052CB38, D_0052CB28, D_0052CB18,
    D_0052CB08, D_0052CAF8, D_0052CAE8, D_0052CAD8,
    D_0052CAC8, D_0052CAB8, D_0052CAA8, D_0052CA98,
    D_0052CA88, D_0052CA78, D_0052CA68, D_0052CA58,
    D_0052CA48, D_0052CA38, D_0052CA28, D_0052CA18,
    D_0052CA08, D_0052C9F8, D_0052C9E8, D_0052C9D8,
    D_0052C9C8, D_0052C9B8, D_0052C9A8, D_0052C998,
    D_0052C988, D_0052C978, D_0052C968, D_0052C958,
    D_0052C948, D_0052C938, D_0052C928, D_0052C918,
    D_0052C908, D_0052C8F8, D_0052C8E8, D_0052C8D8,
    D_0052C8C8, D_0052C8B8, D_0052C8A8, D_0052C898,
    D_0052C888, D_0052C878, D_0052C868, 0
};

const char *D_003DE9E0[568] = {
    D_0052F328, D_00529240, D_00529230, D_00529160,
    D_0052F318, D_00529098, D_005290D0, D_00529048,
    D_00529150, D_00529140, D_00529078, D_005290B8,
    D_005290A0, D_00529028, D_00528FF8, D_00528FE8,
    D_0052F308, D_0052F2F8, D_0052F2E8, D_0052F2D8,
    D_0052F2D0, D_0052F2C0, D_0052F2B0, D_0052F2A0,
    D_0052F290, D_0052F280, D_0052F278, D_0052F268,
    D_0052F258, D_0052F248, D_0052F238, D_0052F228,
    D_0052F218, D_0052F210, D_0052F200, D_0052F1F0,
    D_0052F1E8, D_0052F1D8, D_0052F1C8, D_0052F1B8,
    D_0052F1A8, D_0052F198, D_0052F188, D_0052F178,
    D_0052F168, D_0052F158, D_0052F148, D_0052F138,
    D_0052F128, D_0052F118, D_0052F108, D_0052F100,
    D_0052F0F0, D_0052F0E0, D_0052F0D8, D_0052F0C8,
    D_0052F0C0, D_0052F0B8, D_0052F0B0, D_0052F0A0,
    D_0052F090, D_0052F088, D_0052F080, D_0052F070,
    D_0052F060, D_0052F058, D_0052F050, D_0052F048,
    D_0052F038, D_0052F030, D_0052F028, D_0052F020,
    D_0052BEA8, D_0052BEA0, D_0052BE98, D_0052BE90,
    D_0052BE88, D_0052BE80, D_0052BE78, D_0052BE70,
    D_0052BE68, D_0052BE60, D_0052BE58, D_0052BE50,
    D_0052BE48, D_0052BE40, D_0052BE38, D_0052BE30,
    D_0052BE28, D_0052BE20, D_0052BE18, D_0052BE10,
    D_0052BE08, D_0052BE00, D_0052BDF8, D_0052BDF0,
    D_0052BDE8, D_0052BDE0, D_0052BDD8, D_0052BDD0,
    D_0052BDC8, D_0052BDC0, D_0052BDB8, D_0052BDB0,
    D_0052BDA8, D_0052BDA0, D_0052BD98, D_0052BD90,
    D_0052BD88, D_0052BD80, D_0052BD78, D_0052BD70,
    D_0052BD68, D_0052BD60, D_0052BD58, D_0052BD50,
    D_0052BD48, D_0052BD40, D_0052BD38, D_0052BD30,
    D_0052BD28, D_0052BD20, D_0052BD18, D_0052BD10,
    D_0052BD08, D_0052BD00, D_0052BCF8, D_0052BCF0,
    D_0052BCE8, D_0052BCE0, D_0052BCD8, D_0052BCD0,
    D_0052BCC8, D_0052BCC0, D_0052BCB8, D_0052BCB0,
    D_0052BCA8, D_0052BCA0, D_0052BC98, D_0052BC90,
    D_0052BC88, D_0052BC80, D_0052BC78, D_0052BC70,
    D_0052BC68, D_0052BC60, D_0052BC58, D_0052BC50,
    D_0052BC48, D_0052BC40, D_0052BC38, D_0052BC30,
    D_0052BC28, D_0052BC20, D_0052BC18, D_0052BC10,
    D_0052BC08, D_0052BC00, D_0052BBF8, D_0052BBF0,
    D_0052BBE8, D_0052BBE0, D_0052BBD8, D_0052BBD0,
    D_0052BBC8, D_0052BBC0, D_0052BBB8, D_0052BBB0,
    D_0052BBA8, D_0052BBA0, D_0052BB98, D_0052BB90,
    D_0052BB88, D_0052BB80, D_0052BB78, D_0052BB70,
    D_0052BB68, D_0052BB60, D_0052BB58, D_0052BB50,
    D_0052BB48, D_0052BB40, D_0052BB38, D_0052BB30,
    D_0052BB28, D_0052BB20, D_0052BB18, D_0052BB10,
    D_0052BB08, D_0052BB00, D_0052BAF8, D_0052BAF0,
    D_0052BAE8, D_0052BAE0, D_0052BAD8, D_0052BAD0,
    D_0052BAC8, D_0052BAC0, D_0052BAB8, D_0052BAB0,
    D_0052BAA8, D_0052BAA0, D_0052BA98, D_0052BA90,
    D_0052BA88, D_0052BA80, D_0052BA78, D_0052BA70,
    D_0052BA68, D_0052BA60, D_0052BA58, D_0052BA50,
    D_0052BA48, D_0052BA40, D_0052BA38, D_0052BA30,
    D_0052BA28, D_0052BA20, D_0052BA18, D_0052BA10,
    D_0052BA08, D_0052BA00, D_0052B9F8, D_0052B9F0,
    D_0052B9E8, D_0052B9E0, D_0052B9D8, D_0052B9D0,
    D_0052B9C8, D_0052B9C0, D_0052F018, D_0052F010,
    D_0052F008, D_0052F000, D_0052EFF8, D_0052EFF0,
    D_0052EFE8, D_0052EFE0, D_0052EFD8, D_0052EFD0,
    D_0052EFC8, D_0052EFC0, D_0052EFB8, D_0052EFB0,
    D_0052EFA8, D_0052EFA0, D_0052EF98, D_0052EF90,
    D_0052EF88, D_0052EF80, D_0052EF78, D_0052EF70,
    D_0052EF68, D_0052EF60, D_0052EF58, D_0052EF50,
    D_0052EF48, D_0052EF40, D_0052EF38, D_0052EF30,
    D_0052EF28, D_0052EF20, D_0052EF18, D_0052EF10,
    D_0052EF08, D_0052EF00, D_0052EEF8, D_0052EEF0,
    D_0052EEE8, D_0052EEE0, D_0052EED8, D_0052EED0,
    D_0052EEC8, D_0052EEC0, D_0052EEB8, D_0052EEB0,
    D_0052EEA8, D_0052EEA0, D_0052EE98, D_0052EE90,
    D_0052EE88, D_0052EE80, D_0052EE78, D_0052EE70,
    D_0052EE68, D_0052EE60, D_0052EE58, D_0052EE50,
    D_0052EE48, D_0052EE40, D_0052EE38, D_0052EE30,
    D_0052EE28, D_0052EE20, D_0052EE18, D_0052EE10,
    D_0052EE08, D_0052EE00, D_0052EDF8, D_0052EDF0,
    D_0052EDE8, D_0052EDE0, D_0052EDD8, D_0052EDD0,
    D_0052EDC8, D_0052EDC0, D_0052EDB8, D_0052EDB0,
    D_0052EDA8, D_0052EDA0, D_0052ED98, D_0052ED90,
    D_0052ED88, D_0052ED80, D_0052ED78, D_0052ED70,
    D_0052ED68, D_0052ED60, D_0052ED58, D_0052ED50,
    D_0052ED48, D_0052ED40, D_0052ED38, D_0052ED30,
    D_0052ED28, D_0052ED20, D_0052ED18, D_0052ED10,
    D_0052ED08, D_0052ED00, D_0052ECF0, D_0052ECE0,
    D_0052ECD0, D_0052ECC0, D_0052ECB0, D_0052ECA0,
    D_0052EC90, D_0052EC80, D_0052EC70, D_0052EC60,
    D_0052EC50, D_0052EC40, D_0052EC30, D_0052EC20,
    D_0052EC10, D_0052EC00, D_0052EBF0, D_0052EBE0,
    D_0052EBD0, D_0052EBC0, D_0052EBB0, D_0052EBA0,
    D_0052EB90, D_0052EB80, D_0052EB70, D_0052EB60,
    D_0052EB50, D_0052EB40, D_0052EB30, D_0052EB20,
    D_0052EB10, D_0052EB00, D_0052EAF0, D_0052EAE0,
    D_0052EAD0, D_0052EAC0, D_0052EAB0, D_0052EAA0,
    D_0052EA90, D_0052EA80, D_0052EA70, D_0052EA60,
    D_0052EA50, D_0052EA40, D_0052EA30, D_0052EA20,
    D_0052EA10, D_0052EA00, D_0052E9F0, D_0052E9E0,
    D_0052E9D0, D_0052E9C0, D_0052E9B0, D_0052E9A0,
    D_0052E990, D_0052E980, D_0052E970, D_0052E960,
    D_0052E950, D_0052E940, D_0052E930, D_0052E920,
    D_0052E910, D_0052E900, D_0052E8F0, D_0052E8E0,
    D_0052E8D0, D_0052E8C0, D_0052E8B0, D_0052E8A0,
    D_0052E890, D_0052E880, D_0052E870, D_0052E860,
    D_0052E850, D_0052E840, D_0052E830, D_0052E820,
    D_0052E810, D_0052E800, D_0052E7F0, D_0052E7E0,
    D_0052E7D0, D_0052E7C0, D_0052E7B0, D_0052E7A0,
    D_0052E790, D_0052E780, D_0052E770, D_0052E760,
    D_0052E750, D_0052E740, D_0052E730, D_0052E720,
    D_0052E710, D_0052E700, D_0052E6F0, D_0052E6E0,
    D_0052E6D0, D_0052E6C0, D_0052E6B0, D_0052E6A0,
    D_0052E690, D_0052E680, D_0052E670, D_0052E660,
    D_0052E650, D_0052E640, D_0052E630, D_0052E620,
    D_0052E610, D_0052E600, D_0052E5F0, D_0052E5E0,
    D_0052E5D0, D_0052E5C0, D_0052E5B0, D_0052E5A0,
    D_0052E590, D_0052E580, D_0052E570, D_0052E560,
    D_0052E550, D_0052E540, D_0052E530, D_0052E520,
    D_0052E510, D_0052E500, D_0052E4F0, D_0052E4E0,
    D_0052E4D0, D_0052E4C0, D_0052E4B0, D_0052E4A0,
    D_0052E490, D_0052E480, D_0052E470, D_0052E460,
    D_0052E450, D_0052E440, D_0052E430, D_0052E420,
    D_0052E410, D_0052E400, D_0052E3F0, D_0052E3E0,
    D_0052E3D0, D_0052E3C0, D_0052E3B0, D_0052E3A0,
    D_0052E390, D_0052E380, D_0052E370, D_0052E360,
    D_0052E350, D_0052E340, D_0052E330, D_0052E320,
    D_0052E310, D_0052E300, D_0052E2F0, D_0052E2E0,
    D_0052E2D0, D_0052E2C0, D_0052E2B0, D_0052E2A0,
    D_0052E290, D_0052E280, D_0052E270, D_0052E260,
    D_0052E250, D_0052E240, D_0052E230, D_0052E220,
    D_0052E210, D_0052E200, D_0052E1F0, D_0052E1E0,
    D_0052E1D0, D_0052E1C0, D_0052E1B0, D_0052E1A0,
    D_0052E190, D_0052E180, D_0052E170, D_0052E160,
    D_0052E150, D_0052E140, D_0052E130, D_0052E120,
    D_0052E110, D_0052E100, D_0052E0F0, D_0052E0E0,
    D_0052E0D0, D_0052E0C0, D_0052E0B0, D_0052E0A0,
    D_0052E090, D_0052E080, D_0052E070, D_0052E060,
    D_0052E050, D_0052E040, D_0052E030, D_0052E020,
    D_0052E010, D_0052E000, D_0052DFF0, D_0052DFE0,
    D_0052DFD0, D_0052DFC0, D_0052DFB0, D_0052DFA0,
    D_0052DF90, D_0052DF80, D_0052DF70, D_0052DF60,
    D_0052DF50, D_0052DF40, D_0052DF30, D_0052DF20,
    D_0052DF10, D_0052DF00, D_0052DEF0, D_0052DEE0,
    D_0052DED0, D_0052DEC0, D_0052DEB0, D_0052DEA0,
    D_0052DE90, D_0052DE80, D_0052DE70, D_0052DE60,
    D_0052DE50, D_0052B2B0, D_0052B010, D_0052A860
};

const char *D_003DF2C0[362] = {
    D_0052F9E0, D_00529240, D_00529098, D_005290D0,
    D_00529048, D_00529150, D_00529078, D_005290B8,
    D_00528FE8, D_00528FF8, D_00529028, D_0052F308,
    D_0052F2F8, D_0052F2E8, D_0052F2D8, D_0052BEA8,
    D_0052BEA0, D_0052BE98, D_0052BE90, D_0052BE88,
    D_0052BE80, D_0052BE78, D_0052BE70, D_0052BE68,
    D_0052BE60, D_0052BE58, D_0052BE50, D_0052BE48,
    D_0052BE40, D_0052BE38, D_0052BE30, D_0052BE28,
    D_0052BE20, D_0052BE18, D_0052BE10, D_0052BE08,
    D_0052BE00, D_0052BDF8, D_0052BDF0, D_0052BDE8,
    D_0052BDE0, D_0052BDD8, D_0052BDD0, D_0052BDC8,
    D_0052BDC0, D_0052BDB8, D_0052BDB0, D_0052BDA8,
    D_0052BDA0, D_0052BD98, D_0052BD90, D_0052BD88,
    D_0052BD80, D_0052BD78, D_0052BD70, D_0052BD68,
    D_0052BD60, D_0052BD58, D_0052BD50, D_0052BD48,
    D_0052BD40, D_0052BD38, D_0052BD30, D_0052BD28,
    D_0052BD20, D_0052BD18, D_0052BD10, D_0052BD08,
    D_0052BD00, D_0052BCF8, D_0052BCF0, D_0052BCE8,
    D_0052BCE0, D_0052BCD8, D_0052BCD0, D_0052BCC8,
    D_0052BCC0, D_0052BCB8, D_0052BCB0, D_0052BCA8,
    D_0052BCA0, D_0052BC98, D_0052BC90, D_0052BC88,
    D_0052BC80, D_0052BC78, D_0052BC70, D_0052BC68,
    D_0052BC60, D_0052BC58, D_0052BC50, D_0052BC48,
    D_0052BC40, D_0052BC38, D_0052BC30, D_0052BC28,
    D_0052BC20, D_0052BC18, D_0052BC10, D_0052BC08,
    D_0052BC00, D_0052BBF8, D_0052BBF0, D_0052BBE8,
    D_0052BBE0, D_0052BBD8, D_0052BBD0, D_0052BBC8,
    D_0052BBC0, D_0052BBB8, D_0052BBB0, D_0052BBA8,
    D_0052BBA0, D_0052BB98, D_0052BB90, D_0052BB88,
    D_0052BB80, D_0052BB78, D_0052BB70, D_0052BB68,
    D_0052BB60, D_0052BB58, D_0052BB50, D_0052BB48,
    D_0052BB40, D_0052BB38, D_0052BB30, D_0052BB28,
    D_0052BB20, D_0052BB18, D_0052BB10, D_0052BB08,
    D_0052BB00, D_0052BAF8, D_0052BAF0, D_0052BAE8,
    D_0052BAE0, D_0052BAD8, D_0052BAD0, D_0052BAC8,
    D_0052BAC0, D_0052BAB8, D_0052BAB0, D_0052BAA8,
    D_0052BAA0, D_0052BA98, D_0052BA90, D_0052BA88,
    D_0052BA80, D_0052BA78, D_0052BA70, D_0052BA68,
    D_0052BA60, D_0052BA58, D_0052BA50, D_0052BA48,
    D_0052BA40, D_0052BA38, D_0052BA30, D_0052BA28,
    D_0052BA20, D_0052BA18, D_0052BA10, D_0052BA08,
    D_0052BA00, D_0052B9F8, D_0052B9F0, D_0052B9E8,
    D_0052B9E0, D_0052B9D8, D_0052B9D0, D_0052B9C8,
    D_0052B9C0, D_0052F9D0, D_0052F9C0, D_0052F9B0,
    D_0052F9A0, D_0052F990, D_0052C728, D_0052F980,
    D_0052F970, D_0052F960, D_0052C5E8, D_0052C5D8,
    D_0052C5C8, D_0052C538, D_0052F950, D_0052F940,
    D_0052F930, D_0052F920, D_0052F910, D_0052F900,
    D_0052F8F0, D_0052F8E0, D_0052C278, D_0052C268,
    D_0052C258, D_0052F8D0, D_0052F8C0, D_0052F8B0,
    D_0052C0D8, D_0052F8A0, D_0052F890, D_0052C008,
    D_0052BFF8, D_0052BFE8, D_0052F880, D_0052F870,
    D_0052F860, D_0052F850, D_0052F840, D_0052F830,
    D_0052F820, D_0052F810, D_0052F800, D_0052F7F0,
    D_0052F7E0, D_0052F7D0, D_0052F7C0, D_0052F7B0,
    D_0052F7A0, D_0052F790, D_0052F780, D_0052F770,
    D_0052F760, D_0052F750, D_0052F748, D_0052F740,
    D_0052F738, D_0052F730, D_0052F728, D_0052F720,
    D_0052F718, D_0052F710, D_0052F708, D_0052F700,
    D_0052F6F8, D_0052F6F0, D_0052F6E8, D_0052F6E0,
    D_0052F6D8, D_0052F6D0, D_0052F6C8, D_0052F6C0,
    D_0052F6B8, D_0052F6B0, D_0052F6A8, D_0052F6A0,
    D_0052F698, D_0052F690, D_0052F688, D_0052F680,
    D_0052F678, D_0052F670, D_0052F668, D_0052F660,
    D_0052F658, D_0052F650, D_0052F648, D_0052F640,
    D_0052F638, D_0052F630, D_0052F628, D_0052F620,
    D_0052F618, D_0052F610, D_0052F608, D_0052F600,
    D_0052F5F8, D_0052F5F0, D_0052F5E8, D_0052F5E0,
    D_0052F5D8, D_0052F5D0, D_0052F5C8, D_0052F5C0,
    D_0052F5B8, D_0052F5B0, D_0052F5A8, D_0052F5A0,
    D_0052F598, D_0052F590, D_0052F588, D_0052F580,
    D_0052F578, D_0052F570, D_0052F568, D_0052F560,
    D_0052F558, D_0052F550, D_0052F548, D_0052F540,
    D_0052F538, D_0052F530, D_0052F528, D_0052F520,
    D_0052F518, D_0052F510, D_0052F508, D_0052F500,
    D_0052F4F8, D_0052F4F0, D_0052F4E8, D_0052F4E0,
    D_0052F4D8, D_0052F4D0, D_0052F4C8, D_0052F4C0,
    D_0052F4B8, D_0052F4B0, D_0052F4A8, D_0052F4A0,
    D_0052F498, D_0052F490, D_0052F488, D_0052F480,
    D_0052F478, D_0052F470, D_0052F468, D_0052F460,
    D_0052F458, D_0052F450, D_0052F448, D_0052F440,
    D_0052F438, D_0052F430, D_0052F428, D_0052F420,
    D_0052F418, D_0052F410, D_0052F408, D_0052F400,
    D_0052F3F8, D_0052F3F0, D_0052F3E8, D_0052F3E0,
    D_0052F3D8, D_0052F3D0, D_0052F3C8, D_0052F3C0,
    D_0052F3B8, D_0052F3B0, D_0052F3A8, D_0052F3A0,
    D_0052F398, D_0052F390, D_0052F388, D_0052F380,
    D_0052F378, D_0052F370, D_0052F368, D_0052F360,
    D_0052F358, D_0052F350, D_0052F348, D_0052F340,
    D_0052F338, D_0052F330, D_0052BFD0, D_0052BFC8,
    D_0052BFC0, D_0052BFB8
};

const char *D_003DF868[2] = {
    D_0052FA00, D_0052F9F0
};

const char *D_003DF870[4] = {
    D_0052FA28, D_0052FA18, D_0052FA08, 0
};

const char *D_003DF880[2] = {
    D_0052FA30, 0
};

const char *D_003DF888[2] = {
    D_0052FA38, 0
};

const char *D_003DF890[2] = {
    D_0052FA38, 0
};

const char *D_003DF898[166] = {
    D_0052FC70, D_005505B8, D_005505B0, D_005505A8,
    D_0052FC68, D_005505A0, D_00550598, D_00550590,
    D_00550588, D_00550580, D_00550578, D_0052FC60,
    D_00550570, D_0052FC58, D_00550568, D_0052FC50,
    D_00550560, D_00550558, D_00550550, D_0052FC48,
    D_0052FC40, D_00550548, D_00550540, D_0052FC38,
    D_00550538, D_00550530, D_0052FC30, D_00550528,
    D_0052FC28, D_0052FC20, D_0052FC18, D_00550520,
    D_0052FC10, D_00550518, D_0052FC08, D_00550510,
    D_0052FC00, D_00550508, D_0052FBF8, D_0052FBF0,
    D_00550500, D_0052FBE8, D_0052FBE0, D_005504F8,
    D_005504F0, D_005504E8, D_0052FBD8, D_0052FBD0,
    D_005504E0, D_0052FBC8, D_005504D8, D_0052FBC0,
    D_005504D0, D_0052FBB8, D_0052FBB0, D_0052FBA8,
    D_0052FBA0, D_0052FB98, D_0052FB90, D_005504C8,
    D_005504C0, D_005504B8, D_005504B0, D_0052FB88,
    D_0052FB80, D_005504A8, D_0052FB78, D_0052FB70,
    D_0052FB68, D_0052FB60, D_005504A0, D_0052FB58,
    D_00550498, D_0052FB50, D_0052FB48, D_0052FB40,
    D_0052FB38, D_00550490, D_00550488, D_00550480,
    D_0052FB20, D_0052FB18, D_0052FB10, D_00550478,
    D_0052FB08, D_00550470, D_0052FB00, D_00550468,
    D_00550460, D_0052FAF8, D_00550458, D_0052FAF0,
    D_00550450, D_00550448, D_00550440, D_0052FAE8,
    D_00550438, D_00550430, D_0052FAE0, D_00550428,
    D_0052FAD8, D_00550420, D_00550418, D_00550410,
    D_00550408, D_0052FAD0, D_00550400, D_005503F8,
    D_005503F0, D_005503E8, D_005503E0, D_005503D8,
    D_005503D0, D_005503C8, D_0052FAC8, D_005503C0,
    D_005503B8, D_005503B0, D_005503A8, D_005503A0,
    D_0052FAC0, D_0052FAB8, D_0052FAB0, D_00550398,
    D_00550390, D_00550388, D_00550380, D_00550378,
    D_0052FAA8, D_00550370, D_00550368, D_00550360,
    D_00550358, D_00550350, D_00550348, D_00550340,
    D_00550338, D_00550330, D_00550328, D_00550320,
    D_00550318, D_00550310, D_00550308, D_00550300,
    D_005502F8, D_005502F0, D_005502E8, D_005502E0,
    D_005502D8, D_005502D0, D_005502C8, D_005502C0,
    D_005502B8, D_005502B0, D_0052FAA0, D_0052FA98,
    D_0052FA90, D_0052FA88, D_0052FA80, D_0052FA78,
    D_0052FA70, D_0052FA68, D_0052FA60, D_0052FA58,
    D_0052FA50, D_0052FA48
};

const char *D_003DFB30[40] = {
    D_0052FD30, D_0052F9D0, D_0052F9C0, D_0052F9B0,
    D_0052F9A0, D_0052F990, D_0052C728, D_0052F980,
    D_0052F970, D_0052F960, D_0052C5E8, D_0052C5D8,
    D_0052C5C8, D_0052FD20, D_0052FD10, D_0052FD00,
    D_0052FCF0, D_0052FCE0, D_0052FCD0, D_0052F930,
    D_0052F920, D_0052F910, D_0052F900, D_0052F8F0,
    D_0052F8E0, D_0052F870, D_0052FCC0, D_0052F860,
    D_0052F850, D_0052F840, D_0052FCB0, D_0052FCA0,
    D_0052F830, D_0052F7D0, D_0052FC90, D_0052F7C0,
    D_0052F7B0, D_0052F7A0, D_0052FC80, 0
};

const char *D_003DFBD0[2] = {
    D_005502A8, 0
};

const char *D_003DFBD8[70] = {
    D_00530198, D_00530188, D_00530178, D_00530168,
    D_00530158, D_00530148, D_00530138, D_00530128,
    D_00530118, D_00530108, D_005300F8, D_005300E8,
    D_005300D8, D_005300C8, D_005300B8, D_005300A8,
    D_00530098, D_00530088, D_00530078, D_00530068,
    D_00530058, D_00530048, D_00530038, D_00530028,
    D_00530018, D_00530008, D_0052FFF8, D_0052FFE8,
    D_0052FFD8, D_0052FFC8, D_0052FFB8, D_0052FFA8,
    D_0052FF98, D_0052FF88, D_0052FF78, D_0052FF68,
    D_0052FF58, D_0052FF48, D_0052FF38, D_0052FF28,
    D_0052FF18, D_0052FF08, D_0052FEF8, D_0052FEE8,
    D_0052FED8, D_0052FEC8, D_0052FEB8, D_0052FEA8,
    D_0052FE98, D_0052FE88, D_0052FE78, D_0052FE68,
    D_0052FE58, D_0052FE48, D_0052FE38, D_0052FE28,
    D_0052FE18, D_0052FE08, D_0052FDF8, D_0052FDE8,
    D_0052FDD8, D_0052FDC8, D_0052FDB8, D_0052FDA8,
    D_0052FD98, D_0052FD88, D_0052FD78, D_0052FD68,
    D_0052FD58, D_0052FD48
};

const char *D_003DFCF0[2] = {
    D_00530198, D_005301A0
};

const char *D_003DFCF8[2] = {
    D_005301B0, 0
};

const char *D_003DFD00[2] = {
    D_005301B8, 0
};

const char *D_003DFD08[14] = {
    D_00530280, D_00530270, D_00530260, D_00530250,
    D_00530240, D_00530230, D_00530220, D_00530218,
    D_00530208, D_005301F0, D_005301E0, D_005301D0,
    D_005301C0, 0
};

const char *D_003DFD40[8] = {
    D_00530280, D_005302D8, D_005302D0, D_005302C0,
    D_005302B8, D_005302A8, D_00530298, D_00530288
};

const char *D_003DFD60[46] = {
    D_005305B8, D_005305A8, D_00530598, D_00530588,
    D_00530578, D_00530568, D_00530558, D_00530548,
    D_00530538, D_00530528, D_00530518, D_00530508,
    D_005304F8, D_005304E8, D_005304D0, D_005304C0,
    D_005304B0, D_005304A0, D_00530490, D_00530480,
    D_00530470, D_00530460, D_00530450, D_00530440,
    D_00530430, D_00530420, D_00530410, D_00530400,
    D_005303F0, D_005303E0, D_005303C8, D_005303B8,
    D_005303A8, D_00530398, D_00530388, D_00530378,
    D_00530368, D_00530358, D_00530348, D_00530338,
    D_00530328, D_00530310, D_00530300, D_005302F0,
    D_005302E0, 0
};

const char *D_003DFE18[2] = {
    D_005305C0, 0
};

const char *D_003DFE20[20] = {
    D_00530790, D_00530778, D_00530760, D_00530748,
    D_00530730, D_00530718, D_00530700, D_005306E8,
    D_005306D0, D_005306B8, D_005306A0, D_00530688,
    D_00530670, D_00530658, D_00530640, D_00530628,
    D_00530610, D_005305F8, D_005305E0, D_005305C8
};

const char *D_003DFE70[2] = {
    D_005307A0, 0
};

XcKeyRecord D_003DFE78[38] = {
    { 0x01000000, D_003DC5C0, D_005307E8, 284, { 0, 0 }, 0 },
    { 0x01010000, D_003DCA30, D_005307E8, 70, { 0, 0 }, 0 },
    { 0x01020000, D_003DCB48, D_005505D0, 1, { 0, 0 }, 1 },
    { 0x01030000, D_003DCB50, D_005505D0, 1, { 0, 0 }, 0 },
    { 0x01100000, D_003DCB58, D_005307E8, 284, { 0, 0 }, 0 },
    { 0x01110000, D_003DCFC8, D_005307E8, 284, { 0, 0 }, 0 },
    { 0x02000000, D_003DD438, D_005307E0, 73, { 0, 0 }, 0 },
    { 0x02010000, D_003DD560, D_005307E0, 84, { 0, 0 }, 0 },
    { 0x02020000, D_003DD6B0, D_005307E0, 70, { 0, 0 }, 0 },
    { 0x02030000, D_003DD7C8, D_005307E0, 88, { 0, 0 }, 0 },
    { 0x02040000, D_003DD928, D_005307E0, 397, { 0, 0 }, 0 },
    { 0x02050000, D_003DDF60, D_005307E0, 159, { 0, 0 }, 0 },
    { 0x02060000, D_003DE1E0, D_005307E0, 7, { 0, 0 }, 0 },
    { 0x02070000, D_003DE200, D_005307E0, 7, { 0, 0 }, 0 },
    { 0x02080000, D_003DE220, D_005307E0, 7, { 0, 0 }, 0 },
    { 0x02090000, D_003DE240, D_005307D8, 134, { 0, 0 }, 0 },
    { 0x020B0000, D_003DE458, D_005505C8, 2, { 0, 0 }, 0 },
    { 0x020A0000, D_003DE460, D_005307D0, 351, { 0, 0 }, 0 },
    { 0x03000000, D_003DE9E0, D_005307C8, 568, { 0, 0 }, 0 },
    { 0x03010000, D_003DF2C0, D_005307C8, 362, { 0, 0 }, 0 },
    { 0x03100000, D_003DF868, D_005505C8, 2, { 0, 0 }, 0 },
    { 0x04000000, D_003DF870, D_005505C8, 3, { 0, 0 }, 1 },
    { 0x04030000, D_003DF880, D_005307C0, 1, { 0, 0 }, 0 },
    { 0x05000000, D_003DF888, D_005307B8, 1, { 0, 0 }, 0 },
    { 0x05010000, D_003DF890, D_005307B0, 1, { 0, 0 }, 0 },
    { 0x05100000, D_003DF898, D_005307A8, 166, { 0, 0 }, 0 },
    { 0x05200000, D_003DFB30, D_005307A8, 39, { 0, 0 }, 0 },
    { 0x06000000, D_003DFBD0, D_005505C0, 1, { 0, 0 }, 1 },
    { 0x06010000, D_003DFBD8, D_005505C8, 70, { 0, 0 }, 1 },
    { 0x06020000, D_003DFCF0, D_005505C8, 2, { 0, 0 }, 0 },
    { 0x07000000, D_003DFCF8, D_005505C8, 1, { 0, 0 }, 1 },
    { 0x08000000, D_003DFD00, D_005505C8, 1, { 0, 0 }, 1 },
    { 0x09000000, D_003DFD08, D_005505C8, 13, { 0, 0 }, 1 },
    { 0x09010000, D_003DFD40, D_005505C8, 8, { 0, 0 }, 0 },
    { 0x0A000000, D_003DFD60, D_005505C8, 45, { 0, 0 }, 0 },
    { 0x10000000, D_003DFE18, D_005505C8, 1, { 0, 0 }, 1 },
    { 0x10010000, D_003DFE20, D_005505C8, 20, { 0, 0 }, 0 },
    { 0x7F000000, D_003DFE70, D_005505C8, 1, { 0, 0 }, 0 }
};

