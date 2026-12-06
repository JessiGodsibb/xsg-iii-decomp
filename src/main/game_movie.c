#include "common.h"
#include "main/runtime.h"
#include "shared.h"
#include "main/xgl_debug_file_004.h"
#include "main/xgl_cd.h"
#include "main/pxy_packet_state.h"
#include "main/xgl_font.h"
#include "main/tu065.h"
#include "main/sound_driver.h"
#include "main/tu178.h"
#include "main/tu055.h"
#include "main/tu060.h"
#include "main/xgl_jpeg.h"
#include "main/movie_player.h"
#include "gs.h"
#include "main/xgl_cd_clock.h"

/* Callees no header declares for this TU. */
void func_0018F2D0(int a0, const char *a1, const char *a2, int a3);
int saveScreenRun(int a0);
void func_002F49F8(int packet, int dma_address, int flags);
s32 seVoiceStartDriver(s32 voice);
void xglFontPrint(int x, int y, unsigned int color, const char *text);
void *memset(void *destination, int value, unsigned int count);
void FlushCache(int operation);
int soundSlotStatus(int soundSlotNumber);
void soundSlotSetValue(s32 soundSlotNumber, s32 driverValue);
void xglCdArcReset(void);
int xglCdDiskCheck(void);
void *soundWorkSource(s32 soundSlotNumber, void *packetData, s32 packetSize);
void xglRenderGlobalFadeValueSet(s32 fadeValue);
s32 xglRenderGlobalFadeValueGet(void);
void xglRenderClearDepth(void);
int xglCdServiceIfPending(void);
void xglFontPrintDirect(const char *text);

/* The owner takes a callback pointer as the last argument; the calls here pass 0 or 1. */
/* Buffers and offsets of the screen images this file loads. */
#define SCREEN_BUFFER_SIZE 0x140000          /* decoded 512x448 picture plus the file read area */
#define SCREEN_JPEG_OFFSET 0xE0000           /* game over screen: the jpeg file is read here */
#define INTERMISSION_FILE_OFFSET 0x100000    /* intermission: the jpeg file, then the caption table */
#define FRAME_HALF_BYTES 0x70000             /* one of the two transfers of a 512x448x32 frame */
#define FRAME_HALF_QWC 0x7000
#define CAPTION_SLICE_BYTES 0x28000          /* one of the four transfers of a caption image */
#define CAPTION_SLICE_QWC 0x2800
#define CAPTION_IMAGE_BYTES (4 * CAPTION_SLICE_BYTES)
#define CAPTION_PNG_WORK_ADDRESS 0x980000    /* fixed address of the caption png decode work area */
#define SYNOPSIS_BLEND_PIXELS 0x10000

#define CAPTION_MAGIC_MONO 0x6F6E6F6D        /* "mono" read as a little-endian word */
#define CAPTION_MODE_MONO 1                  /* captionPlayMode.mode of a "mono" script */
#define SYNOPSIS_TABLE_ADDRESS 0x1F00000     /* the synopsis screen is built here */

#define SYNOPSIS_IMAGE_OFFSET 0x1FE00        /* decoded background */
#define SYNOPSIS_BLEND_OFFSET 0xA0000        /* from the image: where the overlay png is blended */

#define SYNOPSIS_PANEL_OFFSET 0xC0000        /* from the image: the overlay panel */

#define SYNOPSIS_PNG_PIXELS_ADDRESS 0xA40000 /* fixed address the overlay png is decoded to */
#define SYNOPSIS_TEXT_OFFSET 0xFFF00         /* the two 0x100-byte text blocks end here */
/* Disc change screen work area. */
#define DISC_CHANGE_FIXED_WORK_ADDRESS 0xE00000
#define MOVIE_CLEAR_BYTES 0x40000

#define DISC_CHANGE_NAMES_BYTES 0x400        /* the text pointers loaded by movieCdLoadAndStart */
#define DISC_CHANGE_TABLE_BYTES 0x3FC00      /* diskchg.bin */
/* xglCdDiskCheck results the screen tests, and the one it substitutes while a disc is being removed. */
#define DISC_CHECK_RETRY (-2)
#define DISC_CHECK_REMOVED (-3)
/* Synopsis story progress: from this value on, with the skip limit set, the picture is chosen for the fallback value. */
#define SYNOPSIS_PROGRESS_LIMIT 0x186
#define SYNOPSIS_PROGRESS_FALLBACK 0x16E
/* The saved inventory count (category 8, item 0x31) that is the skip limit. */
#define SYNOPSIS_SKIP_ITEM_CATEGORY 8
#define SYNOPSIS_SKIP_ITEM_ID 0x31
/* The overlay panel image of the synopsis screen. */
#define SYNOPSIS_PANEL_WIDTH 512
#define SYNOPSIS_PANEL_HEIGHT 64
#define SYNOPSIS_PANEL_PIXELS (SYNOPSIS_PANEL_WIDTH * SYNOPSIS_PANEL_HEIGHT)
#define MOVIE_ICON_RGB 0x80

char *caption_nextline(char *cursor);
struct XglPacket;

#include "main/Packet.h"
#include "main/xgl_render.h"

XglPacket *xglPacketGetCurrent(void);
void sceVif1PkRef(XglPacket *packet, const void *data, unsigned int qwc, unsigned int a3, unsigned int a4,
                  unsigned int a5);
void pauseRefBackdrop(void);
/* 8 quadwords of direct GIF/VIF data: the pause backdrop state added to the packet. */
extern u8 pauseBackdropPacket[128];

void pauseRefBackdrop(void)
{
    sceVif1PkRef(xglPacketGetCurrent(), pauseBackdropPacket, 8, 0, 0, 0);
}

char *caption_nextline(char *cursor)
{
    char character;

    do {
        if (*cursor != '\r' && *cursor != '\n') {
            if (*cursor != ';') {
                break;
            }
            cursor++;
        }
        for (;;) {
            character = *cursor++;
            if (character == '\r' || character == '\n') {
                if (*cursor != '\r' && *cursor != '\n' && *cursor != ';') {
                    break;
                }
            }
        }
    } while (0);
    return cursor;
}

/*
 * Parses a caption time argument at cursor: an optional '+' (relative to
 * *frames), then digit groups separated by ':' (the first colon scales the
 * running total by 60, later ones by 30), ended by ',', a space, tab, CR or LF.
 * Trailing spaces and tabs are skipped. Stores the frame count in *frames and
 * returns the cursor after the argument.
 */
char *captionParseTime(char *cursor, int *frames)
{
    int relative;
    int total;
    int colons;
    int value;

    relative = 0;
    colons = 0;
    total = 0;
    if (*cursor == '+') {
        relative = 1;
        cursor++;
    }
    while (1) {
        value = 0;
        while ((unsigned char)(*cursor - '0') < 10) {
            value = value * 10 + *cursor - '0';
            cursor++;
        }
        total += value;
        if (*cursor == ':') {
            colons++;
            total = total * 15 * (colons != 1 ? 2 : 4);
            cursor++;
        }
        if (*cursor == ',') {
            cursor++;
        } else if (*cursor != ' ' && *cursor != '\t' && *cursor != '\r' && *cursor != '\n') {
            continue;
        }
        break;
    }
    while (*cursor == ' ' || *cursor == '\t') {
        cursor++;
    }
    if (relative) {
        total += *frames;
    }
    *frames = total;
    return cursor;
}

typedef unsigned int XglQuadword __attribute__((mode(TI)));

typedef union ImageSyncPacket {
    u64 doublewords[4];
    XglQuadword quadwords[2];
} ImageSyncPacket;

typedef union ImageFlushPacket {
    u64 doublewords[6];
    XglQuadword quadwords[3];
} ImageFlushPacket;

typedef struct GameSynopsisPanel {
    void *image;
    int width;
    int height;
    int qwc;
} GameSynopsisPanel;

typedef union ImageBitbltPacket {
    u64 doublewords[12];
    XglQuadword quadwords[6];
} ImageBitbltPacket;

typedef struct GameSynopsisPanelHeader {
    u8 unmodeled_00[0x40];
    u64 extent;                 /* +0x40: width in the low word, height in the high word */
    u8 unmodeled_48[0x18];
    int qwc;                    /* +0x60: the image's quadword count */
    u8 unmodeled_64[0x0C];
} GameSynopsisPanelHeader;

typedef struct GameSynopsisPanelRect {
    u8 unmodeled_00[0x6C];
    int alpha;                  /* +0x6C */
    u8 unmodeled_70[0x10];
    int top_left_x;             /* +0x80 */
    int top_left_y;             /* +0x84 */
    u8 unmodeled_88[0x08];
    int width;                  /* +0x90 */
    int height;                 /* +0x94 */
    u8 unmodeled_98[0x08];
    int bottom_right_x;         /* +0xA0 */
    int bottom_right_y;         /* +0xA4 */
    u8 unmodeled_A8[0x08];
} GameSynopsisPanelRect;

typedef union BackdropPacket {
    u64 doublewords[20];
    XglQuadword quadwords[10];
} BackdropPacket;

typedef struct GameSynopsisWaitState {
    /* Addresses held as ints: pointer-typed members move the store of imageAddress in synopsisLoad. */
    int imageAddress;   /* the background picture; 0 when the synopsis screen is not loaded */
    int outTextAddress; /* the two 0x100-byte text blocks */
    int inTextAddress;
    GameSynopsisPanel panel;
    u8 unmodeled_1C[0x04];
} GameSynopsisWaitState;

char *caption_parseFrameArg(char *cursor, s32 *frames) {
    if (*cursor != ',') {
        return captionParseTime(cursor, frames);
    }
    return cursor + 1;
}

#include "main/tu007.h"

extern PadRecord PadData[2];
static GameSynopsisWaitState synopsisCrossfadeState;
extern short gGameBootMode;
/* synopsis menu flag */
int xglFontGetStringWidth(const char *text);

char *caption_getparam(char *cursor, int *captionFrames, char *outCursor)
{
    int frames;
    char ch;
    char *textStart;
    char *afterFrameArg;
    int width;

    if ((*cursor >= '0' && *cursor <= '9') || *cursor == '+') {
        frames = *captionFrames;
        afterFrameArg = captionParseTime(cursor, &frames);
        cursor = afterFrameArg;
        for (;;) {
            ch = *cursor++;
            outCursor += 2;
            textStart = outCursor;
            while (ch != '\\' && ch != '\r' && ch != '\n') {
                if (ch == '[') {
                    /* __builtin_memcpy, not memcpy: the contract's -fno-builtin makes memcpy a call (checked: the
                     * code differs), while the original copies the 8-byte tags inline. */
                    __builtin_memcpy(outCursor, "$rubyb;", 8);
                    while (*outCursor != 0) {
                        outCursor++;
                    }
                    ch = *cursor++;
                    while (ch != '/') {
                        *outCursor++ = ch;
                        ch = *cursor++;
                    }
                    __builtin_memcpy(outCursor, "$rubys;", 8);
                    while (*outCursor != 0) {
                        outCursor++;
                    }
                    ch = *cursor++;
                    while (ch != ']') {
                        *outCursor++ = ch;
                        ch = *cursor++;
                    }
                    __builtin_memcpy(outCursor, "$rubye;", 8);
                    while (*outCursor != 0) {
                        outCursor++;
                    }
                } else {
                    *outCursor++ = ch;
                }
                ch = *cursor++;
            }
            *outCursor = 0;
            width = xglFontGetStringWidth(textStart);
            textStart[-2] = 1;
            textStart[-1] = ~(width / 2);
            if (ch != '\\') {
                break;
            }
            *outCursor++ = '\n';
            cursor++;
        }
    } else {
        frames = -1;
    }
    *captionFrames = frames;
    *outCursor = 0;
    return caption_nextline(cursor);
}

/* Caption playback state (0x20 bytes). Fields after +0x03 are used by the caption file loader. */
typedef struct CaptionPlayState {
    unsigned char mode;                 /* +0x00: 1 while a caption file is loaded */
    unsigned char unmodeled_01[2];
    unsigned char count;                /* +0x03 */
    s32 frameArgs[3];                   /* +0x04: the three frame arguments of the record being parsed */
    char *name;                         /* +0x10 */
    char *end;                          /* +0x14 */
    char *writePtr;                     /* +0x18 */
    void *buf;                          /* +0x1C */
} CaptionPlayState;

