#include "common.h"
#include "shared.h"
#include "ov02/battle_slot.h"
#include "ov02/mons_slot_run.h"

void battleSlotRelease();

/* Ends a task (battleTaskRelease): the fade steps, screenFlashTick, screenFillEnd and msgObjRelease call it. */
void battleTaskRelease(void *task)
{
    battleSlotRelease(task);
}

/* Bits of a slot record's flags word: 0x1 the claim bit of battleSlotClaim, 0x2 and 0x4 the update and draw sweep skip bits. */
/* Entries in the two-entry callback table gMonsCallbackTable (static: its name stays, see the report). */

#include "ov02/tu025.h"

static CallbackSlot gMonsCallbackTable[BATTLE_CALLBACK_SLOT_COUNT];

/* Clears both entries of the callback table (battleSlotClear on each). */
void monsSlotClearAll(void)
{
    int i;

    for (i = 0; i < BATTLE_CALLBACK_SLOT_COUNT; i++) {
        battleSlotClear(&gMonsCallbackTable[i]);
    }
}

/* Update sweep over the callback table: runs each entry's update unless flags has the update-skip bit. */
void monsSlotRunUpdate(void)
{
    SlotCallback updateHook;
    int i;

    for (i = 0; i < BATTLE_CALLBACK_SLOT_COUNT; i++) {
        updateHook = gMonsCallbackTable[i].updateHook;
        if (updateHook != 0 && !(gMonsCallbackTable[i].claimAndSkipFlags & BATTLE_SLOT_SKIP_UPDATE)) {
            updateHook(&gMonsCallbackTable[i]);
        }
    }
}

/* Draw sweep over the callback table: runs each entry's draw unless flags has the draw-skip bit. */
void monsSlotRunDraw(void)
{
    SlotCallback drawHook;
    int i;

    for (i = 0; i < BATTLE_CALLBACK_SLOT_COUNT; i++) {
        drawHook = gMonsCallbackTable[i].drawHook;
        if (drawHook != 0 && !(gMonsCallbackTable[i].claimAndSkipFlags & BATTLE_SLOT_SKIP_DRAW)) {
            drawHook(&gMonsCallbackTable[i]);
        }
    }
}

/* Claims the first free entry of the callback table: returns it, or 0 when both entries are claimed. */
CallbackSlot *monsSlotClaim(void)
{
    int i;

    for (i = 0; i < BATTLE_CALLBACK_SLOT_COUNT; i++) {
        if (battleSlotClaim(&gMonsCallbackTable[i].claimAndSkipFlags)) {
            return &gMonsCallbackTable[i];
        }
    }
    return 0;
}
