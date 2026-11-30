/*
 * OV04 original TU 8: 0x00a98450..0x00a9a2a0 (26 functions)
 */
#include "common.h"
#include "ov04/board.h"
#include "ov04/placed_record.h"
#include "main/xgl_2.h"
#include "ov04/get_019.h"
#include "ov04/libc.h"
#include "ov04/tu008.h"
#include "ov04/tu018.h"
#include "ov04/tu020.h"
#include "ov04/tu002.h"

typedef short s16;
typedef int s32;
typedef float f32;
typedef unsigned char u8;


void initPlacedRecordTable(void)
{
  s32 recordNumber;
  PlacedRecord *placedRecord;
  placedRecord = gPlacedRecordTable;
  for (recordNumber = 0; recordNumber < 126; recordNumber++)
  {
    placedRecord->kind = -1;
    placedRecord->currentX = placedRecord->currentY = 0.0f;
    placedRecord->unk_74 = 0;
    placedRecord->fadeFrames = -1;
    placedRecord++;
  }

}

/* Sets up placed record `record` as a model of `kind` at (x, y): uniform scale, colour 128 fading at speed 1, no
   fade-out, alive for `lifetime` frames. */
void placedRecordSetup(s16 record, s16 kind, s16 x, s16 y, f32 scale, u8 offset, s16 lifetime)
{
    PlacedRecord *placed = &gPlacedRecordTable[record];

    placed->kind = kind;
    placed->posX = x;
    placed->posY = y;
    placed->currentX = x;
    placed->currentY = y;
    placed->valueX = 2.0f;
    placed->valueY = 2.0f;
    placed->offsetSteps = placed->offsetX = offset;
    placed->offsetY = 2.0f;
    placed->scaleX = scale;
    placed->pulseScale = scale;
    placed->scaleY = 2.0f;
    placed->color.x = placed->color.y = placed->color.z = placed->color.w = 128.0f;
    placed->targetColor.vector.x = placed->targetColor.vector.y = placed->targetColor.vector.z
        = placed->targetColor.vector.w = 128.0f;
    placed->colorSpeed.vector.x = placed->colorSpeed.vector.y = placed->colorSpeed.vector.z
        = placed->colorSpeed.vector.w = 1.0f;
    placed->fadeFrames = -1;
    placed->lifetime = lifetime;
    placed->unk_74 = 0;
}

void setRecordPosition(s16 recordNumber, s16 posX, s16 posY, f32 valueX, f32 valueY) {
    PlacedRecord *placedRecord;

    placedRecord = &gPlacedRecordTable[recordNumber];
    placedRecord->posX = posX;
    placedRecord->posY = posY;
    placedRecord->valueX = valueX;
    placedRecord->valueY = valueY;
}

void recordSetScaleXY(s16 recordNumber, f32 scaleX, f32 scaleY) {
    PlacedRecord *placedRecord;

    placedRecord = &gPlacedRecordTable[recordNumber];
    placedRecord->scaleX = scaleX;
    placedRecord->scaleY = scaleY;
}

void recordSetOffsetXY(s16 recordNumber, f32 offsetX, f32 offsetY) {
    PlacedRecord *placedRecord;

    placedRecord = &gPlacedRecordTable[recordNumber];
    placedRecord->offsetX = offsetX;
    placedRecord->offsetY = offsetY;
}

void placedRecordSetColor(s16 recordNumber, f32 red, f32 green, f32 blue, f32 alpha, f32 speed)
{
    PlacedRecord *record = &gPlacedRecordTable[recordNumber];

    if (speed == 0.0f) {
        record->targetColor.vector.x = red;
        record->targetColor.vector.y = green;
        record->targetColor.vector.z = blue;
        record->targetColor.vector.w = alpha;
        record->color.x = red;
        record->color.y = green;
        record->color.z = blue;
        record->color.w = alpha;
    } else {
        record->targetColor.vector.x = red;
        record->targetColor.vector.y = green;
        record->targetColor.vector.z = blue;
        record->targetColor.vector.w = alpha;
        record->colorSpeed.vector.w = speed;
        record->colorSpeed.vector.z = speed;
        record->colorSpeed.vector.y = speed;
        record->colorSpeed.vector.x = speed;
    }
}

