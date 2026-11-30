/*
 * OV04 original TU 4: 0x00a870a8..0x00a8deb0 (40 functions)
 */
#include "common.h"
#include "main/tu045.h"
#include "ov04/get_017.h"
#include "ov04/board.h"
#include "ov04/effect_record.h"
#include "ov04/get_019.h"
#include "ov04/libc.h"
#include "ov04/tu002.h"
#include "ov04/tu004.h"
#include "ov04/tu003.h"
#include "ov04/tu006.h"
#include "ov04/tu007.h"
#include "ov04/tu008.h"
#include "ov04/tu009.h"
#include "ov04/tu013.h"
#include "ov04/tu015.h"
#include "ov04/tu014.h"
#include "ov04/tu018.h"
#include "ov04/tu020.h"
#include "ov04/option_state.h"
#include "ov04/pad.h"
#include "ov04/main_calls.h"
#include "main/xgl_cd.h"


typedef signed char s8;
typedef int s32;



/* Direct indexing changes address instruction order in boardCellModelCreate and boardCheckSpaceAbove. */
static inline s16 *entryCellAt(s32 cellIndex)
{
    return &gEntryCellTable->cells[cellIndex];
}

s32 boardCheckSpaceAbove(EntryCoord *coord, s16 cellValue);
s32 boardCheckHeadroomBelow(EntryCoord *coord);
s32 boardCheckNeighbourFacing(EntryCoord *coord, s16 cellValue);
s32 boardCheckSlopeExit(EntryCoord *coord, s16 cellValue);
s16 boardFindFreeLift(void);
s32 boardPlaceLift(EntryCoord *coord, s16 cellValue);
void boardCellModelCreate(EntryCoord *coord);
s32 actorTableOverlapsCell(s16 actorIndex, EntryCoord *coord);
s16 transformPoolFindAt(EntryCoord *coord);
void boardEditorShowMessage(s16 message);
s32 boardRemoveCell(EntryCoord *coord);

/* Message ids passed to boardEditorShowMessage (board editor messages), named after the condition that raises them. */
#define MESSAGE_LIMIT_KIND_A_AND_D 0x21F
#define MESSAGE_LIMIT_KIND_C 0x220
#define MESSAGE_LIMIT_KIND_D 0x221
#define MESSAGE_NO_FREE_LIFT 0x222
#define MESSAGE_CURSOR_OUT_OF_BOARD 0x223
#define MESSAGE_TARGET_OUT_OF_BOARD 0x224
#define MESSAGE_TARGET_TOO_FAR 0x225
#define MESSAGE_TARGET_OCCUPIED 0x226
#define MESSAGE_TARGET_ABOVE_KIND_C 0x227
#define MESSAGE_TARGET_ABOVE_KIND_D 0x228
#define MESSAGE_TARGET_AXIS_LOCKED 0x229
#define MESSAGE_COUNTER_A_AT_MAXIMUM 0x22A
#define MESSAGE_COUNTER_A_AT_MINIMUM 0x22B
#define MESSAGE_COUNTER_B_AT_MAXIMUM 0x22C
#define MESSAGE_COUNTER_B_AT_MINIMUM 0x22D
#define MESSAGE_LOCKED_CELL_PLACE 0x230
#define MESSAGE_LOCKED_CELL_COPY 0x231
#define MESSAGE_LOCKED_CELL_ERASE 0x232

/* Places cellValue on the board cell at coord. Returns 1 when placed, 0 when refused (a refusal shows its message). */
s32 boardPlaceCell(EntryCoord *coord, s16 cellValue) {
    s32 cellIndex = coord->rowIndex * BOARD_COLUMNS + coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
        + coord->columnIndex;
    s16 currentCell = gEntryCellTable->cells[cellIndex];
    s32 actorIndex;

    if (currentCell == cellValue) {
        return 0;
    }
    if (boardCheckSpaceAbove(coord, cellValue) == 0) {
        return 0;
    }
    if (boardCheckHeadroomBelow(coord) == 0) {
        return 0;
    }
    if (boardCheckNeighbourFacing(coord, cellValue) == 0) {
        return 0;
    }
    if (boardCheckSlopeExit(coord, cellValue) == 0) {
        return 0;
    }
    if (!(currentCell >= 6 && currentCell <= 13) && (cellValue >= 6 && cellValue <= 13) && boardFindFreeLift() == -1) {
        boardEditorShowMessage(MESSAGE_NO_FREE_LIFT);
        D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
        return 0;
    }
    if (!(currentCell >= 1 && currentCell <= 5) && !(currentCell >= 19 && currentCell <= 23)
        && ((cellValue >= 1 && cellValue <= 5) || (cellValue >= 19 && cellValue <= 23))
        && gScreenModeControlStorage.placedKindAD >= 150) {
        boardEditorShowMessage(MESSAGE_LIMIT_KIND_A_AND_D);
        D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
        return 0;
    }
    if (!(currentCell >= 14 && currentCell <= 18) && (cellValue >= 14 && cellValue <= 18) && gScreenModeControlStorage.placedKindC >= 4) {
        boardEditorShowMessage(MESSAGE_LIMIT_KIND_C);
        D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
        return 0;
    }
    if (!(currentCell >= 19 && currentCell <= 23) && (cellValue >= 19 && cellValue <= 23) && gScreenModeControlStorage.placedKindD >= 20) {
        boardEditorShowMessage(MESSAGE_LIMIT_KIND_D);
        D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
        return 0;
    }
    boardRemoveCell(coord);
    if ((cellValue >= 6 && cellValue <= 13) && boardPlaceLift(coord, cellValue) == -1) {
        return 1;
    }
    if (cellValue >= 1 && cellValue <= 5) {
        if (gScreenModeControlStorage.placedKindAD >= 150) {
            boardEditorShowMessage(MESSAGE_LIMIT_KIND_A_AND_D);
            D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
            return 0;
        }
        {
            s32 newCellIndex = coord->rowIndex * BOARD_COLUMNS + coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                + coord->columnIndex;

            gEntryCellTable->cells[newCellIndex] = cellValue;
        }
        gScreenModeControlStorage.placedKindAD++;
    }
    if (cellValue >= 14 && cellValue <= 18) {
        if (gScreenModeControlStorage.placedKindC >= 4) {
            boardEditorShowMessage(MESSAGE_LIMIT_KIND_C);
            D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
            return 0;
        }
        {
            s32 newCellIndex = coord->rowIndex * BOARD_COLUMNS + coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                + coord->columnIndex;

            gEntryCellTable->cells[newCellIndex] = cellValue;
        }
        gScreenModeControlStorage.placedKindC++;
    }
    if (cellValue >= 19 && cellValue <= 23) {
        if (gScreenModeControlStorage.placedKindAD >= 150) {
            boardEditorShowMessage(MESSAGE_LIMIT_KIND_A_AND_D);
            D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
            return 0;
        }
        if (gScreenModeControlStorage.placedKindD >= 20) {
            boardEditorShowMessage(MESSAGE_LIMIT_KIND_D);
            D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
            return 0;
        }
        {
            s32 newCellIndex = coord->rowIndex * BOARD_COLUMNS + coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                + coord->columnIndex;

            gEntryCellTable->cells[newCellIndex] = cellValue;
        }
        gScreenModeControlStorage.placedKindAD++;
        gScreenModeControlStorage.placedKindD++;
    }
    boardCellModelCreate(coord);
    for (actorIndex = 0; actorIndex < 4; actorIndex++) {
        if (gMovingActorSlots.slots[actorIndex].id != -1 && actorTableOverlapsCell(actorIndex, coord) == 1) {
            actorTableRemoveRange(actorIndex, actorIndex);
        }
    }
    return 1;
}


/* Clears the cell at coord (0 when it was already empty, else 1): updates the placed-kind counts, frees a lift,
   hides the cell's model, and turns every covered kind 1 block whose cell above is now empty back to its plain model. */
s32 boardRemoveCell(EntryCoord *coord)
{
    s16 kind = *entryCellAt(coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + coord->rowIndex * BOARD_COLUMNS
                            + coord->columnIndex);
    s32 i;
    TransformSlot *slot;

    if (kind == 0) {
        return 0;
    }
    if (kind >= 1 && kind <= 5) {
        gScreenModeControlStorage.placedKindAD--;
    }
    if (kind >= 19 && kind <= 23) {
        gScreenModeControlStorage.placedKindAD--;
        gScreenModeControlStorage.placedKindD--;
    }
    if (kind >= 6 && kind <= 13) {
        boardRemoveLift(coord);
    }
    if (kind >= 14 && kind <= 18) {
        gScreenModeControlStorage.placedKindC--;
    }
    *entryCellAt(coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + coord->rowIndex * BOARD_COLUMNS
                 + coord->columnIndex) = 0;
    (transformPoolFindAt(coord) + gTransformPool->slots)->kind = -1;
    for (i = TRANSFORM_POOL_FIRST_GENERAL; i < TRANSFORM_POOL_FIRST_GENERAL + 150; i++) {
        slot = &gTransformPool->slots[i];
        if (slot->kind == gBoardCellKindTable[1].modelKind + 7 && slot->coord.rowIndex < 7) {
            /* Read through (cell pointer)[BOARD_COLUMNS], the cell above; a plain index changes the address arithmetic. */
            kind = (slot->coord.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + slot->coord.rowIndex * BOARD_COLUMNS
                    + slot->coord.columnIndex + gEntryCellTable->cells)[BOARD_COLUMNS];
            if (kind == 0) {
                slot->kind = gBoardCellKindTable[1].modelKind;
            }
        }
    }
    return 1;
}

s32 effectCoordToTableOffset(EntryCoord *coord)
{
  s16 *cellValueAt;
  s32 cached_value;
  s32 rowIndex;
  s32 columnIndex;
  s32 cellByteOffset;
  s32 cellValue;
  ScreenModeControl *screenControl;
  s32 coordEntryIndex;
  rowIndex = coord->rowIndex;
  screenControl = &gScreenModeControlStorage;
  columnIndex = coord->columnIndex;
  cached_value = screenControl->cachedCellEntry;
  coordEntryIndex = ((rowIndex * BOARD_COLUMNS) + ((coord->cellGroupIndex) * (BOARD_ROWS * BOARD_COLUMNS)))
      + columnIndex;
  cellByteOffset = coordEntryIndex * 2;
  cellValueAt = &gEntryCellTable->cells[coordEntryIndex];
  cellValue = (u16) (*cellValueAt);
  if (cached_value != (*cellValueAt))
  {
    screenControl->cachedCellEntry = cellValue;
    effectRestartFromTable();
    return soundPlay(-1, 0, 4);
  }
  return cellByteOffset;
}


/* Creates the transform of the cell at coord: kinds A and D take a free general slot (before the lifts), kind C one
   of 177..180. */
void boardCellModelCreate(EntryCoord *coord)
{
    s16 kind = *entryCellAt(coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + coord->rowIndex * BOARD_COLUMNS
                            + coord->columnIndex);
    s16 slot = -1;

    /* These pointer sums preserve the original operand order; subscripting differs. */
    if ((kind >= 1 && kind <= 5) || (kind >= 19 && kind <= 23)) {
        for (slot = TRANSFORM_POOL_FIRST_GENERAL; slot < LIFT_FIRST_SLOT
             && (slot + gTransformPool->slots)->kind != -1; slot++) {
        }
        if (slot == LIFT_FIRST_SLOT) {
            return;
        }
    }
    if (kind >= 14 && kind <= 18) {
        for (slot = 177; slot < 181 && (slot + gTransformPool->slots)->kind != -1; slot++) {
        }
        if (slot == 181) {
            return;
        }
    }
    if (slot != -1) {
        return boardCellTransformSetup(slot, coord, kind);
    }
}

/* Returns 1 (and shows message 0x219) when the board has no kind C cell (14..18), which a board needs to be played. */
s32 boardLacksKindC(void)
{
    s32 group;
    s32 row;
    s32 column;
    s32 found = 0;
    s32 invalid = 0;
    s16 cell;

    for (group = 0; group < BOARD_CELL_GROUPS; group++) {
        for (row = 0; row < BOARD_ROWS; row++) {
            for (column = 0; column < BOARD_COLUMNS; column++) {
                cell = gEntryCellTable->cells[row * BOARD_COLUMNS + group * (BOARD_ROWS * BOARD_COLUMNS) + column];
                if (cell >= 14 && cell < 19) {
                    found = 1;
                }
            }
        }
    }
    if (found == 0) {
        invalid = 1;
        ov04CallEntryRoutine(0x219);
    }
    if (invalid == 1) {
        soundPlay(-1, 3, 4);
        recordTextShowEntry(0x381, 0x54, 0x50, 0x120, 0x20, 1.0f, 0, 0x78);
    }
    return invalid;
}

/* World position of the centre of a board cell. */
void boardCellCenter(EntryCoord *coord, TransformPosition *position) {
    position->vector.x = gScreenModeControlStorage.boardOrigin.vector.x + coord->cellGroupIndex + 0.5f;
    position->vector.y = gScreenModeControlStorage.boardOrigin.vector.y + coord->rowIndex + 0.5f;
    position->vector.z = gScreenModeControlStorage.boardOrigin.vector.z + coord->columnIndex + 0.5f;
}