static CaptionPlayState captionPlayMode;

int caption_convert(char *text)
{
    char *writeCursor;
    char *readCursor;
    char *nextLine;
    int captionFrames;

    writeCursor = text;
    captionPlayMode.mode = 0;
    xglFontGetStringWidth("$bg3;$prop1;$han1;$xx0,24;$xx1,8;$xx2,0;$xx6,1;$alpha0,2,0,2,0,0x80;$shadow+1,+1,01000000;");
    readCursor = caption_nextline(text);
    captionFrames = 0;
    nextLine = caption_getparam(readCursor, &captionFrames, text);
    if (captionFrames == 0) {
        while (*writeCursor++ != 0) {
        }
        readCursor = nextLine;
    } else {
        *text = 0;
        writeCursor = text + 1;
    }
    captionFrames = 0;
    do {
        readCursor = caption_getparam(readCursor, &captionFrames, writeCursor + 2);
        writeCursor[0] = captionFrames;
        writeCursor[1] = captionFrames >> 8;
        writeCursor += 4;
        while (*writeCursor++ != 0) {
        }
    } while (captionFrames >= 0);
    return writeCursor - text;
}

/* The decoder context of pngContextInit / pngContextReadInfo (source data, then the decoded pixels). */
typedef struct PngContext {
    u8 *source;
    void *pixels;
    u8 unk_08[0x58];
} PngContext;

void pngContextInit(PngContext *context, void *workBuffer);
void pngContextReadInfo(PngContext *context);
void pngContextReadImage(PngContext *context, void *pixels);

/*
 * Parses one caption record line at `cursor`: three time arguments (frames,
 * *frames is the base of a '+' relative one), three frame arguments kept in
 * captionPlayMode, then either an image name (registered once in the table at
 * captionPlayMode.end and decoded from "<name><image>.png") or caption text.
 * With `out` set, the record is written there as little-endian values (a
 * counting pass passes NULL). Returns the cursor of the next line, or 0 for a
 * line that is not a record.
 */
char *func_001B28C0(char *cursor, int *frames, char *out)
{
    char path[0x100];
    PngContext context;
    int times[3];
    char *p;
    char *end;
    char *entry;
    char *a;
    char *src;
    char *dst;
    char *text;
    int index;

    if ((u8)(*cursor - '0') < 10 || *cursor == '+') {
        times[0] = *frames;
        cursor = captionParseTime(cursor, &times[0]);
        if (out != 0) {
            out[0] = times[0];
            out[1] = times[0] >> 8;
            out += 2;
        }
        *frames = times[0];
        /* times[1] and times[2] are not initialised: a '+' field adds to the stale value, as in the original. */
        cursor = captionParseTime(cursor, &times[1]);
        if (out != 0) {
            out[0] = times[1];
            out[1] = times[1] >> 8;
            out += 2;
        }
        cursor = captionParseTime(cursor, &times[2]);
        if (out != 0) {
            out[0] = times[2];
            out[1] = times[2] >> 8;
            out += 2;
        }
        cursor = caption_parseFrameArg(cursor, &captionPlayMode.frameArgs[0]);
        times[0] = captionPlayMode.frameArgs[0];
        if (out != 0) {
            out[1] = times[0] >> 8;
            out[0] = times[0];
            out += 2;
        }
        cursor = caption_parseFrameArg(cursor, &captionPlayMode.frameArgs[1]);
        times[0] = captionPlayMode.frameArgs[1];
        if (out != 0) {
            out[1] = times[0] >> 8;
            out[0] = times[0];
            out += 2;
        }
        cursor = caption_parseFrameArg(cursor, &captionPlayMode.frameArgs[2]);
        times[0] = captionPlayMode.frameArgs[2];
        if (out != 0) {
            out[1] = times[0] >> 8;
            out[0] = times[0];
            out += 2;
        }
        if (times[1] == 0 && times[2] == 0) {
            /* Image record: find the end of the name table (entries are a name and 4 value bytes),
             * append the name and look it up. */
            end = captionPlayMode.end;
            p = end;
            while (*p != 0) {
                while (*p++ != 0) {
                }
                p += 4;
            }
            dst = p;
            while (*cursor >= 0x20) {
                *dst++ = *cursor++;
            }
            *dst = 0;
            cursor++;
            index = 1;
            entry = captionPlayMode.end;
            while (*entry != 0) {
                a = p;
                while (*a == *entry && *a != 0) {
                    a++;
                    entry++;
                }
                if (*a == 0 && *entry == 0) {
                    break;
                }
                while (*entry++ != 0) {
                }
                entry += 4;
                index++;
            }
            if (entry != dst) {
                /* Known name: take the value stored after it and drop the appended copy. */
                *p = 0;
                times[0] = ((u8)entry[4] << 24) + ((u8)entry[3] << 16) + ((u8)entry[2] << 8) + (u8)entry[1];
            } else {
                dst = path;
                for (a = captionPlayMode.name; *a != 0; a++) {
                    *dst++ = *a;
                }
                for (a = p; *a != 0; a++) {
                    *dst++ = *a;
                }
                dst[0] = '.';
                dst[1] = 'p';
                dst[2] = 'n';
                dst[3] = 'g';
                dst[4] = 0;
                times[0] = 0;
                if (out != 0) {
                    context.source = (u8 *)CAPTION_PNG_WORK_ADDRESS;
                    context.pixels = (u8 *)captionPlayMode.buf + index * CAPTION_IMAGE_BYTES;
                    pngContextInit(&context, (u8 *)CAPTION_PNG_WORK_ADDRESS);
                    context.source += SYNOPSIS_BLEND_PIXELS;
                    xglCdReadFile(path, context.source, 0, CD_NOTIFY_CURRENT);
                    pngContextReadInfo(&context);
                    pngContextReadImage(&context, context.pixels);
                    times[0] = (int)context.pixels;
                }
                entry[1] = times[0];
                entry[2] = times[0] >> 8;
                entry[3] = times[0] >> 16;
                entry[4] = times[0] >> 24;
                entry[5] = 0;
                captionPlayMode.count++;
            }
        } else {
            /* Text record: copy the text into the caption text area (only when writing). Its own
             * cursor, not `p`: `p` must not stay live here, or cse keeps the lookup's first
             * compare on `p` and the load is hoisted out of the lookup loop. */
            times[0] = 0;
            src = cursor;
            if (out != 0) {
                text = captionPlayMode.writePtr;
                times[0] = (int)text;
                while ((u8)*src >= 0x20) {
                    *text++ = *src++;
                }
                *text++ = 0;
                captionPlayMode.writePtr = text;
            } else {
                while ((u8)*src >= 0x20) {
                    src++;
                }
            }
            cursor = src;
        }
        if (out != 0) {
            out[0] = times[0];
            out[1] = times[0] >> 8;
            out[2] = times[0] >> 16;
            out[3] = times[0] >> 24;
        }
    } else {
        times[0] = -1;
        if (out != 0) {
            out[0] = times[0];
            /* Same 0xFF byte as `times[0] >> 8`; the conditional keeps cse from folding the -1
             * marker into its own register (the original keeps it in the times[0] register). */
            out[1] = times[0] == -1 ? 0xFF : times[0] >> 8;
        }
        return 0;
    }
    return caption_nextline(cursor);
}

/* Converts a "mono" caption script in place: a first pass over the lines sizes the caption images (counted in
 * captionPlayMode.count), a second one writes a 16-byte record per line over the text. Returns the bytes written. */
int func_001B2E18(char *name, char *buf)
{
    char *p;
    char *body;
    char *out;
    int frames;

    captionPlayMode.mode = CAPTION_MODE_MONO;
    captionPlayMode.name = name;
    p = buf;
    while (*p++ != 0) {
    }
    *p = 0;
    captionPlayMode.end = p;
    captionPlayMode.count = 1;
    body = buf + 4;
    p = caption_nextline(body);
    frames = 0;
    do {
        p = func_001B28C0(p, &frames, 0);
    } while (p != 0);
    captionPlayMode.buf = poolBlockAlloc(captionPlayMode.count * CAPTION_IMAGE_BYTES);
    p = buf;
    while (*p++ != 0) {
    }
    *p = 0;
    captionPlayMode.end = p;
    captionPlayMode.count = 1;
    captionPlayMode.writePtr = captionPlayMode.buf;
    p = caption_nextline(body);
    frames = 0;
    out = buf;
    do {
        p = func_001B28C0(p, &frames, out);
        out += 0x10;
    } while (p != 0);
    return out - buf;
}

/* Each caption text pointer is a one-member struct object: its stores carry the member's alias
   set instead of the alias set 0 of a scalar global, so they do not pin the caption header load
   of func_001B2F60 (original schedule: lui of the magic before the header lw). */
typedef struct CaptionTextPointer {
    char *text;
} CaptionTextPointer;

static CaptionTextPointer captionTextBegin;
static CaptionTextPointer captionTextCursor;

/* Loads the caption file "<prefix><language>/<name without extension>.txt" to dest and converts it. Returns the
 * first address after the converted data, rounded up to 0x40; dest when an argument is 0. */
char *func_001B2F60(char *dest, const char *prefix, const char *name)
{
    char path[0x40];
    char *writePtr;
    char *afterDir;
    const char *src;
    int size;
    unsigned int magic;

    writePtr = path;

    captionTextBegin.text = 0;
    captionTextCursor.text = 0;
    if (dest == 0 || prefix == 0 || name == 0) {
        return dest;
    }
    src = prefix;
    while (*src != 0) {
        *writePtr++ = *src++;
    }
    /* xglGetLanguageCode fills in the language directory characters; with the '/' they take 3 bytes. */
    afterDir = writePtr + 3;
    xglGetLanguageCode(writePtr);
    writePtr[2] = '/';
    writePtr = afterDir;
    src = name;
    while (*src != 0 && *src != '.') {
        *writePtr++ = *src++;
    }
    writePtr[0] = '.';
    writePtr[1] = 't';
    writePtr[2] = 'x';
    writePtr[3] = 't';
    writePtr[4] = 0;
    size = xglCdReadFile(path, dest, 0, CD_NOTIFY_CURRENT);
    if (size < 0) {
        captionTextBegin.text = 0;
        captionTextCursor.text = 0;
        size = 0;
    } else {
        magic = *(unsigned int *)dest;
        captionTextBegin.text = dest;
        captionTextCursor.text = dest;
        if (magic == CAPTION_MAGIC_MONO) {
            afterDir[0] = 0;
            size = func_001B2E18(path, dest);
        } else {
            size = caption_convert(dest);
        }
    }
    return dest + ((size + 0x3F) & ~0x3F);
}

void caption_begin(char *text)
{
    if (text != 0) {
        captionTextBegin.text = text;
        captionTextCursor.text = text;
        caption_convert(text);
    }
}

void caption_rewind(void) {
    captionTextCursor.text = captionTextBegin.text;
}

void captionStepText(int frame, unsigned char flag)
{
    char *cursor;
    char *begin;
    unsigned char *p;
    int value;

    begin = captionTextBegin.text;
    cursor = captionTextCursor.text;
    if (cursor == 0) {
        return;
    }
    p = (unsigned char *)cursor;
    while (*p++ != 0) {
    }
    value = p[0] + (p[1] << 8);
    if (value >= 0 && frame >= value) {
        cursor = (char *)(p + 2);
    }
    captionTextCursor.text = cursor;
    if (flag == 0) {
        return;
    }
    if (cursor[2] == '.' || cursor[2] == ' ') {
        cursor[2] = ' ';
    } else if (gXglMcAgedEntries.flag3F == 0) {
        return;
    }
    xglFontPrint(0, 0x13D, 0xFFFFFF, "$bg3;$prop1;$han1;$xx0,24;$xx1,8;$xx2,0;$xx6,1;$alpha0,2,0,2,0,0x80;$shadow+1,+1,01000000;");
    xglFontPrintDirect(begin);
    /* Dead store: keeps the last call out of tail position, as in the original epilogue. */
    xglFontPrintDirect(cursor);
    cursor = 0;
}

