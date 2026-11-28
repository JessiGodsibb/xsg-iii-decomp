/*
 * OV04 original TU 4: 0x00a870a8..0x00a8deb0 (40 functions)
 */
#include "common.h"
#include "ov04/board.h"
#include "ov04/get_019.h"
#include "ov04/libc.h"
#include "ov04/tu002.h"
#include "ov04/tu004.h"
#include "ov04/tu006.h"
#include "ov04/tu007.h"
#include "ov04/tu008.h"
#include "ov04/tu014.h"
#include "ov04/tu018.h"
#include "ov04/tu020.h"
#include "ov04/option_state.h"
#include "ov04/pad.h"

typedef signed char s8;
typedef int s32;



/* Direct indexing changes address instruction order in boardCellModelCreate and boardCheckSpaceAbove. */
static inline s16 *entryCellAt(s32 cellIndex)
{
    return &gEntryCellTable->cells[cellIndex];
}

s32 boardCheckSpaceAbove(EntryCoord *coord, s16 cellValue);
s32 func_00A8A1F8(EntryCoord *coord);
s32 boardCheckNeighbourFacing(EntryCoord *coord, s16 cellValue);
s32 func_00A8A3F0(EntryCoord *coord, s16 cellValue);
s16 boardFindFreeLift(void);
s32 func_00A8A500(EntryCoord *coord, s16 cellValue);
void boardCellModelCreate(EntryCoord *coord);
s32 func_00A8DA40(s16 actorIndex, EntryCoord *coord);
void boardEditorShowMessage(s16 message);
s32 func_00A874F0(EntryCoord *coord);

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
    if (func_00A8A1F8(coord) == 0) {
        return 0;
    }
    if (boardCheckNeighbourFacing(coord, cellValue) == 0) {
        return 0;
    }
    if (func_00A8A3F0(coord, cellValue) == 0) {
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
    func_00A874F0(coord);
    if ((cellValue >= 6 && cellValue <= 13) && func_00A8A500(coord, cellValue) == -1) {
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
        if (gMovingActorSlots.slots[actorIndex].id != -1 && func_00A8DA40(actorIndex, coord) == 1) {
            actorTableRemoveRange(actorIndex, actorIndex);
        }
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A874F0);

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

void func_00A8BEA0(s16 slot, EntryCoord *coord, s16 kind);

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
        return func_00A8BEA0(slot, coord, kind);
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
        func_00A989B0(0x381, 0x54, 0x50, 0x120, 0x20, 0, 0x78, 1.0f);
    }
    return invalid;
}

/* World position of the centre of a board cell. */
void boardCellCenter(EntryCoord *coord, TransformPosition *position) {
    position->vector.x = gScreenModeControlStorage.boardOrigin.x + coord->cellGroupIndex + 0.5f;
    position->vector.y = gScreenModeControlStorage.boardOrigin.y + coord->rowIndex + 0.5f;
    position->vector.z = gScreenModeControlStorage.boardOrigin.z + coord->columnIndex + 0.5f;
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A87A98);

/* One 0x1C-byte entry of the screen effect table. */
typedef struct ScreenEffectEntry {
    s32 modelKind;             /* 0x00 */
    s32 angle;                 /* 0x04: degrees */
    unsigned char unmodeled_08[4];
    s32 enabled;               /* 0x0C */
    unsigned char unmodeled_10[0xC];
} ScreenEffectEntry;

extern ScreenEffectEntry gBoardCellKindTable[25];

void boardSetCellModelVariant(s16 variant)
{
    gBoardCellKindTable[1].modelKind = variant + 1;
    gBoardCellKindTable[5].modelKind = gBoardCellKindTable[4].modelKind =
        gBoardCellKindTable[3].modelKind = gBoardCellKindTable[2].modelKind = variant + 15;
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A881C0);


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
    gScreenModeControlStorage.unk_FE = 1;
    gScreenModeControlStorage.loadStage = stage;
    gScreenModeControlStorage.modeBits = flags;
    gScreenModeControlStorage.screenMode = 8;
    gScreenModeControlStorage.unk_100 = 0;
    func_00A8D1B0(1, stage);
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
  screenControl->unk_100 = 0;
  screenControl->unk_FE = 3;
  for (transformIndex = 0; transformIndex < 270; transformIndex++)
  {
    zeroScalar = 0.0f;
    transform->scale.vector.z = zeroScalar;
    transform->scale.vector.x = (transform->scale.vector.y = zeroScalar);
    transform->scale.vector.w = 1.0f;
    transform->rotation.x = 0.0f;
    transform->rotation.z = 0.0f;
    transform->rotation.w = 1.0f;
    transform += 1;
  }

}

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A886B0);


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

void func_00A8A678(EntryCoord *cursor, EntryCoord *target);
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
            func_00A8A678(&gScreenModeControlStorage.cursor, &gScreenModeControlStorage.target);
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
                        func_00A874F0(&(gTransformPool->slots + transformIndex)->coord);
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
                    if (func_00A874F0(&gScreenModeControlStorage.cursor) == 1) {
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
    cursorSlot->rotation.y = (gBoardCellKindTable + gScreenModeControlStorage.cachedCellEntry)->angle / 180.0f * 3.1415927f;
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

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A8A1F8);