void boardPlayStart(void)
{
    /* The do/while (0) only gives the code layout of the original. */
    do {
    EntryCoord coord;
    TransformPosition center;
    char stageText[] = "...WORLD 0-00";
    char customText[] = "EDIT STAGE 00";
    ScreenModeControl *screen;
    s16 spawn = 0;
    s32 group;
    s32 row;
    s32 column;
    s32 index;
    s32 kind;
    int flags;
    int playMode;

    {
        s32 index;

        for (index = 0; index < LIFT_COUNT; index++) {
            gTransformPool->slots[LIFT_END_FIRST_SLOT + index].kind = -1;
        }

        screen = &gScreenModeControlStorage;
        for (index = 0; index < 4; index++) {
            (&screen->spawnPoints[index])->columnIndex = -1;
            (&screen->spawnPoints[index])->rowIndex = -1;
            (&screen->spawnPoints[index])->cellGroupIndex = -1;
        }
    }
    for (group = 0; group < BOARD_CELL_GROUPS; group++) {
        for (row = 0; row < BOARD_ROWS; row++) {
            for (column = 0; column < BOARD_COLUMNS; column++) {
                kind = gEntryCellTable->cells[row * BOARD_COLUMNS + group * (BOARD_ROWS * BOARD_COLUMNS) + column] - 14;
                if ((u16)kind < 5) {
                    gScreenModeControlStorage.spawnPoints[spawn].cellGroupIndex = group;
                    gScreenModeControlStorage.spawnPoints[spawn].rowIndex = row;
                    gScreenModeControlStorage.spawnPoints[spawn].columnIndex = column;
                    gScreenModeControlStorage.spawnCharacters[spawn++] = kind;
                }
            }
        }
    }
    /* Union mode accesses preserve the original load and store ordering. */
    flags = ((union { int value; } *) &gScreenModeControlStorage.modeBits)->value;
    flags &= ~0x10;
    flags &= ~0x400;
    flags &= ~0x1000;
    flags &= ~0x2000;
    flags &= ~0x4000;
    flags &= ~0x8000;
    flags &= ~4;
    gScreenModeControlStorage.displayLimit = gEntryCellTable->counterA;
    gScreenModeControlStorage.displayCount = gEntryCellTable->counterB;
    ((TransformPosition *) &((union { int value; } *) &gScreenModeControlStorage.modeBits)->value)->ivector[0] = flags;
    gScreenModeControlStorage.progressCount = 0;
    gScreenModeControlStorage.spawnedCount = 0;
    gScreenModeControlStorage.spawnRateIndex = 0;
    gScreenModeControlStorage.pulseTimer = 0;
    gScreenModeControlStorage.inputDelayTicks = 0;
    gScreenModeControlStorage.spawnCursor = 0;
    gScreenModeControlStorage.score[1] = 0;
    gScreenModeControlStorage.score[0] = 0;
    gScreenModeControlStorage.demoButtons = 0;
    gScreenModeControlStorage.spawnDelayTicks = 30;
    {
        s32 index;

        for (index = 0; index < 4; index++) {
            gScreenModeControlStorage.liftState[index] = 0;
            gScreenModeControlStorage.liftHeight[index] = 0;
            gScreenModeControlStorage.liftTimer[index] = -1;
            gScreenModeControlStorage.liftPad[index] = gOptionWords.liftPad[index];
        }
    }
    gsFlagBlockBSet(0);
    gsFlagBlockASet(0);
    placedRecordFadeOutRange(74, 82);
    ov04ScriptFindSection();
    coord.rowIndex = 4;
    coord.columnIndex = coord.cellGroupIndex = 9;
    boardCellCenter(&coord, &center);
    if (!(((union { int value; } *) &gScreenModeControlStorage.modeBits)->value & 0x10000)) {
        gScreenModeControlStorage.cameraFocus = gScreenModeControlStorage.cameraFocusTarget
            = gEntryCellTable->cameraFocus;
        gScreenModeControlStorage.cameraPitchHome = gScreenModeControlStorage.cameraPitchTarget
            = gEntryCellTable->cameraPitch;
        gScreenModeControlStorage.cameraYawHome = gScreenModeControlStorage.cameraYawTarget = gEntryCellTable->cameraYaw;
        gScreenModeControlStorage.cameraDistanceHome = gScreenModeControlStorage.cameraDistanceTarget
            = gEntryCellTable->cameraDistance;
    } else {
        gScreenModeControlStorage.cameraFocusTarget = gEntryCellTable->cameraFocus;
        gScreenModeControlStorage.cameraPitchTarget = gEntryCellTable->cameraPitch;
        gScreenModeControlStorage.cameraYawTarget = gEntryCellTable->cameraYaw;
        gScreenModeControlStorage.cameraDistanceTarget = gEntryCellTable->cameraDistance;
    }

    playMode = ((union { int value; } *) &gScreenModeControlStorage.modeBits)->value;
    gTransformPool->slots[0].kind = -1;
    gTransformPool->slots[1].kind = -1;
    gTransformPool->slots[3].kind = -1;
    /* One shared else path preserves the mode reload after either test. */
    if (!(playMode & 0x100) &&
        (messageSlotsReset(-1), !(((union { int value; } *) &gScreenModeControlStorage.modeBits)->value & 0x100))) {
        ((union { int value; } *) &gScreenModeControlStorage.modeBits)->value |= 0x40;
        ((union { int value; } *) &gScreenModeControlStorage.modeBits)->value &= ~1;
        ov04EnterModeD();
        soundPlay(-1, 2, 1);
    } else {
        ((union { int value; } *) &gScreenModeControlStorage.modeBits)->value |= 0x10;
    }
    actorTableRemoveRange(-1, -1);
    if (((union { int value; } *) &gScreenModeControlStorage.modeBits)->value & 0x100) {
        if (((union { int value; } *) &gScreenModeControlStorage.modeBits)->value & 0x200) {
            ((union { int value; } *) &gScreenModeControlStorage.modeBits)->value |= 0x440;
            actorTableSpawn(-1, 1);
        } else {
            for (index = 0; index < 4; index++) {
                actorTableSpawn(-1, 0);
            }
        }
    } else {
        hudDrawCounters();
        func_00AA3C68();
        if (gScreenModeControlStorage.stageNumber / 10 != 8) {
            ov04CallEntryRoutine(gScreenModeControlStorage.stageNumber + 99);
        } else {
            func_00AA3998(gEntryCellTable->title);
        }
        placedRecordFadeOutRange(26, 41);
        if (gScreenModeControlStorage.stageNumber / 10 != 8) {
            stageText[9] = gScreenModeControlStorage.stageNumber / 10 + '1';
            if (gScreenModeControlStorage.stageNumber % 10 < 9) {
                stageText[11] = (gScreenModeControlStorage.stageNumber + 1) % 10 + '0';
                stageText[12] = 0;
            } else {
                stageText[11] = '1';
                stageText[12] = '0';
            }
            recordTextShow(stageText, 26, 96, 256, 32, 1.0f, 0, -1);
        } else {
            if (gScreenModeControlStorage.stageNumber % 10 < 9) {
                customText[11] = (gScreenModeControlStorage.stageNumber + 1) % 10 + '0';
                customText[12] = 0;
            } else {
                customText[11] = '1';
                customText[12] = '0';
            }
            recordTextShow(customText, 26, 64, 256, 32, 1.0f, 0, -1);
        }
    }
    globalVec3SetPreset(gScreenModeControlStorage.stageNumber / 10);
    ((union { int value; } *) &gScreenModeControlStorage.modeBits)->value &= ~0x400000;
    ((union { int value; } *) &gScreenModeControlStorage.modeBits)->value &= ~0x8000000;
    if (((union { int value; } *) &gScreenModeControlStorage.modeBits)->value & 0x10000) {
        ((union { int value; } *) &gScreenModeControlStorage.modeBits)->value &= ~0x40;
    }
    if (gScreenModeControlStorage.stageNumber / 10 != 9) {
        if ((u16) (gScreenModeControlStorage.stageNumber / 10) % 2 == 0) {
            musicPlay(0);
        } else {
            musicPlay(1);
        }
    }
    if (gScreenModeControlStorage.stageNumber >= 60 && gScreenModeControlStorage.stageNumber < 80) {
        gScreenModeControlStorage.liftTravel = 6;
        func_00AA3998(D_00ABD930);
        func_00AA3998(D_00ABD960);
    } else {
        gScreenModeControlStorage.liftTravel = 7;
    }
    } while (0);
}


void boardSetCellModelVariant(s16 variant)
{
    gBoardCellKindTable[1].modelKind = variant + 1;
    gBoardCellKindTable[5].modelKind = gBoardCellKindTable[4].modelKind =
        gBoardCellKindTable[3].modelKind = gBoardCellKindTable[2].modelKind = variant + 15;
}

/* Runs the board change started by boardLoadStart (see boardLoadState). */
void boardLoadUpdate(void)
{
    s32 i;
    TransformSlot *slot;
    TransformPool *pool;
    s32 group;
    s32 nextGroup;

    if (gScreenModeControlStorage.boardLoadState == 0) {
        return;
    }
    switch (gScreenModeControlStorage.boardLoadState) {
    case 1:
        for (i = TRANSFORM_POOL_FIRST_GENERAL; i < MOVING_ACTOR_TRANSFORM_FIRST; i++) {
            slot = &gTransformPool->slots[i];
            if (slot->kind != -1) {
                slot->scale.vector.x = slot->scale.vector.y = slot->scale.vector.z =
                    1.0f - gScreenModeControlStorage.boardLoadTimer * gScreenModeControlStorage.boardLoadTimer / 900.0f;
                slot->rotation.vector.x += i * 0.001f;
                slot->rotation.vector.z += i * 0.001f;
                slot->position.vector.y -= gScreenModeControlStorage.boardLoadTimer / 200.0f;
            }
        }
        if (gScreenModeControlStorage.boardLoadTimer++ >= 30) {
            gScreenModeControlStorage.boardLoadState = 2;
            gScreenModeControlStorage.boardLoadTimer = 0;
        }
        break;
    case 2:
        gScreenModeControlStorage.stageNumber = gScreenModeControlStorage.loadStage;
        boardClear(0);
        group = gScreenModeControlStorage.stageNumber / 10;
        if (!(gScreenModeControlStorage.modeBits & 0x800000)) {
            if (group >= 7) {
                boardSetCellModelVariant(0);
                backgroundModelSet(45);
            } else {
                nextGroup = group + 1;
                boardSetCellModelVariant(intMaxCapped(nextGroup, 0, 6));
                backgroundModelSet(intMaxCapped(nextGroup, 0, 6) + 45);
            }
        }
        boardSwapFirstTwo();
        boardModelsCreate(0);
        resetTransformPool();
        break;
    case 3:
        pool = gTransformPool;
        for (i = TRANSFORM_POOL_FIRST_GENERAL; i < MOVING_ACTOR_TRANSFORM_FIRST; i++) {
            slot = &pool->slots[i];
            if (slot->kind != -1) {
                slot->scale.vector.x = slot->scale.vector.y = slot->scale.vector.z =
                    gScreenModeControlStorage.boardLoadTimer * gScreenModeControlStorage.boardLoadTimer / 900.0f;
                slot->rotation.vector.x /= 0.1f;
                slot->rotation.vector.z /= 0.1f;
            }
        }
        if (gScreenModeControlStorage.boardLoadTimer++ >= 30) {
            slot = &pool->slots[MOVING_ACTOR_TRANSFORM_FIRST - 1];
            gScreenModeControlStorage.boardLoadState = 4;
            gScreenModeControlStorage.boardLoadTimer = 0;
            slot->scale.vector.x = slot->scale.vector.y = slot->scale.vector.z = 1.0f;
            slot->rotation.vector.x = slot->rotation.vector.z = 0.0f;
            if (gScreenModeControlStorage.loadMode == 1) {
                boardPlayStart();
                if (boardLacksKindC() == 1) {
                    ov04CallEntryRoutine(0x21A);
                    gScreenModeControlStorage.boardLoadState = 0;
                    boardEditorOpen(0);
                    break;
                }
            }
            if (!(gScreenModeControlStorage.modeBits & 0x800000)) {
                break;
            }
            gScreenModeControlStorage.screenMode = 1;
        }
        break;
    case 4:
        gScreenModeControlStorage.boardLoadState = 0;
        break;
    }
}


void boardLoadStart(s16 stage, s16 mode)
{
    s32 flags = gScreenModeControlStorage.modeBits;
    s32 group;
    s32 row;
    s32 column;

    flags &= ~1;
    flags &= ~0x100;
    flags &= ~0x200;
    flags &= ~0x40;
    flags &= ~0x10000;
    gScreenModeControlStorage.loadMode = mode;
    gScreenModeControlStorage.boardLoadState = 1;
    gScreenModeControlStorage.loadStage = stage;
    gScreenModeControlStorage.modeBits = flags;
    gScreenModeControlStorage.screenMode = 8;
    gScreenModeControlStorage.boardLoadTimer = 0;
    boardLoadStageFile(1, stage);
    placedRecordFadeOutRange(0x6B, 0x7D);
    for (group = 0; group < BOARD_CELL_GROUPS; group++) {
        for (row = 0; row < BOARD_ROWS; row++) {
            for (column = 0; column < BOARD_COLUMNS; column++) {
                gEntryCellTable->cells[group * (BOARD_ROWS * BOARD_COLUMNS) + row * BOARD_COLUMNS + column] = 0;
            }
        }
    }
    actorTableRemoveRange(-1, -1);
}

void resetTransformPool(void)
{
  ScreenModeControl *screenControl = &gScreenModeControlStorage;
  float zeroScalar;
  int transformIndex;
  TransformSlot *transform;
  transform = &gTransformPool->slots[TRANSFORM_POOL_FIRST_GENERAL];
  screenControl->boardLoadTimer = 0;
  screenControl->boardLoadState = 3;
  for (transformIndex = 0; transformIndex < 270; transformIndex++)
  {
    zeroScalar = 0.0f;
    transform->scale.vector.z = zeroScalar;
    transform->scale.vector.x = (transform->scale.vector.y = zeroScalar);
    transform->scale.vector.w = 1.0f;
    transform->rotation.vector.x = 0.0f;
    transform->rotation.vector.z = 0.0f;
    transform->rotation.vector.w = 1.0f;
    transform += 1;
  }

}


