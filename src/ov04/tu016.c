/*
 * OV04 original TU 16: 0x00a9e368..0x00a9f6e0 (22 functions)
 */
#include "common.h"
#include "main/tu007.h"
#include "ov04/board.h"
#include "ov04/get_019.h"
#include "ov04/tu002.h"
#include "ov04/tu004.h"
#include "ov04/tu008.h"
#include "ov04/tu014.h"
#include "ov04/tu020.h"

typedef int s32;

/* Bit of ScreenModeControl.modeBits: SCREEN_MODE_DEMO_INPUT replays demoButtons instead of the pads. */
#define SCREEN_MODE_DEMO_INPUT 0x10

/* Operand value that turns a script switch off (commands that set or clear one mode flag). */
#define SCRIPT_OPERAND_OFF 0xC

/* Operand value that turns a script switch on. */
#define SCRIPT_SWITCH_ON 10

/* Pad button bits of ScreenModeControl.demoButtons. */
#define PAD_L2 0x0001
#define PAD_R2 0x0002
#define PAD_L1 0x0004
#define PAD_R1 0x0008
#define PAD_TRIANGLE 0x0010
#define PAD_CIRCLE 0x0020
#define PAD_CROSS 0x0040
#define PAD_SQUARE 0x0080

extern s16 D_00AA9052;
extern s16 D_00AA9054;
extern s16 D_00AA7820[];
extern s16 D_00AA7850[];
void func_0030C160(int status) __attribute__((noreturn));

extern PadRecord D_4B3470[2];
extern s16 gOv04ScriptCursor;
extern s16 gOv04ScriptStepPhase;
extern s16 gOv04LatchedWord;
extern s16 D_00AA905A;
extern s16 D_00AA905C;
extern s16 D_00AA905E;
extern s16 D_00AA9060[];
void func_00A9EA40(void);

void ov04ScriptSetHeldButtons(void);
void ov04ScriptClearStateBit08(void);
void ov04ScriptEnableTableEntry(void);
void ov04ScriptSetStateBit01(void);
void ov04ScriptSetStateBit20(void);
void ov04ScriptShowMessage(void);
void ov04StepExpireActor(void);
void ov04StepLatchEntry(void);
void ov04StepLatchIdAndOperands(void);
void ov04StepLatchPair(void);

/* Runs the board script while modeBits 0x08 is set: executes commands until one waits, then counts down the wait or
   waits for the button (press or release) the script names. */
