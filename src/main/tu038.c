#include "common.h"
#include "main/ee_stdarg.h"

typedef int s32;

typedef float f32;

#include "gs.h"

/* Glyph stroke data of the debug text: a glyph is its advance, then (x, y) byte pairs; GLYPH_BREAK lifts the pen
 * and DEBUG_GLYPH_END ends it. Glyph names are addresses (the character is in a comment); the pointer tables are indexed by
 * character code minus a base (the compiler folds the base into the table address). */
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
#define GLYPH_BREAK DEBUG_GLYPH_STROKE_BREAK, DEBUG_GLYPH_STROKE_BREAK

#define QUEUE_COUNT (((DirectQueueCountView *) &xglDirectQueueCount)->count)

/* The next free A+D record of the direct queue, as two words. */
static inline u64 *queueBegin(void) {
    return ((DirectQueueBufferView *) &xglDirectQueueBuffer)->records[QUEUE_COUNT];
}

/* Adds the quadwords written between packetStart and cursor to the queue count. */
static inline void queueCommit(u64 *cursor, u64 *packetStart) {
    QUEUE_COUNT += ((u32) cursor - (u32) packetStart) >> 4;
}

/* The digit glyphs '0'..'9' (the first ten entries of the upper-case table). */

/* '0' */
u8 D_004C8418[28] = {
    7,  /* advance */
    1, 2,  1, 6,  2, 7,  4, 7,  5, 6,  5, 2,
    4, 1,  2, 1,  1, 2,  GLYPH_BREAK,  5, 2,  1, 6,
    5, 2,
    DEBUG_GLYPH_END,
};

/* '1' */
u8 D_004C8438[10] = {
    7,  /* advance */
    2, 2,  3, 1,  3, 7,  3, 1,
    DEBUG_GLYPH_END,
};

/* '2' */
u8 D_004C8448[18] = {
    7,  /* advance */
    1, 2,  2, 1,  4, 1,  5, 2,  5, 3,  1, 7,
    5, 7,  1, 7,
    DEBUG_GLYPH_END,
};

/* '3' */
u8 D_004C8460[30] = {
    7,  /* advance */
    1, 2,  2, 1,  4, 1,  5, 2,  5, 3,  4, 4,
    2, 4,  4, 4,  5, 5,  5, 6,  4, 7,  2, 7,
    1, 6,  2, 7,
    DEBUG_GLYPH_END,
};

/* '4' */
u8 D_004C8480[12] = {
    7,  /* advance */
    4, 7,  4, 1,  1, 6,  5, 6,  1, 6,
    DEBUG_GLYPH_END,
};

/* '5' */
u8 D_004C8490[22] = {
    7,  /* advance */
    5, 1,  1, 1,  1, 4,  4, 4,  5, 5,  5, 6,
    4, 7,  2, 7,  1, 6,  2, 7,
    DEBUG_GLYPH_END,
};

/* '6' */
u8 D_004C84A8[24] = {
    7,  /* advance */
    5, 2,  4, 1,  2, 1,  1, 2,  1, 6,  2, 7,
    4, 7,  5, 6,  5, 5,  4, 4,  1, 4,
    DEBUG_GLYPH_END,
};

/* '7' */
u8 D_004C84C0[10] = {
    7,  /* advance */
    1, 1,  5, 1,  2, 7,  5, 1,
    DEBUG_GLYPH_END,
};

/* '8' */
u8 D_004C84D0[36] = {
    7,  /* advance */
    2, 1,  4, 1,  5, 2,  5, 3,  4, 4,  2, 4,
    1, 5,  1, 6,  2, 7,  4, 7,  5, 6,  5, 5,
    4, 4,  2, 4,  1, 3,  2, 3,  2, 1,
    DEBUG_GLYPH_END,
};

/* '9' */
u8 D_004C84F8[24] = {
    7,  /* advance */
    1, 6,  2, 7,  4, 7,  5, 6,  5, 2,  4, 1,
    2, 1,  1, 2,  1, 3,  2, 4,  5, 4,
    DEBUG_GLYPH_END,
};

u8 gDebugGlyphUnderscore[8] = {
    7,  /* advance */
    0, 7,  6, 7,  0, 7,
    DEBUG_GLYPH_END,
};

