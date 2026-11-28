#include "common.h"
#include "main/tu279.h"


void textAgeWindow(void *);

/* Per-frame update of one text tag: runs the steps its tagFlags select (countdown, frame
 * advance, timer, progress), then the wait state, pad input and completion checks. */
void textTagUpdate(TextTag *tag) {
    extern void textTagTickCountdown(TextTag *);
    extern void textTagAdvanceFrame(TextTag *);
    extern void textTagTimerAdvance(TextTag *);
    extern void textTagTickTimer(TextTag *);
    extern void textTagAdvanceProgress(TextTag *);
    extern void textTagUpdateWaitState(TextTag *);
    extern void textTagPollPadInput(TextTag *);
    extern void textTagDrainNodes(TextTag *);
    extern void textTagCompletionCheck(TextTag *);
    extern void textTagTryResolveWait(TextTag *);

    tag->tagFlags &= ~0x100;
    textAgeWindow(&tag->bufferHead);
    if (tag->tagFlags & 0x80) {
        textTagTickCountdown(tag);
    }
    if (tag->tagFlags & 0x200) {
        textTagAdvanceFrame(tag);
    }
    if (tag->tagFlags & 0x2) {
        textTagTimerAdvance(tag);
    }
    if (tag->tagFlags & 0x4) {
        textTagTickTimer(tag);
    }
    if (tag->tagFlags & 0x10) {
        textTagAdvanceProgress(tag);
    }
    if (tag->tagFlags & 0x16) {
        return;
    }
    textTagUpdateWaitState(tag);
    if (tag->tagFlags & 0x10) {
        return;
    }
    textTagPollPadInput(tag);
    if (tag->inputHandlingBits & 0x10) {
        textTagDrainNodes(tag);
    }
    textTagCompletionCheck(tag);
    if (tag->tagFlags & 0x96) {
        return;
    }
    if (tag->tagFlags & 0x400) {
        textTagTryResolveWait(tag);
    }
}

typedef unsigned short u16;

/* Port 0 of PadData (the controller record of xgl_pad.c; include/main/tu007.h has the full layout). */
typedef struct PadPort {
    u8 unk_00[0x28];
    u16 held;              /* 0x28 */
    u16 pressed;           /* 0x2A */
} PadPort;

extern PadPort PadData[2];
extern u16 gPadDataPressed[];

/* PadData[0].pressed, one symbol with the same address */
void textTagTickCountdown(TextTag *tag)
{
    unsigned int ticks;
    ticks = tag->ticksLeft;
    if (ticks != 0)
    {
        tag->ticksLeft = ticks + 0xFF;
        return;
    }
    tag->tagFlags &= ~0x80;
}

void textTagAdvanceFrame(TextTag *tag)
{
    tag->frameCount = tag->frameCount + 1;
    if (tag->frameCount >= 0xC)
    {
        tag->tagFlags &= ~0x200;
    }
}

f32 textStepAdvanceRate();

/* Advances the timer by one frame step. At 1.0 the timer stops; with input bit 0x1 and no
 * flags 0x60 the frame counter (flag 0x200) starts from zero. */
void textTagTimerAdvance(TextTag *tag) {
    f32 updatedTimer;

    updatedTimer = tag->timer + textStepAdvanceRate();
    tag->timer = updatedTimer;
    if (updatedTimer < 1.0f) {
        return;
    }
    if (tag->inputHandlingBits & 0x1) {
        if (!(tag->tagFlags & 0x60)) {
            tag->tagFlags |= 0x200;
            tag->frameCount = 0;
        }
    }
    tag->timer = 1.0f;
    tag->tagFlags &= ~0x62;
}

s32 stepStateResetToPending(void *);

void textTagTickTimer(TextTag *tag) {
    f32 remaining;

    remaining = tag->timer - textStepAdvanceRate();
    tag->timer = remaining;
    if (!(remaining > 0.0f)) {
        tag->timer = 0.0f;
        tag->tagFlags &= ~0x64;
        stepStateResetToPending(tag);
    }
}

void textTagAdvanceProgress(TextTag *tag) {
    f32 progress;

    progress = tag->progress + textStepAdvanceRate();
    tag->progress = progress;
    if (!(progress < 1.0f)) {
        tag->progress = 1.0f;
        tag->tagFlags &= ~0x10;
    }
}

s32 stepStateMarkStarted();

void textTagUpdateWaitState(TextTag *tag)
{
    extern s32 stepStateSyncWindow();
    s32 updatedFlags;
    s32 *updatedFlagsPointer;

    if (tag->readCursor == tag->writeCursor && tag->bufferHead == 0 && *tag->readCursor != 0)
    {
        if (tag->inputHandlingBits & 4)
        {
            stepStateSyncWindow(tag);
            stepStateMarkStarted(tag, 0);
        }
        if (tag->inputHandlingBits & 8)
        {
            if (!(!(gPadDataPressed[0] & 0x20)))
            {
                stepStateSyncWindow(tag);
                stepStateMarkStarted(tag, 0);
            }
            else
            {
                /* The flags go through a pointer: the compiled code keeps the local in memory. */
                updatedFlags = tag->tagFlags | 0x100;
                updatedFlagsPointer = &updatedFlags;
                tag->tagFlags = *updatedFlagsPointer;
            }
        }
    }
}

void textTagPollPadInput(TextTag *tag)
{
    extern s32 stepStateAdvanceText();
    if (tag->inputHandlingBits & 8)
    {
        if (PadData[0].pressed & 0x20)
        {
            stepStateAdvanceText(tag, 2);
            return;
        }
        if (PadData[0].held & 0x20)
        {
            stepStateAdvanceText(tag, 1);
            return;
        }
        stepStateAdvanceText(tag, 0);
        return;
    }
    stepStateAdvanceText(tag, 0);
}

void textTagDrainNodes(TextTag *tag) {
    extern s32 stepStateSyncWindow(void *);
    extern s32 stepStateAdvanceText(void *, s32);
    s8 *previousNode;

    if (gPadDataPressed[0] & 0x40) {
        tag->unk_62 = 0;
        do {
            previousNode = tag->writeCursor;
            stepStateAdvanceText(tag, 0);
            if (*tag->writeCursor != 0) {
                stepStateSyncWindow(tag);
            }
        } while (previousNode != tag->writeCursor);
    }
}

/* Completion check: when the read and write cursors are at the end of the text, flags 0x400
 * are set for the input handling the tag selects and flag 0x100 is always set. */
void textTagCompletionCheck(TextTag *tag) {
    if (tag->readCursor != tag->writeCursor || tag->bufferHead != 0 || *tag->readCursor != 0) {
        return;
    }
    if (tag->inputHandlingBits & 0x4) {
        tag->tagFlags |= 0x400;
    }
    if (tag->inputHandlingBits & 0x8) {
        if (gPadDataPressed[0] & 0x20) {
            tag->tagFlags |= 0x400;
        }
    }
    if (tag->inputHandlingBits & 0x10) {
        if (gPadDataPressed[0] & 0x40) {
            tag->tagFlags |= 0x400;
        }
    }
    tag->tagFlags |= 0x100;
}

s32 stepStateUpdateHold(void *);
s32 func_0030EF98(s32, s32 *);

void textTagTryResolveWait(TextTag *tag) {
    if (func_0030EF98(tag->unk_4C, "<f") == 0) {
        stepStateUpdateHold(tag);
        return;
    }
    tag->tagFlags |= 0x800;
}
