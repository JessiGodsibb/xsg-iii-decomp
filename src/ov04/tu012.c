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
#include "ov04/tu003.h"
#include "ov04/tu013.h"

#define PASSWORD_BYTES 0x118 /* the longest packed board */

void ov04ProcessEntry(s16 searchKey, char *text)
{
    s32 foundIndex;

    foundIndex = (ov04LastFoundIndex = boardPasswordEncode(searchKey, gPasswordData));
    if (foundIndex < 0) {
        *ov04NotFoundFlagPtr = 0;
        return;
    }
    boardPasswordToText(gPasswordData, foundIndex, text);
}

/* Packs a board into 4-bit codes: 0 an empty cell, 1 and 2 runs of them, 3 to 12 the cell kinds, then the lifts, the
   start cells and the counters as bit fields. Returns the length in bytes, -1 when it does not fit. */
s16 boardPasswordEncode(s16 boardIndex, unsigned char *data)
{
    unsigned char codes[BOARD_CELL_COUNT];
    unsigned char packed[BOARD_CELL_COUNT];
    s16 startKinds[8];
    s16 startCells[8];
    s16 bitOffset = 0;
    s16 startCount = 0;
    s16 packedCount = 0;
    s16 liftCount = 0;
    s16 kind;
    s32 count = 0; /* cells read so far, then the length of a run of empty cells */
    s32 code;
    s32 i;
    s32 j;
    s32 k;
    s32 group;
    s32 row;
    s32 column;
    s32 size;
    BoardImage *board = &gEntryCellTable[boardIndex];

    for (i = 0; i < PASSWORD_BYTES + 8; i++) {
        data[i] = 0;
    }
    for (group = 0; group < BOARD_CELL_GROUPS; group++) {
        for (row = 0; row < BOARD_ROWS; row++) {
            for (column = 0; column < BOARD_COLUMNS; column++) {
                kind = board->cells[BOARD_CELL_INDEX(group, row, column)];
                switch (kind) {
                case 1:
                    code = 3;
                    break;
                case 2:
                    code = 4;
                    break;
                case 3:
                    code = 5;
                    break;
                case 4:
                    code = 6;
                    break;
                case 5:
                    code = 7;
                    break;
                case 19:
                    code = 8;
                    break;
                case 20:
                    code = 9;
                    break;
                case 21:
                    code = 10;
                    break;
                case 22:
                    code = 11;
                    break;
                case 23:
                    code = 12;
                    break;
                default:
                    code = 0;
                    if (kind >= 14 && kind < 19) {
                        startCells[startCount] = count;
                        startKinds[startCount] = kind - 14;
                        startCount++;
                    }
                    break;
                }
                codes[count] = code;
                count++;
            }
        }
    }
    for (i = 0; i < BOARD_CELL_COUNT; i++) {
        packed[i] = 0;
    }
    for (i = 0; i < BOARD_CELL_COUNT; i++) {
        if (codes[i] == 0) {
            count = 0;
            for (j = i; j < BOARD_CELL_COUNT; j++) {
                if (codes[j] != 0) {
                    break;
                }
                count++;
                if (count >= 0xFF) {
                    break;
                }
            }
            /* One exit for the recognized runs preserves the original branch layout. */
            do {
                if (count == 1) {
                    packed[packedCount++] = 0;
                    break;
                }
                if (count >= 2 && count < 16) {
                    packed[packedCount++] = 1;
                    i += count - 1;
                    packed[packedCount++] = count;
                    break;
                }
                if (count >= 16 && count < 256) {
                    packed[packedCount++] = 2;
                    packed[packedCount++] = count / 16;
                    packed[packedCount++] = count % 16;
                    i += count - 1;
                    break;
                }
                exit(1);
            } while (0);
        } else {
            packed[packedCount++] = codes[i];
        }
    }
    for (i = 0; i < packedCount; i++) {
        bitStreamWrite(packed[i], 4, data, &bitOffset);
        if (bitOffset / 8 >= PASSWORD_BYTES) {
            return -1;
        }
    }
    for (k = 0; k < LIFT_COUNT; k++) {
        if (board->liftTravel[k] != -1) {
            liftCount++;
        }
    }
    bitStreamWrite(liftCount, 4, data, &bitOffset);
    for (k = 0; k < LIFT_COUNT; k++) {
        if (board->liftTravel[k] != -1) {
            bitStreamWrite(board->liftCoords[k].cellGroupIndex, 5, data, &bitOffset);
            bitStreamWrite(board->liftCoords[k].rowIndex, 3, data, &bitOffset);
            bitStreamWrite(board->liftCoords[k].columnIndex, 5, data, &bitOffset);
            bitStreamWrite(board->cells[BOARD_CELL_INDEX(board->liftCoords[k].cellGroupIndex, board->liftCoords[k].rowIndex,
                                                         board->liftCoords[k].columnIndex)] - 6,
                           2, data, &bitOffset);
            bitStreamWrite(board->liftDirection[k], 3, data, &bitOffset);
            bitStreamWrite(board->liftTravel[k], 3, data, &bitOffset);
            if (bitOffset / 8 >= PASSWORD_BYTES) {
                return -1;
            }
        }
    }
    bitStreamWrite(startCount, 2, data, &bitOffset);
    for (j = 0; j < startCount; j++) {
        bitStreamWrite(startCells[j], 12, data, &bitOffset);
        bitStreamWrite(startKinds[j], 2, data, &bitOffset);
        if (bitOffset / 8 >= PASSWORD_BYTES) {
            return -1;
        }
    }
    bitStreamWrite(board->counterA, 7, data, &bitOffset);
    bitStreamWrite(board->counterB, 7, data, &bitOffset);
    if (bitOffset / 8 >= PASSWORD_BYTES) {
        return -1;
    }
    if (bitOffset % 8 != 0) {
        size = bitOffset / 8 + 1;
    } else {
        size = bitOffset / 8;
    }
    /* The original has an empty loop here. */
    for (i = 0; i < size; i++) {
    }
    return size;
}