u8 gDebugGlyphPeriod[12] = {
    7,  /* advance */
    2, 6,  3, 6,  3, 7,  2, 7,  2, 6,
    DEBUG_GLYPH_END,
};

u8 gDebugGlyphSlash[8] = {
    7,  /* advance */
    5, 1,  1, 7,  5, 1,
    DEBUG_GLYPH_END,
};

u8 gDebugGlyphParenOpen[12] = {
    7,  /* advance */
    4, 1,  3, 2,  3, 6,  4, 7,  3, 6,
    DEBUG_GLYPH_END,
};

u8 gDebugGlyphParenClose[12] = {
    7,  /* advance */
    2, 1,  3, 2,  3, 6,  2, 7,  3, 6,
    DEBUG_GLYPH_END,
};

/* 'A' */
u8 D_004C8550[18] = {
    7,  /* advance */
    1, 7,  1, 3,  3, 1,  5, 3,  5, 7,  5, 5,
    1, 5,  5, 5,
    DEBUG_GLYPH_END,
};

/* 'B' */
u8 D_004C8568[26] = {
    7,  /* advance */
    1, 7,  1, 1,  4, 1,  5, 2,  5, 3,  4, 4,
    1, 4,  4, 4,  5, 5,  5, 6,  4, 7,  1, 7,
    DEBUG_GLYPH_END,
};

/* 'C' */
u8 D_004C8588[20] = {
    7,  /* advance */
    5, 2,  4, 1,  2, 1,  1, 2,  1, 6,  2, 7,
    4, 7,  5, 6,  4, 7,
    DEBUG_GLYPH_END,
};

/* 'D' */
u8 D_004C85A0[18] = {
    7,  /* advance */
    1, 7,  1, 1,  4, 1,  5, 2,  5, 6,  4, 7,
    1, 7,  4, 7,
    DEBUG_GLYPH_END,
};

/* 'E' */
u8 D_004C85B8[20] = {
    7,  /* advance */
    5, 1,  1, 1,  1, 7,  5, 7,  1, 7,  GLYPH_BREAK,
    1, 4,  4, 4,  1, 4,
    DEBUG_GLYPH_END,
};

/* 'F' */
u8 D_004C85D0[14] = {
    7,  /* advance */
    5, 1,  1, 1,  1, 7,  1, 4,  4, 4,  1, 4,
    DEBUG_GLYPH_END,
};

/* 'G' */
u8 D_004C85E0[24] = {
    7,  /* advance */
    5, 2,  4, 1,  2, 1,  1, 2,  1, 6,  2, 7,
    4, 7,  5, 6,  5, 4,  4, 4,  5, 4,
    DEBUG_GLYPH_END,
};

/* 'H' */
u8 D_004C85F8[16] = {
    7,  /* advance */
    1, 1,  1, 7,  1, 4,  5, 4,  5, 1,  5, 7,
    5, 1,
    DEBUG_GLYPH_END,
};

/* 'I' */
u8 D_004C8608[16] = {
    7,  /* advance */
    2, 1,  4, 1,  3, 1,  3, 7,  4, 7,  2, 7,
    4, 7,
    DEBUG_GLYPH_END,
};

/* 'J' */
u8 D_004C8618[16] = {
    7,  /* advance */
    3, 1,  5, 1,  4, 1,  4, 6,  3, 7,  2, 7,
    1, 6,
    DEBUG_GLYPH_END,
};

/* 'K' */
u8 D_004C8628[18] = {
    7,  /* advance */
    1, 1,  1, 7,  1, 4,  2, 4,  5, 1,  2, 4,
    5, 7,  2, 4,
    DEBUG_GLYPH_END,
};

/* 'L' */
u8 D_004C8640[10] = {
    7,  /* advance */
    1, 1,  1, 7,  5, 7,  1, 7,
    DEBUG_GLYPH_END,
};

/* 'M' */
u8 D_004C8650[14] = {
    7,  /* advance */
    1, 7,  1, 1,  3, 7,  5, 1,  5, 7,  5, 1,
    DEBUG_GLYPH_END,
};

