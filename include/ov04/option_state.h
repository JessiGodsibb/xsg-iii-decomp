#ifndef INCLUDE_OV04_OPTION_STATE_H
#define INCLUDE_OV04_OPTION_STATE_H

#include "shared.h"
#include "ov04/board.h"

/* The OV04 save image at gOptionWords (0x00AAD620, 0xF620 bytes): optionStateSave copies it out whole and
 * optionStateLoad copies it back. */
/* Bits of OptionState.flags that the cheat codes toggle. */
#define OPTION_STAGE_ONMEMORY 0x2000
#define OPTION_EDIT_UNLIMITED 0x4000 /* the board editor allows a placement after its warning */
#define OPTION_MASTER_CODE 0x8000

typedef struct OptionState {
    int bitmapWords[5];            /* 0x000: character bits in word 0, stage bits from word 1 */
    s16 bestTimeFrames[100][5];    /* 0x014: per stage, ascending; -1 when there is no result */
    s16 bestScores[100][5];        /* 0x3FC: per stage, descending; not sure of the score metric */
    s16 reverseCameraX;            /* 0x7E4: 1 negates the right stick X input */
    s16 reverseCameraY;            /* 0x7E6: 1 negates the right stick Y input */
    s16 cameraSpeed;               /* 0x7E8: 0..2; the camera input is scaled by cameraSpeed + 1 */
    s16 confirmButton;             /* 0x7EA: pad button that confirms, circle (0x20) or cross (0x40) */
    s16 characterIndex[4];         /* 0x7EC: the selected characters, 0..20 */
    int flags;                     /* 0x7F4: initialization, unlock, option and cheat bits */
    signed char liftPad[4];        /* 0x7F8: saved controller port of each lift lane */
    unsigned char unmodeled_7FC[4];
    BoardImage savedStages[10];    /* 0x800: the boards saved with the options (gEntryCellTable boards 82..91) */
} OptionState;

extern OptionState gOptionWords;
/* The OptionState in the save data of main (0x004B714C): only 4-aligned. */
typedef OptionState SavedOptionState __attribute__((aligned(4)));
extern SavedOptionState gOptionSaveImage;
extern s8 gCheatCodesEnabled;
extern s8 gMasterCodeActive;

#endif