void sceVif1PkCnt(XglPacket *packet, unsigned int count);
void sceVif1PkAddDataN(XglPacket *packet, const void *data, unsigned int qwc);

/*
 * Uploads a full-screen caption image in four CAPTION_SLICE_BYTES slices: each slice is
 * referenced into the VIF1 packet behind the D_004AD8E0 header, then the GIF
 * template at D_004AD830 (alpha in word 27, slice rows in words 33/41) is sent.
 */
void captionDrawImage(int image, int alpha)
{
    extern u8 D_004AD8E0[];
    extern u32 D_004AD830[];
    XglPacket *packet;
    int row;
    int sliceOffset;

    sliceOffset = 0;
    packet = xglPacketGetCurrent();
    D_004AD830[27] = alpha;
    row = 0;
    do {
        sceVif1PkRef(packet, D_004AD8E0, 7, 0, 0, 0);
        sceVif1PkRef(packet, (void *)(image + sliceOffset), CAPTION_SLICE_QWC, 0,
                     VIF_CODE_DIRECTHL | CAPTION_SLICE_QWC, 0);
        D_004AD830[33] = (row << 4) + 0x7567;
        D_004AD830[41] = (row << 4) + 0x7A67;
        sliceOffset += CAPTION_SLICE_BYTES;
        row += 0x50;
        sceVif1PkCnt(packet, 0);
        sceVif1PkAddDataN(packet, D_004AD830, 0x2C);
    } while (row < 0x140);
}

/*
 * Caption cue records are 16 bytes of little-endian fields read byte by byte:
 * +0 start frame, +2 x, +4 y, +6 fade-in, +8 hold, +10 fade-out, +12 text pointer.
 */
#define CUE_U16(p, o) ((p)[o] + ((p)[(o) + 1] << 8))

const char D_0053F600[48] = "$bg3;$prop1;$han1;\000\000\000\000\000\000$alpha0,1,0,1,0,0xXX;\000\000\000";
const char D_0053F630[24] = "0123456789abcdef\000\000\000\000\000\000\000\000";

/*
 * Draws the caption cues active at the given frame: each cue fades in, holds
 * and fades out; cues at (0, 0) are full-screen images (captionDrawImage), the
 * others are text drawn with an alpha prefix when the caption option is on.
 * xglFontPrintDirect is declared void here, with its prototype (the later
 * file-scope declaration is K&R).
 */
void captionDrawCues(s32 frame)
{
    extern const char D_0053F600[];
    extern const char D_0053F630[];
    extern char *D_00551114;
    u8 *cue;
    s16 start;
    u16 fadeIn;
    u16 hold;
    u16 fadeOut;
    int x;
    int y;
    char *text;
    s32 alpha;

    cue = (u8 *)captionTextBegin.text;
    xglFontPrintDirect(D_0053F600);
    while (1) {
        start = CUE_U16(cue, 0);
        fadeIn = CUE_U16(cue, 6);
        hold = CUE_U16(cue, 8);
        fadeOut = CUE_U16(cue, 10);
        if (start < 0 || frame < start) {
            return;
        }
        if (frame < start + (fadeOut + (hold + fadeIn))) {
            alpha = frame - start;
            if (alpha < fadeIn) {
                alpha = (alpha << 7) / fadeIn;
            } else {
                alpha -= fadeIn;
                if (alpha < hold) {
                    alpha = 0x80;
                } else {
                    alpha -= hold;
                    if (alpha < fadeOut) {
                        alpha = 0x80 - (alpha << 7) / fadeOut;
                    }
                }
            }
            x = (cue[3] << 8) + cue[2];
            y = (cue[5] << 8) + cue[4];
            text = (char *)((cue[15] << 24) + (cue[14] << 16) + (cue[13] << 8) + cue[12]);
            if (x == 0 && y == 0) {
                captionDrawImage((int)text, alpha);
            } else if (gXglMcAgedEntries.flag3F != 0) {
                D_00551114[0x12] = D_0053F630[alpha >> 4];
                D_00551114[0x13] = D_0053F630[alpha & 0xF];
                xglFontPrintDirect(D_00551114);
                xglFontPrint(x, y + 0x37, 0xFFFFFFFF, text);
            }
        }
        cue += 0x10;
    }
}

void captionPlayIndex(s32 frame) {
    if (captionPlayMode.mode == 1) {
        captionDrawCues(frame);
        return;
    }
    captionStepText(frame, 1);
}


const u8 D_0053F648[96] = {
    0x0B, 0x15, 0x02, 0x01, 0x10, 0x0D, 0x03, 0x41, 0x20, 0x73, 0x65, 0x65,
    0x6B, 0x20, 0x65, 0x72, 0x72, 0x6F, 0x72, 0x20, 0x68, 0x61, 0x73, 0x20,
    0x6F, 0x63, 0x63, 0x75, 0x72, 0x65, 0x64, 0x2E, 0x0A, 0x0A, 0x0A, 0x0C,
    0x80, 0x20, 0x20, 0xA1, 0xFB, 0x0C, 0x80, 0x80, 0x80, 0x42, 0x75, 0x74,
    0x74, 0x6F, 0x6E, 0x3A, 0x20, 0x52, 0x65, 0x70, 0x6C, 0x61, 0x79, 0x0A,
    0x0A, 0x0C, 0x20, 0x80, 0x20, 0xA2, 0xA4, 0x0C, 0x80, 0x80, 0x80, 0x42,
    0x75, 0x74, 0x74, 0x6F, 0x6E, 0x3A, 0x20, 0x53, 0x6B, 0x69, 0x70, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x2E, 0x73, 0x66, 0x64, 0x00, 0x00, 0x00, 0x00
};

/*
 * Per-frame movie update: advances the player, refreshes the caption overlay,
 * and returns whether playback is still running. When the player reports an
 * error it shows the error message for two frames and waits for the pad:
 * CIRCLE stores 1 in *outChoice, TRIANGLE just continues.
 */
int func_001B3548(MoviePlayerRecord *player, int *outChoice)
{
    extern u8 D_004AD950[];
    extern const u8 D_0053F648[];
    int i;
    int status;

    status = moviePlayerUpdate(player);
    if (player->frame_held != 0) {
        if (player->frame_height < 0x141) {
            func_002F49F8((int)xglPacketGetCurrent(), (int)D_004AD950, 0);
        }
        captionPlayIndex(player->frame_stamp);
    }
    if (status >= 0) {
        return status > 0;
    }
    for (i = 0; i < 2; i++) {
        xglFontPrint(0x60, 0xC8, 0xFFFFFF, (char *)D_0053F648);
        pauseRefBackdrop();
        xglSleep();
    }
    xglClockSampleDayTime();
    while (!(PadData[0].pressed & PAD_TRIANGLE)) {
        if (PadData[0].pressed & PAD_CIRCLE) {
            *outChoice = 1;
            break;
        }
        xglSleep();
    }
    xglClockShiftStartTime();
    seVoiceStartDriver(0x1A);
    return 1;
}

#define MOVIE_CLEAR_QWC (MOVIE_CLEAR_BYTES / 16)
#define MOVIE_CLEAR_COPIES 15
/* The scratchpad packet: a VIF code quadword, a GIF tag, then 15 copies of 5 A+D pairs. */
#define MOVIE_CLEAR_GIF_QWC (2 + MOVIE_CLEAR_COPIES * 5)
#define MOVIE_CLEAR_GIFTAG 0x100000000000804BULL /* NLOOP 75, EOP, one register: A+D */

/*
 * Clears all of GS memory: zeroes the 256 KB buffer, writes it back with func_002E7348 (not
 * identified), uploads it as an image to GS memory (the D_004ADA80/D_004ADA10 VIF packets set up
 * the transfer), then copies that first block inside GS memory over the other 15 blocks. The copy
 * commands are built in the scratchpad and added to the packet as a DIRECTHL transfer.
 */
void func_001B3670(XglQuadword *buffer)
{
    extern u8 D_004ADA80[];
    extern u8 D_004ADA10[];
    void sceVif1PkOpenDirectHLCode(XglPacket *packet, unsigned int count);
    void sceVif1PkAddDirectDataN(XglPacket *packet, const void *data, unsigned int qwc);
    void sceVif1PkCloseDirectHLCode(XglPacket *packet);
    void func_002E7348(void *start, void *end);
    XglPacket *packet;
    XglQuadword *p;
    u64 *spr;
    int i;
    int count;

    xglSleep();
    packet = xglPacketGetCurrent();
    p = buffer;
    /* Clear the buffer. The loop is entered at its test through a switch, as in the original: the second entry keeps
     * loop.c from optimizing it, so the zero quadword is rebuilt (por) every iteration and the counter is tested
     * before its increment. Plain forms compiled and not matching: for with <, != or p[i]; for (;;) or while (1) with
     * a break at the top; while; an unsigned counter; a zero local inside the body.
     * What changes in the bytes (checked with the plain for and while forms): the loop is reversed into a count-down
     * (li 16383, addiu -1, bgez), the zero quadword is built once before it, and the function shrinks from 122 to 119
     * instructions. */
    i = 0;
    switch (0) {
        do {
            *p++ = 0;
            i++;
        case 0:;
        } while (i < MOVIE_CLEAR_QWC);
    }
    func_002E7348(buffer, (u8 *)buffer + MOVIE_CLEAR_BYTES);
    sceVif1PkRef(packet, D_004ADA80, 3, 0, 0, 0);
    sceVif1PkRef(packet, D_004ADA10, 7, 0, 0, 0);
    sceVif1PkRef(packet, buffer, MOVIE_CLEAR_QWC, 0, VIF_CODE_DIRECTHL | MOVIE_CLEAR_QWC, 0);
    sceVif1PkRef(packet, D_004ADA80, 3, 0, 0, 0);
    spr = (u64 *)SCRATCHPAD_BASE;
    spr[0] = 0;
    spr[3] = GIF_AD;
    spr += 4;
    /* One local-to-local copy per block: source block 0, destination page i << 10 (BITBLTBUF
     * DBP, bits 32 and up), buffer width 8, 512x128 pixels. The block
     * number and the loop count are separate counters, as in the original (one shared counter
     * swaps their registers). */
    i = 1;
    for (count = 0; count < MOVIE_CLEAR_COPIES; count++) {
        spr[0] = ((u64)i << 42) | GS_SET_BITBLTBUF(0, 8, 0, 0, 8, 0);
        spr[1] = GS_BITBLTBUF;
        spr[2] = 0;
        spr[3] = GS_TRXPOS;
        spr[4] = GS_SET_TRXREG(512, 128);
        spr[5] = GS_TRXREG;
        spr[6] = GS_TRXDIR_LOCAL_TO_LOCAL;
        spr[7] = GS_TRXDIR;
        spr[8] = 0;
        spr[9] = GS_TEXFLUSH;
        spr += 10;
        i++;
    }
    *(u64 *)(SCRATCHPAD_BASE + 8) = VIF_CODE_DIRECTHL | (MOVIE_CLEAR_GIF_QWC - 1);
    *(u64 *)(SCRATCHPAD_BASE + 0x10) = MOVIE_CLEAR_GIFTAG;
    sceVif1PkCnt(packet, 0);
    sceVif1PkOpenDirectHLCode(packet, 0);
    sceVif1PkAddDirectDataN(packet, (void *)SCRATCHPAD_BASE, MOVIE_CLEAR_GIF_QWC);
    sceVif1PkCloseDirectHLCode(packet);
    xglSleep();
}

/* One-member struct views for gStudioEntrySkip and gVsyncsPerFrame: their stores carry the
 * struct's alias set instead of alias set 0, matching the original restore schedule after
 * moviePlayerReleaseHandle. */
typedef struct StudioEntrySkip {
    s32 value;
} StudioEntrySkip;

typedef struct VsyncsPerFrame {
    s8 value;
} VsyncsPerFrame;