/* 'N' */
u8 D_004C8660[12] = {
    7,  /* advance */
    1, 7,  1, 1,  5, 7,  5, 1,  5, 7,
    DEBUG_GLYPH_END,
};

/* 'O' */
u8 D_004C8670[20] = {
    7,  /* advance */
    1, 2,  1, 6,  2, 7,  4, 7,  5, 6,  5, 2,
    4, 1,  2, 1,  1, 2,
    DEBUG_GLYPH_END,
};

/* 'P' */
u8 D_004C8688[18] = {
    7,  /* advance */
    1, 7,  1, 1,  4, 1,  5, 2,  5, 3,  4, 4,
    1, 4,  4, 4,
    DEBUG_GLYPH_END,
};

/* 'Q' */
u8 D_004C86A0[28] = {
    7,  /* advance */
    1, 2,  1, 6,  2, 7,  4, 7,  5, 6,  5, 2,
    4, 1,  2, 1,  1, 2,  GLYPH_BREAK,  3, 5,  5, 7,
    3, 5,
    DEBUG_GLYPH_END,
};

/* 'R' */
u8 D_004C86C0[26] = {
    7,  /* advance */
    1, 7,  1, 1,  4, 1,  5, 2,  5, 3,  4, 4,
    1, 4,  4, 4,  GLYPH_BREAK,  2, 4,  5, 7,  2, 4,
    DEBUG_GLYPH_END,
};

/* 'S' */
u8 D_004C86E0[28] = {
    7,  /* advance */
    5, 2,  4, 1,  2, 1,  1, 2,  1, 3,  2, 4,
    4, 4,  5, 5,  5, 6,  4, 7,  2, 7,  1, 6,
    2, 7,
    DEBUG_GLYPH_END,
};

/* 'T' */
u8 D_004C8700[12] = {
    7,  /* advance */
    1, 1,  5, 1,  3, 1,  3, 7,  3, 1,
    DEBUG_GLYPH_END,
};

/* 'U' */
u8 D_004C8710[16] = {
    7,  /* advance */
    1, 1,  1, 6,  2, 7,  4, 7,  5, 6,  5, 1,
    5, 6,
    DEBUG_GLYPH_END,
};

/* 'V' */
u8 D_004C8720[10] = {
    7,  /* advance */
    1, 1,  3, 7,  5, 1,  3, 7,
    DEBUG_GLYPH_END,
};

/* 'W' */
u8 D_004C8730[14] = {
    7,  /* advance */
    1, 1,  2, 7,  3, 1,  4, 7,  5, 1,  4, 7,
    DEBUG_GLYPH_END,
};

/* 'X' */
u8 D_004C8740[16] = {
    7,  /* advance */
    1, 1,  5, 7,  1, 1,  GLYPH_BREAK,  1, 7,  5, 1,
    1, 7,
    DEBUG_GLYPH_END,
};

/* 'Y' */
u8 D_004C8750[14] = {
    7,  /* advance */
    1, 1,  3, 4,  3, 7,  3, 4,  5, 1,  3, 4,
    DEBUG_GLYPH_END,
};

typedef struct DebugGlyphUpperZAndTable {
    u8 glyph[16];  /* 'Z', padded to the table's alignment */
    u8 *table[36];  /* indexed by character code minus 48 (digits) or minus 55 (upper case) */
} DebugGlyphUpperZAndTable;

typedef struct DebugGlyphLowerZAndTable {
    u8 glyph[16];  /* 'z', padded to the table's alignment */
    u8 *table[28];  /* indexed by character code minus 97; the last two entries are null */
} DebugGlyphLowerZAndTable;

DebugGlyphUpperZAndTable D_004C8760 = {
    {
        7,  /* advance */
        1, 1,  5, 1,  1, 7,  5, 7,  1, 7,
        DEBUG_GLYPH_END,
    },
    {
        D_004C8418,
        D_004C8438,
        D_004C8448,
        D_004C8460,
        D_004C8480,
        D_004C8490,
        D_004C84A8,
        D_004C84C0,
        D_004C84D0,
        D_004C84F8,
        D_004C8550,
        D_004C8568,
        D_004C8588,
        D_004C85A0,
        D_004C85B8,
        D_004C85D0,
        D_004C85E0,
        D_004C85F8,
        D_004C8608,
        D_004C8618,
        D_004C8628,
        D_004C8640,
        D_004C8650,
        D_004C8660,
        D_004C8670,
        D_004C8688,
        D_004C86A0,
        D_004C86C0,
        D_004C86E0,
        D_004C8700,
        D_004C8710,
        D_004C8720,
        D_004C8730,
        D_004C8740,
        D_004C8750,
        D_004C8760.glyph,
    },
};

