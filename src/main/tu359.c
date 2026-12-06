#include "common.h"

typedef int s32;

typedef float f32;

typedef unsigned char u8;

const f32 gWavePlaneOffset[4] = { 12.0f, 12.0f, 0.0f, 0.0f };

const f32 gSlotLevelMinimum[4] = { 399.0f, 30.0f, 0.0f, 0.0f };

extern u8 gSlotMenuPlanes[384];
void njPlaneInit();
void njPlaneSetMode();

/* Resets the slot menu block at D_005C1240: four plane records start in mode 2 and the step and fade counters are
   cleared. The block base is gSlotMenuPlanes - 0x120 (the plane array starts at +0x120). */
void slotMenuPlanesReset(void) {
    njPlaneInit(gSlotMenuPlanes);
    njPlaneSetMode(gSlotMenuPlanes, 2);
    njPlaneInit(gSlotMenuPlanes + 0xC0);
    njPlaneSetMode(gSlotMenuPlanes + 0xC0, 2);
    njPlaneInit(gSlotMenuPlanes + 0x180);
    njPlaneSetMode(gSlotMenuPlanes + 0x180, 2);
    njPlaneInit(gSlotMenuPlanes + 0x240);
    njPlaneSetMode(gSlotMenuPlanes + 0x240, 2);
    {
        u8 *menuBase = gSlotMenuPlanes - 0x120;
        *(s32 *) (menuBase + 0x420) = 0;
        *(s32 *) (menuBase + 0x424) = 0;
        *(s32 *) (menuBase + 0x428) = 0;
        *(s32 *) (menuBase + 0x42C) = 0;
        *(s32 *) (menuBase + 0x430) = 0;
    }
}

typedef struct PointRow {
    f32 x;
    f32 y;
    f32 pad[2];
} PointRow;

typedef struct SlotGroupPosition {
    f32 x;
    f32 y;
} SlotGroupPosition;

/* One 0xC0-byte plane record of the slot menu block (the NjPlane view is not used: the size differs). */
typedef struct SlotMenuPlane {
    u8 unk_00[0xC0];
} SlotMenuPlane;

/* The slot menu block at D_005C1240. Plane records follow the cursors; the bar fields are written by the fill code. */
typedef struct SlotMenuState {
    s32 active;                     /* 0x000 */
    u8 unmodeled_004[0xDC];
    PointRow origin;                /* 0x0E0 */
    PointRow rowCursorTop;               /* 0x0F0 */
    PointRow rowCursorMiddle;               /* 0x100 */
    PointRow rowCursorBottom;               /* 0x110 */
    s32 plane[0xC0];                /* 0x120 */
    s32 animationStep;                       /* 0x420 */
    s32 fadeBase;                      /* 0x424 */
    s32 fadeSlotZero;                      /* 0x428 */
    s32 fadeSlotOne;                      /* 0x42C */
    s32 fadeSlotTwo;                      /* 0x430 */
    u8 unmodeled_434[0xC];
    PointRow panel;                 /* 0x440, panel.x/panel.y are the panel origin */
    SlotMenuPlane planes[13];       /* 0x450..0xE10 */
    SlotGroupPosition groupOrigin[3];          /* 0xE10, 0xE18, 0xE20 */
    u8 unmodeled_E28[0x8];
    f32 unk_E30;
    f32 unk_E34;
    f32 unk_E38;
    s32 barValueA;                  /* 0xE3C */
    s32 barTotalA;                  /* 0xE40 */
    s32 unk_E44;
    s32 unk_E48;
    s32 barValueB;                  /* 0xE4C */
    s32 barTotalB;                  /* 0xE50 */
    s32 unk_E54;
    s32 unk_E58;
} SlotMenuState;

extern u8 D_005C1240[];
#define gSlotMenu (*(SlotMenuState *) D_005C1240)
s32 slotQueryI(s32 visibleSlotIndex);
f32 globalFloatGet(void);
void njPlaneSetOffset(void *, f32, f32);

