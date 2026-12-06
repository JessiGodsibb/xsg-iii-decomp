#include "common.h"
typedef float f32;
typedef int s32;
typedef unsigned char u8;

#include "main/njPlane.h"
#include "main/tu371.h"

typedef union NjRowTransform {
    f32 words[12];
    u64 pairs[6];
} NjRowTransform;

void njPlaneInit(NjPlane *plane);
void njPlaneSetOffset(NjPlane *plane, f32 x, f32 y);
void njPlaneSetOrigin(NjPlane *plane, f32 x, f32 y);
void njPlaneSetLevel(NjPlane *plane, f32 level);
void njPlaneTintVectorSetRgba(NjRowTransform *transform, s32 a, s32 b, s32 c, s32 d);
void xglFontQueueLineScaled(u64 start, u64 end, NjRowTransform *transform);
void njPlaneDrawBoxBlend(NjPlane *plane, s32 a, s32 b, s32 c);
s32 fontQueueColorState(s32 colour);
s32 sceneLinkLookupEntry(s32 index);
s32 xglFontDrawStringScaled(s32 startX, s32 startY, s8 *text, s32 scale);

/* Draws the two-panel header at (panelX, panelY): two plane slots, five pairs of transform rows and label text id 12. */
void drawTwoPanelHeader(s32 panelX, s32 panelY) {
    DrawPlaneSlot leftSlot;
    DrawPlaneSlot rightSlot;
    NjRowTransform transform;
    s32 rowY;
    s32 rowIndex;
    s32 textId;

    rowY = panelY + 15;
    njPlaneTintVectorSetRgba(&transform, 50, 55, 66, 128);

    njPlaneInit(&leftSlot.plane);
    njPlaneSetOffset(&leftSlot.plane, panelX, panelY);
    njPlaneSetOrigin(&leftSlot.plane, 131.0f, 120.0f);
    njPlaneSetTint(&leftSlot.plane, 29.0f, 30.0f, 34.0f);
    njPlaneSetLevel(&leftSlot.plane, 115.0f);

    njPlaneInit(&rightSlot.plane);
    njPlaneSetOffset(&rightSlot.plane, (panelX + 0x83), panelY);
    njPlaneSetOrigin(&rightSlot.plane, 201.0f, 120.0f);
    njPlaneSetTint(&rightSlot.plane, 29.0f, 30.0f, 34.0f);
    njPlaneSetLevel(&rightSlot.plane, 115.0f);

    njPlaneDrawBoxBlend(&leftSlot.plane, 0x11, 0x73312A29, 1);
    njPlaneDrawBoxBlend(&rightSlot.plane, 0x11, 0x73312A29, 1);

    for (rowIndex = 0; rowIndex < 5; rowIndex++) {
        transform.words[4] = (panelX + 2);
        transform.words[8] = (panelX + 0x81);
        transform.words[9] = transform.words[5] = rowY;
        rowY += 22;
        xglFontQueueLineScaled(transform.pairs[2], transform.pairs[4], &transform);
        transform.words[4] = (panelX + 0x85);
        transform.words[8] = (panelX + 0x14B);
        xglFontQueueLineScaled(transform.pairs[2], transform.pairs[4], &transform);
    }

    fontQueueColorState(0x80562E2D);
    textId = sceneLinkLookupEntry(12);
    xglFontDrawStringScaled((panelX * 0x10 + 0x7078) & 0xFFF8, (panelY * 0x10 + 0x7218) & 0xFFF8, textId, 13);
}

