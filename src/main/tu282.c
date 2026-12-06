#include "common.h"
#include "main/tu282.h"
#include "main/xenoActor.h"
#include "main/tu278.h"
#include "main/tu007.h"
#include "main/tu158.h"

/* .rodata: the named constants that precede the literal of moviePlayLocalized in address order. */
const unsigned char D_00530EB0[24] = "$colc0c0c0;$bg1;%04d";

/* JP: $col2000c0;▽
 * EN: Down-pointing triangle marker (cursor), colour tag $col2000c0; */
const unsigned char D_00530EC8[16] = "$col2000c0;\xa2" "\xa6" "";

/* JP: $col2000c0;△
 * EN: Up-pointing triangle marker (cursor), colour tag $col2000c0; */
const unsigned char D_00530ED8[16] = "$col2000c0;\xa2" "\xa4" "";

const unsigned char D_00530EE8[16] = "ScaleReserve";

const unsigned char D_00530EF8[16] = "HearReserve";

const unsigned char D_00530F08[16] = "NpclenGet";

const unsigned char D_00530F18[8] = "KeyWait";

const unsigned char D_00530F20[8] = "MsgWait";

const unsigned char D_00530F28[8] = "Exit";

const unsigned char D_00530F30[8] = "Slot";

const unsigned char D_00530F38[8] = "DebSlot";

const unsigned char D_00530F40[8] = "EvtEnd";

const unsigned char D_00530F48[8] = "EvtScr";

const unsigned char D_00530F50[8] = "EvtMsg";

const unsigned char D_00530F58[16] = "PosReserve";

const unsigned char D_00530F68[16] = "SelResult";

const unsigned char D_00530F78[8] = "Think";

const unsigned char D_00530F80[8] = "extalk";

const unsigned char D_00530F88[56] = {
    116, 97, 108, 107, 0, 0, 0, 0,
    11, 25, 2, 13, 2, 12, 56, 56,
    112, 15, 68, 1, 255, 36, 115, 104,
    97, 100, 111, 119, 43, 48, 44, 43,
    50, 44, 48, 48, 48, 48, 48, 48,
    59, 36, 112, 114, 111, 112, 49, 59,
    0, 0, 0, 0, 0, 0, 0, 0
};

/* JP: <s0>%s%s:\n\014誓\300%s%s%s\014誓\300%s
 * EN: subtitle header <s0>%s%s: newline, glyph mark, %s%s%s, glyph mark, %s */
const unsigned char D_00530FC0[32] = "<s0>%s%s:\\n\x0c" "\xc0" "\xc0" "\xc0" "%s%s%s\x0c" "\xc0" "\xc0" "\xc0" "%s";

const unsigned char D_00530FE0[16] = "$col509030;";

const unsigned char D_00530FF0[16] = "$col404080;";

/* JP: <s0>%s%s:\n\014誓\300%s
 * EN: subtitle header <s0>%s%s: newline, glyph mark, %s */
const unsigned char D_00531000[24] = "<s0>%s%s:\\n\x0c" "\xc0" "\xc0" "\xc0" "%s";

/* JP: %s%s\014誓\300
 * EN: %s%s followed by a glyph mark */
const unsigned char D_00531018[16] = "%s%s\x0c" "\xc0" "\xc0" "\xc0" "";

typedef int s32;

void movieSlotsSetForOwner(s32 owner, s32 blendResetMode);
s32 vmArgGet(void *thread, s32 argIndex);
s32 vmKeyedEntryGet();
s32 VM_PLUGIN_CNT_GET();
s32 movieOwnerSlotState(s32 ownerId);
void movieSlotStart(s32 startArg, s32 stepMode, s32 slotParamValue, s32 blendMode);
s32 sbNativeStartOwnedMovie();

/* Script native "Msg" (D_003E4120[0]): argument 1 is the owner key. It starts the keyed movie for that owner; when the owner already has an active slot, its slots are cleared first (movieSlotsSetForOwner). */
s32 sbNativeStartOwnedMovie(void *thread) {
    s32 ownerKey;
    s32 slotParam;
    s32 argCount;

    if (VM_PLUGIN_CNT_GET(thread) < 2 || VM_PLUGIN_CNT_GET(thread) >= 4) {
        return 0;
    }
    ownerKey = vmArgGet(thread, 1);
    argCount = VM_PLUGIN_CNT_GET(thread);
    if (argCount >= 3) {
        slotParam = vmArgGet(thread, 3);
    } else {
        slotParam = 0;
    }
    if (movieOwnerSlotState(ownerKey) == 0) {
        movieSlotStart(ownerKey, vmKeyedEntryGet(thread, vmArgGet(thread, 2)), slotParam, 0);
    } else {
        movieSlotsSetForOwner(ownerKey, 1);
        movieSlotStart(ownerKey, vmKeyedEntryGet(thread, vmArgGet(thread, 2)), slotParam, 1);
    }
    return 1;
}

s32 sbNativeStopOwnedEntries(void *thread) {
    s32 ownerId;

    ownerId = vmArgGet(thread, 1);
    movieSlotsSetForOwner(ownerId, 0);
    return 1;
}

s32 sbNativeQueryOwnedEntry(void *thread, s32 *outOwnedEntryFound) {
    s32 ownedEntryFound;
    s32 ownerId;

    ownerId = vmArgGet(thread, 1);
    ownedEntryFound = movieOwnerSlotState(ownerId);
    if (ownedEntryFound == 1) {
        *outOwnedEntryFound = ownedEntryFound;
    }
    return 1;
}

s32 slotAnyActive(s32 entry);
s32 sceneBit1Get();
s32 movieReleaseOwner(s32 ownerArg);
s32 sbNativeKeyWait();

/* Script native "KeyWait" (D_003E4120[1] tag): sets *outFlag when the keyed entry is active and neither scene bit 1 nor movieReleaseOwner holds. */
s32 sbNativeKeyWait(void *thread, s32 *waitDone) {
    s32 keyedEntry;

    keyedEntry = vmKeyedEntryGet(thread, vmArgGet(thread, 1));
    if (keyedEntry == 0) {
        return 0;
    }
    if (slotAnyActive(keyedEntry) == 0) {
        return 0;
    }
    if (sceneBit1Get() != 0) {
        *waitDone = 1;
    } else if (movieReleaseOwner(keyedEntry) == 0) {
        *waitDone = 1;
    }
    return 1;
}

s32 rgDispModelGetActorId(s32 actorId);

typedef float f32;

s32 sbNativeNpcDistance();

/* Script native "NpclenGet" (D_003E4120[2]): the distance between actor 0 and the actor named by argument 1, times 100. Returns 0 when that actor is missing. */
s32 sbNativeNpcDistance(void *thread) {
    XenoActor *actors[2];
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;

    /* actors[0] is the actor of id 0, actors[1] the actor named by the script argument. */
    actors[0] = (XenoActor *) rgDispModelGetActorId(0);
    actors[1] = (XenoActor *) rgDispModelGetActorId(vmArgGet(thread, 1));
    if (actors[1] == 0) {
        return 0;
    }
    dx = actors[1]->position.x - actors[0]->position.x;
    dy = actors[1]->position.y - actors[0]->position.y;
    dz = actors[1]->position.z - actors[0]->position.z;
    distance = __builtin_sqrtf(dx * dx + dy * dy + dz * dz);
    return (s32) (distance * 100.0f);
}

double dpmul(double a, double b);
float dptofp(double a);
void movieAuxSetA(f32 newValueA);
s32 sbNativeHearReserve();

/* Script native "HearReserve" (D_003E4120[2] tag): argument 1, through dpmul and dptofp, becomes aux value A. */
s32 sbNativeHearReserve(void *thread) {
    float reserveValue;

    reserveValue = vmArgGet(thread, 1);
    movieAuxSetA(dptofp(dpmul(reserveValue, 0.01)));
    return 1;
}

void movieAuxSetB(f32 newValueB);
s32 sbNativeScaleReserve();

/* Script native "ScaleReserve" (D_003E4120[3]): argument 1, through dpmul and dptofp, becomes aux value B. */
s32 sbNativeScaleReserve(void *thread) {
    float reserveValue;

    reserveValue = vmArgGet(thread, 1);
    movieAuxSetB(dptofp(dpmul(reserveValue, 0.01)));
    return 1;
}

s32 moviePlaySetup(s32 path, s32 playMode, s32 channel, s32 playParam);
s32 sbNativeMoviePlay();

/* Script native "Msg" of D_003E4180[0]: argument 1 is the keyed movie entry, argument 2 the play mode, and bits 0 and 1 of argument 3 the channel and the play parameter. */
s32 sbNativeMoviePlay(void *thread, s32 *playStarted) {
    s32 playMode;
    s32 channel;
    s32 playParam;

    playMode = 0;
    channel = 0;
    playParam = 0;
    if (VM_PLUGIN_CNT_GET(thread) <= 0 || VM_PLUGIN_CNT_GET(thread) >= 4) {
        return 0;
    }
    if (VM_PLUGIN_CNT_GET(thread) >= 2) {
        playMode = vmArgGet(thread, 2);
    }
    if (VM_PLUGIN_CNT_GET(thread) >= 3) {
        channel = vmArgGet(thread, 3) & 1;
        playParam = vmArgGet(thread, 3) & 2;
    }
    if (moviePlaySetup(vmKeyedEntryGet(thread, vmArgGet(thread, 1)), playMode, channel, playParam) != 0) {
        *playStarted = 1;
    }
    return 1;
}

s32 func_0026CE08(s32 path, s32 playMode);
s32 vmArgGet();