/* Animates the slot menu: the origin follows the global float, the three cursors and the fade levels move with
   the step counter (up while active, down otherwise), and the glow fade is derived from the step. */
void slotMenuAnimate(void) {
    SlotMenuState *menu;
    s32 slotMaximum;
    s32 nextAnimationStep;
    s32 fadeSpanUp;
    s32 fadeSpanDown;
    s32 stepDown;
    s32 cursorBaseX;
    s32 cursorY;
    f32 originX;
    f32 originY;

    /* kept: the three queries run in this order; slotMaximum itself is not read after the clamps */
    slotMaximum = 54;
    if (slotMaximum < slotQueryI(0)) {
        slotMaximum = slotQueryI(0);
    }
    if (slotMaximum < slotQueryI(1)) {
        slotMaximum = slotQueryI(1);
    }
    if (slotMaximum < slotQueryI(2)) {
        slotMaximum = slotQueryI(2);
    }

    originX = globalFloatGet() - 32.0f;
    menu = (SlotMenuState *) D_005C1240;
    originY = 321.0f;
    menu->origin.y = originY;
    menu->origin.x = originX;
    njPlaneSetOffset(menu->plane, originX, originY);

    if (menu->active != 0) {
        {
            s32 stepUp = menu->animationStep + 1;
            menu->animationStep = stepUp;
            if (stepUp >= 7) {
                menu->animationStep = 6;
            }
        }
        cursorBaseX = (s32) (menu->origin.x + 3.0f);
        menu->rowCursorTop.x = (f32) (cursorBaseX - 2 * (3 - menu->animationStep));
        cursorY = (s32) (menu->origin.y + 19.0f);
        menu->rowCursorTop.y = (f32) cursorY;
        if ((f32) cursorBaseX < menu->rowCursorTop.x) {
            menu->rowCursorTop.x = (f32) cursorBaseX;
        }
        fadeSpanUp = menu->animationStep * 42;
        menu->fadeSlotZero = fadeSpanUp;
        if (fadeSpanUp >= 129) {
            menu->fadeSlotZero = 128;
        }
        if (menu->fadeSlotZero < 0) {
            menu->fadeSlotZero = 0;
        }
        cursorBaseX = (s32) (menu->origin.x + 3.0f);
        menu->rowCursorMiddle.x = (f32) (cursorBaseX - 2 * (4 - menu->animationStep));
        cursorY = (s32) (menu->origin.y + 44.0f);
        menu->rowCursorMiddle.y = (f32) cursorY;
        if ((f32) cursorBaseX < menu->rowCursorMiddle.x) {
            menu->rowCursorMiddle.x = (f32) cursorBaseX;
        }
        menu->fadeSlotOne = fadeSpanUp - 42;
        if (fadeSpanUp - 42 >= 129) {
            menu->fadeSlotOne = 128;
        }
        if (menu->fadeSlotOne < 0) {
            menu->fadeSlotOne = 0;
        }
        cursorBaseX = (s32) (menu->origin.x + 3.0f);
        menu->rowCursorBottom.x = (f32) (cursorBaseX - 2 * (5 - menu->animationStep));
        cursorY = (s32) (menu->origin.y + 69.0f);
        menu->rowCursorBottom.y = (f32) cursorY;
        if ((f32) cursorBaseX < menu->rowCursorBottom.x) {
            menu->rowCursorBottom.x = (f32) cursorBaseX;
        }
        menu->fadeSlotTwo = fadeSpanUp - 84;
        if (fadeSpanUp - 84 >= 129) {
            menu->fadeSlotTwo = 128;
        }
    } else {
        nextAnimationStep = menu->animationStep - 1;
        if (nextAnimationStep < 0) {
            nextAnimationStep = 0;
        }
        cursorBaseX = (s32) (menu->origin.x + 3.0f);
        menu->animationStep = nextAnimationStep;
        stepDown = nextAnimationStep;
        menu->rowCursorTop.x = (f32) (cursorBaseX - 2 * (5 - stepDown));
        cursorY = (s32) (menu->origin.y + 19.0f);
        menu->rowCursorTop.y = (f32) cursorY;
        if ((f32) cursorBaseX < menu->rowCursorTop.x) {
            menu->rowCursorTop.x = (f32) cursorBaseX;
        }
        /* kept: this store is never read; removing it changes the emitted register choice */
        nextAnimationStep = 0;
        fadeSpanDown = stepDown * 42;
        menu->fadeSlotZero = fadeSpanDown - 84;
        if (fadeSpanDown - 84 >= 129) {
            menu->fadeSlotZero = 128;
        }
        if (menu->fadeSlotZero < 0) {
            menu->fadeSlotZero = 0;
        }
        cursorBaseX = (s32) (menu->origin.x + 3.0f);
        menu->rowCursorMiddle.x = (f32) (cursorBaseX - 2 * (4 - stepDown));
        cursorY = (s32) (menu->origin.y + 44.0f);
        menu->rowCursorMiddle.y = (f32) cursorY;
        if ((f32) cursorBaseX < menu->rowCursorMiddle.x) {
            menu->rowCursorMiddle.x = (f32) cursorBaseX;
        }
        menu->fadeSlotOne = fadeSpanDown - 42;
        if (fadeSpanDown - 42 >= 129) {
            menu->fadeSlotOne = 128;
        }
        if (menu->fadeSlotOne < 0) {
            menu->fadeSlotOne = 0;
        }
        cursorBaseX = (s32) (menu->origin.x + 3.0f);
        menu->rowCursorBottom.x = (f32) (cursorBaseX - 2 * (3 - stepDown));
        cursorY = (s32) (menu->origin.y + 69.0f);
        menu->rowCursorBottom.y = (f32) cursorY;
        if ((f32) cursorBaseX < menu->rowCursorBottom.x) {
            menu->rowCursorBottom.x = (f32) cursorBaseX;
        }
        menu->fadeSlotTwo = fadeSpanDown;
        if (fadeSpanDown >= 129) {
            menu->fadeSlotTwo = 128;
        }
    }

    if (menu->fadeSlotTwo < 0) {
        menu->fadeSlotTwo = 0;
    }
    {
        SlotMenuState *fadeMenu = (SlotMenuState *) D_005C1240;
        s32 fadeBaseValue = fadeMenu->animationStep * 25;
        fadeMenu->fadeBase = fadeBaseValue;
        if (fadeBaseValue >= 129) {
            fadeMenu->fadeBase = 128;
        }
        if (fadeMenu->fadeBase < 0) {
            fadeMenu->fadeBase = 0;
        }
    }
}