/* Draws the three-column panel at (panelX, panelY): three plane slots, six rows and three labels (text ids 11, 4, 7). */
void drawThreeColumnPanel(s32 panelX, s32 panelY) {
    DrawPlaneSlot firstColumn;
    DrawPlaneSlot secondColumn;
    DrawPlaneSlot thirdColumn;
    NjRowTransform transform;
    s32 rowY;
    s32 rowIndex;
    s32 textId;

    njPlaneTintVectorSetRgba(&transform, 50, 55, 66, 128);

    njPlaneInit(&firstColumn.plane);
    njPlaneSetOffset(&firstColumn.plane, panelX, panelY);
    njPlaneSetOrigin(&firstColumn.plane, 280.0f, 184.0f);
    njPlaneSetTint(&firstColumn.plane, 29.0f, 30.0f, 34.0f);
    njPlaneSetLevel(&firstColumn.plane, 115.0f);

    njPlaneInit(&secondColumn.plane);
    njPlaneSetOffset(&secondColumn.plane, (panelX + 280), panelY);
    njPlaneSetOrigin(&secondColumn.plane, 60.0f, 184.0f);
    njPlaneSetTint(&secondColumn.plane, 29.0f, 30.0f, 34.0f);
    njPlaneSetLevel(&secondColumn.plane, 115.0f);

    njPlaneInit(&thirdColumn.plane);
    njPlaneSetOffset(&thirdColumn.plane, (panelX + 340), panelY);
    njPlaneSetOrigin(&thirdColumn.plane, 60.0f, 184.0f);
    njPlaneSetTint(&thirdColumn.plane, 29.0f, 30.0f, 34.0f);
    njPlaneSetLevel(&thirdColumn.plane, 115.0f);

    njPlaneDrawBoxBlend(&firstColumn.plane, 0x11, 0x73312A29, 1);
    njPlaneDrawBoxBlend(&secondColumn.plane, 0x11, 0x73312A29, 1);
    njPlaneDrawBoxBlend(&thirdColumn.plane, 0x11, 0x73312A29, 1);

    for (rowIndex = 0; rowIndex < 6; rowIndex++) {
        transform.words[4] = (panelX + 2);
        transform.words[8] = (panelX + 278);
        rowY = panelY + 37 + rowIndex * 22;
        transform.words[9] = transform.words[5] = rowY;
        xglFontQueueLineScaled(transform.pairs[2], transform.pairs[4], &transform);
        transform.words[4] = (panelX + 282);
        transform.words[8] = (panelX + 338);
        xglFontQueueLineScaled(transform.pairs[2], transform.pairs[4], &transform);
        transform.words[4] = (panelX + 342);
        transform.words[8] = (panelX + 398);
        xglFontQueueLineScaled(transform.pairs[2], transform.pairs[4], &transform);
    }

    fontQueueColorState(0x80562E2D);
    textId = sceneLinkLookupEntry(11);
    xglFontDrawStringScaled((((panelX + 0x707) << 4) + 8) & 0xFFF8, ((panelY << 4) + 0x7218) & 0xFFFF, textId,
                            13);
    textId = sceneLinkLookupEntry(4);
    xglFontDrawStringScaled((((panelX + 0x82B) << 4) + 8) & 0xFFF8, ((panelY << 4) + 0x7218) & 0xFFFF, textId,
                            13);
    textId = sceneLinkLookupEntry(7);
    xglFontDrawStringScaled((((panelX + 0x859) << 4) + 8) & 0xFFF8, ((panelY << 4) + 0x7218) & 0xFFFF, textId,
                            13);
}

static s32 D_005E255C[6];

s32 dataTableGetWord(s32 tableWordPos) {
    return D_005E255C[tableWordPos];
}

s32 D_005E2574[4];

/* Returns 1 when the first word of D_005E2574 is 2, otherwise 0. */
s32 hudIsModeTwo(void) {
    s32 modeIndex;
    s32 isModeTwo;

    modeIndex = D_005E2574[0];
    isModeTwo = 0;
    switch (modeIndex) {
    case 2:
        isModeTwo = 1;
        break;
    case 3:
        isModeTwo = 0;
        break;
    case 1:
    default:
        isModeTwo = 0;
        break;
    }
    return isModeTwo;
}

extern u8 gNjPlaneRegistryStorage[];

/* One entry of the njState table: the index fields select a table slot whose value is copied to the out field. */
typedef struct NjSelectEntry {
    s32 firstActive;
    s32 secondActive;
    s32 counters[4];
    s32 picks[4];
    s32 candidateValues[4];
    s32 firstSelector;
    s32 secondSelector;
    s32 firstSelectedValue;
    s32 secondSelectedValue;
} NjSelectEntry;

