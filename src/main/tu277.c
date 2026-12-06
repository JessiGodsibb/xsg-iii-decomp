#include "common.h"

typedef int s32;

static s32 gMovieCurrentIndex;

void movieResetCurrentIndex(void) {
    gMovieCurrentIndex = -1;
}

s32 sceneBit1Get(void);
s32 rgDispModelGetMatchedEntryFlags(void);

/* Refreshes gMovieCurrentIndex: -1 while scene bit 1 is set, otherwise the
 * entry index that rgDispModel matched. */
void movieRefreshCurrentIndex(void) {
    if (sceneBit1Get() != 0) {
        gMovieCurrentIndex = -1;
    } else {
        gMovieCurrentIndex = rgDispModelGetMatchedEntryFlags();
    }
}

extern unsigned short gPadDataPressed[];
s32 followSlotKeyTextCopy(char *buffer, s32 index);
int strcmp(const char *a, const char *b);

/* Takes the current movie index when the pad bit 0x80 is pressed and the
 * entry's name equals wantedName: stores it in *takenIndex and clears
 * gMovieCurrentIndex. Returns 1 when taken, 0 otherwise. */
s32 movieTakeCurrentIndexByName(s32 *takenIndex, const char *wantedName) {
    char entryName[48];

    if (gMovieCurrentIndex == -1) {
        return 0;
    }
    if ((gPadDataPressed[0] & 0x80) == 0) {
        return 0;
    }
    if (followSlotKeyTextCopy(entryName, gMovieCurrentIndex) == 0) {
        return 0;
    }
    if (strcmp(wantedName, entryName) != 0) {
        return 0;
    }
    *takenIndex = gMovieCurrentIndex;
    gMovieCurrentIndex = -1;
    return 1;
}

s32 movieGetCurrentIndex(void) {
    return gMovieCurrentIndex;
}

void followSlotsClear(void);

void movieClearWorkBuffer(void) {
    followSlotsClear();
}

/* .sbss, autobss: the uninitialized data of this file, in address order. */
static s32 gMovieCurrentIndex;
