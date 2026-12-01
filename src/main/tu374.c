#include "common.h"
typedef signed char s8;
typedef int s32;
typedef unsigned char u8;
typedef float f32;
typedef short s16;
typedef unsigned long long u64;
typedef unsigned int u32;
typedef unsigned short u16;
#include "main/njPlane.h"

/* The voice state block at D_005EF3E0. */
typedef struct SeVoiceState {
    f32 x;                              /* +0x00: -1.0f until set */
    f32 y;                              /* +0x04: -1.0f until set */
    u8 unk_08[0x10 - 0x08];
    u8 planeHostState[0x110 - 0x10];          /* +0x10: passed to planeHostInit, planeHostSetWordE0 and planeHostSetWordE4 */
    u8 voiceEntry[0x210 - 0x110];       /* +0x110: passed to njStringSetCounter and func_002D8358 */
    s32 unk_210;
    u8 *textSource;                     /* the text seVoiceLayoutText lays out */
    u8 *textNext;                       /* the text after the last voice mark */
    s32 unk_21C;
    s32 requestedX;                        /* -1 after init */
    s32 spawnOffsetX;
    s32 boxWidth;
    s32 spawnRow;
    s32 voiceFlags[2];             /* +0x230: the flag seVoiceEnable and seVoiceDisable set ([0]); seVoiceUpdate reads it as busy */
    u8 stringBuffer[0x800];
    s8 spawnPriority;
    u8 unk_A39[0xA40 - 0xA39];
} SeVoiceState;

extern SeVoiceState D_005EF3E0[];

#define gVoiceState (D_005EF3E0[0])

s32 seVoiceIsEnabled(void) {
    return gVoiceState.voiceFlags[0];
}

s32 planeHostInit();
s32 planeHostSetWordE4();
s32 planeHostSetWordE0();
void *memset(void *destination, int value, unsigned int count);

void seVoiceStateInit(void)
{
  SeVoiceState *voiceState = D_005EF3E0;
  u8 *planeHostState;

  planeHostState = voiceState->planeHostState;
  voiceState->x = -1.0f;
  voiceState->unk_210 = 0;
  voiceState->y = -1.0f;
  voiceState->requestedX = -1;
  voiceState->textSource = 0;
  voiceState->textNext = 0;
  voiceState->unk_21C = 0;
  voiceState->spawnRow = 0;
  voiceState->boxWidth = 0;
  voiceState->voiceFlags[1] = 0;
  voiceState->spawnPriority = 0;
  voiceState->voiceFlags[0] = 0;
  memset(voiceState->stringBuffer, 0, 0x800);
  planeHostInit(planeHostState);
  planeHostSetWordE0(planeHostState, 0x18);
  planeHostSetWordE4(planeHostState, 2);
}

s32 njStringLayoutCount();
s32 xglFontCopyTextUnit();
extern s32 seVoiceHeaderBytes[];

extern s32 seVoicePrefixBytes[];

typedef struct {
    u8 bytes[4];
} Block4Copy;

typedef struct {
    u8 bytes[3];
} Block3Copy;

s32 seVoiceLayoutText(u8 *textStart);

/* Mark bytes of a voice mark: stored at the same offset in the voice string buffer and in the layout line. */
#define SE_VOICE_MARK_BYTE(index, value) \
    (gVoiceState.stringBuffer[outLength + (index)] = layoutLine[layoutLength + (index)] = (value))

/* Lays out one voice text: copies its characters into the voice string buffer with the line breaks and the mark
 * control codes, stops at the first voice mark (A1FC, A2A5 or A2A3) and returns the widest line width. */
s32 seVoiceLayoutText(u8 *textStart) {
    u8 layoutLine[0x100];
    u8 headerBytes[4];
    u8 prefixBytes[3];
    u8 unitBuffer[16];
    s32 unitLength;
    s32 maxLineWidth;
    s32 layoutLength;
    s32 outLength;
    s32 lineWidth;
    u8 *nextText;
    u8 *cursor;

    *(Block4Copy *) headerBytes = *(Block4Copy *) seVoiceHeaderBytes;
    *(Block3Copy *) prefixBytes = *(Block3Copy *) seVoicePrefixBytes;
    maxLineWidth = 0;
    layoutLength = 5;
    outLength = 0;
    memset(layoutLine, 0, 0x80);
    cursor = textStart;
    memset(gVoiceState.stringBuffer, 0, 0x800);
    gVoiceState.textSource = cursor;
    gVoiceState.textNext = 0;
    gVoiceState.voiceFlags[1] = 0;
    gVoiceState.spawnRow = 0;
    layoutLine[0] = headerBytes[0];
    layoutLine[1] = headerBytes[1];
    layoutLine[2] = headerBytes[2];
    layoutLine[3] = prefixBytes[0];
    layoutLine[4] = prefixBytes[1];

    if (*cursor != 0) {
        do {
            xglFontCopyTextUnit(unitBuffer, cursor, &unitLength);
            if (unitLength == 2) {
                if (cursor[0] == 0xA1 && cursor[1] == 0xFC) {
                    layoutLine[layoutLength] = 0;
                    lineWidth = njStringLayoutCount(layoutLine, (s32) (gVoiceState.x + 15.0f),
                                                    (s32) gVoiceState.y);
                    gVoiceState.spawnOffsetX = lineWidth;
                    SE_VOICE_MARK_BYTE(0, 0x15);
                    SE_VOICE_MARK_BYTE(1, 2);
                    SE_VOICE_MARK_BYTE(2, 2);
                    SE_VOICE_MARK_BYTE(3, 0x14);
                    SE_VOICE_MARK_BYTE(4, 0x20);
                    SE_VOICE_MARK_BYTE(5, 0x15);
                    SE_VOICE_MARK_BYTE(6, 2);
                    SE_VOICE_MARK_BYTE(7, 2);
                    SE_VOICE_MARK_BYTE(8, 4);
                    SE_VOICE_MARK_BYTE(9, 0);
                    layoutLength += 10;
                    cursor += 2;
                    if (cursor[0] == 0xA) {
                        cursor += 1;
                    }
                    gVoiceState.voiceFlags[1] = 1;
                    nextText = cursor;
                    gVoiceState.textNext = nextText;
                    goto finish;
                } else if (cursor[0] == 0xA2 && cursor[1] == 0xA5) {
                    layoutLine[layoutLength] = 0;
                    lineWidth = njStringLayoutCount(layoutLine, (s32) (gVoiceState.x + 15.0f),
                                                    (s32) gVoiceState.y);
                    gVoiceState.spawnOffsetX = lineWidth;
                    SE_VOICE_MARK_BYTE(0, 0x15);
                    SE_VOICE_MARK_BYTE(1, 2);
                    SE_VOICE_MARK_BYTE(2, 2);
                    SE_VOICE_MARK_BYTE(3, 0x14);
                    SE_VOICE_MARK_BYTE(4, 0x20);
                    SE_VOICE_MARK_BYTE(5, 0x15);
                    SE_VOICE_MARK_BYTE(6, 2);
                    SE_VOICE_MARK_BYTE(7, 2);
                    SE_VOICE_MARK_BYTE(8, 4);
                    SE_VOICE_MARK_BYTE(9, 0);
                    layoutLength += 10;
                    cursor += 2;
                    if (cursor[0] == 0xA) {
                        cursor += 1;
                    }
                    gVoiceState.voiceFlags[1] = 3;
                    nextText = cursor;
                    gVoiceState.textNext = nextText;
                    goto finish;
                } else if (cursor[0] == 0xA2 && cursor[1] == 0xA3) {
                    layoutLine[layoutLength] = 0;
                    lineWidth = njStringLayoutCount(layoutLine, (s32) (gVoiceState.x + 15.0f),
                                                    (s32) gVoiceState.y);
                    gVoiceState.spawnOffsetX = lineWidth;
                    SE_VOICE_MARK_BYTE(0, 0x15);
                    SE_VOICE_MARK_BYTE(1, 2);
                    SE_VOICE_MARK_BYTE(2, 2);
                    SE_VOICE_MARK_BYTE(3, 0x14);
                    SE_VOICE_MARK_BYTE(4, 0x20);
                    SE_VOICE_MARK_BYTE(5, 0x15);
                    SE_VOICE_MARK_BYTE(6, 2);
                    SE_VOICE_MARK_BYTE(7, 2);
                    SE_VOICE_MARK_BYTE(8, 4);
                    SE_VOICE_MARK_BYTE(9, 0);
                    layoutLength += 10;
                    cursor += 2;
                    if (cursor[0] == 0xA) {
                        cursor += 1;
                    }
                    gVoiceState.voiceFlags[1] = 2;
                    nextText = cursor;
                    gVoiceState.textNext = nextText;
                    goto finish;
                } else {
                    gVoiceState.stringBuffer[outLength] = cursor[0];
                    gVoiceState.stringBuffer[outLength + 1] = cursor[1];
                    layoutLine[layoutLength] = cursor[0];
                    layoutLine[layoutLength + 1] = cursor[1];
                    outLength += 2;
                    layoutLength += 2;
                    cursor += 2;
                }
            } else {
                if (cursor[0] == 0x5C && cursor[1] == 0x6E) {
                    layoutLine[layoutLength] = 0;
                    lineWidth = njStringLayoutCount(layoutLine, (s32) (gVoiceState.x + 15.0f),
                                                    (s32) gVoiceState.y);
                    gVoiceState.stringBuffer[outLength] = 0x5C;
                    gVoiceState.stringBuffer[outLength + 1] = 0x6E;
                    outLength += 2;
                    if (maxLineWidth < lineWidth) {
                        maxLineWidth = lineWidth;
                    }
                    memset(layoutLine, 0, 0x100);
                    layoutLength = 5;
                    cursor += 2;
                    layoutLine[0] = headerBytes[0];
                    layoutLine[1] = headerBytes[1];
                    layoutLine[2] = headerBytes[2];
                    layoutLine[3] = prefixBytes[0];
                    layoutLine[4] = prefixBytes[1];
                    gVoiceState.spawnRow = gVoiceState.spawnRow + 1;
                } else {
                    gVoiceState.stringBuffer[outLength] = cursor[0];
                    layoutLine[layoutLength] = cursor[0];
                    outLength += 1;
                    layoutLength += 1;
                    cursor += 1;
                }
            }
        } while (*cursor != 0);
    }

finish:
    layoutLine[layoutLength] = 0;
    lineWidth = njStringLayoutCount(layoutLine, (s32) (gVoiceState.x + 15.0f), (s32) gVoiceState.y);
    gVoiceState.stringBuffer[outLength] = 0;
    gVoiceState.spawnRow = gVoiceState.spawnRow + 1;
    return (maxLineWidth < lineWidth) ? lineWidth : maxLineWidth;
}