extern u8 D_005C14E0[192];
extern u8 D_005C15A0[1392];
/* Plane records 6..11 of the slot menu block (0xC0 bytes each); the code reaches them from D_005C1240. */
extern u8 D_005C1B10[1152];
s32 xglFontGetColorIndex();
void xglFontSetColorIndex(s32);
void njPlaneSetLevel(void *, f32);
void njPlaneDrawGlyph();
u8 *slotGetWordA(s32);
u8 *slotRecordFetch(s32);
void fontQueueColorState(s32);
void xglFontQueueFlaggedRow(s32, s32, s32);

/* Draws the three slot previews. Each one sets its plane level from the fade field, moves the plane to its
   cursor and queues a flagged font row when the slot record has its flag at +296. */
void slotPreviewsDraw(void) {
    u8 *firstPlane;
    SlotMenuState *menu;
    u8 *slotRowBlock;
    s32 savedColor;
    s32 flaggedRowX;
    s32 flaggedRowY;

    savedColor = xglFontGetColorIndex();
    xglFontSetColorIndex(0x00FFFF01);
    firstPlane = gSlotMenuPlanes;
    menu = (SlotMenuState *) (firstPlane - 0x120);
    njPlaneSetLevel(firstPlane, (f32) menu->fadeBase);
    njPlaneDrawGlyph(firstPlane, 21, 0);
    slotRowBlock = slotGetWordA(0);
    if (slotRowBlock != 0) {
        slotRowBlock = slotRecordFetch(0);
        if (*(s32 *) (slotRowBlock + 296) != 0) {
            u8 *slotPlane = gSlotMenuPlanes + 0xC0;
            njPlaneSetLevel(slotPlane, (f32) menu->fadeSlotZero);
            njPlaneSetOffset(slotPlane, menu->rowCursorTop.x, menu->rowCursorTop.y);
            njPlaneDrawGlyph(slotPlane, 26, 0);
            flaggedRowX = (((s32) menu->rowCursorTop.x) << 4) + 0x7038;
            flaggedRowY = (((s32) menu->rowCursorTop.y) << 4) + 0x7228;
            fontQueueColorState((s32) ((long long) menu->fadeSlotZero << 24 | 0x808080));
            xglFontQueueFlaggedRow(flaggedRowX & 0xFFF8, flaggedRowY & 0xFFF8, 128);
        }
    }
    slotRowBlock = slotGetWordA(1);
    if (slotRowBlock != 0) {
        slotRowBlock = slotRecordFetch(1);
        if (*(s32 *) (slotRowBlock + 296) != 0) {
            u8 *slotPlane = D_005C14E0;
            SlotMenuState *menuB = (SlotMenuState *) ((u8 *) slotPlane - 0x2A0);
            njPlaneSetLevel(slotPlane, (f32) menuB->fadeSlotOne);
            njPlaneSetOffset(slotPlane, menuB->rowCursorMiddle.x, menuB->rowCursorMiddle.y);
            njPlaneDrawGlyph(slotPlane, 26, 0);
            flaggedRowX = (((s32) menuB->rowCursorMiddle.x) << 4) + 0x7038;
            flaggedRowY = (((s32) menuB->rowCursorMiddle.y) << 4) + 0x7228;
            fontQueueColorState((s32) ((long long) menuB->fadeSlotOne << 24 | 0x808080));
            xglFontQueueFlaggedRow(flaggedRowX & 0xFFF8, flaggedRowY & 0xFFF8, 16);
        }
    }
    slotRowBlock = slotGetWordA(2);
    if (slotRowBlock != 0) {
        slotRowBlock = slotRecordFetch(2);
        if (*(s32 *) (slotRowBlock + 296) != 0) {
            u8 *slotPlane = D_005C15A0;
            SlotMenuState *menuC = (SlotMenuState *) ((u8 *) slotPlane - 0x360);
            njPlaneSetLevel(slotPlane, (f32) menuC->fadeSlotTwo);
            njPlaneSetOffset(slotPlane, menuC->rowCursorBottom.x, menuC->rowCursorBottom.y);
            njPlaneDrawGlyph(slotPlane, 26, 0);
            flaggedRowX = (((s32) menuC->rowCursorBottom.x) << 4) + 0x7038;
            flaggedRowY = (((s32) menuC->rowCursorBottom.y) << 4) + 0x7228;
            fontQueueColorState((s32) ((long long) menuC->fadeSlotTwo << 24 | 0x808080));
            xglFontQueueFlaggedRow(flaggedRowX & 0xFFF8, flaggedRowY & 0xFFF8, 32);
        }
    }
    xglFontSetColorIndex(savedColor);
}

