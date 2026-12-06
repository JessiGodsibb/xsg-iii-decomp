#include "common.h"
#include "main/tu175.h"

typedef signed char s8;

typedef int s32;

typedef unsigned char u8;

typedef float f32;

typedef short s16;

/* Two floats: an x and a y position. */
typedef struct PanelVec2 {
    f32 x;                              /* +0x0 */
    f32 y;                              /* +0x4 */
} PanelVec2;

/* The 0x614-byte block that panelBlockInit fills: three words, a 0x100-byte header and five 0x100-byte stringEntries. */
typedef struct PanelBlock {
    s32 cleared[3];                     /* +0x00: zeroed by panelBlockInit (role not recovered) */
    unsigned char unmodeled_00C[4];     /* +0x0C */
    unsigned char planeHeader[0x100];        /* +0x10 */
    unsigned char stringEntries[5][0x100];    /* +0x110 */
    s32 trailer;                        /* +0x610: cleared at the end of panelBlockInit */
} PanelBlock;

/* The data block at gPanelData: an origin, the object at +0x5F0 and a three-word slot at +0xC10. */
typedef struct PanelDataBlock {
    PanelVec2 origin;                   /* +0x000 */
    unsigned char unmodeled_008[0x5F0 - 0x008];
    PanelBlock inner;                  /* +0x5F0 */
    unsigned char unmodeled_bbb[0xC10 - 0x5F0 - sizeof(PanelBlock)];
    s32 outerCleared[3];                /* +0xC10 */
} PanelDataBlock;

/* The 0xE0 bytes in front of the frame: the frame origin sits at +0xD0. */
typedef struct PanelLead {
    unsigned char unmodeled_000[0xD0];
    f32 x;                              /* +0xD0 */
    f32 y;                              /* +0xD4 */
    unsigned char unmodeled_0D8[8];
} PanelLead;

/* The frame record at gPanelFrame. */
typedef struct PanelFrame {
    unsigned char unmodeled_000[0x1C0];
    unsigned char second[0x20];         /* +0x1C0 */
    unsigned char unmodeled_1E0[0x5E0 - 0x1E0];
    unsigned char object[0x30];         /* +0x5E0 */
    unsigned char unmodeled_610[0xC00 - 0x610];
    unsigned char slot[0x9D];           /* +0xC00 */
    s8 collapsed;                       /* +0xC9D */
} PanelFrame;

/* The panel: the lead and the frame in one record, starting at the lowest address panelDrawFrame reads. */
typedef struct PanelRecord {
    PanelLead lead;                     /* +0x000 */
    PanelFrame frame;                   /* +0x0E0 */
} PanelRecord;

/* Four halfwords: two corners of a rectangle in GS coordinates (x, y at +0x0 and +0x2, then the far corner). */
typedef struct GsScreenRect {
    s16 left;                                    /* 0x0 */
    s16 top;                                     /* 0x2 */
    s16 right;                                   /* 0x4 */
    s16 bottom;                                  /* 0x6 */
} GsScreenRect;

/* The panel's .bss block (0x006044D0..0x006052A0): one object, the code reaches across its parts
   (gPanelBase + 0xD20 is the list counter). Each part keeps its splat name through a macro. */
static struct PanelBssBlock {
    unsigned char stateWord[196];  /* 0x006044D0 */
    unsigned char voiceLoopMode[12]; /* 0x00604594 */
    unsigned char data[16];        /* 0x006045A0 */
    u8 frame[896];                 /* 0x006045B0 */
    unsigned char slotBlock[2240]; /* 0x00604930 */
    unsigned char listCounter[40]; /* 0x006051F0 */
    u64 words_D48[6];              /* 0x00605218 */
    unsigned char jpegPending[8];  /* 0x00605248; gPanelStatusByte is its second word */
} gPanelStateWord;
static unsigned char gPanelNumberText[24];
static s32 gPanelChannelTable[14];
#define gPanelBase (gPanelStateWord.stateWord)
#define gPanelVoiceLoopMode (gPanelStateWord.voiceLoopMode)
#define gPanelData (gPanelStateWord.data)
#define gPanelFrame (gPanelStateWord.frame)
#define gPanelSlotBlock (gPanelStateWord.slotBlock)
#define gPanelListCounter (gPanelStateWord.listCounter)
#define D_00605218 (gPanelStateWord.words_D48)
#define gPanelJpegPending (gPanelStateWord.jpegPending)


/* Views of the panel block: the state word and the status byte (the second word of jpegPending). */
#define panelStateWord (*(s32 *) gPanelBase)
#define panelStatusByte (*(u8 *) (gPanelStateWord.jpegPending + 4))


#define panelData (*(PanelDataBlock *) gPanelData)

extern f32 gPanelLayoutValues[];

const char gPanelJpegDir[8] = "jpg\\";

const char gPanelJpegBaseName[8] = "\\dtimg_";

const char gPanelImageNumberFormat[8] = "%04d";

const char gPanelJpegSuffix[8] = ".jpg";

void panelStateWordSet(s32 nextPanelState) {
    s32 stored;

    stored = nextPanelState;
    panelStateWord = stored;
}

/* The panel decode block at gPanelBase: the state word, two decode counters at +0xD20 and +0xD48,
 * three zeroed words at +0xD70 and the status byte at +0xD7C. Role of the zeroed words not recovered. */
/* The words panelStateReset resets, seen without the rest of the panel decode block. */
typedef struct PanelDecodeResetView {
    s32 state; /* +0x000 (panelStateWord) */
    unsigned char unmodeled_004[0xD20 - 0x004];
    unsigned char counters[2][40]; /* +0xD20: decode counters */
    s32 cleared[3];                /* +0xD70 */
    u8 statusByte;                 /* +0xD7C */
} PanelDecodeResetView;

#define panelDecodeReset (*(PanelDecodeResetView *) gPanelBase)

/* The 0x1D90 object that panelStateWord points to: one flag word and a 40-byte fill. */
typedef struct PanelTarget {
    unsigned char unmodeled_000[0x1D90];
    s32 flag;               /* +0x1D90 */
    unsigned char fill[40]; /* +0x1D94 */
} PanelTarget;

#define panelDecode (*(PanelDecodeBlock *) gPanelBase)

s32 seGetChannelHandle(s32 index);
void panelLayoutInit(void);
void decodeCounterClear(void *counter);
void decodeCounterSetFlagC(void *counter, s32 flag);
void decodeCounterSet(void *counter, s32 minValue, s32 maxValue, s32 lastIndex);
void decodeCounterSetFlagA(void *counter, s32 flag);

/* Resets the panel decode block: fills the (value, channel handle) pairs of gPanelChannelTable, clears the two decode
 * counters and the status words, and fills the 40-byte object at the state word with -1. */
void panelStateReset(void) {
    PanelTarget *stateObject;

    gPanelChannelTable[0] = 16;
    gPanelChannelTable[1] = seGetChannelHandle(29);
    gPanelChannelTable[2] = 64;
    gPanelChannelTable[3] = seGetChannelHandle(28);
    gPanelChannelTable[4] = 32;
    gPanelChannelTable[5] = 0;
    gPanelChannelTable[6] = 32;
    gPanelChannelTable[7] = seGetChannelHandle(31);
    gPanelChannelTable[8] = 128;
    gPanelChannelTable[9] = seGetChannelHandle(30);
    gPanelChannelTable[10] = 8;
    gPanelChannelTable[11] = seGetChannelHandle(34);
    gPanelChannelTable[12] = 4;
    gPanelChannelTable[13] = 0;
    panelLayoutInit();
    decodeCounterClear(panelDecodeReset.counters[0]);
    decodeCounterSetFlagC(panelDecodeReset.counters[0], 2);
    decodeCounterSet(panelDecodeReset.counters[0], 0, 0, 5);
    decodeCounterSetFlagA(panelDecodeReset.counters[0], 0);
    decodeCounterClear(panelDecodeReset.counters[1]);
    decodeCounterSetFlagC(panelDecodeReset.counters[1], 2);
    decodeCounterSet(panelDecodeReset.counters[1], 0, 0, 15);
    decodeCounterSetFlagA(panelDecodeReset.counters[1], 2);
    stateObject = (PanelTarget *) panelDecodeReset.state;
    panelDecodeReset.statusByte = 0;
    panelDecodeReset.cleared[1] = 0;
    panelDecodeReset.cleared[2] = 0;
    panelDecodeReset.cleared[0] = 0;
    stateObject->flag = 0;
    memset(stateObject->fill, -1, 40);
}

void stateNoopEnter(void) {

}

void stateNoopLeave(void) {

}

/* One voice slot of the setup record: id and threshold shorts, 4 bytes. */
typedef struct PanelVoiceRecord {
    s16 id;        /* +0x0 */
    s16 threshold; /* +0x2 */
} PanelVoiceRecord;

/* One 36-byte entry of the setup record: the voice number at +0x0 and the decode count at +0x14. */
typedef struct PanelVoiceEntry {
    s32 voice;      /* +0x00 */
    s32 counterMax; /* +0x04 */
    s32 counterSum; /* +0x08 */
    s32 counterMin; /* +0x0C */
    unsigned char unmodeled_010[0x14 - 0x10];
    s32 count; /* +0x14 */
    unsigned char unmodeled_018[0x24 - 0x18];
} PanelVoiceEntry;

