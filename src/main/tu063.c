#include "common.h"
#include "shared.h"
#include "main/tu065.h"
#include "main/runtime.h"
#include "main/sound_driver.h"
#include "main/tu007.h"
#include "main/control_entry.h"
#include "main/xgl_font.h"
#include "main/tu060.h"
#include "main/tu100.h"

/* No header owns the C library prototypes used here. */


extern const char *D_003E63A0[];
extern const char gDebugCursorString[];
extern char D_00550AD8[];
extern char D_00550B00[];
extern s32 gDebugMenuPage;
extern s32 gDebugAngleFlag;
extern s32 gDebugAngle;
extern PadRecord PadData[];
/* Callees and scaffold symbols used by the debug menus (defined elsewhere). */
void xglPacketSetSendMode(s32 sendMode);
extern s32 D_00550AE8;
extern s32 D_00550B04;
extern s32 D_00550AE0;
extern s32 D_00550B18;
extern s32 D_00550B1C;
extern s32 D_00550B20;
extern Vector4 D_003E6440; /* (0, 0, 0, 1) */
extern s32 D_00550B0C;
extern s32 D_00550B10;
extern s32 D_00550B14;
extern short D_003E63F8[];
extern const char *D_003E6410[];
extern s32 D_00550AEC;

/* Control codes in front of every debug menu line. */
#define DEBUG_FONT_PREFIX "\x12\x08\x10"
/* Pages of the top-level debug menu. */
#define DEBUG_MENU_PAGE_COUNT 9
/* The loop flag menu edits bits 16..28 of the loop flags word 1. */
#define DEBUG_LOOP_FLAG_COUNT 13
#define DEBUG_LOOP_FLAG_FIRST_MASK 0x10000
#define DEBUG_LOOP_FLAG_SEND_MODE_BIT 28
/* Index ranges of the bit, byte and mode-bit editors (all powers of two, used as wrap masks). */
#define DEBUG_BITMAP_INDEX_MASK 0x3FF
#define SAVE_FLAG_BYTE_INDEX_MASK 0x1F
#define DEBUG_MODE_BIT_INDEX_MASK 0x7FF
/* Random table editor: one row per random kind, followed by the GOLD row. */
#define DEBUG_RANDOM_KIND_COUNT 9
#define DEBUG_RANDOM_VALUE_LIMIT 100
#define DEBUG_GOLD_LIMIT 100000000

/* Hex dump: an optional title line, then 16 bytes per line as hex (with a gap after bytes 7 and 15) and the
 * same bytes as text ('.' for non-printable). A line count <= 0 dumps 16 lines. */

void debugHexDump(const u8 *addr, s32 lineCount, const char *title)
{
    s32 line;
    s32 i;
    const u8 *cur;
    const u8 *text;

    if (lineCount <= 0) {
        lineCount = 16;
    }
    if (title != 0) {
        printf("%s\n", title);
    }
    if (addr == 0) {
        printf("[NULL]\n");
        return;
    }
    for (line = 0; line < lineCount; line++) {
        printf("$%08X: ", addr);
        cur = addr;
        text = addr;
        for (i = 0; i < 16; i++) {
            printf("%02X ", *cur++);
            if (i == 7 || i == 15) {
                printf(" ");
            }
        }
        for (i = 15; i >= 0; i--) {
            /* the byte is read twice (test, then value), as in the original */
            printf("%c", (*text >= 0x20 && *text < 0x7F) ? *text : '.');
            text++;
        }
        printf("\n");
        addr += 16;
    }
}

/* Prints a vector: its address, then its four components as text. */
void debugPrintVector(const float *v)
{
    printf("Vector [$%08X]\n", v);
    printf("%.2f/%.2f/%.2f/%.2f\n", v[0], v[1], v[2], v[3]);
}

/* Prints a 4x4 matrix: its address, then one line per row. */
void debugPrintMatrix(const float *m)
{
    printf("Matrix [$%08X]\n", m);
    printf("%.2f/%.2f/%.2f/%.2f\n", m[0], m[1], m[2], m[3]);
    printf("%.2f/%.2f/%.2f/%.2f\n", m[4], m[5], m[6], m[7]);
    printf("%.2f/%.2f/%.2f/%.2f\n", m[8], m[9], m[10], m[11]);
    printf("%.2f/%.2f/%.2f/%.2f\n", m[12], m[13], m[14], m[15]);
}