/* Writes a packed board as text, one entry of the glyph table per byte, with a check character after every line of 20
   and the number of check characters at the end. */
void boardPasswordToText(unsigned char *data, s16 count, unsigned char *text)
{
    unsigned char check[64];
    s16 length = 0;
    s16 checkLength = 0;
    s16 sum = 0;
    s16 lineLength = 0;
    s16 position;
    s16 next;
    unsigned char *glyphs = OV04_TEXT(0x24B);
    s16 word;
    s32 i;

    for (i = 0; i < count; i++) {
        word = data[i] * 4;
        text[length++] = glyphs[word];
        text[length++] = glyphs[word + 1];
        if (glyphs[word + 2] != '_') {
            text[length++] = glyphs[word + 2];
        }
        if (glyphs[word + 3] != '_') {
            text[length++] = glyphs[word + 3];
        }
    }
    text[length] = 0;
    position = 0;
    for (;;) {
        next = -1;
        if (position < strlen(text) - 2) {
            next = position + 2;
        }
        sum += textFindChar(glyphs, text + position);
        lineLength++;
        if (next == -1 || (textIsNoLineStartChar(text + next) == 0 && lineLength >= 20)) {
            word = sum % 256 * 4;
            check[checkLength++] = glyphs[word];
            check[checkLength++] = glyphs[word + 1];
            if (glyphs[word + 2] != '_') {
                check[checkLength++] = glyphs[word + 2];
            }
            if (glyphs[word + 3] != '_') {
                check[checkLength++] = glyphs[word + 3];
            }
            check[checkLength] = 0;
            lineLength = 0;
            sum = 0;
        }
        if (position < strlen(text) - 2) {
            position += 2;
        } else {
            break;
        }
    }
    word = strlen(check) / 2 * 4;
    check[checkLength++] = glyphs[word];
    check[checkLength++] = glyphs[word + 1];
    if (glyphs[word + 2] != '_') {
        check[checkLength++] = glyphs[word + 2];
    }
    if (glyphs[word + 3] != '_') {
        check[checkLength++] = glyphs[word + 3];
    }
    check[checkLength] = 0;
    strcat(text, check);
}

/* Loads the board of a password into board boardIndex: one of the ten stage names of the text table or a packed
   board. Returns 0 when the password is wrong. */
s32 boardPasswordEnter(s16 boardIndex, char *text)
{
    s32 i;
    s16 stage;

    for (i = 0; i < 10; i++) {
        if (strcmp(text, OV04_TEXT(i + 591)) == 0) {
            i += 0x3C;
            stage = i;
            boardClear(0);
            boardLoadStageFile(0, stage);
            boardModelsCreate(0);
            return 1;
        }
    }
    gPasswordWrongText[0] = 0;
    gPasswordWrongCheck[0] = 0;
    if ((ov04LastFoundIndex = boardPasswordFromText(text, gPasswordData)) < 0) {
        return 0;
    }
    boardPasswordDecode(gPasswordData, boardIndex);
    boardSetDefaultCamera(boardIndex);
    return 1;
}