/* The setup record that the first word of gPanelBase points to. */
typedef struct PanelSetup {
    unsigned char unmodeled_000[0x08];
    int rowCount; /* +0x008 */
    unsigned char unmodeled_00C[0x18 - 0x0C];
    PanelVoiceEntry entries[29]; /* +0x018 */
    unsigned char unmodeled_42C[0x44C - 0x42C];
    s32 entryIndex; /* +0x44C */
    s32 tableIndex; /* +0x450 */
    unsigned char unmodeled_454[4];
    s32 firstRow;   /* +0x458 */
    s32 cursor;     /* +0x45C */
    s32 rowOffset;  /* +0x460 */
    s32 counterMax; /* +0x464 */
    s32 counterSum; /* +0x468 */
    s32 counterMin; /* +0x46C */
    unsigned char unmodeled_470[0x494 - 0x470];
    void *tableWord1; /* +0x494 */
    void *tableWord3; /* +0x498 */
    unsigned char unmodeled_49C[4];
    s32 rowIds[30];                /* +0x4A0 */
    PanelVoiceRecord voices[1024]; /* +0x518 */
    s32 voiceTable[542];           /* +0x1518 */
    s32 flag;                      /* +0x1D90 */
    s32 fill[10];                  /* +0x1D94 */
    s32 kind;                      /* +0x1DBC */
} PanelSetup;

/* The slot table inside the decode block: three voice-number words per row from +0x34. */
typedef struct PanelSlotHeader {
    s32 kind;          /* +0x00 */
    void *entryLabel;  /* +0x04 */
    s32 word2;         /* +0x08 */
    void *detailLabel; /* +0x0C */
} PanelSlotHeader;

typedef union PanelSlotTable {
    s32 words[49];
    PanelSlotHeader header;
} PanelSlotTable;

/* The panel decode block at gPanelBase: the setup pointer, the voice state, the slot table, two name records, the slot list,
 * two decode counters at +0xD20 and +0xD48, three words at +0xD70 and the status bytes at +0xD7C. */
typedef enum {
    PANEL_LIST_EMPTY = 0,
    PANEL_LIST_FILLED = 1
} PanelListState;

typedef struct PanelDecodeBlock {
    PanelSetup *setup;                       /* +0x000 (panelStateWord) */
    unsigned char voiceThresholds[4];        /* +0x004 */
    s32 state;                               /* +0x008 */
    PanelSlotTable table;                    /* +0x00C */
    unsigned char nameRecord[0x624 - 0x0D0]; /* +0x0D0 */
    unsigned short lowBound;                 /* +0x624 */
    unsigned short highBound;                /* +0x626 */
    unsigned char unmodeled_628[8];          /* +0x628 */
    s32 rangeMode;                           /* +0x630 */
    unsigned char unmodeled_634[0x6C0 - 0x634];
    unsigned char voiceRecord[0xCD0 - 0x6C0]; /* +0x6C0 */
    s32 listMode;                             /* +0xCD0 */
    unsigned char unmodeled_CD4[0xCE8 - 0xCD4];
    s32 cursorMode;                 /* +0xCE8 */
    unsigned char unmodeled_CEC[4]; /* +0xCEC */
    s32 mode;                       /* +0xCF0 */
    s32 slots[11];                  /* +0xCF4 */
    unsigned char counters[2][40];  /* +0xD20: decode counters */
    s32 cleared0;                   /* +0xD70 */
    PanelListState cleared1;        /* +0xD74 */
    s32 cleared2;                   /* +0xD78 */
    s8 status;                      /* +0xD7C */
    s8 statusLatch;                 /* +0xD7D */
} PanelDecodeBlock;

void *memset(void *destination, int value, unsigned int count);

typedef struct TextCell {
    u8 bytes[4];
} TextCell;

extern unsigned char D_00402858[];
extern const char gPanelIntFormat[];
extern const char gPanelNoLabel[];
int sprintf(char *destination, const char *format, ...);
void decodeCounterSetDecodedLastIndex(void *counter, s32 lastIndex);
void decodeCounterSetLastIndex(void *counter, s32 lastIndex);
s32 seVoiceThresholdsLoad(void *dst, s32 a, s32 b);
char *strcat(char *destination, const char *source);

/* Loads slot i of a slot list: slot 0 comes from the setup fill list, the others from the voice table of block. */
static inline void PanelLoadSlot(PanelDecodeBlock *block, s32 *slots, s32 i, s32 rowWordOffset) {
    if (i == 0) {
        slots[0] = panelDecode.setup->fill[panelDecode.setup->flag - 1];
    } else {
        slots[i] = block->table.words[13 + rowWordOffset + panelDecode.mode];
    }
}

void counterRangeSnapshot(void *counter);
void mcClearSetupStatus(void);
void panelSlotStringsRefresh(void *arg0);
s32 jpegLoadAsync(void *p);
void panelJpegPathBuild(char *dest);
void *seVoiceStatusGet();
void seVoiceStartDefault(unsigned int handle);
void panelFramePlace(void);
void panelRecordTextSet(unsigned char *record, s32 index);

s32 decodeCounterGetCount(void *counter);

/* Loads slot i of a slot list from the given slot table (slot 0 comes from the setup fill list). Used by panelEntryRefresh. */
static inline void PanelLoadSlotFromTable(PanelDecodeBlock *block, PanelSlotTable *table, s32 *slots, s32 i,
                                          s32 rowWordOffset) {
    if (i == 0) {
        slots[0] = panelDecode.setup->fill[panelDecode.setup->flag - 1];
    } else {
        slots[i] = table->words[13 + rowWordOffset + block->mode];
    }
}

/* Refreshes the panel decode block for the current entry: loads the voice thresholds and mode bits, rebuilds the
 * slot list (from the fill list when flag > 0, else from the table), sets the two decode counters and formats the
 * state number into gPanelNumberText. */
void panelEntryRefresh(void) {
    void decodeCounterSet(void *counter, s32 minValue, s32 maxValue, s32 lastIndex);
    void decodeCounterSetDecodedLastIndex(void *counter, s32 lastIndex);
    void decodeCounterSetLastIndex(void *counter, s32 lastIndex);
    char *strcat(char *destination, const char *source);
    void *memset(void *destination, int value, unsigned int count);
    int sprintf(char *destination, const char *format, ...);
    u8 voiceBuffers[5][200];
    s32 slotVoices[5];
    char numberText[16];
    PanelSetup *setup;
    s32 voiceEntry;
    s32 voiceTableBase;
    s32 entryDecodeCount;
    s32 slotVoice;
    s32 i;
    s32 *voiceSlots;
    PanelDecodeBlock *decodeBlock;
    PanelDecodeBlock *decodeState;
    s32 *voiceSlotCursor;

    voiceEntry = panelDecode.setup->entryIndex;
    voiceTableBase = panelDecode.setup->tableIndex;
    entryDecodeCount = panelDecode.setup->entries[voiceEntry].count;
    memset(slotVoices, 0, 20);
    decodeCounterSetDecodedLastIndex(panelDecode.counters[1], entryDecodeCount);
    if (entryDecodeCount >= 16) {
        decodeCounterSet(panelDecode.counters[1], panelDecode.setup->counterMin,
                         panelDecode.setup->counterMax, 15);
    } else {
        decodeCounterSet(panelDecode.counters[1], panelDecode.setup->counterMin,
                         panelDecode.setup->counterMax, entryDecodeCount);
    }
    setup = panelDecode.setup;
    seVoiceThresholdsLoad(
        panelDecode.voiceThresholds, voiceEntry,
        setup->voices[setup->voiceTable[setup->entries[voiceEntry].voice + voiceTableBase]].threshold);

    if (D_00402858[panelDecode.state] & 2) {
        panelDecode.mode = 0;
    }
    if (D_00402858[panelDecode.state] & 4) {
        panelDecode.mode = 1;
    }
    if (D_00402858[panelDecode.state] & 8) {
        panelDecode.mode = 2;
    }

    voiceSlots = panelDecode.slots;
    memset(voiceSlots, -1, 44);
    if (panelDecode.setup->flag > 0) {
        i = 0;
        do {
            decodeBlock = &panelDecode;
            voiceSlotCursor = decodeBlock->slots;
            PanelLoadSlotFromTable(decodeBlock, &decodeBlock->table, voiceSlotCursor, i, i * 3);
            decodeState = &panelDecode;
            if (voiceSlotCursor[i] < 0) {
                break;
            }
            i++;
        } while (i < 11);
        decodeCounterSetDecodedLastIndex(decodeState->counters[0], i);
        if (i >= 6) {
            decodeCounterSet(decodeState->counters[0], 0, 0, 5);
        } else {
            decodeCounterSet(decodeState->counters[0], 0, 0, i);
        }
    } else {
        i = 0;
        do {
            decodeBlock = &panelDecode;
            voiceSlots[i] = decodeBlock->table.words[16 + i * 3 + decodeBlock->mode];
            if (voiceSlots[i] < 0) {
                break;
            }
            i++;
        } while (i < 10);
        decodeCounterSetDecodedLastIndex(decodeBlock->counters[0], i);
        if (i >= 6) {
            decodeCounterSetLastIndex(decodeBlock->counters[0], 5);
        } else {
            decodeCounterSetLastIndex(decodeBlock->counters[0], i);
        }
    }

    for (i = 0; i < 5; i++) {
        slotVoice = panelDecode.slots[i];
        slotVoices[i] = slotVoice;
        if (slotVoice >= 0) {
            seVoiceThresholdsLoad(voiceBuffers[i], panelDecode.setup->voices[slotVoice].id,
                                  panelDecode.setup->voices[slotVoice].threshold);
        }
    }

    memset(gPanelNumberText, 0, 18);
    sprintf(numberText, gPanelIntFormat, panelDecode.state);
    *(TextCell *) gPanelNumberText = *(TextCell *) gPanelNoLabel;
    strcat((char *) gPanelNumberText, numberText);
}