void njPlaneSetOrigin(u8 *, f32, f32);
void njPlaneSetTint(u8 *, f32, f32, f32);

/* Resets the slot menu block: the groups go to the panel origin, the plane records are initialised (mode, origin
   or tint in the original order) and the two bar value/total pairs are cleared. */
void slotMenuGroupsReset(void) {
    SlotMenuState *menu = &gSlotMenu;
    f32 originX;
    f32 originY;
    f32 tintG;
    f32 zeroF;

    zeroF = 0.0f;
    menu->unk_E38 = zeroF;
    menu->unk_E34 = zeroF;
    menu->panel.x = gSlotLevelMinimum[0];
    menu->panel.y = gSlotLevelMinimum[1];
    menu->groupOrigin[0].x = gSlotLevelMinimum[0];
    menu->groupOrigin[0].y = gSlotLevelMinimum[1];
    menu->groupOrigin[1].x = gSlotLevelMinimum[0];
    menu->groupOrigin[1].y = gSlotLevelMinimum[1];
    menu->unk_E30 = zeroF;
    menu->groupOrigin[2].x = gSlotLevelMinimum[0];
    menu->groupOrigin[2].y = gSlotLevelMinimum[1];

    originX = 64.0f;
    njPlaneInit(menu->planes[0].unk_00);
    originY = 11.0f;
    njPlaneSetMode(menu->planes[0].unk_00, 2);
    njPlaneInit(menu->planes[1].unk_00);
    tintG = 137.0f;
    njPlaneSetMode(menu->planes[1].unk_00, 2);
    njPlaneInit(menu->planes[2].unk_00);
    njPlaneSetMode(menu->planes[2].unk_00, 16);
    njPlaneSetOrigin(menu->planes[2].unk_00, originX, originY);
    njPlaneInit(menu->planes[3].unk_00);
    njPlaneSetTint(menu->planes[3].unk_00, 128.0f, tintG, 249.0f);
    njPlaneInit(menu->planes[4].unk_00);
    njPlaneSetTint(menu->planes[4].unk_00, 100.0f, 104.0f, 161.0f);
    njPlaneInit(menu->planes[5].unk_00);
    njPlaneSetMode(menu->planes[5].unk_00, 2);
    njPlaneInit(menu->planes[6].unk_00);
    njPlaneSetMode(menu->planes[6].unk_00, 2);
    njPlaneInit(menu->planes[7].unk_00);
    njPlaneSetMode(menu->planes[7].unk_00, 2);
    njPlaneInit(menu->planes[8].unk_00);
    njPlaneSetMode(menu->planes[8].unk_00, 16);
    njPlaneSetOrigin(menu->planes[8].unk_00, originX, originY);
    njPlaneInit(menu->planes[9].unk_00);
    njPlaneSetTint(menu->planes[9].unk_00, 200.0f, 141.0f, 141.0f);
    njPlaneInit(menu->planes[10].unk_00);
    njPlaneSetTint(menu->planes[10].unk_00, tintG, 97.0f, 101.0f);
    njPlaneInit(menu->planes[11].unk_00);
    njPlaneSetMode(menu->planes[11].unk_00, 2);
    njPlaneInit(menu->planes[12].unk_00);
    njPlaneSetMode(menu->planes[12].unk_00, 2);

    menu->barTotalA = 0;
    menu->barValueA = 0;
    menu->unk_E48 = 0;
    menu->unk_E44 = 0;
    menu->barTotalB = 0;
    menu->barValueB = 0;
    menu->unk_E58 = 0;
    menu->unk_E54 = 0;
}