void boardEditorOpen(s8 resetText)
{
    switch (gScreenModeControlStorage.boardLoadState) {
    case 0:
        break;
    case 1:
    case 2:
        boardLoadStart(99, 0);
        globalVec3SetPreset(9);
        break;
    case 3:
    case 4:
        gScreenModeControlStorage.loadStage = 80;
        gScreenModeControlStorage.loadMode = 0;
        globalVec3SetPreset(9);
        break;
    }
    placedRecordFadeOutRange(42, 73);
    placedRecordFadeOutRange(74, 83);
    recordTextShowEntry(0x37D, 74, 128, 320, 32, 1.0f, 0, 120);
    gScreenModeControlStorage.modeBits &= ~0x100;
    gScreenModeControlStorage.modeBits &= ~0x200;
    gScreenModeControlStorage.modeBits &= ~0x400;
    gScreenModeControlStorage.modeBits &= ~1;
    gScreenModeControlStorage.modeBits &= ~0x40;
    gScreenModeControlStorage.modeBits &= ~0x20;
    gScreenModeControlStorage.stageNumber = 80;
    transformSlotSetup(0, 36, 0, 1.0f);
    transformSlotSetup(3, 44, 0, 3.0f);
    gTransformPool->slots[3].position.vector.z = gTransformPool->slots[3].position.vector.x = 19.0f;
    gTransformPool->slots[3].position.vector.y = 2.0f;
    placedRecordFadeOutRange(107, 125);
    messageSlotsReset(-1);
    gScreenModeControlStorage.screenMode = 25;
    gsFlagBlockBSet(0);
    gsFlagBlockASet(0);
    if (gScreenModeControlStorage.nextKind == -1) {
        backgroundModelSet(45);
        globalVec3SetPreset(0);
    }
    if (!(gOptionWords.flags & 0x800)) {
        ov04EnterMode23();
        menuCursorInit(1);
        gOptionWords.flags |= 0x800;
    } else {
        effectRestartFromTable();
    }
    if (resetText == 1) {
        func_00AA3C68();
    }
    ov04CallEntryRoutine(0x1F6);
}


#define SCREEN_MODE_DEMO_INPUT 0x10 /* the pads are replaced by demoButtons (script command) */
#define SCREEN_MODE_PLACING 0x01000000
#define SCREEN_MODE_LOCKED 0x02000000

/* The pad direction that moves the cursor along each axis, per camera quadrant (indices DIRECTION_KEY_*). */
#define DIRECTION_KEY_COLUMN_DOWN 0
#define DIRECTION_KEY_GROUP_UP 1
#define DIRECTION_KEY_COLUMN_UP 2
#define DIRECTION_KEY_GROUP_DOWN 3

typedef struct DirectionKeyTable {
    s16 keys[16];
} DirectionKeyTable;

extern DirectionKeyTable gCursorDirectionKeys;
extern char gBoardStatusText[];
extern char gBoardCursorText[];
extern s16 gBoardStatusDigitOffsets[6];
extern s16 gBoardCursorDigitOffsets[3];
extern s8 gMasterCodeActive;

void boardSetLiftPath(EntryCoord *cursor, EntryCoord *target);
s16 boardCountFreeLifts(void);
s16 boardFindLiftAt(EntryCoord *coord);

