#include "common.h"
#include "main/ee_stdarg.h"

typedef int s32;

typedef float f32;

#include "gs.h"

/* Glyph stroke tables of the debug text (scaffold data, names by address until evidence names them). */
extern u8 *gDebugGlyphDigits[];
extern u8 *gDebugGlyphUpper[];
extern u8 *gDebugGlyphLower[];
extern u8 gDebugGlyphUnderscore[];
extern u8 gDebugGlyphPeriod[];
extern u8 gDebugGlyphSlash[];
extern u8 gDebugGlyphParenOpen[];
extern u8 gDebugGlyphParenClose[];
extern u16 gRenderDepthBase[];
extern u64 (*xglDirectQueueBuffer)[2];
extern int xglDirectQueueCount;

/* kept: the one-member views keep the int count and the buffer pointer in their own alias sets. */
typedef struct DirectQueueBufferView {
    u64 (*records)[2];
} DirectQueueBufferView;

typedef struct DirectQueueCountView {
    int count;
} DirectQueueCountView;

#define DEBUG_GLYPH_STROKE_BREAK 0xFE
#define DEBUG_GLYPH_END 0xFF

#define QUEUE_COUNT (((DirectQueueCountView *) &xglDirectQueueCount)->count)

/* The next free A+D record of the direct queue, as two words. */
static inline u64 *queueBegin(void) {
    return ((DirectQueueBufferView *) &xglDirectQueueBuffer)->records[QUEUE_COUNT];
}

/* Adds the quadwords written between packetStart and cursor to the queue count. */
static inline void queueCommit(u64 *cursor, u64 *packetStart) {
    QUEUE_COUNT += ((u32) cursor - (u32) packetStart) >> 4;
}

void nmlPacketGsInit(void);
void xglDirectQueueSubmitRef(void);
void xglDirectQueueDefer(int sendFlag, int key);

/* Draws one glyph of the debug text at (penX, penY) as one GS packet in the direct queue: submitted now when
 * flushNow is set, deferred otherwise. Returns the advance: the glyph's first byte, 7 for a space, 0 for a
 * character without a glyph. */
u8 debugDrawChar(u8 character, int penX, int penY, float scale, u32 color, u32 z, int flushNow) {
    u8 advance = 0;
    u8 *glyph = 0;
    int charCode = character;

    if (charCode >= 48 && charCode < 58) {
        glyph = gDebugGlyphDigits[charCode];
    } else if (charCode >= 65 && charCode < 91) {
        glyph = gDebugGlyphUpper[charCode];
    } else if (charCode >= 97 && charCode < 123) {
        glyph = gDebugGlyphLower[charCode];
    } else if (charCode == 46) {
        glyph = gDebugGlyphPeriod;
    } else if (charCode == 47) {
        glyph = gDebugGlyphSlash;
    } else if (charCode == 95) {
        glyph = gDebugGlyphUnderscore;
    } else if (charCode == 40) {
        glyph = gDebugGlyphParenOpen;
    } else if (charCode == 41) {
        glyph = gDebugGlyphParenClose;
    } else if (charCode == 32) {
        return 7;
    }
    if (glyph == 0) {
        return advance;
    }
    advance = *glyph++;

    if (flushNow != 0) {
        u64 *cursor;

        nmlPacketGsInit();
        cursor = queueBegin();
        {
            u64 *packetStart = cursor;
            cursor[0] = 0x50000;
            cursor[1] = 0x47;
            cursor += 2;
            GS_PUT(cursor, GS_ZBUF_1, GS_SET_ZBUF(gRenderDepthBase[0], 1, 0));
            GS_PUT(cursor, GS_RGBAQ,
                   GS_SET_RGBAQ(color & 0xFF, (color >> 8) & 0xFF, (color >> 16) & 0xFF, color >> 24,
                                0x3F800000));
            GS_PUT(cursor, GS_PRIM, 2);
            while (*glyph != DEBUG_GLYPH_END) {
                if (*glyph == DEBUG_GLYPH_STROKE_BREAK) {
                    GS_PUT(cursor, GS_PRIM, 2);
                } else {
                    GS_PUT(cursor, GS_XYZF2,
                           GS_SET_XYZ((penX + (int) (scale * (float) glyph[0]) + 0x700) << 4,
                                      (penY + (int) (scale * (float) glyph[1]) + 0x720) << 4, z));
                }
                glyph += 2;
            }
            queueCommit(cursor, packetStart);
        }
        xglDirectQueueSubmitRef();
    } else {
        u64 *cursor;

        nmlPacketGsInit();
        cursor = queueBegin();
        {
            u64 *packetStart = cursor;
            cursor[0] = 0x50000;
            cursor[1] = 0x47;
            cursor += 2;
            GS_PUT(cursor, GS_ZBUF_1, GS_SET_ZBUF(gRenderDepthBase[0], 1, 0));
            GS_PUT(cursor, GS_RGBAQ,
                   GS_SET_RGBAQ(color & 0xFF, (color >> 8) & 0xFF, (color >> 16) & 0xFF, color >> 24,
                                0x3F800000));
            GS_PUT(cursor, GS_PRIM, 2);
            while (*glyph != DEBUG_GLYPH_END) {
                if (*glyph == DEBUG_GLYPH_STROKE_BREAK) {
                    GS_PUT(cursor, GS_PRIM, 2);
                } else {
                    GS_PUT(cursor, GS_XYZF2,
                           GS_SET_XYZ((penX + (int) (scale * (float) glyph[0]) + 0x700) << 4,
                                      (penY + (int) (scale * (float) glyph[1]) + 0x720) << 4, z));
                }
                glyph += 2;
            }
            queueCommit(cursor, packetStart);
        }
        xglDirectQueueDefer(0, 10);
    }
    return advance;
}