struct PanelVoiceLoop;
void panelVoiceLoopStep(struct PanelVoiceLoop *loop);

/* Loads slot i of a slot list from the given slot table (slot 0 comes from block->setup). Used by panelDecodeUpdate. */
static inline void PanelLoadSlotFrom(PanelDecodeBlock *block, PanelSlotTable *table, s32 *slots, s32 i,
                                     s32 rowWordOffset) {
    if (i == 0) {
        slots[0] = block->setup->fill[block->setup->flag - 1];
    } else {
        slots[i] = table->words[13 + rowWordOffset + block->mode];
    }
}

/* Per-frame update of the panel decode block: refreshes the counters and the entry of the setup record, rebuilds the
 * slot list and the jpeg path when the state changed, updates the voice mode, and starts the default voice when
 * bit 0x80 of the voice status halfword is set. */
void panelDecodeUpdate(void) {
    PanelSetup *setup;
    char jpegPath[256];
    s32 *voiceSlots;
    s32 *voiceSlotCursor;
    s32 voiceEntry;
    s32 voiceTableBase;
    s32 headSlotVoice;
    s32 counterBegin;
    s32 counterFinish;
    s32 i;
    s32 panelMode;
    s32 setupKind;
    s32 *voiceStatus;
    s32 stateBits;
    PanelDecodeBlock *decodeBlock;
    PanelDecodeBlock *decodeState;
    PanelDecodeBlock *precedingBlock;

    voiceEntry = panelDecode.setup->entryIndex;
    headSlotVoice = panelDecode.slots[0];
    counterRangeSnapshot(panelDecode.counters[1]);
    panelMode = panelDecode.status;
    switch (panelMode) {
    case 0:
    case 3:
        panelVoiceLoopStep((struct PanelVoiceLoop *) gPanelData);
        precedingBlock = (PanelDecodeBlock *) (gPanelData - 208);
        precedingBlock->listMode = 0;
        precedingBlock->rangeMode = 1;
        precedingBlock->cursorMode = 0;
        break;
    case 1:
    case 2:
        if (headSlotVoice >= 0) {
            counterRangeSnapshot(panelDecode.counters[0]);
        }
        panelDecode.cursorMode = 0;
        panelDecode.rangeMode = 0;
        panelDecode.listMode = 1;
        break;
    }

    panelDecode.setup->counterMax = decodeCounterGetEnd(panelDecode.counters[1]);
    counterBegin = decodeCounterGetStart(panelDecode.counters[1]);
    setup = panelDecode.setup;
    setup->counterMin = counterBegin;
    counterFinish = setup->counterMax;
    setup->tableIndex = counterFinish + counterBegin;
    setup->counterSum = counterFinish + counterBegin;
    setup->entries[voiceEntry].counterMax = counterFinish;
    setup->entries[voiceEntry].counterSum = setup->counterSum;
    setup->entries[voiceEntry].counterMin = setup->counterMin;
    voiceEntry = setup->entryIndex;
    voiceTableBase = setup->tableIndex;
    seVoiceThresholdsLoad(
        panelDecode.voiceThresholds, voiceEntry,
        setup->voices[setup->voiceTable[setup->entries[voiceEntry].voice + voiceTableBase]].threshold);

    if (D_00402858[panelDecode.state] & 2) {
        panelDecode.mode = 0;
    }
    if (D_00402858[panelDecode.state] & 4) {
        panelDecode.mode = 1;
    }
    if (D_00402858[panelDecode.state] & 8) {
        panelDecode.mode = 2;
    }

    if (panelDecode.cleared0 != panelDecode.state) {
        voiceSlots = panelDecode.slots;
        panelDecode.highBound = 255;
        panelDecode.status = 0;
        panelDecode.lowBound = 0;
        memset(voiceSlots, -1, 44);
        if (panelDecode.cleared1 == 0) {
            panelDecode.setup->flag = 0;
            memset(panelDecode.setup->fill, -1, 40);
        }
        panelDecode.cleared1 = 0;
        if (panelDecode.setup->flag > 0) {
            for (i = 0; i < 11; i++) {
                decodeState = &panelDecode;
                voiceSlotCursor = panelDecode.slots;
                PanelLoadSlotFrom(decodeState, &decodeState->table, voiceSlotCursor, i, i * 3);
                if (voiceSlotCursor[i] == -1) {
                    break;
                }
            }
        } else {
            for (i = 0; i < 10; i++) {
                panelDecode.slots[i] = panelDecode.table.words[16 + i * 3 + panelDecode.mode];
                if (panelDecode.slots[i] == -1) {
                    break;
                }
            }
        }
        decodeCounterSetDecodedLastIndex(gPanelListCounter, i);
        if (i >= 6) {
            decodeCounterSet(gPanelListCounter, 0, 0, 5);
        } else {
            decodeCounterSet(gPanelListCounter, 0, 0, i);
        }
        memset(jpegPath, 0, 256);
        decodeBlock = &panelDecode;
        panelJpegPathBuild(jpegPath);
        if (jpegLoadAsync(jpegPath) != 0) {
            decodeBlock->cleared2 = 1;
        } else {
            decodeBlock->cleared2 = 0;
        }
        if (panelDecode.table.words[0] == 8) {
            mcClearSetupStatus();
            keyGuideAddEntry(gPanelChannelTable[0], gPanelChannelTable[1]);
            keyGuideAddEntry(gPanelChannelTable[2], gPanelChannelTable[3]);
            keyGuideAddEntry(gPanelChannelTable[10], gPanelChannelTable[11]);
            keyGuideAddEntry(gPanelChannelTable[12], gPanelChannelTable[13]);
            keyGuideCommit();
        } else {
            mcClearSetupStatus();
            keyGuideAddEntry(gPanelChannelTable[0], gPanelChannelTable[1]);
            keyGuideAddEntry(gPanelChannelTable[2], gPanelChannelTable[3]);
            keyGuideAddEntry(gPanelChannelTable[8], gPanelChannelTable[9]);
            keyGuideAddEntry(gPanelChannelTable[10], gPanelChannelTable[11]);
            keyGuideAddEntry(gPanelChannelTable[12], gPanelChannelTable[13]);
            keyGuideCommit();
        }
        stateBits = D_00402858[panelDecode.state];
        if (stateBits & 1) {
            D_00402858[panelDecode.state] = stateBits & 0xFE;
        }
    }

    panelDecode.setup->tableWord1 = panelDecode.table.header.entryLabel;
    panelDecode.setup->tableWord3 = panelDecode.table.header.detailLabel;
    panelRecordTextSet(panelDecode.nameRecord, panelDecode.state);
    panelSlotStringsRefresh(panelDecode.voiceRecord);
    if (panelDecode.statusLatch == 0) {
        voiceStatus = seVoiceStatusGet();
        if (((unsigned short *) voiceStatus)[1] & 0x80) {
            seVoiceStartDefault(6);
            if (panelDecode.status > 0) {
                panelDecode.status = 0;
            } else if (panelDecode.status == 0) {
                panelDecode.status = 1;
            }
            switch (panelDecode.status) {
            case 0:
            case 2:
            case 3:
                if (panelDecode.table.words[0] == 8) {
                    mcClearSetupStatus();
                    keyGuideAddEntry(gPanelChannelTable[0], gPanelChannelTable[1]);
                    keyGuideAddEntry(gPanelChannelTable[2], gPanelChannelTable[3]);
                    keyGuideAddEntry(gPanelChannelTable[10], gPanelChannelTable[11]);
                    keyGuideAddEntry(gPanelChannelTable[12], gPanelChannelTable[13]);
                    keyGuideCommit();
                } else {
                    mcClearSetupStatus();
                    keyGuideAddEntry(gPanelChannelTable[0], gPanelChannelTable[1]);
                    keyGuideAddEntry(gPanelChannelTable[2], gPanelChannelTable[3]);
                    keyGuideAddEntry(gPanelChannelTable[8], gPanelChannelTable[9]);
                    keyGuideAddEntry(gPanelChannelTable[10], gPanelChannelTable[11]);
                    keyGuideAddEntry(gPanelChannelTable[12], gPanelChannelTable[13]);
                    keyGuideCommit();
                }
                break;
            case 1:
                mcClearSetupStatus();
                keyGuideAddEntry(gPanelChannelTable[0], gPanelChannelTable[1]);
                keyGuideAddEntry(gPanelChannelTable[2], gPanelChannelTable[3]);
                keyGuideAddEntry(gPanelChannelTable[6], gPanelChannelTable[7]);
                keyGuideAddEntry(gPanelChannelTable[8], gPanelChannelTable[9]);
                keyGuideAddEntry(gPanelChannelTable[10], gPanelChannelTable[11]);
                keyGuideAddEntry(gPanelChannelTable[12], gPanelChannelTable[13]);
                keyGuideCommit();
                break;
            }
        }
    }

    setupKind = panelDecode.setup->kind;
    if ((setupKind == 0 && panelDecode.table.words[0] == 8) || (setupKind == 1 && panelDecode.table.words[46] == 8)) {
        panelDecode.statusLatch = 1;
    } else {
        panelDecode.statusLatch = 0;
    }
    panelFramePlace();
    panelDecode.cleared0 = panelDecode.state;
}