typedef struct SlotLevelEntry {
    f32 slotLevel;
    u8 unk_04[0x4];
} SlotLevelEntry;

extern SlotLevelEntry gSlotLevelTable[];

void entryStoreClamped(s32 slotNumber, f32 requestedLevel) {
    SlotLevelEntry *slotLevelEntry;
    f32 minimum;
    f32 valueF;

    valueF = requestedLevel;
    minimum = gSlotLevelMinimum[0];
    slotLevelEntry = &gSlotLevelTable[slotNumber];
    slotLevelEntry->slotLevel = valueF;
    if (valueF < minimum) {
        slotLevelEntry->slotLevel = minimum;
    }
}

extern u8 gSlotLabelPlane[192];
void njPlaneSetBounds(u8 *, s32, s32, s32, s32);

/* Places the label planes of both groups at their origins, then sets the two fill bars: a bar is
   width = value * 64 / total, clamped at zero, drawn at the panel origin. The bars are planes C and H. */
void slotMenuBarsUpdate(void) {
    u8 *slotPlaneBase = gSlotLabelPlane;
    u8 *barPlaneA = slotPlaneBase - 1920;
    SlotMenuState *menu = (SlotMenuState *) (slotPlaneBase - 3408);
    s32 barTotal;
    s32 barWidth;
    f32 barOriginX;

    njPlaneSetOffset(slotPlaneBase, menu->groupOrigin[0].x + 2.0f, menu->groupOrigin[0].y + 55.0f);
    njPlaneSetOffset(slotPlaneBase - 2304, menu->groupOrigin[1].x, menu->groupOrigin[1].y + 5.0f);
    njPlaneSetOffset(slotPlaneBase - 2112, menu->groupOrigin[1].x, menu->groupOrigin[1].y + 15.0f);
    njPlaneSetOffset(barPlaneA, menu->groupOrigin[1].x, menu->groupOrigin[1].y + 15.0f);
    njPlaneSetOffset(slotPlaneBase - 1728, menu->groupOrigin[1].x + 66.0f, menu->groupOrigin[1].y + 8.0f);
    njPlaneSetOffset(slotPlaneBase - 1536, menu->groupOrigin[1].x + 90.0f, menu->groupOrigin[1].y + 8.0f);
    njPlaneSetOffset(slotPlaneBase - 1344, menu->groupOrigin[1].x, menu->groupOrigin[1].y + 15.0f);
    njPlaneSetOffset(slotPlaneBase - 1152, menu->groupOrigin[2].x, menu->groupOrigin[2].y + 30.0f);
    njPlaneSetOffset(slotPlaneBase - 960, menu->groupOrigin[2].x, menu->groupOrigin[2].y + 40.0f);
    njPlaneSetOffset(slotPlaneBase - 768, menu->groupOrigin[2].x, menu->groupOrigin[2].y + 40.0f);
    njPlaneSetOffset(slotPlaneBase - 576, menu->groupOrigin[2].x + 66.0f, menu->groupOrigin[2].y + 33.0f);
    njPlaneSetOffset(slotPlaneBase - 384, menu->groupOrigin[2].x + 90.0f, menu->groupOrigin[2].y + 33.0f);
    njPlaneSetOffset(slotPlaneBase - 192, menu->groupOrigin[2].x, menu->groupOrigin[2].y + 40.0f);

    barTotal = menu->barTotalA;
    if (menu->unk_E48 == menu->unk_E44) {
        menu->barValueA = barTotal;
    }
    if (menu->unk_E58 == menu->unk_E54) {
        menu->barValueB = menu->barTotalB;
    }
    if (barTotal > 0) {
        barWidth = (menu->barValueA << 6) / barTotal;
        barOriginX = (f32) barWidth;
        if (barOriginX <= 0.0f) {
            barOriginX = 0.0f;
            barWidth = 0;
        }
        njPlaneSetOrigin(barPlaneA, barOriginX, 10.0f);
        njPlaneSetBounds(barPlaneA, 0, 0, barWidth, 10);
    }

    {
        SlotMenuState *menuB = &gSlotMenu;
        s32 barTotalB = menuB->barTotalB;
        if (barTotalB > 0) {
            u8 *barPlaneB;
            barWidth = (menuB->barValueB << 6) / barTotalB;
            barOriginX = (f32) barWidth;
            if (barOriginX <= 0.0f) {
                barOriginX = 0.0f;
                barWidth = 0;
            }
            barPlaneB = (u8 *) menuB + 2640;
            njPlaneSetOrigin(barPlaneB, barOriginX, 10.0f);
            njPlaneSetBounds(barPlaneB, 0, 0, barWidth, 10);
        }
    }
}