s32 func_0018BD50(s32 index);
extern u8 *gameMovieSuffix;
extern unsigned char D_004ADAB0[];
extern StudioEntrySkip gStudioEntrySkip;
extern s8 gVsyncsPerFrame;
extern XglRenderStateBlock gRenderStateBlock;
void moviePlayerSetDimensions(int width, int height);
s32 moviePlayerSetupObject(MoviePlayerRecord *player, void *buffer, int flags);
int moviePlayerStartFile(MoviePlayerRecord *player, const char *name);
int moviePlayerPause(MoviePlayerRecord *player, int paused);
s32 moviePlayerReleaseHandle(MoviePlayerRecord *player);
void xglRenderLockSet(void);
void xglRenderLockClear(void);
void xglRenderSwapBase(void);
void xglFontSelectFinalCallback(int mode);
void gameClearRuntimeFlag(void);
void monitorSetupRun(void *info);

/*
 * Plays a movie file (the name plus the suffix at gameMovieSuffix) with its caption script: drives
 * func_001B3548 until the movie ends, or until START pauses it and the pad skips it or soft-resets.
 * The display environment is switched for the movie and restored on exit.
 */
void func_001B3858(char *movieName) {
    char fullName[64];
    MoviePlayerRecord player;
    GsDispEnv savedEnv;
    int choice;
    char *cursor;
    u8 *buffer;
    char *srcCursor;
    char *dstCursor;
    unsigned short padPressed;
    VsyncsPerFrame vsyncs;

    captionPlayMode.buf = 0;
    if ((GAME_LOOP_BLOCK->loopFlags & LOOP_FLAG_BIT26) != 0) {
        return;
    }
    do {
    } while (xglCdServiceIfPending() != 0);
    xglFontLoad(0, 0);
    moviePlayerSetDimensions(512, 320);
    buffer = poolBlockAlloc(func_0018BD50(gXglMcAgedEntries.unmodeled_0029[0]) + 0x4000);
    cursor = buffer;
    xglRenderClearDepth();
    xglRenderLockSet();
    func_001B3670((XglQuadword *) buffer);
    gRenderStateBlock.movieFullColor = 1;
    soundSlotSetPause(0, 1);

    srcCursor = movieName;
    dstCursor = fullName;
    while ((*dstCursor = *srcCursor) != 0) {
        srcCursor++;
        dstCursor++;
    }
    srcCursor = (char *) gameMovieSuffix;
    while ((*dstCursor = *srcCursor) != 0) {
        srcCursor++;
        dstCursor++;
    }

    do {
        choice = 0;
        cursor = func_001B2F60(cursor, (const char *) "mov/", fullName);
        moviePlayerSetupObject(&player, cursor, gXglMcAgedEntries.unmodeled_0029[0]);
        player.origin_x = 0;
        player.origin_y = 55;
        if (moviePlayerStartFile(&player, fullName) >= 0) {
            savedEnv = xglRenderDispEnvBlock;
            gRenderStateBlock.dispfb_base = 0x150; /* movie frame buffer and texture base words */
            gRenderStateBlock.texture_base = 0xC0;
            sceGsSetDefDispEnv(&xglRenderDispEnvBlock, 0, 0x280, 0x1C0, 0, 0);
            monitorSetupRun(0);
            xglRenderDispEnvBlock.secondDispfb.packed = xglRenderDispEnvBlock.firstDispfb.packed;
            xglRenderDispEnvBlock.secondDisplay.packed = xglRenderDispEnvBlock.firstDisplay.packed;
            player.waitFrames = 32;
            gVsyncsPerFrame = gStudioEntrySkip.value = 1;
            func_002F49F8((int) xglPacketGetCurrent(), (int) D_004ADAB0, 0);

            while (func_001B3548(&player, &choice) == 0) {
                if (player.frame_stamp >= 0) {
                    if (player.waitFrames > 0) {
                        player.waitFrames--;
                    } else if ((PadData[0].pressed & PAD_START) != 0) {
                        moviePlayerPause(&player, 1);
                        player.waitFrames = 32;
                        if ((PadData[0].heldAndPressed & PAD_SOFT_RESET) == PAD_SOFT_RESET) {
                            sefFlagSetBit26();
                            break;
                        }
                        xglClockSampleDayTime();
                        seVoiceStartDriver(0x1A);
                        xglFontSelectFinalCallback(1);
                        xglSleep();
                        gameClearRuntimeFlag();
                        for (;;) {
                            if (player.waitFrames > 0) {
                                player.waitFrames--;
                            } else {
                                padPressed = PadData[0].pressed;
                                if ((padPressed & PAD_TRIANGLE) != 0) {
                                    break;
                                }
                                if ((padPressed & PAD_START) != 0) {
                                    break;
                                }
                            }
                            xglSleep();
                        }
                        /* kept: the empty do/while (0) is the loop boundary that decides the branch order (NOTSTRICT without it). */
                        do {
                        } while (0);
                        if ((PadData[0].heldAndPressed & PAD_SOFT_RESET) == PAD_SOFT_RESET) {
                            sefFlagSetBit26();
                            break;
                        }
                        xglClockShiftStartTime();
                        if ((PadData[0].pressed & PAD_TRIANGLE) != 0) {
                            seVoiceStartDriver(2);
                            player.waitFrames = 64;
                            break;
                        }
                        seVoiceStartDriver(0x1A);
                        player.waitFrames = 32;
                        moviePlayerPause(&player, 0);
                        captionPlayIndex(player.frame_stamp);
                    }
                }
                xglSleep();
            }
            xglSleep();
            moviePlayerReleaseHandle(&player);
            vsyncs.value = 2;
            *(VsyncsPerFrame *) &gVsyncsPerFrame = vsyncs;
            gStudioEntrySkip.value = 0;
            gRenderStateBlock.dispfb_base = 0x70;
            gRenderStateBlock.texture_base = 0x1C0;
            xglRenderDispEnvBlock = savedEnv;
        } else {
            moviePlayerReleaseHandle(&player);
        }
    } while (choice != 0);

    gRenderStateBlock.movieFullColor = 0;
    xglRenderSwapBase();
    xglRenderLockClear();
    xglSleep();
    xglFontLoad(1, 0);
    xglFontPrintDirect((const char *) "$init;");
    if (captionPlayMode.buf != 0) {
        poolBlockFree(captionPlayMode.buf);
    }
    poolBlockFree(buffer);
    soundSlotSetPause(0, 0);
}

void DrawImage(u8 *framebuffer);
void GameSynopsisDrawPanel(GameSynopsisPanel *panel, int x, int y, int alpha);

/* Included here, not at the top: func_001B3548 and func_001B3670 above call xglSleep before any declaration (an
 * implicit int function), and declaring it earlier changes func_001B3548's code. */
#include "main/control_entry.h"

void redraw_frame(void *framebuffer);
extern ImageBitbltPacket TestEnv_0_002BCD00;
extern ImageSyncPacket TransEnv_1_002BCD60;
extern ImageFlushPacket FlushEnv_2_002BCD80;
/* The 28-word VIF payload at 0x002BCDB0 that GameSynopsisDrawPanel sends first. */
extern GameSynopsisPanelHeader gameSynopsisPanelHeaderPacket;
/* The 44-word VIF payload at 0x002BCE20 that GameSynopsisDrawPanel sends second. */
extern GameSynopsisPanelRect gameSynopsisPanelRectPacket;

/*
 * Redraws the displayed page into the work pages with three GS packet templates. TEX0 of the first is built here
 * (0x24020000: buffer width 8 and texture width 2^9; 0xE400 << 20: texture height 2^9, TCC and DECAL; the base is
 * prev_dispfb_base << 5). The second sets FRAME to the page at work_buffer_base (0x80000: buffer width 8) with a sprite
 * ending at XYZ (0x8FF8, 0x8DF7), then to page 0xC0 with width 4 (0x400C0) and a sprite ending at (0x7FF8,
 * 0x7FF7). The third sets FRAME back to prev_dispfb_base. XYZ values are 12.4 fixed point around 2048.
 */
void movieCopyDisplayPage(void)
{
    extern GifQword D_004ADB10[];
    extern GifQword D_004ADB60[];
    extern GifQword D_004ADBE0[];
    XglPacket *packet;
    u32 value;

    packet = xglPacketGetCurrent();
    D_004ADB10[3].reg[0] = (u64)(0x24020000 | (gRenderStateBlock.prev_dispfb_base << 5)) | ((u64)0xE400 << 20);
    sceVif1PkCnt(packet, 0);
    sceVif1PkAddDataN(packet, D_004ADB10, 0x14);
    value = gRenderStateBlock.work_buffer_base | 0x80000;
    D_004ADB60[3].reg[0] = value;
    D_004ADB60[7].tagWords[0] = 0x8FF8;
    D_004ADB60[7].tagWords[1] = 0x8DF7;
    sceVif1PkAddDataN(packet, D_004ADB60, 0x20);
    D_004ADB60[3].reg[0] = 0x400C0;
    D_004ADB60[7].tagWords[0] = 0x7FF8;
    D_004ADB60[7].tagWords[1] = 0x7FF7;
    sceVif1PkAddDataN(packet, D_004ADB60, 0x20);
    value = gRenderStateBlock.prev_dispfb_base | 0x80000;
    D_004ADBE0[3].reg[0] = value;
    sceVif1PkAddDataN(packet, D_004ADBE0, 0x10);
}

extern ImageBitbltPacket movieImageBitbltPacket;
extern ImageSyncPacket movieImageSyncPacket;
extern ImageFlushPacket movieImageFlushPacket;

void DrawImage(u8 *framebuffer)
{
    XglPacket *packet;
    u64 msb;

    if (framebuffer == 0) {
        return;
    }

    packet = xglPacketGetCurrent();
    /* BITBLTBUF: destination page buffer_select << 5, destination width 8
     * (512 pixels) in bits 48-53. */
    msb = 0x8000;
    movieImageBitbltPacket.doublewords[4] = ((u64)gRenderStateBlock.display_buffer_base << 37) | (msb << 36);

    sceVif1PkCnt(packet, 0);
    sceVif1PkAddDataN(packet, movieImageBitbltPacket.doublewords, 0x18);
    sceVif1PkRef(packet, movieImageSyncPacket.doublewords, 2, 0, 0, 0);
    sceVif1PkRef(packet, framebuffer, FRAME_HALF_QWC, 0, VIF_CODE_DIRECTHL | FRAME_HALF_QWC, 0);
    sceVif1PkRef(packet, movieImageSyncPacket.doublewords, 2, 0, 0, 0);
    sceVif1PkRef(packet, &framebuffer[FRAME_HALF_BYTES], FRAME_HALF_QWC, 0,
                 VIF_CODE_DIRECTHL | FRAME_HALF_QWC, 0);
    sceVif1PkRef(packet, movieImageFlushPacket.doublewords, 3, 0, 0, 0);
}

/* Uploads the panel image and draws it at (x, y). 0x6FF8 and 0x71F7 are the GS 12.4 coordinates of the screen
 * origin (1791.5, 1823.4375); alpha goes into the sprite packet. */
void GameSynopsisDrawPanel(GameSynopsisPanel *panel, int x, int y, int alpha)
{
    XglPacket *packet;
    u64 extent;
    int origin_x;
    int origin_y;

    if (panel->image == 0) {
        return;
    }
    if (alpha == 0) {
        return;
    }
    packet = xglPacketGetCurrent();
    origin_x = 0x6FF8;
    origin_y = 0x71F7;
    extent = (u64)panel->width | ((u64)panel->height << 32);
    gameSynopsisPanelHeaderPacket.qwc = panel->qwc;
    gameSynopsisPanelRectPacket.alpha = alpha;
    gameSynopsisPanelHeaderPacket.extent = extent;
    gameSynopsisPanelRectPacket.width = panel->width * 16;
    gameSynopsisPanelRectPacket.height = panel->height * 16;
    gameSynopsisPanelRectPacket.top_left_x = x * 16 + origin_x;
    gameSynopsisPanelRectPacket.top_left_y = y * 16 + origin_y;
    gameSynopsisPanelRectPacket.bottom_right_x = (x + panel->width) * 16 + origin_x;
    gameSynopsisPanelRectPacket.bottom_right_y = (y + panel->height) * 16 + origin_y;
    sceVif1PkCnt(packet, 0);
    sceVif1PkAddDataN(packet, &gameSynopsisPanelHeaderPacket, 28);
    sceVif1PkRef(packet, panel->image, panel->qwc, 0, VIF_CODE_DIRECTHL | panel->qwc, 0);
    sceVif1PkCnt(packet, 0);
    sceVif1PkAddDataN(packet, &gameSynopsisPanelRectPacket, 44);
}