/* 'a' */
u8 D_004C8800[20] = {
    7,  /* advance */
    2, 2,  4, 2,  5, 3,  5, 7,  2, 7,  1, 6,
    1, 5,  2, 4,  5, 4,
    DEBUG_GLYPH_END,
};

/* 'b' */
u8 D_004C8818[16] = {
    7,  /* advance */
    1, 1,  1, 7,  4, 7,  5, 6,  5, 5,  4, 4,
    1, 4,
    DEBUG_GLYPH_END,
};

/* 'c' */
u8 D_004C8828[20] = {
    7,  /* advance */
    5, 4,  4, 3,  2, 3,  1, 4,  1, 6,  2, 7,
    4, 7,  5, 6,  4, 7,
    DEBUG_GLYPH_END,
};

/* 'd' */
u8 D_004C8840[16] = {
    7,  /* advance */
    5, 1,  5, 7,  2, 7,  1, 6,  1, 5,  2, 4,
    5, 4,
    DEBUG_GLYPH_END,
};

/* 'e' */
u8 D_004C8850[22] = {
    7,  /* advance */
    1, 5,  5, 5,  5, 4,  4, 3,  2, 3,  1, 4,
    1, 6,  2, 7,  5, 7,  2, 7,
    DEBUG_GLYPH_END,
};

/* 'f' */
u8 D_004C8868[18] = {
    7,  /* advance */
    5, 1,  4, 1,  3, 2,  3, 7,  3, 3,  1, 3,
    5, 3,  4, 3,
    DEBUG_GLYPH_END,
};

/* 'g' */
u8 D_004C8880[22] = {
    7,  /* advance */
    2, 8,  4, 8,  5, 7,  5, 4,  4, 3,  2, 3,
    1, 4,  1, 5,  2, 6,  5, 6,
    DEBUG_GLYPH_END,
};

/* 'h' */
u8 D_004C8898[16] = {
    7,  /* advance */
    1, 0,  1, 7,  1, 3,  4, 3,  5, 4,  5, 7,
    5, 4,
    DEBUG_GLYPH_END,
};

/* 'i' */
u8 D_004C88A8[14] = {
    7,  /* advance */
    3, 7,  3, 4,  3, 7,  GLYPH_BREAK,  3, 2,  3, 1,
    DEBUG_GLYPH_END,
};

/* 'j' */
u8 D_004C88B8[18] = {
    7,  /* advance */
    1, 7,  2, 7,  3, 6,  3, 4,  3, 6,  GLYPH_BREAK,
    3, 2,  3, 1,
    DEBUG_GLYPH_END,
};

/* 'k' */
u8 D_004C88D0[30] = {
    7,  /* advance */
    1, 1,  1, 7,  1, 5,  2, 5,  3, 4,  4, 4,
    5, 3,  4, 4,  GLYPH_BREAK,  2, 5,  3, 6,  4, 6,
    5, 7,  4, 6,
    DEBUG_GLYPH_END,
};

/* 'l' */
u8 D_004C88F0[10] = {
    7,  /* advance */
    3, 1,  3, 6,  4, 7,  3, 6,
    DEBUG_GLYPH_END,
};

/* 'm' */
u8 D_004C8900[26] = {
    7,  /* advance */
    1, 7,  1, 3,  2, 3,  3, 4,  4, 3,  5, 4,
    5, 7,  5, 6,  GLYPH_BREAK,  3, 4,  3, 7,  3, 4,
    DEBUG_GLYPH_END,
};

/* 'n' */
u8 D_004C8920[14] = {
    7,  /* advance */
    1, 7,  1, 3,  4, 3,  5, 4,  5, 7,  5, 4,
    DEBUG_GLYPH_END,
};

