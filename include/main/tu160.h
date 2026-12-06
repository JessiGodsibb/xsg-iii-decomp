/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_MAIN_TU160_H
#define INCLUDE_MAIN_TU160_H

#include "shared.h"

typedef void (*CompletionCallback)(void);

/* Status header record at gPadStatusMasks: the pad masks of the frame (+0x00 held, +0x02 pressed, +0x04 repeated,
 * +0x06 pressed in the previous frame) and the two group words at +0x08 and +0x0A. */
typedef struct PadStatusMasks {
    unsigned short held;
    unsigned short pressed;
    unsigned short repeated;
    unsigned short previousPressed;
    unsigned short unk_08;
    unsigned short unk_0A;
} PadStatusMasks;

/* A 16-bit level that steps toward a target level. */
typedef struct SteppedValue {
    s16 level;
    s16 targetLevel;
} SteppedValue;

/* The scratchpad text buffer numbers and formatted texts are written to. */
extern char *gFontNumberBuffer;

/* The two pulse bytes of the frame. */
u8 statusByte0Get(void);
u8 statusByte1Get(void);

/* Returns the pad status record of the frame. */
PadStatusMasks *getStatusHeader(void);

/* Appends a completionCallback to the completion list and keeps it null-terminated; a null completionCallback clears the list. */
void completionCallbackAdd(CompletionCallback completionCallback);

/* Sets the level and the target level of stepped. */
void setSteppedValue(SteppedValue *stepped, s16 currentLevel, s16 targetLevel);
/* Sets the target level of stepped. */
void setSteppedTarget(SteppedValue *stepped, s16 targetLevel);
/* Moves the level one step toward the target level per frame and stops on it. */
void stepValueTowardTarget(SteppedValue *stepped);

/* Resets the completion callbacks, the pad status and the block status counter. */
void completionBlockClear(void);
/* Clears / sets bits of the low and high status masks the pad status is filtered with. */
void clearStatusBits(s32 clearLowBits, s32 clearHighBits);
void setStatusBits(s32 setLowBits, s32 setHighBits);
/* 1 when only PAD_CIRCLE / only PAD_CROSS is pressed this frame and nothing was pressed the frame before. */
s32 statusHeaderIsReadyMode20(void);
s32 statusHeaderIsReadyMode40(void);
/* 1 when L1, R1 and SELECT are held and START is pressed (the soft reset). */
s32 statusHeaderTestFlags(void);
/* Sends scratchpad command 0x0A with argument and exchanges the two swap words; swapWordsRestore exchanges them
   back. */
void swapWordsSendCommand(s32 argument);
void swapWordsRestore(void);
void statusBlockFrameUpdate(void);

#endif /* INCLUDE_MAIN_TU160_H */