extern BackdropPacket movieBackdropPacket;

/* Blends the page at work_buffer_base over the frame with the given strength: TEX0 (0x24120000: buffer width 8, PSMCT24,
 * texture width 2^9; 0xc800 << 0x13: height 2^9 and TCC) and ALPHA (100 = 0x64: (Cs - Cd) * FIX + Cd, FIX in bits
 * 32..39). */
void DrawBack(int alpha)
{
    u64 nonnegative_alpha;
    u64 gs_frame_address_bits;

    nonnegative_alpha = alpha < 0 ? 0 : alpha;
    gs_frame_address_bits = 0xc800;
    movieBackdropPacket.doublewords[6] =
        (0x24120000 | (gRenderStateBlock.work_buffer_base << 5)) |
        (gs_frame_address_bits << 0x13);
    movieBackdropPacket.doublewords[8] = (nonnegative_alpha << 32) | 100;
    FlushCache(0);
    sceVif1PkRef(xglPacketGetCurrent(), movieBackdropPacket.doublewords, 10, 0, 0, 0);
}

void redraw_frame(void *framebuffer) {
    xglSleep();
    DrawImage(framebuffer);
    xglSleep();
    DrawImage(framebuffer);
    xglSleep();
}

/* GIF packet of the icon (PACKED, 9 registers): texture flush, TEX0, ALPHA, then the sprite and
 * the ALPHA reset. Typed members (not one union of words) give the stores their alias sets. */
typedef struct MovieIconPacket {
    u32 giftag[4];     /* 0x00 */
    u64 texflush[2];   /* 0x10: A+D, data unused */
    u64 tex0[2];       /* 0x20: packed TEX0_1 */
    u64 alpha[2];      /* 0x30: A+D ALPHA_1 */
    u32 rgbaq[4];      /* 0x40 */
    u32 uv0[4];        /* 0x50 */
    u32 xyz0[4];       /* 0x60 */
    u32 uv1[4];        /* 0x70 */
    u32 xyz1[4];       /* 0x80 */
    u64 alphaReset[2]; /* 0x90: A+D ALPHA_1 */
} MovieIconPacket;

#define MOVIE_ICON_PACKET ((MovieIconPacket *)(SCRATCHPAD_BASE + 0x100))
#define MOVIE_ICON_PACKET_QWC 10
#define MOVIE_ICON_GIFTAG_LO 0x8001      /* NLOOP 1, EOP */
#define MOVIE_ICON_GIFTAG_HI 0x90AB4000  /* PRE, PRIM sprite (textured, blended), 9 registers */
#define MOVIE_ICON_GIFTAG_REGS 0x53531E6E /* A+D, TEX0_1, A+D, RGBAQ, UV, XYZ2, UV, XYZ2 */
#define MOVIE_ICON_TEX0 0x2007668629343800ULL
#define MOVIE_ICON_ALPHA_BLEND 0x44 /* ALPHA_1: (Cs - Cd) * As + Cd */
#define MOVIE_ICON_WIDTH 18
#define MOVIE_ICON_HEIGHT 17
#define MOVIE_ICON_V 151            /* texel row of the icon strip */
#define MOVIE_ICON_STEP 20          /* x advance per icon */
#define MOVIE_ICON_SUBPIXEL_X 8     /* added to the 12.4 corner positions */
#define MOVIE_ICON_SUBPIXEL_Y 0x27

extern u8 gFontBuffer[];
void xglPacketTextureTrans(void *buffer);
void sceVif1PkCloseDirectHLCode(XglPacket *packet);
void sceVif1PkOpenDirectHLCode(XglPacket *packet, unsigned int count);
void sceVif1PkAddDirectDataN(XglPacket *packet, const void *data, unsigned int qwc);

/*
 * Closes an open DIRECTHL code of rec->packet (dropping it when it is still empty), flushes the
 * font buffer, then adds a textured 18x17 sprite (the icon of `mode`) at the record's position
 * and advances rec->x. It is the font's inline icon callback; the original reads the positions signed.
 */
void func_001B41E8(FontDrawCursor *rec, s32 mode)
{
    MovieIconPacket *spr;
    s32 alphaMode;
    int u;
    int x0;
    int y0;

    /* An open DIRECTHL code that is still only its code word is taken back: the write cursor steps over it. */
    if (rec->packet->directCode != 0) {
        u32 *state = rec->packet->directState;
        if (state != 0) {
            sceVif1PkCloseDirectHLCode(rec->packet);
            if (*state == VIF_CODE_DIRECTHL) {
                rec->packet->write_cursor -= 4;
            }
        }
    }
    /* An array address, so always true (gcc warns): the original tests it. */
    if (gFontBuffer) {
        xglPacketTextureTrans(gFontBuffer);
    }
    /* Held in a local: the original keeps it in a saved register across the calls. */
    alphaMode = MOVIE_ICON_ALPHA_BLEND;
    sceVif1PkCnt(rec->packet, 0);
    sceVif1PkOpenDirectHLCode(rec->packet, 0);
    x0 = ((s16) rec->offset_x + (s16) rec->x) << 4;
    {
        /* First texel column of each mode's icon. A local initialised array, as in the original:
         * it is copied from its constant (in .sdata) after the calls above. */
        u8 iconColumn[4] = { 0x01, 0x12, 0x24, 0x36 };

        u = iconColumn[mode] << 4;
        y0 = ((s16) rec->offset_y + (s16) rec->y) << 4;
        spr = MOVIE_ICON_PACKET;
        spr->giftag[0] = MOVIE_ICON_GIFTAG_LO;
        spr->giftag[1] = MOVIE_ICON_GIFTAG_HI;
        spr->giftag[2] = MOVIE_ICON_GIFTAG_REGS;
        spr->giftag[3] = GIF_AD;
        spr->texflush[1] = GS_TEXFLUSH;
        spr->tex0[0] = MOVIE_ICON_TEX0;
        spr->alpha[0] = alphaMode;
        spr->alpha[1] = GS_ALPHA_1;
        spr->rgbaq[0] = MOVIE_ICON_RGB;
        spr->rgbaq[1] = MOVIE_ICON_RGB;
        spr->rgbaq[2] = MOVIE_ICON_RGB;
        spr->rgbaq[3] = rec->alpha;
        spr->uv0[0] = u;
        spr->uv0[1] = MOVIE_ICON_V << 4;
        spr->xyz0[0] = x0 + MOVIE_ICON_SUBPIXEL_X;
        spr->xyz0[1] = y0 + MOVIE_ICON_SUBPIXEL_Y;
        spr->xyz0[2] = rec->depth;
        spr->xyz0[3] = 0;
        spr->uv1[0] = u + (MOVIE_ICON_WIDTH << 4);
        spr->uv1[1] = (MOVIE_ICON_V + MOVIE_ICON_HEIGHT) << 4;
        rec->x += MOVIE_ICON_STEP;
        spr->xyz1[0] = x0 + MOVIE_ICON_SUBPIXEL_X + (MOVIE_ICON_WIDTH << 4);
        spr->xyz1[1] = y0 + MOVIE_ICON_SUBPIXEL_Y + (MOVIE_ICON_HEIGHT << 4);
        spr->xyz1[2] = rec->depth;
        spr->xyz1[3] = 0;
        spr->alphaReset[0] = 0;
        spr->alphaReset[1] = GS_ALPHA_1;
    }
    sceVif1PkAddDirectDataN(rec->packet, spr, MOVIE_ICON_PACKET_QWC);
}

/* Relocates a caption string table (offsets to pointers), then expands the escape codes of every string in place. */
void captionTableRelocate(u8 *base, s32 tag)
{
    u32 *words;
    u32 *limit;
    u32 value;
    u8 *dst;
    u8 *src;
    s16 code; /* 16-bit character code: the original does its arithmetic in HImode */

    /* Pass 1: add the base address to every word; the first word sets the end of the table. */
    limit = (u32 *)(base + 0x1000);
    words = (u32 *)base;
    if (words < limit) {
        do {
            value = *words + (u32)base;
            *words = value;
            if (words == (u32 *)base) {
                limit = (u32 *)value;
            }
            words++;
        } while (words < limit);
    }

    /* Pass 2: rewrite each text string in place, expanding escape codes. */
    words = (u32 *)base;
    if (words < limit) {
        do {
            src = (u8 *)*words;
            dst = src;
            do {
                code = (s8)*src++;
                if (code == '\\') {
                    code = (s8)*src++;
                    if (code == 'n') {
                        code = 0xA;
                    } else if (code == 'b') {
                        dst[0] = 0x17;
                        dst[1] = (u32)func_001B41E8 >> 16;
                        dst[2] = (u32)func_001B41E8 >> 8;
                        dst[3] = (u32)func_001B41E8;
                        dst[4] = 0;
                        dst[5] = 0;
                        dst[6] = 0;
                        dst += 7;
                        code = (s8)src[5] + 0xD0;
                        src += 6;
                    } else if ((u16)(code - '0') < 8) {
                        u32 octal = 0;
                        do {
                            octal = octal * 8 + (code & 7);
                            code = (s8)*src++;
                        } while ((u32)(code - '0') < 8);
                        src--;
                        code = (s16)(octal + 0x100);
                    }
                } else if (code == '$') {
                    do {
                        *dst++ = code;
                        code = (s8)*src++;
                    } while (code != ';');
                } else if ((s8)code < 0) {
                    *dst++ = code;
                    code = (s8)*src++;
                } else if (tag > 0) {
                    if ((code & 0xF8) == '0') {
                        code = tag + '0';
                    }
                }
                *dst++ = code;
            } while (code != 0);
            words++;
        } while (words < limit);
    }
}

extern unsigned char movieCdReadBuffer[];

void movieCdLoadAndStart(s32 location, s32 mode) {
    xglGetLanguageCode((char *)movieCdReadBuffer);
    xglCdReadFile(movieCdReadBuffer - 4, (void *)location, 0, CD_NOTIFY_CURRENT);
    captionTableRelocate((u8 *)location, mode);
}

/* Game over screen: decodes its picture, fades it in from the previous frame, waits at least 121 frames for START or
 * CIRCLE, then fades it out (ALPHA 0x62: Cd - Cs * FIX, FIX rising to 0xFF). */
void gameOverScreen(void)
{
    extern u8 D_004ADEAC[];
    extern u64 D_004ADEC0[];
    u8 *buffer;
    JpegDecodeControl request;
    int fade;
    int counter;
    XglPacket *packet;

    soundChannelsReset();
    soundSlotsReset();
    movieCopyDisplayPage();
    xglSleep();
    xglRenderClearDepth();
    buffer = (u8 *)poolBlockAlloc(SCREEN_BUFFER_SIZE);
    xglGetLanguageCode(D_004ADEAC);
    xglCdReadFile(&D_004ADEAC[-4], buffer + SCREEN_JPEG_OFFSET, 0, CD_NOTIFY_DUMMY);
    memset(&request, 0, sizeof(request));
    request.jpegBytes = buffer + SCREEN_JPEG_OFFSET;
    request.decodedBuffer = buffer;
    xglJpegDecode(&request);
    fade = 0x80;
    counter = 0;
    for (;;) {
        if (fade > 0) {
            fade -= 2;
        } else {
            counter++;
            if (counter >= 0x79 && (PadData[0].pressed & (PAD_START | PAD_CIRCLE)) != 0) {
                break;
            }
        }
        DrawImage(buffer);
        DrawBack(fade);
        xglSleep();
    }
    xglSleep();
    fade = 4;
    do {
        DrawImage(buffer);
        D_004ADEC0[4] = ((u64)fade << 32) | 0x62;
        FlushCache(0);
        packet = xglPacketGetCurrent();
        sceVif1PkRef(packet, D_004ADEC0, 6, 0, 0, 0);
        xglSleep();
        if (fade >= 0xFF) {
            break;
        }
        fade += 4;
        if (fade >= 0x100) {
            fade = 0xFF;
        }
    } while (1);
    soundSlotsReset();
    xglSleep();
    xglSleep();
    poolBlockFree(buffer);
}