/* The nj plane registry at gNjPlaneRegistryStorage. */
typedef struct NjPlaneRegistry {
    u8 unk_00000[0x11670];
    f32 offset_x;
    f32 offset_y;
    NjSelectEntry *currentSelectEntry;
    s32 currentFirstSelector;
    s32 currentSecondSelector;
} NjPlaneRegistry;

#define gNjPlaneRegistry (*(NjPlaneRegistry *) gNjPlaneRegistryStorage)

void njStateBindEntry(NjSelectEntry *selectEntry)
{
    gNjPlaneRegistry.currentFirstSelector = selectEntry->firstSelector;
    gNjPlaneRegistry.currentSelectEntry = selectEntry;
    gNjPlaneRegistry.currentSecondSelector = selectEntry->secondSelector;
    selectEntry->firstSelectedValue = selectEntry->candidateValues[selectEntry->firstSelector];
    selectEntry->secondSelectedValue = selectEntry->candidateValues[selectEntry->secondSelector];
}

static u8 D_005E2550[12];
void *memset(void *, s32, unsigned int);

void njStateClearTable(void) {
    memset(&D_005E2550, 0, 0x20);
}

void njPlaneSetCurrentOffset(f32 x, f32 y)
{
    gNjPlaneRegistry.offset_x = x;
    gNjPlaneRegistry.offset_y = y;
}

void njStateNoOp(void) {

}

typedef struct NjPlaneTextView {
    u8 unmodeled_00[0x100];
} NjPlaneTextView;

typedef struct NjPlaneEntry {
    s32 text;
    s32 pick;
    s32 value;
    s32 value2;
    s32 flag;
    s32 unmodeled_14;
} NjPlaneEntry;

typedef struct NjPlaneRegistryView {
    f32 headerX;
    f32 headerY;
    u8 unk_08[8];
    f32 originX;
    f32 originY;
    u8 unk_18[0x18];
    DrawPlaneSlot planeSlots[5];
    NjPlaneTextView text[2][0x80];
    NjPlaneEntry entries[0x80];
    u8 unk_10FF0[0x11670 - 0x10FF0];
    f32 offset_x;
    f32 offset_y;
    NjSelectEntry *currentSelectEntry;
    s32 currentFirstSelector;
    s32 currentSecondSelector;
    u8 unk_11684[0x11690 - 0x11684];
    s32 activeSelectCount;
    s32 selectedEntry;
} NjPlaneRegistryView;

#define gNjPlaneRegistryView (*(NjPlaneRegistryView *) gNjPlaneRegistryStorage)

void njStringSetTint(void *string, u64 color);
void njStringSetCounter(void *string, s32 value);
void njStringSetFlags(void *string, s32 flags);
void njStringSetPosition(void *string, f32 x, f32 y);
extern s32 gSelectRowY[];

