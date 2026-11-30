/*
 * OV04 original TU 15: 0x00a9dd40..0x00a9e368 (10 functions)
 */
#include "common.h"
#include "ov04/board.h"
#include "ov04/libc.h"
#include "ov04/tu015.h"
#include "ov04/tu020.h"

typedef int s32;
s32 soundSlotSetVolume(s32 index, s32 level, s32 extra);


extern char D_00ABE3C8[];
extern char D_00ABE3D0[];
int soundSlotStartNumbered(int slot, const char *name);

void musicPlay(s16 music)
{
    if (gScreenModeControlStorage.music != music) {
        switch (music) {
        case 0:
            soundSlotStartNumbered(0, D_00ABE3C8);
            break;
        case 1:
            soundSlotStartNumbered(0, D_00ABE3D0);
            break;
        }
        gScreenModeControlStorage.music = music;
        soundSlotSetVolume(0, 255, 0);
    }
}


void soundDefaultSlotReset(void) {
    gScreenModeControlStorage.music = -1;
    soundSlotSetVolume(0, 0, 0x1E);
}


int textIsNoLineStartChar(const unsigned char *character)
{
    const unsigned char *text = D_00ABCEA0 + D_00ABCE90[0x24D];
    s16 length = strlen((const char *)text);
    s32 i;

    for (i = 0; i < length; i += 2) {
        if (character[0] == text[i] && character[1] == text[i + 1]) {
            return 1;
        }
    }
    return 0;
}

/* Returns 1 when character is the full-width space (EUC-JP 0xA1A1). */
s32 textIsFullWidthSpace(const unsigned char *character)
{
    unsigned char space[] = "\xA1\xA1";

    if (character[0] == space[0] && character[1] == space[1]) {
        return 1;
    }
    return 0;
}

s16 textFindChar(const unsigned char *text, const unsigned char *character)
{
    s16 length = strlen((const char *)text);
    s32 i;

    for (i = 0; i < length; i += 2) {
        if (character[0] == text[i] && character[1] == text[i + 1]) {
            return i / 2;
        }
    }
    return -1;
}

void textCopyRange(unsigned char *destination, const unsigned char *source, s16 first, s16 last)
{
    s32 i;

    for (i = 0; i < last - first + 1; i++) {
        destination[i] = source[first + i];
    }
    destination[last - first + 1] = 0;
}

void textInsert(char *text, const char *insert, short position, short count)
{
    short length = strlen(text);
    short insertLength = strlen(insert);
    int i;

    if (count == -1) {
        count = insertLength;
    }
    for (i = length - 1; i >= position; i--) {
        text[i + count] = text[i];
    }
    for (i = 0; i < count; i++) {
        text[position + i] = insert[i];
    }
    text[length + count] = 0;
}


void textDeleteRange(unsigned char *text, s16 first, s16 last)
{
    s16 length = strlen((const char *)text);
    s32 i;

    if (first < length) {
        for (i = 0; i < length - last; i++) {
            text[first + i] = text[last + i + 1];
        }
        text[length - (last - first)] = 0;
    }
}

s16 textFind(const signed char *text, const signed char *pattern)
{
    s32 i;
    s32 j;

    for (i = 0; i < strlen((const char *) text); i++) {
        for (j = 0; j < strlen((const char *) pattern) && text[i + j] == pattern[j]; j++) {
        }
        if (j == strlen((const char *) pattern)) {
            return i;
        }
    }
    return -1;
}

/* Searches high-byte characters, skipping ASCII bytes, and stores the last matched byte index. */
s16 textFindSkippingAscii(const unsigned char *text, const unsigned char *pattern, s16 *last)
{
    int first;
    s16 scan;
    s16 matched;
    int success;

    for (first = 0; first < strlen((const char *)text); first++) {
        matched = 0;
        scan = first;
        success = 1;
        if (text[scan] < 0x7F) {
            continue;
        }
        for (; matched < strlen((const char *)pattern); scan++) {
            if (scan >= strlen((const char *)text)) {
                success = 0;
                break;
            }
            if (text[scan] < 0x7F) {
                continue;
            }
            if (text[scan] != pattern[matched++]) {
                success = 0;
                break;
            }
        }
        if (success == 1) {
            *last = scan - 1;
            return first;
        }
    }
    return -1;
}
