/*
 * OV02 original TU 63: 0x00a9acf0..0x00a9ba10 (14 functions)
 */
#include "common.h"
#include "shared.h"
#include "quadword.h"
#include "ov02/tu063.h"
#include "main/assert_fail.h"
#include "main/xgl_font_codes.h"

typedef signed char s8;
typedef int s32;
typedef float f32;
typedef unsigned char u8;
typedef unsigned int u32;
struct XglCamera *xglStudioGetCamera2(s32);

/* The part of the camera record xglCameraGetDefaultScale reads: the float at +0x5F4 (XglCamera.defaultScale in include/main/xgl_2.h). */
typedef struct CameraTail {
    unsigned char unmodeled_000[0x5F4];
    f32 defaultScale;                    /* +0x5F4 */
} CameraTail;

f32 xglCameraGetDefaultScale(void) {
    return ((CameraTail *) xglStudioGetCamera2(0))->defaultScale;
}

extern char gTextBuildBuffer[];
char *strcpy(char *destination, const char *source);

/* Builds gTextBuildBuffer: font control codes for the color and the scale (xgl_font_codes.h; 1.0 is 0x80 for a color
 * component and 16 for the scale), then text.
 * Codegen: indexed stores (out[n] = ...) with a separate buffer local differ by 57 words; the running cursor (*out++)
 * with the global returned directly matches the original.
 */
char *textBuildColored(const char *text, f32 red, f32 green, f32 blue, f32 scale) {
    char *out = gTextBuildBuffer;

    *out++ = FONT_OP_COLOR;
    *out++ = (u32) (red * 128.0f);
    *out++ = (u32) (green * 128.0f);
    *out++ = (u32) (blue * 128.0f);
    *out++ = FONT_OP_STYLE;
    *out++ = FONT_STYLE_PROPORTIONAL | FONT_STYLE_WIDE_ASCII;
    *out++ = FONT_OP_EFFECT_MODE;
    *out++ = 3;
    *out++ = FONT_OP_EFFECT_PARAMS;
    *out++ = 1;
    *out++ = 1;
    *out++ = 0;
    *out++ = 0;
    *out++ = 0;
    *out++ = FONT_OP_SCALE;
    *out++ = (s32) (scale * 16.0f);
    *out = (s32) (scale * 16.0f);
    strcpy(out + 1, text);
    return gTextBuildBuffer;
}

extern unsigned char D_00AB91D0[];
s32 sprintf();
/* K&R form for these callers; src/main/tu058.c declares the prototype. */
char *strncpy();
/* The main/runtime.h form; that header is not included: its sprintf conflicts with the one above. */
unsigned int strlen(const char *text);

s32 formatCopyName(s32 nameBuffer, s32 nameBufferSize) {
    s32 formattedName[0x80];

    sprintf(&formattedName[0], D_00AB91D0);
    strncpy(nameBuffer, &formattedName[0], nameBufferSize);
    return nameBuffer;
}

extern const char gPathCopyAssertMessage[];
extern const char gPathCopyAssertFile[];
s8 *func_0030EF48(const s8 *, s32);

/* Copies the directory part of the path src (everything before its last '\\' or '/') into dst. */
s8 *pathDirectoryCopy(s8 *dirBuffer, s32 dirBufferSize, const s8 *pathSource) {
    s32 dirLength;
    s32 maxLength;
    s8 *lastBackslash;
    s8 *lastSlash;
    s8 *lastSeparator;

    lastBackslash = func_0030EF48(pathSource, 0x5C);
    lastSlash = func_0030EF48(pathSource, 0x2F);
    lastSeparator = lastBackslash;
    if (lastBackslash < lastSlash) {
        lastSeparator = lastSlash;
    }
    if (dirBufferSize <= 0) {
        assertFailed(gPathCopyAssertMessage, gPathCopyAssertFile, 0xA4);
    }
    *dirBuffer = 0;
    if (lastSeparator != 0) {
        dirLength = lastSeparator - pathSource;
        maxLength = dirBufferSize - 1;
        strncpy(dirBuffer, pathSource, (maxLength >= dirLength) ? dirLength : maxLength);
    } else {
        strncpy(dirBuffer, pathSource, dirBufferSize);
    }
    return dirBuffer;
}

/* Copies the file name part of the path src (everything after its last '\\' or '/') into dst. */
s8 *pathFileNameCopy(s8 *nameBuffer, s32 nameBufferSize, const s8 *pathSource) {
    s8 *lastBackslash;
    s8 *lastSlash;
    s8 *lastSeparator;

    lastBackslash = func_0030EF48(pathSource, 0x5C);
    lastSlash = func_0030EF48(pathSource, 0x2F);
    lastSeparator = lastBackslash;
    if (lastBackslash < lastSlash) {
        lastSeparator = lastSlash;
    }
    if (nameBufferSize <= 0) {
        assertFailed(gPathCopyAssertMessage, gPathCopyAssertFile, 0xBA);
    }
    *nameBuffer = 0;
    if (lastSeparator != 0) {
        strncpy(nameBuffer, lastSeparator + 1, nameBufferSize);
    } else {
        strncpy(nameBuffer, pathSource, nameBufferSize);
    }
    return nameBuffer;
}