s32 vmKeyedEntryTestFlag(s32 thread, s32 *testPassFlag) {
    s32 testOperand;
    s32 entryKey;
    s32 keyedEntry;

    testOperand = 0;
    if ((VM_PLUGIN_CNT_GET() <= 0) || (VM_PLUGIN_CNT_GET(thread) >= 3)) {
        return 0;
    }
    if (VM_PLUGIN_CNT_GET(thread) >= 2) {
        testOperand = vmArgGet(thread, 2);
    }
    entryKey = vmArgGet(thread, 1);
    keyedEntry = vmKeyedEntryGet(thread, entryKey);
    if (func_0026CE08(keyedEntry, testOperand) != 0) {
        *testPassFlag = 1;
    }
    return 1;
}

s32 func_0026CE48(s32 path, s32 playMode);

s32 vmKeyedEntryTestFlagAlt(s32 thread, s32 *testPassFlag) {
    s32 testOperand;
    s32 entryKey;
    s32 keyedEntry;

    testOperand = 0;
    if ((VM_PLUGIN_CNT_GET() <= 0) || (VM_PLUGIN_CNT_GET(thread) >= 3)) {
        return 0;
    }
    if (VM_PLUGIN_CNT_GET(thread) >= 2) {
        testOperand = vmArgGet(thread, 2);
    }
    entryKey = vmArgGet(thread, 1);
    keyedEntry = vmKeyedEntryGet(thread, entryKey);
    if (func_0026CE48(keyedEntry, testOperand) != 0) {
        *testPassFlag = 1;
    }
    return 1;
}

void movieLayerPlace();

s32 vmKeyedEntryDispatch(s32 thread) {
    s32 entryKey;
    s32 keyedEntry;

    entryKey = vmArgGet(thread, 1);
    keyedEntry = vmKeyedEntryGet(thread, entryKey);
    movieLayerPlace(keyedEntry);
    return 1;
}

s32 movieSkipPoll();

s32 vmNativeCheckSetDone(s32 unused_arg0, s32 *doneFlag) {
    s32 nativeCheckResult;

    nativeCheckResult = movieSkipPoll();
    if (nativeCheckResult == 0) {
        *doneFlag = 1;
    }
    return nativeCheckResult;
}

void movieAuxSetC(f32, f32);

s32 vmArgSetFloatPair(s32 thread) {
    f32 movieAuxFieldC;
    s32 movieAuxFieldD;

    movieAuxFieldC = vmArgGet(thread, 1);
    movieAuxFieldD = vmArgGet(thread, 2);
    movieAuxSetC(movieAuxFieldC, movieAuxFieldD);
    return 1;
}

s32 movieChannelStart(s32 channel, s32 counterId, s32 moviePath, s32 textSource, s32 textFlagSwitch, s32 holdFrames);
s32 sbNativeEvtMsgPlay();

/* Script native "EvtMsg" (D_003E4180[3]): starts the movie channel movieChannelStart with the channel (argument 1), counter (argument 2), movie path (argument 3), text source (argument 4), text flag switch (argument 5) and hold frames (argument 6). */
s32 sbNativeEvtMsgPlay(void *thread, s32 *channelStarted) {
    s32 moviePath;
    s32 textFlagSwitch;
    s32 holdFrames;
    s32 channel;
    s32 counterId;
    s32 textSource;
    s32 moviePathArg;
    s32 argCount;

    if (VM_PLUGIN_CNT_GET(thread) < 4 || VM_PLUGIN_CNT_GET(thread) >= 7) {
        return 0;
    }
    moviePathArg = vmArgGet(thread, 3);
    moviePath = 0;
    if (moviePathArg != 0) {
        moviePath = vmKeyedEntryGet(thread, vmArgGet(thread, 3));
    }
    argCount = VM_PLUGIN_CNT_GET(thread);
    if (argCount >= 5) {
        textFlagSwitch = vmArgGet(thread, 5);
    } else {
        textFlagSwitch = 0;
    }
    argCount = VM_PLUGIN_CNT_GET(thread);
    if (argCount >= 6) {
        holdFrames = vmArgGet(thread, 6);
    } else {
        holdFrames = 0;
    }
    channel = vmArgGet(thread, 1);
    counterId = vmArgGet(thread, 2);
    textSource = vmKeyedEntryGet(thread, vmArgGet(thread, 4));
    if (movieChannelStart(channel, counterId, moviePath, textSource, textFlagSwitch, holdFrames) != 0) {
        *channelStarted = 1;
    }
    return 1;
}

void movieSwitchSet();

s32 vmKeyedEntrySetSwitch(s32 thread) {
    s32 entryKey;
    s32 keyedEntry;

    entryKey = vmArgGet(thread, 1);
    keyedEntry = vmKeyedEntryGet(thread, entryKey);
    movieSwitchSet(keyedEntry);
    return 1;
}

s32 movieStopAll();

s32 msgPutWait(s32 unused_arg0, s32 *done) {
    if (movieStopAll() == 0) {
        *done = 1;
    }
    return 1;
}

u8 gMovieDebugEditorActive = 0;

signed char gDebugValueDigit = 0;

s16 gDebugValue = 0;

typedef struct MoviePadState {
    u8 unk_00[0x2A];
    unsigned short unk_2A;
    u8 unk_2C[8];
    unsigned short pressed;
} MoviePadState;

extern MoviePadState PadData[];
void xglFontDebugPrintAt(s32 x, s32 y, const unsigned char *fmt, ...);

/* Script native "DebSlot" (D_003E4180[4] tag): a debug value editor on pad 0. The up and down buttons move the digit cursor, left and right add or subtract the digit step, and button 0x20 ends the editor with the value. */
s32 sbNativeDebugValueEdit(void *thread, s32 *runningFlag) {
    s16 digitStep;
    s32 i;

    digitStep = 1;
    if (!gMovieDebugEditorActive) {
        if (VM_PLUGIN_CNT_GET() != 0) {
            gDebugValue = vmArgGet(thread, 1);
        } else {
            gDebugValue = 0;
        }
        gDebugValueDigit = 0;
        gMovieDebugEditorActive = 1;
    }
    if (((PadRecord *) PadData)[0].repeated & 0x8000) {
        if (++gDebugValueDigit >= 4) {
            gDebugValueDigit = 0;
        }
    }
    if (((PadRecord *) PadData)[0].repeated & 0x2000) {
        if (--gDebugValueDigit < 0) {
            gDebugValueDigit = 3;
        }
    }
    for (i = gDebugValueDigit; i != 0; i--) {
        digitStep *= 10;
    }
    if (((PadRecord *) PadData)[0].repeated & 0x1000) {
        gDebugValue += digitStep;
    }
    if (((PadRecord *) PadData)[0].repeated & 0x4000) {
        gDebugValue -= digitStep;
    }
    if (gDebugValue >= 10000) {
        gDebugValue = 0;
    }
    if (gDebugValue < 0) {
        gDebugValue = 9999;
    }
    xglFontDebugPrintAt(230, 200, D_00530EB0, gDebugValue);
    xglFontDebugPrintAt(((3 - gDebugValueDigit) << 4) + 228, 178, D_00530EC8);
    xglFontDebugPrintAt(((3 - gDebugValueDigit) << 4) + 228, 214, D_00530ED8);
    if (((PadRecord *) PadData)[0].pressed & 0x20) {
        gMovieDebugEditorActive = 0;
        return gDebugValue;
    }
    *runningFlag = 1;
    return 1;
}

s32 movieDebugTextSelect(char *text);
s32 sbNativeSlotSelect();

/* Script native "Slot" (D_003E4180[5]): runs the text selector movieDebugTextSelect on the keyed entry; sets *doneFlag and returns 0 when the selector reports -1, otherwise returns its result. */
s32 sbNativeSlotSelect(void *thread, s32 *doneFlag) {
    s32 entryKey;
    s32 keyedEntry;
    s32 nativeResult;

    entryKey = vmArgGet(thread, 1);
    keyedEntry = vmKeyedEntryGet(thread, entryKey);
    nativeResult = movieDebugTextSelect(keyedEntry);
    if (nativeResult == -1) {
        *doneFlag = 1;
        return 0;
    }
    return nativeResult;
}

typedef unsigned char u8;

typedef signed char s8;

/* The flag block at gGameLoopRuntimeStorage (the leading words of the game loop runtime block; include/main/tu118.h views the same words, that header is not included here). */
typedef struct GameLoopRuntime {
    s32 loopFlags;                          /* +0x00 */
} GameLoopRuntime;

/* A movie layer (0x60 bytes): a flags word whose bit 0 enables the layer, the setup kind, the origin and position, the scale, fade and scroll state. */
struct MovieLayerState {
    s32 layerFlags;
    s32 setupKind;
    u8 unmodeled_08[0x8];
    f32 originX;
    f32 originY;
    u8 unmodeled_18[0x8];
    f32 posX;
    f32 posY;
    f32 posZ;
    f32 posW;
    u8 unmodeled_30[0x4];
    f32 scale;
    f32 fadeLevel;
    s32 labelWord0;
    s32 labelWord1;
    s32 id;
    signed char firstRow;
    signed char rowCount;
    signed char middleRow;
    signed char lastRow;
    f32 scroll;
    f32 scrollTarget;
    u8 unmodeled_54[0xC];
};

typedef struct MovieLayerBlock {
    struct MovieLayerState layer00; /* +0x000 */
    u8 unk_060[0x50];
    struct MovieLayerState layerB0; /* +0x0B0 */
    struct MovieLayerState layer110; /* +0x110 */
    u8 unk_170[0x50];
    u8 stateFlags; /* +0x1C0: bit 0 set by the layer setup of moviePlaySetup, cleared on its 0x800 exit */
    u8 unk_1C1[0x0F];
    struct MovieLayerState layer1D0; /* +0x1D0 */
    u8 unk_230[0x50];
    struct MovieLayerState layer280; /* +0x280 */
    u8 unk_2E0[0x80];
    struct MovieLayerState layer360; /* +0x360 */
} MovieLayerBlock;