extern s32 D_00550ADC;
extern const char *D_003E6340[];
void debugAngleMenuUpdate(void);
void debugLoopFlagMenu(void);
void debugStateIndexEditor(void);
void debugBitmapEditor(void);
void debugSaveByteEditor(void);
void debugBitmapSecondEditor(void);
void debugRandomTableEditor(void);
void debugSeTester(void);
void debugFootSeTester(void);
/* Top-level debug menu loop: L1/R1 select the page (wrapping), the page title is shown and the page
 * handler runs every frame; holding L2 and pressing L3 leaves the menu. */
/* Page names of the debug menu (the SE entry is the sdata string below); the NULL ends the list. */
const char *D_003E6340[] = {
    "CF Debug Flags", "Scenario", "1bit", "8bit", "Enemy", "Tresure", "Item", D_00550AD8, "FootSE", 0,
};

void debugMenuLoop(void)
{
    void (*menu[DEBUG_MENU_PAGE_COUNT])(void) = {
        debugLoopFlagMenu, debugStateIndexEditor, debugBitmapEditor, debugSaveByteEditor, debugAngleMenuUpdate,
        debugBitmapSecondEditor, debugRandomTableEditor, debugSeTester, debugFootSeTester
    };
    char textBuffer[32];
    /* Pad halfwords are read once per frame into unsigned locals (matches the original register use). */
    unsigned held, pressed;
    while (1) {
        xglSleep();
        held = PadData[0].held;
        pressed = PadData[0].pressed;
        if ((held & PAD_L2) && (pressed & PAD_L3)) {
            break;
        }
        if (pressed & PAD_L1) {
            D_00550ADC = (D_00550ADC != 0) ? D_00550ADC - 1 : DEBUG_MENU_PAGE_COUNT - 1;
        }
        if (pressed & PAD_R1) {
            D_00550ADC = (D_00550ADC == DEBUG_MENU_PAGE_COUNT - 1) ? 0 : D_00550ADC + 1;
        }
        sprintf(textBuffer, DEBUG_FONT_PREFIX "%s", D_003E6340[D_00550ADC]);
        xglFontDebugPrintf(0x10, 0x8, textBuffer);
        menu[D_00550ADC]();
    }
    xglSleep();
}

extern const char *D_003E6368[];
/* Debug flag menu: UP/DOWN move the cursor over the 13 flags (wrapping), TRIANGLE/CROSS toggle the selected
 * flag, which lives in bits 16..28 of the loop flags word 1. The flags are listed with their state, and bit
 * 28 of the word drives the packet send mode. */
/* Loop flag names, one per flag; the NULL ends the list. */
const char *D_003E6368[] = {
    "DISPUID:   ", "DISPFLAG:  ", "NOPRELOAD: ", "DISPPERF:  ", "FASTMOVE:  ", "60FPS:     ", "DEBUGPAUSE:",
    "NOEFPACK:  ", "NOLCHANGE: ", "NOENCOUNT: ", "MIZUGI:    ", "HAKASE:    ", "PKTOVER:   ", 0,
};

/* The cursor string of the debug menus: the font control codes and a '>'. */
const char gDebugCursorString[8] = "\x12\x08\x10>";