unsigned int strlen(const char *text);
u8 debugDrawChar(u8 ch, int x, int y, float scale, u32 color, u32 z, int flush);

/* Draws text from x: each character goes to debugDrawChar at x plus the width so far times weight;
 * returns the total width. strlen (the length of text) is called again on every pass. */
s32 func_0019D3F8(const char *text, s32 x, s32 y, f32 weight, s32 kind, s32 count, s32 mode)
{
    unsigned int i;
    s32 width;

    width = 0;
    for (i = 0; i < strlen(text); i++) {
        width += debugDrawChar(text[i], (f32) x + width * weight, y, weight, kind, count, mode);
    }
    return width;
}

/* func_0019D3F8 with a shadow: the text is drawn first at x + 1, y + 1 in kind 0, then at x, y in kind;
 * returns the width of the second pass. */
s32 func_0019D4E8(const char *text, s32 x, s32 y, f32 weight, s32 kind, s32 count, s32 mode)
{
    unsigned int i;
    s32 width;

    width = 0;
    for (i = 0; i < strlen(text); i++) {
        width += debugDrawChar(text[i], (f32) (x + 1) + width * weight, y + 1, weight, 0, count, mode);
    }
    width = 0;
    for (i = 0; i < strlen(text); i++) {
        width += debugDrawChar(text[i], (f32) x + width * weight, y, weight, kind, count, mode);
    }
    return width;
}

extern s32 D_00551230;
extern f32 D_00551234;
extern s32 D_00551238;

void setKindWeightCount(s32 kind, s32 count, f32 weight) {
    D_00551230 = kind;
    D_00551234 = weight;
    D_00551238 = count;
}

int vsprintf(char *destination, const char *format, va_list formatArgs);

#define DEBUG_TEXT_BUFFER_SIZE 0x200

/* printf-style front end of func_0019D3F8: formats into a local buffer and draws it at x, y with the
 * kind, weight and count setKindWeightCount stored (mode 1). */
void func_0019D660(s32 x, s32 y, const char *format, ...)
{
    char text[DEBUG_TEXT_BUFFER_SIZE];
    va_list formatArgs;

    va_start(formatArgs, format);
    vsprintf(text, format, formatArgs);
    func_0019D3F8(text, x, y, D_00551234, D_00551230, D_00551238, 1);
}