/* gMovieOverlay: layers at +0x000 and +0x0B0; the sub-blocks at +0x160, +0x174 and +0x188 are passed by address. */
typedef struct MovieOverlayBlock {
    struct MovieLayerState layer00;     /* +0x000 */
    u8 unk_060[0x50];
    struct MovieLayerState layerB0;     /* +0x0B0 */
    u8 unk_110[0x50];
    u8 unk_160[0x14];                   /* +0x160 */
    u8 unk_174[0x14];                   /* +0x174 */
    u8 unk_188[0x14];                   /* +0x188: extent not measured */
} MovieOverlayBlock;

/* One 0xD0-byte slot of effectSlotTable (24 slots): an active word at 0x00, flags at 0x10 (bit 0 enables,
 * bit 2 gates the call on the threshold), a threshold float at 0x48 and an owner word at 0xC0. */
typedef struct MovieSlot {
    s32 active;                         /* +0x00 */
    u8 unk_04[0x0C];
    s32 tagFlags;                          /* +0x10 */
    u8 unk_14[0x34];
    f32 threshold;                      /* +0x48 */
    u8 unk_4C[0x74];
    s32 owner;                          /* +0xC0 */
    u8 unk_C4[0x0C];
} MovieSlot;

typedef struct MovieSlotTable {
    MovieSlot effectSlots[24];
    u8 slotParam[0x18]; /* +0x1380: one byte per slot */
    s8 playFlag;    /* +0x1398 */
    s8 playChannel; /* +0x1399 */
    u8 unk_139A[0x06];
    MovieLayerBlock layerBlock; /* +0x13A0: the layer block that follows the slots in effectSlotTable */
} MovieSlotTable;

/* gMovieAux: three enable bytes and four floats (0x14 bytes). */
typedef struct MovieAuxBlock {
    s8 enabledA;                        /* +0x00 */
    s8 enabledB;                        /* +0x01 */
    u8 enabledC;                        /* +0x02 */
    u8 unk_03;                          /* +0x03 */
    f32 valueA;                         /* +0x04 */
    f32 valueB;                         /* +0x08 */
    f32 valueC;                         /* +0x0C */
    f32 valueD;                         /* +0x10 */
} MovieAuxBlock;

/* The block returned by stateBlockGet: a phase word at 0x314. */
typedef struct MovieStateBlock {
    u8 unk_000[0x314];
    s32 gameState;                          /* +0x314 */
} MovieStateBlock;

/* The request of movieCounterSetValue: a key at 0x18 and a value at 0x1C. */
typedef struct MovieCounterAssignment {
    u8 unk_00[0x18];
    s32 counterId;                            /* +0x18 */
    s32 counterValue;                          /* +0x1C */
} MovieCounterAssignment;

/* One six-word native table entry: a name, a handler, a flag, a second name, a second handler and a second flag. */
typedef struct MovieNativeEntry {
    char *name;
    void *handler;
    s32 flags;
    char *tag;
    void *handler2;
    s32 flags2;
} MovieNativeEntry;

s32 sbNativeStopOwnedEntries();
s32 sbNativeQueryOwnedEntry();
s32 vmKeyedEntryTestFlagAlt();
s32 vmNativeCheckSetDone();
s32 msgPutWait();
s32 vmArgSetFloatPair();
s32 vmKeyedEntrySetSwitch();
s32 sbNativeDebugValueEdit(void *thread, s32 *out);

/* Typed views of the untyped data blobs (their externs stay unsized: a sized one changes the object). */
#define gMovieSlots (*(MovieSlotTable *) effectSlotTable)
#define gMovieLayers (*(MovieLayerBlock *) movieLayerBlock)
#define gMovieOverlay (*(MovieOverlayBlock *) movieOverlayBlock)
#define gMovieAux (*(MovieAuxBlock *) movieAuxBlock)
#define gGameLoopRuntime (*(GameLoopRuntime *) gGameLoopRuntimeStorage)

extern MovieNativeEntry D_003E4120[];
extern MovieNativeEntry D_003E4180[];
extern const unsigned char D_00530F88[];
s32 sbNativeOwnerAdd();

void movieRegisterNatives(void) {
    sbNativeOwnerAdd(D_00530F80, D_003E4120);
    sbNativeOwnerAdd(D_00530F88, D_003E4180);
}

s32 memset();
extern unsigned char effectSlotTable[];
void movieAuxClear(void);
static void movieEffectSlotsClear(void);

/* Clears the movie effect slots and the movie aux block. */
void movieEffectReset(void) {
    movieEffectSlotsClear();
}

/* Clears the movie effect slot table and the movie aux block. */
static void movieEffectSlotsClear(void) {
    memset(effectSlotTable, 0, 0x17B0);
    movieAuxClear();
}

void movieModeToggle(void);
void movieUpdateOverlay();
void movieSlotsSelectNearest(void);
void movieUpdateSlots();
void movieFadeUpdate(void);

void movieUpdateAll(void) {
    movieModeToggle();
    movieUpdateOverlay();
    movieSlotsSelectNearest();
    movieFadeUpdate();
    movieUpdateSlots();
}

extern unsigned char movieSwitchTable[];
s32 movieFadeDraw();

void movieSwitchUpdate(void) {
    movieFadeDraw(movieSwitchTable);
}

typedef struct MovieTextRef {
    unsigned char *text;
} MovieTextRef;

extern MovieTextRef D_005508E0;
s32 blendTweenDraw();
s32 movieStatePhaseIs3(void);
u8 movieModeGet(void);
void xglFontPrint();
void xglFontPrintDirect();
extern unsigned char movieOverlayBlock[];

/* Draws the overlay texts of movieOverlayBlock: the two layer sub-blocks through blendTweenDraw while their layer is enabled, and the debug name line while the game state is phase 3. */
s32 movieOverlayDraw(void) {
    MovieOverlayBlock *overlayBlock = (MovieOverlayBlock *) movieOverlayBlock;
    struct MovieLayerState *layerB0 = &overlayBlock->layerB0;
    unsigned char *debugBlock;

    if (overlayBlock->layer00.layerFlags & 1) {
        blendTweenDraw(overlayBlock->unk_160);
    }
    if (layerB0->layerFlags & 1) {
        blendTweenDraw(overlayBlock->unk_174);
    }
    if (movieStatePhaseIs3()) {
        debugBlock = (unsigned char *) overlayBlock - 5488;
        if (*(short *) (debugBlock + 5474) != 0) {
            D_005508E0.text[12] = debugBlock[5474];
            xglFontPrint(375, 405, 0x00FFFFFF, D_005508E0.text);
            xglFontPrintDirect(messageTextGet(movieModeGet() + 25));
        }
    }
}

void movieLayerShutdown(void) {
    movieEffectSlotsClear();
}

/* kept apart from MovieSlot: the same slot read from +0x10 (tagFlags at +0x00 here), so the field offsets differ. The entry = effectSlotTable + 0x10 + k * 0xD0. */
typedef struct MovieSlotView {
    s32 tagFlags;                       /* +0x00 (effectSlot +0x10) */
    u8 unk_04[0x34];
    f32 threshold;                      /* +0x38 (effectSlot +0x48) */
    u8 unk_3C[0x08];
    s32 stepFlags;                      /* +0x44 (effectSlot +0x54) */
    u8 unk_48[0x68];
    s32 owner;                          /* +0xB0 (effectSlot +0xC0) */
    u8 unk_B4[0xC];
    s32 nextActive;                     /* +0xC0 (next effectSlot +0x00) */
    u8 unk_C4[0xC];
} MovieSlotView;

extern unsigned char movieAuxBlock[];
extern unsigned char effectSlotTable[];
s32 movieSlotFindFree(void);
void effectSlotStart(MovieSlot *slot, s32 startArg);
void textStepInitDefaults(MovieSlotView *view);
void stepStateSetAuxValue(MovieSlotView *view, s32 startArg);
void effectSlotSetLevel(MovieSlot *slot, f32 level);
void stepStateSetup(MovieSlotView *view, s32 stepMode, s32 zero);
void effectSlotSetAlpha(MovieSlot *slot, f32 alpha);
void blendStateSetModeFlag(MovieSlotView *view, s32 blendMode);
s32 memset();

/* Starts a movie slot: takes the first free slot (movieSlotFindFree), starts its effect, sets the level and alpha from the aux block when enabled, applies the blend mode and clears the aux block. */
void movieSlotStart(s32 effectStartArg, s32 stepStateMode, s32 slotParam, s32 blendMode) {
    s32 freeSlotIndex;
    MovieSlot *effectSlot;
    MovieSlotView *slotView;

    freeSlotIndex = movieSlotFindFree();
    if (freeSlotIndex == -1) {
        return;
    }
    effectSlot = &gMovieSlots.effectSlots[freeSlotIndex];
    slotView = (MovieSlotView *) &effectSlot->tagFlags;
    effectSlotStart(effectSlot, effectStartArg);
    textStepInitDefaults(slotView);
    slotView->stepFlags |= 5;
    stepStateSetAuxValue(slotView, effectStartArg);
    gMovieSlots.slotParam[freeSlotIndex] = slotParam;
    if (gMovieAux.enabledA != 0) {
        effectSlotSetLevel(effectSlot, gMovieAux.valueA);
    }
    stepStateSetup(slotView, stepStateMode, 0);
    if (gMovieAux.enabledB != 0) {
        effectSlotSetAlpha(effectSlot, gMovieAux.valueB);
    }
    blendStateSetModeFlag(slotView, blendMode);
    memset(&gMovieAux, 0, 0x14);
}

s32 blendStateResetMode();