/* 'o' */
u8 D_004C8930[20] = {
    7,  /* advance */
    1, 6,  2, 7,  4, 7,  5, 6,  5, 4,  4, 3,
    2, 3,  1, 4,  1, 6,
    DEBUG_GLYPH_END,
};

/* 'p' */
u8 D_004C8948[16] = {
    7,  /* advance */
    1, 8,  1, 3,  4, 3,  5, 4,  5, 5,  4, 6,
    1, 6,
    DEBUG_GLYPH_END,
};

/* 'q' */
u8 D_004C8958[16] = {
    7,  /* advance */
    5, 8,  5, 3,  2, 3,  1, 4,  1, 5,  2, 6,
    5, 6,
    DEBUG_GLYPH_END,
};

/* 'r' */
u8 D_004C8968[14] = {
    7,  /* advance */
    1, 3,  1, 7,  1, 5,  3, 3,  5, 3,  3, 3,
    DEBUG_GLYPH_END,
};

/* 's' */
u8 D_004C8978[20] = {
    7,  /* advance */
    5, 3,  2, 3,  1, 4,  2, 5,  4, 5,  5, 6,
    4, 7,  1, 7,  4, 7,
    DEBUG_GLYPH_END,
};

/* 't' */
u8 D_004C8990[14] = {
    7,  /* advance */
    3, 1,  3, 7,  3, 3,  1, 3,  5, 3,  1, 3,
    DEBUG_GLYPH_END,
};

/* 'u' */
u8 D_004C89A0[14] = {
    7,  /* advance */
    1, 3,  1, 6,  2, 7,  5, 7,  5, 3,  5, 7,
    DEBUG_GLYPH_END,
};

/* 'v' */
u8 D_004C89B0[14] = {
    7,  /* advance */
    1, 3,  1, 5,  3, 7,  5, 5,  5, 3,  5, 5,
    DEBUG_GLYPH_END,
};

/* 'w' */
u8 D_004C89C0[26] = {
    7,  /* advance */
    1, 3,  1, 6,  2, 7,  3, 6,  4, 7,  5, 6,
    5, 3,  5, 4,  GLYPH_BREAK,  3, 3,  3, 6,  3, 3,
    DEBUG_GLYPH_END,
};

/* 'x' */
u8 D_004C89E0[16] = {
    7,  /* advance */
    1, 3,  5, 7,  1, 3,  GLYPH_BREAK,  1, 7,  5, 3,
    1, 7,
    DEBUG_GLYPH_END,
};

/* 'y' */
u8 D_004C89F0[16] = {
    7,  /* advance */
    1, 3,  3, 7,  5, 3,  3, 7,  2, 8,  1, 8,
    2, 8,
    DEBUG_GLYPH_END,
};

DebugGlyphLowerZAndTable D_004C8A00 = {
    {
        7,  /* advance */
        1, 3,  5, 3,  4, 4,  1, 7,  5, 7,  1, 7,
        DEBUG_GLYPH_END,
    },
    {
        D_004C8800,
        D_004C8818,
        D_004C8828,
        D_004C8840,
        D_004C8850,
        D_004C8868,
        D_004C8880,
        D_004C8898,
        D_004C88A8,
        D_004C88B8,
        D_004C88D0,
        D_004C88F0,
        D_004C8900,
        D_004C8920,
        D_004C8930,
        D_004C8948,
        D_004C8958,
        D_004C8968,
        D_004C8978,
        D_004C8990,
        D_004C89A0,
        D_004C89B0,
        D_004C89C0,
        D_004C89E0,
        D_004C89F0,
        D_004C8A00.glyph,
    },
};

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
        glyph = D_004C8760.table[charCode - 48];
    } else if (charCode >= 65 && charCode < 91) {
        glyph = D_004C8760.table[charCode - 55];
    } else if (charCode >= 97 && charCode < 123) {
        glyph = D_004C8A00.table[charCode - 97];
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

/* Debug text colour kind, weight and count set by setKindWeightCount. */
s32 D_00551230 = -1;
f32 D_00551234 = 1.0f;
s32 D_00551238 = 0xFFFFFF;
s32 gPxyLightDirtyFlag = 0;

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
