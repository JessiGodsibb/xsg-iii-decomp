/* header_harvest: hand-maintained (the functions of ov02/kaogura). */
#ifndef INCLUDE_OV02_KAOGURA_H
#define INCLUDE_OV02_KAOGURA_H

#include "shared.h"

/* The picture a slot shows: bat\\bat_face\\<name>.jpg. */
typedef struct SoundSlotImage {
    const char *name;
    float unk_04;                       /* copied to the slot record's unk_84 */
} SoundSlotImage;

/* flags argument of soundSlotStart: the side the slot is placed on. */
#define SOUND_SLOT_FLAG_LEFT 1
#define SOUND_SLOT_FLAG_RIGHT 2

/* Starts slot index: shows image (if any) and loads the caption text of captionName (if any). */
void soundSlotStart(int index, const SoundSlotImage *image, const char **captionName, int flags);
void soundSlotsShutdown(void);
s32 soundSlotsAllFree(void);
void soundGroupOnClearFlag(void);
void soundGroupOffSetFlag(void);
void soundSlotsInit(void);

#endif /* INCLUDE_OV02_KAOGURA_H */