void movieSlotsSetForOwner(s32 owner, s32 blendResetMode)
{
  s32 slotTagFlags;
  s32 effectSlotIndex;
  MovieSlot *effectSlot;
  MovieSlotView *effectSlotView;
  effectSlot = gMovieSlots.effectSlots;
  effectSlotView = (MovieSlotView *) &effectSlot->tagFlags;
  for (effectSlotIndex = 0; effectSlotIndex < 24; effectSlotIndex++)
  {
    if (effectSlotView[-1].nextActive != 0)
    {
      slotTagFlags = effectSlotView->tagFlags;
      if ((slotTagFlags & 1) && (owner == effectSlotView->owner))
      {
        if (!(slotTagFlags & 4) || !(effectSlotView->threshold < 1.0f))
        {
          blendStateResetMode(effectSlotView, blendResetMode);
        }
      }
    }
    effectSlotView++;
  }
}

/* Owner lookup: returns 1 when a tagged effectSlot of ownerId is active without flag 4, -1 when only flagged ones match, and 0 when none does. */
s32 movieOwnerSlotState(s32 ownerId) {
    s32 ownerState;
    s32 slotIndex;

    ownerState = 0;
    for (slotIndex = 0; slotIndex < 24; slotIndex++) {
        if (gMovieSlots.effectSlots[slotIndex].active != 0) {
            if (gMovieSlots.effectSlots[slotIndex].tagFlags & 1) {
                if (ownerId == gMovieSlots.effectSlots[slotIndex].owner) {
                    if (!(gMovieSlots.effectSlots[slotIndex].tagFlags & 4)) {
                        return 1;
                    }
                    ownerState = -1;
                }
            }
        }
    }
    return ownerState;
}

typedef struct DispModelHeader {
    u8 unk_00[0x08];
    s32 modelFlags; /* +0x08 */
} DispModelHeader;

extern unsigned char gGameLoopRuntimeStorage[];
DispModelHeader *RgDispModelFindByKey(s32 key);
s32 movieTakeCurrentIndexByName();
void seVoiceStartDefault(unsigned int voice);
void Vibration_Set_Strong(u8 startValue, u8 endValue, s32 framesTotal);

/* Releases the tagged slots of the owner key found for ownerArg (movieTakeCurrentIndexByName), unless game loop flag 0x8 or the model flag 0x2 blocks it; then it plays SE 0x17 with a strong vibration. Returns 0 when blocked, else 1. */
s32 movieReleaseOwner(s32 ownerArg) {
    DispModelHeader *model;
    s32 ownerKey;
    s32 slotIndex;
    s32 releaseResult;
    MovieSlotView *view;
    MovieSlot *slotArray;

    model = RgDispModelFindByKey(0);
    releaseResult = 0;
    if (gGameLoopRuntime.loopFlags & 8) {
        return releaseResult;
    }
    if (model != 0 && (model->modelFlags & 2)) {
        return releaseResult;
    }
    releaseResult = movieTakeCurrentIndexByName(&ownerKey, ownerArg);
    if (releaseResult == 0) {
        return 0;
    }
    slotArray = gMovieSlots.effectSlots;
    view = (MovieSlotView *) &slotArray->tagFlags;
    for (slotIndex = 0; slotIndex < 24; slotIndex++) {
        if (view[-1].nextActive != 0) {
            if ((view->tagFlags & 1) && ownerKey == view->owner && !(view->tagFlags & 4)) {
                blendStateResetMode(view, 2);
            }
        }
        view++;
    }
    seVoiceStartDefault(0x17U);
    Vibration_Set_Strong(0x90, 0, 8);
    return 1;
}

s32 moviePlayLayerStart(s32 path, s32 blendMode, s32 playParam);

s32 moviePlaySetup(s32 path, s32 playMode, s32 channel, s32 playParam)
{
  gMovieSlots.playFlag = 0;
  gMovieSlots.playChannel = channel;
  return moviePlayLayerStart(path, (playMode == 0) ? 0 : 0x10, playParam);
}

/* effectSlotTable: the 24 slots, then two bytes at +0x1398 (playFlag, cleared by moviePlaySetup) and +0x1399 (playChannel). */
/* The slot part of effectSlotTable: one 0x13A0-byte block, so the layer block is the next block (gMovieLayers). */
typedef struct MovieSlotBlock {
    MovieSlot effectSlots[24];
    u8 unk_1380[0x18];
    s8 playFlag;    /* +0x1398 */
    s8 playChannel; /* +0x1399 */
    u8 unk_139A[0x06];
} MovieSlotBlock;

extern unsigned char movieLayerBlock[];
void movieTextStepSetup(TextStep *textStep, s32 textSource, s32 textMode);
void stepStateMarkStarted(TextStep *textStep, s32 mode);

/* Starts a movie in the layer block: its text step is set up unless bit 0 of stateFlags is set, the layer after it gets its tags when playParam is set, and the 0x800 exit clears the bit again. */
s32 moviePlayLayerStart(s32 path, s32 blendMode, s32 playParam) {
    TextStep *textStep;
    MovieSlotTable *slotTable;

    if (!(gMovieSlots.layerBlock.stateFlags & 1)) {
        textStep = (TextStep *) &gMovieSlots.layerBlock;
        if (!(textStep->statusBits & 1)) {
            movieTextStepSetup(textStep, path, blendMode);
            blendStateSetModeFlag(&textStep->statusBits, 0);
        } else {
            stepStateResetToPending(textStep);
            movieTextStepSetup(textStep, path, blendMode);
            stepStateMarkStarted(textStep, 0);
        }
        if (playParam != 0) {
            textStep = (TextStep *) &gMovieLayers;
            stepStateSetFirstTag(textStep, 0x6E2F2F2F);
            stepStateSetSecondTag(textStep, 0x78744D4F);
        }
        gMovieSlots.layerBlock.stateFlags |= 1;
    }
    if (!(((TextStep *) &gMovieLayers)->statusBits & 0x800)) {
        return 1;
    }
    slotTable = (MovieSlotTable *) ((MovieSlotBlock *) &gMovieLayers - 1);
    slotTable->layerBlock.stateFlags &= 0xFE;
    return 0;
}

typedef struct MovieAuxBlockAlt {
    u8 enabledA; /* +0x00 */
    u8 enabledB; /* +0x01 */
    s8 enabledC; /* +0x02 */
    u8 unk_03;   /* +0x03 */
    f32 valueA;  /* +0x04 */
    f32 valueB;  /* +0x08 */
    f32 valueC;  /* +0x0C */
    f32 valueD;  /* +0x10 */
} MovieAuxBlockAlt;

#define gMovieAuxAlt (*(MovieAuxBlockAlt *) movieAuxBlock)

unsigned char D_0055C688[8];
void stepStateSetOrigin(TextStep *textStep, f32 originX, f32 originY);
void stepStateFetchOffset(f32 *offsetX, f32 *offsetY, TextStep *textStep);
void movieOriginRemap(f32 *dst, f32 *src);

/* Sets up one text step for the movie path textSource: text flags 0x108 | textMode, the step setup, the origin from the aux block (or from movieOriginRemap when D_0055C688 is set), then the aux block is cleared. */
void movieTextStepSetup(TextStep *textStep, s32 textSource, s32 textMode) {
    f32 offset[2];
    f32 origin[2];

    textStepInitDefaults(textStep);
    textMode |= 0x108;
    textStep->textFlags |= textMode;
    stepStateSetup(textStep, textSource, 0);
    stepStateFetchOffset(&offset[0], &offset[1], textStep);
    if (gMovieAuxAlt.enabledC != 0) {
        stepStateSetOrigin(textStep, gMovieAuxAlt.valueC, gMovieAuxAlt.valueD);
    } else if (((s8 *) D_0055C688)[0] != 0) {
        movieOriginRemap(origin, offset);
        stepStateSetOrigin(textStep, origin[0], origin[1]);
    }
    memset(&gMovieAuxAlt, 0, 0x14);
}

unsigned char D_0055C9F0[176];
void stepStateSetHold(TextStep *textStep, s32 frames);
void movieSubtitleShow(unsigned char *textSource);

/* Shows the subtitle path textSource in the fixed text step D_0055C9F0 at origin (20, 20) for 90 frames. */
void movieSubtitleShow(unsigned char *textSource) {
    TextStep *textStep;

    textStep = (TextStep *) D_0055C9F0;
    textStepInitDefaults(textStep);
    textStep->textFlags |= 0x84;
    stepStateSetup(textStep, (s32) textSource, 0);
    stepStateSetOrigin(textStep, 20.0f, 20.0f);
    stepStateSetHold(textStep, 90);
    blendStateSetModeFlag(&textStep->statusBits, 0);
}

void movieAuxSetA(f32 newValueA)
{
  f32 storedValueA;
  storedValueA = newValueA;
  gMovieAux.enabledA = 1;
  gMovieAux.valueA = storedValueA;
}

void movieAuxSetB(f32 newValueB)
{
  f32 storedValueB;
  storedValueB = newValueB;
  gMovieAux.enabledB = 1;
  gMovieAux.valueB = storedValueB;
}

void movieAuxSetC(f32 newValueC, f32 newValueD)
{
  f32 storedValueC;
  f32 storedValueD;
  storedValueC = newValueC;
  gMovieAux.enabledC = 1;
  storedValueD = newValueD;
  gMovieAux.valueC = storedValueC;
  gMovieAux.valueD = storedValueD;
}

/* Plays the movie path with playFlag 1 (channel 1); mode 64, or 80 when playMode is set.
 * kept: the unconditional first store of mode decides the emitted code (removing it is NOTSTRICT). */