void boardEditorUpdate(void)
{
    EntryCoord savedTarget;
    DirectionKeyTable directionKeys = gCursorDirectionKeys;
    TransformSlot *cursorSlot;
    TransformSlot *targetMarker;
    s16 cameraDegrees;
    s32 heading;
    s32 quadrant;
    s32 cursorMoved;
    s32 groupFirstTransform;
    s32 transformIndex;
    s32 cursorCell;
    f32 pulse;
    double groupDistance;
    double rowDistance;
    double columnDistance;

    cursorMoved = 0;
    cursorSlot = gTransformPool->slots;
    targetMarker = &cursorSlot[2];
    /* Pointer sums below preserve address instruction order; subscripting differs. */
    if (gScreenModeControlStorage.modeBits & SCREEN_MODE_PLACING) {
        if (!(D_4B3470[0].held & PAD_SQUARE)) {
            boardSetLiftPath(&gScreenModeControlStorage.cursor, &gScreenModeControlStorage.target);
            gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_PLACING;
        }
    } else if (D_4B3470[0].held & PAD_SQUARE) {
        s16 *cellAt = &gEntryCellTable->cells[
            gScreenModeControlStorage.cursor.rowIndex * BOARD_COLUMNS
            + gScreenModeControlStorage.cursor.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
            + gScreenModeControlStorage.cursor.columnIndex];
        cursorCell = *cellAt;
        if (cursorCell >= 6) {
            if (cursorCell < 10) {
                gScreenModeControlStorage.modeBits |= SCREEN_MODE_PLACING;
                gScreenModeControlStorage.target = gScreenModeControlStorage.cursor;
                gScreenModeControlStorage.targetDirection = -1;
                groupFirstTransform = boardFindLiftAt(&gScreenModeControlStorage.cursor) * 6;
                for (transformIndex = groupFirstTransform + 0xB6; transformIndex < groupFirstTransform + 0xBB; transformIndex++) {
                    if ((gTransformPool->slots + transformIndex)->kind != -1) {
                        boardRemoveCell(&(gTransformPool->slots + transformIndex)->coord);
                    }
                    (gTransformPool->slots + transformIndex)->kind = -1;
                }
                ov04CallEntryRoutine(0x1FF);
            }
        }
    }
    if (!(D_4B3470[0].heldAndPressed & (PAD_TRIANGLE | PAD_CIRCLE | PAD_CROSS))) {
        gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_LOCKED;
    }

    cameraDegrees = gScreenModeControlStorage.cameraYaw / 3.1415927f * 180.0f;
    while (cameraDegrees < 0) {
        cameraDegrees += 360;
    }
    heading = cameraDegrees % 360;
    do {
        if (heading >= 45 && heading < 135) {
            quadrant = 4;
            break;
        }
        if (heading >= 135 && heading < 225) {
            quadrant = 8;
            break;
        }
        if (heading >= 225 && heading < 315) {
            quadrant = 12;
            break;
        }
        quadrant = 0;
    } while (0);

    if (!(D_4B3470[0].heldAndPressed & (PAD_SELECT | PAD_R3)) && !(gScreenModeControlStorage.modeBits & SCREEN_MODE_PLACING)) {
        if (D_4B3470[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_GROUP_DOWN]) {
            cursorMoved = 1;
            gScreenModeControlStorage.cursor.cellGroupIndex--;
        }
        if (D_4B3470[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_GROUP_UP]) {
            cursorMoved = 1;
            gScreenModeControlStorage.cursor.cellGroupIndex++;
        }
        if (D_4B3470[0].repeated & PAD_L1) {
            cursorMoved = 1;
            gScreenModeControlStorage.cursor.rowIndex++;
        }
        if (D_4B3470[0].repeated & PAD_L2) {
            cursorMoved = 1;
            gScreenModeControlStorage.cursor.rowIndex--;
        }
        if (D_4B3470[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_COLUMN_DOWN]) {
            cursorMoved = 1;
            gScreenModeControlStorage.cursor.columnIndex--;
        }
        if (D_4B3470[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_COLUMN_UP]) {
            cursorMoved = 1;
            gScreenModeControlStorage.cursor.columnIndex++;
        }
        if (cursorMoved == 1) {
            boardCellCenter(&gScreenModeControlStorage.cursor, &gScreenModeControlStorage.cameraFocus);
            soundPlay(-1, 3, 1);
            if (gScreenModeControlStorage.cursor.rowIndex < 2) {
                backgroundGridImpulse(gScreenModeControlStorage.cursor.cellGroupIndex + 1,
                              gScreenModeControlStorage.cursor.columnIndex + 1, 0.5f);
            }
        }
    }

    if (gScreenModeControlStorage.modeBits & SCREEN_MODE_PLACING) {
        if (gScreenModeControlStorage.cursor.cellGroupIndex == gScreenModeControlStorage.target.cellGroupIndex
            && gScreenModeControlStorage.cursor.rowIndex == gScreenModeControlStorage.target.rowIndex
            && gScreenModeControlStorage.cursor.columnIndex == gScreenModeControlStorage.target.columnIndex) {
            gScreenModeControlStorage.targetDirection = -1;
        }
        savedTarget = gScreenModeControlStorage.target;
        if (gScreenModeControlStorage.targetDirection == -1 || gScreenModeControlStorage.targetDirection == 1
            || gScreenModeControlStorage.targetDirection == 3) {
            if ((D_4B3470[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_COLUMN_DOWN])
                || (D_4B3470[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_COLUMN_UP])
                || (D_4B3470[0].repeated & PAD_L1) || (D_4B3470[0].repeated & PAD_L2)) {
                if (gScreenModeControlStorage.targetDirection != -1) {
                    boardEditorShowMessage(MESSAGE_TARGET_AXIS_LOCKED);
                }
            }
            if (D_4B3470[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_GROUP_DOWN]) {
                gScreenModeControlStorage.targetDirection = 3;
                gScreenModeControlStorage.target.cellGroupIndex--;
            }
            if (D_4B3470[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_GROUP_UP]) {
                gScreenModeControlStorage.targetDirection = 1;
                gScreenModeControlStorage.target.cellGroupIndex++;
            }
        }
        if (gScreenModeControlStorage.targetDirection == -1 || gScreenModeControlStorage.targetDirection == 4
            || gScreenModeControlStorage.targetDirection == 5) {
            if ((D_4B3470[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_GROUP_DOWN])
                || (D_4B3470[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_GROUP_UP])
                || (D_4B3470[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_COLUMN_DOWN])) {
                if (gScreenModeControlStorage.targetDirection != -1) {
                    boardEditorShowMessage(MESSAGE_TARGET_AXIS_LOCKED);
                }
            }
            if (D_4B3470[0].repeated & PAD_L1) {
                gScreenModeControlStorage.targetDirection = 5;
                gScreenModeControlStorage.target.rowIndex++;
            }
            if (D_4B3470[0].repeated & PAD_L2) {
                gScreenModeControlStorage.targetDirection = 4;
                gScreenModeControlStorage.target.rowIndex--;
            }
        }
        if (gScreenModeControlStorage.targetDirection == -1 || gScreenModeControlStorage.targetDirection == 0
            || gScreenModeControlStorage.targetDirection == 2) {
            if ((D_4B3470[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_GROUP_DOWN])
                || (D_4B3470[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_GROUP_UP])
                || (D_4B3470[0].repeated & PAD_L1) || (D_4B3470[0].repeated & PAD_L2)) {
                if (gScreenModeControlStorage.targetDirection != -1) {
                    boardEditorShowMessage(MESSAGE_TARGET_AXIS_LOCKED);
                }
            }
            if (D_4B3470[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_COLUMN_DOWN]) {
                gScreenModeControlStorage.targetDirection = 0;
                gScreenModeControlStorage.target.columnIndex--;
            }
            if (D_4B3470[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_COLUMN_UP]) {
                gScreenModeControlStorage.targetDirection = 2;
                gScreenModeControlStorage.target.columnIndex++;
            }
        }
        if ((savedTarget.cellGroupIndex != gScreenModeControlStorage.target.cellGroupIndex
             || savedTarget.rowIndex != gScreenModeControlStorage.target.rowIndex
             || savedTarget.columnIndex != gScreenModeControlStorage.target.columnIndex)
            && (gScreenModeControlStorage.cursor.cellGroupIndex != gScreenModeControlStorage.target.cellGroupIndex
                || gScreenModeControlStorage.cursor.rowIndex != gScreenModeControlStorage.target.rowIndex
                || gScreenModeControlStorage.cursor.columnIndex != gScreenModeControlStorage.target.columnIndex)) {
            s16 *cellAt = &gEntryCellTable->cells[
                gScreenModeControlStorage.target.rowIndex * BOARD_COLUMNS
                + gScreenModeControlStorage.target.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                + gScreenModeControlStorage.target.columnIndex];
            if (*cellAt != 0) {
                boardEditorShowMessage(MESSAGE_TARGET_OCCUPIED);
                gScreenModeControlStorage.target = savedTarget;
            }
            /* Plain bounds and indexing change address scheduling in these four tests. */
            if (gScreenModeControlStorage.target.rowIndex - 1 >= 0
                && (u32) ((gEntryCellTable->cells
                           + (gScreenModeControlStorage.target.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                              + gScreenModeControlStorage.target.rowIndex * BOARD_COLUMNS
                              + gScreenModeControlStorage.target.columnIndex))[-1 * BOARD_COLUMNS]
                          - 14) < 5) {
                boardEditorShowMessage(MESSAGE_TARGET_ABOVE_KIND_C);
                gScreenModeControlStorage.target = savedTarget;
            }
            if (gScreenModeControlStorage.target.rowIndex - 2 >= 0
                && (u32) ((gEntryCellTable->cells
                           + (gScreenModeControlStorage.target.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                              + gScreenModeControlStorage.target.rowIndex * BOARD_COLUMNS
                              + gScreenModeControlStorage.target.columnIndex))[-2 * BOARD_COLUMNS]
                          - 14) < 5) {
                boardEditorShowMessage(MESSAGE_TARGET_ABOVE_KIND_C);
                gScreenModeControlStorage.target = savedTarget;
            }
            if (gScreenModeControlStorage.target.rowIndex - 1 >= 0
                && (u32) ((gEntryCellTable->cells
                           + (gScreenModeControlStorage.target.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                              + gScreenModeControlStorage.target.rowIndex * BOARD_COLUMNS
                              + gScreenModeControlStorage.target.columnIndex))[-1 * BOARD_COLUMNS]
                          - 19) < 5) {
                boardEditorShowMessage(MESSAGE_TARGET_ABOVE_KIND_D);
                gScreenModeControlStorage.target = savedTarget;
            }
            if (gScreenModeControlStorage.target.rowIndex - 2 >= 0
                && (u32) ((gEntryCellTable->cells
                           + (gScreenModeControlStorage.target.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                              + gScreenModeControlStorage.target.rowIndex * BOARD_COLUMNS
                              + gScreenModeControlStorage.target.columnIndex))[-2 * BOARD_COLUMNS]
                          - 19) < 5) {
                boardEditorShowMessage(MESSAGE_TARGET_ABOVE_KIND_D);
                gScreenModeControlStorage.target = savedTarget;
            }
            groupDistance = gScreenModeControlStorage.cursor.cellGroupIndex - gScreenModeControlStorage.target.cellGroupIndex;
            if (groupDistance < 0) {
                groupDistance = -groupDistance;
            }
            rowDistance = gScreenModeControlStorage.cursor.rowIndex - gScreenModeControlStorage.target.rowIndex;
            if (rowDistance < 0) {
                rowDistance = -rowDistance;
            }
            groupDistance += rowDistance;
            columnDistance = gScreenModeControlStorage.cursor.columnIndex - gScreenModeControlStorage.target.columnIndex;
            if (columnDistance < 0) {
                columnDistance = -columnDistance;
            }
            if (groupDistance + columnDistance > 5.0) {
                gScreenModeControlStorage.target = savedTarget;
                boardEditorShowMessage(MESSAGE_TARGET_TOO_FAR);
            }
        }
    }

    if (gScreenModeControlStorage.cursor.cellGroupIndex <= 0) {
        boardEditorShowMessage(MESSAGE_CURSOR_OUT_OF_BOARD);
        gScreenModeControlStorage.cursor.cellGroupIndex = 1;
        D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
    }
    if (gScreenModeControlStorage.cursor.rowIndex <= 0) {
        boardEditorShowMessage(MESSAGE_CURSOR_OUT_OF_BOARD);
        gScreenModeControlStorage.cursor.rowIndex = 1;
        D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
    }
    if (gScreenModeControlStorage.cursor.columnIndex <= 0) {
        boardEditorShowMessage(MESSAGE_CURSOR_OUT_OF_BOARD);
        gScreenModeControlStorage.cursor.columnIndex = 1;
        D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
    }
    if (gScreenModeControlStorage.cursor.cellGroupIndex >= 18) {
        boardEditorShowMessage(MESSAGE_CURSOR_OUT_OF_BOARD);
        gScreenModeControlStorage.cursor.cellGroupIndex = 17;
        D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
    }
    if (gScreenModeControlStorage.cursor.rowIndex >= 8) {
        boardEditorShowMessage(MESSAGE_CURSOR_OUT_OF_BOARD);
        gScreenModeControlStorage.cursor.rowIndex = 7;
        D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
    }
    if (gScreenModeControlStorage.cursor.columnIndex >= 18) {
        boardEditorShowMessage(MESSAGE_CURSOR_OUT_OF_BOARD);
        gScreenModeControlStorage.cursor.columnIndex = 17;
        D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
    }
    if (gScreenModeControlStorage.target.cellGroupIndex <= 0) {
        boardEditorShowMessage(MESSAGE_TARGET_OUT_OF_BOARD);
        gScreenModeControlStorage.target.cellGroupIndex = 1;
        D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
    }
    if (gScreenModeControlStorage.target.rowIndex <= 0) {
        boardEditorShowMessage(MESSAGE_TARGET_OUT_OF_BOARD);
        gScreenModeControlStorage.target.rowIndex = 1;
        D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
    }
    if (gScreenModeControlStorage.target.columnIndex <= 0) {
        boardEditorShowMessage(MESSAGE_TARGET_OUT_OF_BOARD);
        gScreenModeControlStorage.target.columnIndex = 1;
        D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
    }
    if (gScreenModeControlStorage.target.cellGroupIndex >= 18) {
        boardEditorShowMessage(MESSAGE_TARGET_OUT_OF_BOARD);
        gScreenModeControlStorage.target.cellGroupIndex = 17;
        D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
    }
    if (gScreenModeControlStorage.target.rowIndex >= 8) {
        boardEditorShowMessage(MESSAGE_TARGET_OUT_OF_BOARD);
        gScreenModeControlStorage.target.rowIndex = 7;
        D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
    }
    if (gScreenModeControlStorage.target.columnIndex >= 18) {
        boardEditorShowMessage(MESSAGE_TARGET_OUT_OF_BOARD);
        gScreenModeControlStorage.target.columnIndex = 17;
        D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
    }

    if (!(gScreenModeControlStorage.modeBits & SCREEN_MODE_LOCKED)) {
        s16 *cellAt = &gEntryCellTable->cells[
            gScreenModeControlStorage.cursor.rowIndex * BOARD_COLUMNS
            + gScreenModeControlStorage.cursor.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
            + gScreenModeControlStorage.cursor.columnIndex];
        if (*cellAt != 0x18) {
            do {
                if (D_4B3470[0].held & PAD_CIRCLE) {
                    if (boardPlaceCell(&gScreenModeControlStorage.cursor, gScreenModeControlStorage.cachedCellEntry) == 1) {
                        soundPlay(-1, 3, 2);
                    }
                    break;
                }
                if (D_4B3470[0].held & PAD_TRIANGLE) {
                    effectCoordToTableOffset(&gScreenModeControlStorage.cursor);
                    break;
                }
                if (D_4B3470[0].held & PAD_CROSS) {
                    if (boardRemoveCell(&gScreenModeControlStorage.cursor) == 1) {
                        soundPlay(-1, 3, 3);
                    }
                }
            } while (0);
        } else {
            do {
                if (D_4B3470[0].held & PAD_CIRCLE) {
                    boardEditorShowMessage(MESSAGE_LOCKED_CELL_PLACE);
                    break;
                }
                if (D_4B3470[0].held & PAD_TRIANGLE) {
                    boardEditorShowMessage(MESSAGE_LOCKED_CELL_COPY);
                    break;
                }
                if (D_4B3470[0].held & PAD_CROSS) {
                    boardEditorShowMessage(MESSAGE_LOCKED_CELL_ERASE);
                }
            } while (0);
        }
    }

    if (D_4B3470[0].held & PAD_R3) {
        if (D_4B3470[0].repeated & PAD_R1) {
            if (++gEntryCellTable->counterA >= 100) {
                gEntryCellTable->counterA = 99;
                boardEditorShowMessage(MESSAGE_COUNTER_A_AT_MAXIMUM);
            } else {
                ov04CallEntryRoutine(0x1F7);
            }
        }
        if (D_4B3470[0].repeated & PAD_R2) {
            if (--gEntryCellTable->counterA <= 0) {
                gEntryCellTable->counterA = 1;
                boardEditorShowMessage(MESSAGE_COUNTER_A_AT_MINIMUM);
            } else {
                ov04CallEntryRoutine(0x1F8);
            }
        }
    }
    if (D_4B3470[0].held & PAD_R3) {
        if (D_4B3470[0].repeated & PAD_L1) {
            if (++gEntryCellTable->counterB >= 100) {
                gEntryCellTable->counterB = 99;
                boardEditorShowMessage(MESSAGE_COUNTER_B_AT_MAXIMUM);
            } else {
                ov04CallEntryRoutine(0x1F9);
            }
        }
        if (D_4B3470[0].repeated & PAD_L2) {
            if (--gEntryCellTable->counterB <= 0) {
                gEntryCellTable->counterB = 1;
                boardEditorShowMessage(MESSAGE_COUNTER_B_AT_MINIMUM);
            } else {
                ov04CallEntryRoutine(0x1FA);
            }
        }
    }

    if (!(D_4B3470[0].heldAndPressed & (PAD_SELECT | PAD_R3))) {
        if (D_4B3470[0].repeated & PAD_R1) {
            for (;;) {
                gScreenModeControlStorage.cachedCellEntry = (gScreenModeControlStorage.cachedCellEntry + 24) % 25;
                if ((gBoardCellKindTable + gScreenModeControlStorage.cachedCellEntry)->enabled == 1) {
                    break;
                }
            }
            effectRestartFromTable();
        }
        if (D_4B3470[0].repeated & PAD_R2) {
            do {
                gScreenModeControlStorage.cachedCellEntry = (gScreenModeControlStorage.cachedCellEntry + 1) % 25;
            } while ((gBoardCellKindTable + gScreenModeControlStorage.cachedCellEntry)->enabled != 1);
            effectRestartFromTable();
        }
    }

    cursorSlot->kind = 0x24;
    boardCellCenter(&gScreenModeControlStorage.cursor, &cursorSlot->destination);
    pulse = sinf((gScreenModeControlStorage.pulseTimer % 32) * 6.2831855f * 0.03125f) * 0.1f + 1.11f;
    cursorSlot->scale.vector.w = 1.0f;
    cursorSlot->scale.vector.x = cursorSlot->scale.vector.y = cursorSlot->scale.vector.z = pulse;
    cursorSlot->position.vector.x = floatApproach(cursorSlot->position.vector.x, cursorSlot->destination.vector.x, 2.0f);
    cursorSlot->position.vector.y = floatApproach(cursorSlot->position.vector.y, cursorSlot->destination.vector.y, 2.0f);
    cursorSlot->position.vector.z = floatApproach(cursorSlot->position.vector.z, cursorSlot->destination.vector.z, 2.0f);
    gScreenModeControlStorage.pulseTimer++;
    if (gMasterCodeActive == 1 && (gOptionWords.flags & 0x100)) {
        cursorSlot->kind = -1;
    }

    if (gScreenModeControlStorage.modeBits & SCREEN_MODE_PLACING) {
        targetMarker->kind = 0x25;
        boardCellCenter(&gScreenModeControlStorage.target, &targetMarker->position);
    } else {
        targetMarker->kind = -1;
    }

    cursorSlot = &gTransformPool->slots[1];
    cursorSlot->kind = gBoardCellKindTable[gScreenModeControlStorage.cachedCellEntry].modelKind;
    boardCellCenter(&gScreenModeControlStorage.cursor, &cursorSlot->position);
    cursorSlot->position = gTransformPool->slots[0].position;
    cursorSlot->rotation.vector.y = (gBoardCellKindTable + gScreenModeControlStorage.cachedCellEntry)->angle / 180.0f * 3.1415927f;
    cursorSlot->scale.vector.z = 0.5f;
    cursorSlot->scale.vector.y = 0.5f;
    cursorSlot->scale.vector.x = 0.5f;

    if (messageFindKind(0x12) == -1) {
        func_00AA2D28(gBoardStatusText, 0x12, 4, 4, -1, -1, 0, 0, 2.0f, 2, 0x802F4F5F);
        func_00AA2D28(gBoardCursorText, 0x12, 4, 0x24, -1, -1, 0, 0, 2.0f, 2, 0x802F4F5F);
        transformIndex = func_00AA2D28(gEntryCellTable->title, 0x12, 4, 0x188, -1, -1, 0, 0, 2.0f, 2,
                              0x802F4F5F);
        gScreenModeControlStorage.textX[transformIndex] = 504.0f - gScreenModeControlStorage.textWidth[transformIndex];
    } else {
        gBoardCursorText[gBoardCursorDigitOffsets[0]] = (gScreenModeControlStorage.cursor.cellGroupIndex) / 10 + '0';
        gBoardCursorText[gBoardCursorDigitOffsets[0] + 1] = (gScreenModeControlStorage.cursor.cellGroupIndex) % 10 + '0';
        gBoardCursorText[gBoardCursorDigitOffsets[1]] = (gScreenModeControlStorage.cursor.rowIndex) / 10 + '0';
        gBoardCursorText[gBoardCursorDigitOffsets[1] + 1] = (gScreenModeControlStorage.cursor.rowIndex) % 10 + '0';
        gBoardCursorText[gBoardCursorDigitOffsets[2]] = (gScreenModeControlStorage.cursor.columnIndex) / 10 + '0';
        gBoardCursorText[gBoardCursorDigitOffsets[2] + 1] = (gScreenModeControlStorage.cursor.columnIndex) % 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[0]] = (gEntryCellTable->counterB) / 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[0] + 1] = (gEntryCellTable->counterB) % 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[1]] = (gEntryCellTable->counterA) / 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[1] + 1] = (gEntryCellTable->counterA) % 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[2]] = (150 - gScreenModeControlStorage.placedKindAD) / 100 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[2] + 1] = (150 - gScreenModeControlStorage.placedKindAD) / 10 % 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[2] + 2] = (150 - gScreenModeControlStorage.placedKindAD) % 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[3]] = (20 - gScreenModeControlStorage.placedKindD) / 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[3] + 1] = (20 - gScreenModeControlStorage.placedKindD) % 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[4]] = '4' - gScreenModeControlStorage.placedKindC;
        gBoardStatusText[gBoardStatusDigitOffsets[5]] = (s16) (boardCountFreeLifts() / 10) % 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[5] + 1] = boardCountFreeLifts() % 10 + '0';
    }

    if (D_4B3470[0].pressed & PAD_START) {
        editorMenuOpen();
        menuCursorInit(0);
    } else if (D_4B3470[0].pressed & PAD_SELECT) {
        editorToolsMenuOpen();
        menuCursorInit(0);
    }
}

extern u16 gEffectIdTable[];

void effectRestartFromTable(void) {
    s16 effectId;

    messageCloseKind(0x15);
    effectId = gEffectIdTable[0] + 0x200;
    messageShowEntry(effectId, 0x15, 0x7C, 0x24, -1, -1, 0, 0, 1.0f, 0, 0x602F4F5F);
}


void boardEditorShowMessage(s16 message)
{
    soundPlay(-1, 3, 4);
    D_4B3470[0].unmodeled_4e = -D_4B3470[0].repeatDelay;
    screenDefaultsSet();
    if (gScreenModeControlStorage.lastMessage != message) {
        gScreenModeControlStorage.lastMessage = message;
        ov04CallEntryRoutine(message);
    }
}

