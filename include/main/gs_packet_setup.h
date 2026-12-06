#ifndef INCLUDE_MAIN_GS_PACKET_SETUP_H
#define INCLUDE_MAIN_GS_PACKET_SETUP_H

typedef int s32;

void gsFlagBlockAClear(void);

void gsFlagBlockASet(s32 enabled);

/*
 * Steps the fade of block A (up by 0.1 per call while fadeIn is set, down otherwise, held in 0..1) and, while the
 * fade is not zero, adds the fade band to the scratchpad batch and flushes it.
 */
void gsFadeBandDrawA(void);

void gsFlagBlockBClear(void);

void gsFlagBlockBSet(s32 enabled);

/*
 * Steps the fade of block B the same way, and while it is not zero adds the frame page 0 and the fade to the
 * batch through movieFrameSetFade.
 */
void gsFadeOverlayDrawB(void);

#endif /* INCLUDE_MAIN_GS_PACKET_SETUP_H */