s32 func_0026CE08(s32 path, s32 playMode) {
    s32 mode;

    mode = 64;
    if (playMode == 0) {
        mode = 64;
    } else {
        mode = 80;
    }
    gMovieSlots.playFlag = 1;
    gMovieSlots.playChannel = 1;
    return moviePlayLayerStart(path, mode, 0);
}

/* Plays the movie path with playFlag 2 (channel 1); mode 128, or 144 when playMode is set.
 * kept: the unconditional first store of mode decides the emitted code (removing it is NOTSTRICT). */
s32 func_0026CE48(s32 path, s32 playMode) {
    s32 mode;

    mode = 128;
    if (playMode == 0) {
        mode = 128;
    } else {
        mode = 144;
    }
    gMovieSlots.playFlag = 2;
    gMovieSlots.playChannel = 1;
    return moviePlayLayerStart(path, mode, 0);
}

extern unsigned char moviePathBuffer[];
s32 sprintf();
extern char gMovieFormatDecimal[];

/* Builds the movie path from the message texts (ids 20 to 22) and the variant, then plays it through movieSubtitleShow. For mode 2 and up the staged text is copied while its %D and %S escapes are expanded. */
void moviePlayFromMessages(const char *movieName, s32 variantNumber, u8 mode) {
    char staged[256];
    char *stagedRead;
    char *pathWrite;
    char currentChar;
    const char *firstText;
    const char *secondText;

    if (mode < 2) {
        firstText = messageTextGet(20);
        secondText = messageTextGet(21);
        sprintf(moviePathBuffer, D_00530FC0, D_00530FE0, movieName, firstText,
                D_00530FF0, variantNumber, secondText);
    } else {
        secondText = messageTextGet(22);
        sprintf(staged, D_00531000, D_00530FE0, movieName, secondText);
        stagedRead = staged;
        pathWrite = moviePathBuffer;
        currentChar = *stagedRead;
        while (currentChar != 0) {
            if (*stagedRead == '%') {
                switch (stagedRead[1] & 0x5f) {
                case 'D':
                    sprintf(pathWrite, gMovieFormatDecimal, mode);
                    break;
                case 'S':
                    sprintf(pathWrite, D_00531018, D_00530FF0, variantNumber);
                    break;
                }
                while (*pathWrite != 0) {
                    pathWrite++;
                }
                stagedRead += 2;
            } else {
                *pathWrite = *stagedRead;
                pathWrite++;
                stagedRead++;
            }
            currentChar = *stagedRead;
        }
        *pathWrite = 0;
    }
    movieSubtitleShow(moviePathBuffer);
}

extern const unsigned char D_00530FE0[];
extern const unsigned char D_00530FF0[];

void moviePlayLocalized(s32 movieId, s32 variant) {
    const char *firstText;
    const char *secondText;

    firstText = messageTextGet(0x17);
    secondText = messageTextGet(0x18);
    /* JP: <s0>%s%s:\n\014誓\300%s%s%dG\014誓\300%s
     * EN: subtitle header <s0>%s%s: newline, glyph mark, %s%s%dG, glyph mark, %s */
    sprintf(moviePathBuffer, "<s0>%s%s:\\n\014\300\300\300%s%s%dG\014\300\300\300%s", D_00530FE0, movieId, firstText,
            D_00530FF0, variant, secondText);
    movieSubtitleShow(moviePathBuffer);
}

double fptodp(float value);
double dpsub(double a, double b);
void movieLayerSetupForEntry(struct MovieLayerState *layer, s32 keyedEntry);
void objectPositionGetOrigin(f32 *originX, f32 *originY, struct ObjectPosition *position);
void objectPositionSetLocal(struct ObjectPosition *position, f32 originX, f32 originY);
void fontStateMarkDirty(struct FontRecord *font);
unsigned char D_0055C740[288];

/* Places the movie layer D_0055C740 for keyedEntry: its X comes from originX through dpmul and dpsub, and its Y is 224, reduced by the span of the range fields when the layer 176 bytes earlier is enabled. */
void movieLayerPlace(s32 keyedEntry) {
    f32 originX;
    f32 originY;
    struct MovieLayerState *layer;
    f32 *rangeBlock;
    f32 rangeSpan;

    layer = (struct MovieLayerState *) D_0055C740;
    movieLayerSetupForEntry(layer, keyedEntry);
    objectPositionGetOrigin(&originX, &originY, (struct ObjectPosition *) layer);
    objectPositionSetLocal((struct ObjectPosition *) layer, dptofp(dpsub(256.0, dpmul(fptodp(originX), 0.5))), 224.0f);
    if (((struct MovieLayerState *) ((u8 *) layer - 176))->layerFlags & 1) {
        rangeBlock = (f32 *) ((u8 *) layer - 5200);
        rangeSpan = (*(f32 *) ((u8 *) rangeBlock + 5244) - *(f32 *) ((u8 *) rangeBlock + 5060)) + 20.0f;
        if (0.0f < rangeSpan) {
            objectPositionSetLocal((struct ObjectPosition *) layer, dptofp(dpsub(256.0, dpmul(fptodp(originX), 0.5))),
                                   224.0f - rangeSpan);
        }
    }
    fontStateMarkDirty((struct FontRecord *) D_0055C740);
}

extern unsigned short gPadDataPressed[];
void blendStateInit();

/* Movie skip poll: when both layers are idle it returns D_0055C740[75] + 1; otherwise it returns 0, and while pad button 0x20 is pressed inside the Y range it resets the layer before it and starts sound 2 once. */
s32 movieSkipPoll(void) {
    struct MovieLayerState *layer;
    struct MovieLayerState *layer00;
    f32 *rangeBlock;
    s32 layerWord;
    f32 diff;

    if (((((struct MovieLayerState *) D_0055C740)->layerFlags & 1) == 0) &&
        (((((struct MovieLayerState *) (D_0055C740 - 176))->layerFlags) & 1) == 0)) {
        return (s8) D_0055C740[75] + 1;
    }
    layer = (struct MovieLayerState *) D_0055C740;
    if (layer->layerFlags & 2) {
        return 0;
    }
    if ((gPadDataPressed[0] & 0x20) == 0) {
        return 0;
    }
    rangeBlock = (f32 *) ((u8 *) layer - 5200);
    diff = __builtin_fabsf(*(f32 *) ((u8 *) rangeBlock + 5280) - *(f32 *) ((u8 *) rangeBlock + 5276));
    if (1.0f < diff) {
        return 0;
    }
    layer00 = (struct MovieLayerState *) ((u8 *) layer - 176);
    if ((*(unsigned long long *) layer00 & 5) == 1) {
        blendStateResetMode(layer00, 0);
    }
    layerWord = layer->layerFlags;
    if ((layerWord & 4) == 0) {
        seVoiceStartDefault(2);
        blendStateInit(layer);
    }
    return 0;
}

typedef struct MovieOverlayLayer {
    s32 layerFlags; /* +0x00: bit 0 enables the layer, bit 1 and bits 4/5 gate the sound start */
    u8 unk_04[0x40];
    s32 layerWord44; /* +0x44: bit 0x800 is the object type, bit 0x100 and bit 4 are cleared and set here */
    u8 unk_48[0x68];
} MovieOverlayLayer;

typedef struct MovieOverlayEntry {
    u8 unk_00[3];
    s8 flag03;  /* +0x03 */
    s32 *ptr04; /* +0x04 */
    s32 *ptr08; /* +0x08 */
    u8 unk_0C[8];
} MovieOverlayEntry;

typedef struct MovieOverlayView {
    MovieOverlayLayer layer[2]; /* +0x000 and +0x0B0 */
    MovieOverlayEntry entry[3]; /* +0x160, +0x174, +0x188 */
} MovieOverlayView;

typedef struct MovieEffectSoundView {
    u8 unk_0000[0x1560];
    u8 soundFlags; /* +0x1560: bit 2 (channel 0) or bit 1 (channel 1) marks the slot as started */
    s8 soundState; /* +0x1561: 0 idle, 1 started, 2 paused */
    u8 unk_1562[0xE];
    MovieOverlayView overlay; /* +0x1570: movieOverlayBlock */
} MovieEffectSoundView;

typedef struct MovieOrigin {
    f32 x;
    f32 y;
} MovieOrigin;

#define gMovieSound (*(MovieEffectSoundView *) effectSlotTable)

extern unsigned char D_0055B250[];
void stepStateResetToPending(void *textStep);
void stepStateSetFirstTag(void *textStep, s32 firstTag);
void stepStateSetSecondTag(void *textStep, s32 secondTag);
void blendStateSetValue(void *blendChannel, s32 blendMode, s32 blendLevel);
void movieOverlayEntrySetType(void *object, s32 type);
void objectResetScale(void *object);
void movieCounterTick(void);
void soundSlotStop(s32 soundSlotNumber);
void soundSlotSetVolume(s32 soundSlotNumber, s32 level, s32 rampStep);
void soundSlotSetPause(s32 soundSlotNumber, s32 level);
s32 soundSlotStatus(s32 soundSlotNumber);
void soundSlotStartNumbered(s32 soundSlotNumber, void *moviePath);
void xglCdWaitQueueDrain(s32, s32, s32);
void movieOverlayEntrySetEnabled(void *block, s32 mode);
s32 *movieCounterValueGet(s32 counterId);
void movieOriginGet();
void movieNameSetPrefix();
void movieCounterRelease(void *slotKey);