/* Selects the next entry of the voice list when the counter reaches a voice slot that has mode bits (0xE) set: sets the
 * entry, its counters and the fill list. Returns 1 when an entry was selected, 0 otherwise. */
s32 panelVoiceListAdvance(void) {
    s32 slot;
    s32 voiceEntry;
    s32 voiceTableBase;
    s32 entryDecodeCount;
    s32 limit;
    s32 fillDepth;
    s32 newFillDepth;
    s32 i;
    s32 row;
    s32 *fillCursor;
    PanelDecodeBlock *decodeBlock;

    decodeBlock = &panelDecode;
    slot = decodeBlock->slots[decodeCounterGetCount(decodeBlock->counters[0])];
    if (slot == -1) {
        return 0;
    }
    if ((D_00402858[slot] & 0xE) == 0) {
        return 0;
    }
    voiceEntry = panelDecode.setup->voices[slot + 512].id;
    voiceTableBase = panelDecode.setup->voices[slot + 512].threshold;
    panelDecode.setup->entryIndex = voiceEntry;
    panelDecode.setup->tableIndex = voiceTableBase;
    entryDecodeCount = panelDecode.setup->entries[voiceEntry].count;
    panelDecode.setup->cursor = voiceEntry;
    if (entryDecodeCount >= 16) {
        limit = entryDecodeCount - 15;
        if (voiceTableBase < limit) {
            panelDecode.setup->counterMin = voiceTableBase;
            panelDecode.setup->counterMax = 0;
        } else {
            panelDecode.setup->counterMin = limit;
            panelDecode.setup->counterMax = voiceTableBase - entryDecodeCount + 15;
        }
    } else {
        panelDecode.setup->counterMax = voiceTableBase;
        panelDecode.setup->counterMin = 0;
    }

    decodeBlock = &panelDecode;
    fillDepth = panelDecode.setup->flag;
    if (fillDepth >= 0) {
        if (fillDepth > 0 && decodeCounterGetCount(panelDecode.counters[0]) == 0) {
            newFillDepth = panelDecode.setup->flag - 1;
            if (newFillDepth < 0) {
                newFillDepth = 0;
            }
            panelDecode.setup->flag = newFillDepth;
            panelDecode.setup->fill[newFillDepth] = -1;
        } else {
            if (panelDecode.setup->flag == 10 && panelDecode.setup->fill[9] != -1) {
                fillCursor = panelDecode.setup->fill;
                for (i = 9; i >= 0; i--) {
                    *fillCursor = fillCursor[1];
                    fillCursor++;
                }
                panelDecode.setup->fill[9] = panelDecode.cleared0;
            } else {
                panelDecode.setup->fill[panelDecode.setup->flag] = panelDecode.cleared0;
            }
            fillDepth = panelDecode.setup->flag + 1;
            panelDecode.setup->flag = fillDepth;
            if (fillDepth >= 11) {
                panelDecode.setup->flag = 10;
            }
        }
    }

    panelDecode.cleared0 = 0;
    panelDecode.cleared1 = PANEL_LIST_FILLED;
    if (panelDecode.setup->rowCount >= 11) {
        if (panelDecode.setup->cursor >= 11) {
            panelDecode.setup->rowOffset = panelDecode.setup->cursor - 9;
            panelDecode.setup->firstRow = 9;
        } else {
            panelDecode.setup->firstRow = panelDecode.setup->cursor;
            panelDecode.setup->rowOffset = 0;
        }
    } else {
        panelDecode.setup->rowOffset = 0;
        panelDecode.setup->firstRow = panelDecode.setup->cursor;
        for (row = 0; row < 30; row++) {
            if (panelDecode.setup->firstRow == panelDecode.setup->rowIds[row]) {
                panelDecode.setup->firstRow = row;
                break;
            }
        }
    }
    return 1;
}

void xglFontSetColorIndex(s32 index);
s32 xglFontGetColorIndex(void);
void panelDrawFrame(void);

void panelDrawKeepFontColor(void) {
    s32 savedState;

    savedState = xglFontGetColorIndex();
    panelDrawFrame();
    xglFontSetColorIndex(savedState);
}

s8 panelStatusByteGet(void) {
    return panelStatusByte;
}

void njPlaneInit(u8 *plane);
void njPlaneSetTint(u8 *plane, f32 red, f32 green, f32 blue);
void njPlaneSetLevel(u8 *plane, f32 level);
void njStringSetTint(void *string, unsigned long long value);
void njStringResetWindow(void *string);
void njStringSetFlagsB(void *string, s32 flags);
void njStringSetZoomB(void *string, s32 x, s32 y);
void njStringSetColorB(void *string, s32 red, s32 green, s32 blue);
void njStringSetVisibleLineSpan(void *string, s32 span);
void njStringSetWordFC(void *string, s32 value);

/* Initializes the plane and string records inside block: planes at +0x10, +0x1D0, +0x390 and strings at +0xD0, +0x290,
 * +0x450 (the layout offsets are not recovered as a struct), and clears the word at +0x560. */
void panelRecordInit(void *block) {
    void njPlaneSetOrigin(u8 * plane, f32 x, f32 y);
    *(s32 *) block = 0;
    *(s32 *) ((unsigned char *) block + 4) = 0;
    njPlaneInit((unsigned char *) block + 0x10);
    njPlaneSetOrigin((unsigned char *) block + 0x10, 417.0f, 47.0f);
    njPlaneSetTint((unsigned char *) block + 0x10, 27.0f, 28.0f, 32.0f);
    njPlaneSetLevel((unsigned char *) block + 0x10, 115.0f);
    njStringReset((unsigned char *) block + 0xD0);
    njStringSetFlags((unsigned char *) block + 0xD0, 0x100C);
    njStringSetTint((unsigned char *) block + 0xD0, 0x80545934ULL);
    njPlaneInit((unsigned char *) block + 0x1D0);
    njPlaneSetOrigin((unsigned char *) block + 0x1D0, 74.0f, 47.0f);
    njPlaneSetTint((unsigned char *) block + 0x1D0, 27.0f, 28.0f, 32.0f);
    njPlaneSetLevel((unsigned char *) block + 0x1D0, 115.0f);
    njStringReset((unsigned char *) block + 0x290);
    njStringSetZoom((unsigned char *) block + 0x290, 0xE, 0x10);
    njStringSetFlags((unsigned char *) block + 0x290, 0xC);
    njPlaneInit((unsigned char *) block + 0x390);
    {
        void njPlaneSetOrigin(f32 x, f32 y, u8 * plane);
        njPlaneSetOrigin(471.0f, 194.0f, (unsigned char *) block + 0x390);
    }
    njPlaneSetTint((unsigned char *) block + 0x390, 27.0f, 28.0f, 32.0f);
    njPlaneSetLevel((unsigned char *) block + 0x390, 115.0f);
    njStringResetWindow((unsigned char *) block + 0x450);
    njStringSetFlagsB((unsigned char *) block + 0x450, 0x2C);
    njStringSetZoomB((unsigned char *) block + 0x450, 0xF, 0xF);
    njStringSetColorB((unsigned char *) block + 0x450, 0xC4, 0xC4, 0xC4);
    njStringSetVisibleLineSpan((unsigned char *) block + 0x450, 7);
    njStringSetWordFC((unsigned char *) block + 0x450, 0x1C0);
    *(s32 *) ((unsigned char *) block + 0x560) = 0;
}

void vec2SetPosition(PanelVec2 *vec, f32 x, f32 y) {
    vec->x = x;
    vec->y = y;
}

/* The loop record a voice keeps: a start, an end and a count, all s16. */
typedef struct PanelVoiceLoop {
    unsigned char unmodeled_000[0x550];
    s16 loopStart; /* +0x550 */
    s16 loopEnd;   /* +0x552 */
    s16 loopCount; /* +0x554 */
} PanelVoiceLoop;


/* Steps the loop count of a voice loop record from the voice status bits (0x1000 and 0x8000 step it down,
 * 0x4000 and 0x2000 step it up) and clamps it to the loop length. The step is 11, or 7 unless gPanelVoiceLoopMode holds 8. */