extern const s32 gSlotSparkOffsets[18];
unsigned int sineWaveValue32(void);

/* Draws the two sparkle rings: the eight x/y offsets in gSlotSparkOffsets place a plane each, mode 34, level taken from the
   sine wave, when the group's flag pair says it is shown. */
void slotSparkleDraw(void) {
    s32 sparkPlane[0x30];
    s32 i;
    s32 originX;
    s32 originY;
    SlotMenuState *menu = &gSlotMenu;

    if (menu->unk_E48 == menu->unk_E44) {
        originX = (s32) menu->groupOrigin[1].x;
        originY = (s32) (menu->groupOrigin[1].y + 15.0f);
        for (i = 0; i < 8; i++) {
            njPlaneInit(sparkPlane);
            njPlaneSetOffset(sparkPlane, (f32) (originX + gSlotSparkOffsets[i * 2]), (f32) (originY + gSlotSparkOffsets[i * 2 + 1]));
            njPlaneSetMode(sparkPlane, 34);
            njPlaneSetLevel(sparkPlane, (f32) (u8) (sineWaveValue32() >> 1));
            njPlaneDrawGlyph(sparkPlane, 24, 0);
        }
    }
    menu = &gSlotMenu;
    if (menu->unk_E58 == menu->unk_E54) {
        originX = (s32) menu->groupOrigin[2].x;
        originY = (s32) (menu->groupOrigin[2].y + 40.0f);
        for (i = 0; i < 8; i++) {
            njPlaneInit(sparkPlane);
            njPlaneSetOffset(sparkPlane, (f32) (originX + gSlotSparkOffsets[i * 2]), (f32) (originY + gSlotSparkOffsets[i * 2 + 1]));
            njPlaneSetMode(sparkPlane, 34);
            njPlaneSetLevel(sparkPlane, (f32) (u8) (sineWaveValue32() >> 1));
            njPlaneDrawGlyph(sparkPlane, 25, 0);
        }
    }
}