/* Movie channel start (channel 0 to 3): the layer pair is channel >> 1, its sound slot bit starts the movie path when free, and the other layer is stopped when it is busy. Returns 0 for a bad channel or when the layer has flag 0x800, else 1. */
s32 movieChannelStart(s32 channel, s32 counterId, s32 moviePath, s32 textSource, s32 textFlagSwitch, s32 holdFrames) {
    s32 soundMask;
    MovieEffectSoundView *sound;
    MovieOverlayView *overlay;
    MovieOverlayLayer *layer;
    MovieOverlayLayer *otherLayer;
    MovieOverlayEntry *layerEntry;
    MovieOverlayEntry *otherLayerEntry;
    MovieOverlayEntry *entries;
    MovieOrigin origin;
    s32 layerIndex;
    s32 wasEnabled;
    s32 blendLevel;
    s32 textMode;

    layerIndex = channel >> 1;
    overlay = (MovieOverlayView *) movieOverlayBlock;
    layer = &overlay->layer[layerIndex];
    entries = overlay->entry;
    layerEntry = &entries[layerIndex];
    if ((unsigned int) channel >= 4) {
        return 0;
    }
    sound = (MovieEffectSoundView *) (movieOverlayBlock - 0x1570);
    soundMask = (layerIndex != 0) ? 2 : 4;
    if (!(sound->soundFlags & soundMask)) {
        wasEnabled = layer->layerFlags & 1;
        otherLayer = (layerIndex == 0) ? &overlay->layer[1] : &overlay->layer[0];
        otherLayerEntry = (layerIndex == 0) ? &entries[1] : entries;
        blendLevel = 0;
        textMode = 16;
        if (textFlagSwitch == 0) {
            textMode = blendLevel;
        }
        if (counterId > 0) {
            blendLevel = (s32) movieCounterValueGet(counterId);
        }
        if (wasEnabled) {
            stepStateResetToPending(layer);
        }
        movieTextStepSetup(layer, textSource, textMode);
        if (holdFrames != 0) {
            stepStateSetHold(layer, holdFrames);
        }
        movieOriginGet(&origin, channel);
        stepStateSetOrigin(layer, origin.x, origin.y);
        blendStateSetValue(layerEntry, channel, blendLevel);
        movieCounterTick();
        movieCounterRelease(sound->overlay.entry[0].ptr04);
        movieCounterRelease(sound->overlay.entry[0].ptr08);
        movieCounterRelease(sound->overlay.entry[1].ptr04);
        movieCounterRelease(sound->overlay.entry[1].ptr08);
        if (!wasEnabled) {
            blendStateSetModeFlag(&layer->layerFlags, 0);
            movieOverlayEntrySetEnabled(layerEntry, 1);
        } else {
            stepStateMarkStarted(layer, 0);
            if (layerEntry->ptr04 != layerEntry->ptr08) {
                objectResetScale(layerEntry);
            }
        }
        stepStateSetFirstTag(layer, 0x735F5A5A);
        stepStateSetSecondTag(layer, 0x73463232);
        layer->layerWord44 &= ~0x800;
        movieOverlayEntrySetType(layerEntry, 0);
        if (otherLayer->layerFlags & 1) {
            if (!(otherLayer->layerFlags & 0x12)) {
                stepStateSetFirstTag(otherLayer, 0x73231E1E);
                stepStateSetSecondTag(otherLayer, 0x73463232);
                otherLayer->layerWord44 |= 0x800;
                movieOverlayEntrySetType(otherLayerEntry, 1);
            } else {
                xglCdWaitQueueDrain(2, 0, 0);
            }
        }
        gMovieSound.soundState = 0;
        gMovieSound.soundFlags |= soundMask;
        soundSlotStop(1);
        soundSlotSetVolume(1, 127, 0);
    }
    if (moviePath != 0 && (counterId == 0 || (layerEntry->ptr04 != 0 && *layerEntry->ptr04 != 0))) {
        if (gMovieSound.soundState == 0) {
            movieNameSetPrefix(D_0055B250, moviePath);
            soundSlotSetPause(1, 0);
            soundSlotStartNumbered(1, D_0055B250);
            gMovieSound.soundState = 1;
        }
        if (gMovieSound.soundState == 1) {
            if (!(layer->layerFlags & 2)) {
                if (soundSlotStatus(1) == 0) {
                    soundSlotSetPause(1, 1);
                    gMovieSound.soundState = 2;
                }
            }
        }
    }
    if (movieModeGet() != 0 && (moviePath == 0 || soundSlotStatus(1) == 5)) {
        layer->layerWord44 |= 4;
    }
    if ((layer->layerFlags & 4) && layerEntry->flag03 != 0) {
        movieOverlayEntrySetEnabled(layerEntry, 0);
    }
    if (!(layer->layerFlags & 0x800)) {
        return 1;
    }
    {
        s32 layerWordMask = ~0x100;

        gMovieSound.soundFlags &= ~soundMask;
        /* kept: the empty do-while(0) orders the soundFlags store before the next store (NOTSTRICT without it). */
        do {
        } while (0);
        layer->layerWord44 &= layerWordMask;
    }
    if (moviePath != 0) {
        soundSlotSetVolume(1, 0, 16);
    }
    return 0;
}

s32 movieRequestRecord(s32);
s32 setSwitchState(void *, s32);

void movieSwitchSet(s32 id) {
    void *switchTable;
    s32 switchIndex;

    if (id != 0) {
        switchTable = movieSwitchTable;
        switchIndex = movieRequestRecord(id);
        setSwitchState(switchTable, switchIndex);
        return;
    }
    setSwitchState(movieSwitchTable, 0);
}

unsigned char D_0055C910[216];
void movieCounterSlotsClear(void);
void movieClearCurrent();

/* Stops the movie channels: resets the overlay layers and the D_0055C910 block, clears the switch table and the counters, and returns 1. Returns 0 while a movie flag in the switch table is still set. */
s32 movieStopAll(void) {
    MovieOverlayBlock *overlayBlock;

    overlayBlock = &gMovieOverlay;
    if ((*(unsigned long long *) overlayBlock & 5) == 1) {
        blendStateResetMode(overlayBlock, 0);
        if ((s8) overlayBlock->unk_160[3] != 0) {
            movieOverlayEntrySetEnabled(overlayBlock->unk_160, 0);
        }
    }
    if ((*(unsigned long long *) D_0055C910 & 5) == 1) {
        blendStateResetMode(D_0055C910, 0);
        if ((s8) D_0055C910[199] != 0) {
            movieOverlayEntrySetEnabled(D_0055C910 + 196, 0);
        }
    }
    setSwitchState(movieSwitchTable, 0);
    if (*(s32 *) ((u8 *) movieSwitchTable - 392) & 1) {
        return 0;
    }
    if (*(s32 *) ((u8 *) movieSwitchTable - 216) & 1) {
        return 0;
    }
    movieCounterSlotsClear();
    movieClearCurrent();
    return 1;
}

u8 D_0055B270[11];
u8 D_0055B27B[117];
extern const unsigned char D_00531050[48];
extern const unsigned char D_00531080[32];
/* Start of the chosen entry in D_0055B270 (debug text selector). */
static s32 D_005513F4;
/* Cursor index of the debug text selector inside D_0055B270. */
static s32 D_005513F8;

typedef struct MovieText24 {
    u8 bytes[24];
} MovieText24;

s32 func_0030C108(s32 value);
s32 func_0030E4FC();
s32 stringFindLastChar();
s32 strlen();

/* Debug text selector over the ';'-separated list written into D_0055B270 (format D_00531050, from text): the pad moves between entries (up and down) and changes the digit under the cursor (left and right). It draws the list as the text step at effectSlotTable + 0x14B0 and returns -1 while it runs; when the step is done it returns func_0030C108 of the chosen entry start. */
s32 movieDebugTextSelect(char *text) {
    f32 offsetX;
    f32 offsetY;
    s32 result;
    s32 *textState;
    u8 *slotTableBase;
    long long *layerBlockWord;

    if (!(effectSlotTable[0x1560] & 8)) {
        sprintf(D_0055B270, D_00531050, text, text);
        D_005513F4 = stringFindLastChar(D_0055B270, ';') + 1;
        D_005513F8 = func_0030E4FC(D_0055B270, 0) - 1;
    }
    if ((*(s32 *) (effectSlotTable + 0x14B0) & 6) == 0) {
        if (PadData[0].pressed & 0x2000) {
            D_005513F8 += 1;
            if (*(char *) D_005513F8 == 0) {
                D_005513F8 = stringFindLastChar(D_0055B270, ';') + 1;
            }
        }
        if (PadData[0].pressed & 0x8000) {
            D_005513F8 -= 1;
            if (*(char *) D_005513F8 == ';') {
                D_005513F8 = func_0030E4FC(D_0055B270, 0) - 1;
            }
        }
        if (PadData[0].pressed & 0x1000) {
            {
                s32 digitValue = *(u8 *) D_005513F8;

                digitValue += 1;
                *(u8 *) D_005513F8 = digitValue;
            }
            if (*(char *) D_005513F8 >= 58) {
                *(u8 *) D_005513F8 = '0';
            }
        }
        if (PadData[0].pressed & 0x4000) {
            {
                s32 digitValue = *(u8 *) D_005513F8;

                digitValue -= 1;
                *(u8 *) D_005513F8 = digitValue;
            }
            if (*(char *) D_005513F8 < 48) {
                *(u8 *) D_005513F8 = '9';
            }
        }
    }
    result = strlen(text);
    slotTableBase = effectSlotTable;
    memset(D_0055B27B, 32, result + 23);
    *(MovieText24 *) (D_0055B27B + (D_005513F8 - D_005513F4)) =
        *(MovieText24 *) D_00531080;
    if (!(slotTableBase[0x1560] & 8)) {
        textStepInitDefaults(slotTableBase + 0x14B0);
        textState = (s32 *) (slotTableBase + 0x14B0);
        textState[17] |= 0x88;
        stepStateSetup(textState, D_0055B27B - 11, 0);
        stepStateFetchOffset(&offsetX, &offsetY, textState);
        stepStateSetOrigin(textState, 256.0f - offsetX * 0.5f, 224.0f - offsetY * 0.5f);
        blendStateSetModeFlag(textState, 0);
        slotTableBase[0x1560] |= 8;
    }
    textState = (s32 *) (slotTableBase + 0x14B0);
    if (!(textState[0] & 1)) {
        result = slotTableBase[0x1560] & 0xF7;
        slotTableBase[0x1560] = result;
        return func_0030C108(D_005513F4);
    }
    if (textState[0] & 2) {
        return -1;
    }
    if (!(PadData[0].unk_2A & 0x20)) {
        return -1;
    }
    layerBlockWord = (long long *) (slotTableBase + 0x13A0);
    if ((*layerBlockWord & 5) == 1) {
        blendStateResetMode(effectSlotTable + 0x13A0, 0);
    }
    if (!(textState[0] & 4)) {
        blendStateResetMode(textState, 0);
    }
    return -1;
}