/* Unpacks what boardPasswordEncode packs. */
void boardPasswordDecode(unsigned char *data, s16 boardIndex)
{
    s16 bitOffset = 0;
    s16 group = 0;
    s16 row = 0;
    s16 column = 0;
    BoardImage *board = &gEntryCellTable[boardIndex];
    s16 count;
    s16 kind;
    s16 value;
    s16 high;
    s16 cell;
    s32 i;
    s32 j;
    s32 k;
    s32 done = 0;

    do {
        switch ((s16) bitStreamRead(4, data, &bitOffset)) {
        case 0:
            board->cells[BOARD_CELL_INDEX(group, row, column)] = 0;
            break;
        case 1:
            value = bitStreamRead(4, data, &bitOffset);
            if (boardCoordAdvance(&group, &row, &column, value - 1) == 1) {
                done = 1;
            }
            break;
        case 2:
            high = bitStreamRead(4, data, &bitOffset);
            value = bitStreamRead(4, data, &bitOffset) + high * 16;
            if (boardCoordAdvance(&group, &row, &column, value - 1) == 1) {
                done = 1;
            }
            break;
        case 3:
            board->cells[BOARD_CELL_INDEX(group, row, column)] = 1;
            break;
        case 4:
            board->cells[BOARD_CELL_INDEX(group, row, column)] = 2;
            break;
        case 5:
            board->cells[BOARD_CELL_INDEX(group, row, column)] = 3;
            break;
        case 6:
            board->cells[BOARD_CELL_INDEX(group, row, column)] = 4;
            break;
        case 7:
            board->cells[BOARD_CELL_INDEX(group, row, column)] = 5;
            break;
        case 8:
            board->cells[BOARD_CELL_INDEX(group, row, column)] = 0x13;
            break;
        case 9:
            board->cells[BOARD_CELL_INDEX(group, row, column)] = 0x14;
            break;
        case 10:
            board->cells[BOARD_CELL_INDEX(group, row, column)] = 0x15;
            break;
        case 11:
            board->cells[BOARD_CELL_INDEX(group, row, column)] = 0x16;
            break;
        case 12:
            board->cells[BOARD_CELL_INDEX(group, row, column)] = 0x17;
            break;
        case 13:
        case 14:
        case 15:
            break; /* unused */
        }
        if (boardCoordAdvance(&group, &row, &column, 1) == 1) {
            done = 1;
        }
    } while (done != 1);
    count = bitStreamRead(4, data, &bitOffset);
    for (i = 0; i < count; i++) {
        board->liftCoords[i].cellGroupIndex = bitStreamRead(5, data, &bitOffset);
        board->liftCoords[i].rowIndex = bitStreamRead(3, data, &bitOffset);
        board->liftCoords[i].columnIndex = bitStreamRead(5, data, &bitOffset);
        kind = bitStreamRead(2, data, &bitOffset);
        board->cells[BOARD_CELL_INDEX(board->liftCoords[i].cellGroupIndex, board->liftCoords[i].rowIndex, board->liftCoords[i].columnIndex)] = kind + 6;
        board->liftDirection[i] = bitStreamRead(3, data, &bitOffset);
        board->liftTravel[i] = bitStreamRead(3, data, &bitOffset);
        for (j = 1; j < board->liftTravel[i]; j++) {
            board->cells[(board->liftCoords[i].cellGroupIndex + gDirectionCellStepX[board->liftDirection[i]] * j) * (BOARD_ROWS * BOARD_COLUMNS)
                         + ((board->liftCoords[i].rowIndex + gDirectionCellStepY[board->liftDirection[i]] * j) * BOARD_COLUMNS
                            + (board->liftCoords[i].columnIndex + gDirectionCellStepZ[board->liftDirection[i]] * j))] = 0x18;
        }
        board->cells[(board->liftCoords[i].cellGroupIndex + gDirectionCellStepX[board->liftDirection[i]] * board->liftTravel[i]) * (BOARD_ROWS * BOARD_COLUMNS)
                     + ((board->liftCoords[i].rowIndex + gDirectionCellStepY[board->liftDirection[i]] * board->liftTravel[i]) * BOARD_COLUMNS
                        + (board->liftCoords[i].columnIndex + gDirectionCellStepZ[board->liftDirection[i]] * board->liftTravel[i]))] = kind + 10;
    }
    count = bitStreamRead(2, data, &bitOffset);
    for (k = 0; k < count; k++) {
        cell = bitStreamRead(12, data, &bitOffset);
        group = cell / (BOARD_ROWS * BOARD_COLUMNS);
        row = cell / BOARD_COLUMNS % BOARD_ROWS;
        column = cell % BOARD_COLUMNS;
        board->cells[BOARD_CELL_INDEX(group, row, column)] = bitStreamRead(2, data, &bitOffset) + 14;
    }
    board->counterA = bitStreamRead(7, data, &bitOffset);
    board->counterB = bitStreamRead(7, data, &bitOffset);
}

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