void placedRecordClearRange(s16 first, s16 last)
{
    s32 i;

    for (i = first; i <= last; i++) {
        gPlacedRecordTable[i].kind = -1;
    }
}

void placedRecordFadeOutRange(s16 first, s16 last)
{
    s32 i;

    for (i = first; i <= last; i++) {
        if (gPlacedRecordTable[i].kind != -1) {
            gPlacedRecordTable[i].fadeFrames = 8;
        }
    }
}

void func_0030C160(s32 status) __attribute__((noreturn));

/* Shows text as one record per glyph (A-Z, digits and a few signs; a space only advances x), each flying in from a
   random position. */
void recordTextShow(char *text, s16 record, s16 x, s16 y, s16 width, f32 scale, signed char flags, s16 frames)
{
    s16 digitBase;
    s32 colon;
    s32 i;
    s16 glyph;
    s16 randomX;
    s16 randomY;

    if (flags == 0) {
        digitBase = 36;
        colon = 48;
    } else {
        digitBase = 55;
        colon = 65;
    }
    for (i = 0; i < strlen(text); i++) {
        /* One exit for recognized glyphs preserves the original branch layout. */
        do {
            if (text[i] >= 'A' && text[i] <= 'Z') {
                glyph = text[i] - 55;
                break;
            }
            if (text[i] >= '0' && text[i] <= '9') {
                glyph = digitBase + text[i] - '0';
                break;
            }
            if (text[i] == '/') {
                glyph = 47;
                break;
            }
            if (text[i] == ':') {
                glyph = colon;
                break;
            }
            if (text[i] == '.') {
                glyph = 49;
                break;
            }
            if (text[i] == '!') {
                glyph = 50;
                break;
            }
            if (text[i] == '?') {
                glyph = 51;
                break;
            }
            if (text[i] == '(') {
                glyph = 52;
                break;
            }
            if (text[i] == ')') {
                glyph = 53;
                break;
            }
            if (text[i] == '>') {
                glyph = 54;
                break;
            }
            if (text[i] == '-') {
                glyph = 46;
                break;
            }
            if (text[i] == '+') {
                glyph = 66;
                break;
            }
            if (text[i] == '*') {
                glyph = 72;
                break;
            }
            if (text[i] == ' ') {
                glyph = -1;
                break;
            }
            func_0030C160(1);
        } while (0);
        if (glyph != -1) {
            randomX = Get_Rnd(0, 512);
            randomY = Get_Rnd(0, 488);
            placedRecordSetup(record, glyph, randomX, randomY, 4.0f, 0, frames);
            setRecordPosition(record, x, y, 8.0f, 8.0f);
            recordSetOffsetXY(record, 128.0f, 8.0f);
            recordSetScaleXY(record++, scale, 8.0f);
        }
        x += width;
    }
}

extern s16 *D_00ABCE98;
extern s16 *D_00ABCE9C;

/* recordTextShow for entry text of the text table, at the table's own position when it has one (-2048: centred). */
void recordTextShowEntry(s16 text, s16 record, s16 x, s16 y, s16 width, f32 scale, signed char flags, s16 frames)
{
    s16 defaultX = D_00ABCE98[text];
    s16 defaultY = D_00ABCE9C[text];
    char *string = (char *) (D_00ABCEA0 + D_00ABCE90[text]);

    if (defaultX >= -1022) {
        x = defaultX;
    }
    if (defaultY >= -1022) {
        y = defaultY;
    }
    if (defaultX == -2048) {
        x = (512 - width * (strlen(string) - 1)) / 2;
    }
    recordTextShow(string, record, x, y, width, scale, flags, frames);
}

