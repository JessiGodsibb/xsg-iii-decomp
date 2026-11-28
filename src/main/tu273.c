#include "common.h"

typedef unsigned char u8;

typedef signed char s8;

typedef float f32;

typedef union MovieOverlayWord {
    int i;
    f32 f;
} MovieOverlayWord;

/* Movie overlay entry (the MovieOverlayEntry of tu282.c): type byte at +0x02,
   enable flag at +0x03, scale at +0x0C. */
typedef struct MovieOverlayEntry {
    u8 unk_00[0x02];
    s8 type;
    s8 enableFlag;
    int *unk_04;
    int *unk_08;
    f32 scale;
    MovieOverlayWord unk_10;
} MovieOverlayEntry;

void movieOverlayEntrySetType(MovieOverlayEntry *entry, s8 type) {
    entry->type = type;
}

void objectResetScale(MovieOverlayEntry *entry) {
    entry->scale = 1.0f;
}

/* Sets the enable flag at +0x03. Enabling also stores the float 1.0 at +0x10,
   disabling stores int 0 there. */
void movieOverlayEntrySetEnabled(MovieOverlayEntry *entry, int enabled) {
    if (enabled != 0) {
        entry->unk_10.f = 1.0f;
    } else {
        entry->unk_10.i = 0;
    }
    entry->enableFlag = enabled;
}