void panelVoiceLoopStep(PanelVoiceLoop *loop) {
    s32 loopStep;

    if (*(unsigned short *) ((unsigned char *) seVoiceStatusGet() + 4) & 0x1000) {
        if (loop->loopCount > 0) {
            loop->loopCount = loop->loopCount - 1;
        }
        if (loop->loopEnd <= loop->loopStart) {
            loop->loopCount = 0;
        } else if (loop->loopCount <= 0) {
            loop->loopCount = 0;
        }
    }
    if (*(unsigned short *) ((unsigned char *) seVoiceStatusGet() + 4) & 0x4000) {
        loop->loopCount = loop->loopCount + 1;
        if (loop->loopEnd <= loop->loopStart) {
            loop->loopCount = 0;
        } else if (loop->loopEnd - loop->loopStart < loop->loopCount) {
            loop->loopCount = loop->loopEnd - loop->loopStart;
        }
    }
    loopStep = 11;
    if (*(s32 *) gPanelVoiceLoopMode != 8) {
        loopStep = 7;
    }
    if (*(unsigned short *) ((unsigned char *) seVoiceStatusGet() + 4) & 0x8000) {
        if (loop->loopCount > 0) {
            loop->loopCount = loop->loopCount - loopStep;
        }
        if (loop->loopEnd <= loop->loopStart) {
            loop->loopCount = 0;
        }
        if (loop->loopCount <= 0) {
            loop->loopCount = 0;
        }
    }
    if (*(unsigned short *) ((unsigned char *) seVoiceStatusGet() + 4) & 0x2000) {
        loop->loopCount = loop->loopCount + loopStep;
        if (loop->loopEnd <= loop->loopStart) {
            loop->loopCount = 0;
            return;
        }
        if (loop->loopEnd - loop->loopStart < loop->loopCount) {
            loop->loopCount = loop->loopEnd - loop->loopStart;
        }
    }
}

void seChannelLabelCopy(void *dest, s32 source, s32 length);
void njStringSetCounter(void *string, s32 limit);
void njStringSetText(void *string, unsigned char *text);

/* Fills the text parts of one panel record: the count string at +0xD0 (a copied channel label when the state word
 * holds 9), the name text at +0x450 chosen by the flag bits of D_00402858[index] and the number text at +0x290. */
void panelRecordTextSet(unsigned char *record, s32 stateIndex) {
    char numberText[16];
    unsigned char *panelWord;
    unsigned char *decodeRaw;
    unsigned char *labelBuffer;
    s32 labelSlot;
    unsigned char stateBits;

    panelWord = gPanelBase;
    if (*(s32 *) (panelWord + 196) == 9) {
        labelBuffer = record + 0x564;
        memset(labelBuffer, 0, 0x80);
        seChannelLabelCopy(labelBuffer, *(s32 *) (panelWord + 24), *(s32 *) (panelWord + 200));
        njStringSetCounter(record + 0xD0, (s32) labelBuffer);
    } else {
        njStringSetCounter(record + 0xD0, *(s32 *) (panelWord + 24));
    }
    stateBits = D_00402858[stateIndex];
    if (stateBits & 4) {
        labelSlot = 1;
    } else {
        labelSlot = 0;
    }
    if (stateBits & 8) {
        labelSlot = 2;
    }
    decodeRaw = gPanelBase;
    njStringSetText(record + 0x450, *(unsigned char **) (decodeRaw + 52 + labelSlot * 4));
    sprintf(numberText, gPanelIntFormat, *(s32 *) (decodeRaw + 8));
    *(TextCell *) gPanelNumberText = *(TextCell *) gPanelNoLabel;
    strcat(gPanelNumberText, numberText);
    njStringSetCounter(record + 0x290, (s32) gPanelNumberText);
}

typedef struct PanelSlot {
    PanelVec2 pos; /* +0x000 */
    unsigned char unmodeled_008[0x550 - 0x008];
    s16 loopStart; /* +0x550 */
    s16 loopEnd;   /* +0x552 */
    s16 loopCount; /* +0x554 */
    unsigned char unmodeled_556[0x560 - 0x556];
    s32 flag560; /* +0x560 */
} PanelSlot;


/* Draws one slot of the panel list at slot->pos: its channel label, the highlight box of the row (rect A or B,
 * chosen by the kind word of the state block) and the row planes, and the slot plane when slot->flag560 is 0. */
void panelSlotDraw(PanelSlot *slot) {
    void fontQueueColorState(s32 color);
    void scrollBarDraw(GsScreenRect * rect, s32 count, s32 five, s32 start);
    void njStringDraw(u8 * plane);
    void njStringDrawWindow(void *entry);
    void njPlaneInit(u8 * plane);
    void njPlaneSetLevel(u8 * plane, f32 level);
    void njPlaneSetOffset(u8 * plane, f32 x, f32 y);
    void njPlaneSetOrigin(f32 x, f32 y, u8 * plane);
    void njPlaneSetTint(u8 * plane, f32 red, f32 green, f32 blue);
    void njPlaneSubmitGsRecords(u8 * plane);
    s32 seGetChannelHandle(s32 index);
    void xglFontDrawStringScaled(s32 x, s32 y, s32 handle, s32 scale);
    void xglFontFlush(void);
    void xglFontFreeBuffer(void);
    GsScreenRect rectB;
    GsScreenRect rectA;
    s32 rectLeftBase = 0x8D68;
    unsigned char slotPlane[0xC0];
    unsigned char *statePlane;
    unsigned char *decodeBase;
    f32 rightX;
    f32 bottomY;
    s32 channelHandle;
    s32 loopEndValue;
    s32 loopStartValue;

    xglFontFreeBuffer();
    fontQueueColorState(0x80562E2D);
    if (*(s32 *) (*(unsigned char **) gPanelBase + 0x1DBC) == 0) {
        channelHandle = seGetChannelHandle(*(s32 *) (gPanelBase + 0xC) + 5);
        xglFontDrawStringScaled(((s32) slot->pos.x * 0x10 + 0x7078) & 0xFFF8,
                                ((s32) slot->pos.y * 0x10 + 0x7258) & 0xFFF8, channelHandle, 0x10);
    } else if (*(s32 *) (gPanelBase + 0xC4) < 0) {
    } else {
        channelHandle = seGetChannelHandle(*(s32 *) (gPanelBase + 0xC4) + 5);
        xglFontDrawStringScaled(((s32) slot->pos.x * 0x10 + 0x7078) & 0xFFF8,
                                ((s32) slot->pos.y * 0x10 + 0x7258) & 0xFFF8, channelHandle, 0x10);
    }
    statePlane = gPanelBase;
    if (*(s32 *) (statePlane + 0x630) == 0) {
        statePlane += 0x460;
        njPlaneSetTint(statePlane, 128.0f, 128.0f, 128.0f);
        njPlaneSetLevel(statePlane, 128.0f);
    } else {
        if (*(s8 *) (statePlane + 0xD7C) == 3) {
            statePlane += 0x460;
            njPlaneSetTint(statePlane, 0.0f, 0.0f, 0.0f);
            njPlaneSetLevel(statePlane, 115.0f);
        } else {
            statePlane += 0x460;
            njPlaneSetTint(statePlane, 64.0f, 64.0f, 64.0f);
            njPlaneSetLevel(statePlane, 115.0f);
        }
    }
    njPlaneSetTint(gPanelSlotBlock, 27.0f, 28.0f, 32.0f);
    njPlaneSetLevel(gPanelSlotBlock, 115.0f);
    njPlaneDrawBoxBlend(gPanelSlotBlock, 0x22, 0x73312A29, 1);
    decodeBase = gPanelSlotBlock - 0x460;
    if ((*(s32 *) (*(unsigned char **) decodeBase + 0x1DBC) == 0 && *(s32 *) (decodeBase + 0xC) == 8) ||
        (*(s32 *) (*(unsigned char **) decodeBase + 0x1DBC) == 1 && *(s32 *) (decodeBase + 0xC4) == 8)) {
        loopEndValue = slot->loopEnd;
        loopStartValue = slot->loopCount;
        rightX = slot->pos.x + 16.0f + 471.0f;
        bottomY = slot->pos.y + 315.0f + 47.0f;
        rectB.left = (s16) (((s32) slot->pos.x * 0x10) + rectLeftBase);
        rectB.top = (s16) ((s32) slot->pos.y * 0x10 + 0x74E8);
        rectB.right = (s16) (((s32) rightX * 0x10) + 0x6FF8);
        rectB.bottom = (s16) (((s32) bottomY * 0x10) + 0x71F8);
        scrollBarDraw(&rectB, loopEndValue, 0xB, loopStartValue);
        if (slot->flag560 != 0) {
            njStringDrawWindow((unsigned char *) slot + 0x450);
        }
        njStringDraw((unsigned char *) slot + 0xD0);
        njStringDraw((unsigned char *) slot + 0x290);
        xglFontFlush();
    } else {
        loopEndValue = slot->loopEnd;
        loopStartValue = slot->loopCount;
        rightX = slot->pos.x + 16.0f + 471.0f;
        bottomY = slot->pos.y + 194.0f + 47.0f;
        rectA.left = (s16) (((s32) slot->pos.x * 0x10) + rectLeftBase);
        rectA.top = (s16) ((s32) slot->pos.y * 0x10 + 0x74E8);
        rectA.right = (s16) (((s32) rightX * 0x10) + 0x6FF8);
        rectA.bottom = (s16) (((s32) bottomY * 0x10) + 0x71F8);
        scrollBarDraw(&rectA, loopEndValue, 7, loopStartValue);
        njStringDraw((unsigned char *) slot + 0xD0);
        njStringDraw((unsigned char *) slot + 0x290);
        njStringDrawWindow((unsigned char *) slot + 0x450);
        xglFontFlush();
        if (slot->flag560 == 0) {
            njPlaneInit(slotPlane);
            njPlaneSetOffset(slotPlane, slot->pos.x, slot->pos.y);
            njPlaneSetOrigin(487.0f, 241.0f, slotPlane);
            njPlaneSetTint(slotPlane, 0.0f, 0.0f, 0.0f);
            njPlaneSetLevel(slotPlane, 64.0f);
            njPlaneSubmitGsRecords(slotPlane);
        }
    }
}