void debugLoopFlagMenu(void)
{
    s32 buttons;
    s32 i;
    s32 mask; /* one flag-bit mask variable shared by the toggle and the listing (its register follows) */
    char textBuffer[32];

    buttons = PadData[0].repeated | PadData[0].groupRepeated;
    if (buttons & PAD_UP) {
        /* 64-bit limits: the original compares against long variables (codegen-forcing: gives the xori/li+xor
         * compare). The other menus below limit their cursors the same way. */
        long lo = 0, hi = DEBUG_LOOP_FLAG_COUNT - 1;
        D_00550AE0 = (D_00550AE0 != lo) ? D_00550AE0 - 1 : hi;
    }
    if (buttons & PAD_DOWN) {
        long lo = 0, hi = DEBUG_LOOP_FLAG_COUNT - 1;
        D_00550AE0 = (D_00550AE0 == hi) ? lo : D_00550AE0 + 1;
    }
    if (buttons & (PAD_TRIANGLE | PAD_CROSS)) {
        mask = DEBUG_LOOP_FLAG_FIRST_MASK << D_00550AE0;
        GAME_LOOP_BLOCK->subFlags ^= mask;
    }
    sprintf(textBuffer, gDebugCursorString);
    xglFontDebugPrintf(0x8, D_00550AE0 * 8 + 0x18, textBuffer);
    for (i = 0; i < DEBUG_LOOP_FLAG_COUNT; i++) {
        mask = DEBUG_LOOP_FLAG_FIRST_MASK << i;
        sprintf(textBuffer, DEBUG_FONT_PREFIX "%s %d", D_003E6368[i],
                      (GAME_LOOP_BLOCK->subFlags & mask) != 0);
        xglFontDebugPrintf(0x10, i * 8 + 0x18, textBuffer);
    }
    xglPacketSetSendMode((GAME_LOOP_BLOCK->subFlags >> DEBUG_LOOP_FLAG_SEND_MODE_BIT) & 1);
}

#define SAVE_STATE_DIGIT_COUNT 8 /* the state index as hex digits */
#define HEX_DIGIT_BITS 4
#define HEX_DIGIT_MASK 0xF
extern s32 D_00550AE4;
/* Save state index editor: the index is shown as 8 hex digits. LEFT/RIGHT move the digit cursor (wrapping over
 * the 8 digits, counted from the lowest), TRIANGLE/CROSS step the selected digit by +1/-1 (wrapping within the
 * digit) and store the index back. */
void debugStateIndexEditor(void)
{
    s32 buttons;
    s32 hit; /* one test variable shared by the LEFT and the edit tests (required to match) */
    s32 state;
    s32 shift;
    s32 digit;
    s32 keep;
    char textBuffer[32];

    buttons = PadData[0].repeated | PadData[0].groupRepeated;
    hit = buttons & PAD_LEFT;
    if (hit) {
        D_00550AE4++;
        D_00550AE4 &= SAVE_STATE_DIGIT_COUNT - 1;
    }
    if (buttons & PAD_RIGHT) {
        D_00550AE4--;
        D_00550AE4 &= SAVE_STATE_DIGIT_COUNT - 1;
    }
    state = saveStateIndexGet();
    shift = D_00550AE4 * HEX_DIGIT_BITS;
    digit = (state >> shift) & HEX_DIGIT_MASK;
    if (buttons & PAD_TRIANGLE) {
        digit++;
    } else {
        digit--;
    }
    digit &= HEX_DIGIT_MASK;
    keep = state & ~(HEX_DIGIT_MASK << shift);
    hit = buttons & (PAD_TRIANGLE | PAD_CROSS);
    if (hit) {
        digit <<= shift;
        state = keep | digit;
        saveStateIndexSet(state);
    }
    sprintf(textBuffer, DEBUG_FONT_PREFIX "%08X", state);
    xglFontDebugPrintf(0x10, 0x18, textBuffer);
    sprintf(textBuffer, DEBUG_FONT_PREFIX "^");
    xglFontDebugPrintf(0x10 + (SAVE_STATE_DIGIT_COUNT - 1 - D_00550AE4) * 4, 0x20, textBuffer);
}

/* One-bit flag editor over the first bitmap: LEFT/RIGHT move the bit index (SQUARE held: steps of ten),
 * TRIANGLE/CROSS toggle the bit, and the index and the bit value are shown. */
void debugBitmapEditor(void)
{
    PadRecord *pad = PadData;
    s32 buttons;
    s32 groupRepeated;
    s32 held;
    s32 step;
    s32 bit;
    char textBuffer[32];

    /* separate load: groupRepeated goes through its own local, unlike the byte editor below (required to match) */
    groupRepeated = pad->groupRepeated;
    buttons = pad->repeated | groupRepeated;
    held = pad->held;
    step = 0;
    if (buttons & (PAD_LEFT | PAD_RIGHT)) {
        if (buttons & PAD_LEFT) {
            step = (held & PAD_SQUARE) ? -10 : -1;
        }
        if (buttons & PAD_RIGHT) {
            step = (held & PAD_SQUARE) ? 10 : 1;
        }
        D_00550AE8 = (D_00550AE8 + step) & DEBUG_BITMAP_INDEX_MASK;
    }
    bit = bitmapTestBit(D_00550AE8);
    if (buttons & (PAD_TRIANGLE | PAD_CROSS)) {
        bit = 1 - bit;
        bitmapSetBit(D_00550AE8, bit);
    }
    sprintf(textBuffer, "\022\010\020#%04d: %d", D_00550AE8, bit);
    xglFontDebugPrintf(0x10, 0x18, textBuffer);
}