void func_002D6978(u8 *text);
void func_002D6AA8(u8 *text, u64 color);
void njStringSetZoom(u8 *text, s32 zoomX, s32 zoomY);
void njStringSetFlags(u8 *text, s32 styleFlags);
void njStringSetPosition(u8 *text, f32 x, f32 y);

/* Starts a voice text at (x, y): stores the requested x and the placement, clamps a negative x to 0 for the box,
 * lays out the box strings and points the text source at textSource. */
void func_002C3590(s32 x, s32 y, u8 *textSource) {
    gVoiceState.requestedX = x;
    gVoiceState.y = (f32) y;
    if (x < 0) {
        x = 0;
    }
    gVoiceState.x = (f32) x;
    func_002D6978(gVoiceState.voiceEntry);
    func_002D6AA8(gVoiceState.voiceEntry, 0x80808080);
    njStringSetZoom(gVoiceState.voiceEntry, 15, 15);
    njStringSetFlags(gVoiceState.voiceEntry, 12);
    njStringSetPosition(gVoiceState.voiceEntry, gVoiceState.x + 15.0f, gVoiceState.y + 4.0f);
    gVoiceState.unk_210 = (s32) textSource;
    gVoiceState.textSource = textSource;
}

/* Advances the voice text when its mark was reached: with no text left the voice is disabled and the state
 * re-initialised; otherwise the text source moves to the text after the mark. */
void seVoiceAdvanceText(void) {
    s8 *cursor;

    if (gVoiceState.voiceFlags[1] == 0) {
        return;
    }
    /* kept: the signed byte cursor makes the zero test a signed load */
    cursor = (s8 *) gVoiceState.textNext;
    if (*cursor == 0) {
        seVoiceDisable();
        seVoiceStateInit();
        return;
    }
    switch (gVoiceState.voiceFlags[1]) {
    case 1:
        gVoiceState.textSource = (u8 *) cursor;
        gVoiceState.unk_21C = 0;
        break;
    case 2:
        gVoiceState.textSource = (u8 *) cursor;
        gVoiceState.unk_21C = 0;
        break;
    case 3:
        gVoiceState.textSource = (u8 *) cursor;
        gVoiceState.unk_21C = 0;
        break;
    default:
        gVoiceState.unk_21C = 0;
        gVoiceState.textSource = gVoiceState.textNext;
        break;
    }
}

void planeHostSetLevel(u8 *planeHost, f32 level);
void planeHostSetOffset(u8 *planeHost, f32 x, f32 y);
void planeHostSetWordFC(u8 *planeHost, s32 value);
s32 planeHostGetSecondaryValue(u8 *planeHost);
void seVoiceHeaderSetPlane(u8 *planeHost);
void seVoiceLayoutBox(void);

/* Lays out the voice box for the current text: centres it when x is negative, keeps it inside the 512 x 448 screen
 * band and updates the plane and string positions. */
void seVoiceLayoutBox(void) {
    s32 width;

    if (gVoiceState.textSource == 0) {
        return;
    }
    width = seVoiceLayoutText(gVoiceState.textSource);
    gVoiceState.boxWidth = width + 0x20;
    if (gVoiceState.requestedX < 0) {
        gVoiceState.x = (f32) (0x100 - gVoiceState.boxWidth / 2);
    }
    if (gVoiceState.x < 0.0f) {
        gVoiceState.x = 0.0f;
    } else if (gVoiceState.x + (f32) gVoiceState.boxWidth > 512.0f) {
        gVoiceState.x = (f32) (0x200 - gVoiceState.boxWidth);
    }
    planeHostSetLevel(gVoiceState.planeHostState, (f32) gVoiceState.boxWidth);
    planeHostSetOffset(gVoiceState.planeHostState, gVoiceState.x, gVoiceState.y);
    planeHostSetWordFC(gVoiceState.planeHostState, gVoiceState.spawnRow);
    /* kept: the flags word is read through the base pointer; the typed member form changes the load */
    {
        u8 *base = (u8 *) D_005EF3E0;
        if ((*(s32 *) (base + 0x128) & 0x80) != 0) {
        njStringSetPosition(gVoiceState.voiceEntry, 256.0f, gVoiceState.y + 4.0f);
    } else {
        njStringSetPosition(gVoiceState.voiceEntry, gVoiceState.x + 15.0f, gVoiceState.y + 4.0f);
        }
    }
    seVoiceHeaderSetPlane(gVoiceState.planeHostState);
    if (gVoiceState.y < 0.0f) {
        gVoiceState.y = 0.0f;
        planeHostSetOffset(gVoiceState.planeHostState, gVoiceState.x, gVoiceState.y);
        seVoiceHeaderSetPlane(gVoiceState.planeHostState);
        njStringSetPosition(gVoiceState.voiceEntry, gVoiceState.x + 15.0f, gVoiceState.y + 4.0f);
    } else if (gVoiceState.y + (f32) planeHostGetSecondaryValue(gVoiceState.planeHostState) > 448.0f) {
        gVoiceState.y = (f32) (0x1C0 - planeHostGetSecondaryValue(gVoiceState.planeHostState));
        planeHostSetOffset(gVoiceState.planeHostState, gVoiceState.x, gVoiceState.y);
        seVoiceHeaderSetPlane(gVoiceState.planeHostState);
        njStringSetPosition(gVoiceState.voiceEntry, gVoiceState.x + 15.0f, gVoiceState.y + 4.0f);
    }
    gVoiceState.unk_21C = (s32) gVoiceState.textSource;
    gVoiceState.spawnPriority = (gVoiceState.spawnPriority + 1) & 0x1F;
}

s32 seVoiceHeaderDraw(void *);
s32 njPlaneSpawnPair(s32, s32, s8);
s32 njStringSetCounter(void *, void *);
s32 func_002D8358(void *);

s32 seVoiceUpdate(void)
{
  SeVoiceState *voiceState;
  s32 voiceStatus;
  void *voiceEntry;

  voiceState = D_005EF3E0;
  voiceStatus = voiceState->voiceFlags[0];
  voiceEntry = voiceState->voiceEntry;
  if (voiceStatus != 0)
  {
    seVoiceLayoutBox();
    seVoiceHeaderDraw(voiceState->planeHostState);
    njStringSetCounter(voiceEntry, voiceState->stringBuffer);
    func_002D8358(voiceEntry);
    voiceStatus = voiceState->voiceFlags[1];
    if (voiceStatus != 0)
    {
      return njPlaneSpawnPair((voiceState->x + 20.0f) + voiceState->spawnOffsetX, (voiceState->y + 13.0f) + ((voiceState->spawnRow * 0x18) - 0x18), voiceState->spawnPriority);
    }
  }
  return voiceStatus;
}

void seVoiceEnable(void) {
    extern s32 seVoiceStartDefault();
    seVoiceStartDefault(4);
    gVoiceState.voiceFlags[0] = 1;
}

void seVoiceDisable(void) {
    extern void seVoiceStartDefault();
    seVoiceStartDefault(5);
    gVoiceState.voiceFlags[0] = 0;
}

void njPlaneInit();
void njPlaneSetOffset(NjPlane *, f32, f32);
void njPlaneSetOrigin(NjPlane *, f32, f32);
void njPlaneSetLevel(NjPlane *, f32);
void njPlaneSubmitGsRecords();

/* A plane record with the 0xC0-byte transform buffer around it: the plane is the first 0x80 bytes. */
typedef struct SeVoicePlane {
    NjPlane plane;
    unsigned char planeTail[0xC0 - 0x80];
} SeVoicePlane;

void seVoiceDrawShadowPair(s32 x, s32 y, s32 z, s32 level) {
    SeVoicePlane transformA;
    SeVoicePlane transformB;
    f32 levelF;

    njPlaneInit(&transformA.plane);
    levelF = level;
    njPlaneSetOffset(&transformA.plane, x, y - 2);
    njPlaneSetOrigin(&transformA.plane, z, 5.0f);
    njPlaneSetTint(&transformA.plane, 0.0f, 0.0f, 0.0f);
    njPlaneSetLevel(&transformA.plane, levelF);
    njPlaneInit(&transformB.plane);
    njPlaneSetOffset(&transformB.plane, x + 2, y);
    njPlaneSetOrigin(&transformB.plane, z - 4, 1.0f);
    njPlaneSetTint(&transformB.plane, 165.0f, 165.0f, 165.0f);
    njPlaneSetLevel(&transformB.plane, levelF);
    njPlaneSubmitGsRecords(&transformA.plane);
    njPlaneSubmitGsRecords(&transformB.plane);
}

typedef struct SeVoiceLabelDraw {
    s32 x; /* +0x00 */
    s32 y; /* +0x04 */
    s32 sizeX; /* +0x08 */
    s32 sizeY; /* +0x0C */
    u8 *text;  /* +0x10: looked up by scene link index */
    f32 r;     /* +0x14 */
    f32 g;     /* +0x18 */
    f32 b;     /* +0x1C */
    f32 alpha; /* +0x20 */
} SeVoiceLabelDraw;

typedef struct SeVoiceLabel {
    SeVoiceLabelDraw draw; /* +0x00 */
    s32 kind;              /* +0x24 */
} SeVoiceLabel;

u8 *sceneLinkLookupEntry(s32 index);
long long func_003098D0(f32 value);
s32 njPlaneDrawTextRecordCentred(void *spec);

/* Draws one voice label by kind: kinds 1 to 9 set the colour and the scene link text of a single line; kinds 10
 * and 11 draw a line with a shadow copy one step down-right; kinds 12 to 15 queue one of the four text strings. */