/* Refreshes the select panel from the current select entry: the header and side planes, the text lines and the counters. */
void selectPanelRefresh(void) {
    NjSelectEntry *selectEntry;
    s32 firstSelector;
    s32 secondSelector;
    f32 sideOffsetX;
    f32 sideOffsetY;

    gNjPlaneRegistryView.activeSelectCount = 0;
    selectEntry = gNjPlaneRegistryView.currentSelectEntry;
    firstSelector = gNjPlaneRegistryView.currentFirstSelector;
    secondSelector = gNjPlaneRegistryView.currentSecondSelector;
    if (selectEntry->firstActive != 0) {
        gNjPlaneRegistryView.activeSelectCount = 1;
    }
    if (selectEntry->secondActive != 0) {
        gNjPlaneRegistryView.activeSelectCount = gNjPlaneRegistryView.activeSelectCount + 1;
    }
    if (gNjPlaneRegistryView.activeSelectCount < 0) {
        gNjPlaneRegistryView.activeSelectCount = 0;
    }

    gNjPlaneRegistryView.headerX = gNjPlaneRegistryView.offset_x;
    gNjPlaneRegistryView.headerY = gNjPlaneRegistryView.offset_y;
    gNjPlaneRegistryView.originX = 416.0f;
    gNjPlaneRegistryView.originY = 220.0f;
    njPlaneSetTint(&gNjPlaneRegistryView.planeSlots[0].plane, 29.0f, 30.0f, 34.0f);
    njPlaneSetLevel(&gNjPlaneRegistryView.planeSlots[0].plane, 115.0f);
    njPlaneSetOffset(&gNjPlaneRegistryView.planeSlots[0].plane, gNjPlaneRegistryView.headerX,
                     gNjPlaneRegistryView.headerY);
    njPlaneSetOrigin(&gNjPlaneRegistryView.planeSlots[0].plane, gNjPlaneRegistryView.originX, 118.0f);
    sideOffsetX = gNjPlaneRegistryView.headerX + 3.0f;
    sideOffsetY = gSelectRowY[gNjPlaneRegistryView.selectedEntry];
    njPlaneSetOrigin(&gNjPlaneRegistryView.planeSlots[4].plane, 410.0f, 22.0f);
    njPlaneSetOffset(&gNjPlaneRegistryView.planeSlots[4].plane, sideOffsetX, sideOffsetY);

    njStringSetPosition(&gNjPlaneRegistryView.text[0][0], gNjPlaneRegistryView.headerX + 16.0f,
                        gSelectRowY[0] - 22.0f);
    njStringSetTint(&gNjPlaneRegistryView.text[0][0], 0x80656565);
    njStringSetCounter(&gNjPlaneRegistryView.text[0][0],
                       gNjPlaneRegistryView.currentSelectEntry->firstActive);
    njStringSetPosition(&gNjPlaneRegistryView.text[0][1], gNjPlaneRegistryView.headerX + 16.0f,
                        gSelectRowY[1] - 22.0f);
    njStringSetTint(&gNjPlaneRegistryView.text[0][1], 0x80656565);
    njStringSetCounter(&gNjPlaneRegistryView.text[0][1],
                       gNjPlaneRegistryView.currentSelectEntry->secondActive);
    njStringSetPosition(&gNjPlaneRegistryView.text[0][2],
                        gNjPlaneRegistryView.headerX + gNjPlaneRegistryView.originX * 0.5f,
                        gSelectRowY[0]);
    njStringSetFlags(&gNjPlaneRegistryView.text[0][2], 0x88C);
    njStringSetTint(&gNjPlaneRegistryView.text[0][2], 0x80656565);
    njStringSetCounter(&gNjPlaneRegistryView.text[0][2],
                       gNjPlaneRegistryView.currentSelectEntry->counters[firstSelector]);
    gNjPlaneRegistryView.entries[0].pick =
        gNjPlaneRegistryView.currentSelectEntry->picks[firstSelector];
    njStringSetPosition(&gNjPlaneRegistryView.text[0][3],
                        gNjPlaneRegistryView.headerX + gNjPlaneRegistryView.originX * 0.5f,
                        gSelectRowY[1]);
    njStringSetFlags(&gNjPlaneRegistryView.text[0][3], 0x88C);
    njStringSetTint(&gNjPlaneRegistryView.text[0][3], 0x80656565);
    njStringSetCounter(&gNjPlaneRegistryView.text[0][3],
                       gNjPlaneRegistryView.currentSelectEntry->counters[secondSelector]);
    gNjPlaneRegistryView.entries[1].pick =
        gNjPlaneRegistryView.currentSelectEntry->picks[secondSelector];
}

s32 sineWaveValue16(void);
void njPlaneDrawRectTwoColors(NjPlane *plane);
void njStringDraw(void *p);
void fontDrawRotatedSpriteU143(unsigned short *pos, s32 mode, s32 w, s32 h);
extern s32 gSelectArrowRowY[];