extern char D_00ABE250[4];
extern s16 D_00ABE258[10];

/* Shows the combo count (2 or more, capped at 9) at the projected position and, with showScore, its bonus "+NN". */
void hudShowComboCount(s16 count, Vector4 *position, signed char showScore)
{
    ScreenVector4 screen;
    char text[4];
    s16 scores[10];
    s16 record;
    s32 displayCount;

    __builtin_memcpy(text, D_00ABE250, sizeof(text));
    __builtin_memcpy(scores, D_00ABE258, sizeof(scores));
    if (count < 2) {
        return;
    }
    displayCount = count < 10 ? count : 9;
    uwamonoProjectToScreen(position, &screen);
    record = displayCount + 84;
    placedRecordSetup(record, displayCount + 36, screen.x, screen.y, 4.0f, 0, displayCount * 15 + 60);
    setRecordPosition(record, 480, displayCount * 38, 8.0f, 8.0f);
    recordSetOffsetXY(record, 128.0f, 8.0f);
    recordSetScaleXY(record, 1.0f, 8.0f);
    if (showScore != 0) {
        text[1] = scores[displayCount] / 10 + '0';
        text[2] = scores[displayCount] % 10 + '0';
        recordTextShow(text, 102, 32, 56, 12, 1.0f, 1, 90);
    }
}


void hudShowComboMessage(void)
{
    s16 y = gScreenModeControlStorage.comboCount * 38 + 38;

    switch (gScreenModeControlStorage.comboCount) {
    case 2:
        recordTextShowEntry(0x382, 91, 384, y, 31, 1.0f, 0, 120);
        break;
    case 3:
        recordTextShowEntry(0x383, 91, 352, y, 31, 1.0f, 0, 120);
        break;
    case 4:
        recordTextShowEntry(0x384, 91, 352, y, 31, 1.0f, 0, 120);
        break;
    case 5:
        recordTextShowEntry(0x385, 91, 320, y, 31, 1.0f, 0, 120);
        break;
    case 6:
        recordTextShowEntry(0x386, 91, 256, y, 31, 1.0f, 0, 120);
        break;
    case 7:
        recordTextShowEntry(0x387, 91, 192, y, 31, 1.0f, 0, 120);
        break;
    case 8:
        recordTextShowEntry(0x388, 91, 160, y, 31, 1.0f, 0, 120);
        break;
    }
    gScreenModeControlStorage.comboTimer = -1;
    gScreenModeControlStorage.comboCount = 0;
}

void hudDrawCounters(void)
{
    char text[] = "00>0000/00";
    char timer[] = "* 00:00:00";
    s32 i;
    s32 x = 152;

    text[0] = gScreenModeControlStorage.displayCount / 10 + '0';
    text[1] = gScreenModeControlStorage.displayCount % 10 + '0';
    text[3] = gScreenModeControlStorage.progressCount / 10 + '0';
    text[4] = gScreenModeControlStorage.progressCount % 10 + '0';
    text[5] = gScreenModeControlStorage.progressCount / 10 + '0';
    text[6] = gScreenModeControlStorage.progressCount % 10 + '0';
    text[8] = gScreenModeControlStorage.displayLimit / 10 + '0';
    text[9] = gScreenModeControlStorage.displayLimit % 10 + '0';
    timer[2] = '0';
    timer[3] = '0';
    timer[5] = '0';
    timer[6] = '0';
    timer[8] = '0';
    timer[9] = '0';
    recordTextShow(text, 107, 28, 28, 31, 1.0f, 0, -1);
    recordTextShow(timer, 117, 316, 30, 13, 1.0f, 1, -1);
    gPlacedRecordTable[117].posX += 4.0f;
    recordSetScaleXY(110, 0.5f, 4.0f);
    recordSetScaleXY(111, 0.5f, 4.0f);
    setRecordPosition(110, 112, 20, 4.0f, 4.0f);
    setRecordPosition(111, 128, 20, 4.0f, 4.0f);
    for (i = 0; i < 5; i++, x += 31) {
        setRecordPosition(i + 112, x, 28, 4.0f, 4.0f);
    }
}