/* K&R on purpose: the real function returns nothing, but the full prototype, void (const char *), changes this
 * TU's code. captionStepText above calls it as an implicit int function and captionDrawCues declares it void in
 * block scope. An int return here would make func_001B4B88 below keep a result the original never had. */
void movieTextPrintEntry(u8 **textTable, s32 textIndex) {
    xglFontPrintDirect("$alpha0,1,0,1,0,0x80;");
    xglFontPrintDirect(textTable[10]);
    xglFontPrintDirect(textTable[textIndex]);
}

int func_001B4B88(int mode);

const char D_0053F6D0[16] = "sys\\system08\000\000\000\000";
const char D_0053F6E0[16] = "sys\\system09\000\000\000\000";
const char D_0053F6F0[16] = "sys\\system10\000\000\000\000";

/* Intermission screen queued in gGameLoopRuntimeStorage.pendingMovie: shows the numbered picture with its text
 * entries, offers a menu (saveScreenRun) on CIRCLE and a confirmation on CROSS, and continues into the synopsis
 * (func_001B4B88) when the save state index is 0xF0. */
void movieIntermissionScreen(void)
{
    extern u8 D_004ADF20[];
    extern const char D_0053F6D0[];
    extern const char D_0053F6E0[];
    extern const char D_0053F6F0[];
    s32 pendingCount;
    u8 *buffer;
    u8 *movieDst;
    JpegDecodeControl request;
    int fade;
    int step;
    int quit;

    quit = 0;
    if ((GAME_LOOP_BLOCK->loopFlags & LOOP_FLAG_BIT26) != 0) {
        return;
    }
    pendingCount = GAME_LOOP_BLOCK->pendingMovie;
    if (pendingCount == 0 || gGameBootMode == 2) {
        return;
    }
    GAME_LOOP_BLOCK->pendingMovie = 0;
    soundChannelsReset();
    soundSlotSetVolume(0, 0, 8);
    soundSlotSetVolume(1, 0, 8);
    while (xglCdServiceIfPending() != 0) {
    }
    buffer = (u8 *)poolBlockAlloc(SCREEN_BUFFER_SIZE);
    movieDst = buffer + INTERMISSION_FILE_OFFSET;
    D_004ADF20[9] = pendingCount / 10 + '0';
    D_004ADF20[10] = pendingCount % 10 + '0';
    if (xglCdReadFile(D_004ADF20, movieDst, 0, CD_NOTIFY_DUMMY) < 0) {
        return;
    }
    memset(&request, 0, sizeof(request));
    request.jpegBytes = movieDst;
    request.decodedBuffer = buffer;
    xglJpegDecode(&request);
    movieCdLoadAndStart((s32)movieDst, 0);
    movieCopyDisplayPage();
    xglSleep();
    fade = 0x80;
    step = 0;
    for (;;) {
        if (fade > 0) {
            fade -= 2;
        } else {
            step++;
            if (step >= 6) {
                break;
            }
        }
        DrawImage(buffer);
        DrawBack(fade);
        xglSleep();
    }
    soundSlotStop(1);
    soundSlotSetVolume(1, -1, 0);
    soundSlotStartNumbered(1, (s32)D_0053F6D0);
    for (;;) {
        DrawImage(buffer);
        if ((PadData[0].pressed & PAD_CIRCLE) != 0) {
            seVoiceStartDefault(2);
            soundSlotSetVolume(1, 0, 8);
            xglSleep();
            DrawImage(buffer);
            if (saveScreenRun(4) != 0) {
                poolBlockFree(buffer);
                buffer = 0;
                break;
            }
            soundSlotStop(1);
            soundSlotSetVolume(1, -1, 0);
            soundSlotStartNumbered(1, (s32)D_0053F6D0);
        }
        movieTextPrintEntry((u8 **)movieDst, 0xB);
        if ((PadData[0].pressed & PAD_CROSS) != 0) {
            seVoiceStartDefault(8);
            func_0018F2D0(1, D_0053F6E0, D_0053F6F0, 0);
            do {
                xglSleep();
                DrawImage(buffer);
                movieTextPrintEntry((u8 **)movieDst, 0xC);
            } while ((PadData[0].pressed & (PAD_CIRCLE | PAD_CROSS)) == 0);
            if ((PadData[0].pressed & PAD_CIRCLE) != 0) {
                seVoiceStartDefault(2);
                soundSlotSetVolume(1, 0, 8);
                redraw_frame(buffer);
                break;
            }
            seVoiceStartDefault(8);
            soundSlotStartNumbered(1, (s32)D_0053F6D0);
        }
        if ((PadData[0].heldAndPressed & PAD_SOFT_RESET) == PAD_SOFT_RESET) {
            sefFlagSetBit26();
            quit = 1;
            break;
        }
        xglSleep();
    }
    xglSleep();
    if (buffer != 0) {
        poolBlockFree(buffer);
    }
    if (quit == 0 && saveStateIndexGet() == 0xF0) {
        func_001B4B88(2);
    }
}

const char D_0053F700[16] = "mnu\\diskchg.bin\000";

/*
 * Disc change screen: mode & 0xF is the disc wanted (1 or 2; anything else returns -1). Loads the
 * diskchg.bin text and sound tables and the JPEG background, then waits until that disc is in the drive,
 * showing a status text (and its sound) for the drive state. With mode > 0x10 the work area is the fixed
 * 0xE00000 buffer, otherwise it is allocated. Returns 1 when the player quits with the pad, else 0.
 */
s32 func_001B4B88(s32 mode)
{
    extern const char D_0053F700[];
    extern u8 D_004ADF30[];
    JpegDecodeControl request;
    s32 soundCheck;
    u8 *work;
    s32 workSize;
    s32 disc;
    s32 diskMask;
    s32 fade;
    s32 result;
    s32 status;
    s32 selected;
    int *table;
    s32 shown;
    u8 *cursor;
    s32 pending;
    char **texts;
    s32 hadError;
    int *fix;
    int *end;
    s32 readyText;
    s32 wrongDiscText;

    disc = mode & 0xF;
    diskMask = 1 << (disc - 1);
    result = 0;
    if ((unsigned)(disc - 1) >= 2) {
        return -1;
    }
    fade = xglRenderGlobalFadeValueGet();
    xglRenderGlobalFadeValueSet(0);
    soundWorkSource(1, &soundCheck, 0);
    workSize = soundCheck != 0 ? 0 : MOVIE_CLEAR_BYTES;
    /* mode == 0x10 allocates and is never freed below; not reachable, disc 0 has returned. */
    if (mode > 0x10) {
        work = (u8 *)DISC_CHANGE_FIXED_WORK_ADDRESS;
    } else {
        work = poolBlockAlloc(SCREEN_BUFFER_SIZE + workSize);
    }
    cursor = work;
    if (workSize > 0) {
        soundWorkSource(1, cursor, workSize);
        cursor += workSize;
    }
    /* do ... while (0) is only a break target: the screen is skipped when the wanted disc is already in. */
    do {
        pending = 0;
        status = xglCdDiskCheck();
        if (status == DISC_CHECK_RETRY) {
            pending = 1;
            status = xglCdDiskCheck();
        }
        if (status > 0 && (status & diskMask) != 0) {
            if (pending != 0) {
                xglCdArcReset();
            }
            break;
        }
        texts = (char **)cursor;
        movieCdLoadAndStart((s32)texts, disc);
        cursor += DISC_CHANGE_NAMES_BYTES;
        /* The table's words are offsets turned into addresses in place, kept as ints. */
        table = (int *)cursor;
        cursor += DISC_CHANGE_TABLE_BYTES;
        xglCdReadFile(D_0053F700, table, 4, CD_NOTIFY_DUMMY);
        fix = table;
        end = (int *)((u8 *)table + ((table[0] + 0x3F) & ~0x3F));
        table[0] = 0;
        for (; fix < end; fix++) {
            *fix += (int)end;
        }
        memset(&request, 0, sizeof(request));
        hadError = 0;
        request.jpegBytes = (u8 *)table[0];
        request.decodedBuffer = cursor;
        xglJpegDecode(&request);
        soundSlotStop(1);
        pending = 0;
        soundSlotSetVolume(1, -1, 0);
        shown = 0;
        /* Text indices held in locals, as the original does: readyText lives in a saved register and
         * wrongDiscText is rematerialized at its use (li a0,2), like the -3 status constant. */
        readyText = 4;
        wrongDiscText = 2;
        for (;;) {
            DrawImage(cursor);
            status = xglCdDiskCheck();
            if (status == DISC_CHECK_RETRY) {
                hadError = 1;
            }
            if (status > 0 && (status & diskMask) != 0) {
                if (pending == 1) {
                    break;
                }
                xglCdArcReset();
                pending = 1;
            } else {
                if (pending != 0) {
                    status = DISC_CHECK_REMOVED;
                }
                pending = 0;
            }
            selected = 1;
            xglFontPrintDirect(texts[0]);
            xglFontPrintDirect("$alpha0,1,0,1,0,0x80;");
            if (hadError != 0) {
                if (status <= 0) {
                    selected = status != DISC_CHECK_REMOVED ? status + 3 : readyText;
                } else {
                    selected = (status & diskMask) != 0 ? readyText : wrongDiscText;
                }
            }
            xglFontPrintDirect(texts[selected]);
            /* D_004ADF30 holds one byte per status text row (from 1) and disc (1 or 2): two sound table indices,
             * one per nibble. The low nibble is started when the byte changes; `shown` keeps that byte, and gets
             * 0x100 added once the high nibble's sound has been started after the first one ends. */
            {
                u8 want = D_004ADF30[selected * 2 + disc - 3];
                if (want != (shown & 0xFF)) {
                    soundSlotSetValue(1, table[want & 0xF]);
                    shown = want;
                } else if (shown < 0x100 && (shown & 0xF0) != 0) {
                    if (soundSlotStatus(1) == 5) {
                        soundSlotSetValue(1, table[(shown >> 4) & 0xF]);
                        shown += 0x100;
                    }
                }
            }
            if (selected != readyText && (PadData[0].heldAndPressed & PAD_SOFT_RESET) == PAD_SOFT_RESET) {
                sefFlagSetBit26();
                result = 1;
                break;
            }
            xglSleep();
        }
    } while (0);
    xglRenderGlobalFadeValueSet(fade);
    xglSleep();
    xglSleep();
    if (workSize > 0) {
        soundWorkSource(1, 0, 0);
    }
    if (mode < 0x10) {
        poolBlockFree(work);
    }
    return result;
}

void fontPrintOptionalTriple(char *prefix, char *text, char *suffix) {
    if (prefix != 0) {
        xglFontPrintDirect(prefix);
    }
    if (text != 0) {
        xglFontPrintDirect(text);
    }
    if (suffix != 0) {
        xglFontPrintDirect(suffix);
    }
}


void moviePrintLabelValue(char *labelText, char *labelValue) {
    fontPrintOptionalTriple("$init;$az1;$prop1;$han1;", labelText, labelValue);
}


void moviePrintStatusRows(char *prefix, char *statusRowValue) {
    moviePrintLabelValue("$alpha0,1,0,1,0,128;$bg0;", 0);
    fontPrintOptionalTriple(prefix, "$rx-1;", statusRowValue);
    fontPrintOptionalTriple(prefix, "$ry-1;", statusRowValue);
    fontPrintOptionalTriple(prefix, "$ry+1;", statusRowValue);
    fontPrintOptionalTriple(prefix, "$rx+1;", statusRowValue);
    fontPrintOptionalTriple(prefix, "$colc0c0c0;", statusRowValue);
}