/* Builds a file name in dst (size max): stem up to its '.', followed by ext. */
s8 *pathSetExtension(s8 *dst, s32 max, const s8 *stem, const s8 *ext) {
    s32 i;

    i = 0;
    while (*stem != 0 && i < max - 1 && *stem != '.') {
        dst[i++] = *stem++;
    }
    while (*ext != 0 && i < max - 1) {
        dst[i++] = *ext++;
    }
    dst[i] = 0;
    return dst;
}

/* Copies at most count bytes of src into dst and lowercases its ASCII capitals. The two-sided range test was
 * compiled as separate comparisons first (4 rows); one unsigned compare of c - 'A' against 26 matches. */
s8 *stringCopyLower(s8 *dst, s32 count, const s8 *src) {
    s32 i;
    s32 len;
    u8 c;

    strncpy(dst, src, count);
    len = strlen(dst);
    for (i = 0; i < len; i++) {
        c = dst[i];
        if ((u32)(c - 'A') < 26) {
            dst[i] = c + 0x20;
        }
    }
    return dst;
}

/* Copies at most count bytes of src into dst and uppercases its ASCII lowercase letters. Storing c - 0x20 directly
 * compiled one row off (the byte store was folded to addiu +0xE0); the difference is cleared by the upper temporary. */
s8 *stringCopyUpper(s8 *dst, s32 count, const s8 *src) {
    s32 i;
    s32 len;
    u8 c;
    s32 upper;

    strncpy(dst, src, count);
    len = strlen(dst);
    for (i = 0; i < len; i++) {
        c = dst[i];
        if ((u32)(c - 'a') < 26) {
            upper = c - 0x20;
            dst[i] = upper;
        }
    }
    return dst;
}

s8 *pathCopyWithSeparator(s8 *dst, s32 count, const s8 *src, s8 separator) {
    s32 i;
    s32 len;
    s8 c;

    strncpy(dst, src, count);
    len = strlen(dst);
    for (i = 0; i < len; i++) {
        c = dst[i];
        if (c == '\\' || c == '/') {
            dst[i] = separator;
        }
    }
    return dst;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu063", keysFindSegment);

void *memset(void *s, int c, unsigned int n);

void vectorRowsZero(VectorRows *rows) {
    memset(rows, 0, sizeof(VectorRows));
}

extern const char gVectorRowsKeyAssert[];          /* "pKey && (0 < nKeyNum)" */

void vectorRowsInit(VectorRows *rows, void *keys, s32 keyCount, const Vector4 *initial, f32 scale) {
    vectorRowsZero(rows);
    if (keys == 0 || keyCount <= 0) {
        assertFailed(gVectorRowsKeyAssert, gPathCopyAssertFile, 0x155);
    }
    QuadwordCopy(&rows->current, initial);
    rows->keys = keys;
    rows->keyCount = keyCount;
    rows->scale = scale;
    rows->unk_20 = 1;
    rows->unk_18 = 0;
}

INCLUDE_ASM("asm/nonmatchings/ov02/tu063", func_00A9B5A8);

/* Written by keysFindSegment: the four keys around a time (indices clamped to the table) and the
 * fraction of the way from the second to the third. */
typedef struct KeySegment {
    s32 index[4];
    f32 t;
} KeySegment;

s32 keysFindSegment(const void *keys, s32 stride, s32 keyCount, KeySegment *segment, f32 time);

s32 scalarKeysInterpolate(const ScalarKey *keys, s32 keyCount, f32 *valueOut, f32 time) {
    KeySegment segment;
    f32 t, t2, t3;

    if (keysFindSegment(keys, sizeof(ScalarKey), keyCount, &segment, time) == 0) {
        return 0;
    }
    t = segment.t;
    t2 = t * t;
    t3 = t2 * t;
    /* Every basis row keeps all four coefficients: writing the first as -t3 + 2t2 - t differs in 39 words. */
    *valueOut = 0.5f * ((-1.0f * t3 + 2.0f * t2 - 1.0f * t + 0.0f) * keys[segment.index[0]].value
                      + (3.0f * t3 - 5.0f * t2 + 0.0f * t + 2.0f) * keys[segment.index[1]].value
                      + (-3.0f * t3 + 4.0f * t2 + 1.0f * t + 0.0f) * keys[segment.index[2]].value
                      + (1.0f * t3 - 1.0f * t2 + 0.0f * t + 0.0f) * keys[segment.index[3]].value);
    return 1;
}
