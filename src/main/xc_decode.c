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

/* An XC object: a handle at +0x1C, a size argument at +0x18, and the completion callback at +0x20. */
typedef struct XcPoolAllocation {
    unsigned char unmodeled_00[0x18];
    s32 allocationSize;                           /* +0x18 */
    void *poolBlockId;                       /* +0x1C */
    s32 (*completionCallback)();                  /* +0x20: 0 when none is set */
} XcPoolAllocation;


/* One 0x14-byte entry of the key table at D_003DFE78: a masked key, a string table indexed by the low 16 bits of a key, and the largest valid index. */
typedef struct XcKeyRecord {
    u32 key;                        /* +0x00: key bits selected by XC_KEY_ID_MASK */
    const char **indexedTable;      /* +0x04: string table; entry 0 is the key's prefix */
    const char *suffix;             /* +0x08: appended after the name; returned by func_001B6EB8 */
    s16 maxIndex;                   /* +0x0C: func_001B6DA0 accepts it, func_001B6CA8's search stops before it */
    unsigned char unmodeled_0E[2];  /* +0x0E */
    s32 appendText;                    /* +0x10: nonzero appends the packed text in func_001B6E18 */
} XcKeyRecord;

extern XcKeyRecord D_003DFE78[];

#define XC_KEY_RECORD_COUNT 0x26
#define XC_KEY_ID_MASK 0x7FFF0000
#define XC_KEY_INDEX_MASK 0xFFFF

extern s32 D_003DC5C0[];
extern s32 D_003DCB58[];
extern s32 D_003DCFC8[];

#define XC_TABLE_END 284

extern char D_00557848[];
extern const char D_005307F0[];
extern const char D_00530808[];
extern const char D_005505C8[];

/* Copies the table at D_003DC5C0 into D_003DCB58 and D_003DCFC8, skipping entry 0. */
void func_001B6BD8(void) {
    u32 i;

    for (i = 1; i < XC_TABLE_END; i++) {
        D_003DCB58[i] = D_003DC5C0[i];
        D_003DCFC8[i] = D_003DC5C0[i];
    }
}

/* Prints the movie-play label for a key into D_00557848 via sprintf (the table string at the key and the suffix, with defaults for missing entries) and returns the buffer. */
char *func_001B6C28(u32 key) {
    char *name = (char *)func_001B6DA0(key);
    char *extra = (char *)func_001B6EB8(key);

    sprintf(D_00557848, D_005307F0, key, name ? name : D_00530808, extra ? extra : D_005505C8);
    return D_00557848;
}

extern const char D_00530810[];

/* Searches the key-table records (every record when key is 0, else the one whose key matches) for a table string at index 1 or later equal to name, and returns that record key plus the index; 0 when none is found or the D_00530810 check fails. */
int func_001B6CA8(const char *name, unsigned int key) {
    XcKeyRecord *record;
    s32 i;
    u32 n;

    if (name == 0) {
        return 0;
    }
    if (strcasecmp(name, D_00530810) == 0) {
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
char *func_001B6DA0(int key) {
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

extern char D_00557888[];
char *strcpy(char *destination, const char *source);
char *func_0030E3D0(char *destination, const char *source);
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
                func_0030E3D0(buffer, (char *)xcMpeg2PlayPacked());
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
                func_0030E3D0(buffer, (char *)xcMpeg2PlayPacked());
            }
            func_0030E3D0(buffer, record->indexedTable[index]);
            func_0030E3D0(buffer, record->suffix);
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
                func_0030E3D0(buffer, (char *)xcMpeg2PlayPacked());
            }
            func_0030E3D0(buffer, suffix);
            func_0030E3D0(buffer, record->suffix);
            return (s32)buffer;
        }
        record++;
    }
    return 0;
}

void xcBlockClear(void *clearedBlock) {
    memset(clearedBlock, 0, 0x18);
}

void xcObjectReleaseNotify(XcPoolAllocation *allocation);
void xcRunCompletionCallback(XcPoolAllocation *allocation);

/* Queues a read of the file named by command->key into command->buffer. Returns 0 when the key has no name, else the
 * result of xglCdReadRecordPrepare. */
int func_001B70F0(XcLoadCommand *command) {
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

/* Like func_001B70F0, but into a pool block allocated for the file. Returns the block, or 0 when the name, size,
 * allocation or queueing fails. */
int func_001B7190(XcLoadCommand *command) {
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
    fileBuffer = func_001B6520(fileSize);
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
        func_001B6798(fileBuffer);
        return 0;
    }
    return (s32)fileBuffer;
}

extern unsigned char gXcMpeg2PackedInput[];
extern unsigned char gXcMpeg2OutputBuffer[];

void *xcMpeg2PlayPacked(void) {
    u32 packed;

    packed = xglGetLanguageCode(0);
    sprintf(gXcMpeg2OutputBuffer, gXcMpeg2PackedInput, packed, (packed >> 8) & 0xFFFF);
    return gXcMpeg2OutputBuffer;
}

void xcRunCompletionCallback(XcPoolAllocation *allocation) {
    s32 (*completionCallback)();

    completionCallback = allocation->completionCallback;
    if (completionCallback != 0) {
        completionCallback();
    }
}

void xcObjectReleaseNotify(XcPoolAllocation *allocation) {
    s32 (*completionCallback)();

    poolBlockTagWordSet(allocation->poolBlockId, 0, allocation->allocationSize);
    completionCallback = allocation->completionCallback;
    if (completionCallback != 0) {
        completionCallback(allocation);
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

extern const char xcAssertFileName[];
extern const char xcAssertMessage[];

s32 xcLocatePayload(void **selectedPayload, XcBlockEnvelope *envelope)
{
  if (envelope == 0)
  {
    assertFailed(xcAssertMessage, xcAssertFileName, 0x17F);
  }
  if (envelope->magic != XC_HEADER_MAGIC)
  {
    *selectedPayload = 0;
    return 0;
  }
  *selectedPayload = (envelope->useLongForm != 0) ? envelope->longFormPayload : envelope->shortFormPayload;
  return envelope->version == 1;
}