s32 boardCheckSpaceAbove(EntryCoord *coord, s16 cellValue)
{
    s32 i;

    if (cellValue < 14 || cellValue > 23) {
        return 1;
    }
    for (i = 1; i <= 2; i++) {
        if (coord->rowIndex < BOARD_ROWS - i
            && *entryCellAt(coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + (coord->rowIndex + i) * BOARD_COLUMNS
                            + coord->columnIndex) != 0) {
            boardEditorShowMessage(0x21C);
            return (gOptionWords.flags & OPTION_EDIT_UNLIMITED) > 0;
        }
    }
    return 1;
}

/* Returns 0 (message 0x21B, unless option 0x4000) when one of the two cells below coord holds a start or goal
   (14..23), which needs both cells above it free. */
s32 boardCheckHeadroomBelow(EntryCoord *coord)
{
    s32 i;
    s16 cell;

    for (i = 1; i < 3; i++) {
        if (coord->rowIndex >= i) {
            cell = *entryCellAt(coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                                + (coord->rowIndex - i) * BOARD_COLUMNS + coord->columnIndex);
            if (cell >= 14 && cell <= 23) {
                boardEditorShowMessage(0x21B);
                return (gOptionWords.flags & 0x4000) > 0;
            }
        }
    }
    return 1;
}


s32 boardCheckNeighbourFacing(EntryCoord *coord, s16 cellValue)
{
    s32 i;
    s32 direction;

    if (cellValue == 0 || cellValue == 24) {
        return 1;
    }
    for (i = 0; i < 2; i++) {
        if (coord->rowIndex >= i) {
            for (direction = 0; direction < 4; direction++) {
                /* The original computes the group offset unsigned (not sure why; perhaps from a sizeof). */
                if (*entryCellAt((coord->rowIndex - i) * BOARD_COLUMNS
                                 + ((coord->cellGroupIndex
                                     + gDirectionCellStepX[direction]) * (u32) (BOARD_ROWS * BOARD_COLUMNS)
                                    + (coord->columnIndex + gDirectionCellStepZ[direction])))
                    == (direction + 2) % 4 + 2) {
                    boardEditorShowMessage(0x21D);
                    return (gOptionWords.flags & OPTION_EDIT_UNLIMITED) > 0;
                }
            }
        }
    }
    return 1;
}

/* Returns 0 (message 0x21E, unless option 0x4000) when the cell a slope leads to, or the one above it, is taken. */
s32 boardCheckSlopeExit(EntryCoord *coord, s16 cellValue)
{
    s16 *cell;
    s32 row;
    s16 value;

    if (cellValue < 2 || cellValue > 5) {
        return 1;
    }
    for (row = 0; row < 2; row++) {
        if (coord->rowIndex < BOARD_ROWS - row) {
            cell = &gEntryCellTable->cells[((coord->rowIndex + row) * BOARD_COLUMNS
                                             + (coord->cellGroupIndex + gDirectionCellStepX[cellValue - 2])
                                                 * (u32) (BOARD_ROWS * BOARD_COLUMNS))
                                            + (coord->columnIndex + gDirectionCellStepZ[cellValue - 2])];
            value = *cell;
            if (value != 0 && value != 24) {
                boardEditorShowMessage(0x21E);
                return (gOptionWords.flags & OPTION_EDIT_UNLIMITED) > 0;
            }
        }
    }
    return 1;
}


/* Places a lift (cellValue 6..13) at coord: takes a free lift (or shows message 0x222 and returns -1), records its
   cell, travel 0 and no direction, creates its model and removes the six rail models of the lift. Returns the
   lift. */
s32 boardPlaceLift(EntryCoord *coord, s16 cellValue)
{
    s16 lift = boardFindFreeLift();
    s32 slot;

    if (lift == -1) {
        boardEditorShowMessage(MESSAGE_NO_FREE_LIFT);
        return -1;
    }
    gEntryCellTable->liftCoords[lift] = *coord;
    gEntryCellTable->liftTravel[lift] = 0;
    gEntryCellTable->liftDirection[lift] = -1;
    *entryCellAt(coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + coord->rowIndex * BOARD_COLUMNS
                 + coord->columnIndex) = cellValue;
    boardCellTransformSetup(lift + LIFT_FIRST_SLOT, coord, cellValue);
    for (slot = LIFT_RAIL_FIRST_SLOT + lift * LIFT_RAIL_SLOTS; slot < LIFT_RAIL_FIRST_SLOT + (lift + 1) * LIFT_RAIL_SLOTS; slot++) {
        if ((&gTransformPool->slots[slot])->kind != -1) {
            boardRemoveCell(&(&gTransformPool->slots[slot])->coord);
        }
        (&gTransformPool->slots[slot])->kind = -1;
    }
    return lift;
}

/* Makes the lift at cursor travel to target: its direction, travel and rail models. */
void boardSetLiftPath(EntryCoord *cursor, EntryCoord *target)
{
    s32 liftIndex = boardFindLiftAt(cursor);
    s16 kind = gEntryCellTable->cells[BOARD_CELL_INDEX(cursor->cellGroupIndex, cursor->rowIndex, cursor->columnIndex)];
    s32 dx;
    s32 dy;
    s32 dz;
    s32 i;
    s32 rail;
    s16 firstTrail;
    EntryCoord coord;

    /* The lift direction (an index of gDirectionCellStepX/Y/Z, -1 none). The for (;;) runs once: it only gives
       the code layout of the original. */
    for (;;) {
        if (target->columnIndex < cursor->columnIndex) {
            gEntryCellTable->liftDirection[liftIndex] = 0;
            break;
        }
        if (target->columnIndex > cursor->columnIndex) {
            gEntryCellTable->liftDirection[liftIndex] = 2;
            break;
        }
        if (target->cellGroupIndex < cursor->cellGroupIndex) {
            gEntryCellTable->liftDirection[liftIndex] = 3;
            break;
        }
        if (target->cellGroupIndex > cursor->cellGroupIndex) {
            gEntryCellTable->liftDirection[liftIndex] = 1;
            break;
        }
        if (target->rowIndex < cursor->rowIndex) {
            gEntryCellTable->liftDirection[liftIndex] = 4;
            break;
        }
        if (target->rowIndex > cursor->rowIndex) {
            gEntryCellTable->liftDirection[liftIndex] = 5;
            break;
        }
        gEntryCellTable->liftDirection[liftIndex] = -1;
        break;
    }
    dx = cursor->cellGroupIndex - target->cellGroupIndex;
    dy = cursor->rowIndex - target->rowIndex;
    dz = cursor->columnIndex - target->columnIndex;
    /* The builtin preserves the hardware square root and library fallback. */
    gEntryCellTable->liftTravel[liftIndex] = __builtin_sqrtf(dx * dx + dy * dy + dz * dz);
    for (rail = liftIndex * LIFT_RAIL_SLOTS + LIFT_RAIL_FIRST_SLOT; rail < liftIndex * LIFT_RAIL_SLOTS + LIFT_RAIL_FIRST_SLOT + LIFT_RAIL_SLOTS; rail++) {
        gTransformPool->slots[rail].kind = -1;
    }
    coord = *cursor;
    firstTrail = liftIndex * LIFT_RAIL_SLOTS + LIFT_RAIL_FIRST_SLOT;
    for (i = 0; i < gEntryCellTable->liftTravel[liftIndex]; i++) {
        coord.cellGroupIndex += gDirectionCellStepX[gEntryCellTable->liftDirection[liftIndex]];
        coord.rowIndex += gDirectionCellStepY[gEntryCellTable->liftDirection[liftIndex]];
        coord.columnIndex += gDirectionCellStepZ[gEntryCellTable->liftDirection[liftIndex]];
        boardCellTransformSetup(firstTrail + i + 1, &coord, 24);
        *entryCellAt(coord.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + coord.rowIndex * BOARD_COLUMNS + coord.columnIndex) = 24;
    }
    boardCellTransformSetup(firstTrail, &gEntryCellTable->liftCoords[liftIndex], 24);
    boardCellTransformSetup(liftIndex + LIFT_FIRST_SLOT, &gEntryCellTable->liftCoords[liftIndex], kind);
    boardCellTransformSetup(liftIndex + LIFT_END_FIRST_SLOT, target, kind);
    (&gTransformPool->slots[liftIndex + LIFT_END_FIRST_SLOT])->opacity = 0.5f;
}

/* Removes the lift at coord: hides its models and rails, clears the cells it travels over and frees its entry. */
void boardRemoveLift(EntryCoord *coord)
{
    s32 liftIndex = boardFindLiftAt(coord);
    s32 i;
    /* Keep the byte offset first to preserve the original address-add operand order. */
    TransformSlot *lift = transformSlotAt(liftIndex);
    s32 rail;
    EntryCoord cursor;
    s16 *cell;

    lift[LIFT_END_FIRST_SLOT].kind =
        lift[LIFT_FIRST_SLOT].kind = -1;
    for (rail = 0; rail < LIFT_RAIL_SLOTS; rail++) {
        gTransformPool->slots[LIFT_RAIL_FIRST_SLOT + liftIndex * LIFT_RAIL_SLOTS + rail].kind = -1;
    }
    cursor = gEntryCellTable->liftCoords[liftIndex];
    for (i = 0; i < gEntryCellTable->liftTravel[liftIndex]; i++) {
        cursor.cellGroupIndex += gDirectionCellStepX[gEntryCellTable->liftDirection[liftIndex]];
        cursor.rowIndex += gDirectionCellStepY[gEntryCellTable->liftDirection[liftIndex]];
        cursor.columnIndex += gDirectionCellStepZ[gEntryCellTable->liftDirection[liftIndex]];
        cell = &gEntryCellTable->cells[cursor.rowIndex * BOARD_COLUMNS
            + cursor.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + cursor.columnIndex];
        *cell = 0;
    }
    gEntryCellTable->liftCoords[liftIndex].cellGroupIndex =
        gEntryCellTable->liftCoords[liftIndex].rowIndex =
        gEntryCellTable->liftCoords[liftIndex].columnIndex = 0;
    gEntryCellTable->liftTravel[liftIndex] = -1;
    gEntryCellTable->liftDirection[liftIndex] = -1;
}

/* The lifts: LIFT_COUNT moving platforms of the board. Lift j is drawn by transform slot LIFT_FIRST_SLOT + j; its
   cell in gEntryCellTable holds 6 + the lane that drives it, gEntryCellTable->liftTravel[j] its travel in cells (-1 when the lift is
   absent) and gEntryCellTable->liftDirection[j] its LIFT_DIRECTION_* axis. */
#define LIFT_LANE_COUNT 4
s16 boardFindFreeLift(void)
{
    s32 index;

    for (index = 0; index < LIFT_COUNT; index++) {
        if (gEntryCellTable->liftTravel[index] == -1) {
            return index;
        }
    }
    return -1;
}

s16 boardCountFreeLifts(void)
{
    s32 index;
    s16 count = 0;

    for (index = 0; index < LIFT_COUNT; index++) {
        if (gEntryCellTable->liftTravel[index] != -1) {
            count++;
        }
    }
    return LIFT_COUNT - count;
}

s16 boardFindLiftAt(EntryCoord *coord)
{
    s32 index;

    for (index = 0; index < LIFT_COUNT; index++) {
        if (gTransformPool->slots[LIFT_FIRST_SLOT + index].coord.cellGroupIndex == coord->cellGroupIndex
            && gTransformPool->slots[LIFT_FIRST_SLOT + index].coord.rowIndex == coord->rowIndex
            && gTransformPool->slots[LIFT_FIRST_SLOT + index].coord.columnIndex == coord->columnIndex) {
            return index;
        }
    }
    return -1;
}

/* LIFT_DIRECTION_* (the axis a lift pushes an actor along): -z, +x, +z, -x, -y, +y. */
#define LIFT_DIRECTION_NONE -1

/* Lane states (ScreenModeControl.liftState). */
#define LIFT_STATE_IDLE 0
#define LIFT_STATE_RISING 1
#define LIFT_STATE_LOWERING 2
#define LIFT_STATE_LOWERED 3
#define LIFT_STATE_RAISED 4
#define LIFT_STATE_HELD 5

/* Actor yaw facing away from each horizontal LIFT_DIRECTION_*: one f32[4], which the scaffold labels entry by entry. */
extern f32 D_00AA44BC[];
extern f32 D_00AA44C0[];
extern f32 D_00AA44C4[];


/* Runs the lifts: each lane's button raises its lifts while held, then the lifts move their transforms one step and
   carry, push or knock back the actors on and around them. */