void hudChangeDisplayCount(s16 change)
{
    if (change == 0) {
        return;
    }
    gScreenModeControlStorage.displayCount = intMaxCapped(gScreenModeControlStorage.displayCount + change, 0, 99);
    if (change < 0) {
        placedRecordSetColor(107, 192.0f, 32.0f, 32.0f, 128.0f, 0.0f);
        placedRecordSetColor(108, 192.0f, 32.0f, 32.0f, 128.0f, 0.0f);
        placedRecordSetColor(107, 128.0f, 128.0f, 128.0f, 128.0f, 4.0f);
        placedRecordSetColor(108, 128.0f, 128.0f, 128.0f, 128.0f, 4.0f);
    } else {
        placedRecordSetColor(107, 32.0f, 192.0f, 32.0f, 128.0f, 0.0f);
        placedRecordSetColor(108, 32.0f, 192.0f, 32.0f, 128.0f, 0.0f);
        placedRecordSetColor(107, 128.0f, 128.0f, 128.0f, 128.0f, 4.0f);
        placedRecordSetColor(108, 128.0f, 128.0f, 128.0f, 128.0f, 4.0f);
    }
    gPlacedRecordTable[107].kind = gScreenModeControlStorage.displayCount / 10 + 36;
    gPlacedRecordTable[108].kind = gScreenModeControlStorage.displayCount % 10 + 36;
}


void hudAddProgress(s16 change)
{
    s16 previous = gScreenModeControlStorage.progressCount;
    s32 i;
    s16 record;

    if (gScreenModeControlStorage.screenMode != 9 && gScreenModeControlStorage.screenMode != 21) {
        return;
    }
    if (change <= 0) {
        return;
    }
    gScreenModeControlStorage.progressCount = intMaxCapped(previous + change, 0, 9999);
    if (previous == gScreenModeControlStorage.progressCount) {
        return;
    }
    for (i = 0; i < 4; i++) {
        record = i + 110;
        placedRecordSetColor(record, 32.0f, 32.0f, 192.0f, 128.0f, 0.0f);
        placedRecordSetColor(record, 128.0f, 128.0f, 128.0f, 128.0f, 4.0f);
    }
    gPlacedRecordTable[110].kind = (gScreenModeControlStorage.progressCount / 1000) % 10 + 36;
    gPlacedRecordTable[111].kind = (gScreenModeControlStorage.progressCount / 100) % 10 + 36;
    gPlacedRecordTable[112].kind = (gScreenModeControlStorage.progressCount / 10) % 10 + 36;
    gPlacedRecordTable[113].kind = gScreenModeControlStorage.progressCount % 10 + 36;
    switch (gScreenModeControlStorage.progressCount) {
    case 100: ov04CallEntryRoutine(0x23E); break;
    case 200: ov04CallEntryRoutine(0x23F); break;
    case 300: ov04CallEntryRoutine(0x240); break;
    case 400: ov04CallEntryRoutine(0x241); break;
    case 500: ov04CallEntryRoutine(0x242); break;
    case 600: ov04CallEntryRoutine(0x243); break;
    case 700: ov04CallEntryRoutine(0x244); break;
    case 800: ov04CallEntryRoutine(0x245); break;
    case 900: ov04CallEntryRoutine(0x246); break;
    case 1000: ov04CallEntryRoutine(0x247); break;
    case 3000: ov04CallEntryRoutine(0x248); break;
    case 5000: ov04CallEntryRoutine(0x249); break;
    case 9999: ov04CallEntryRoutine(0x24A); break;
    }
}