void seVoiceLabelDraw(SeVoiceLabel label) {
    SeVoiceLabelDraw shadow;
    u8 labelText[4][0x100];

    switch (label.kind) {
    case 0:
        break;
    case 1:
        label.draw.r = 174.0f;
        label.draw.g = 67.0f;
        label.draw.b = 80.0f;
        label.draw.text = sceneLinkLookupEntry(0x11);
        njPlaneDrawTextRecordCentred(&label.draw);
        break;
    case 2:
        label.draw.r = 196.0f;
        label.draw.g = 178.0f;
        label.draw.b = 89.0f;
        label.draw.text = sceneLinkLookupEntry(0x12);
        njPlaneDrawTextRecordCentred(&label.draw);
        break;
    case 3:
        label.draw.r = 90.0f;
        label.draw.g = 91.0f;
        label.draw.b = 172.0f;
        label.draw.text = sceneLinkLookupEntry(0x13);
        njPlaneDrawTextRecordCentred(&label.draw);
        break;
    case 4:
        label.draw.r = 148.0f;
        label.draw.g = 117.0f;
        label.draw.b = 167.0f;
        label.draw.text = sceneLinkLookupEntry(0x14);
        njPlaneDrawTextRecordCentred(&label.draw);
        break;
    case 5:
        label.draw.r = 90.0f;
        label.draw.g = 91.0f;
        label.draw.b = 172.0f;
        label.draw.text = sceneLinkLookupEntry(0x15);
        njPlaneDrawTextRecordCentred(&label.draw);
        break;
    case 6:
        label.draw.r = 148.0f;
        label.draw.g = 117.0f;
        label.draw.b = 167.0f;
        label.draw.text = sceneLinkLookupEntry(0x16);
        njPlaneDrawTextRecordCentred(&label.draw);
        break;
    case 7:
        label.draw.r = 196.0f;
        label.draw.g = 178.0f;
        label.draw.b = 89.0f;
        label.draw.text = sceneLinkLookupEntry(0x17);
        njPlaneDrawTextRecordCentred(&label.draw);
        break;
    case 8:
        label.draw.r = 174.0f;
        label.draw.g = 67.0f;
        label.draw.b = 80.0f;
        label.draw.text = sceneLinkLookupEntry(0x18);
        njPlaneDrawTextRecordCentred(&label.draw);
        break;
    case 9:
        label.draw.r = 52.0f;
        label.draw.g = 89.0f;
        label.draw.b = 84.0f;
        label.draw.text = sceneLinkLookupEntry(0x19);
        njPlaneDrawTextRecordCentred(&label.draw);
        break;
    case 10:
        label.draw.r = 255.0f;
        label.draw.g = 255.0f;
        label.draw.b = 255.0f;
        label.draw.text = sceneLinkLookupEntry(0x1A);
        shadow = label.draw;
        shadow.x = label.draw.x + 8;
        shadow.y = label.draw.y + 0x10;
        shadow.text = sceneLinkLookupEntry(0x1B);
        njPlaneDrawTextRecordCentred(&label.draw);
        njPlaneDrawTextRecordCentred(&shadow);
        break;
    case 11:
        label.draw.r = 255.0f;
        label.draw.g = 255.0f;
        label.draw.b = 100.0f;
        label.draw.text = sceneLinkLookupEntry(0x1A);
        shadow = label.draw;
        shadow.x = label.draw.x + 8;
        shadow.y = label.draw.y + 0x10;
        shadow.text = sceneLinkLookupEntry(0x1B);
        njPlaneDrawTextRecordCentred(&label.draw);
        njPlaneDrawTextRecordCentred(&shadow);
        break;
    case 12:
        func_002D6978(labelText[0]);
        njStringSetPosition(labelText[0], (f32) label.draw.x, (f32) label.draw.y);
        func_002D6AA8(labelText[0], ((unsigned long long) func_003098D0(label.draw.alpha) << 24) | 0x808080);
        njStringSetFlags(labelText[0], 0x88C);
        njStringSetCounter(labelText[0], sceneLinkLookupEntry(0x1c));
        func_002D8358(labelText[0]);
        break;
    case 13:
        func_002D6978(labelText[1]);
        njStringSetPosition(labelText[1], (f32) label.draw.x, (f32) label.draw.y);
        func_002D6AA8(labelText[1], ((unsigned long long) func_003098D0(label.draw.alpha) << 24) | 0x808080);
        njStringSetFlags(labelText[1], 0x88C);
        njStringSetCounter(labelText[1], sceneLinkLookupEntry(0x1d));
        func_002D8358(labelText[1]);
        break;
    case 14:
        func_002D6978(labelText[2]);
        njStringSetPosition(labelText[2], (f32) label.draw.x, (f32) label.draw.y);
        func_002D6AA8(labelText[2], ((unsigned long long) func_003098D0(label.draw.alpha) << 24) | 0x808080);
        njStringSetFlags(labelText[2], 0x88C);
        njStringSetCounter(labelText[2], sceneLinkLookupEntry(0x1e));
        func_002D8358(labelText[2]);
        break;
    case 15:
        func_002D6978(labelText[3]);
        njStringSetPosition(labelText[3], (f32) label.draw.x, (f32) label.draw.y);
        func_002D6AA8(labelText[3], ((unsigned long long) func_003098D0(label.draw.alpha) << 24) | 0x808080);
        njStringSetFlags(labelText[3], 0x88C);
        njStringSetCounter(labelText[3], sceneLinkLookupEntry(0x1f));
        func_002D8358(labelText[3]);
        break;
    }
}

void seVoiceSlotClear(void *voiceSlot) {
    memset(voiceSlot, 0, 0x40);
}

s32 XenoActorMulVector(s32, s32, void *, s32);

/* One voice slot (0x40 bytes each in seVoiceSlots): the actor, a transform buffer at +0x10 and the linked flag at +0x34. */
typedef struct SeVoiceSlot {
    s32 actor;                          /* +0x00 */
    u8 unk_04[0x10 - 0x04];
    u8 transformBuffer[0x34 - 0x10];             /* +0x10: passed to XenoActorMulVector */
    s32 linked;                         /* +0x34 */
    u8 unk_38[0x40 - 0x38];
} SeVoiceSlot;

void seVoiceSlotSetActor(SeVoiceSlot *voiceSlot, s32 actor) {
    voiceSlot->actor = actor;
    if ((actor != 0) && (voiceSlot->linked == 0)) {
        XenoActorMulVector(actor, 2, voiceSlot->transformBuffer, 1);
        voiceSlot->linked = 1;
    }
}

typedef struct SeVoiceSprite {
    s32 actor; /* +0x00 */
    u8 unmodeled_04[0x10 - 0x04];
    u8 point[0x18 - 0x10]; /* +0x10: passed to _CurRotTransPersClipScreen */
    f32 baseLevel;         /* +0x18 */
    f32 offsetLevel;       /* +0x1C */
    f32 fadeLevel;         /* +0x20 */
    f32 spreadLevel;       /* +0x24 */
    f32 phase;             /* +0x28 */
    s32 screenX;           /* +0x2C */
    s32 screenY;           /* +0x30 */
    s32 linked;            /* +0x34 */
} SeVoiceSprite;

extern f32 seVoiceSpriteFadeStep;
void *xglStudioGetActiveCamera(void);
void _CurMatrixSet(void *matrix);
void _CurSetViewScaleTrans(void *scale, void *translation);
s32 _CurRotTransPersClipScreen(s32 *screenOut, void *point);
void seVoiceSpriteUpdate(SeVoiceSprite *sprite);

/* Per-frame update of one voice sprite while it is linked: an empty sprite is unlinked; a linked one advances its
 * phase, fades out after frame 60, grows its spread after frame 6 and recomputes its screen position from the
 * active camera (the camera block offsets 0x470, 0x80 and 0x70 have no struct in include/). */
void seVoiceSpriteUpdate(SeVoiceSprite *sprite) {
    void *camera;
    s32 screen[2];
    f32 phase;

    if (sprite->actor == 0) {
        sprite->linked = 0;
    }
    if (sprite->linked != 0) {
        if (sprite->spreadLevel >= 128.0f) {
            sprite->spreadLevel = 128.0f;
        }
        phase = sprite->phase + 1.0f;
        sprite->phase = phase;
        if (phase <= 16.0f) {
            sprite->fadeLevel = 128.0f;
        } else if (60.0f < phase) {
            sprite->fadeLevel -= seVoiceSpriteFadeStep;
            if (sprite->fadeLevel < 0.0f) {
                sprite->fadeLevel = 0.0f;
                sprite->linked = 0;
            }
        }
        phase = sprite->phase;
        if (!(phase <= 6.0f)) {
            if (phase <= 14.0f) {
                sprite->offsetLevel += 4.0f;
                sprite->spreadLevel += 4.0f;
            } else {
                sprite->spreadLevel -= 4.0f;
                if (sprite->baseLevel < 0.0f) {
                    sprite->spreadLevel = 0.0f;
                }
            }
        }
        camera = xglStudioGetActiveCamera();
        _CurMatrixSet((u8 *) camera + 0x470);
        _CurSetViewScaleTrans((u8 *) camera + 0x80, (u8 *) camera + 0x70);
        if (_CurRotTransPersClipScreen(screen, sprite->point) == 0) {
            _CurRotTransPersClipScreen(screen, sprite->point);
            sprite->screenX = screen[0] / 16 - 0x700;
            sprite->screenY = screen[1] / 16 - 0x720;
            if ((f32) sprite->screenX < 60.0f) {
                sprite->screenX = 0x3C;
            } else if (452.0f < (f32) sprite->screenX) {
                sprite->screenX = 0x1C4;
            }
            if ((f32) sprite->screenY < 130.0f) {
                sprite->screenY = 0x82;
            } else if (318.0f < (f32) sprite->screenY) {
                sprite->screenY = 0x13E;
            }
        } else {
            sprite->screenX = 0x3C;
            sprite->screenY = 0xE0;
        }
    }
}

typedef struct SeVoiceColor {
    f32 r;
    f32 g;
    f32 b;
    f32 alpha;
} SeVoiceColor;

typedef struct SeVoiceLabelDrawView {
    s32 x;              /* +0x00 */
    s32 y;              /* +0x04 */
    s32 sizeX;          /* +0x08 */
    s32 sizeY;          /* +0x0C */
    u8 *text;           /* +0x10: looked up by scene link index */
    SeVoiceColor color; /* +0x14 */
} SeVoiceLabelDrawView;

typedef enum SeVoiceLabelKind {
    SE_VOICE_LABEL_NONE = 0,
    SE_VOICE_LABEL_WHITE = 10, /* r = g = b = 255 */
    SE_VOICE_LABEL_YELLOW = 11 /* r = g = 255, b = 100 */
} SeVoiceLabelKind;

/* The label of the marker loop: its colour is four separate floats. Kept apart from SeVoiceLabel: the label type
 * of that loop changes the emitted code (checked). */
typedef struct SeVoiceLabelView {
    SeVoiceLabelDrawView draw; /* +0x00 */
    SeVoiceLabelKind kind;        /* +0x24 */
} SeVoiceLabelView;

s32 xglFontFreeBuffer();
void seVoiceSpriteDraw(SeVoiceSprite *sprite);

/* Draws the marker of one voice sprite while it is linked: a white centre label that grows while the phase is 6 or
 * less, and eight yellow labels on a ring of offsets around it; labels 1 to 8 take their kind from the loop. */