void planeHostInit(void *header);
void planeHostSetChannelHandle(void *header, s32 kind);
void planeHostSetWordFC(void *header, s32 count);
void planeHostSetLevel(void *header, f32 scale);
void planeHostSetWordE4(void *header, s32 value);
void planeHostSetWordE0(void *header, s32 value);
void seVoiceHeaderSetPosition(void *header, f32 a, f32 b);
void njStringReset(void *entry);
void njStringSetZoom(void *entry, s32 a, s32 b);
void njStringSetFlags(void *string, s32 flags);

void panelBlockInit(PanelBlock *panelBlock) {
    u8 *planeHeader;
    s32 channelHandle;
    s32 i;

    panelBlock->cleared[0] = 0;
    panelBlock->cleared[1] = 0;
    panelBlock->cleared[2] = 0;
    planeHeader = panelBlock->planeHeader;
    planeHostInit(planeHeader);
    channelHandle = seGetChannelHandle(2);
    planeHostSetChannelHandle(planeHeader, channelHandle);
    planeHostSetWordFC(planeHeader, 5);
    planeHostSetLevel(planeHeader, 253.0f);
    planeHostSetWordE4(planeHeader, 0xE);
    planeHostSetWordE0(planeHeader, 0x12);
    seVoiceHeaderSetPosition(planeHeader, 10.0f, 2.0f);
    for (i = 0; i < 5; i++) {
        njStringReset(panelBlock->stringEntries[i]);
        njStringSetZoom(panelBlock->stringEntries[i], 0xE, 0xE);
        njStringSetFlags(panelBlock->stringEntries[i], 0xC);
    }
    panelBlock->trailer = 0;
}

void vec2SetSize(PanelVec2 *vec, f32 x, f32 y) {
    vec->x = x;
    vec->y = y;
}

typedef struct PanelVoiceScratch {
    s32 unused; /* +0x00 */
    s32 kind;   /* +0x04 */
    unsigned char unmodeled_008[0x14 - 0x08];
    s32 value; /* +0x14 */
    unsigned char unmodeled_018[200 - 0x18];
} PanelVoiceScratch;

extern const char gPanelUnknownLabel[];
s32 decodeCounterGetEnd(void *counter);
s32 decodeCounterGetStart(void *counter);
void njStringSetColor(void *string, s32 red, s32 green, s32 blue);

/* Counts the filled slots of the slot list (the words at +0xCF4 of the state word) into block->cleared[2] and
 * refreshes the five string entries of block with the counter text and colour of each slot. */
void panelSlotStringsRefresh(void *blockRecord) {
    PanelBlock *panelBlock = (PanelBlock *) blockRecord;
    PanelVoiceScratch voiceScratch[5];
    s32 slotValues[5];
    unsigned char *slotCursor;
    unsigned char *slotList;
    s32 i;
    s32 firstSlot;

    memset(slotValues, 0, sizeof(slotValues));
    panelBlock->cleared[2] = 0;
    slotList = gPanelBase;
    slotList += 0xCF4;
    i = 0;
    firstSlot = *(s32 *) slotList;
    slotCursor = slotList;
    if (firstSlot >= 0) {
        do {
            i += 1;
            slotCursor += 4;
            panelBlock->cleared[2] += 1;
        } while (i < 11 && *(s32 *) slotCursor >= 0);
    }
    for (i = 0; i < 5; i++) {
        slotValues[i] = panelDecode.slots[i + decodeCounterGetStart(panelDecode.counters[0])];
        if (slotValues[i] < 0) {
            njStringSetCounter(panelBlock->stringEntries[i], 0);
        } else {
            seVoiceThresholdsLoad(&voiceScratch[i], panelDecode.setup->voices[slotValues[i]].id,
                                  panelDecode.setup->voices[slotValues[i]].threshold);
            if (*(s32 *) ((u8 *) panelDecode.setup + 0x1D90) != 0 &&
                i + decodeCounterGetStart(panelDecode.counters[0]) == 0) {
                njStringSetCounter(panelBlock->stringEntries[i], seGetChannelHandle(0x33));
            } else if (D_00402858[voiceScratch[i].kind] & 0xE) {
                njStringSetCounter(panelBlock->stringEntries[i], voiceScratch[i].value);
            } else {
                njStringSetCounter(panelBlock->stringEntries[i], (s32) gPanelUnknownLabel);
            }
            if (panelBlock->trailer != 0) {
                if (i == decodeCounterGetEnd(panelDecode.counters[0])) {
                    if (D_00402858[voiceScratch[i].kind] & 0xE) {
                        njStringSetColor(panelBlock->stringEntries[i], 0xBA, 0xF7, 0xEC);
                    } else {
                        njStringSetColor(panelBlock->stringEntries[i], 0x32, 0x32, 0x32);
                    }
                } else if (D_00402858[voiceScratch[i].kind] & 0xE) {
                    njStringSetColor(panelBlock->stringEntries[i], 0x65, 0x65, 0x65);
                } else {
                    njStringSetColor(panelBlock->stringEntries[i], 0x32, 0x32, 0x32);
                }
            } else if (D_00402858[voiceScratch[i].kind] & 0xE) {
                njStringSetColor(panelBlock->stringEntries[i], 0x65, 0x65, 0x65);
            } else {
                njStringSetColor(panelBlock->stringEntries[i], 0x32, 0x32, 0x32);
            }
        }
    }
}

void seVoiceHeaderDraw(void *header);
s32 fontQueueDepthTest(s32 depth);
s32 sineWaveValue32(void);
void xglFontFlush(void);
void xglFontFreeBuffer(void);
void njStringDraw(u8 *plane);
void scrollBarDraw(GsScreenRect *rect, s32 count, s32 five, s32 start);
void fontQueueRectTwoColors();
void njPlaneSetOffset(u8 *plane, f32 x, f32 y);
void njPlaneSetOrigin(f32 x, f32 y, u8 *plane);
void njPlaneSubmitGsRecords(u8 *plane);

/* Draws one panel block: its plane header, the highlight bars over the current row (when trailer != 0 and cleared[2] > 0),
 * the five string entries, the list rectangle and, when trailer == 0, the background plane. */
void panelBlockDraw(PanelBlock *panelBlock) {
    GsScreenRect highlightRect;
    GsScreenRect listRect;
    u8 plane[0xC0];
    f32 *layoutEntry;
    PanelVec2 *blockOrigin;
    u8 *stringRecord;
    s32 i;
    s32 savedColourIndex;
    s32 counterEnd;
    s32 pulseColour;
    s32 counterStart;
    s32 rowCount;
    f32 layoutX;
    f32 layoutY;

    seVoiceHeaderDraw(panelBlock->planeHeader);
    if (panelBlock->trailer != 0 && panelBlock->cleared[2] > 0) {
        counterEnd = decodeCounterGetEnd(gPanelListCounter);
        savedColourIndex = xglFontGetColorIndex();
        fontQueueDepthTest(0);
        layoutX = gPanelLayoutValues[4];
        layoutEntry = (f32 *) ((u8 *) gPanelLayoutValues + (counterEnd << 3));
        layoutY = layoutEntry[5];
        highlightRect.left = ((s32) layoutX << 4) + 0x6FF8;
        highlightRect.top = ((s32) layoutY << 4) + 0x71F8;
        highlightRect.right = ((s32) (layoutX + 64.0f) << 4) + 0x6FF8;
        highlightRect.bottom = ((s32) (layoutY + 20.0f) << 4) + 0x71F8;
        xglFontSetColorIndex(0xFFFFF0);
        pulseColour = (s32) (((long long) ((((unsigned int) sineWaveValue32() >> 1) & 0xFF) + 0x2A) << 24) |
                        0xE3FF5FLL);
        fontQueueRectTwoColors(&highlightRect, 0xE3FF5F, pulseColour, 0x101);
        highlightRect.left = ((s32) gPanelLayoutValues[4] << 4) + 0x73F8;
        highlightRect.right = ((s32) (gPanelLayoutValues[4] + 253.0f) << 4) + 0x6FF8;
        pulseColour = (s32) (((long long) ((((unsigned int) sineWaveValue32() >> 1) & 0xFF) + 0x2A) << 24) |
                        0xE3FF5FLL);
        fontQueueRectTwoColors(&highlightRect, pulseColour, 0xE3FF5F, 0x101);
        xglFontSetColorIndex(savedColourIndex);
    }
    stringRecord = (u8 *) panelBlock->stringEntries;
    for (i = 4; i >= 0; i--) {
        njStringDraw(stringRecord);
        stringRecord += 0x100;
    }
    xglFontFreeBuffer();
    counterStart = decodeCounterGetStart(gPanelListCounter);
    blockOrigin = (PanelVec2 *) panelBlock;
    rowCount = panelBlock->cleared[2];
    listRect.left = ((s32) blockOrigin->x << 4) + 0x7FC8;
    listRect.top = ((s32) blockOrigin->y << 4) + 0x71F8;
    listRect.right = ((s32) (blockOrigin->x + 253.0f + 13.0f) << 4) + 0x6FF8;
    listRect.bottom = ((s32) (blockOrigin->y + 118.0f) << 4) + 0x71F8;
    if (rowCount < 5) {
        rowCount = 5;
    }
    scrollBarDraw(&listRect, rowCount, 5, counterStart);
    xglFontFlush();
    if (panelBlock->trailer == 0) {
        njPlaneInit(plane);
        njPlaneSetOffset(plane, blockOrigin->x, blockOrigin->y);
        njPlaneSetOrigin(269.0f, 115.0f, plane);
        njPlaneSetTint(plane, 0.0f, 0.0f, 0.0f);
        njPlaneSetLevel(plane, 64.0f);
        njPlaneSubmitGsRecords(plane);
    }
}

