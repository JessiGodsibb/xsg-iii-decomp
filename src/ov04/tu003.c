/*
 * OV04 original TU 3: 0x00a864a8..0x00a870a8 (4 functions)
 */
#include "common.h"
#include "ov04/tu003.h"
#include "ov04/get_019.h"
#include "ov04/board.h"
#include "ov04/tu004.h"
#include "ov04/tu020.h"
#include "ov04/option_state.h"
#include "main/tu118.h"


/* Empties board boardIndex of gEntryCellTable, or all 102 boards with -1, and resets the editor cursor. */
void boardClear(s16 boardIndex)
{
    s32 first;
    s16 end;
    s32 i;
    s32 group;
    s32 row;
    s32 column;
    s32 lift;
    BoardImage *image;

    if (boardIndex == -1) {
        first = 0;
        end = 102;
    } else {
        first = boardIndex;
        end = boardIndex + 1;
    }
    for (i = first; i < end; i++) {
        image = &gEntryCellTable[i];
        for (group = 0; group < BOARD_CELL_GROUPS; group++) {
            for (row = 0; row < BOARD_ROWS; row++) {
                for (column = 0; column < BOARD_COLUMNS; column++) {
                    image->cells[group * (BOARD_ROWS * BOARD_COLUMNS) + row * BOARD_COLUMNS + column] = 0;
                    gScreenModeControlStorage.cellTransforms[group * (BOARD_ROWS * BOARD_COLUMNS) + row * BOARD_COLUMNS
                                                             + column] = -1;
                }
            }
        }
        for (lift = 0; lift < LIFT_COUNT; lift++) {
            image->liftCoords[lift].cellGroupIndex = image->liftCoords[lift].rowIndex
                = image->liftCoords[lift].columnIndex = 0;
            image->liftTravel[lift] = -1;
            image->liftDirection[lift] = 0;
        }
        image->counterA = 1;
        image->counterB = 1;
    }
    gScreenModeControlStorage.cursor.cellGroupIndex = 9;
    gScreenModeControlStorage.cursor.rowIndex = 4;
    gScreenModeControlStorage.cursor.columnIndex = 9;
    gScreenModeControlStorage.target = gScreenModeControlStorage.cursor;
    gScreenModeControlStorage.lastMessage = -1;
    gScreenModeControlStorage.modeBits &= ~1;
    gScreenModeControlStorage.placedKindAD = 0;
    gScreenModeControlStorage.placedKindC = 0;
    gScreenModeControlStorage.placedKindD = 0;
    gScreenModeControlStorage.inputDelayTicks = 0;
    /* Slots 6 up to the moving actors; not sure what slot 6 holds. */
    for (i = 6; i < MOVING_ACTOR_TRANSFORM_FIRST; i++) {
        gTransformPool->slots[i].kind = -1;
    }
}

void boardPlaceRandomBlocks(s16 boardIndex)
{
    BoardImage *board = &gEntryCellTable[boardIndex];
    s16 group;
    s16 row;
    s16 column;
    s32 i;

    for (i = 15; i >= 0; i--) {
        group = Get_Rnd(0, BOARD_CELL_GROUPS - 1);
        row = Get_Rnd(0, BOARD_ROWS - 1);
        column = Get_Rnd(0, BOARD_COLUMNS - 1);
        board->cells[row * BOARD_COLUMNS + group * (BOARD_ROWS * BOARD_COLUMNS) + column] = 1;
    }
}

/* Creates the models of board boardIndex (its cells and lifts), counts the placed kinds and checks the master
   code pattern. */