void seVoiceSpriteDraw(SeVoiceSprite *sprite) {
    SeVoiceLabelView labels[9];
    s32 halfGrow;
    s32 growPixels;
    s32 i;

    if (sprite->linked == 0) {
        return;
    }
    xglFontFreeBuffer();
    for (i = 0; i < 9; i++) {
        labels[i].draw.x = sprite->screenX;
        labels[i].draw.y = sprite->screenY;
        labels[i].draw.color.alpha = sprite->spreadLevel;
        labels[i].draw.sizeX = 0x20;
        labels[i].draw.sizeY = 0x18;
        labels[i].kind = SE_VOICE_LABEL_YELLOW;
    }
    if (sprite->phase <= 6.0f) {
        growPixels = (s32) ((6.0f - sprite->phase) * 8.0f);
        labels[0].draw.sizeY = growPixels + 0x12;
        halfGrow = growPixels / 2;
        labels[0].draw.x = sprite->screenX - halfGrow;
        labels[0].draw.y = sprite->screenY - halfGrow;
    } else {
        labels[0].draw.sizeY = 0x12;
    }
    if (sprite->linked == 0) {
        return;
    }
    labels[0].draw.sizeX = 0;
    labels[0].kind = SE_VOICE_LABEL_WHITE;
    labels[0].draw.color.alpha = sprite->fadeLevel;
    seVoiceLabelDraw(*(SeVoiceLabel *) &labels[0]);
    labels[1].draw.x = sprite->screenX - 5;
    labels[1].draw.y = sprite->screenY - 3;
    seVoiceLabelDraw(*(SeVoiceLabel *) &labels[1]);
    labels[2].draw.x = sprite->screenX - 3;
    labels[2].draw.y = sprite->screenY - 5;
    seVoiceLabelDraw(*(SeVoiceLabel *) &labels[2]);
    labels[3].draw.x = sprite->screenX - 1;
    labels[3].draw.y = sprite->screenY - 3;
    seVoiceLabelDraw(*(SeVoiceLabel *) &labels[3]);
    labels[4].draw.x = sprite->screenX - 3;
    labels[4].draw.y = sprite->screenY - 1;
    seVoiceLabelDraw(*(SeVoiceLabel *) &labels[4]);
    labels[5].draw.x = sprite->screenX - 4;
    labels[5].draw.y = sprite->screenY - 4;
    seVoiceLabelDraw(*(SeVoiceLabel *) &labels[5]);
    labels[6].draw.x = sprite->screenX - 2;
    labels[6].draw.y = sprite->screenY - 4;
    seVoiceLabelDraw(*(SeVoiceLabel *) &labels[6]);
    labels[7].draw.x = sprite->screenX - 2;
    labels[7].draw.y = sprite->screenY - 2;
    seVoiceLabelDraw(*(SeVoiceLabel *) &labels[7]);
    labels[8].draw.x = sprite->screenX - 4;
    labels[8].draw.y = sprite->screenY - 2;
    seVoiceLabelDraw(*(SeVoiceLabel *) &labels[8]);
}

void seVoiceSlotClear(void *voiceSlot);
static SeVoiceSlot seVoiceSlots[5];

void seVoiceSlotsClear(void)
{
  s32 voiceSlotIndex;
  u8 *nextVoiceSlot;
  u8 *voiceSlot;
  nextVoiceSlot = seVoiceSlots;
  voiceSlot = seVoiceSlots;
  for (voiceSlotIndex = 0; voiceSlotIndex < 5; voiceSlotIndex++)
  {
    seVoiceSlotClear(voiceSlot);
    nextVoiceSlot += 0x40;
    voiceSlot = nextVoiceSlot;
  }

}

/* Binds actor to the first free voice slot, unless a slot already holds that actor. */
void seVoiceSlotBind(s32 actor) {
    s32 slotIndex;
    s32 alreadyBound;

    alreadyBound = 0;
    for (slotIndex = 0; slotIndex < 5; slotIndex++) {
        if (seVoiceSlots[slotIndex].linked != 0 && seVoiceSlots[slotIndex].actor == actor) {
            alreadyBound = 1;
        }
    }
    if (alreadyBound == 0) {
        /* kept: the goto scan is the matched form of the free slot search */
        slotIndex = 0;
    scanSlot:
        if (slotIndex >= 5) {
            return;
        }
        if (seVoiceSlots[slotIndex].linked == 0) {
            seVoiceSlotSetActor(&seVoiceSlots[slotIndex], actor);
        } else {
            slotIndex++;
            goto scanSlot;
        }
    }
}

void seVoiceSlotsReset(void)
{
  s32 voiceSlotIndex;
  u8 *nextVoiceSlot;
  u8 *voiceSlot;
  nextVoiceSlot = seVoiceSlots;
  voiceSlot = seVoiceSlots;
  for (voiceSlotIndex = 0; voiceSlotIndex < 5; voiceSlotIndex++)
  {
    seVoiceSlotClear(voiceSlot);
    nextVoiceSlot += 0x40;
    voiceSlot = nextVoiceSlot;
  }

}

void seVoiceSlotsRefresh(void)
{
  s32 voiceSlotIndex;
  u8 *nextVoiceSlot;
  u8 *voiceSlot;
  nextVoiceSlot = seVoiceSlots;
  voiceSlot = seVoiceSlots;
  for (voiceSlotIndex = 0; voiceSlotIndex < 5; voiceSlotIndex++)
  {
    seVoiceSpriteUpdate(voiceSlot);
    nextVoiceSlot += 0x40;
    voiceSlot = nextVoiceSlot;
  }

}

void seVoiceSlotsRelease(void)
{
  s32 voiceSlotIndex;
  u8 *nextVoiceSlot;
  u8 *voiceSlot;
  nextVoiceSlot = seVoiceSlots;
  voiceSlot = seVoiceSlots;
  for (voiceSlotIndex = 0; voiceSlotIndex < 5; voiceSlotIndex++)
  {
    seVoiceSpriteDraw(voiceSlot);
    nextVoiceSlot += 0x40;
    voiceSlot = nextVoiceSlot;
  }

}

typedef struct SeVoiceCursor {
    f32 x;                              /* +0x00 */
    f32 y;                              /* +0x04 */
    u8 unk_08[0x80 - 0x08];
    u8 subBlock[0x460 - 0x80];          /* +0x80: passed to seVoiceEntryInit */
    s32 pageTimer;                      /* +0x460: frames on the current page */
    s32 page;                           /* +0x464: page shown by seVoiceCursorDrawStatusPanel */
    s32 alpha;                          /* +0x468 */
    s32 cursorEnabled;                  /* +0x46C */
} SeVoiceCursor;

extern SeVoiceCursor seVoiceCursor[];

void seVoiceCursorSetEnable(s32 enableCursor)
{
  SeVoiceCursor *cursor = seVoiceCursor;
  s32 cursorEnable;
  cursorEnable = enableCursor;
  cursor->page = 0;
  cursor->pageTimer = 0;
  cursor->cursorEnabled = cursorEnable;
}

extern f32 seVoiceCursorStartPos[];

/* The voice entry: its position, five planes from +0x10 and the id halfword, five-byte name and priority byte at
 * +0x3D0 to +0x3D7. */
typedef struct SeVoiceEntry {
    f32 x; /* +0x00 */
    f32 y; /* +0x04 */
    u8 unk_08[0x10 - 0x08];
    SeVoicePlane planes[5]; /* +0x10 */
    s16 id;                 /* +0x3D0 */
    u8 name[0x3D7 - 0x3D2]; /* +0x3D2 */
    s8 priority;            /* +0x3D7 */
    u8 unk_3D8[0x3E0 - 0x3D8];
} SeVoiceEntry;

s32 seVoiceEntryInit(SeVoiceEntry *entry);

s32 seVoiceCursorReset(void)
{
  SeVoiceCursor *cursor = seVoiceCursor;
  f32 posX;
  f32 posY;
  posX = seVoiceCursorStartPos[0];
  posY = seVoiceCursorStartPos[1];
  cursor->x = posX;
  cursor->alpha = 0;
  cursor->cursorEnabled = 0;
  cursor->y = posY;
  return seVoiceEntryInit(cursor->subBlock);
}

typedef struct SeVoiceOrigin {
    f32 x;
    f32 y;
    long long align[0];
} SeVoiceOrigin;

typedef struct SeVoicePoint {
    f32 x;
    f32 y;
} SeVoicePoint;

void seVoicePointCopy(SeVoicePoint *dst, SeVoicePoint pos);

static inline void seVoiceCursorSetAlpha(SeVoiceCursor *cursor, s32 alpha) {
    cursor->alpha = alpha;
    if (alpha > 0x80) {
        cursor->alpha = 0x80;
    }
    if (cursor->alpha < 0) {
        cursor->alpha = 0;
    }
}

/* Per-frame update of the voice cursor: its alpha moves 16 toward on or off, then its entry is moved to the cursor
 * position offset by layout points 60 and 61 and gets the alpha as its id. */
void seVoiceCursorUpdate(void) {
    SeVoiceCursor *cursor;
    s32 alpha;
    SeVoiceOrigin entryPosArg;
    SeVoiceOrigin entryPos;
    extern void seVoiceEntrySetId();

    cursor = seVoiceCursor;
    if (cursor->cursorEnabled != 0) {
        seVoiceCursorSetAlpha(cursor, cursor->alpha + 0x10);
    } else {
        seVoiceCursorSetAlpha(cursor, cursor->alpha - 0x10);
    }
    alpha = seVoiceCursor->alpha;
    entryPos.x = seVoiceCursor->x + seVoiceCursorStartPos[60];
    entryPos.y = seVoiceCursor->y + seVoiceCursorStartPos[61];
    entryPosArg = entryPos;
    seVoiceEntrySetId(&seVoiceCursor->subBlock, alpha);
    /* kept: the cast passes the origin to seVoicePointCopy as a SeVoiceOrigin argument (matched call form) */
    ((void (*)(void *, SeVoiceOrigin)) seVoicePointCopy)(&seVoiceCursor->subBlock, entryPosArg);
}

/* The status record the voice cursor screen reads (gFallbackSlotRecord): its title, the character id, three
 * current/maximum gauges, the bitmask of the pages to cycle through and the name passed to the cursor entry. */
typedef struct SeVoiceStatusRecord {
    u8 unk_000[0x8];
    u8 *title;                          /* +0x008 */
    u8 unk_00C[0x124 - 0x00C];
    s32 characterId;                    /* +0x124 */
    s32 gaugeA;                         /* +0x128 */
    s32 gaugeAMax;                      /* +0x12C */
    s32 gaugeB;                         /* +0x130 */
    s32 gaugeBMax;                      /* +0x134 */
    s32 gaugeC;                         /* +0x138 */
    s32 gaugeCMax;                      /* +0x13C */
    u8 unk_140[0xCC8 - 0x140];
    s32 pageMask;                       /* +0xCC8: bit n shows page n; -2 shows the single default page */
    u8 unk_CCC[0xCE2 - 0xCCC];
    u8 name[0xE];                       /* +0xCE2 */
} SeVoiceStatusRecord;