/* Byte-flag editor over the save flag bytes: LEFT/RIGHT move the byte index (0..0x1F), CROSS/TRIANGLE
 * step the value by -1/+1, SQUARE/CIRCLE by -10/+10, and the value is stored back every frame. */
void debugSaveByteEditor(void)
{
    PadRecord *pad = PadData;
    s32 buttons;
    s32 value;
    char textBuffer[32];

    buttons = pad->repeated | pad->groupRepeated;
    if (buttons & PAD_LEFT) {
        D_00550AEC--;
        D_00550AEC &= SAVE_FLAG_BYTE_INDEX_MASK;
    }
    if (buttons & PAD_RIGHT) {
        D_00550AEC++;
        D_00550AEC &= SAVE_FLAG_BYTE_INDEX_MASK;
    }
    value = saveFlagByteGet(D_00550AEC);
    if (buttons & PAD_TRIANGLE) {
        value++;
        value &= 0xFF;
    }
    if (buttons & PAD_CROSS) {
        value--;
        value &= 0xFF;
    }
    if (buttons & PAD_SQUARE) {
        value = (value - 10) & 0xFF;
    }
    if (buttons & PAD_CIRCLE) {
        value = (value + 10) & 0xFF;
    }
    saveFlagByteSet(D_00550AEC, value);
    sprintf(textBuffer, DEBUG_FONT_PREFIX "#%02d: %03d", D_00550AEC, value);
    xglFontDebugPrintf(0x10, 0x18, textBuffer);
}

/* Debug menu over the pad: row 0 toggles the flag half, row 1 steps the bit index and sets or clears
 * the bit through func_001B8BA0; the strings print the half name, the bit index and the bit. */
/* Mode names of the angle menu: the flag value selects one. */
const char *D_003E63A0[] = { "NORMAL", D_00550B00 };

void debugAngleMenuUpdate(void)
{
  unsigned int unitStep;
  PadRecord *pad = PadData;
  char menuTextBuffer[32];
  s32 menuButtons;
  s32 heldButtons;
  s32 indexDelta;
  s32 bit;
  s32 newRow;
  s32 newHalf;
  s32 newBitIndex;
  heldButtons = pad->held;
  menuButtons = pad->repeated | pad->groupRepeated;
  indexDelta = 0;
  if (menuButtons & (PAD_UP | PAD_DOWN))
  {
    newRow = 1 - gDebugMenuPage;
    gDebugMenuPage = newRow;
  }
  bit = func_001B8B58(gDebugAngle, gDebugAngleFlag);
  switch (gDebugMenuPage)
  {
    case 0:
      if (menuButtons & (PAD_LEFT | PAD_RIGHT | PAD_TRIANGLE | PAD_CROSS))
    {
      newHalf = 1 - gDebugAngleFlag;
      gDebugAngleFlag = newHalf;
    }
      break;

    case 1:
      if (menuButtons & (PAD_LEFT | PAD_RIGHT))
    {
      if (menuButtons & PAD_LEFT)
      {
        /* Codegen-forcing: a literal -1 here, and a literal 1 in the PAD_RIGHT branch below, do not match;
         * gDebugMenuPage is 1 in this case, so it supplies the step of one. */
        unitStep = 1;
        indexDelta = (!(heldButtons & PAD_SQUARE)) ? (-unitStep) : (-10);
      }
      if (menuButtons & PAD_RIGHT)
      {
        indexDelta = (!(heldButtons & PAD_SQUARE)) ? (gDebugMenuPage) : (10);
      }
      newBitIndex = (gDebugAngle + indexDelta) & DEBUG_MODE_BIT_INDEX_MASK;
      gDebugAngle = newBitIndex;
    }
      if (menuButtons & (PAD_TRIANGLE | PAD_CROSS))
    {
      bit = 1 - func_001B8B58(gDebugAngle, gDebugAngleFlag);
      func_001B8BA0(gDebugAngle, gDebugAngleFlag, bit);
    }
      break;

  }

  sprintf(&menuTextBuffer[0], gDebugCursorString);
  xglFontDebugPrintf(8, (gDebugMenuPage * 8) + 0x18, &menuTextBuffer[0]);
  sprintf(&menuTextBuffer[0], "\022\010\020MODE: %s", D_003E63A0[gDebugAngleFlag]);
  xglFontDebugPrintf(0x10, 0x18, &menuTextBuffer[0]);
  sprintf(&menuTextBuffer[0], "\022\010\020#%04d: %d", gDebugAngle, bit);
  xglFontDebugPrintf(0x10, 0x20, &menuTextBuffer[0]);
}

