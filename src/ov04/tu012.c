/*
 * OV04 original TU 12: 0x00a9a9d0..0x00a9c918 (14 functions)
 */
#include "common.h"
#include "ov04/libc.h"
#include "ov04/tu004.h"
#include "ov04/tu020.h"
#include "ov04/tu015.h"
#include "ov04/board.h"
#include "ov04/tu012.h"

typedef short s16;
typedef int s32;
extern s16 ov04LastFoundIndex;
extern s32 D_00AA9088;
extern char *ov04NotFoundFlagPtr;
extern char D_00AA7618[];
extern char D_00AA7648[];
s16 func_00A9AA50(s16, s32);
s32 func_00A9B110(s32, s16, char *text);

void ov04ProcessEntry(s16 searchKey, char *text)
{
    s32 foundIndex;

    foundIndex = (ov04LastFoundIndex = func_00A9AA50(searchKey, D_00AA9088));
    if (foundIndex < 0) {
        *ov04NotFoundFlagPtr = 0;
        return;
    }
    func_00A9B110(D_00AA9088, foundIndex, text);
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu012", func_00A9AA50);

INCLUDE_ASM("asm/nonmatchings/ov04/tu012", func_00A9B110);

INCLUDE_ASM("asm/nonmatchings/ov04/tu012", func_00A9B450);

INCLUDE_ASM("asm/nonmatchings/ov04/tu012", func_00A9B568);

s32 boardCoordAdvance(s16 *group, s16 *row, s16 *column, s16 count)
{
    s16 currentGroup = *group;
    s16 currentRow = *row;
    s16 currentColumn = *column;
    s32 result = 0;
    s32 i;

    for (i = 0; i < count; i++) {
        currentColumn++;
        if (currentColumn >= BOARD_COLUMNS) {
            currentColumn = 0;
            currentRow++;
        }
        if (currentRow >= BOARD_ROWS) {
            currentRow = 0;
            currentGroup++;
        }
        if (currentGroup >= BOARD_CELL_GROUPS) {
            result = 1;
            break;
        }
    }
    *group = currentGroup;
    *row = currentRow;
    *column = currentColumn;
    return result;
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu012", func_00A9BCE8);


void bitStreamWrite(s32 value, s16 bitCount, unsigned char *buffer, s16 *bitOffset)
{
    s16 offset = *bitOffset;
    s32 i;
    s32 bit;

    if (bitCount == 0) {
        return;
    }
    for (i = 0; i < bitCount; i++) {
        bit = (value / (s32)pow(2.0, i)) & 1;
        buffer[offset / 8] |= bit * (s32)pow(2.0, offset % 8);
        offset++;
    }
    *bitOffset = offset;
}

s32 bitStreamRead(s16 bitCount, unsigned char *buffer, s16 *bitOffset)
{
    s16 offset = *bitOffset;
    s32 i;
    s32 result = 0;

    for (i = 0; i < bitCount; i++) {
        result |= ((buffer[offset / 8] / (s32)pow(2.0, offset % 8)) & 1) *
                  (s32)pow(2.0, i);
        offset++;
    }
    *bitOffset = offset;
    return result;
}

/* The byte offset of the character at (column, row) of text wrapped at 20 characters, or of its end. */
s16 textOffsetOfPosition(char *text, s16 column, s16 row)
{
    s16 offset = 0;
    s16 currentColumn = 0;
    s16 currentRow = 0;

    for (;;) {
        if (text[offset] == 0) {
            return offset;
        }
        if (currentColumn == column && currentRow == row) {
            return offset;
        }
        currentColumn++;
        offset += 2;
        if (currentColumn >= 20 && textIsNoLineStartChar(text + offset) == 0) {
            currentRow++;
            currentColumn = 0;
        }
    }
}


void textPositionOfOffset(char *text, s16 *column, s16 *row, s16 byteOffset)
{
    s16 offset = 0;
    s16 currentColumn = 0;
    s16 currentRow = 0;

    while (text[offset] != 0 && offset != byteOffset) {
        currentColumn++;
        offset += 2;
        if (currentColumn >= 20 && textIsNoLineStartChar(text + offset) == 0) {
            currentRow++;
            currentColumn = 0;
        }
    }
    *column = currentColumn;
    *row = currentRow;
}

s32 textHasPosition(char *text, s16 column, s16 row)
{
    s16 currentColumn = 0;
    s16 offset = 0;
    s16 currentRow = 0;

    if (column == 0 && row == 0) {
        return 1;
    }
    for (;;) {
        if (currentColumn == column && currentRow == row) {
            return 1;
        }
        if (text[offset] == 0) {
            return 0;
        }
        currentColumn++;
        offset += 2;
        if (currentColumn >= 20 && textIsNoLineStartChar(text + offset) == 0) {
            currentRow++;
            currentColumn = 0;
        }
    }
}


/* Counts the 2-byte characters of text that may start a line (textIsNoLineStartChar is 0). */
s16 textCountLineStartChars(char *text)
{
    s32 i;
    s16 count = 0;

    for (i = 0; i < strlen(text); i += 2) {
        if (textIsNoLineStartChar(text + i) == 0) {
            count++;
        }
    }
    return count;
}

extern char D_00ABE350[];
extern char D_00ABE360[];
extern char D_00ABE370[];
extern char D_00AA7618[];
extern char D_00AA7648[];

/* Copies source into dest after a fixed prefix, breaking lines (with the two characters \n) after 40 bytes where a line may start, and
   marks the two search strings D_00AA7618 / D_00AA7648 if dest contains them. */
void textFormatWrapped(unsigned char *source, char *dest)
{
    s16 outputOffset = 12;
    s16 lineBytes = 1;
    s16 inputOffset = 0;
    s16 foundOffset;
    s16 foundEnd;

    /* The original copies this fixed prefix inline. */
    __builtin_memcpy(dest, D_00ABE350, 12);
    dest[11] = source[0];
    while (source[inputOffset] != 0) {
        dest[outputOffset++] = source[inputOffset + 1];
        lineBytes++;
        if (lineBytes >= 40 && textIsNoLineStartChar(source + inputOffset + 2) == 0) {
            dest[outputOffset++] = '\\';
            lineBytes = 0;
            dest[outputOffset++] = 'n';
        }
        inputOffset += 2;
        dest[outputOffset++] = source[inputOffset];
        lineBytes++;
    }
    if (strlen(D_00AA7618) != 0) {
        foundEnd = textFindSkippingAscii(dest, D_00AA7618, &foundOffset);
        if (foundEnd != -1) {
            textInsert(dest, D_00ABE360, foundOffset + 1, -1);
            textInsert(dest, D_00ABE370, foundEnd, -1);
        }
    }
    if (strlen(D_00AA7648) != 0) {
        foundEnd = textFindSkippingAscii(dest, D_00AA7648, &foundOffset);
        if (foundEnd != -1) {
            textInsert(dest, D_00ABE360, foundOffset + 1, -1);
            textInsert(dest, D_00ABE370, foundEnd, -1);
        }
    }
}