extern SeVoiceStatusRecord gFallbackSlotRecord;

/* The character entry func_00A84758 returns: a counter, two values and three item slots. The record is
 * only halfword aligned, so its leading word is read unaligned. */
typedef unsigned int UnalignedU32 __attribute__((aligned(1)));

typedef struct SeVoiceCharacterStats {
    UnalignedU32 counter;               /* +0x00 */
    s16 valueA;                         /* +0x04 */
    s16 valueB;                         /* +0x06 */
    u8 unk_08[0xB - 0x8];
    u8 itemIndex[3];                    /* +0x0B: 1-based */
    u8 itemVariant[3];                  /* +0x0E */
} SeVoiceCharacterStats;

/* The character info func_00A841D0 returns: the mode in the low two bits of flags, a marker in bit 4. */
typedef struct SeVoiceCharacterInfo {
    u8 unk_00[0x1A];
    u16 flags;                          /* +0x1A */
} SeVoiceCharacterInfo;

void fontQueueRectTwoColors(s16 *frame, s32 colorTop, s32 colorBottom, s32 mode);
void fontQueueColorState(s32 color);
void xglFontDrawStringScaled(s32 x, s32 y, u8 *text, s32 size);
void xglFontQueueCursorSprite(s32 x, s32 y, s32 size);
void xglFontDrawDigits(s32 x, s32 y, s32 value, s32 size);
void xglFontDrawUnsignedNumber(s32 x, s32 y, u32 value, s32 size);
void xglFontSetDigitStep(s32 step);
s32 xglFontGetColorIndex(void);
s32 xglFontGetStateMask(void);
void xglFontSetColorIndex(s32 colorIndex);
s32 func_002D6BA0(u8 *text);
void njStringSetAlpha(u8 *text, s32 alpha);
void njPlaneSetMode(NjPlane *plane, s32 mode);
void *func_00A84758(s32 characterId);
s16 *func_00A847F0(s32 characterId);
void *func_00A841D0(s32 characterId);
u8 *func_00A85028(s32 messageIndex);
u8 *func_00A85070(s32 group, s32 index, s32 variant);
u8 *commandStatByKind(s32 itemIndex, s32 variant);

struct SeVoiceEntry;
void seVoiceEntrySetName(struct SeVoiceEntry *voiceEntry, u8 *nameBytes);

void seVoiceEntryDraw(SeVoiceEntry *entry);

/* Layout point n of seVoiceCursorStartPos, relative to the cursor. */
#define SE_VOICE_LAYOUT_X(point) (seVoiceCursor->x + seVoiceCursorStartPos[(point) * 2])
#define SE_VOICE_LAYOUT_Y(point) (seVoiceCursor->y + seVoiceCursorStartPos[(point) * 2 + 1])
/* A screen pixel as a GS primitive coordinate (12.4 fixed point, centred and snapped). */
#define SE_VOICE_GS_X(x) ((((x) * 16) + 0x6FF8) & 0xFFF8)
#define SE_VOICE_GS_Y(y) ((((y) * 16) + 0x71F8) & 0xFFF8)

/* A screen pixel as an unsnapped GS primitive coordinate (12.4 fixed point, centred). */
static __inline__ s32 seVoiceGsX(s32 x)
{
    return x * 16 + 0x6FF8;
}

static __inline__ s32 seVoiceGsY(s32 y)
{
    return y * 16 + 0x71F8;
}

/* Text and digit positions: layout point converted to a snapped GS coordinate; the offsets are added after the
 * float position is truncated to a pixel (the _SHIFTED forms add a float shift before it). */
#define SE_VOICE_TEXT_X(point) SE_VOICE_GS_X((s32) SE_VOICE_LAYOUT_X(point))
#define SE_VOICE_TEXT_Y(point) SE_VOICE_GS_Y((s32) SE_VOICE_LAYOUT_Y(point))
#define SE_VOICE_TEXT_Y_BELOW(point, pixels) SE_VOICE_GS_Y((s32) SE_VOICE_LAYOUT_Y(point) + (pixels))
#define SE_VOICE_TEXT_X_SHIFTED(point, shift) SE_VOICE_GS_X((s32) (SE_VOICE_LAYOUT_X(point) + (shift)))
#define SE_VOICE_TEXT_X_SHIFTED_INT(point, pixels) SE_VOICE_GS_X((s32) SE_VOICE_LAYOUT_X(point) + (pixels))
#define SE_VOICE_COLOR(rgb) (((u64) seVoiceCursor->alpha << 24) | (rgb))

/* Draws the character status panel of the voice cursor from gFallbackSlotRecord: shaded halves, title, kind, the
 * gauges, the cycling page name, up to three item slots and the four arrow planes; compact drops the third row. */