void boardLiftsUpdate(void) {
    EntryCoord coord;
    TransformPosition home;
    TransformPosition top;
    TransformPosition previous;
    TransformPosition delta;
    u16 held[2];
    u16 pressed[2];
    u16 laneButtons[LIFT_LANE_COUNT] = { PAD_CIRCLE, PAD_CROSS, PAD_TRIANGLE, PAD_SQUARE };
    f32 knockbackSpeeds[3] = { 0.2f, 0.3f, 0.4f };
    s32 laneIndex;
    s32 liftIndex;
    s32 actorIndex;
    s32 particleIndex;
    s32 divisor;
    s16 lane;
    s16 direction;
    s16 axis;
    TransformSlot *lift;
    MovingActorSlot *actor;
    ScreenModeControl *screenControl = &gScreenModeControlStorage;

    if (screenControl->modeBits & SCREEN_MODE_DEMO_INPUT) {
        pressed[0] = pressed[1] = held[0] = held[1] = screenControl->demoButtons;
    } else {
        held[0] = D_4B3470[0].held;
        held[1] = D_4B3470[1].held;
        pressed[0] = D_4B3470[0].pressed;
        pressed[1] = D_4B3470[1].pressed;
    }
    for (laneIndex = 0; laneIndex < LIFT_LANE_COUNT; laneIndex++) {
        switch (gScreenModeControlStorage.liftState[laneIndex]) {
        case LIFT_STATE_IDLE:
            if (held[gScreenModeControlStorage.liftPad[laneIndex]] & laneButtons[laneIndex]) {
                gScreenModeControlStorage.liftState[laneIndex] = LIFT_STATE_RISING;
                gScreenModeControlStorage.liftHeight[laneIndex] = 1;
                for (liftIndex = 0; liftIndex < LIFT_COUNT; liftIndex++) {
                    if (gEntryCellTable->liftTravel[liftIndex] > 0) {
                        lift = &gTransformPool->slots[LIFT_FIRST_SLOT + liftIndex];
                        coord = lift->coord;
                        lane = gEntryCellTable->cells[coord.rowIndex * BOARD_COLUMNS
                                                      + coord.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                                                          + coord.columnIndex] - 6;
                        if (lane == laneIndex) {
                            soundPlay(-1, 1, gScreenModeControlStorage.speedLevel > 0 ? liftIndex + 11 : liftIndex + 1);
                            scoreAdd(gScreenModeControlStorage.liftPad[lane], 1);
                        }
                    }
                }
            }
            break;
        case LIFT_STATE_RISING:
            if (gScreenModeControlStorage.liftHeight[laneIndex]++ >= gScreenModeControlStorage.liftTravel) {
                gScreenModeControlStorage.liftState[laneIndex] = LIFT_STATE_RAISED;
                gScreenModeControlStorage.liftHeight[laneIndex] = gScreenModeControlStorage.liftTravel;
                gScreenModeControlStorage.liftTimer[laneIndex] = 0;
            }
            break;
        case LIFT_STATE_LOWERING:
            if (gScreenModeControlStorage.liftHeight[laneIndex]-- <= 0) {
                gScreenModeControlStorage.liftState[laneIndex] = LIFT_STATE_LOWERED;
                gScreenModeControlStorage.liftHeight[laneIndex] = 0;
                gScreenModeControlStorage.liftTimer[laneIndex] = 0;
            }
            break;
        case LIFT_STATE_LOWERED:
            if (gScreenModeControlStorage.liftTimer[laneIndex]++ >= 5) {
                gScreenModeControlStorage.liftState[laneIndex] = LIFT_STATE_IDLE;
            }
            break;
        case LIFT_STATE_RAISED:
            if (gScreenModeControlStorage.liftTimer[laneIndex]++ >= 5) {
                gScreenModeControlStorage.liftState[laneIndex] = LIFT_STATE_HELD;
            }
            break;
        case LIFT_STATE_HELD:
            if (!(held[gScreenModeControlStorage.liftPad[laneIndex]] & laneButtons[laneIndex])) {
                gScreenModeControlStorage.liftState[laneIndex] = LIFT_STATE_LOWERING;
                gScreenModeControlStorage.liftTimer[laneIndex] = 0;
                for (liftIndex = 0; liftIndex < LIFT_COUNT; liftIndex++) {
                    if (gEntryCellTable->liftTravel[liftIndex] > 0) {
                        lift = &gTransformPool->slots[LIFT_FIRST_SLOT + liftIndex];
                        coord = lift->coord;
                        lane = gEntryCellTable->cells[coord.rowIndex * BOARD_COLUMNS
                                                      + coord.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                                                          + coord.columnIndex] - 6;
                        if (lane == laneIndex) {
                            soundPlay(-1, 0, 8);
                        }
                    }
                }
            }
            break;
        }
        if (gScreenModeControlStorage.liftHeight[laneIndex] < 0) {
            gScreenModeControlStorage.liftHeight[laneIndex] = 0;
        }
        if (gScreenModeControlStorage.liftHeight[laneIndex] > gScreenModeControlStorage.liftTravel) {
            gScreenModeControlStorage.liftHeight[laneIndex] = gScreenModeControlStorage.liftTravel;
        }
    }

    for (liftIndex = 0; liftIndex < LIFT_COUNT; liftIndex++) {
        if (gEntryCellTable->liftTravel[liftIndex] == -1) {
            continue;
        }
        lift = &gTransformPool->slots[LIFT_FIRST_SLOT + liftIndex];
        coord = lift->coord;
        lane = gEntryCellTable->cells[coord.rowIndex * BOARD_COLUMNS
                                      + coord.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + coord.columnIndex] - 6;
        boardCellCenter(&coord, &home);
        top = home;
        axis = gEntryCellTable->liftDirection[liftIndex];
        top.vector.x += gDirectionCellStepX[axis] * gEntryCellTable->liftTravel[liftIndex];
        top.vector.y += gDirectionCellStepY[axis] * gEntryCellTable->liftTravel[liftIndex];
        top.vector.z += gDirectionCellStepZ[axis] * gEntryCellTable->liftTravel[liftIndex];
        previous = lift->position;
        /* Eases from the top (height 0) down to home (full travel). */
        lift->position.vector.x = top.vector.x + (home.vector.x - top.vector.x)
            * ((gScreenModeControlStorage.liftTravel - gScreenModeControlStorage.liftHeight[lane])
               * (gScreenModeControlStorage.liftTravel - gScreenModeControlStorage.liftHeight[lane]))
            / (gScreenModeControlStorage.liftTravel * gScreenModeControlStorage.liftTravel);
        lift->position.vector.y = top.vector.y + (home.vector.y - top.vector.y)
            * ((gScreenModeControlStorage.liftTravel - gScreenModeControlStorage.liftHeight[lane])
               * (gScreenModeControlStorage.liftTravel - gScreenModeControlStorage.liftHeight[lane]))
            / (gScreenModeControlStorage.liftTravel * gScreenModeControlStorage.liftTravel);
        lift->position.vector.z = top.vector.z + (home.vector.z - top.vector.z)
            * ((gScreenModeControlStorage.liftTravel - gScreenModeControlStorage.liftHeight[lane])
               * (gScreenModeControlStorage.liftTravel - gScreenModeControlStorage.liftHeight[lane]))
            / (gScreenModeControlStorage.liftTravel * gScreenModeControlStorage.liftTravel);
        delta.vector.x = lift->position.vector.x - previous.vector.x;
        delta.vector.y = lift->position.vector.y - previous.vector.y;
        delta.vector.z = lift->position.vector.z - previous.vector.z;
        if (delta.vector.x != 0.0f || delta.vector.y != 0.0f || delta.vector.z != 0.0f) {
            if (lift->position.vector.y <= 2.0f) {
                backgroundGridImpulse(lift->position.vector.x + 1.0f, lift->position.vector.z + 1.0f, 0.25f);
            }
            /* Carry the actors standing on this lift. */
            for (actorIndex = 0; actorIndex < 4; actorIndex++) {
                if (gMovingActorSlots.slots[actorIndex].id != -1 && gMovingActorSlots.slots[actorIndex].liftIndex == liftIndex) {
                    MovingActorSlot *rider = &gMovingActorSlots.slots[actorIndex];

                    rider->position.vector.x += delta.vector.x;
                    rider->position.vector.y += delta.vector.y;
                    rider->position.vector.z += delta.vector.z;
                    if (delta.vector.y == 0.0f) {
                        rider->walkTarget = lift->position;
                    }
                    {
                        float standY = gMovingActorSlots.slots[actorIndex].walkTarget.vector.y;
                        MovingActorSlot *raised = &gMovingActorSlots.slots[actorIndex];

                        raised->walkTarget.vector.y = standY + 0.35f;
                        raised->velocity.y += delta.vector.y * 0.35f;
                        if (raised->motionState == 2) {
                            raised->motionState = ACTOR_STATE_WALKING;
                        }
                    }
                    if (delta.vector.y > 0.0f) {
                        gMovingActorSlots.slots[actorIndex].liftIndex = -1;
                        /* Builtins preserve loads across these calls; ordinary declarations differ. */
                        gMovingActorSlots.slots[actorIndex].velocity.x = __builtin_sinf(gMovingActorSlots.slots[actorIndex].rotation.vector.y)
                                                                         * knockbackSpeeds[gScreenModeControlStorage.speedLevel];
                        gMovingActorSlots.slots[actorIndex].velocity.z = __builtin_cosf(gMovingActorSlots.slots[actorIndex].rotation.vector.y)
                                                                         * knockbackSpeeds[gScreenModeControlStorage.speedLevel];
                    }
                }
            }
        }
        direction = LIFT_DIRECTION_NONE;
        if (delta.vector.x < 0.0f) {
            direction = 3;
        }
        if (delta.vector.x > 0.0f) {
            direction = 1;
        }
        if (delta.vector.y < 0.0f) {
            direction = 4;
        }
        if (delta.vector.y > 0.0f) {
            direction = 5;
        }
        if (delta.vector.z < 0.0f) {
            direction = 0;
        }
        if (delta.vector.z > 0.0f) {
            direction = 2;
        }
        if (direction == LIFT_DIRECTION_NONE) {
            continue;
        }
        if (delta.vector.x == 0.0f && delta.vector.y == 0.0f && delta.vector.z == 0.0f) {
            continue;
        }
        /* Push the actors this lift runs into. */
        for (actorIndex = 0; actorIndex < 4; actorIndex++) {
            actor = &gMovingActorSlots.slots[actorIndex];
            if (actor->id == -1 || actor->liftIndex == liftIndex) {
                continue;
            }
            if (actor->position.vector.x + actor->extent.vector.x <= lift->position.vector.x - 0.5f
                || lift->position.vector.x + 0.5f <= actor->position.vector.x - actor->extent.vector.x
                || actor->position.vector.z + actor->extent.vector.z <= lift->position.vector.z - 0.5f
                || lift->position.vector.z + 0.5f <= actor->position.vector.z - actor->extent.vector.z
                || actor->position.vector.y + actor->extent.vector.y <= lift->position.vector.y - 0.5f
                || lift->position.vector.y + 0.5f <= actor->position.vector.y) {
                continue;
            }
            switch (direction) {
            case 0:
                actor->position.vector.z = lift->position.vector.z - 0.5f - actor->extent.vector.z * 1.01f;
                actor->velocity.z += delta.vector.z;
                actor->targetHeading = gDirectionFacingYaw[0];
                actor->direction = 0;
                break;
            case 1:
                actor->position.vector.x = lift->position.vector.x + 0.5f + actor->extent.vector.x * 1.01f;
                actor->velocity.x += delta.vector.x;
                actor->targetHeading = D_00AA44BC[0];
                actor->direction = 1;
                break;
            case 2:
                actor->position.vector.z = lift->position.vector.z + 0.5f + actor->extent.vector.z * 1.01f;
                actor->velocity.z += delta.vector.z;
                actor->targetHeading = D_00AA44C0[0];
                actor->direction = 2;
                break;
            case 3:
                actor->position.vector.x = lift->position.vector.x - 0.5f - actor->extent.vector.x * 1.01f;
                actor->velocity.x += delta.vector.x;
                actor->targetHeading = D_00AA44C4[0];
                actor->direction = 3;
                break;
            case 4:
                actor->position.vector.y = lift->position.vector.y - 0.5f - actor->extent.vector.y * 1.01f;
                actor->velocity.y += delta.vector.y * 0.5f;
                break;
            case 5:
                actor->position.vector.y = lift->position.vector.y + 0.5f + 0.01f;
                actor->velocity.y += delta.vector.y * 0.5f;
                if (actor->motionState == ACTOR_STATE_SLOPE) {
                    actor->motionState = ACTOR_STATE_WALKING;
                }
                actor->velocity.x = sinf(actor->rotation.vector.y) * knockbackSpeeds[gScreenModeControlStorage.speedLevel];
                actor->velocity.z = cosf(actor->rotation.vector.y) * knockbackSpeeds[gScreenModeControlStorage.speedLevel];
                actor->targetHeading = actor->rotation.vector.y;
                soundPlay(actorIndex, 0, 4);
                actorVoicePlay(actorIndex, Get_Rnd(0, 1) == 0 ? 6 : 8);
                actorTableStartChannelSelector(actorIndex, 7);
                break;
            }
            if (direction >= 0 && direction < 5) {
                soundPlay(actorIndex, 0, 5);
                actorVoicePlay(actorIndex, Get_Rnd(8, 9));
                actorTableStartChannelSelector(actorIndex, 4);
                for (particleIndex = 0; particleIndex < 3; particleIndex++) {
                    f32 x;
                    f32 z;

                    divisor = Get_Rnd(1, 5);
                    x = sinf(gDirectionFacingYaw[direction] + Get_Rnd(-500, 500) / 1000.0f) / divisor;
                    divisor = Get_Rnd(1, 5);
                    z = cosf(gDirectionFacingYaw[direction] + Get_Rnd(-500, 500) / 1000.0f) / divisor;

                    transformParticleSpawn(gMovingActorSlots.slots[actorIndex].id + 39, &actor->position.vector, x, 0.25f, z, 0.5f);
                }
            }
            if (actor->motionState == ACTOR_STATE_WALKING) {
                actor->motionState = ACTOR_STATE_IDLE;
            }
            if (actorTableFindCollision(actorIndex) == -1) {
                continue;
            }
            actorTablePushOut(actorIndex);
            if (actorTableFindCollision(actorIndex) == -1) {
                continue;
            }
            soundPlay(actorIndex, 0, 3);
            actorVoicePlay(actorIndex, 10);
            actor->motionState = ACTOR_STATE_CRUSHED;
            actor->extent.vector.x = actor->extent.vector.z = 0.0f;
            actor->model->stateValue = 0.0f;
            actor->timer = 0;
            if (direction == 0 || direction == 2) {
                actor->scale.vector.z = 0.0f;
            }
            if (direction == 1 || direction == 3) {
                actor->scale.ivector[0] = 0;
            }
            if (direction == 4 || direction == 5) {
                actor->scale.ivector[1] = 0;
            }
            switch (direction) {
            case 0:
                actor->position.vector.z = lift->position.vector.z - 0.5f;
                actor->velocity.z += delta.vector.z;
                break;
            case 1:
                actor->position.vector.x = lift->position.vector.x + 0.5f;
                actor->velocity.x += delta.vector.x;
                break;
            case 2:
                actor->position.vector.z = lift->position.vector.z + 0.5f;
                actor->velocity.z += delta.vector.z;
                break;
            case 3:
                actor->position.vector.x = lift->position.vector.x - 0.5f;
                actor->velocity.x += delta.vector.x;
                break;
            case 4:
                actor->position.vector.y = lift->position.vector.y - 0.5f;
                actor->velocity.y += delta.vector.y * 0.5f;
                break;
            case 5:
                actor->position.vector.y = lift->position.vector.y + 0.5f;
                actor->velocity.y += delta.vector.y * 0.5f;
                break;
            }
        }
    }
}