/* Draws the wave panel: three row lines, the animated level and the two selector arrows of each active select. */
void wavePanelDraw(void) {
    NjRowTransform transform;
    unsigned short screenPos[2];
    s32 rowIndex;
    s32 waveValue;
    s32 textId;

    njPlaneDrawBoxBlend(&gNjPlaneRegistryView.planeSlots[0].plane, 0x11, 0x73312A29, 1);
    njPlaneTintVectorSetRgba(&transform, 50, 55, 66, 128);

    for (rowIndex = 1; rowIndex < 4; rowIndex++) {
        transform.words[4] = gNjPlaneRegistryView.planeSlots[0].plane.offset_x + 3.0f;
        transform.words[8] = gNjPlaneRegistryView.planeSlots[0].plane.offset_x +
                             gNjPlaneRegistryView.planeSlots[0].plane.origin_x - 3.0f;
        transform.words[5] = transform.words[9] = gNjPlaneRegistryView.headerY + 15.0f + rowIndex * 22.0f;
        xglFontQueueLineScaled(transform.pairs[2], transform.pairs[4], &transform);
    }

    waveValue = sineWaveValue16();
    njPlaneSetLevel(&gNjPlaneRegistryView.planeSlots[4].plane, (waveValue + 42));
    njPlaneDrawRectTwoColors(&gNjPlaneRegistryView.planeSlots[4].plane);

    fontQueueColorState(0x80562E2D);
    screenPos[0] = (s32) (gNjPlaneRegistryView.planeSlots[0].plane.offset_x + 8.0f) * 16 + 28664;
    screenPos[1] = (s32) (gNjPlaneRegistryView.planeSlots[0].plane.offset_y + 3.0f) * 16 + 29176;
    textId = sceneLinkLookupEntry(16);
    xglFontDrawStringScaled(screenPos[0], screenPos[1], textId, 13);
    waveValue = sineWaveValue16();
    /* kept: the void-typed call shape of the original */
    ((void (*)(s32 colour)) fontQueueColorState)((s32) ((long long) (waveValue + 42) << 24 | 0x00804848LL));

    if (gNjPlaneRegistryView.currentSelectEntry->firstActive != 0) {
        screenPos[1] = (unsigned short) gSelectRowY[0] * 16 + 29224;
        screenPos[0] = (s32) (gNjPlaneRegistryView.planeSlots[0].plane.offset_x + 100.0f) * 16 + 28664;
        if (gNjPlaneRegistryView.currentFirstSelector > 0) {
            fontDrawRotatedSpriteU143(&screenPos[0], 3, 256, 256);
        }
        screenPos[0] = (s32) (gNjPlaneRegistryView.planeSlots[0].plane.offset_x +
                        gNjPlaneRegistryView.planeSlots[0].plane.origin_x - 116.0f) *
                     16 +
                 28664;
        if (gNjPlaneRegistryView.currentFirstSelector < 3) {
            fontDrawRotatedSpriteU143(&screenPos[0], 1, 256, 256);
        }
    }

    if (gNjPlaneRegistryView.currentSelectEntry->secondActive != 0) {
        screenPos[1] = (unsigned short) gSelectArrowRowY[0] * 16 + 29224;
        screenPos[0] = (s32) (gNjPlaneRegistryView.planeSlots[0].plane.offset_x + 100.0f) * 16 + 28664;
        if (gNjPlaneRegistryView.currentSecondSelector > 0) {
            fontDrawRotatedSpriteU143(&screenPos[0], 3, 256, 256);
        }
        screenPos[0] = (s32) (gNjPlaneRegistryView.planeSlots[0].plane.offset_x +
                        gNjPlaneRegistryView.planeSlots[0].plane.origin_x - 116.0f) *
                     16 +
                 28664;
        if (gNjPlaneRegistryView.currentSecondSelector < 3) {
            fontDrawRotatedSpriteU143(&screenPos[0], 1, 256, 256);
        }
    }

    if (gNjPlaneRegistryView.currentSelectEntry->firstActive != 0) {
        njStringDraw(&gNjPlaneRegistryView.text[0][0]);
        njStringDraw(&gNjPlaneRegistryView.text[0][2]);
    }
    if (gNjPlaneRegistryView.currentSelectEntry->secondActive != 0) {
        njStringDraw(&gNjPlaneRegistryView.text[0][1]);
        njStringDraw(&gNjPlaneRegistryView.text[0][3]);
    }
}

s32 mrPackModeBActive[3];
EffectPoolRecord gEffectPool[8];
DrawPlaneBlock gHudPlaneBlock;

u8 gDrawFlagB[11];

s32 gSelectRowY[] = { 0xca };

s32 gSelectArrowRowY[] = { 0xf6 };

/* .bss, autobss: the uninitialized data of this file, in address order. */
u8 gDrawFlagA;