extern s16 gDirectionCellStepX[6];      /* x step of each LIFT_DIRECTION_* */
extern s16 gDirectionCellStepY[6];      /* y step */
extern s16 gDirectionCellStepZ[6];      /* z step */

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

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A8A3F0);

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A8A500);

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A8A678);

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A8AA60);

/* The lifts: LIFT_COUNT moving platforms of the board. Lift j is drawn by transform slot LIFT_FIRST_SLOT + j; its
   cell in gEntryCellTable holds 6 + the lane that drives it, gEntryCellTable->lifts.travel[j] its travel in cells (-1 when the lift is
   absent) and gEntryCellTable->lifts.direction[j] its LIFT_DIRECTION_* axis. */
#define LIFT_LANE_COUNT 4
s16 boardFindFreeLift(void)
{
    s32 index;

    for (index = 0; index < LIFT_COUNT; index++) {
        if (gEntryCellTable->lifts.travel[index] == -1) {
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
        if (gEntryCellTable->lifts.travel[index] != -1) {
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
extern f32 gDirectionFacingYaw[];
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
                    if (gEntryCellTable->lifts.travel[liftIndex] > 0) {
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
                    if (gEntryCellTable->lifts.travel[liftIndex] > 0) {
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
        if (gEntryCellTable->lifts.travel[liftIndex] == -1) {
            continue;
        }
        lift = &gTransformPool->slots[LIFT_FIRST_SLOT + liftIndex];
        coord = lift->coord;
        lane = gEntryCellTable->cells[coord.rowIndex * BOARD_COLUMNS
                                      + coord.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + coord.columnIndex] - 6;
        boardCellCenter(&coord, &home);
        top = home;
        axis = gEntryCellTable->lifts.direction[liftIndex];
        top.vector.x += gDirectionCellStepX[axis] * gEntryCellTable->lifts.travel[liftIndex];
        top.vector.y += gDirectionCellStepY[axis] * gEntryCellTable->lifts.travel[liftIndex];
        top.vector.z += gDirectionCellStepZ[axis] * gEntryCellTable->lifts.travel[liftIndex];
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
                        gMovingActorSlots.slots[actorIndex].velocity.x = __builtin_sinf(gMovingActorSlots.slots[actorIndex].heading)
                                                                         * knockbackSpeeds[gScreenModeControlStorage.speedLevel];
                        gMovingActorSlots.slots[actorIndex].velocity.z = __builtin_cosf(gMovingActorSlots.slots[actorIndex].heading)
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
                if (actor->motionState == 2) {
                    actor->motionState = ACTOR_STATE_WALKING;
                }
                actor->velocity.x = sinf(actor->heading) * knockbackSpeeds[gScreenModeControlStorage.speedLevel];
                actor->velocity.z = cosf(actor->heading) * knockbackSpeeds[gScreenModeControlStorage.speedLevel];
                actor->targetHeading = actor->heading;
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

                    func_00A97D90(gMovingActorSlots.slots[actorIndex].id + 39, &actor->position.vector, x, 0.25f, z, 0.5f);
                }
            }
            if (actor->motionState == ACTOR_STATE_WALKING) {
                actor->motionState = ACTOR_STATE_IDLE;
            }
            if (func_00A8D5A8(actorIndex) == -1) {
                continue;
            }
            func_00A84870(actorIndex);
            if (func_00A8D5A8(actorIndex) == -1) {
                continue;
            }
            soundPlay(actorIndex, 0, 3);
            actorVoicePlay(actorIndex, 10);
            actor->motionState = ACTOR_STATE_CRUSHED;
            actor->extent.vector.x = actor->extent.vector.z = 0.0f;
            actor->model->stateValue = 0.0f;
            actor->timer = 0;
            if (direction == 0 || direction == 2) {
                actor->unk_58 = 0.0f;
            }
            if (direction == 1 || direction == 3) {
                actor->unk_50 = 0;
            }
            if (direction == 4 || direction == 5) {
                actor->unk_54 = 0;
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

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A8BEA0);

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

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A8C1D8);

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A8C408);

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A8C7A8);

typedef struct EffectRecordPair {
    u8 effectByteA;
    u8 effectByteB;
} EffectRecordPair;

typedef struct EffectRecordTable {
    u8 unmodeled_00[2];
    s16 pairCount;
    u8 unmodeled_04[0x20];
    EffectRecordPair pairs[0];
} EffectRecordTable;

extern EffectRecordTable *gEffectRecordBase;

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

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A8CBB0);

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A8D1B0);

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A8D4A0);

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A8D5A8);

s8 actorFindStandingLift(s16 actorIndex)
{
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];
    TransformSlot *lift;
    s32 index;

    for (index = 0; index < LIFT_COUNT; index++) {
        if (gEntryCellTable->lifts.travel[index] == -1) {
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

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A8DA40);

INCLUDE_ASM("asm/nonmatchings/ov04/tu004", func_00A8DB70);