void seVoiceCursorDrawStatusPanel(s8 compact)
{
    s16 frame[4];
    u8 *pageNames[16];
    u8 valueText[0x100];
    u8 labelText[0x100];
    SeVoicePlane arrows[4];
    SeVoiceCharacterStats *characterStats;
    s16 *characterKindWord;
    SeVoiceCharacterInfo *characterInfo;
    s32 savedColorIndex;
    s32 savedStateMask;
    u8 *modeIcon;
    u8 *markerIcon;
    u8 *kindName;
    u8 *itemName;
    s32 lineOffset;
    s32 loopIndex;
    s32 pageMask;
    s32 pageCount;
    s32 alpha;

    modeIcon = 0;
    markerIcon = 0;
    savedColorIndex = xglFontGetColorIndex();
    savedStateMask = xglFontGetStateMask();
    memset(pageNames, 0, sizeof(pageNames));
    lineOffset = 24;
    if (compact != 0) {
        lineOffset = 0;
    }
    kindName = 0;
    func_002D6978(valueText);
    njStringSetZoom(valueText, 15, 15);
    njStringSetAlpha(valueText, seVoiceCursor->alpha);
    njStringSetFlags(valueText, 0x80C);
    func_002D6978(labelText);
    njStringSetZoom(labelText, 15, 15);
    njStringSetAlpha(labelText, seVoiceCursor->alpha);
    njStringSetFlags(labelText, 0x80C);
    for (loopIndex = 0; loopIndex < 4; loopIndex++) {
        njPlaneInit(&arrows[loopIndex].plane);
        njPlaneSetLevel(&arrows[loopIndex].plane, seVoiceCursor->alpha);
        njPlaneSetMode(&arrows[loopIndex].plane, 2);
    }

    characterStats = func_00A84758(gFallbackSlotRecord.characterId);
    characterKindWord = func_00A847F0(gFallbackSlotRecord.characterId);
    characterInfo = func_00A841D0(gFallbackSlotRecord.characterId);
    if (characterInfo != 0) {
        if ((characterInfo->flags & 3) == 0) {
            modeIcon = func_00A85028(0x42);
        } else if ((characterInfo->flags & 3) == 2) {
            modeIcon = func_00A85028(0x43);
        } else if ((characterInfo->flags & 3) == 1) {
            modeIcon = func_00A85028(0x44);
        } else {
            modeIcon = 0;
        }
        if (characterInfo->flags & 0x10) {
            markerIcon = func_00A85028(0x66);
        } else {
            markerIcon = 0;
        }

        pageMask = gFallbackSlotRecord.pageMask;
        pageCount = 0;
        if (pageMask == -2) {
            pageNames[0] = func_00A85028(0x67);
        } else {
            for (loopIndex = 1; loopIndex < 16; loopIndex++) {
                if ((pageMask >> loopIndex) & 1) {
                    pageNames[pageCount++] = func_00A85070(0, loopIndex, 0);
                }
            }
        }

        seVoiceCursor->pageTimer++;
        if (seVoiceCursor->pageTimer >= 31) {
            seVoiceCursor->page++;
            if (seVoiceCursor->page > pageCount - 1) {
                seVoiceCursor->page = 0;
            }
            seVoiceCursor->pageTimer = 0;
        }
    }

    xglFontSetColorIndex(0xFFFF01);
    alpha = seVoiceCursor->alpha;
    if (alpha > 96) {
        alpha = 96;
    }
    if (alpha < 0) {
        alpha = 0;
    }
    frame[0] = seVoiceGsX((s32) seVoiceCursor->x);
    frame[1] = seVoiceGsY((s32) seVoiceCursor->y);
    frame[2] = seVoiceGsX((s32) seVoiceCursor->x + 256);
    frame[3] = seVoiceGsY((s32) seVoiceCursor->y + 239);
    fontQueueRectTwoColors(frame, alpha << 24, 0, 0x101);
    frame[0] = seVoiceGsX((s32) seVoiceCursor->x + 256);
    frame[1] = seVoiceGsY((s32) seVoiceCursor->y);
    frame[2] = seVoiceGsX((s32) seVoiceCursor->x + 512);
    frame[3] = seVoiceGsY((s32) seVoiceCursor->y + 239);
    fontQueueRectTwoColors(frame, alpha << 24, 0, 0x1010);

    njStringSetPosition(valueText, SE_VOICE_LAYOUT_X(1), SE_VOICE_LAYOUT_Y(1));
    func_002D6AA8(valueText, SE_VOICE_COLOR(0x808080));
    njStringSetCounter(valueText, gFallbackSlotRecord.title);
    func_002D8358(valueText);

    if (characterKindWord != 0) {
        s32 kindMask = *characterKindWord;

        kindMask &= 0xF0;

        if (kindMask == 0x10) {
            kindName = func_00A85028(0x47);
        }
        if (kindMask == 0x20) {
            kindName = func_00A85028(0x48);
        }
        if (kindMask == 0x30) {
            kindName = func_00A85028(0x49);
        }
        if (kindMask == 0) {
            kindName = func_00A85028(0x46);
        }
        if (kindMask == 0x40) {
            kindName = func_00A85028(0x6B);
        }
    }
    njStringSetPosition(valueText, SE_VOICE_LAYOUT_X(11), SE_VOICE_LAYOUT_Y(11) + lineOffset);
    func_002D6AA8(valueText, SE_VOICE_COLOR(0x808080));
    njStringSetCounter(valueText, kindName);
    func_002D8358(valueText);

    njStringSetPosition(labelText, SE_VOICE_LAYOUT_X(29), SE_VOICE_LAYOUT_Y(29));
    func_002D6AA8(labelText, SE_VOICE_COLOR(0x545934));
    njStringSetCounter(labelText, sceneLinkLookupEntry(0x2C));
    func_002D8358(labelText);

    njStringSetPosition(valueText, SE_VOICE_LAYOUT_X(32), SE_VOICE_LAYOUT_Y(32));
    func_002D6AA8(valueText, SE_VOICE_COLOR(0x545934));
    njStringSetCounter(valueText, sceneLinkLookupEntry(0x2E));
    func_002D8358(valueText);
    njStringSetPosition(valueText, SE_VOICE_LAYOUT_X(33), SE_VOICE_LAYOUT_Y(32));
    func_002D6AA8(valueText, SE_VOICE_COLOR(0x545934));
    njStringSetCounter(valueText, sceneLinkLookupEntry(0x30));
    func_002D8358(valueText);
    njStringSetPosition(valueText, SE_VOICE_LAYOUT_X(32), SE_VOICE_LAYOUT_Y(33));
    func_002D6AA8(valueText, SE_VOICE_COLOR(0x545934));
    njStringSetCounter(valueText, sceneLinkLookupEntry(0x2F));
    func_002D8358(valueText);
    njStringSetPosition(valueText, SE_VOICE_LAYOUT_X(33), SE_VOICE_LAYOUT_Y(33));
    func_002D6AA8(valueText, SE_VOICE_COLOR(0x545934));
    njStringSetCounter(valueText, sceneLinkLookupEntry(0x2D));
    func_002D8358(valueText);

    njStringSetPosition(valueText, SE_VOICE_LAYOUT_X(31), SE_VOICE_LAYOUT_Y(31));
    func_002D6AA8(valueText, SE_VOICE_COLOR(0x545934));
    njStringSetCounter(valueText, sceneLinkLookupEntry(0x2D));
    func_002D8358(valueText);
    njStringSetPosition(valueText, SE_VOICE_LAYOUT_X(31) + 55.0f, SE_VOICE_LAYOUT_Y(31));
    func_002D6AA8(valueText, SE_VOICE_COLOR(0x808080));
    njStringSetCounter(valueText, pageNames[seVoiceCursor->page]);
    func_002D8358(valueText);

    if (characterStats != 0) {
        u8 missingName[2] = "-";

        itemName = commandStatByKind(characterStats->itemIndex[0] - 1, characterStats->itemVariant[0]);
        if (itemName == 0) {
            itemName = missingName;
        }
        njStringSetZoom(valueText, 14, 14);
        njStringSetPosition(valueText, SE_VOICE_LAYOUT_X(26) + 16.0f, SE_VOICE_LAYOUT_Y(26) - 5.0f);
        func_002D6AA8(valueText, SE_VOICE_COLOR(0x808080));
        njStringSetCounter(valueText, itemName);
        func_002D8358(valueText);

        itemName = commandStatByKind(characterStats->itemIndex[1] - 1, characterStats->itemVariant[1]);
        if (itemName == 0) {
            itemName = missingName;
        }
        njStringSetPosition(valueText, SE_VOICE_LAYOUT_X(27) + 16.0f, SE_VOICE_LAYOUT_Y(27) - 5.0f);
        func_002D6AA8(valueText, SE_VOICE_COLOR(0x808080));
        njStringSetCounter(valueText, itemName);
        func_002D8358(valueText);

        if (compact == 0) {
            itemName = commandStatByKind(characterStats->itemIndex[2] - 1, characterStats->itemVariant[2]);
            if (itemName == 0) {
                itemName = missingName;
            }
            njStringSetPosition(valueText, SE_VOICE_LAYOUT_X(28) + 16.0f, SE_VOICE_LAYOUT_Y(28) - 5.0f);
            func_002D6AA8(valueText, SE_VOICE_COLOR(0x808080));
            njStringSetCounter(valueText, itemName);
            func_002D8358(valueText);
        }
    }

    xglFontFreeBuffer();
    fontQueueColorState(SE_VOICE_COLOR(0x545934));
    xglFontDrawStringScaled(SE_VOICE_TEXT_X(3), SE_VOICE_TEXT_Y(3), sceneLinkLookupEntry(0), 13);
    if (compact == 0) {
        xglFontDrawStringScaled(SE_VOICE_TEXT_X(4), SE_VOICE_TEXT_Y(4), sceneLinkLookupEntry(1), 13);
        xglFontDrawStringScaled(SE_VOICE_TEXT_X(5), SE_VOICE_TEXT_Y(5), sceneLinkLookupEntry(2), 13);
    }
    xglFontDrawStringScaled(SE_VOICE_TEXT_X(6), SE_VOICE_TEXT_Y_BELOW(6, lineOffset), sceneLinkLookupEntry(0x20), 13);
    xglFontDrawStringScaled(SE_VOICE_TEXT_X(7), SE_VOICE_TEXT_Y_BELOW(7, lineOffset), sceneLinkLookupEntry(0x2B), 13);
    xglFontDrawStringScaled(SE_VOICE_TEXT_X(8), SE_VOICE_TEXT_Y_BELOW(8, lineOffset), sceneLinkLookupEntry(0x21), 13);
    xglFontDrawStringScaled(SE_VOICE_TEXT_X(9), SE_VOICE_TEXT_Y_BELOW(9, lineOffset), sceneLinkLookupEntry(0x22), 13);
    xglFontDrawStringScaled(SE_VOICE_TEXT_X(10), SE_VOICE_TEXT_Y_BELOW(10, lineOffset), sceneLinkLookupEntry(0x23), 13);
    xglFontDrawStringScaled(SE_VOICE_TEXT_X(25), SE_VOICE_TEXT_Y(25), sceneLinkLookupEntry(0x24), 13);
    fontQueueColorState(SE_VOICE_COLOR(0x562E2D));
    xglFontDrawStringScaled(SE_VOICE_TEXT_X(26), SE_VOICE_TEXT_Y(26), sceneLinkLookupEntry(0x25), 13);
    xglFontDrawStringScaled(SE_VOICE_TEXT_X(27), SE_VOICE_TEXT_Y(27), sceneLinkLookupEntry(0x26), 13);
    if (compact == 0) {
        xglFontDrawStringScaled(SE_VOICE_TEXT_X(28), SE_VOICE_TEXT_Y(28), sceneLinkLookupEntry(0x27), 13);
    }

    fontQueueColorState(SE_VOICE_COLOR(0x545934));
    xglFontDrawStringScaled(SE_VOICE_TEXT_X_SHIFTED(3, seVoiceCursorStartPos[4]), SE_VOICE_TEXT_Y(3), ":", 13);
    if (compact == 0) {
        xglFontDrawStringScaled(SE_VOICE_TEXT_X_SHIFTED(4, seVoiceCursorStartPos[4]), SE_VOICE_TEXT_Y(4), ":", 13);
        xglFontDrawStringScaled(SE_VOICE_TEXT_X_SHIFTED(5, seVoiceCursorStartPos[4]), SE_VOICE_TEXT_Y(5), ":", 13);
    }
    xglFontDrawStringScaled(SE_VOICE_TEXT_X_SHIFTED(6, seVoiceCursorStartPos[4]), SE_VOICE_TEXT_Y_BELOW(6, lineOffset), ":", 13);
    xglFontDrawStringScaled(SE_VOICE_TEXT_X_SHIFTED(7, seVoiceCursorStartPos[4]), SE_VOICE_TEXT_Y_BELOW(7, lineOffset), ":", 13);
    xglFontDrawStringScaled(SE_VOICE_TEXT_X_SHIFTED(8, seVoiceCursorStartPos[4]), SE_VOICE_TEXT_Y_BELOW(8, lineOffset), ":", 13);
    xglFontDrawStringScaled(SE_VOICE_TEXT_X_SHIFTED(9, seVoiceCursorStartPos[4]), SE_VOICE_TEXT_Y_BELOW(9, lineOffset), ":", 13);
    xglFontDrawStringScaled(SE_VOICE_TEXT_X_SHIFTED(10, seVoiceCursorStartPos[4]), SE_VOICE_TEXT_Y_BELOW(10, lineOffset), ":", 13);
    xglFontDrawStringScaled(SE_VOICE_TEXT_X_SHIFTED(25, seVoiceCursorStartPos[4]), SE_VOICE_TEXT_Y(25), ":", 13);
    xglFontDrawStringScaled(SE_VOICE_GS_X((s32) (SE_VOICE_LAYOUT_X(29) + func_002D6BA0(labelText) + 4.0f)), SE_VOICE_TEXT_Y_BELOW(29, 6), ":", 13);
    xglFontDrawStringScaled(SE_VOICE_TEXT_X_SHIFTED(31, seVoiceCursorStartPos[4]), SE_VOICE_TEXT_Y_BELOW(31, 6), ":", 13);

    fontQueueColorState(SE_VOICE_COLOR(0x808080));
    xglFontSetDigitStep(10);
    xglFontDrawDigits(SE_VOICE_TEXT_X(12), SE_VOICE_TEXT_Y(12), gFallbackSlotRecord.gaugeA, 16);
    xglFontQueueCursorSprite(SE_VOICE_TEXT_X(13), SE_VOICE_TEXT_Y(13), 16);
    xglFontDrawUnsignedNumber(SE_VOICE_TEXT_X(14), SE_VOICE_TEXT_Y(14), gFallbackSlotRecord.gaugeAMax, 16);
    if (compact == 0) {
        xglFontDrawDigits(SE_VOICE_TEXT_X(15), SE_VOICE_TEXT_Y(15), gFallbackSlotRecord.gaugeB, 16);
        xglFontQueueCursorSprite(SE_VOICE_TEXT_X(16), SE_VOICE_TEXT_Y(16), 16);
        xglFontDrawUnsignedNumber(SE_VOICE_TEXT_X(17), SE_VOICE_TEXT_Y(17), gFallbackSlotRecord.gaugeBMax, 16);
        xglFontDrawDigits(SE_VOICE_TEXT_X(18), SE_VOICE_TEXT_Y(18), gFallbackSlotRecord.gaugeC, 16);
        xglFontQueueCursorSprite(SE_VOICE_TEXT_X(19), SE_VOICE_TEXT_Y(19), 16);
        xglFontDrawUnsignedNumber(SE_VOICE_TEXT_X(20), SE_VOICE_TEXT_Y(20), gFallbackSlotRecord.gaugeCMax, 16);
    }
    if (modeIcon != 0) {
        xglFontDrawStringScaled(SE_VOICE_TEXT_X(21), SE_VOICE_TEXT_Y_BELOW(21, lineOffset), modeIcon, 15);
    }
    if (markerIcon != 0) {
        xglFontDrawStringScaled(SE_VOICE_TEXT_X(14), SE_VOICE_TEXT_Y_BELOW(21, lineOffset), markerIcon, 15);
    }
    if (characterStats != 0) {
        xglFontDrawUnsignedNumber(SE_VOICE_TEXT_X(22), SE_VOICE_TEXT_Y_BELOW(22, lineOffset), characterStats->counter, 16);
        xglFontDrawUnsignedNumber(SE_VOICE_TEXT_X(23), SE_VOICE_TEXT_Y_BELOW(23, lineOffset), characterStats->valueA, 16);
        xglFontDrawUnsignedNumber(SE_VOICE_TEXT_X(24), SE_VOICE_TEXT_Y_BELOW(24, lineOffset), characterStats->valueB, 16);
    }

    fontQueueColorState(SE_VOICE_COLOR(0x808080));
    njPlaneSetOffset(&arrows[0].plane, SE_VOICE_LAYOUT_X(32) - 24.0f, SE_VOICE_LAYOUT_Y(32) + 4.0f);
    njPlaneSetOffset(&arrows[1].plane, SE_VOICE_LAYOUT_X(33) - 24.0f, SE_VOICE_LAYOUT_Y(32) + 4.0f);
    njPlaneSetOffset(&arrows[2].plane, SE_VOICE_LAYOUT_X(32) - 24.0f, SE_VOICE_LAYOUT_Y(33) + 4.0f);
    njPlaneSetOffset(&arrows[3].plane, SE_VOICE_LAYOUT_X(33) - 24.0f, SE_VOICE_LAYOUT_Y(33) + 4.0f);
    njPlaneDrawGlyph(&arrows[0].plane, 0x79, 0);
    njPlaneDrawGlyph(&arrows[1].plane, 0x78, 0);
    njPlaneDrawGlyph(&arrows[2].plane, 0x76, 0);
    njPlaneDrawGlyph(&arrows[3].plane, 0x77, 0);
    xglFontDrawStringScaled(SE_VOICE_TEXT_X_SHIFTED_INT(32, -8), SE_VOICE_TEXT_Y_BELOW(32, 6), ":", 13);
    xglFontDrawStringScaled(SE_VOICE_TEXT_X_SHIFTED_INT(33, -8), SE_VOICE_TEXT_Y_BELOW(32, 6), ":", 13);
    xglFontDrawStringScaled(SE_VOICE_TEXT_X_SHIFTED_INT(32, -8), SE_VOICE_TEXT_Y_BELOW(33, 6), ":", 13);
    xglFontDrawStringScaled(SE_VOICE_TEXT_X_SHIFTED_INT(33, -8), SE_VOICE_TEXT_Y_BELOW(33, 6), ":", 13);
    seVoiceEntrySetName((struct SeVoiceEntry *) seVoiceCursor->subBlock, gFallbackSlotRecord.name);
    seVoiceEntryDraw((struct SeVoiceEntry *) seVoiceCursor->subBlock);
    fontQueueColorState(savedStateMask);
    xglFontSetColorIndex(savedColorIndex);
}