extern u8 D_005C1ED0[];

typedef unsigned short u16;

typedef long long s64;

s32 xglFontGetStateMask(void);
void fontQueueRectTwoColors(u16 *, s32, s32, s32);
void xglFontQueueCursorSprite(s32, s32, s32);
void seVoiceDrawShadowPair(s32, s32, s32, s32);
void njPlaneDrawDigitsRight(void *, s32, s32, s32);

/* Draws the slot menu's frame and sprites: the panel rectangle, the three groups' planes with their levels (each
   level clamped to 128, the bar planes to 32) and their cursor sprites, then the shadow pair and the sparkles. */
void slotMenuDraw(void) {
    SlotMenuState *menu = &gSlotMenu;
    u8 *slotPlaneBase = gSlotLabelPlane;
    u8 *planeJ = D_005C1ED0 + 192;
    u16 rect[4];
    s32 savedColor;
    s32 savedMask;
    s32 level;
    f32 levelF;

    savedColor = xglFontGetColorIndex();
    savedMask = xglFontGetStateMask();
    level = (s32) menu->unk_E30;
    if (level > 64) {
        level = 64;
    }
    xglFontSetColorIndex(0xFFFF01);
    rect[0] = (((s32) menu->panel.x) << 4) + 0x6FF8;
    rect[1] = (((s32) menu->panel.y) << 4) + 0x71F8;
    rect[2] = (((s32) menu->panel.x + 113) << 4) + 0x6FF8;
    rect[3] = (((s32) menu->panel.y + 55) << 4) + 0x71F8;
    fontQueueRectTwoColors(rect, 0, level << 24, 0x101);

    level = (s32) menu->unk_E38;
    if (level > 128) {
        level = 128;
    }
    levelF = (f32) level;
    njPlaneSetLevel(menu->planes[0].unk_00, levelF);
    njPlaneSetLevel(menu->planes[1].unk_00, levelF);
    njPlaneSetLevel(menu->planes[2].unk_00, levelF);
    njPlaneSetLevel(menu->planes[3].unk_00, levelF);
    njPlaneSetLevel(menu->planes[4].unk_00, levelF);
    if (level > 32) {
        level = 32;
    }
    njPlaneSetLevel(menu->planes[5].unk_00, (f32) level);
    njPlaneDrawGlyph(menu->planes[0].unk_00, 27, 0);
    njPlaneDrawGlyph(menu->planes[1].unk_00, 23, 0);
    njPlaneDrawGlyph(menu->planes[5].unk_00, 24, 0);
    njPlaneDrawGlyph(menu->planes[2].unk_00, 24, 0);
    njPlaneDrawDigitsRight(menu->planes[3].unk_00, menu->unk_E44, 1, 1);

    level = (s32) menu->unk_E38;
    if (level > 128) {
        level = 128;
    }
    fontQueueColorState((s32) ((s64) level << 24 | 0xA16864));
    rect[0] = (((s32) menu->groupOrigin[1].x) << 4) + 0x74F8;
    rect[1] = (((s32) menu->groupOrigin[1].y) << 4) + 0x7288;
    xglFontQueueCursorSprite(rect[0], rect[1], 17);
    njPlaneDrawDigitsRight(menu->planes[4].unk_00, menu->unk_E48, 1, 1);

    level = (s32) menu->unk_E34;
    if (level > 128) {
        level = 128;
    }
    levelF = (f32) level;
    njPlaneSetLevel(menu->planes[6].unk_00, levelF);
    njPlaneSetLevel(menu->planes[7].unk_00, levelF);
    njPlaneSetLevel(menu->planes[8].unk_00, levelF);
    njPlaneSetLevel(menu->planes[9].unk_00, levelF);
    njPlaneSetLevel(menu->planes[10].unk_00, levelF);
    if (level > 32) {
        level = 32;
    }
    njPlaneSetLevel(menu->planes[11].unk_00, (f32) level);
    njPlaneDrawGlyph(menu->planes[6].unk_00, 28, 0);
    njPlaneDrawGlyph(menu->planes[7].unk_00, 23, 0);
    njPlaneDrawGlyph(menu->planes[11].unk_00, 25, 0);
    njPlaneDrawGlyph(menu->planes[8].unk_00, 25, 0);
    njPlaneDrawDigitsRight(menu->planes[9].unk_00, menu->unk_E54, 1, 1);

    level = (s32) menu->unk_E38;
    if (level > 128) {
        level = 128;
    }
    fontQueueColorState((s32) ((s64) level << 24 | 0x656189));
    rect[0] = (((s32) menu->groupOrigin[2].x) << 4) + 0x74F8;
    rect[1] = (((s32) menu->groupOrigin[2].y) << 4) + 0x7418;
    xglFontQueueCursorSprite(rect[0], rect[1], 17);
    njPlaneDrawDigitsRight(menu->planes[10].unk_00, menu->unk_E58, 1, 1);

    seVoiceDrawShadowPair((s32) (menu->groupOrigin[0].x + 1.0f), (s32) (menu->panel.y + 55.0f), 112,
                          (s32) menu->unk_E30);
    njPlaneSetLevel(slotPlaneBase, menu->unk_E30);
    njPlaneDrawGlyph(planeJ, 19, 0);
    slotSparkleDraw();
    fontQueueColorState(savedMask);
    xglFontSetColorIndex(savedColor);
}

s32 slotPairActive();
s32 sineWaveValue16();

void wavePlaneDraw(void) {
    s32 wavePlane[0x30];
    s32 sineValue;

    if (slotPairActive() != 0) {
        njPlaneInit(&wavePlane[0]);
        njPlaneSetOffset(&wavePlane[0], gWavePlaneOffset[0], gWavePlaneOffset[1]);
        njPlaneSetMode(&wavePlane[0], 2);
        sineValue = sineWaveValue16();
        njPlaneSetLevel(&wavePlane[0], 0x80 - (sineValue * 2));
        njPlaneDrawGlyph(&wavePlane[0], 0x15, 0);
    }
}

s32 effectPoolModeSet(s32);
s32 effectPoolSetTails(s32);

void slotValueSetEnabled(s32 actorHandle, s32 level) {
    effectPoolSetTails(level);
    effectPoolModeSet(actorHandle);
}

extern SlotLevelEntry gSlotLevelTable[10];
