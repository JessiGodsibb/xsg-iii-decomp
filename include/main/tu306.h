/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_MAIN_TU306_H
#define INCLUDE_MAIN_TU306_H

/* The slot playback object of an actor: curves, base matrix and per-slot matrix table (defined in tu306.c). */
struct SlotPlayback;

int slotPlaybackRangeEnd(struct SlotPlayback *playback, unsigned int slotIndex);
float slotPlaybackFocusValue(struct SlotPlayback *playback, unsigned int slotIndex);

#endif /* INCLUDE_MAIN_TU306_H */