/* Same editor over the second bitmap: LEFT/RIGHT move the bit index (SQUARE held: steps of ten),
 * TRIANGLE/CROSS toggle the bit, and the index and the bit value are shown. */
void debugBitmapSecondEditor(void)
{
    PadRecord *pad = PadData;
    s32 buttons;
    s32 groupRepeated;
    s32 held;
    s32 step;
    s32 bit;
    char textBuffer[32];

    /* separate load: groupRepeated goes through its own local, unlike the byte editor below (required to match) */
    groupRepeated = pad->groupRepeated;
    buttons = pad->repeated | groupRepeated;
    held = pad->held;
    step = 0;
    if (buttons & (PAD_LEFT | PAD_RIGHT)) {
        if (buttons & PAD_LEFT) {
            step = (held & PAD_SQUARE) ? -10 : -1;
        }
        if (buttons & PAD_RIGHT) {
            step = (held & PAD_SQUARE) ? 10 : 1;
        }
        D_00550B04 = (D_00550B04 + step) & DEBUG_BITMAP_INDEX_MASK;
    }
    bit = bitmapSecondTestBit(D_00550B04);
    if (buttons & (PAD_TRIANGLE | PAD_CROSS)) {
        bit = 1 - bit;
        bitmapSecondSetBit(D_00550B04, bit);
    }
    sprintf(textBuffer, "\022\010\020#%04d: %d", D_00550B04, bit);
    xglFontDebugPrintf(0x10, 0x18, textBuffer);
}

extern s32 D_00550B08;
extern s32 D_003E63D0[];
extern const char *D_003E63A8[];
/* Random table editor: UP/DOWN pick a row (9 random kinds and GOLD), LEFT/RIGHT step the row's index (wrapping at
 * 192), and TRIANGLE/CROSS/SQUARE/CIRCLE change the value by +1/-1/-10/+10 (GOLD: +-1 and +-1000). */
/* Kind names of the random table editor (the GOLD entry is its money line). */
const char *D_003E63A8[] = {
    "ITEM  ", "WEAPON", "ARMOR ", "ACC   ", "FRAME ", "ENERGY", "CPU   ", "DISK  ", "EVENT ", "GOLD",
};

/* Item index chosen for each random table kind. */
s32 D_003E63D0[10] = { 0 };