void movieAuxClear(void) {
    memset(&gMovieAux, 0, 0x14);
}

typedef struct MovieSlotTableAlt {
    MovieSlot effectSlots[24];
    u8 unk_1380[0x18];
    s8 playFlag;    /* +0x1398 */
    s8 playChannel; /* +0x1399 */
    u8 unk_139A[0x1C8];
    short modeFadeTimer; /* +0x1562: armed by the pad toggle, counted down per frame */
} MovieSlotTableAlt;

#define gMovieSlotsAlt (*(MovieSlotTableAlt *) effectSlotTable)

void movieModeSet(s32 newMovieMode);

/* Movie mode toggle during game state phase 3: pad button 0x100 flips the movie mode and arms the fade timer at 255, which counts down by 7 per frame. */
void movieModeToggle(void) {
    if (movieStatePhaseIs3()) {
        if (((PadRecord *) &PadData)[0].pressed & 0x100) {
            if (movieModeGet()) {
                movieModeSet(0);
            } else {
                movieModeSet(1);
            }
            gMovieSlotsAlt.modeFadeTimer = 255;
        }
        if (gMovieSlotsAlt.modeFadeTimer != 0) {
            gMovieSlotsAlt.modeFadeTimer -= 7;
            if (gMovieSlotsAlt.modeFadeTimer < 0) {
                gMovieSlotsAlt.modeFadeTimer = 0;
            }
        }
    }
}

s32 blendTweenStep();
s32 movieFadeStep();

void movieUpdateOverlay(void) {
    if (!(gGameLoopRuntime.loopFlags & 0x4000)) {
        if (gMovieOverlay.layer00.layerFlags & 1) {
            blendTweenStep(gMovieOverlay.unk_160);
        }
        if (gMovieOverlay.layerB0.layerFlags & 1) {
            blendTweenStep(gMovieOverlay.unk_174);
        }
        movieFadeStep(gMovieOverlay.unk_188);
    }
}

typedef struct MovieSlotAlt {
    s32 active; /* +0x00 */
    u8 unk_04[0x0C];
    s32 tagFlags; /* +0x10 */
    u8 unk_14[0x34];
    f32 threshold; /* +0x48 */
    u8 unk_4C[0x08];
    s32 renderFlags; /* +0x54 */
    u8 unk_58[0x14];
    s32 modelId; /* +0x6C */
    u8 unk_70[0x50];
    s32 owner; /* +0xC0 */
    u8 unk_C4[0x0C];
} MovieSlotAlt;

typedef struct MovieSlotTableLocal {
    MovieSlotAlt effectSlots[24];
    s8 slotFlags[0x18]; /* +0x1380: one signed flag per slot */
    s8 playFlag;        /* +0x1398 */
    s8 playChannel;     /* +0x1399 */
} MovieSlotTableLocal;

typedef struct MovieSlotTail {
    u8 unk_0000[0x1370];
    s8 slotFlags[0x18]; /* effectSlotTable +0x1380 */
} MovieSlotTail;

#define gMovieSlotsLocal (*(MovieSlotTableLocal *) effectSlotTable)
#define gMovieTail (*(MovieSlotTail *) ((unsigned char *)&D_0055B300))

unsigned char D_0055B300[5000];

typedef struct MovieSlotViewAlt {
    s32 tagFlags; /* +0x00 (slot +0x10) */
    u8 unk_04[0x34];
    f32 threshold; /* +0x38 (slot +0x48) */
    u8 unk_3C[0x08];
    s32 renderFlags; /* +0x44 (slot +0x54) */
    u8 unk_48[0x14];
    s32 modelId; /* +0x5C (slot +0x6C) */
    u8 unk_60[0x50];
    s32 owner; /* +0xB0 (slot +0xC0) */
    u8 unk_B4[0xC];
    s32 nextActive; /* +0xC0 (next slot +0x00) */
    u8 unk_C4[0xC];
} MovieSlotViewAlt;

s32 movieSefFlagTest800(void);
f32 xglPointLength(f32 *segmentStartPoint, f32 *segmentEndPoint);

/* Chooses the movie slot nearest to actor 0 among the active slots that do not have flag 4, marks it with render flag 0x10 and 0x8 (and 0x4 cleared when within 2.5 units), and sets the render flags of every active slot. */
void movieSlotsSelectNearest(void) {
    MovieSlotViewAlt *slotView;
    s32 playerActor;
    s32 modelActor;
    s32 loopFlag800;
    s32 renderFlags;
    s32 i;
    s32 bestIndex;
    f32 bestDistance;
    f32 distance;
    s8 *tailFlags;

    bestIndex = 0;
    playerActor = rgDispModelGetActorId(0);
    loopFlag800 = movieSefFlagTest800();
    bestDistance = 9999.0f;
    for (i = 0; i < 24; i++) {
        if (gMovieSlotsLocal.effectSlots[i].active == 0) {
            continue;
        }
        slotView = (MovieSlotViewAlt *) &gMovieSlotsLocal.effectSlots[i].tagFlags;
        renderFlags = slotView->renderFlags & ~0x10;
        slotView->renderFlags = renderFlags;
        if (loopFlag800 == 0) {
            slotView->renderFlags = (renderFlags | 4) & ~8;
        } else {
            slotView->renderFlags = (renderFlags & ~4) | 8;
            if (gMovieSlotsLocal.slotFlags[i] != 0) {
                slotView->renderFlags = (renderFlags & ~4) | 0x18;
            }
        }
        modelActor = rgDispModelGetActorId(slotView->modelId);
        distance = xglPointLength((void *) (playerActor + 0x20), (void *) (modelActor + 0x20));
        if (bestDistance < distance) {
            continue;
        }
        if (slotView->tagFlags & 4) {
            continue;
        }
        bestDistance = distance;
        bestIndex = i;
    }
    if (bestDistance != 9999.0f) {
        slotView = &((MovieSlotViewAlt *) D_0055B300)[bestIndex];
        tailFlags = gMovieTail.slotFlags;
        if (tailFlags[bestIndex] != 0) {
            slotView->renderFlags |= 0x10;
        }
        slotView->renderFlags |= 8;
        if (bestDistance < 2.5f) {
            slotView->renderFlags &= ~4;
        }
    }
}

s32 effectSlotUpdate();
s32 effectSlotRelease();
s32 textStepUpdateFrame();
s32 movieLayerUpdate();

void movieUpdateSlots(void) {
    s32 index;
    MovieSlot *slot;
    MovieLayerBlock *layerBlock;
    struct MovieLayerState *layer;

    slot = gMovieSlots.effectSlots;
    for (index = 0; index < 24; index++) {
        if (slot->active != 0) {
            effectSlotUpdate(slot);
            if (!(slot->tagFlags & 1)) {
                effectSlotRelease(slot);
            }
        }
        slot++;
    }
    layerBlock = &gMovieLayers;
    if (layerBlock->layer00.layerFlags & 1) {
        textStepUpdateFrame(layerBlock);
    }
    layer = &layerBlock->layerB0;
    if (layer->layerFlags & 1) {
        movieLayerUpdate(layer);
    }
    layer = &layerBlock->layer110;
    if (layer->layerFlags & 1) {
        textStepUpdateFrame(layer);
    }
    layer = &layerBlock->layer1D0;
    if (layer->layerFlags & 1) {
        textStepUpdateFrame(layer);
    }
    layer = &layerBlock->layer280;
    if (layer->layerFlags & 1) {
        textStepUpdateFrame(layer);
    }
    layer = &layerBlock->layer360;
    if (layer->layerFlags & 1) {
        textStepUpdateFrame(layer);
    }
}

typedef struct MovieSlotTableOther {
    MovieSlotAlt effectSlots[24];
    s8 slotFlags[0x18]; /* +0x1380: one signed flag per slot */
    s8 playFlag;        /* +0x1398 */
    s8 playChannel;     /* +0x1399 */
    s8 fadeStep;        /* +0x139A: frame alpha is fadeStep / 10 */
    u8 unk_139B[5];
    s32 fadeFlags; /* +0x13A0: bit 0 selects fade in */
} MovieSlotTableOther;

#define gMovieSlotsOther (*(MovieSlotTableOther *) effectSlotTable)

void movieSetFrameAlpha(f32 alpha);

/* Frame fade: fadeStep moves one step per frame up to 10 while the play channel is 0 and fadeFlags bit 0 is set, else down to 0; the frame alpha is fadeStep / 10 when it is not zero. */
void movieFadeUpdate(void) {
    f32 frameAlpha;
    s32 fadeIn;

    if (gMovieSlotsOther.playChannel == 0 && (gMovieSlotsOther.fadeFlags & 1)) {
        fadeIn = 1;
    } else {
        fadeIn = 0;
    }
    if (fadeIn != 0) {
        if (gMovieSlotsOther.fadeStep < 10) {
            gMovieSlotsOther.fadeStep++;
        }
    } else {
        if (gMovieSlotsOther.fadeStep > 0) {
            gMovieSlotsOther.fadeStep--;
        }
    }
    frameAlpha = gMovieSlotsOther.fadeStep / 10.0f;
    if (frameAlpha != 0.0f) {
        movieSetFrameAlpha(frameAlpha);
    }
}