/* Sets up transform slot for the model of the cell at coord: kind 1 under another kind 1 uses the stacked model,
   and a kind-1 cell below switches to its stacked model too. */
void boardCellTransformSetup(s16 slot, EntryCoord *coord, s16 kind)
{
    TransformSlot *transform;
    TransformPosition position;
    EntryCoord below;
    /* The original narrows the table word offset before converting it to bytes. */
    s16 offset = kind * 7;
    s16 modelKind = ((ScreenEffectEntry *)((u8 *)gBoardCellKindTable + (offset * 4)))->modelKind;

    if (kind == 1 && coord->rowIndex + 1 < BOARD_ROWS
        && gEntryCellTable->cells[(coord->rowIndex + 1) * BOARD_COLUMNS + (coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                                  + coord->columnIndex)] == kind) {
        modelKind += 7;
    }
    gScreenModeControlStorage.cellTransforms[coord->rowIndex * BOARD_COLUMNS + coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                                             + coord->columnIndex] = slot;
    transform = &gTransformPool->slots[slot];
    boardCellCenter(coord, &position);
    transform->kind = modelKind;
    transform->position = position;
    transform->position.vector.w = 1.0f;
    transform->rotation.vector.x = transform->rotation.vector.z = 0.0f;
    transform->rotation.vector.w = 1.0f;
    transform->rotation.vector.y = ((ScreenEffectEntry *)((u8 *)gBoardCellKindTable + (offset * 4)))->angle / 180.0f * 3.1415927f;
    transform->scale.vector.z = 1.0f;
    transform->scale.vector.y = 1.0f;
    transform->scale.vector.x = 1.0f;
    transform->scale.vector.w = 1.0f;
    transform->coord = *coord;
    below = *coord;
    below.rowIndex--;
    if (kind != 0 && coord->rowIndex >= 0
        && gEntryCellTable->cells[below.rowIndex * BOARD_COLUMNS + below.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + below.columnIndex] == 1) {
        (gTransformPool->slots + transformPoolFindAt(&below))->kind = gBoardCellKindTable[1].modelKind + 7;
    }
}

s16 transformPoolFindAt(EntryCoord *coord)
{
    s32 index;

    for (index = 0; index < 277; index++) {
        if (gTransformPool->slots[index].kind != -1
            && coord->cellGroupIndex == gTransformPool->slots[index].coord.cellGroupIndex
            && coord->rowIndex == gTransformPool->slots[index].coord.rowIndex
            && coord->columnIndex == gTransformPool->slots[index].coord.columnIndex) {
            return index;
        }
    }
    return -1;
}

s32 actorStepInterpolation(MovingActorSlot *actor)
{
    s32 changed = 0;

    if ((gScreenModeControlStorage.modeBits & 1) != 0 || gScreenModeControlStorage.inputDelayTicks > 0) {
        return 0;
    }
    if (actor->positionStep != -1) {
        Get_MiddlePoint(&actor->positionFrom, &actor->positionTo, actor->positionStep,
            actor->positionDuration, &actor->position.vector);
        actor->positionStep++;
        if (actor->positionStep > actor->positionDuration) {
            actor->positionStep = -1;
            actor->positionDuration = 0;
        }
        changed = 1;
    }
    if (actor->rotationStep != -1) {
        Get_MiddlePoint(&actor->rotationFrom, &actor->rotationTo, actor->rotationStep,
            actor->rotationDuration, &actor->rotation.vector);
        actor->rotationStep++;
        if (actor->rotationStep > actor->rotationDuration) {
            actor->rotationStep = -1;
            actor->rotationDuration = 0;
            if (actor->model != 0) {
                actor->targetHeading = actor->rotation.vector.y;
            }
        }
        changed = 1;
    }
    if (actor->scaleStep != -1) {
        actor->scale.vector.x = actor->scaleFrom.x + (actor->scaleTo.x - actor->scaleFrom.x)
            * actor->scaleStep / actor->scaleDuration;
        actor->scale.vector.y = actor->scaleFrom.y + (actor->scaleTo.y - actor->scaleFrom.y)
            * actor->scaleStep / actor->scaleDuration;
        actor->scale.vector.z = actor->scaleFrom.z + (actor->scaleTo.z - actor->scaleFrom.z)
            * actor->scaleStep / actor->scaleDuration;
        actor->scaleStep++;
        if (actor->scaleStep > actor->scaleDuration) {
            actor->scaleStep = -1;
            actor->scaleDuration = 0;
        }
        changed = 1;
    }
    if (actor->alphaStep != -1) {
        actor->fadeAlpha = actor->alphaFrom + (actor->alphaTo - actor->alphaFrom)
            * actor->alphaStep / actor->alphaDuration;
        actor->alphaStep++;
        if (actor->alphaStep > actor->alphaDuration) {
            actor->alphaStep = -1;
            actor->alphaDuration = 0;
        }
        changed = 1;
    }
    return changed;
}


void actorTableUpdate(void)
{
    s32 i;
    MovingActorSlot *actor;
    ActorModel *model;
    TransformPosition point;

    if (!(gScreenModeControlStorage.modeBits & 1) && gScreenModeControlStorage.inputDelayTicks <= 0) {
        for (i = 0; i < 4; i++) {
            gMovingActorSlots.slots[i].previousPosition = gMovingActorSlots.slots[i].position;
            if (gMovingActorSlots.slots[i].id != -1) {
                actorTableStepMotion(i);
            }
        }
        if (gScreenModeControlStorage.screenMode == 9 || gScreenModeControlStorage.screenMode == 21
            || gScreenModeControlStorage.screenMode == 17) {
            boardLiftsUpdate();
        }
        actorTablePushOutAll();
        for (i = 0; i < 4; i++) {
            if (gMovingActorSlots.slots[i].id == -1 || gMovingActorSlots.slots[i].liftIndex != -1) {
                continue;
            }
            if (gMovingActorSlots.slots[i].previousPosition.vector.x == gMovingActorSlots.slots[i].position.vector.x
                && gMovingActorSlots.slots[i].previousPosition.vector.y == gMovingActorSlots.slots[i].position.vector.y
                && gMovingActorSlots.slots[i].previousPosition.vector.z == gMovingActorSlots.slots[i].position.vector.z) {
                gMovingActorSlots.slots[i].stillFrames++;
            } else {
                gMovingActorSlots.slots[i].stillFrames = 0;
            }
        }
    } else {
        /* The original runs an empty four-pass loop over the actors here (not sure what it did); with an empty
           body GCC deletes the loop, the unused pointer keeps it. */
        for (i = 0; i < 4; i++) {
            actor = &gMovingActorSlots.slots[i];
        }
    }
    if ((gScreenModeControlStorage.modeBits & 1) || gScreenModeControlStorage.inputDelayTicks > 0) {
        for (i = 0; i < 4; i++) {
            model = gMovingActorSlots.slots[i].model;
            if (gMovingActorSlots.slots[i].id != -1) {
                /* Cleared as a word (sw $zero), as in actorTableStepMotion. */
                *(int *) &model->stateValue = 0;
            }
        }
        return;
    }
    for (i = 0; i < 4; i++) {
        actor = &gMovingActorSlots.slots[i];
        model = actor->model;
        if (actor->id == -1 || actor->motionState == ACTOR_STATE_SPAWNING
            || actor->motionState == ACTOR_STATE_SPAWN_HURRIED) {
            continue;
        }
        model->drawFlags = (model->drawFlags & ~0x8000) | 0x8000000;
        if (actor->eventFlags & 2) {
            model->drawFlags &= ~4;
        } else {
            model->drawFlags |= 4;
        }
        actorStepInterpolation(actor);
        model->position = actor->position;
        model->rotation = actor->rotation;
        model->scale = actor->scale;
        if (actor->fadeAlpha == 1.0f) {
            model->drawFlags &= ~0x10000;
        } else {
            model->alpha = actor->fadeAlpha;
            model->drawFlags |= 0x10000;
        }
        model->light = gScreenModeControlStorage.edgeBuffers[2].actorLight;
        point = actor->position;
        point.vector.y += actor->extent.vector.y;
        uwamonoProjectToScreen(&point.vector, &actor->screenPosition);
    }
}

typedef struct BoardRenderPair {
    PxyModelHeader *model;
    TxyBlock *texture;
} BoardRenderPair;

typedef struct BoardRenderAssets {
    unsigned char unmodeled_00[0xC];
    BoardRenderPair pairs[0];
} BoardRenderAssets;

extern BoardRenderAssets D_00ABCEA8;

/* Keep the asset-list header displacement on the final model and texture loads. */
static inline BoardRenderAssets *boardRenderAssetsAt(s32 kind)
{
    return (BoardRenderAssets *) ((unsigned char *) &D_00ABCEA8 + kind * sizeof(BoardRenderPair));
}

void transformPoolUpdateDraw(void)
{
    s32 index;
    TransformSlot *slot;
    float distance;

    pxySetColorScale(&gScreenModeControlStorage.fadeColor);
    for (index = 0; index < 277; index++) {
        slot = &gTransformPool->slots[index];
        if (slot->kind == -1) {
            continue;
        }
        if (!(gScreenModeControlStorage.modeBits & 1) && gScreenModeControlStorage.inputDelayTicks <= 0) {
            if (slot->flags & TRANSFORM_FLAG_FALLING) {
                slot->velocity.y -= 0.02f;
                slot->velocity.x *= 0.95f;
                slot->velocity.z *= 0.95f;
            }
            slot->position.vector.x += slot->velocity.x;
            slot->position.vector.y += slot->velocity.y;
            slot->position.vector.z += slot->velocity.z;
            if (slot->flags & 4) {
                slot->rotation.vector.y += 0.2f;
            }
            if (slot->flags & 8) {
                slot->scale.vector.x = slot->scale.vector.y = slot->scale.vector.z
                    = floatApproach(slot->scale.vector.x, 0.0f, 8.0f);
                if (--slot->lifetime <= 0) {
                    slot->kind = -1;
                }
            }
        }
        xglMatrixStackUnit();
        xglMatrixStackTrans(&slot->position.vector);
        xglMatrixStackRotZ(slot->rotation.vector.z);
        xglMatrixStackRotY(slot->rotation.vector.y);
        xglMatrixStackRotX(slot->rotation.vector.x);
        xglMatrixStackScale(&slot->scale.vector);
        xglMatrixStackSave(slot->matrix);
        nmlModelSetStoredFlag(&gScreenModeControlStorage.edgeBuffers[0].light);
        distance = Get_Distance3D(&slot->position.vector, &gScreenModeControlStorage.cameraPosition);
        if (slot->opacity < 1.0f) {
            if (distance < 1.0f) {
                continue;
            }
            nmlModelSetStencil(1);
            if (distance < 3.0f) {
                nmlModelSetTransparency(slot->opacity * (distance - 1.0f) * 0.5f);
            } else {
                nmlModelSetTransparency(slot->opacity);
            }
            nmlModelSetZwrite(1);
        } else if (index != 5) {
            if (distance < 1.0f) {
                continue;
            }
            if (distance < 3.0f) {
                nmlModelSetStencil(1);
                nmlModelSetTransparency((distance - 1.0f) * 0.5f);
                nmlModelSetZwrite(1);
            }
        }
        nmlModelSetDrawMatrix(slot->matrix);
        nmlModelSetTexture(boardRenderAssetsAt(slot->kind)->pairs[0].texture);
        slot->phase = (slot->phase + 1) % 0x8000;
        pxySetAnimTime(slot->phase);
        pxySubmitModel(boardRenderAssetsAt(slot->kind)->pairs[0].model);
    }
}

s16 effectPairFind(u8 *pair)
{
    s32 index;

    for (index = 0; index < gEffectRecordBase->pairCount; index++) {
        if (pair[0] == gEffectRecordBase->pairs[index].effectByteA
            && pair[1] == gEffectRecordBase->pairs[index].effectByteB) {
            return index;
        }
    }
    return -1;
}

void copyEffectRecordPair(s32 effectRecordId, u8 *effectBytePairOut)
{
    s32 effectRecordOffset = (effectRecordId << 16) >> 15;

    /* Keep the table header displacement on each byte load; array indexing adds an extra address instruction. */
    effectBytePairOut[0] = ((EffectRecordTable *)(effectRecordOffset + (s32)gEffectRecordBase))->pairs[0].effectByteA;
    effectBytePairOut[1] = ((EffectRecordTable *)(effectRecordOffset + (s32)gEffectRecordBase))->pairs[0].effectByteB;
}

/* Byte offset of a ScreenEffectEntry field. */
#define ENTRY_FIELD_OFFSET(field) ((s32) &((ScreenEffectEntry *) 0)->field)

/* A byte of the cell-kind table entry at word index 'word' (kind * words per entry, truncated to s16 as the original
   does), at the byte offset of a field. The offset is a parameter so the table address stays in one register. */
static inline u8 cellKindByte(s16 word, s32 byteOffset)
{
    return ((u8 *) ((int *) gBoardCellKindTable + word))[byteOffset];
}