void panelOuterClear(s32 *outerCleared) {
    outerCleared[0] = 0;
    outerCleared[1] = 0;
    outerCleared[2] = 0;
}

void vec2SetOffset(PanelVec2 *vec, f32 x, f32 y) {
    vec->x = x;
    vec->y = y;
}

typedef unsigned long long u64;

typedef struct GsQueueRecord {
    u64 registerValue;
    u64 registerAddress;
} GsQueueRecord;

u64 __fixunssfdi(float value);
s32 jpegDecodeIsDone(void);
void nmlPacketGsInit(void);
void xglDirectQueueSubmitRef(void);
extern GsQueueRecord *xglDirectQueueBuffer;
extern s32 xglDirectQueueCount;

/* Writes the GS register queue records of the panel box at point (the box rectangles and their colours and vertices)
 * into xglDirectQueueBuffer and submits them. */
void panelBoxSubmitGs(PanelVec2 *point) {
    GsQueueRecord *writeCursor;
    s32 red;
    s32 green;
    s32 blue;
    s32 tailValue;
    GsQueueRecord *queueWriteStart;
    s32 queueStartIndex;
    f32 pointX;
    f32 pointY;
    u64 rgbaq;
    u64 colourPair;
    u64 tailRgbaq;
    u64 redQ;
    u64 packedX;
    u64 packedY;
    u64 packedXRight;
    u64 packedYOffset20;
    u64 packedYOffset114;
    u64 packedYOffset134;

    nmlPacketGsInit();
    queueStartIndex = xglDirectQueueCount;
    writeCursor = &xglDirectQueueBuffer[queueStartIndex];
    queueWriteStart = writeCursor;
    writeCursor->registerValue = 0x01BF000001FF0000ULL;
    writeCursor->registerAddress = 0x40;
    writeCursor++;
    writeCursor->registerValue = 0x30003;
    writeCursor->registerAddress = 0x47;
    writeCursor++;
    writeCursor->registerValue = 1;
    writeCursor->registerAddress = 0x46;
    writeCursor++;
    writeCursor->registerValue = (0x80ULL << 32) | 0x44;
    writeCursor->registerAddress = 0x42;
    writeCursor++;
    writeCursor->registerValue = 5;
    writeCursor->registerAddress = 8;
    writeCursor++;
    if (jpegDecodeIsDone() != 0) {
        tailValue = 128;
        green = 128;
        blue = 128;
        red = 128;
        writeCursor->registerValue = (((6ULL << 16) | 0x2011) << 16) | 0x3800;
        writeCursor->registerAddress = 6;
        writeCursor++;
        writeCursor->registerValue = 0x15C;
        writeCursor->registerAddress = 0;
        writeCursor++;
    } else {
        tailValue = 115;
        green = 32;
        blue = 32;
        red = 32;
        writeCursor->registerValue = 0x14C;
        writeCursor->registerAddress = 0;
        writeCursor++;
    }
    colourPair = ((u64) blue << 16) | ((u64) green << 8);
    pointX = point->x;
    rgbaq = (u64) red | colourPair | (0x8000ULL << 17);
    writeCursor->registerValue = rgbaq;
    writeCursor->registerAddress = 1;
    writeCursor++;
    writeCursor->registerValue = 0;
    writeCursor->registerAddress = 3;
    writeCursor++;
    packedX = __fixunssfdi((pointX + 1792.0f) * 16.0f);
    pointY = point->y;
    packedY = __fixunssfdi((pointY + 1824.0f) * 16.0f) << 16;
    writeCursor->registerValue = packedX | packedY | 0xFFFF0000000000ULL;
    writeCursor->registerAddress = 0xD;
    writeCursor++;
    writeCursor->registerValue = rgbaq;
    writeCursor->registerAddress = 1;
    writeCursor++;
    writeCursor->registerValue = 0xD30;
    writeCursor->registerAddress = 3;
    writeCursor++;
    packedXRight = __fixunssfdi((pointX + 211.0f + 1792.0f) * 16.0f);
    writeCursor->registerValue = packedXRight | packedY | 0xFFFF0000000000ULL;
    writeCursor->registerAddress = 0xD;
    writeCursor++;
    redQ = (u64) red | (0x8000ULL << 17);
    tailRgbaq = redQ | colourPair | ((u64) tailValue << 24);
    writeCursor->registerValue = tailRgbaq;
    writeCursor->registerAddress = 1;
    writeCursor++;
    writeCursor->registerValue = 0x01400000;
    writeCursor->registerAddress = 3;
    writeCursor++;
    packedYOffset20 = __fixunssfdi((pointY + 20.0f + 1824.0f) * 16.0f) << 16;
    writeCursor->registerValue = packedX | packedYOffset20 | 0xFFFF0000000000ULL;
    writeCursor->registerAddress = 5;
    writeCursor++;
    writeCursor->registerValue = tailRgbaq;
    writeCursor->registerAddress = 1;
    writeCursor++;
    writeCursor->registerValue = 0x01400D30;
    writeCursor->registerAddress = 3;
    writeCursor++;
    writeCursor->registerValue = packedXRight | packedYOffset20 | 0xFFFF0000000000ULL;
    writeCursor->registerAddress = 5;
    writeCursor++;
    writeCursor->registerValue = tailRgbaq;
    writeCursor->registerAddress = 1;
    writeCursor++;
    writeCursor->registerValue = 0x01400000;
    writeCursor->registerAddress = 3;
    writeCursor++;
    writeCursor->registerValue = packedX | packedYOffset20 | 0xFFFF0000000000ULL;
    writeCursor->registerAddress = 0xD;
    writeCursor++;
    writeCursor->registerValue = tailRgbaq;
    writeCursor->registerAddress = 1;
    writeCursor++;
    writeCursor->registerValue = 0x01400D30;
    writeCursor->registerAddress = 3;
    writeCursor++;
    writeCursor->registerValue = packedXRight | packedYOffset20 | 0xFFFF0000000000ULL;
    writeCursor->registerAddress = 0xD;
    writeCursor++;
    writeCursor->registerValue = tailRgbaq;
    writeCursor->registerAddress = 1;
    writeCursor++;
    writeCursor->registerValue = 0x07200000;
    writeCursor->registerAddress = 3;
    writeCursor++;
    packedYOffset114 = __fixunssfdi((pointY + 114.0f + 1824.0f) * 16.0f) << 16;
    writeCursor->registerValue = packedX | packedYOffset114 | 0xFFFF0000000000ULL;
    writeCursor->registerAddress = 5;
    writeCursor++;
    writeCursor->registerValue = tailRgbaq;
    writeCursor->registerAddress = 1;
    writeCursor++;
    writeCursor->registerValue = 0x07200D30;
    writeCursor->registerAddress = 3;
    writeCursor++;
    writeCursor->registerValue = packedXRight | packedYOffset114 | 0xFFFF0000000000ULL;
    writeCursor->registerAddress = 5;
    writeCursor++;
    writeCursor->registerValue = tailRgbaq;
    writeCursor->registerAddress = 1;
    writeCursor++;
    writeCursor->registerValue = 0x07200000;
    writeCursor->registerAddress = 3;
    writeCursor++;
    writeCursor->registerValue = packedX | packedYOffset114 | 0xFFFF0000000000ULL;
    writeCursor->registerAddress = 0xD;
    writeCursor++;
    writeCursor->registerValue = tailRgbaq;
    writeCursor->registerAddress = 1;
    writeCursor++;
    writeCursor->registerValue = 0x07200D30;
    writeCursor->registerAddress = 3;
    writeCursor++;
    writeCursor->registerValue = packedXRight | packedYOffset114 | 0xFFFF0000000000ULL;
    writeCursor->registerAddress = 0xD;
    writeCursor++;
    writeCursor->registerValue = rgbaq;
    writeCursor->registerAddress = 1;
    writeCursor++;
    writeCursor->registerValue = 0x08600000;
    writeCursor->registerAddress = 3;
    writeCursor++;
    packedYOffset134 = __fixunssfdi((pointY + 134.0f + 1824.0f) * 16.0f) << 16;
    writeCursor->registerValue = packedX | packedYOffset134 | 0xFFFF0000000000ULL;
    writeCursor->registerAddress = 5;
    writeCursor++;
    writeCursor->registerValue = rgbaq;
    writeCursor->registerAddress = 1;
    writeCursor++;
    writeCursor->registerValue = 0x08600D30;
    writeCursor->registerAddress = 3;
    writeCursor++;
    writeCursor->registerValue = packedXRight | packedYOffset134 | 0xFFFF0000000000ULL;
    writeCursor->registerAddress = 5;
    writeCursor++;
    xglDirectQueueCount =
        xglDirectQueueCount + (((unsigned int) writeCursor - (unsigned int) queueWriteStart) >> 4);
    xglDirectQueueSubmitRef();
}