/* progress < threshold selects the synopsis image number of the step. */
typedef struct SynopsisStep {
    s16 threshold;
    s16 image;
} SynopsisStep;

typedef struct Rgba8 {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} Rgba8;

typedef struct SynopsisText {
    char text[0x100];
} SynopsisText;

/* The synopsis step table, copied into the frame by synopsisLoad. */
typedef struct SynopsisStepTable {
    SynopsisStep step[79];
} SynopsisStepTable;

SynopsisStepTable D_0053F780 = {
    {
        { 1, 5 }, { 8, 10 }, { 13, 20 }, { 22, 30 },
        { 27, 40 }, { 28, 50 }, { 33, 50 }, { 34, 60 },
        { 35, 70 }, { 38, 70 }, { 39, 80 }, { 41, 90 },
        { 53, 100 }, { 57, 100 }, { 60, 110 }, { 71, 120 },
        { 74, 120 }, { 82, 130 }, { 84, 140 }, { 88, 150 },
        { 90, 160 }, { 97, 160 }, { 102, 170 }, { 105, 180 },
        { 108, 190 }, { 109, 200 }, { 115, 210 }, { 119, 220 },
        { 120, 230 }, { 121, 240 }, { 122, 250 }, { 125, 260 },
        { 126, 270 }, { 130, 280 }, { 131, 290 }, { 132, 300 },
        { 135, 310 }, { 137, 310 }, { 141, 320 }, { 144, 330 },
        { 145, 340 }, { 147, 350 }, { 148, 360 }, { 149, 370 },
        { 151, 380 }, { 152, 390 }, { 153, 391 }, { 156, 400 },
        { 162, 410 }, { 165, 420 }, { 177, 430 }, { 178, 440 },
        { 187, 450 }, { 193, 460 }, { 199, 470 }, { 205, 480 },
        { 209, 490 }, { 211, 500 }, { 220, 510 }, { 222, 520 },
        { 223, 530 }, { 240, 540 }, { 257, 550 }, { 262, 560 },
        { 269, 570 }, { 271, 580 }, { 284, 590 }, { 286, 600 },
        { 289, 610 }, { 309, 620 }, { 314, 630 }, { 325, 640 },
        { 332, 641 }, { 336, 642 }, { 344, 643 }, { 353, 643 },
        { 366, 650 }, { 390, 660 }, { 393, 670 }
    }
};
const char D_0053F8C0[16] = "mnu\\xx\\syno.png\000";



/*
 * Loads the synopsis screen for the current story progress to baseAddress:
 * picks the image number from a threshold table, reads and decodes the
 * "mnu\\syno\\NNN.jpg" background, blends the overlay png into it, loads
 * the text table and copies the two text blocks next to it. Returns the
 * table step index, or -1 when the image file is missing.
 */
int synopsisLoad(int baseAddress)
{
    extern u8 D_004ADF38[];
    extern u8 D_004ADF54[];
    extern char *D_00551124;
    s32 progress = gXglMcAgedEntries.savedState.saveStateIndex;
    SynopsisStepTable table = D_0053F780;
    /* The words of a JpegDecodeControl (word 0 jpegBytes, word 1 decodedBuffer). Written as an int array here:
     * the struct form moves the store of synopsisCrossfadeState.imageAddress ahead of these two stores. */
    s32 request[8];
    PngContext context;
    u8 *base;
    u8 *workBuffer;
    s32 index;
    s32 number;
    Rgba8 *src;
    Rgba8 *dst;
    u8 weight;
    u8 inverse;
    s32 count;
    Rgba8 *pixel;
    s32 i;

    base = (u8 *)baseAddress;
    /* A negative progress selects table row -progress - 1 directly; otherwise the row is searched by threshold. */
    index = -progress;
    if (progress >= 0) {
        if (progress >= SYNOPSIS_PROGRESS_LIMIT
            && gXglMcAgedEntries.savedState.inventoryTable[SYNOPSIS_SKIP_ITEM_CATEGORY * INVENTORY_CATEGORY_CAPACITY
                                                           + SYNOPSIS_SKIP_ITEM_ID] != 0) {
            progress = SYNOPSIS_PROGRESS_FALLBACK;
        }
        for (index = 0; progress >= table.step[index].threshold; index++) {
        }
        index++;
    }
    number = table.step[index - 1].image;
    D_004ADF38[9] = number / 100 + '0';
    D_004ADF38[10] = number / 10 % 10 + '0';
    D_004ADF38[11] = number % 10 + '0';
    if (xglCdReadFile(D_004ADF38, base, 0, CD_NOTIFY_DUMMY) < 0) {
        return -1;
    }
    memset(request, 0, sizeof(JpegDecodeControl));
    request[0] = (s32)base;
    synopsisCrossfadeState.imageAddress = (int)(base + SYNOPSIS_IMAGE_OFFSET);
    request[1] = (s32)(base + SYNOPSIS_IMAGE_OFFSET);
    xglJpegDecode((JpegDecodeControl *)request);
    synopsisCrossfadeState.panel.width = SYNOPSIS_PANEL_WIDTH;
    synopsisCrossfadeState.panel.height = SYNOPSIS_PANEL_HEIGHT;
    synopsisCrossfadeState.panel.image = (void *)(synopsisCrossfadeState.imageAddress + SYNOPSIS_PANEL_OFFSET);
    synopsisCrossfadeState.panel.qwc = SYNOPSIS_PANEL_PIXELS * 4 / 16;
    /* Opaque alpha for the overlay panel. */
    pixel = (Rgba8 *)synopsisCrossfadeState.panel.image;
    for (i = 0; i < SYNOPSIS_PANEL_PIXELS; i++) {
        pixel->a = MOVIE_ICON_RGB;
        pixel++;
    }
    workBuffer = base + SYNOPSIS_BLEND_PIXELS;
    xglGetLanguageCode(D_00551124 + 4);
    context.pixels = (Rgba8 *)SYNOPSIS_PNG_PIXELS_ADDRESS;
    context.source = base;
    xglCdReadFile(D_00551124, base, 0, CD_NOTIFY_DUMMY);
    pngContextInit(&context, workBuffer);
    pngContextReadInfo(&context);
    /* Blend the decoded overlay into the background (weights out of 0x80). */
    src = context.pixels;
    dst = (Rgba8 *)(synopsisCrossfadeState.imageAddress + SYNOPSIS_BLEND_OFFSET);
    for (count = 0; count < SYNOPSIS_BLEND_PIXELS; count++) {
        if (src->a != 0) {
            weight = (src->a + 1) >> 1;
            inverse = 0x80 - weight;
            dst->r = (dst->r * inverse + src->r * weight) >> 7;
            dst->g = (dst->g * inverse + src->g * weight) >> 7;
            dst->b = (dst->b * inverse + src->b * weight) >> 7;
        }
        src++;
        dst++;
    }
    /* D_004ADF54 points 4 bytes into the path string (past its directory prefix); the read takes the whole path. */
    xglGetLanguageCode(D_004ADF54);
    xglCdReadFile(&D_004ADF54[-4], base, 0, CD_NOTIFY_DUMMY);
    captionTableRelocate(base, 0);
    synopsisCrossfadeState.outTextAddress = (int)(base + SYNOPSIS_TEXT_OFFSET);
    *(SynopsisText *)synopsisCrossfadeState.outTextAddress = *((SynopsisText **)base)[0];
    synopsisCrossfadeState.inTextAddress = synopsisCrossfadeState.outTextAddress - 0x100;
    *(SynopsisText *)synopsisCrossfadeState.inTextAddress = *((SynopsisText **)base)[1];
    return index;
}

/* A text/label pair of the synopsis table. */
typedef struct SynopsisLine {
    char *text;
    char *label;
} SynopsisLine;

/* The table starts with string pointers (indexed by SYNOPSIS_STRING_*); from +0x18 it is read as one text/label
 * pair per row. Rows start at 1, so the pairs read as rows follow the header strings. */
typedef union SynopsisTable {
    char *strings[8];
    struct {
        char *unmodeled_00[6];
        SynopsisLine lines[2]; /* indexed by the row synopsisLoad returns; more follow */
    };
} SynopsisTable;

#define SYNOPSIS_STRING_TITLE 2
#define SYNOPSIS_STRING_TEXT_PREFIX 3
#define SYNOPSIS_STRING_LABEL_PREFIX 4
#define SYNOPSIS_STRING_TEXT_HEADING 5
#define SYNOPSIS_STRING_LABEL_HEADING 6
#define SYNOPSIS_STRING_LINE_PREFIX 7

/*
 * Shows the synopsis text/label pair of the selected table row for two frames
 * (the table at SYNOPSIS_TABLE_ADDRESS is loaded by func_001B4B88 when the synopsis menu
 * flag gGameBootMode is set).
 */
void synopsisShow(void)
{
    unsigned short menuFlag;
    SynopsisTable *table;
    char *text;
    char *label;
    int mode;
    int result;
    int row;
    int frame;

    table = (SynopsisTable *)SYNOPSIS_TABLE_ADDRESS;
    /* Read twice, as in the original: mode is range-checked, menuFlag is refreshed after func_001B4B88 below. */
    mode = gGameBootMode;
    menuFlag = gGameBootMode;
    synopsisCrossfadeState.imageAddress = 0;
    if (mode >= 2) {
        return;
    }
    if (mode < 0) {
        return;
    }
    if (gXglMcAgedEntries.savedState.saveStateIndex >= 0) {
        if (gXglMcAgedEntries.savedState.saveStateIndex < 0xF0) {
            result = func_001B4B88(0x11);
        } else {
            result = func_001B4B88(0x12);
        }
        menuFlag = gGameBootMode;
        if (result == 1) {
            return;
        }
    }
    if (menuFlag == 0) {
        return;
    }
    xglRenderClearDepth();
    row = synopsisLoad(SYNOPSIS_TABLE_ADDRESS);
    if (row < 0) {
        return;
    }
    xglSleep();
    text = ((SynopsisTable *)SYNOPSIS_TABLE_ADDRESS)->lines[row].text;
    label = ((SynopsisTable *)SYNOPSIS_TABLE_ADDRESS)->lines[row].label;
    for (frame = 0; frame < 2; frame++) {
        DrawImage((u8 *)synopsisCrossfadeState.imageAddress);
        moviePrintLabelValue((char *)synopsisCrossfadeState.outTextAddress, 0);
        if (*text != '-') {
            moviePrintStatusRows(table->strings[SYNOPSIS_STRING_TEXT_PREFIX], table->strings[SYNOPSIS_STRING_TEXT_HEADING]);
            moviePrintLabelValue(table->strings[SYNOPSIS_STRING_LINE_PREFIX], text);
            if (*label != '-') {
                moviePrintStatusRows(table->strings[SYNOPSIS_STRING_LABEL_PREFIX], table->strings[SYNOPSIS_STRING_LABEL_HEADING]);
                moviePrintLabelValue(table->strings[SYNOPSIS_STRING_LINE_PREFIX], label);
            }
        } else {
            moviePrintStatusRows(table->strings[SYNOPSIS_STRING_TEXT_PREFIX], label);
            moviePrintLabelValue(table->strings[SYNOPSIS_STRING_LINE_PREFIX], text + 1);
        }
        xglSleep();
    }
}