/* Returns the index of the first free movie slot (active == 0), or -1 when all 24 are in use. */
s32 movieSlotFindFree(void) {
    s32 index;

    for (index = 0; index < 24; index++) {
        if (gMovieSlots.effectSlots[index].active == 0) {
            return index;
        }
    }
    return -1;
}

s32 movieSefFlagTest800(void)
{
  if ((gGameLoopRuntime.loopFlags & 0x800) != 0)
  {
    return 1;
  }
  return 0;
}

MovieStateBlock *stateBlockGet();

s32 movieStatePhaseIs3(void) {
    return stateBlockGet()->gameState == 3;
}

/* Maps the source origin to the screen origin for the layout mode in D_0055C688: mode 1 maps X only and sets Y to 50; mode 2 maps both axes. */
void movieOriginRemap(f32 *originOut, f32 *originIn) {
    switch (*(s8 *) D_0055C688) {
    case 1:
        originOut[0] = dptofp(dpsub(256.0, dpmul(fptodp(originIn[0]), 0.5)));
        originOut[1] = 50.0f;
        break;
    case 2:
        originOut[0] = dptofp(dpsub(256.0, dpmul(fptodp(originIn[0]), 0.5)));
        originOut[1] = dptofp(dpsub(224.0, dpmul(fptodp(originIn[1]), 0.5)));
        break;
    }
}

extern unsigned char gMovieOriginTable[32];

/* Copies the origin pair at gMovieOriginTable + originIndex * 8 into *origin. */
void movieOriginGet(MovieOrigin *origin, s32 originIndex) {
    *origin = *(MovieOrigin *) (gMovieOriginTable + originIndex * 8);
}

typedef struct MovieLiteral5 {
    unsigned char text[5];
} MovieLiteral5;

extern const unsigned char D_00531048[8];
char *strcat(char *destination, const char *source);

/* Writes the 5-byte literal of D_00531048 at pathBuffer, then appends pathSuffix (strcat). */
void movieNameSetPrefix(char *pathBuffer, const char *pathSuffix) {
    *(MovieLiteral5 *) pathBuffer = *(MovieLiteral5 *) D_00531048;
    strcat(pathBuffer, pathSuffix);
}

extern unsigned char D_004B3787[];

u8 movieModeGet(void) {
    return D_004B3787[0];
}

void movieModeSet(s32 newMovieMode) {
    D_004B3787[0] = newMovieMode;
}

/* One 0xC-byte slot of the table movieCounterSlots: an active flag at 0x0 and a use counter at 0x8. */
typedef struct MovieCounterSlot {
    s32 active;
    s32 counterValue; /* +0x4: movieCounterValues[3 * slot] */
    s8 useCount;
} MovieCounterSlot;

extern MovieCounterSlot movieCounterSlots[];

void movieCounterSlotsClear(void) {
    memset(movieCounterSlots, 0, 0x6C);
}

extern s32 movieCounterValues[];
s32 movieCounterRowFind(s32 counterId);
s32 movieCounterFindMostUsed(void);
s32 xcBlockClear();
s32 xcLoadFile();
void movieCounterSetValue(MovieCounterAssignment *counterAssignment);

/* Returns the value word of counterId in movieCounterValues. When the counter has no row, it takes the row of counter 0, or the most used row, and registers the counter with xcLoadFile. */
s32 *movieCounterValueGet(s32 counterId) {
    s32 callArgs[8];
    s32 row;

    row = movieCounterRowFind(counterId);
    if (row >= 0) {
        return &movieCounterValues[row * 3];
    }
    row = movieCounterRowFind(0);
    if (row < 0) {
        row = movieCounterFindMostUsed();
    }
    xcBlockClear(callArgs);
    callArgs[0] = 2;
    callArgs[1] = counterId;
    callArgs[2] = 0x00980000 + ((row * 3 * 17) << 11);
    callArgs[3] = (s32) movieCounterSetValue;
    xcLoadFile(callArgs);
    movieCounterSlots[row].active = counterId;
    movieCounterSlots[row].counterValue = 0;
    movieCounterSlots[row].useCount = 1;
    return &movieCounterSlots[row].counterValue;
}

s32 movieCounterRowFind();

void movieCounterSetValue(MovieCounterAssignment *counterAssignment)
{
  s32 counterRow;
  counterRow = movieCounterRowFind(counterAssignment->counterId);
  movieCounterValues[counterRow * 3] = counterAssignment->counterValue;
}

/* Returns the row of counterId among the nine movieCounterSlots, or -1 when it has none. */
s32 movieCounterRowFind(s32 counterId) {
    s32 index;

    for (index = 0; index < 9; index++) {
        if (movieCounterSlots[index].active == counterId) {
            return index;
        }
    }
    return -1;
}

void movieCounterTick(void) {
    s32 movieCounterIndex;
    MovieCounterSlot *movieCounterSlot;

    movieCounterSlot = movieCounterSlots;
    for (movieCounterIndex = 0; movieCounterIndex < 9; movieCounterIndex++) {
        if (movieCounterSlot->active != 0) {
            movieCounterSlot->useCount += 1;
        }
        movieCounterSlot++;
    }
}

/* Clears the use count of the counter slot whose value address is slotKey. */
void movieCounterRelease(void *slotKey) {
    s32 index;

    for (index = 0; index < 9; index++) {
        if (&movieCounterSlots[index].counterValue == slotKey) {
            movieCounterSlots[index].useCount = 0;
            return;
        }
    }
}

s32 movieCounterFindMostUsed(void)
{
  s32 movieCounterIndex;
  s32 bestIndex;
  s32 slotUseCount;
  s32 bestCount;
  MovieCounterSlot *movieCounterSlot;
  bestIndex = 0;
  movieCounterIndex = 1;
  bestCount = movieCounterSlots[0].useCount;
  movieCounterSlot = &movieCounterSlots[1];
  do
  {
    slotUseCount = movieCounterSlot->useCount;
    movieCounterSlot++;
    if (bestCount < slotUseCount)
    {
      bestCount = slotUseCount;
      bestIndex = movieCounterIndex;
    }
    movieCounterIndex += 1;
  }
  while (movieCounterIndex < 9);
  return bestIndex;
}

char D_005508C8[] = "Msg";

char D_005508D0[] = "Sel";

char D_005508D8[] = "Sys";

MovieTextRef D_005508E0 = { &D_00530F88[8] };

char gMovieFormatDecimal[] = "%d";

char D_005508F0[] = "reu";

char D_005508F8[] = "din";

char D_00550900[] = "zeb";

char D_00550908[] = "ash";

char D_00550910[] = "all";

char D_00550918[] = "can";

char D_00550920[] = "miy";

char D_00550928[] = "jrr";

char D_00550930[] = "cha";

char D_00550938[] = "kos";

char D_00550940[] = "zig";

char D_00550948[] = "mom";

char D_00550950[] = "jin";

char D_00550958[] = "shi";

short gGameBootMode = 0;

/* .rodata: the named constants after that literal, in address order. */
const unsigned char D_00531048[8] = "mev\\";

const unsigned char D_00531050[48] = "$prop0;<s0>%s                       \\n$prop0;%s";

/* JP: $colc0c020;▽$colc0c0c0;
 * EN: Down-pointing triangle marker (cursor) in colour $colc0c020;, then colour reset $colc0c0c0; */
const unsigned char D_00531080[32] = "$colc0c020;\xa2" "\xa6" "$colc0c0c0;";

MovieNativeEntry D_003E4120[4] = {
    { D_005508C8, sbNativeStartOwnedMovie, 0, D_00530F28, sbNativeStopOwnedEntries, 1 },
    { D_00530F20, sbNativeQueryOwnedEntry, 1, D_00530F18, sbNativeKeyWait, 1 },
    { D_00530F08, sbNativeNpcDistance, 1, D_00530EF8, sbNativeHearReserve, 1 },
    { D_00530EE8, sbNativeScaleReserve, 1, 0, 0, 0 },
};

MovieNativeEntry D_003E4180[6] = {
    { D_005508C8, sbNativeMoviePlay, 0, D_00530F78, vmKeyedEntryTestFlag, 0 },
    { D_005508D8, vmKeyedEntryTestFlagAlt, 0, D_005508D0, vmKeyedEntryDispatch, 1 },
    { D_00530F68, vmNativeCheckSetDone, 0, D_00530F58, vmArgSetFloatPair, 2 },
    { D_00530F50, sbNativeEvtMsgPlay, 0, D_00530F48, vmKeyedEntrySetSwitch, 1 },
    { D_00530F40, msgPutWait, 0, D_00530F38, sbNativeDebugValueEdit, 0 },
    { D_00530F30, sbNativeSlotSelect, 1, 0, 0, 0 },
};

/* .data: the byte block of movieOriginGet and the counter slot table (its inner counter label stays an address). */
unsigned char gMovieOriginTable[32] = {
    0, 0, 52, 67, 0, 0, 0, 66,
    0, 0, 160, 65, 0, 0, 0, 66,
    0, 0, 52, 67, 0, 128, 172, 67,
    0, 0, 160, 65, 0, 128, 172, 67
};

MovieCounterSlot movieCounterSlots[9] = { 0 };

unsigned char effectSlotTable[16];
unsigned char movieLayerBlock[176];
unsigned char movieOverlayBlock[176];
unsigned char movieSwitchTable[8];
unsigned char movieAuxBlock[24];
unsigned char moviePathBuffer[264];
unsigned char D_0055B250[32];