/* Reads password text back into bytes and checks the characters of every line. Returns the length in bits, or -1 with
   the wrong part in gPasswordWrongText and gPasswordWrongCheck. */
s32 boardPasswordFromText(unsigned char *text, unsigned char *data)
{
    unsigned char first[16];
    unsigned char second[16];
    s16 sums[16];
    unsigned char tail[64];
    unsigned char *buffer = gPasswordText;
    unsigned char *glyphs = OV04_TEXT(0x24B);
    s16 bits = 0;
    s16 position = 0;
    s16 lineStart;
    s16 lineIndex = 0;
    s16 lineLength;
    s16 sum;
    s16 next;
    s16 value;
    s32 noStart;
    s16 length;
    s32 k = 0;
    s32 count;
    s32 lines;
    s32 i;

    strcpy(buffer, text);
    first[0] = buffer[0];
    first[1] = buffer[1];
    second[0] = buffer[2];
    second[1] = buffer[3];
    while (first[0] != 0) {
        noStart = textIsNoLineStartChar(second);
        value = 0;
        if (noStart == 0) {
            for (i = 0; i < 256; i++) {
                if (first[0] == glyphs[i * 4] && first[1] == glyphs[i * 4 + 1] && glyphs[i * 4 + 2] == '_'
                    && glyphs[i * 4 + 3] == '_') {
                    value = i;
                    break;
                }
            }
            k += 2;
        } else {
            for (i = 0; i < 256; i++) {
                if (first[0] == glyphs[i * 4] && first[1] == glyphs[i * 4 + 1] && second[0] == glyphs[i * 4 + 2]
                    && second[1] == glyphs[i * 4 + 3]) {
                    value = i;
                    break;
                }
            }
            k += 4;
        }
        data[bits / 8] = value;
        bits += 8;
        first[0] = buffer[k];
        first[1] = buffer[k + 1];
        second[0] = buffer[k + 2];
        second[1] = buffer[k + 3];
    }
    length = bits / 8;
    count = data[length - 1];
    if (count >= strlen(buffer) - 1) {
        strcpy(gPasswordWrongText, buffer);
        return -1;
    }
    textCopyRange(tail, buffer, strlen(buffer) - count * 2 - 2, strlen(buffer) - 1);
    buffer[strlen(buffer) - count * 2 - 2] = 0;
    lines = textCountLineStartChars(tail);
    for (i = 0; i < lines - 1; i++) {
        /* A variable of its own for the index keeps the loop counting up, as in the original. */
        count = length - lines + i;
        sums[i] = data[count];
    }
    lineStart = 0;
    sum = 0;
    lineLength = 0;
    for (;;) {
        next = -1;
        if (position < strlen(buffer) - 2) {
            next = position + 2;
        }
        sum += textFindChar(glyphs, buffer + position);
        lineLength++;
        if (next == -1 || (textIsNoLineStartChar(buffer + next) == 0 && lineLength >= 20)) {
            sum = sum % 256;
            if (sums[lineIndex] != sum) {
                textCopyRange(gPasswordWrongText, buffer, lineStart, position + 1);
                strcpy(gPasswordWrongCheck, tail);
                return -1;
            }
            lineLength = 0;
            sum = 0;
            lineStart = position + 2;
            lineIndex++;
        }
        if (position < strlen(buffer) - 2) {
            position += 2;
        } else {
            break;
        }
    }
    return bits;
}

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

/* Copies source into dest after a fixed prefix, breaking lines (with the two characters \n) after 40 bytes where a line may start, and
   marks the two search strings gPasswordWrongText / gPasswordWrongCheck if dest contains them. */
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
    if (strlen(gPasswordWrongText) != 0) {
        foundEnd = textFindSkippingAscii(dest, gPasswordWrongText, &foundOffset);
        if (foundEnd != -1) {
            textInsert(dest, D_00ABE360, foundOffset + 1, -1);
            textInsert(dest, D_00ABE370, foundEnd, -1);
        }
    }
    if (strlen(gPasswordWrongCheck) != 0) {
        foundEnd = textFindSkippingAscii(dest, gPasswordWrongCheck, &foundOffset);
        if (foundEnd != -1) {
            textInsert(dest, D_00ABE360, foundOffset + 1, -1);
            textInsert(dest, D_00ABE370, foundEnd, -1);
        }
    }
}