int GameSynopsisCrossfadeWait(void)
{
    char labelBuffer[256];
    int alpha;

    alpha = 0;
    if (synopsisCrossfadeState.imageAddress == 0) {
        return 0;
    }
    synopsisCrossfadeState.imageAddress = 0;
    seVoiceStartDefault(4);
    for (;;) {
        GameSynopsisDrawPanel(&synopsisCrossfadeState.panel, 512 - synopsisCrossfadeState.panel.width, 448 - synopsisCrossfadeState.panel.height, 128);
        alpha += 4;
        if (alpha > 128) {
            alpha = 128;
        }
        sprintf(labelBuffer, "$alpha0,1,0,1,0,%d;", 128 - alpha);
        moviePrintLabelValue(labelBuffer, (char *)synopsisCrossfadeState.outTextAddress);
        sprintf(labelBuffer, "$alpha0,1,0,1,0,%d;", alpha);
        moviePrintLabelValue(labelBuffer, (char *)synopsisCrossfadeState.inTextAddress);
        if ((PadData[0].heldAndPressed & PAD_SOFT_RESET) == PAD_SOFT_RESET) {
            sefFlagSetBit26();
            return 1;
        }
        if ((PadData[0].pressed & (PAD_CIRCLE | PAD_CROSS)) == 0) {
            xglSleep();
        } else {
            break;
        }
    }
    seVoiceStartDefault(2);
    GameSynopsisDrawPanel(&synopsisCrossfadeState.panel, 512 - synopsisCrossfadeState.panel.width, 448 - synopsisCrossfadeState.panel.height, 128);
    xglSleep();
    GameSynopsisDrawPanel(&synopsisCrossfadeState.panel, 512 - synopsisCrossfadeState.panel.width, 448 - synopsisCrossfadeState.panel.height, 128);
    xglSleep();
    return 0;
}

/*
 * Synopsis text viewer: draws the synopsis panel and the selected text/label
 * pair of the table at arg (or of a freshly allocated table when arg is NULL)
 * until PAD_SOFT_RESET, CIRCLE or CROSS is pressed.
 * moviePrintStatusRows/moviePrintLabelValue are called through their file-scope
 * declarations (a block-scope redeclaration drops their nothrow note and the branch-likely).
 */
void synopsisViewer(void *arg)
{
    SynopsisTable *table;
    char **strings;
    char *text;
    char *label;
    int row;

    xglRenderClearDepth();
    if (arg != 0) {
        table = (SynopsisTable *)arg;
    } else {
        table = (SynopsisTable *)poolBlockAlloc(INTERMISSION_FILE_OFFSET);
        seVoiceStartDefault(4);
    }
    row = synopsisLoad((int)table);
    strings = table->strings;
    /* The row's pair is read through the string array (words 6 + row * 2 and the next one); the lines[row] spelling
     * that synopsisShow uses changes this function's code. */
    while (1) {
        text = strings[6 + row * 2];
        label = strings[7 + row * 2];
        DrawImage((u8 *)synopsisCrossfadeState.imageAddress);
        if (arg != 0) {
            moviePrintLabelValue(strings[CAPTION_MODE_MONO], 0);
        } else {
            moviePrintLabelValue(strings[SYNOPSIS_STRING_TITLE], 0);
        }
        if (*text != '-') {
            moviePrintStatusRows(strings[SYNOPSIS_STRING_TEXT_PREFIX], strings[SYNOPSIS_STRING_TEXT_HEADING]);
            moviePrintLabelValue(strings[SYNOPSIS_STRING_LINE_PREFIX], text);
            if (*label != '-') {
                moviePrintStatusRows(strings[SYNOPSIS_STRING_LABEL_PREFIX], strings[SYNOPSIS_STRING_LABEL_HEADING]);
                moviePrintLabelValue(strings[SYNOPSIS_STRING_LINE_PREFIX], label);
            }
        } else {
            moviePrintStatusRows(strings[SYNOPSIS_STRING_TEXT_PREFIX], label);
            moviePrintLabelValue(strings[SYNOPSIS_STRING_LINE_PREFIX], text + 1);
        }
        if ((PadData[0].heldAndPressed & PAD_SOFT_RESET) == PAD_SOFT_RESET) {
            sefFlagSetBit26();
            break;
        }
        if ((PadData[0].pressed & (PAD_CIRCLE | PAD_CROSS)) != 0) {
            seVoiceStartDefault(2);
            break;
        }
        xglSleep();
    }
    xglSleep();
    synopsisCrossfadeState.imageAddress = 0;
    if (arg == 0) {
        poolBlockFree(table);
    }
}

u8 pauseBackdropPacket[128] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x07, 0x00, 0x00, 0x51, 0x01, 0x80, 0x00, 0x00, 0x00, 0x40, 0x23, 0x60,
    0xEE, 0x1E, 0x55, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0x01,
    0x00, 0x00, 0xFF, 0x01, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0x10, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x47, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x44, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00,
    0xF8, 0x6F, 0x00, 0x00, 0xF7, 0x71, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40,
    0x00, 0x00, 0x00, 0x00, 0xF8, 0x8F, 0x00, 0x00, 0xF7, 0x8D, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00
};

u32 D_004AD830[44] = {
    0x00000000, 0x00000000, 0x00000000, 0x5100000A,
    0x00008001, 0x90AB4000, 0x3531E6EE, 0x00000005,
    0x00000000, 0x00000000, 0x0000003F, 0x00000000,
    0x0003000D, 0x00000000, 0x00000047, 0x00000000,
    0x64021800, 0x00000006, 0x00000006, 0x00000000,
    0x00000044, 0x00000080, 0x00000042, 0x00000000,
    0x00000080, 0x00000080, 0x00000080, 0x00000080,
    0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00006FF8, 0x000071F7, 0x00100000, 0x00000000,
    0x00002000, 0x00000500, 0x00000000, 0x00000000,
    0x00008FF8, 0x00008DF7, 0x00100000, 0x00000000
};

u8 D_004AD8E0[112] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x06, 0x00, 0x00, 0x51, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10,
    0x0E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x18, 0x08, 0x00, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x51, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x50, 0x00, 0x00, 0x00,
    0x52, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x53, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00
};

u8 D_004AD950[192] = {
    0x0B, 0x00, 0x00, 0x60, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x0B, 0x00, 0x00, 0x51, 0x01, 0x80, 0x00, 0x00, 0x00, 0x40, 0x03, 0xA0,
    0x1E, 0x55, 0x1E, 0x55, 0x55, 0x00, 0x00, 0x00, 0x01, 0x20, 0x03, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x47, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xF8, 0x6F, 0x00, 0x00, 0x67, 0x75, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF8, 0x8F, 0x00, 0x00,
    0x67, 0x89, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x47, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF8, 0x6F, 0x00, 0x00,
    0xF7, 0x71, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xF8, 0x8F, 0x00, 0x00, 0x67, 0x75, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xF8, 0x6F, 0x00, 0x00, 0x67, 0x89, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF8, 0x8F, 0x00, 0x00,
    0xF7, 0x8D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

u8 D_004ADA10[112] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x06, 0x00, 0x00, 0x51, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10,
    0x0E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x08, 0x00, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x51, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00,
    0x52, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x53, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00
};

u8 D_004ADA80[48] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x02, 0x00, 0x00, 0x51, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10,
    0x0E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

u8 D_004ADAB0[96] = {
    0x05, 0x00, 0x00, 0x60, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x05, 0x00, 0x00, 0x51, 0x01, 0x80, 0x00, 0x00, 0x00, 0x40, 0x03, 0x40,
    0x1E, 0x55, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x47, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xF8, 0x6F, 0x00, 0x00, 0xF7, 0x71, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF8, 0x8F, 0x00, 0x00,
    0xF7, 0x8D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

GifQword D_004ADB10[5] = {
    { 0x00000000, 0x00000000, 0x00000000, 0x50000004 },
    { 0x00008003, 0x10000000, 0x0000000E, 0x00000000 },
    { 0x00031001, 0x00000000, 0x00000047, 0x00000000 },
    { 0x00000000, 0x00000000, 0x00000006, 0x00000000 },
    { 0x00000060, 0x00000000, 0x00000014, 0x00000000 }
};

GifQword D_004ADB60[8] = {
    { 0x00000000, 0x00000000, 0x00000000, 0x50000007 },
    { 0x00008001, 0x608B4000, 0x005353EE, 0x00000000 },
    { 0x00000000, 0x00000000, 0x0000003F, 0x00000000 },
    { 0x00000000, 0x00000000, 0x0000004C, 0x00000000 },
    { 0x00000000, 0x00000000, 0x00000000, 0x00000000 },
    { 0x00006FF8, 0x000071F7, 0x00000000, 0x00000000 },
    { 0x00002000, 0x00001C00, 0x00000000, 0x00000000 },
    { 0x00008FF8, 0x00008DF7, 0x00000000, 0x00000000 }
};

GifQword D_004ADBE0[4] = {
    { 0x00000000, 0x00000000, 0x00000000, 0x50000003 },
    { 0x00008002, 0x10000000, 0x0000000E, 0x00000000 },
    { 0x00000000, 0x00000000, 0x0000003F, 0x00000000 },
    { 0x00000000, 0x00000000, 0x0000004C, 0x00000000 }
};

ImageBitbltPacket movieImageBitbltPacket = {
    { 0x0, 0x5100000500000000ULL, 0x1000000000000004ULL, 0xEULL, 0x0, 0x50ULL, 0x0, 0x51ULL, 0x000001C000000200ULL, 0x52ULL, 0x0, 0x53ULL }
};

ImageSyncPacket movieImageSyncPacket = {
    { 0x0, 0x5100000100000000ULL, 0x0800000000007000ULL, 0x0 }
};

ImageFlushPacket movieImageFlushPacket = {
    { 0x0, 0x5100000200000000ULL, 0x1000000000008001ULL, 0xEULL, 0x0, 0x3FULL }
};

GameSynopsisPanelHeader gameSynopsisPanelHeaderPacket = {
    {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0x00, 0x00, 0x51,
        0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x0E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x38, 0x08, 0x00, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x51, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    },
    0x0,
    {
        0x52, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x53, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    },
    28672,
    { 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }
};

GameSynopsisPanelRect gameSynopsisPanelRectPacket = {
    {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0A, 0x00, 0x00, 0x51,
        0x01, 0x80, 0x00, 0x00, 0x00, 0x40, 0xAB, 0x90, 0xEE, 0xEE, 0x31, 0x35, 0x05, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x47, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x38, 0x02, 0x64, 0x06, 0x00, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x44, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x80, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00
    },
    128,
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },
    28664,
    29175,
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },
    8192,
    3584,
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },
    36856,
    36343,
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }
};

BackdropPacket movieBackdropPacket = {
    { 0x0, 0x5000000900000000ULL, 0x80AB400000008001ULL, 0x53531E6EULL, 0x30000ULL, 0x47ULL, 0x0, 0x6ULL, 0x0, 0x42ULL, 0x0000008000000080ULL, 0x0000008000000080ULL, 0x0, 0x0, 0x000071F800006FF8ULL, 0x0, 0x00001C0000002000ULL, 0x0, 0x00008DF800008FF8ULL, 0x0 }
};

/* The disc change texture path; movieCdReadBuffer is its "xx\\..." part (+4), where the language code goes. */
u8 D_004ADE90[] = "mnu\\xx\\discchg.txd";

/* The game over picture path; D_004ADEAC is its "xx\\..." part (+4). */
u8 D_004ADEA8[] = "mnu\\xx\\gameov1.jpg";

u64 D_004ADEC0[12] = {
    0x0, 0x5000000500000000ULL,
    0x4023400000008001ULL, 0x551EULL,
    0x0, 0x42ULL,
    0x0000008000000080ULL, 0x0000008000000080ULL,
    0x000071F800006FF8ULL, 0x0,
    0x00008DF800008FF8ULL, 0x0
};

u8 D_004ADF20[16] = "mnu\\intm\\00.jpg\000";

u8 D_004ADF30[8] = {
    0x01, 0x02, 0x43, 0x53, 0x46, 0x56, 0x07, 0x07
};

u8 D_004ADF38[] = "mnu\\syno\\000.jpg";

/* The synopsis text path; D_004ADF54 is its "xx\\..." part (+4). */
u8 D_004ADF50[32] = "mnu\\xx\\synopsis.txd";

char *D_00551114 = (char *) (D_0053F600 + 0x18);
u8 *gameMovieSuffix = (u8 *) (D_0053F648 + 0x58);
/* An empty pointer slot after the suffix; nothing reads it. */
char *D_0055111C = 0;
char *D_00551124 = (char *) D_0053F8C0;

/* .bss/.sbss, autobss: the uninitialized data of this file, in address order. */
static CaptionTextPointer captionTextBegin;
static CaptionTextPointer captionTextCursor;
static CaptionPlayState captionPlayMode;
static GameSynopsisWaitState synopsisCrossfadeState;