void ov04ScriptUpdate(void)
{
    EntryCoord coord;
    s16 record;

    if (!(gScreenModeControlStorage.modeBits & 8)) {
        return;
    }
    if (Get_Rnd(0, 0) == 0) {
        record = Get_Rnd(0, 8) + 0x4A;
        recordSetScaleXY(record, Get_Rnd(50, 150) / 200.0f, 4.0f);
    }
    while (gOv04ScriptStepPhase == 0) {
        switch (D_00AA7850[gOv04ScriptCursor]) {
        case 0:
            func_00A9EA40();
            break;
        case 1:
            ov04ScriptSetStateBit20();
            break;
        case 2:
            ov04ScriptSetStateBit01();
            break;
        case 3:
            ov04StepLatchEntry();
            break;
        case 4:
            ov04StepLatchPair();
            break;
        case 5:
            ov04StepLatchIdAndOperands();
            break;
        case 6:
            ov04ScriptEnableTableEntry();
            break;
        case 7:
            ov04StepExpireActor();
            break;
        case 8:
            ov04ScriptSetHeldButtons();
            break;
        case 9:
            ov04ScriptSetDemoButtons();
            break;
        case 10:
            ov04ScriptSetDemoInput();
            break;
        case 11:
            ov04ScriptApplyNextEntry();
            break;
        case 12:
            ov04ScriptShowMessage();
            break;
        case 13:
            ov04ScriptShowActorMessage();
            break;
        case 14:
            ov04ScriptShowLiftMessage();
            break;
        case 15:
            ov04ScriptShowCellMessage();
            break;
        case 16:
            ov04ScriptShowScreenMessage();
            break;
        case 17:
            ov04ScriptCloseMessages();
            break;
        case 18:
            ov04ScriptNoop();
            break;
        case 19:
            ov04ScriptClearStateBit08();
            break;
        }
    }
    switch (gOv04ScriptStepPhase) {
    case 1:
        if (gOv04LatchedWord-- <= 0) {
            gOv04ScriptStepPhase = 0;
            gOv04LatchedWord = -1;
        }
        break;
    case 2:
        if (D_00AA905C == 10) {
            switch (D_00AA905A) {
            case 2:
                if (D_4B3470[0].pressed & PAD_CIRCLE) {
                    gOv04ScriptStepPhase = 0;
                }
                break;
            case 3:
                if (D_4B3470[0].pressed & PAD_CROSS) {
                    gOv04ScriptStepPhase = 0;
                }
                break;
            case 4:
                if (D_4B3470[0].pressed & PAD_TRIANGLE) {
                    gOv04ScriptStepPhase = 0;
                }
                break;
            case 5:
                if (D_4B3470[0].pressed & PAD_SQUARE) {
                    gOv04ScriptStepPhase = 0;
                }
                break;
            case 6:
                if (D_4B3470[0].pressed & PAD_L1) {
                    gOv04ScriptStepPhase = 0;
                }
                break;
            case 7:
                if (D_4B3470[0].pressed & PAD_R1) {
                    gOv04ScriptStepPhase = 0;
                }
                break;
            case 8:
                if (D_4B3470[0].pressed & PAD_L2) {
                    gOv04ScriptStepPhase = 0;
                }
                break;
            case 9:
                if (D_4B3470[0].pressed & PAD_R2) {
                    gOv04ScriptStepPhase = 0;
                }
                break;
            }
            if (gOv04ScriptStepPhase == 0) {
                soundPlay(-1, 5, 2);
            }
        } else {
            switch (D_00AA905A) {
            case 2:
                if (!(D_4B3470[0].held & PAD_CIRCLE)) {
                    gOv04ScriptStepPhase = 0;
                }
                break;
            case 3:
                if (!(D_4B3470[0].held & PAD_CROSS)) {
                    gOv04ScriptStepPhase = 0;
                }
                break;
            case 4:
                if (!(D_4B3470[0].held & PAD_TRIANGLE)) {
                    gOv04ScriptStepPhase = 0;
                }
                break;
            case 5:
                if (!(D_4B3470[0].held & PAD_SQUARE)) {
                    gOv04ScriptStepPhase = 0;
                }
                break;
            case 6:
                if (!(D_4B3470[0].held & PAD_L1)) {
                    gOv04ScriptStepPhase = 0;
                }
                break;
            case 7:
                if (!(D_4B3470[0].held & PAD_R1)) {
                    gOv04ScriptStepPhase = 0;
                }
                break;
            case 8:
                if (!(D_4B3470[0].held & PAD_L2)) {
                    gOv04ScriptStepPhase = 0;
                }
                break;
            case 9:
                if (!(D_4B3470[0].held & PAD_R2)) {
                    gOv04ScriptStepPhase = 0;
                }
                break;
            }
        }
        break;
    case 3:
        if (gMovingActorSlots.slots[D_00AA905E].id != -1) {
            actorTableQueryPosition(D_00AA905E, &coord, 0.0f, 0.0f, 0.0f);
            if (coord.cellGroupIndex == D_00AA9060[0]
                && coord.rowIndex == D_00AA9060[1]
                && coord.columnIndex == D_00AA9060[2]) {
                gOv04ScriptStepPhase = 0;
            }
        }
        break;
    }
}

