#include "common.h"
#include "shared.h"
#include "gs.h"
#include "main/tu007.h"
#include "main/tu051.h"
#include "main/tu178.h"
#include "main/sound_driver.h"
#include "main/xgl_render.h"
#include "main/control_entry.h"
#include "main/tu065.h"
#include "main/xgl_cd.h"

void testWindowSetColumnTable(int, void *);

extern unsigned char heapOverviewMenuColumnTable[];

void testOverlayMenuOpen(int, int, int, int, int);

extern unsigned char heapOverviewMenuColumnTable[160];

void heapOverviewMenuAttach(int windowIndex)
{
    testWindowSetColumnTable(windowIndex, heapOverviewMenuColumnTable);
}

void testOverlayEntryCall(int menuIndex)
{
    testOverlayMenuOpen(menuIndex, 0, 0, 0, 0);
}

typedef int s32;
extern char gHeapOverviewTitle[];
void xglPacketTextureTrans(void *);
const char *messageTextGet(int id);
void sceVif1PkAddDataN(s32, void *, s32);
void sceVif1PkCnt(s32, unsigned int);
void xglFontPrint(int x, int y, unsigned int color, const char *text);
s32 xglPacketGetCurrent();

typedef struct HeapOverviewData {
    unsigned char unk_00[0x0C];
    u16 quadwordCount;
} HeapOverviewData;

void heapOverviewMenuDraw(HeapOverviewRecord *overview) {
    s32 packet;
    HeapOverviewData *packetData;
    void *packetBase;
    const char *message140;
    const char *message1E;
    const char *message142;
    const char *message143;
    const char *message144;

    packet = xglPacketGetCurrent();
    packetBase = overview->packetBase;
    packetData = (HeapOverviewData *) (overview->packetBase + overview->packetDataOffset);
    if (packetBase != 0) {
        xglPacketTextureTrans(packetBase);
    }
    sceVif1PkCnt(packet, 0);
    sceVif1PkAddDataN(packet, packetData, (packetData->quadwordCount * 4) + 4);
    xglFontPrint(0, 0, -1, gHeapOverviewTitle);
    message140 = messageTextGet(0x140);
    xglFontPrint(0x56, 0x13D, -1, message140);
    message1E = messageTextGet(0x1E);
    xglFontPrint(0x56, 0x159, -1, message1E);
    message142 = messageTextGet(0x142);
    xglFontPrint(0x56, 0x172, -1, message142);
    message143 = messageTextGet(0x143);
    xglFontPrint(0x56, 0x18B, -1, message143);
    message144 = messageTextGet(0x144);
    xglFontPrint(0x28, 0x60, -1, message144);
}

extern signed char D_004C8417[];

void testStoreScaledLevel(s32 level) {
    if (level < 0) {
        D_004C8417[0] = level - 0x80;
        return;
    }
    D_004C8417[0] = (level * 2) - 0x80;
}

#define PAD_ANY_DIRECTION (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT | PAD_L1 | PAD_R1)

/* heldAndPressed holds `held` in bits 0-15 and `pressed` in bits 16-31: SELECT+L1+R1 held while START is pressed. */
#define MONITOR_CANCEL_COMBO (((u64) PAD_START << 16) | PAD_SELECT | PAD_L1 | PAD_R1)

#define MONITOR_STEP_MAX 20
#define MONITOR_LEVEL_MIN (-64)
#define MONITOR_LEVEL_MAX 63

/* Values of the overview argument of monitorSetupRun that are not a menu buffer. */
#define MONITOR_APPLY_SAVED 0
#define MONITOR_RESET ((HeapOverviewRecord *) 1)

/* seVoiceStartDefault voices of the monitor menu. */
#define MONITOR_SE_MOVE 1
#define MONITOR_SE_DECIDE 2
#define MONITOR_SE_CANCEL 8

/* The default display environment sceGsSetDefDispEnv writes: a 0x50-byte GsDispEnv, with 0x60 bytes reserved for the
 * original frame. */
typedef union DefaultDispEnv {
    GsDispEnv env;
    u64 frameWords[12];
} DefaultDispEnv;

/* sceGsSetDefDispEnv arguments of the default display environment. */
#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 448

/* GS DISPLAY register: DX in bits 0-11, DY in bits 12-22. */
#define DISPLAY_DX_MASK 0xFFF
#define DISPLAY_DY_MASK 0x7FF
#define DISPLAY_DY_SHIFT 12
#define DISPLAY_CLEAR_DY_MASK ((s32) 0xFF800FFF)
/* DX units per X offset step (Y moves one unit per step). */
#define DISPLAY_DX_STEP 5
/* DY added to the default environment while D_004C8390.progressiveMode is set. */
#define DISPLAY_START_DY_OFFSET 0x10

extern XglRenderStateBlock D_004C8390;

extern PadRecord PadData[2];

