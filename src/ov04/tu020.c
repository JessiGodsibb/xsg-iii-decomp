/*
 * OV04 original TU 20: 0x00aa0c00..0x00aa3d40 (17 functions)
 */
#include "common.h"
#include "ov04/board.h"
#include "ov04/tu020.h"
#include "ov04/tu022.h"
#include "ov04/main_calls.h"

void blendStateResetMode(TextStep *step, s32 mode);
s32 xglCdReadQueueClear(void);
s32 func_001B64D8(s32, s32);
void func_001B6BD8(void);
s32 func_00AA0C30(void);

void ov04CdReadQueueInit(void) {
    func_001B64D8(0xE00000, 0x01200000);
    xglCdReadQueueClear();
    func_001B6BD8();
    func_00AA0C30();
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu020", func_00AA0C30);

INCLUDE_ASM("asm/nonmatchings/ov04/tu020", func_00AA17B0);

void func_0018E940(int id, void *bankAddress);
int func_0018EBE8(int id);
extern void *gLoadedSoundBank;

/* Loads sound bank `bank` + 0x100 from OV04 file `fileNumber` (or, when `loaded` is set, from the data already at
   gLoadedSoundBank) and waits until the sound driver has taken it. */
void soundBankLoad(int bank, s16 fileNumber, signed char loaded)
{
    struct CdFileRequest request;
    void *data;

    if (!loaded) {
        xglCdFileRequestClear(&request);
        request.path = gOv04FileNames[fileNumber];
        data = xglCdReadRecordAllocate(&request);
        while (func_001B60B8(0) != 0) {
            xglSleep();
        }
    } else {
        data = gLoadedSoundBank;
    }
    func_0018E940(bank + 0x100, data);
    while (func_0018EBE8(bank + 0x100) > 0) {
        xglSleep();
    }
    func_001B6798(data);
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu020", func_00AA23C0);

INCLUDE_ASM("asm/nonmatchings/ov04/tu020", func_00AA2B50);

INCLUDE_ASM("asm/nonmatchings/ov04/tu020", func_00AA2D28);

extern s16 *D_00ABCE94;

int messageShowEntry(s16 entry, s16 kind, s16 x, s16 y, s16 actor, s16 transform,
    Vector4 *world, Vector4 *screen, f32 scale, signed char flag, int color)
{
    s32 offset = gTextOffsets[entry];
    s32 slot;

    if (gTextDefaultX[entry] >= -1022) {
        x = gTextDefaultX[entry];
    }
    if (gTextDefaultY[entry] >= -1022) {
        y = gTextDefaultY[entry];
    }
    slot = func_00AA2D28(gTextData + offset, kind, x, y, actor, transform,
        world, screen, scale, flag, color);
    if (gTextDefaultX[entry] == -2048) {
        gScreenModeControlStorage.textX[slot] = (512.0f - gScreenModeControlStorage.textWidth[slot]) * 0.5f;
        return slot;
    }
    switch (D_00ABCE94[entry]) {
    case 1:
        gScreenModeControlStorage.textX[slot] -= gScreenModeControlStorage.textWidth[slot];
        break;
    case 2:
        gScreenModeControlStorage.textX[slot] -= gScreenModeControlStorage.textWidth[slot];
        gScreenModeControlStorage.textY[slot] -= gScreenModeControlStorage.textHeight[slot];
        break;
    case 3:
        gScreenModeControlStorage.textY[slot] -= gScreenModeControlStorage.textHeight[slot];
        break;
    }
    return slot;
}

/* Resets one message slot, or all 32 when selection is -1. */
void messageSlotsReset(s16 selection)
{
    s32 first;
    s32 last;
    s32 index;

    if (selection == -1) {
        first = 0;
        last = 31;
    } else {
        first = selection;
        last = selection;
    }
    for (index = first; index <= last; index++) {
        blendStateResetMode(&gScreenModeControlStorage.messageTable.messages[index].step, 0);
        gScreenModeControlStorage.messageTable.messageActive[index] = 0;
    }
}

void messageCloseKind(s16 kind)
{
    s32 index;

    for (index = 0; index <= 32; index++) {
        if (gScreenModeControlStorage.messageTable.messageKind[index] == kind
            && gScreenModeControlStorage.messageTable.messageActive[index] == 1) {
            blendStateResetMode(&gScreenModeControlStorage.messageTable.messages[index].step, 0);
            gScreenModeControlStorage.messageTable.messageActive[index] = 0;
        }
    }
}

s16 messageFindKind(s16 kind)
{
    s32 index;

    for (index = 0; index <= 32; index++) {
        if (gScreenModeControlStorage.messageTable.messageKind[index] == kind
            && gScreenModeControlStorage.messageTable.messageActive[index] == 1) {
            return index;
        }
    }
    return -1;
}

void messageTableClear(void)
{
    s32 index;

    for (index = 0; index < 32; index++) {
        gScreenModeControlStorage.messageTable.messageActive[index] = 0;
        gScreenModeControlStorage.messageTable.messageActor[index] = -1;
        gScreenModeControlStorage.messageTable.messageTransform[index] = -1;
        gScreenModeControlStorage.messageTable.messagePosition[index].x =
            gScreenModeControlStorage.messageTable.messagePosition[index].y =
            gScreenModeControlStorage.messageTable.messagePosition[index].z =
            gScreenModeControlStorage.messageTable.messagePosition[index].w = 0.0f;
    }
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu020", func_00AA34E0);

INCLUDE_ASM("asm/nonmatchings/ov04/tu020", func_00AA3998);


void ov04CallEntryRoutine(s16 entryId) {
    func_00AA3998(OV04_TEXT(entryId));
}

void screenDefaultsSet(void)
{
    gScreenModeControlStorage.unk_180 = 0x12C;
    gScreenModeControlStorage.unk_160 = 8.0f;
    gScreenModeControlStorage.unk_164 = 408.0f;
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu020", func_00AA3C68);