int ov04ScriptFindSection(void)
{
    s16 cursor;

    D_00AA9052 = -1;
    D_00AA9054 = -1;
    for (cursor = 0; cursor < 0xC00 && D_00AA7850[cursor] != 0x14;
         cursor += 1 + D_00AA7820[D_00AA7850[cursor]]) {
        if (D_00AA7850[cursor] == 0x12 && D_00AA7850[cursor + 1] == gScreenModeControlStorage.stageNumber) {
            D_00AA9052 = cursor + 2;
            break;
        }
    }
    if (D_00AA9052 == -1) {
        gScreenModeControlStorage.modeBits &= ~8;
        return 0;
    }
    for (; cursor < 0xC00; cursor += 1 + D_00AA7820[D_00AA7850[cursor]]) {
        if (D_00AA7850[cursor] == 0x13) {
            D_00AA9054 = cursor;
            break;
        }
    }
    if (D_00AA9054 == -1) {
        func_0030C160(1);
    }
    func_00A989B0(0x37E, 0x4A, 0x20, 0x38, 0x10, 0, -1, 0.5f);
    gOv04ScriptStepPhase = 0;
    gOv04ScriptCursor = D_00AA9052;
    gScreenModeControlStorage.modeBits |= 8;
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu016", func_00A9EA40);

extern s16 gOv04ScriptWords[];

/* Script command: sets or clears bit 0x20 of ScreenModeControl.modeBits from the operand under gOv04ScriptCursor (a
 * halfword index into gOv04ScriptWords) and advances the cursor past command and operand. */
void ov04ScriptSetStateBit20(void)
{
    if (gOv04ScriptWords[gOv04ScriptCursor] == SCRIPT_OPERAND_OFF) {
        gScreenModeControlStorage.modeBits &= ~0x20;
    } else {
        gScreenModeControlStorage.modeBits |= 0x20;
    }
    gOv04ScriptCursor += 2;
}

void ov04ScriptSetStateBit01(void)
{

    if (gOv04ScriptWords[gOv04ScriptCursor] == 1) {
        gScreenModeControlStorage.modeBits |= 1;
    } else {
        gScreenModeControlStorage.modeBits &= ~1;
    }
    gOv04ScriptCursor += 2;
}

void ov04StepLatchEntry(void)
{
    u16 scriptWord;

    gOv04ScriptStepPhase = 1;
    scriptWord = gOv04ScriptWords[gOv04ScriptCursor];
    gOv04ScriptCursor += 2;
    gOv04LatchedWord = scriptWord;
}

/* Script command: enters step state 2 (gOv04ScriptStepPhase) with the command's two operands latched. */
void ov04StepLatchPair(void)
{

    gOv04ScriptStepPhase = 2;
    D_00AA905A = D_00AA7850[gOv04ScriptCursor + 1];
    D_00AA905C = D_00AA7850[gOv04ScriptCursor + 2];
    gOv04ScriptCursor += 3;
}

/* Script command: enters step state 3 (gOv04ScriptStepPhase) with an id and the three operands that follow it latched. */
void ov04StepLatchIdAndOperands(void)
{

    gOv04ScriptStepPhase = 3;
    D_00AA905E = D_00AA7850[gOv04ScriptCursor + 1];
    D_00AA9060[0] = D_00AA7850[gOv04ScriptCursor + 2];
    D_00AA9060[1] = D_00AA7850[gOv04ScriptCursor + 3];
    D_00AA9060[2] = D_00AA7850[gOv04ScriptCursor + 4];
    gOv04ScriptCursor += 5;
}


void ov04ScriptEnableTableEntry(void)
{

    func_00A83C20(gOv04ScriptWords[gOv04ScriptCursor], 1);
    gOv04ScriptCursor += 2;
}

void actorTableExpireLongest(void);

void ov04StepExpireActor(void)
{

    actorTableExpireLongest();
    gOv04ScriptCursor += 1;
}

void gsFlagBlockASet(s32 enabled);

/* Script command 8: replaces the pads by the eight buttons switched on in the next eight script words. */
void ov04ScriptSetHeldButtons(void)
{

    gScreenModeControlStorage.modeBits |= SCREEN_MODE_DEMO_INPUT;
    gScreenModeControlStorage.demoButtons = 0;
    if (D_00AA7850[gOv04ScriptCursor + 1] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons = PAD_CIRCLE;
    }
    if (D_00AA7850[gOv04ScriptCursor + 2] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_CROSS;
    }
    if (D_00AA7850[gOv04ScriptCursor + 3] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_TRIANGLE;
    }
    if (D_00AA7850[gOv04ScriptCursor + 4] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_SQUARE;
    }
    if (D_00AA7850[gOv04ScriptCursor + 5] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_L1;
    }
    if (D_00AA7850[gOv04ScriptCursor + 6] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_L2;
    }
    if (D_00AA7850[gOv04ScriptCursor + 7] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_R1;
    }
    if (D_00AA7850[gOv04ScriptCursor + 8] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_R2;
    }
    gsFlagBlockASet(1);
    gOv04ScriptCursor += 9;
}

/* Script command: switches the pads to demo input and presses the demo buttons whose operand is on (circle, cross,
 * triangle, square, L1, L2, R1, R2 in operand order). */
void ov04ScriptSetDemoButtons(void)
{

    gScreenModeControlStorage.modeBits |= SCREEN_MODE_DEMO_INPUT;
    gScreenModeControlStorage.demoButtons = 0;
    if (D_00AA7850[gOv04ScriptCursor + 1] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons = PAD_CIRCLE;
    }
    if (D_00AA7850[gOv04ScriptCursor + 2] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_CROSS;
    }
    if (D_00AA7850[gOv04ScriptCursor + 3] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_TRIANGLE;
    }
    if (D_00AA7850[gOv04ScriptCursor + 4] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_SQUARE;
    }
    if (D_00AA7850[gOv04ScriptCursor + 5] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_L1;
    }
    if (D_00AA7850[gOv04ScriptCursor + 6] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_L2;
    }
    if (D_00AA7850[gOv04ScriptCursor + 7] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_R1;
    }
    if (D_00AA7850[gOv04ScriptCursor + 8] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_R2;
    }
    gOv04ScriptCursor += 9;
}

void ov04ScriptSetDemoInput(void)
{

    if (gOv04ScriptWords[gOv04ScriptCursor] == SCRIPT_OPERAND_OFF) {
        gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_DEMO_INPUT;
        gsFlagBlockASet(0);
    } else {
        gScreenModeControlStorage.modeBits |= SCREEN_MODE_DEMO_INPUT;
        gsFlagBlockASet(1);
    }
    gOv04ScriptCursor += 2;
}


s32 ov04ScriptApplyNextEntry(void)
{
    s32 newScriptCursor;

    ov04CallEntryRoutine(gOv04ScriptWords[gOv04ScriptCursor]);
    newScriptCursor = (u16) gOv04ScriptCursor + 2;
    gOv04ScriptCursor = newScriptCursor;
    return newScriptCursor;
}


/* Script command: plays a sound, then draws the message whose id is operand 1 at the position of operands 2 and 3;
 * operand 4 is 0xF for the flagOperandSet variant. */
void ov04ScriptShowMessage(void)
{
    s32 flagOperandSet = D_00AA7850[gOv04ScriptCursor + 4] == 0xF;

    soundPlay(-1, 5, 4);
    messageShowEntry(D_00AA7850[gOv04ScriptCursor + 1], 0x1D, D_00AA7850[gOv04ScriptCursor + 2],
                  D_00AA7850[gOv04ScriptCursor + 3], -1, -1, 0, 0, 2.5f, flagOperandSet, 0x802F4F5F);
    gOv04ScriptCursor += 5;
}

void ov04ScriptShowActorMessage(void)
{
    s32 flag = D_00AA7850[gOv04ScriptCursor + 4] == 15;

    s16 actor;

    soundPlay(-1, 5, 4);
    actor = D_00AA7850[gOv04ScriptCursor + 5];
    if (gMovingActorSlots.slots[actor].motionState != 3) {
        messageShowEntry(D_00AA7850[gOv04ScriptCursor + 1], 0x1D,
            D_00AA7850[gOv04ScriptCursor + 2], D_00AA7850[gOv04ScriptCursor + 3],
            actor, -1, 0, 0, 2.5f, flag, 0x802F4F5F);
    } else {
        messageShowEntry(D_00AA7850[gOv04ScriptCursor + 1], 0x1D,
            D_00AA7850[gOv04ScriptCursor + 2], D_00AA7850[gOv04ScriptCursor + 3],
            -1, actor + 0xF1, 0, 0, 2.5f, flag, 0x802F4F5F);
    }
    gOv04ScriptCursor += 6;
}

void ov04ScriptShowLiftMessage(void)
{
    s32 flag = D_00AA7850[gOv04ScriptCursor + 4] == 0xF;
    s16 slot = D_00AA7850[gOv04ScriptCursor + 5] + 157;

    soundPlay(-1, 5, 4);
    messageShowEntry(D_00AA7850[gOv04ScriptCursor + 1], 0x1D,
        D_00AA7850[gOv04ScriptCursor + 2], D_00AA7850[gOv04ScriptCursor + 3],
        -1, slot, 0, 0, 2.5f, flag, 0x802F4F5F);
    gOv04ScriptCursor += 6;
}


void ov04ScriptShowCellMessage(void)
{
    EntryCoord coord;
    TransformPosition position;
    s32 flag = D_00AA7850[gOv04ScriptCursor + 4] == 0xF;

    soundPlay(-1, 5, 4);
    coord.cellGroupIndex = D_00AA7850[gOv04ScriptCursor + 5];
    coord.rowIndex = D_00AA7850[gOv04ScriptCursor + 6];
    coord.columnIndex = D_00AA7850[gOv04ScriptCursor + 7];
    boardCellCenter(&coord, &position);
    messageShowEntry(D_00AA7850[gOv04ScriptCursor + 1], 0x1D,
        D_00AA7850[gOv04ScriptCursor + 2], D_00AA7850[gOv04ScriptCursor + 3],
        -1, -1, &position.vector, 0, 2.5f, flag, 0x802F4F5F);
    gOv04ScriptCursor += 8;
}

void ov04ScriptShowScreenMessage(void)
{
    s32 flag = D_00AA7850[gOv04ScriptCursor + 4] == 0xF;
    Vector4 position;

    soundPlay(-1, 5, 4);
    position.x = D_00AA7850[gOv04ScriptCursor + 5];
    position.y = D_00AA7850[gOv04ScriptCursor + 6];
    position.z = 0;
    position.w = 2.0f;
    messageShowEntry(D_00AA7850[gOv04ScriptCursor + 1], 0x1D,
        D_00AA7850[gOv04ScriptCursor + 2], D_00AA7850[gOv04ScriptCursor + 3],
        -1, -1, 0, &position, 2.5f, flag, 0x802F4F5F);
    gOv04ScriptCursor += 7;
}


void ov04ScriptCloseMessages(void)
{
    s32 index;

    soundPlay(-1, 5, 5);
    for (index = 31; index >= 0; index--) {
        if (gScreenModeControlStorage.messageTable.messageActive[index] == 1
            && gScreenModeControlStorage.messageTable.messageKind[index] == 0x1D) {
            messageSlotsReset(index);
            break;
        }
    }
    gOv04ScriptCursor++;
}

void ov04ScriptNoop(void)
{

}

void ov04ScriptClearStateBit08(void)
{

    gOv04ScriptStepPhase = 4;
    gScreenModeControlStorage.modeBits &= ~8;
    gOv04ScriptCursor += 1;
}