extern u8 D_005EEA50[];
extern u8 D_005EEB10[];

/* Resets the twelve planes at D_005EEA50 (origin 40, 40, tint and level 128) and sets the mode of the planes at
 * D_005EEB10; the last block gets a zero offset and a cleared flag word. */
void seVoiceBankPlanesInit(void) {
    SeVoicePlane *planeRecord;
    u8 *base;
    s32 countdown;
    f32 zero;

    planeRecord = (SeVoicePlane *) D_005EEA50;
    countdown = 0xB;
    do {
        njPlaneInit(&planeRecord->plane);
        njPlaneSetOrigin(&planeRecord->plane, 40.0f, 40.0f);
        countdown--;
        njPlaneSetTint(&planeRecord->plane, 128.0f, 54.0f, 0.0f);
        njPlaneSetLevel(&planeRecord->plane, 128.0f);
        planeRecord++;
    } while (countdown >= 0);

    base = D_005EEB10;
    njPlaneSetMode((NjPlane *) base, 4);
    njPlaneSetMode((NjPlane *) (base + 0xC0), 8);
    njPlaneSetMode((NjPlane *) (base + 0x180), 0xC);
    njPlaneSetMode((NjPlane *) (base + 0x300), 4);
    njPlaneSetMode((NjPlane *) (base + 0x3C0), 8);
    njPlaneSetMode((NjPlane *) (base + 0x480), 0xC);
    njPlaneSetMode((NjPlane *) (base + 0x600), 4);
    njPlaneSetMode((NjPlane *) (base + 0x6C0), 8);
    njPlaneSetMode((NjPlane *) (base + 0x780), 0xC);
    base -= 0xD0;
    zero = 0.0f;
    ((NjPlane *) base)->offset_y = zero;
    *(s32 *) (base + 0x994) = 0;
    ((NjPlane *) base)->offset_x = zero;
}

/* The voice bank: its origin, twelve plane records of 0xC0 bytes at +0x10, two rotation matrices and the angle,
 * and the active voice flag at +0x994 (also seCurrentVoice[0] through seVoiceSetCurrent). */
typedef struct SeVoiceBank {
    SeVoicePoint origin;                /* +0x00 */
    u8 unk_008[0x10 - 0x08];
    u8 planeRecords[12][0xC0];          /* +0x10: twelve sub-blocks, 0xC0 apart */
    f32 matrix[2][16];                  /* +0x910: rotation matrices, rotated by the angle and by the angle plus a quarter turn */
    f32 angle;                          /* +0x990: wrapped at a full turn */
    s32 active;                         /* +0x994 */
    s32 unk_998[2];                     /* +0x998 */
} SeVoiceBank;

extern SeVoiceBank seVoiceBank[];

#define gSeVoiceBank (seVoiceBank[0])

/* Stores the origin of the voice bank. */
void seVoiceBankSetOrigin(SeVoicePoint origin) {
    gSeVoiceBank.origin.x = origin.x;
    gSeVoiceBank.origin.y = origin.y;
}

typedef struct SeCorner {
    f32 xy[2];
    u8 unk_08[0x8];
} SeCorner;

typedef struct SeCornerQuad {
    SeCorner corner[4];
} SeCornerQuad;

void xglVectorMulMat(SeCorner *destination, f32 *matrix, SeCorner *source);
void xglMatrixUnit(f32 *matrix);
void xglMatrixRotZ(f32 *destination, f32 *source, f32 angle);
void njPlaneSetMatrix(void *plane, SeCornerQuad *quad);

/* Lays out the voice bank ring: advances the bank angle by 3 degrees (wrapped at a full turn), fills the twelve
 * corner quads, rotates the two groups of four by the bank matrices and moves them by the bank origin. The first
 * four plane records take the corner offset, the rest take their quads. */
void seVoiceBankUpdateRing(void) {
    SeCornerQuad cornerQuads[12];
    SeCornerQuad *quadCursor;
    f32 angle;
    s32 i;

    angle = gSeVoiceBank.angle + 0.05235988f;
    gSeVoiceBank.angle = angle;
    if (6.2831855f < angle) {
        gSeVoiceBank.angle = angle - 6.2831855f;
    }

    quadCursor = cornerQuads;
    for (i = 0; i < 3; i++) {
        quadCursor[0].corner[0].xy[0] = -39.5f;
        quadCursor[1].corner[0].xy[0] = -0.5f;
        quadCursor[0].corner[0].xy[1] = -39.5f;
        quadCursor[1].corner[0].xy[1] = -39.5f;
        quadCursor[0].corner[1].xy[0] = -39.5f;
        quadCursor[1].corner[1].xy[0] = -0.5f;
        quadCursor[0].corner[1].xy[1] = 0.5f;
        quadCursor[1].corner[1].xy[1] = 0.5f;
        quadCursor[0].corner[2].xy[0] = 0.5f;
        quadCursor[1].corner[2].xy[0] = 39.5f;
        quadCursor[0].corner[2].xy[1] = -39.5f;
        quadCursor[1].corner[2].xy[1] = -39.5f;
        quadCursor[0].corner[3].xy[0] = 0.5f;
        quadCursor[1].corner[3].xy[0] = 39.5f;
        quadCursor[0].corner[3].xy[1] = 0.5f;
        quadCursor[1].corner[3].xy[1] = 0.5f;
        quadCursor[2].corner[0].xy[0] = -39.5f;
        quadCursor[3].corner[0].xy[0] = -0.5f;
        quadCursor[2].corner[0].xy[1] = -0.5f;
        quadCursor[3].corner[0].xy[1] = -0.5f;
        quadCursor[2].corner[1].xy[0] = -39.5f;
        quadCursor[3].corner[1].xy[0] = -0.5f;
        quadCursor[2].corner[1].xy[1] = 39.5f;
        quadCursor[3].corner[1].xy[1] = 39.5f;
        quadCursor[2].corner[2].xy[0] = 0.5f;
        quadCursor[3].corner[2].xy[0] = 39.5f;
        quadCursor[2].corner[2].xy[1] = -0.5f;
        quadCursor[3].corner[2].xy[1] = -0.5f;
        quadCursor[2].corner[3].xy[0] = 0.5f;
        quadCursor[3].corner[3].xy[0] = 39.5f;
        quadCursor[2].corner[3].xy[1] = 39.5f;
        quadCursor[3].corner[3].xy[1] = 39.5f;
        quadCursor += 4;
    }

    xglMatrixUnit(gSeVoiceBank.matrix[0]);
    xglMatrixUnit(gSeVoiceBank.matrix[1]);
    xglMatrixRotZ(gSeVoiceBank.matrix[0],
                  gSeVoiceBank.matrix[0],
                  gSeVoiceBank.angle);
    xglMatrixRotZ(gSeVoiceBank.matrix[1],
                  gSeVoiceBank.matrix[1],
                  gSeVoiceBank.angle + 1.5707964f);

    for (i = 0; i < 4; i++) {
        xglVectorMulMat(&cornerQuads[4 + i].corner[0], gSeVoiceBank.matrix[0],
                        &cornerQuads[4 + i].corner[0]);
        xglVectorMulMat(&cornerQuads[4 + i].corner[1], gSeVoiceBank.matrix[0],
                        &cornerQuads[4 + i].corner[1]);
        xglVectorMulMat(&cornerQuads[4 + i].corner[2], gSeVoiceBank.matrix[0],
                        &cornerQuads[4 + i].corner[2]);
        xglVectorMulMat(&cornerQuads[4 + i].corner[3], gSeVoiceBank.matrix[0],
                        &cornerQuads[4 + i].corner[3]);
        cornerQuads[4 + i].corner[0].xy[0] += gSeVoiceBank.origin.x;
        cornerQuads[4 + i].corner[0].xy[1] += gSeVoiceBank.origin.y;
        cornerQuads[4 + i].corner[1].xy[0] += gSeVoiceBank.origin.x;
        cornerQuads[4 + i].corner[1].xy[1] += gSeVoiceBank.origin.y;
        cornerQuads[4 + i].corner[2].xy[0] += gSeVoiceBank.origin.x;
        cornerQuads[4 + i].corner[2].xy[1] += gSeVoiceBank.origin.y;
        cornerQuads[4 + i].corner[3].xy[0] += gSeVoiceBank.origin.x;
        cornerQuads[4 + i].corner[3].xy[1] += gSeVoiceBank.origin.y;
        xglVectorMulMat(&cornerQuads[8 + i].corner[0], gSeVoiceBank.matrix[1],
                        &cornerQuads[8 + i].corner[0]);
        xglVectorMulMat(&cornerQuads[8 + i].corner[1], gSeVoiceBank.matrix[1],
                        &cornerQuads[8 + i].corner[1]);
        xglVectorMulMat(&cornerQuads[8 + i].corner[2], gSeVoiceBank.matrix[1],
                        &cornerQuads[8 + i].corner[2]);
        xglVectorMulMat(&cornerQuads[8 + i].corner[3], gSeVoiceBank.matrix[1],
                        &cornerQuads[8 + i].corner[3]);
        cornerQuads[8 + i].corner[0].xy[0] += gSeVoiceBank.origin.x;
        cornerQuads[8 + i].corner[0].xy[1] += gSeVoiceBank.origin.y;
        cornerQuads[8 + i].corner[1].xy[0] += gSeVoiceBank.origin.x;
        cornerQuads[8 + i].corner[1].xy[1] += gSeVoiceBank.origin.y;
        cornerQuads[8 + i].corner[2].xy[0] += gSeVoiceBank.origin.x;
        cornerQuads[8 + i].corner[2].xy[1] += gSeVoiceBank.origin.y;
        cornerQuads[8 + i].corner[3].xy[0] += gSeVoiceBank.origin.x;
        cornerQuads[8 + i].corner[3].xy[1] += gSeVoiceBank.origin.y;
    }

    for (i = 0; i < 12; i++) {
        if (i < 4) {
            njPlaneSetOffset((NjPlane *) gSeVoiceBank.planeRecords[i],
                             gSeVoiceBank.origin.x + cornerQuads[i].corner[0].xy[0],
                             gSeVoiceBank.origin.y +
                                 cornerQuads[i].corner[0].xy[1]);
        } else {
            njPlaneSetMatrix(gSeVoiceBank.planeRecords[i], &cornerQuads[i]);
        }
    }
}