/* Writes board source to the stage file of stage: a 48x48 preview bitmap, then the board. */
void boardSaveStageFile(s16 source, s16 stage)
{
    char path[] = "host0:/home/xeno/vcd-f/x3u/mg1/com/Stage/Stage_0000.BMP";
    unsigned char pixels[0x1B00];
    BoardBitmapHeader header;
    s32 descriptor;
    s32 i;
    unsigned char *clearPixel;
    s32 group;
    s32 row;
    s32 column;
    long long offset;
    s16 kind;
    s16 colorWord;

    path[47] = stage / 100 + '0';
    path[48] = stage / 10 % 10 + '0';
    path[49] = '0';
    path[50] = stage % 10 + '0';
    func_002EA7B0(path);
    descriptor = func_002E9518(path, 0x602, 0x1FF);
    header.signature = 0x4D42;
    header.fileSize = 0x1B36;
    header.reservedA = header.reservedB = 0;
    header.pixelOffset = 0x36;
    header.headerSize = 0x28;
    header.width = 48;
    header.height = 48;
    header.planes = 1;
    header.bitsPerPixel = 24;
    header.compression = 0;
    header.imageSize = 0x1B00;
    header.horizontalResolution = 0;
    header.verticalResolution = 0;
    header.colorCount = 0;
    header.importantColorCount = 0;
    for (i = 0x1AFF, clearPixel = pixels + 0x1AFF; i >= 0; i--) {
        *clearPixel-- = 0;
    }
    for (row = 0; row < BOARD_ROWS; row++) {
        for (group = 0; group < BOARD_CELL_GROUPS; group++) {
            for (column = 0; column < BOARD_COLUMNS; column++) {
                kind = gEntryCellTable[source].cells[row * BOARD_COLUMNS + group * (BOARD_ROWS * BOARD_COLUMNS) + column];
                offset = 0x1A70 - row * 141 + group * 6 - column * 288;
                colorWord = kind * (sizeof(ScreenEffectEntry) / sizeof(int));
                if (kind != 0) {
                    u8 red;
                    u8 green;
                    u8 blue;
                    red = cellKindByte(colorWord, ENTRY_FIELD_OFFSET(red));
                    green = cellKindByte(colorWord, ENTRY_FIELD_OFFSET(green));
                    blue = cellKindByte(colorWord, ENTRY_FIELD_OFFSET(blue));
                    pixels[offset + 2] = red;
                    pixels[offset + 1] = green;
                    pixels[offset] = blue;
                    pixels[offset + 5] = red;
                    pixels[offset + 4] = green;
                    pixels[offset + 3] = blue;
                    pixels[offset - 142] = red;
                    pixels[offset - 143] = green;
                    pixels[offset - 144] = blue;
                    pixels[offset - 139] = red;
                    pixels[offset - 140] = green;
                    pixels[offset - 141] = blue;
                }
            }
        }
    }
    func_002E9DD0(descriptor, &header.signature, 2);
    func_002E9DD0(descriptor, &header.fileSize, 4);
    func_002E9DD0(descriptor, &header.reservedA, 2);
    func_002E9DD0(descriptor, &header.reservedB, 2);
    func_002E9DD0(descriptor, &header.pixelOffset, 4);
    func_002E9DD0(descriptor, &header.headerSize, 4);
    func_002E9DD0(descriptor, &header.width, 4);
    func_002E9DD0(descriptor, &header.height, 4);
    func_002E9DD0(descriptor, &header.planes, 2);
    func_002E9DD0(descriptor, &header.bitsPerPixel, 2);
    func_002E9DD0(descriptor, &header.compression, 4);
    func_002E9DD0(descriptor, &header.imageSize, 4);
    func_002E9DD0(descriptor, &header.horizontalResolution, 4);
    func_002E9DD0(descriptor, &header.verticalResolution, 4);
    func_002E9DD0(descriptor, &header.colorCount, 4);
    func_002E9DD0(descriptor, &header.importantColorCount, 4);
    func_002E9DD0(descriptor, pixels, sizeof(pixels));
    gEntryCellTable[source].cameraFocus = gScreenModeControlStorage.cameraFocus;
    gEntryCellTable[source].cameraPitch = gScreenModeControlStorage.cameraPitch;
    gEntryCellTable[source].cameraYaw = gScreenModeControlStorage.cameraYaw;
    gEntryCellTable[source].cameraDistance = gScreenModeControlStorage.cameraDistance;
    func_002E9DD0(descriptor, &gEntryCellTable[source], sizeof(BoardImage));
    sceClose(descriptor);
    gEntryCellTable[stage + 2] = gEntryCellTable[source];
    gScreenModeControlStorage.stageCacheLoaded[stage] = 1;
    indexBitClearSecond(stage);
}
/* Loads saved stage `stage` into board `destination` of gEntryCellTable (-1: only check that it exists). The
   stage file is read into the board at D_00AA47C0, its board data moved to the start of that buffer, and kept as
   board stage + 2 so the next load needs no CD read. Returns 0 when the file is missing. */
int boardLoadStageFile(s16 destination, s16 stage)
{
    unsigned char *pixels;
    BoardImage *buffer;
    char path[] = "mg1\\com\\Stage\\Stage_0000.BMP";

    /* Not sure: 0x1B36 is where the board data starts in the stage file. pixels is set in two steps: the original
       loads D_00AA47C0 again for buffer. */
    pixels = (unsigned char *) D_00AA47C0;
    pixels += 0x1B36;
    buffer = D_00AA47C0;

    if ((s8) gScreenModeControlStorage.stageCacheLoaded[stage] == 1) {
        if (destination == -1) {
            return 1;
        }
        gEntryCellTable[destination] = gEntryCellTable[stage + 2];
    } else {
        path[20] = stage / 100 + '0';
        path[21] = stage / 10 % 10 + '0';
        path[22] = '0';
        path[23] = stage % 10 + '0';
        if (xglCdGetFileSize(path) <= 0) {
            return 0;
        }
        if (destination == -1) {
            return 1;
        }
        xglCdReadFile(path, D_00AA47C0, CD_READ_NO_EXTRACT, CD_NOTIFY_DUMMY);
        func_0030CFA4(D_00AA47C0, pixels, sizeof(BoardImage));
        gEntryCellTable[destination] = *buffer;
        gScreenModeControlStorage.stageCacheLoaded[stage] = 1;
        gEntryCellTable[stage + 2] = *buffer;
    }
    return 1;
}

/* Swaps boards 0 and 1 of gEntryCellTable through the board at D_00AA47C0. */
void boardSwapFirstTwo(void)
{
    BoardImage *spare = D_00AA47C0;

    *spare = gEntryCellTable[0];
    gEntryCellTable[0] = gEntryCellTable[1];
    gEntryCellTable[1] = *spare;
}

s16 boardSolidSlotAtPoint(TransformPosition *point);

/* Probes twelve points of the actor's box (four corners at the feet, the top and half height) with
   boardSolidSlotAtPoint; returns the first hit, or -1. */
int actorTableFindCollision(s16 actorIndex)
{
    TransformPosition points[12];
    s32 i;
    s16 hit;

    for (i = 0; i < 12; i++) {
        points[i].vector = gMovingActorSlots.slots[actorIndex].position.vector;
    }
    points[0].vector.x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[0].vector.z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[1].vector.x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[1].vector.z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[2].vector.x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[2].vector.z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[3].vector.x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[3].vector.z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[4].vector.x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[4].vector.z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[4].vector.y += gMovingActorSlots.slots[actorIndex].extent.vector.y;
    points[5].vector.x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[5].vector.z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[5].vector.y += gMovingActorSlots.slots[actorIndex].extent.vector.y;
    points[6].vector.x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[6].vector.z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[6].vector.y += gMovingActorSlots.slots[actorIndex].extent.vector.y;
    points[7].vector.x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[7].vector.z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[7].vector.y += gMovingActorSlots.slots[actorIndex].extent.vector.y;
    points[8].vector.x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[8].vector.z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[8].vector.y += gMovingActorSlots.slots[actorIndex].extent.vector.y * 0.5f;
    points[9].vector.x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[9].vector.z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[9].vector.y += gMovingActorSlots.slots[actorIndex].extent.vector.y * 0.5f;
    points[10].vector.x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[10].vector.z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[10].vector.y += gMovingActorSlots.slots[actorIndex].extent.vector.y * 0.5f;
    points[11].vector.x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[11].vector.z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[11].vector.y += gMovingActorSlots.slots[actorIndex].extent.vector.y * 0.5f;
    actorTableNoopFrame128(points, &points[7], 1);
    for (i = 0; i < 4; i++) {
        actorTableNoopTick(&points[i], &points[i + 4], 1);
    }
    for (i = 0; i < 12; i++) {
        hit = boardSolidSlotAtPoint(&points[i]);
        if (hit != -1) {
            actorTableNoopEnd(&points[i], 5, 0.2f);
            return hit;
        }
    }
    return -1;
}

s8 actorFindStandingLift(s16 actorIndex)
{
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];
    TransformSlot *lift;
    s32 index;

    for (index = 0; index < LIFT_COUNT; index++) {
        if (gEntryCellTable->liftTravel[index] == -1) {
            continue;
        }
        lift = &gTransformPool->slots[LIFT_FIRST_SLOT + index];
        if (actor->position.vector.x + actor->extent.vector.x <= lift->position.vector.x - 0.5f
            || lift->position.vector.x + 0.5f <= actor->position.vector.x - actor->extent.vector.x
            || actor->position.vector.z + actor->extent.vector.z <= lift->position.vector.z - 0.5f
            || lift->position.vector.z + 0.5f <= actor->position.vector.z - actor->extent.vector.z
            || actor->position.vector.y + actor->extent.vector.y <= lift->position.vector.y - 0.5f
            || lift->position.vector.y + 0.5f <= actor->position.vector.y) {
            continue;
        }
        return index;
    }
    return -1;
}

/* 1 when the box of actor `actorIndex` (position +- extent, from its feet up) overlaps the model on the cell at
   coord (+-0.5); 0 when not or when the cell has no model. */
s32 actorTableOverlapsCell(s16 actorIndex, EntryCoord *coord)
{
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];
    s16 slot = transformPoolFindAt(coord);
    TransformSlot *transform;

    if (slot == -1) {
        return 0;
    }
    transform = &gTransformPool->slots[slot];
    if (actor->position.vector.x + actor->extent.vector.x <= transform->position.vector.x - 0.5f) {
        return 0;
    }
    if (transform->position.vector.x + 0.5f <= actor->position.vector.x - actor->extent.vector.x) {
        return 0;
    }
    if (actor->position.vector.z + actor->extent.vector.z <= transform->position.vector.z - 0.5f) {
        return 0;
    }
    if (transform->position.vector.z + 0.5f <= actor->position.vector.z - actor->extent.vector.z) {
        return 0;
    }
    if (actor->position.vector.y + actor->extent.vector.y <= transform->position.vector.y - 0.5f) {
        return 0;
    }
    if (transform->position.vector.y + 0.5f <= actor->position.vector.y) {
        return 0;
    }
    return 1;
}

/* The transform slot of the lift or board cell that point is inside, or -1. Slopes (kinds 2..5) count only below
   their surface; other cells only when their kind is standable. */
s16 boardSolidSlotAtPoint(TransformPosition *point)
{
    EntryCoord coord;
    TransformPosition center;
    s32 i;
    s16 kind;
    s16 propertyWord;
    f32 height = 0.0f;
    f32 fractionX;
    f32 fractionZ;

    for (i = 0; i < LIFT_COUNT; i++) {
        if (gEntryCellTable->liftTravel[i] != -1) {
            TransformSlot *lift = &gTransformPool->slots[i + LIFT_FIRST_SLOT];
            if (point->vector.x <= lift->position.vector.x - 0.5f
                || point->vector.x >= lift->position.vector.x + 0.5f
                || point->vector.y <= lift->position.vector.y - 0.5f
                || point->vector.y >= lift->position.vector.y + 0.5f
                || point->vector.z <= lift->position.vector.z - 0.5f
                || point->vector.z >= lift->position.vector.z + 0.5f) {
                continue;
            }
            return i + LIFT_FIRST_SLOT;
        }
    }
    boardCellAtPosition(point, &coord);
    if ((u16)coord.cellGroupIndex >= BOARD_CELL_GROUPS) {
        return -1;
    }
    if ((u16)coord.rowIndex >= BOARD_ROWS) {
        return -1;
    }
    if ((u16)coord.columnIndex >= BOARD_COLUMNS) {
        return -1;
    }
    kind = gEntryCellTable->cells[coord.rowIndex * BOARD_COLUMNS + coord.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                                  + coord.columnIndex];
    /* gBoardCellKindTable[kind].standable, read as word kind * 7 + 2 of the table through a short index (the
       original truncates the word index to 16 bits; a field access does not). */
    propertyWord = kind * (sizeof(ScreenEffectEntry) / sizeof(int)) + 2;
    if (kind >= 2 && kind <= 5) {
        boardCellCenter(&coord, &center);
        fractionX = point->vector.x - (s32)point->vector.x;
        fractionZ = point->vector.z - (s32)point->vector.z;
        switch (kind) {
        case 2:
            height = gScreenModeControlStorage.boardOrigin.vector.y + fractionZ + coord.rowIndex;
            break;
        case 3:
            height = gScreenModeControlStorage.boardOrigin.vector.y + 1.0f - fractionX + coord.rowIndex;
            break;
        case 4:
            height = gScreenModeControlStorage.boardOrigin.vector.y + 1.0f - fractionZ + coord.rowIndex;
            break;
        case 5:
            height = gScreenModeControlStorage.boardOrigin.vector.y + fractionX + coord.rowIndex;
            break;
        }
        if (point->vector.y < height) {
            return transformPoolFindAt(&coord);
        }
        return -1;
    }
    if (((int *) gBoardCellKindTable)[propertyWord] == 1) {
        return transformPoolFindAt(&coord);
    }
    return -1;
}