void boardModelsCreate(s16 boardIndex)
{
    BoardImage *board = &gEntryCellTable[boardIndex];
    EntryCoord coord;
    s16 group;
    s16 row;
    s16 column;
    s16 lift;
    s16 step;
    s16 railSlot;
    s16 cell;
    s16 kindOffset;

    gScreenModeControlStorage.placedKindAD = 0;
    gScreenModeControlStorage.placedKindC = 0;
    gScreenModeControlStorage.placedKindD = 0;
    for (group = 0; group < BOARD_CELL_GROUPS; group++) {
        for (row = 0; row < BOARD_ROWS; row++) {
            for (column = 0; column < BOARD_COLUMNS; column++) {
                cell = board->cells[row * BOARD_COLUMNS + group * (BOARD_ROWS * BOARD_COLUMNS) + column];
                if (!(cell >= 6 && cell <= 13)) {
                    /* gBoardCellKindTable[cell].modelKind, read as word cell * 7 of the table through a short
                       index (the original truncates the word index to 16 bits; a field access does not). */
                    kindOffset = cell * (sizeof(ScreenEffectEntry) / sizeof(int));
                    if (((int *) gBoardCellKindTable)[kindOffset] != -1) {
                        coord.cellGroupIndex = group;
                        coord.rowIndex = row;
                        coord.columnIndex = column;
                        boardCellModelCreate(&coord);
                        if (cell >= 1 && cell <= 5) {
                            gScreenModeControlStorage.placedKindAD++;
                        }
                        if (cell >= 19 && cell <= 23) {
                            gScreenModeControlStorage.placedKindAD++;
                            gScreenModeControlStorage.placedKindD++;
                        }
                        if (cell >= 14 && cell <= 18) {
                            gScreenModeControlStorage.placedKindC++;
                        }
                    }
                }
            }
        }
    }
    for (lift = 0; lift < LIFT_COUNT; lift++) {
        if (board->liftTravel[lift] == -1) {
            continue;
        }
        cell = board->cells[board->liftCoords[lift].rowIndex * BOARD_COLUMNS
            + board->liftCoords[lift].cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
            + board->liftCoords[lift].columnIndex];
        railSlot = LIFT_RAIL_FIRST_SLOT + lift * LIFT_RAIL_SLOTS;
        coord = board->liftCoords[lift];
        for (step = 0; step < board->liftTravel[lift]; step++) {
            coord.cellGroupIndex += gDirectionCellStepX[board->liftDirection[lift]];
            coord.rowIndex += gDirectionCellStepY[board->liftDirection[lift]];
            coord.columnIndex += gDirectionCellStepZ[board->liftDirection[lift]];
            boardCellTransformSetup(railSlot + 1 + step, &coord, 24);
            board->cells[coord.rowIndex * BOARD_COLUMNS
                + coord.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + coord.columnIndex] = 24;
        }
        boardCellTransformSetup(railSlot, &board->liftCoords[lift], 24);
        boardCellTransformSetup(LIFT_FIRST_SLOT + lift, &board->liftCoords[lift], cell);
        boardCellTransformSetup(LIFT_END_FIRST_SLOT + lift, &coord, cell);
        gTransformPool->slots[LIFT_END_FIRST_SLOT + lift].opacity = 0.5f;
    }
    if ((gGameLoopRuntimeStorage.flags & 0x8000000) && board->cells[BOARD_CELL_INDEX(4, 3, 1)] == 6
        && board->cells[BOARD_CELL_INDEX(9, 4, 1)] == 7 && board->cells[BOARD_CELL_INDEX(9, 3, 5)] == 8
        && board->cells[BOARD_CELL_INDEX(5, 3, 6)] == 9
        && board->cells[BOARD_CELL_INDEX(4, 2, 10)] == board->cells[BOARD_CELL_INDEX(4, 3, 1)]
        && board->cells[BOARD_CELL_INDEX(4, 3, 14)] == board->cells[BOARD_CELL_INDEX(9, 4, 1)]
        && board->cells[BOARD_CELL_INDEX(6, 4, 17)] == board->cells[BOARD_CELL_INDEX(9, 3, 5)]) {
        gOptionWords.flags |= OPTION_MASTER_CODE;
    }
    messageCloseKind(0x12);
    messageCloseKind(0x15);
}