/* Monitor (screen position) setup. overview == NULL re-applies the saved X/Y offset steps and level,
 * overview == 1 resets them; any other value loads the monitor menu into overview and runs the adjust loop:
 * the directions move the screen, SQUARE resets to 0, CIRCLE leaves with the new values, CROSS restores the
 * saved values and leaves, and SELECT+L1+R1+START restores them, sets SEF flag bit 26 and leaves. */
void monitorSetupRun(HeapOverviewRecord *overview)
{
    DefaultDispEnv defaultEnv;
    s32 savedX;
    s32 savedY;
    s32 savedLevel;
    s32 x;
    s32 y;
    s32 level;
    s32 dx;
    s32 dy;

    sceGsSetDefDispEnv(&defaultEnv.env, GS_PSMCT16, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0);
    if (D_004C8390.progressiveMode != 0) {
        defaultEnv.env.firstDisplay.packed = (defaultEnv.env.firstDisplay.packed & DISPLAY_CLEAR_DY_MASK)
            | ((((s32) (defaultEnv.env.firstDisplay.packed >> DISPLAY_DY_SHIFT) & DISPLAY_DY_MASK) + DISPLAY_START_DY_OFFSET)
                & DISPLAY_DY_MASK) << DISPLAY_DY_SHIFT;
    }

    savedX = gXglMcAgedEntries.screenOffsetX;
    savedY = gXglMcAgedEntries.screenOffsetY;
    savedLevel = gXglMcAgedEntries.screenLevel;
    if (overview == MONITOR_APPLY_SAVED) {
        dx = (((s32) defaultEnv.env.firstDisplay.packed & DISPLAY_DX_MASK) + savedX * DISPLAY_DX_STEP) & DISPLAY_DX_MASK;
        dy = (((s32) (defaultEnv.env.firstDisplay.packed >> DISPLAY_DY_SHIFT) & DISPLAY_DY_MASK) + savedY) & DISPLAY_DY_MASK;
        xglRenderDispEnvBlock.firstDisplay.packed = ((xglRenderDispEnvBlock.firstDisplay.packed & ~(u64) DISPLAY_DX_MASK) | dx) & DISPLAY_CLEAR_DY_MASK;
        xglRenderDispEnvBlock.firstDisplay.packed |= (u64) dy << DISPLAY_DY_SHIFT;
        testStoreScaledLevel(savedLevel);
        return;
    }
    if (overview == MONITOR_RESET) {
        dx = (s32) defaultEnv.env.firstDisplay.packed & DISPLAY_DX_MASK;
        dy = (s32) (defaultEnv.env.firstDisplay.packed >> DISPLAY_DY_SHIFT) & DISPLAY_DY_MASK;
        xglRenderDispEnvBlock.firstDisplay.packed = ((xglRenderDispEnvBlock.firstDisplay.packed & ~(u64) DISPLAY_DX_MASK) | dx) & DISPLAY_CLEAR_DY_MASK;
        xglRenderDispEnvBlock.firstDisplay.packed |= (u64) dy << DISPLAY_DY_SHIFT;
        testStoreScaledLevel(0);
        gXglMcAgedEntries.screenOffsetX = 0;
        gXglMcAgedEntries.screenOffsetY = 0;
        gXglMcAgedEntries.screenLevel = 0;
        return;
    }

    xglCdReadFile("mnu\\monitor.bin", overview, 0, CD_NOTIFY_DUMMY);
    while (1) {
        if ((PadData[0].heldAndPressed & MONITOR_CANCEL_COMBO) == MONITOR_CANCEL_COMBO) {
            gXglMcAgedEntries.screenOffsetX = savedX;
            gXglMcAgedEntries.screenOffsetY = savedY;
            gXglMcAgedEntries.screenLevel = savedLevel;
            dx = (((s32) defaultEnv.env.firstDisplay.packed & DISPLAY_DX_MASK) + savedX * DISPLAY_DX_STEP) & DISPLAY_DX_MASK;
            dy = (((s32) (defaultEnv.env.firstDisplay.packed >> DISPLAY_DY_SHIFT) & DISPLAY_DY_MASK) + savedY) & DISPLAY_DY_MASK;
            xglRenderDispEnvBlock.firstDisplay.packed = ((xglRenderDispEnvBlock.firstDisplay.packed & ~(u64) DISPLAY_DX_MASK) | dx) & DISPLAY_CLEAR_DY_MASK;
            xglRenderDispEnvBlock.firstDisplay.packed |= (u64) dy << DISPLAY_DY_SHIFT;
            testStoreScaledLevel(savedLevel);
            sefFlagSetBit26();
            break;
        }

        x = gXglMcAgedEntries.screenOffsetX;
        y = gXglMcAgedEntries.screenOffsetY;
        level = gXglMcAgedEntries.screenLevel;
        if (x == 0) {
            /* From 0 a press moves to +1 (RIGHT) or -1 (LEFT). Writing the steps through the `right`/`flip`
               temporaries compiles to the original andi/sltu/sltiu/negu; a plain `-(x == 0)` becomes movn. */
            u32 right = PadData[0].directionPressed & PAD_RIGHT;
            x = right != 0;
            if (PadData[0].directionPressed & PAD_LEFT) {
                s32 flip = (x == 0);
                x = -flip;
            }
        } else {
            /* The (s16) casts on the x/y steps are needed: plain x++/x-- changes the generated code. */
            if (PadData[0].directionRepeated & PAD_RIGHT) {
                x = (s16) (x + 1);
            }
            if (PadData[0].directionRepeated & PAD_LEFT) {
                x = (s16) (x - 1);
            }
        }
        if (y == 0) {
            /* Same andi/sltu/sltiu/negu form as for x. */
            u32 down = PadData[0].directionPressed & PAD_DOWN;
            y = down != 0;
            if (PadData[0].directionPressed & PAD_UP) {
                s32 flip = (y == 0);
                y = -flip;
            }
        } else {
            if (PadData[0].directionRepeated & PAD_DOWN) {
                y = (s16) (y + 1);
            }
            if (PadData[0].directionRepeated & PAD_UP) {
                y = (s16) (y - 1);
            }
        }

        if (PadData[0].pressed & PAD_SQUARE) {
            x = 0;
            y = 0;
            level = 0;
            seVoiceStartDefault(MONITOR_SE_DECIDE);
        }
        if (PadData[0].pressed & PAD_CROSS) {
            x = savedX;
            y = savedY;
            level = savedLevel;
        }

        if (x < -MONITOR_STEP_MAX) {
            x = -MONITOR_STEP_MAX;
        }
        if (x > MONITOR_STEP_MAX) {
            x = MONITOR_STEP_MAX;
        }
        if (y < -MONITOR_STEP_MAX) {
            y = -MONITOR_STEP_MAX;
        }
        if (y > MONITOR_STEP_MAX) {
            y = MONITOR_STEP_MAX;
        }
        if (level < MONITOR_LEVEL_MIN) {
            level = MONITOR_LEVEL_MIN;
        }
        if (level > MONITOR_LEVEL_MAX) {
            level = MONITOR_LEVEL_MAX;
        }

        if ((gXglMcAgedEntries.screenOffsetX != x || gXglMcAgedEntries.screenOffsetY != y || gXglMcAgedEntries.screenLevel != level)
            && (PadData[0].directionHeld & PAD_ANY_DIRECTION)) {
            seVoiceStartDefault(MONITOR_SE_MOVE);
        }

        dx = (((s32) defaultEnv.env.firstDisplay.packed & DISPLAY_DX_MASK) + x * DISPLAY_DX_STEP) & DISPLAY_DX_MASK;
        dy = (((s32) (defaultEnv.env.firstDisplay.packed >> DISPLAY_DY_SHIFT) & DISPLAY_DY_MASK) + y) & DISPLAY_DY_MASK;
        gXglMcAgedEntries.screenOffsetX = x;
        gXglMcAgedEntries.screenOffsetY = y;
        xglRenderDispEnvBlock.firstDisplay.packed = ((xglRenderDispEnvBlock.firstDisplay.packed & ~(u64) DISPLAY_DX_MASK) | dx) & DISPLAY_CLEAR_DY_MASK;
        xglRenderDispEnvBlock.firstDisplay.packed |= (u64) dy << DISPLAY_DY_SHIFT;
        gXglMcAgedEntries.screenLevel = level;
        testStoreScaledLevel(level);

        if (PadData[0].pressed & PAD_CIRCLE) {
            seVoiceStartDefault(MONITOR_SE_DECIDE);
            break;
        }
        if (PadData[0].pressed & PAD_CROSS) {
            seVoiceStartDefault(MONITOR_SE_CANCEL);
            break;
        }
        heapOverviewMenuDraw(overview);
        xglSleep();
    }
    xglSleep();
}