s32 njPlaneDrawGlyph();
s32 func_002D0828();

void seVoiceBankRelease(void)
{
  if (gSeVoiceBank.active == 0)
  {
    return;
  }
  xglFontFreeBuffer();
  njPlaneDrawGlyph(gSeVoiceBank.planeRecords[0], 0x25, 0);
  njPlaneDrawGlyph(gSeVoiceBank.planeRecords[1], 0x25, 0);
  njPlaneDrawGlyph(gSeVoiceBank.planeRecords[2], 0x25, 0);
  njPlaneDrawGlyph(gSeVoiceBank.planeRecords[3], 0x25, 0);
  func_002D0828(gSeVoiceBank.planeRecords[4], 0x26, 0);
  func_002D0828(gSeVoiceBank.planeRecords[5], 0x26, 0);
  func_002D0828(gSeVoiceBank.planeRecords[6], 0x26, 0);
  func_002D0828(gSeVoiceBank.planeRecords[7], 0x26, 0);
  func_002D0828(gSeVoiceBank.planeRecords[8], 0x26, 0);
  func_002D0828(gSeVoiceBank.planeRecords[9], 0x26, 0);
  func_002D0828(gSeVoiceBank.planeRecords[10], 0x26, 0);
  func_002D0828(gSeVoiceBank.planeRecords[11], 0x26, 0);
}

void seVoiceSetCurrent(s32 voiceId) {
    s32 currentVoice;

    currentVoice = voiceId;
    gSeVoiceBank.active = currentVoice;
}

/* Resets a voice entry: its five planes get mode 2 and a zero origin, the name is cleared and the priority is 24. */
s32 seVoiceEntryInit(SeVoiceEntry *entry) {
    s32 planeIndex;

    for (planeIndex = 0; planeIndex < 5; planeIndex++) {
        njPlaneInit(&entry->planes[planeIndex].plane);
        njPlaneSetMode(&entry->planes[planeIndex].plane, 2);
    }
    {
        f32 zero = 0.0f;
        entry->y = zero;
        entry->x = zero;
    }
    memset(entry->name, 0, 5);
    entry->priority = 24;
}

/* Copies a point into destination. */
void seVoicePointCopy(SeVoicePoint *destination, SeVoicePoint source) {
    destination->x = source.x;
    destination->y = source.y;
}

void seVoiceEntrySetPriority(SeVoiceEntry *voiceEntry, s8 priority) {
    voiceEntry->priority = priority;
}

void seVoiceEntrySetId(SeVoiceEntry *voiceEntry, s16 id) {
    voiceEntry->id = id;
}

void seVoiceEntrySetName(SeVoiceEntry *voiceEntry, u8 *nameBytes) {
    s32 charIndex;
    u8 *nameByte;
    u8 *namePos;

    namePos = voiceEntry->name;
    charIndex = 0;
    do {
        nameByte = nameBytes + charIndex;
        charIndex += 1;
        *namePos = *nameByte;
        namePos += 1;
    } while (charIndex < 5);
}

/* Draws one glyph (0 to 4) of a voice entry name into plane: glyphs 0 to 3 are atlas cells 0x76 to 0x79 of
 * njPlaneDrawGlyph; any other value draws nothing. The goto table is the matched form. */
void seVoiceNameGlyphDraw(s32 plane, s32 glyph) {
    switch (glyph) {
    case 0:
        goto drawNothing;
    case 1:
        goto glyphCell0;
    case 2:
        goto glyphCell1;
    case 3:
        goto glyphCell2;
    case 4:
        goto glyphCell3;
    default:
        goto drawNothing;
    }
glyphCell0:
    njPlaneDrawGlyph(plane, 0x76, 0);
    return;
glyphCell1:
    njPlaneDrawGlyph(plane, 0x77, 0);
    return;
glyphCell2:
    njPlaneDrawGlyph(plane, 0x78, 0);
    return;
glyphCell3:
    njPlaneDrawGlyph(plane, 0x79, 0);
drawNothing:;
}

void fontDrawAtlasCell(s32 x, s32 y, s32 cell);
void njPlaneSetTintWord(NjPlane *plane, u64 colour);

/* Draws one voice entry: a transform plane takes the entry colour, five planes are placed at the entry origin with a
 * priority step each and show their name glyph, then the atlas cells of the name are queued. */
void seVoiceEntryDraw(SeVoiceEntry *entry) {
    SeVoicePlane transform;
    NjPlane *plane;
    s32 index;
    s32 level;
    f32 offsetX;
    f32 offsetY;

    njPlaneInit(&transform.plane);
    njPlaneSetMode(&transform.plane, 2);
    njPlaneSetTintWord(&transform.plane, SE_VOICE_COLOR(0x808080));
    for (index = 0; index < 5; index++) {
        plane = &entry->planes[index].plane;
        level = entry->id;
        if (level >= 0x41) {
            level = 0x40;
        }
        njPlaneSetOffset(plane, entry->x + (f32) (entry->priority * index), entry->y);
        njPlaneSetLevel(plane, (f32) level);
        njPlaneDrawGlyph(plane, 0x7A, 0);
        offsetX = plane->offset_x + 2.0f;
        offsetY = plane->offset_y + 21.0f;
        njPlaneSetOffset(&transform.plane, offsetX, offsetY);
        seVoiceNameGlyphDraw((s32) &transform.plane, (s8) entry->name[index]);
    }
    fontQueueColorState(SE_VOICE_COLOR(0x808080));
    fontDrawAtlasCell((((s32) entry->planes[0].plane.offset_x << 4) + 0x70B8) & 0xFFF8,
                      (((s32) entry->planes[0].plane.offset_y << 4) + 0x7248) & 0xFFF8, 0);
    fontDrawAtlasCell((((s32) entry->planes[1].plane.offset_x << 4) + 0x7098) & 0xFFF8,
                      (((s32) entry->planes[1].plane.offset_y << 4) + 0x7248) & 0xFFF8, 1);
    fontDrawAtlasCell((((s32) entry->planes[2].plane.offset_x << 4) + 0x70A8) & 0xFFF8,
                      (((s32) entry->planes[2].plane.offset_y << 4) + 0x7248) & 0xFFF8, 2);
    fontDrawAtlasCell((((s32) entry->planes[3].plane.offset_x << 4) + 0x70A8) & 0xFFF8,
                      (((s32) entry->planes[3].plane.offset_y << 4) + 0x7248) & 0xFFF8, 3);
    fontDrawAtlasCell((((s32) entry->planes[4].plane.offset_x << 4) + 0x70A8) & 0xFFF8,
                      (((s32) entry->planes[4].plane.offset_y << 4) + 0x7248) & 0xFFF8, 4);
}

SeVoiceBank seVoiceBank[1];
SeVoiceState D_005EF3E0[1];
u32 gSceneLinkStateStorage[9];

u8 gSceneLinkPhase[11];

s32 seVoiceHeaderBytes[1] = { 0x000F0F12 };

s32 seVoicePrefixBytes[1] = { 0x00000319 };

f32 seVoiceCursorStartPos[72] = {
    0.0f, 101.0f, 12.0f, 7.0f, 44.0f, 0.0f, 12.0f, 36.0f,
    12.0f, 53.0f, 12.0f, 70.0f, 12.0f, 77.0f, 12.0f, 98.0f,
    12.0f, 119.0f, 12.0f, 136.0f, 12.0f, 153.0f, 67.0f, 92.0f,
    131.0f, 33.0f, 131.0f, 33.0f, 142.0f, 33.0f, 131.0f, 50.0f,
    131.0f, 50.0f, 142.0f, 50.0f, 131.0f, 67.0f, 131.0f, 67.0f,
    142.0f, 67.0f, 67.0f, 77.0f, 67.0f, 116.0f, 67.0f, 133.0f,
    67.0f, 150.0f, 319.0f, 16.0f, 335.0f, 36.0f, 335.0f, 56.0f,
    335.0f, 76.0f, 320.0f, 109.0f, 335.0f, 133.0f, 320.0f, 215.0f,
    355.0f, 176.0f, 431.0f, 195.0f, 370.0f, 215.0f, 0.0f, 0.0f
};

SeVoiceCursor seVoiceCursor[1];