void hudUpdateTimer(void)
{
    s16 minutes;
    s16 remainder[2];

    gScreenModeControlStorage.pulseTimer = intMaxCapped(gScreenModeControlStorage.pulseTimer, 0, 27000);
    minutes = gScreenModeControlStorage.pulseTimer / 1800;
    remainder[0] = (gScreenModeControlStorage.pulseTimer / 30) % 60;
    remainder[1] = (gScreenModeControlStorage.pulseTimer % 30) / 30.0f * 100.0f;
    gPlacedRecordTable[118].kind = minutes / 10 + 55;
    gPlacedRecordTable[119].kind = minutes % 10 + 55;
    gPlacedRecordTable[121].kind = remainder[0] / 10 + 55;
    gPlacedRecordTable[122].kind = remainder[0] % 10 + 55;
    gPlacedRecordTable[124].kind = remainder[1] / 10 + 55;
    gPlacedRecordTable[125].kind = remainder[1] % 10 + 55;
}

void scoreAdd(s16 player, s16 points)
{
    if (gScreenModeControlStorage.modeBits & 0x200000) {
        gScreenModeControlStorage.score[player] += points;
        if (gScreenModeControlStorage.score[player] > 10000) {
            gScreenModeControlStorage.score[player] = 10000;
        }
    }
}

extern f32 D_00AA6AB0[22][22];
extern s16 D_00AA7608;
extern f32 D_00AA5B90[2][22][22];
extern s16 D_00AA7240[22][22];

void backgroundGridReset(void)
{
    s32 row;
    s32 column;

    gScreenModeControlStorage.backgroundEnabled = 1;
    gScreenModeControlStorage.backgroundFrame = 0;
    D_00AA7608 = 0;
    for (row = 0; row < 22; row++) {
        for (column = 0; column < 22; column++) {
            D_00AA5B90[0][row][column] = 1.5f;
            D_00AA5B90[1][row][column] = 1.5f;
            D_00AA6AB0[row][column] = 0;
            D_00AA7240[row][column] = Get_Rnd(1, 59);
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu008", func_00A99890);

extern f32 D_00AA5AF0[5][5];

void backgroundGridImpulse(s16 row, s16 column, f32 strength)
{
    s16 i;
    s16 j;

    for (i = row - 2; i <= row + 2; i++) {
        for (j = column - 2; j <= column + 2; j++) {
            if (i >= 0 && i < 22 && j >= 0 && j < 22) {
                D_00AA6AB0[i][j] += strength * D_00AA5AF0[i - row + 2][j - column + 2];
            }
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu008", func_00A99B60);

INCLUDE_ASM("asm/nonmatchings/ov04/tu008", func_00A99DB8);

INCLUDE_ASM("asm/nonmatchings/ov04/tu008", func_00A99F98);

extern f32 D_00AA5B70[];
extern f32 D_00AA5B80[];

/* Zeroes the two vectors at D_00AA5B70 and D_00AA5B80 (setGlobalVec3 sets the second), with w = 128. */
void globalVec3Reset(void)
{
    D_00AA5B70[0] = 0.0f;
    D_00AA5B70[1] = 0.0f;
    D_00AA5B70[2] = 0.0f;
    D_00AA5B80[0] = 0.0f;
    D_00AA5B80[1] = 0.0f;
    D_00AA5B80[2] = 0.0f;
    D_00AA5B70[3] = 128.0f;
    D_00AA5B80[3] = 128.0f;
}

void setGlobalVec3(f32 x, f32 y, f32 z) {
    D_00AA5B80[0] = x;
    D_00AA5B80[1] = y;
    D_00AA5B80[2] = z;
}

extern s16 D_00AA5280[][3];

/* Sets the vector at D_00AA5B80 (see setGlobalVec3) from entry `index` of the table at D_00AA5280. */
void globalVec3SetPreset(s16 index)
{
    D_00AA5B80[0] = D_00AA5280[index][0];
    D_00AA5B80[1] = D_00AA5280[index][1];
    D_00AA5B80[2] = D_00AA5280[index][2];
}