void debugRandomTableEditor(void)
{
    s32 buttons;
    s32 index;
    s32 step;
    s32 value;
    s32 i;
    char textBuffer[32];

    buttons = PadData[0].repeated | PadData[0].groupRepeated;
    if (buttons & PAD_UP) {
        long lo = 0, hi = DEBUG_RANDOM_KIND_COUNT;
        D_00550B08 = (D_00550B08 != lo) ? D_00550B08 - 1 : hi;
    }
    if (buttons & PAD_DOWN) {
        long lo = 0, hi = DEBUG_RANDOM_KIND_COUNT;
        D_00550B08 = (D_00550B08 == hi) ? lo : D_00550B08 + 1;
    }
    index = D_003E63D0[D_00550B08];
    if (buttons & (PAD_LEFT | PAD_RIGHT)) {
        step = (buttons & PAD_LEFT) ? -1 : 0;
        if (buttons & PAD_RIGHT) {
            step = 1;
        }
        index += step;
        if (index < 0) {
            index += INVENTORY_CATEGORY_CAPACITY;
        }
        if (index >= INVENTORY_CATEGORY_CAPACITY) {
            index -= INVENTORY_CATEGORY_CAPACITY;
        }
        D_003E63D0[D_00550B08] = index;
    }
    if (D_00550B08 < DEBUG_RANDOM_KIND_COUNT) {
        value = itemCountGet(D_00550B08, index);
        step = 0;
        if (buttons & PAD_TRIANGLE) {
            step = 1;
        }
        if (buttons & PAD_CROSS) {
            step = -1;
        }
        if (buttons & PAD_SQUARE) {
            step = -10;
        }
        if (buttons & PAD_CIRCLE) {
            step = 10;
        }
        value += step;
        if (value < 0) {
            value += DEBUG_RANDOM_VALUE_LIMIT;
        }
        if (value >= DEBUG_RANDOM_VALUE_LIMIT) {
            value -= DEBUG_RANDOM_VALUE_LIMIT;
        }
        if (step != 0) {
            itemCountSet(D_00550B08, index, value);
        }
    } else {
        value = itemCountGet(INVENTORY_KIND_MONEY, 0);
        step = 0;
        if (buttons & PAD_TRIANGLE) {
            step = 1;
        }
        if (buttons & PAD_CROSS) {
            step = -1;
        }
        if (buttons & PAD_SQUARE) {
            step = -1000;
        }
        if (buttons & PAD_CIRCLE) {
            step = 1000;
        }
        value += step;
        if (value < 0) {
            value += DEBUG_GOLD_LIMIT;
        }
        if (value > DEBUG_GOLD_LIMIT - 1) {
            value -= DEBUG_GOLD_LIMIT;
        }
        if (step != 0) {
            itemCountSet(INVENTORY_KIND_MONEY, 0, value);
        }
    }
    sprintf(textBuffer, gDebugCursorString);
    xglFontDebugPrintf(0x8, D_00550B08 * 8 + 0x18, textBuffer);
    for (i = 0; i < DEBUG_RANDOM_KIND_COUNT; i++) {
        sprintf(textBuffer, DEBUG_FONT_PREFIX "%s #%03d: %2d", D_003E63A8[i], D_003E63D0[i],
                      itemCountGet(i, D_003E63D0[i]));
        xglFontDebugPrintf(0x10, i * 8 + 0x18, textBuffer);
    }
    /* i is now DEBUG_RANDOM_KIND_COUNT: the name entry of the GOLD row. */
    sprintf(textBuffer, DEBUG_FONT_PREFIX "%s:  %8d", D_003E63A8[i], itemCountGet(INVENTORY_KIND_MONEY, 0));
    xglFontDebugPrintf(0x10, 0x60, textBuffer);
}

/* Sound effect tester: UP/DOWN pick the page (bank or index), LEFT/RIGHT step the selected value, CIRCLE plays
 * the voice for the bank base plus index, and CROSS runs the sound reset. */
/* Sound ids of the foot SE tester. */
short D_003E63F8[] = { 1, 64, 90, 96, 128, 160, 175, 185, 201, 236, 0, 0 };

/* Map names of the SE tester banks; the NULLs pad the list. */
const char *D_003E6410[] = {
    "SYSTEM", "FOOT", "BREAK", "MAP_M", "MAP_BG", "MAP00_M", "MAP00_BG", "MAP00_FOOT", "MAP00", "MAP00b", 0, 0,
};