/* Rebuilds the DISPLAY register of xglRenderDispEnvBlock from the default display environment sceGsSetDefDispEnv
 * writes for 640x448 PSMCT16 (a 0x50-byte GsDispEnv whose DISPLAY is word 3). The DX field is offset by 5 * dxStep,
 * the DY field by dyStep; the other bits of the block word are kept. */
void monitorApplyOffset(s32 dxStep, s32 dyStep)
{
    DefaultDispEnv defaultEnv;
    s32 dx;
    s32 dy;
    GsDispEnv *display;

    sceGsSetDefDispEnv(&defaultEnv.env, GS_PSMCT16, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0);
    display = &xglRenderDispEnvBlock;
    dx = (((s32) defaultEnv.env.firstDisplay.packed & DISPLAY_DX_MASK) + dxStep * DISPLAY_DX_STEP) & DISPLAY_DX_MASK;
    dy = (((s32) (defaultEnv.env.firstDisplay.packed >> DISPLAY_DY_SHIFT) & DISPLAY_DY_MASK) + dyStep) & DISPLAY_DY_MASK;
    display->firstDisplay.packed = ((display->firstDisplay.packed & ~DISPLAY_DX_MASK) | dx) & DISPLAY_CLEAR_DY_MASK;
    display->firstDisplay.packed |= (u64) dy << DISPLAY_DY_SHIFT;
}