void njPlaneSetTintWord(u8 *plane, unsigned long long color);
void njPlaneDrawBoxBlend();
void jpegSetDefaultMode(void);
void panelBoxSubmitGs(PanelVec2 *point);
void xglFontDrawRightAlignedHalfCell(s32 baseX, s32 baseY, s32 text, s32 scale);

/* Draws the panel's cell label at point. While gPanelJpegPending is set it only draws the jpeg progress box (or, once the jpeg
 * is decoded, resets the mode and draws the panel box through panelBoxSubmitGs); otherwise it draws the box and the
 * right-aligned channel 0xF label. */
void panelCellLabelDraw(PanelVec2 *point) {
    u8 plane[0xC0];
    s32 cellY;
    s32 cellX;
    s32 labelHandle;

    njPlaneInit(plane);
    njPlaneSetOffset(plane, point->x, point->y);
    njPlaneSetOrigin(211.0f, 134.0f, plane);
    njPlaneSetTintWord(plane, 0x73221E1D);
    if (*(s32 *) gPanelJpegPending != 0) {
        if (jpegDecodeIsDone() != 0) {
            jpegSetDefaultMode();
            panelBoxSubmitGs(point);
        } else {
            njPlaneDrawBoxBlend(plane, 0x22, 0x73312A29, 1);
        }
        return;
    }
    njPlaneDrawBoxBlend(plane, 0x22, 0x73312A29, 1);
    cellX = ((s32) gPanelLayoutValues[14] << 4) + 0x7688;
    cellY = ((s32) gPanelLayoutValues[15] << 4) + 0x7628;
    xglFontFreeBuffer();
    fontQueueColorState(0x80562E2D);
    labelHandle = seGetChannelHandle(0xF);
    xglFontDrawRightAlignedHalfCell(cellX & 0xFFF8, cellY & 0xFFF8, labelHandle, 16);
}

void panelRecordInit(void *block);
void panelBlockInit(PanelBlock *panelBlock);

void panelLayoutInit(void) {
    panelRecordInit(gPanelData);
    vec2SetPosition(&panelData.origin, gPanelLayoutValues[0], gPanelLayoutValues[1]);
    panelBlockInit(&panelData.inner);
    vec2SetSize((PanelVec2 *) &panelData.inner, gPanelLayoutValues[2], gPanelLayoutValues[3]);
    panelOuterClear(panelData.outerCleared);
    vec2SetOffset((PanelVec2 *) panelData.outerCleared, gPanelLayoutValues[14], gPanelLayoutValues[15]);
}

void njStringSetPosition(u8 *string, f32 x, f32 y);
void njStringSetPositionB(u8 *string, f32 x, f32 y);
void planeHostSetOffset(void *header, f32 x, f32 y);
void seVoiceHeaderSetPlane(void *header);

/* Places the planes and strings of the panel frame relative to the lead position of the panel record, the five list
 * string positions from gPanelLayoutValues, and the line span of the list (11 or 7 rows by the status latch). */
void panelFramePlace(void) {
    PanelRecord *panelRecord;
    u8 *frameBase;
    u8 *panelWord;
    s32 i;

    frameBase = gPanelBase + sizeof(PanelLead);
    panelRecord = (PanelRecord *) gPanelBase;
    njPlaneSetOffset(frameBase, panelRecord->lead.x, panelRecord->lead.y);
    njPlaneSetOffset(frameBase + 0x1C0, panelRecord->lead.x + 413.0f, panelRecord->lead.y);
    njPlaneSetOffset(frameBase + 0x380, panelRecord->lead.x, panelRecord->lead.y + 47.0f);
    njStringSetPosition(frameBase + 0xC0, panelRecord->lead.x + 9.0f, panelRecord->lead.y + 22.0f);
    njStringSetPosition(frameBase + 0x280, panelRecord->lead.x + 424.0f, panelRecord->lead.y + 13.0f);
    njStringSetPositionB(frameBase + 0x440, panelRecord->lead.x + 8.0f, panelRecord->lead.y + 9.0f + 47.0f);
    planeHostSetOffset(frameBase + 0x5F0, ((PanelVec2 *) panelRecord->frame.object)->x,
                       ((PanelVec2 *) panelRecord->frame.object)->y);
    seVoiceHeaderSetPlane(frameBase + 0x5F0);
    for (i = 0; i < 5; i++) {
        njStringSetPosition(gPanelBase + 0x7D0 + i * 0x100, gPanelLayoutValues[2 * i + 4],
                            gPanelLayoutValues[2 * i + 5]);
    }
    panelWord = gPanelBase;
    if (((s8 *) panelWord)[0xD7D] != 0) {
        njPlaneSetOrigin(471.0f, 315.0f, panelWord + 0x460);
        njStringSetVisibleLineSpan(panelWord + 0x520, 11);
        return;
    }
    njPlaneSetOrigin(471.0f, 194.0f, panelWord + 0x460);
    njStringSetVisibleLineSpan(panelWord + 0x520, 7);
}

void panelSlotDraw();
void panelBlockDraw(PanelBlock *block);
void panelCellLabelDraw(PanelVec2 *point);

void panelDrawFrame(void)
{
    u8 *frame;
    GsScreenRect rect;
    f32 y;
    f32 x;
    s32 right;
    s32 bottom;
    PanelRecord *panel;

    frame = gPanelFrame;
    njPlaneDrawBoxBlend(frame, 0x22, 0x73201C1B, 0);
    panel = (PanelRecord *) (frame - sizeof(PanelLead));
    njPlaneDrawBoxBlend(panel->frame.second, 0x22, 0x73201C1B, 0);
    x = panel->lead.x + 4.0f;
    y = panel->lead.y + 4.0f;
    right = (((s32) (x + 406.0f)) * 0x10) + 0x6FF8;
    bottom = (((s32) (y + 18.0f)) * 0x10) + 0x71F8;
    rect.left = (((s32) x) * 0x10) + 0x6FF8;
    rect.top = (((s32) y) * 0x10) + 0x71F8;
    rect.right = right;
    rect.bottom = bottom;
    fontQueueRectTwoColors(&rect.left, 0x5A402C2C, 0x402C2C, 0x101);
    if (panel->frame.collapsed != 0)
    {
        panelSlotDraw(&panel->lead.x);
        return;
    }
    panelSlotDraw(&panel->lead.x);
    panelBlockDraw(panel->frame.object);
    panelCellLabelDraw(panel->frame.slot);
}

unsigned short xglGetLanguageCode(char *dest);
char *strcpy(char *dest, const char *src);

/* The state block of gPanelBase: the state word at +0x8, the three image values at +0x1C. */
typedef struct PanelStateWords {
    s32 unmodeled_000[2];
    s32 state;
    unsigned char unmodeled_00C[0x10];
    s32 values[3];
} PanelStateWords;

/* Builds the jpeg path of the current panel image into dest: the path prefix, the language code, the image name prefix,
 * the number of the state's image value and the .jpg suffix. */
void panelJpegPathBuild(char *pathBuffer) {
    const char *pathPrefix;
    const char *middlePath = gPanelJpegBaseName;
    char languageCode[4];
    char numberText[10];
    u8 panelStateBits;
    s32 valueSlot;
    s32 imageValue;

    pathPrefix = gPanelJpegDir;
    memset(languageCode, 0, 4);
    memset(numberText, 0, 10);
    xglGetLanguageCode(languageCode);
    panelStateBits = D_00402858[((PanelStateWords *) gPanelBase)->state];
    valueSlot = 0;
    if ((panelStateBits & 4) != 0) {
        valueSlot = 1;
    }
    if ((panelStateBits & 8) != 0) {
        valueSlot = 2;
    }
    imageValue = ((PanelStateWords *) gPanelBase)->values[valueSlot];
    sprintf(numberText, gPanelImageNumberFormat, imageValue);
    strcpy(pathBuffer, pathPrefix);
    strcat(pathBuffer, languageCode);
    strcat(pathBuffer, middlePath);
    strcat(pathBuffer, numberText);
    strcat(pathBuffer, gPanelJpegSuffix);
}


float gPanelLayoutValues[16] = {
    16.0f, 47.0f, 13.0f, 301.0f, 20.0f, 315.0f, 20.0f, 333.0f,
    20.0f, 351.0f, 20.0f, 369.0f, 20.0f, 387.0f, 289.0f, 288.0f
};

const char gPanelIntFormat[4] = "%d";

const char gPanelNoLabel[4] = "No.";

const char gPanelUnknownLabel[4] = "?" "?" "?";

const float D_00550FC0[1] = { 1.7f };

/* .bss, autobss: the uninitialized data of this file, in address order. */