void debugSeTester(void)
{
    s32 buttons;
    char textBuffer[32];

    buttons = PadData[0].repeated | PadData[0].groupRepeated;
    if (buttons & (PAD_UP | PAD_DOWN)) {
        D_00550B0C = (D_00550B0C + 1) & 1;
    }
    if (buttons & PAD_LEFT) {
        if (D_00550B0C == 0) {
            /* 64-bit limits: the original compares against long variables (gives the original compare/select code) */
            long lo = 0, hi = 9;
            D_00550B10 = (lo < D_00550B10) ? D_00550B10 - 1 : hi;
        } else {
            long lo = 0, hi = 99;
            D_00550B14 = (lo < D_00550B14) ? D_00550B14 - 1 : hi;
        }
    }
    if (buttons & PAD_RIGHT) {
        if (D_00550B0C == 0) {
            long lo = 0, hi = 9;
            D_00550B10 = (D_00550B10 < hi) ? D_00550B10 + 1 : lo;
        } else {
            long lo = 0, hi = 99;
            D_00550B14 = (D_00550B14 < hi) ? D_00550B14 + 1 : lo;
        }
    }
    if (buttons & PAD_CIRCLE) {
        seVoiceStartDefault(D_003E63F8[D_00550B10] + D_00550B14);
    }
    if (buttons & PAD_CROSS) {
        soundChannelsReset();
    }
    sprintf(textBuffer, gDebugCursorString);
    xglFontDebugPrintf(0x8, D_00550B0C * 8 + 0x18, textBuffer);
    sprintf(textBuffer, DEBUG_FONT_PREFIX "BANK: %s", D_003E6410[D_00550B10]);
    xglFontDebugPrintf(0x10, 0x18, textBuffer);
    sprintf(textBuffer, DEBUG_FONT_PREFIX "INDEX: %d", D_00550B14);
    xglFontDebugPrintf(0x10, 0x20, textBuffer);
}

/* Foot SE tester: UP/DOWN pick the page (bank or number), LEFT/RIGHT step the selected value and CIRCLE plays
 * the sound with that bank and number. */
/* The (0, 0, 0, 1) vector given to the foot SE. */
Vector4 D_003E6440 = { 0.0f, 0.0f, 0.0f, 1.0f };

void debugFootSeTester(void)
{
    s32 buttons;
    char textBuffer[32];

    buttons = PadData[0].repeated | PadData[0].groupRepeated;
    if (buttons & (PAD_UP | PAD_DOWN)) {
        D_00550B18 = (D_00550B18 + 1) & 1;
    }
    if (buttons & PAD_LEFT) {
        if (D_00550B18 == 0) {
            /* 64-bit limits: the original compares against long variables (gives the original compare/select code) */
            long lo = 0, hi = 4;
            D_00550B1C = (lo < D_00550B1C) ? D_00550B1C - 1 : hi;
        } else {
            long lo = 0, hi = 3;
            D_00550B20 = (lo < D_00550B20) ? D_00550B20 - 1 : hi;
        }
    }
    if (buttons & PAD_RIGHT) {
        if (D_00550B18 == 0) {
            long lo = 0, hi = 4;
            D_00550B1C = (D_00550B1C < hi) ? D_00550B1C + 1 : lo;
        } else {
            long lo = 0, hi = 3;
            D_00550B20 = (D_00550B20 < hi) ? D_00550B20 + 1 : lo;
        }
    }
    if (buttons & PAD_CIRCLE) {
        soundCueSeCommand(D_00550B1C, D_00550B20, 0, &D_003E6440);
    }
    sprintf(textBuffer, gDebugCursorString);
    xglFontDebugPrintf(0x8, D_00550B18 * 8 + 0x18, textBuffer);
    sprintf(textBuffer, DEBUG_FONT_PREFIX "BANK: %d", D_00550B1C);
    xglFontDebugPrintf(0x10, 0x18, textBuffer);
    sprintf(textBuffer, DEBUG_FONT_PREFIX "NUM: %d", D_00550B20);
    xglFontDebugPrintf(0x10, 0x20, textBuffer);
}

/* Scalars of the debug menus (the sdata items), the SE and UMN names, in address order. */
char D_00550AD8[4] = "SE";
s32 D_00550ADC = 0;
s32 D_00550AE0 = 0;
s32 D_00550AE4 = 0;
s32 D_00550AE8 = 0;
s32 D_00550AEC = 0;
s32 gDebugMenuPage = 0;
s32 gDebugAngleFlag = 0;
s32 gDebugAngle = 0;
char D_00550B00[4] = "UMN";
s32 D_00550B04 = 0;
s32 D_00550B08 = 0;
s32 D_00550B0C = 0;
s32 D_00550B10 = 0;
s32 D_00550B14 = 0;
s32 D_00550B18 = 0;
s32 D_00550B1C = 0;
s32 D_00550B20 = 0;
/* .sdata: one more word after the sound cue number; nothing reads it. */
s32 D_00550B24 = 0;