/* Moves the whole board one cell in direction, or shows message 0x22E when a cell would leave it. */
void boardShift(s16 direction)
{
    BoardImage *board = gEntryCellTable;
    BoardImage *spare = D_00AA47C0;
    s16 group;
    s16 row;
    s16 column;
    s16 i;
    s16 lift;
    s32 destinationOffset;
    s32 destGroup;
    s32 destRow;
    s32 destColumn;
    s32 blocked = 0;

    for (group = 0; group < BOARD_CELL_GROUPS; group++) {
        for (row = 0; row < BOARD_ROWS; row++) {
            for (column = 0; column < BOARD_COLUMNS; column++) {
                if (board->cells[BOARD_CELL_INDEX(group, row, column)] != 0) {
                    if (group + gDirectionCellStepX[direction] < 1
                        || group + gDirectionCellStepX[direction] > 17) {
                        blocked = 1;
                        break;
                    }
                    if (row + gDirectionCellStepY[direction] < 1
                        || row + gDirectionCellStepY[direction] > 7) {
                        blocked = 1;
                        break;
                    }
                    if (column + gDirectionCellStepZ[direction] < 1
                        || column + gDirectionCellStepZ[direction] > 17) {
                        blocked = 1;
                        break;
                    }
                }
            }
            if (blocked == 1) {
                break;
            }
        }
        if (blocked == 1) {
            break;
        }
    }
    if (blocked == 1) {
        boardEditorShowMessage(0x22E);
        return;
    }
    for (group = 0; group < BOARD_CELL_GROUPS; group++) {
        for (row = 0; row < BOARD_ROWS; row++) {
            for (column = 0; column < BOARD_COLUMNS; column++) {
                spare->cells[row * BOARD_COLUMNS + group * (BOARD_ROWS * BOARD_COLUMNS) + column]
                    = board->cells[row * BOARD_COLUMNS + group * (BOARD_ROWS * BOARD_COLUMNS) + column];
            }
        }
    }
    for (group = 1; group < BOARD_CELL_GROUPS - 1; group++) {
        for (row = 1; row < BOARD_ROWS; row++) {
            for (column = 1; column < BOARD_COLUMNS - 1; column++) {
                destColumn = (column + gDirectionCellStepZ[direction] + 16) % 17;
                destRow = (row + gDirectionCellStepY[direction] + 6) % 7;
                destGroup = (group + gDirectionCellStepX[direction] + 16) % 17;
                /* The destination is a byte offset plus the board address (row and column first, then the group),
                   as the original adds it. */
                destinationOffset = (destRow * BOARD_COLUMNS + destColumn) * sizeof(s16);
                destinationOffset += destGroup * (BOARD_ROWS * BOARD_COLUMNS) * sizeof(s16);
                ((s16 *) (destinationOffset + (u32) board))[BOARD_CELL_INDEX(1, 1, 1)]
                    = spare->cells[row * BOARD_COLUMNS + group * (BOARD_ROWS * BOARD_COLUMNS) + column];
            }
        }
    }
    for (i = 0; i < LIFT_COUNT; i++) {
        if (board->liftTravel[i] != -1) {
            board->liftCoords[i].cellGroupIndex
                = (board->liftCoords[i].cellGroupIndex + gDirectionCellStepX[direction] + 16) % 17 + 1;
            board->liftCoords[i].rowIndex
                = (board->liftCoords[i].rowIndex + gDirectionCellStepY[direction] + 6) % 7 + 1;
            board->liftCoords[i].columnIndex
                = (board->liftCoords[i].columnIndex + gDirectionCellStepZ[direction] + 16) % 17 + 1;
        }
    }
    for (lift = 6; lift < MOVING_ACTOR_TRANSFORM_FIRST; lift++) {
        gTransformPool->slots[lift].kind = -1;
    }
    boardModelsCreate(0);
}
