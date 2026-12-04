/*
 * OV01 title screen (X2 src/ov02/title.c): loads the title assets and runs the menu; returns the overlay and entry to run next.
 */
#include "common.h"
#include "ov01/frame_end_hook.h"
#include "ov01/logo.h"
#include "main/xgl_jpeg.h"
#include "main/pad_data.h"
#include "shared.h"
#include "main/xgl_2.h"
#include "gs.h"
#include "main/xgl_font.h"
#include "main/Packet.h"
#include "main/xgl_render.h"
#include "main/xenoActor.h"
#include "main/movie_player.h"
#include "main/xc_decode.h"
#include "main/control_entry.h"
#include "main/sound_driver.h"

/* Title screen constants (proven by the code that uses them). */
/* Full alpha of the menu and of the GS background strip: menuAlpha and the fade level go up to it. */
#define TITLE_ALPHA_MAX 0x80
/* Frames the input stays locked after a cursor move. */
#define TITLE_INPUT_LOCKOUT_FRAMES 4
/* Number of menu groups (gTitleState.groupSlot, gTitleGroupRows). */
#define TITLE_GROUP_COUNT 4
/* Texture coordinate stride of one menu slot; the disc row uses the same stride. */
#define TITLE_SLOT_TEXTURE_STRIDE 0x120
/* Size argument of the sceVif1PkAddDataN calls that send gTitleSlotPacket. */
#define TITLE_SLOT_PACKET_SIZE 0x34
/* Quadword count of one background strip upload. */
#define TITLE_STRIP_QWC 0x3800
/* Alignment of the title's file data in memory (rounded up). */
#define TITLE_DATA_ALIGN 64
/* Size of one image region (textures, background, model) and the offset of the PNG work area in it. */
#define TITLE_IMAGE_REGION_SIZE 0xE0000
#define TITLE_PNG_WORK_OFFSET 0x1E0000
/* Light counts: gTitleLightAngles holds the directions and gTitleLightPoints the points (lights[i + directions]). */
#define TITLE_LIGHT_DIRECTION_COUNT 7
#define TITLE_LIGHT_POINT_COUNT 8
/* Movie index played when the title restarts. */
#define TITLE_MOVIE_RESTART_INDEX 0x31
/* Frames of the title before its sound starts; the frame counter is then saturated at TITLE_FRAMES_DONE. */
#define TITLE_SOUND_START_FRAMES 150
#define TITLE_FRAMES_DONE 0x1000
/* Voice ids: the cursor move (group change) and the accept of a group. */
#define TITLE_VOICE_CURSOR_MOVE 1
#define TITLE_VOICE_ACCEPT 2

void xglFontPrintDirect(const char *text);

void sceVif1PkCnt(void *packet, unsigned int count);
void sceVif1PkRef(void *packet, const void *data, unsigned int qwc, unsigned int a3, unsigned int a4, unsigned int a5);
void sceVif1PkCloseDirectHLCode(XglPacket *packet);
void sceVif1PkOpenDirectHLCode(XglPacket *packet, unsigned int count);

unsigned short xglGetLanguageCode(char *buffer);

void *xglPacketGetCurrent(void);
void sceVif1PkAddDataN(void *packet, const void *data, unsigned int qwc);
extern XglRenderStateBlock gRenderStateBlock;

extern TitleVifBuffer gTitleSpritePacket;
extern TitleVifBuffer gTitleWidthTagPacket;

/* The state of the title screen. */
typedef struct TitleState {
    s32 tagValue;                           /* +0x00 */
    s32 backgroundTag;                      /* +0x04: passed to titleSendBackground by titleDrawMenu */
    void *textures;                         /* +0x08 */
    struct XenoActor *actor;                 /* +0x0C */
    u8 *model;                               /* +0x10 */
    u8 *modelB;                              /* +0x14 */
    u8 *modelC;                              /* +0x18 */
    u8 *motion;                              /* +0x1C */
    s32 selectedGroup;                      /* +0x20 */
    s32 unk_24;                             /* +0x24 */
    short fade_level;                       /* +0x28 */
    short unk_2A;                           /* +0x2A */
    short menuAlpha;                         /* +0x2C */
    unsigned char unk_2E;                   /* +0x2E */
    unsigned char disc;                 /* +0x2F: the disc number */
    unsigned char unmodeled_30[8];
    signed char groupSlot[4];               /* +0x38 */
    unsigned char unmodeled_3C[4];
    float lights[24][4];                    /* +0x40 */
} TitleState;

extern TitleState gTitleState;
extern u64 gTitleFadeBuffer[];
/* The same fade buffer read as 32-bit words: the fade level in words 16..18. */
#define titleFadeWords ((s32 *) gTitleFadeBuffer)

void xglRenderClearDepth(void);

void *memset(void *destination, int value, unsigned int count);

/* Result of the title's no-group case: always 0. */
int titleNoGroupResult(void) {
    return 0;
}

/* Sends the title frame's GS tag buffers: the frame tag, the two sprite tags and the width tag. */
void titleSendFrameTags(void) {
    void *packet;
    TitleVifBuffer *frameTagBuffer;
    unsigned int tagBit;

    tagBit = 0x80000;

    packet = xglPacketGetCurrent();
    frameTagBuffer = &gTitleVifPiece.frameTags;
    frameTagBuffer->gs_tag = 0x24020000 | (gRenderStateBlock.prev_dispfb_base << 5) | (0xE400ULL << 20);
    sceVif1PkCnt(packet, 0);
    sceVif1PkAddDataN(packet, frameTagBuffer, 20);
    gTitleSpritePacket.gs_tag = gRenderStateBlock.work_buffer_base | tagBit;
    gTitleSpritePacket.ofs_70 = 0x8FF8;
    gTitleSpritePacket.ofs_74 = 0x8DF7;
    sceVif1PkAddDataN(packet, &gTitleSpritePacket, 32);
    gTitleSpritePacket.gs_tag = 0x400C0;
    gTitleSpritePacket.ofs_70 = 32760;
    gTitleSpritePacket.ofs_74 = 32759;
    sceVif1PkAddDataN(packet, &gTitleSpritePacket, 32);
    gTitleWidthTagPacket.gs_tag = gRenderStateBlock.prev_dispfb_base | tagBit;
    sceVif1PkAddDataN(packet, &gTitleWidthTagPacket, 16);
}

/* Per-frame hook of the title loop; empty in this build. */
void titleFrameHookNoOp(void) {

}

extern s32 gTitleDirectBlock;

/* Sends the 0x20-byte direct block gTitleDirectBlock. */
void titleSendDirectBlock(void) {
    void *packet;

    packet = xglPacketGetCurrent();
    sceVif1PkCnt(packet, 0U);
    sceVif1PkAddDataN(packet, &gTitleDirectBlock, 0x20U);
}

extern int gTitleBackgroundPacket[];
extern unsigned char gTitleBackgroundUploadPacket[];

/* Sends the background strips of the title: four 0x3800-quadword uploads from tagValue, each with its own sprite tag. */
void titleSendBackground(XglPacket *packet, s32 tagValue, s32 mode)
{
    int uploadOffset = 0;
    int stripRow;

    gTitleBackgroundPacket[27] = gTitleState.menuAlpha;
    gTitleBackgroundPacket[34] = mode;
    gTitleBackgroundPacket[42] = mode;
    for (stripRow = -0xE0; stripRow < 0xE0; stripRow += 0x70) {
        if (stripRow == 0x70) {
            gTitleBackgroundPacket[27] = TITLE_ALPHA_MAX;
        }
        sceVif1PkRef(packet, gTitleBackgroundUploadPacket, 7, 0, 0, 0);
        sceVif1PkRef(packet, (void *) (tagValue + uploadOffset), TITLE_STRIP_QWC, 0, VIF_CODE_DIRECTHL | TITLE_STRIP_QWC, 0);
        uploadOffset += 0x38000;
        gTitleBackgroundPacket[33] = stripRow * 16 + 0x7FF7;
        gTitleBackgroundPacket[41] = stripRow * 16 + 0x86F7;
        sceVif1PkCnt(packet, 0);
        sceVif1PkAddDataN(packet, gTitleBackgroundPacket, 0x2C);
    }
}

/* Packet slot callback of xglFontPrintExtFunc: closes the open direct block, sends the background, then reopens it. */
void titleVifPacketReopen(XglPacket **packetSlot) {
    u32 *openTagWord;
    XglPacket *slotPacket;
    XglPacket *reopenedPacket;

    slotPacket = *packetSlot;
    if (slotPacket->directCode != 0) {
        openTagWord = slotPacket->directState;
        if (openTagWord != 0) {
            sceVif1PkCloseDirectHLCode(slotPacket);
            reopenedPacket = *packetSlot;
            if (*openTagWord == VIF_CODE_DIRECTHL) {
                reopenedPacket->write_cursor -= 4;
            }
        }
    }
    titleSendBackground(*packetSlot, gTitleState.tagValue, -1);
    sceVif1PkOpenDirectHLCode(*packetSlot, 0);
}

extern u32 gTitleMenuPacket[];
/* The sprite packet of the title's menu entries (0xD0 bytes). */
typedef struct TitleSlotPacket {
    u32 unmodeled_00[24];
    u64 tex0;                               /* +0x60 */
    u32 unmodeled_68[9];
    s32 alpha;                              /* +0x8C */
    u32 unmodeled_90;
    s32 v0;                                 /* +0x94 */
    u32 unmodeled_98[2];
    s32 x0;                                 /* +0xA0 */
    s32 y0;                                 /* +0xA4 */
    u32 unmodeled_A8[2];
    s32 u1;                                 /* +0xB0 */
    s32 v1;                                 /* +0xB4 */
    u32 unmodeled_B8[2];
    s32 x1;                                 /* +0xC0 */
    s32 y1;                                 /* +0xC4 */
    u32 unmodeled_C8[2];
} TitleSlotPacket;
extern TitleSlotPacket gTitleSlotPacket;
extern u64 gTitleFadePacket[];
extern u16 gTitleGroupRows[];
void xglPacketTextureTrans(void *textures);
void xglFontPrintExtFunc(int priority, void (*function)(XglPacket **packetSlot), int argument);

/* Draws the title menu: the menu packet, one slot sprite per group row, the disc row and the fade packet when faded. */
void titleDrawMenu(void)
{
    XglPacket *packet;
    int groupIndex;

    packet = xglPacketGetCurrent();
    sceVif1PkCnt(packet, 0);
    sceVif1PkAddDataN(packet, gTitleMenuPacket, 0xB4);
    xglPacketTextureTrans(gTitleState.textures);
    gTitleSlotPacket.u1 = 0x8C0;
    gTitleSlotPacket.alpha = gTitleState.menuAlpha;
    for (groupIndex = 0; groupIndex < TITLE_GROUP_COUNT; groupIndex++) {
        int posX;
        int posY;
        int width;
        int height;
        int u;
        int y;

        y = gTitleGroupRows[groupIndex];
        gTitleSlotPacket.tex0 = 0x2007618669343800;
        height = 0x11;
        u = 0x700;
        posX = 0xB7;
        posY = y + 1;
        width = 0x8D;
        if (gTitleState.selectedGroup != groupIndex) {
            gTitleSlotPacket.tex0 = 0x2007630669343800;
            posY = y + 4;
            u = 0x810;
            posX = 0xCF;
            width = 0x5D;
            height = 0xB;
        }
        if (gTitleState.groupSlot[groupIndex] != -1) {
            int xPos = posX * 16 + 0x6FF8;
            int yPos = posY * 16 + 0x71F7;

            gTitleSlotPacket.v1 = u + 0x110;
            gTitleSlotPacket.x1 = xPos + width * 16;
            gTitleSlotPacket.y1 = yPos + height * 16;
            gTitleSlotPacket.v0 = u;
            gTitleSlotPacket.x0 = xPos;
            gTitleSlotPacket.y0 = yPos;
            sceVif1PkCnt(packet, 0);
            sceVif1PkAddDataN(packet, &gTitleSlotPacket, TITLE_SLOT_PACKET_SIZE);
        }
    }
    gTitleSlotPacket.u1 = 0x780;
    gTitleSlotPacket.tex0 = 0x2007610669343800;
    for (groupIndex = 0; groupIndex < 5; groupIndex++) {
        int posX;
        int posY;
        int width;
        int height;
        int slotIndex;

        posX = 0xC3;
        posY = gTitleGroupRows[groupIndex];
        width = 0x78;
        height = 0x12;
        if (gTitleState.selectedGroup != groupIndex) {
            posX = 0xD7;
            width = 0x50;
            posY += 3;
            height = 0xC;
        }
        if (groupIndex == 4) {
            break;
        }
        slotIndex = gTitleState.groupSlot[groupIndex];
        if (slotIndex != -1) {
            int slotOffset = slotIndex * TITLE_SLOT_TEXTURE_STRIDE;
            int xPos = posX * 16 + 0x6FF8;
            int yPos = posY * 16 + 0x71F7;

            gTitleSlotPacket.x1 = xPos + width * 16;
            gTitleSlotPacket.v1 = slotOffset + TITLE_SLOT_TEXTURE_STRIDE;
            gTitleSlotPacket.y1 = yPos + height * 16;
            gTitleSlotPacket.v0 = slotOffset;
            gTitleSlotPacket.x0 = xPos;
            gTitleSlotPacket.y0 = yPos;
            sceVif1PkCnt(packet, 0);
            sceVif1PkAddDataN(packet, &gTitleSlotPacket, TITLE_SLOT_PACKET_SIZE);
        }
    }
    gTitleSlotPacket.x0 = 0x7C28;
    gTitleSlotPacket.y0 = 0x8577;
    gTitleSlotPacket.x1 = 0x83A8;
    gTitleSlotPacket.y1 = 0x8697;
    gTitleSlotPacket.v0 = gTitleState.disc * TITLE_SLOT_TEXTURE_STRIDE + 0x360;
    gTitleSlotPacket.v1 = gTitleState.disc * TITLE_SLOT_TEXTURE_STRIDE + 0x480;
    sceVif1PkCnt(packet, 0);
    sceVif1PkAddDataN(packet, &gTitleSlotPacket, TITLE_SLOT_PACKET_SIZE);
    titleSendBackground(packet, gTitleState.backgroundTag, 0);
    xglFontPrintExtFunc(0, titleVifPacketReopen, 0);
    if (gTitleState.menuAlpha < TITLE_ALPHA_MAX) {
        gTitleState.actor->drawFlags |= ACTOR_STATE_FADING;
        gTitleState.actor->alpha = gTitleState.menuAlpha * 0.0078125f;
    } else {
        gTitleState.actor->drawFlags &= ~ACTOR_STATE_FADING;
        gTitleState.actor->alpha = 1.0f;
    }
    if (gTitleState.fade_level > 0) {
        gTitleFadePacket[6] = 0xE64011800ULL;
        gTitleFadePacket[8] = ((u64) gTitleState.fade_level << 32) | 0x64;
        sceVif1PkAddDataN(packet, gTitleFadePacket, 0x28);
    }
}

#define TITLE_FADE_MAX 0x80

/* Title fade: steps the fade level down to zero, sends the fade packet on each pass, then draws the frame. */
void titleFadeTransition(int fadeMode) {
    void *packet;
    int fullLevel;

    gTitleState.fade_level = TITLE_FADE_MAX;
    if (fadeMode < 0) {
        gTitleState.fade_level = 1;
    }
    if (gTitleState.fade_level > 0) {
        do {
            fullLevel = TITLE_FADE_MAX;
            packet = xglPacketGetCurrent();
            if (fadeMode == 0) {
                gTitleState.fade_level -= 16;
            } else {
                gTitleState.fade_level -= 4;
            }
            if (gTitleState.fade_level < 0) {
                gTitleState.fade_level = 0;
            }
            gTitleFadeBuffer[6] = 0x24120000 | (gRenderStateBlock.work_buffer_base << 5) | (0xC800ULL << 19);
            if (fadeMode == 0) {
                titleFadeWords[18] = gTitleState.fade_level;
                titleFadeWords[17] = gTitleState.fade_level;
                titleFadeWords[16] = gTitleState.fade_level;
            } else {
                int progress = fullLevel - gTitleState.fade_level;
                int scaledProgress = progress * 3;

                titleFadeWords[18] = gTitleState.fade_level;
                titleFadeWords[16] = fullLevel - progress * 2;
                if (titleFadeWords[16] < 0) {
                    titleFadeWords[16] = 0;
                }
                titleFadeWords[17] = fullLevel - scaledProgress / 2;
                if (titleFadeWords[17] < 0) {
                    titleFadeWords[17] = 0;
                }
            }
            sceVif1PkCnt(packet, 0);
            sceVif1PkAddDataN(packet, gTitleFadeBuffer, 0x24);
            xglSleep();
            if (gTitleState.fade_level == 0) {
                sceVif1PkCnt(packet, 0);
                sceVif1PkAddDataN(packet, gTitleFadeBuffer, 0x24);
                xglSleep();
            }
        } while (gTitleState.fade_level > 0);
    }
    titleSendFrameTags();
    xglSleep();
}

extern unsigned char gMovieIndexTable[];
/* The movie slot of the title: gTitleMovieSlot holds a pointer to it, and its movie index is the byte at +0x07. */
typedef struct TitleMovieSlot {
    unsigned char unmodeled_00[0x07];
    s8 movieIndex;                          /* +0x07 */
} TitleMovieSlot;
extern TitleMovieSlot *gTitleMovieSlot;

void moviePlayerStartFile(s32 movie, TitleMovieSlot *slot);

/* Starts the title movie: index 0x31 when restarting, otherwise the next index from gMovieIndexTable, picked by xglSRand() & 1. */
void titleAdvanceMovie(s32 movie, s32 restartMovie) {
    if (restartMovie != 0) {
        gTitleMovieSlot->movieIndex = TITLE_MOVIE_RESTART_INDEX;
    } else {
        gTitleMovieSlot->movieIndex = gMovieIndexTable[(gTitleMovieSlot->movieIndex * 2) + (xglSRand() & 1)];
    }
    moviePlayerStartFile(movie, gTitleMovieSlot);
}

/* The two vectors Title clears, as unions: an alias-0 store keeps the resource stores behind them, and a pointer to a member
 * of XenoActor would be computed first. */
typedef struct TitleActorAxes {
    unsigned char unmodeled_000[0x20];
    DoublewordVector4 position;             /* +0x20: XenoActor.position */
    unsigned char unmodeled_030[0x20];
    DoublewordVector4 rotation;             /* +0x50: XenoActor.rotation */
} TitleActorAxes;

typedef struct PngContext {
    u8 *fileData;
    void *pixels;
    u8 unmodeled_08[0x58];
} PngContext;

void pngContextInit(PngContext *context, void *workBuffer);
void pngContextReadInfo(PngContext *context);
void pngContextReadImage(PngContext *context, void *pixels);
extern unsigned char gGameLoopRuntimeStorage[];
extern const char gTitleFontModeText[];
extern const char gTitleSoundFile[];
extern char *gTitleTexturePath;
extern char *gTitleMenuTexturePath;
extern char *gTitleBackgroundPath;
extern char *gTitleModelPath;
extern char *gTitleMotionPath;
extern float gTitleLightAngles[TITLE_LIGHT_DIRECTION_COUNT][2];
extern Vector4 gTitleLightPoints[TITLE_LIGHT_POINT_COUNT];
extern Vector4 gTitleLightDirection;
extern short gGameBootMode;
void xglPadSetDefaults(void);
void xglRenderGlobalFadeReset(void);
void slotReleaseFixedSlots(void);
s32 soundMasterVolumeSet(s32 volume);
int xglCdDiskCheck(void);
int xglCdServiceIfPending(void);
int xglCdGetFileSize(const char *path);
void soundWorkSource(s32 soundSlot, s32 packetData, s32 packetSize);
unsigned char *XenoActorPoolInitDefault(void);
struct XenoActor *XenoActorAlloc(void);
int XenoActorRebuildBuffers(struct XenoActor *actor);
void XenoActorSetMode(struct XenoActor *actor, int mode);
void xglMatrixStackUnit(void);
void xglMatrixStackRotX(float angle);
void xglMatrixStackRotY(float angle);
void xglMatrixStackSave(float matrix[4][4]);
void xglVectorMulMat(Vector4 *destination, Matrix4 matrix, Vector4 *source);
void pxySetHeaderScanEnabled(int enabled);
void moviePlayerSetDimensions(int width, int height);
s32 moviePlayerSetupObject(MoviePlayerRecord *player, s32 movieWorkAreaBase, int unused);
s32 moviePlayerReleaseHandle(MoviePlayerRecord *player);
void soundSlotStop(int soundSlotNumber);
void soundSlotStartNumbered(int soundSlotNumber, const char *fileNumber);
int soundSlotSetVolume(int soundSlotNumber, int level, int rampStep);
void pxyModelRenderStateLoadLight(void *light);
void pxyEnableFlag800000(void);
void nmlModelSetFlagBit80000(void);
void pxyEnableFlag8(void);
void XenoActorDoit(void);
void XenoActorDisp(void);
int saveScreenRun(int mode);

/* The result of Title: the overlay in the top byte, the entry address in the low 24 bits (control_entry.c). */
#define TITLE_ENTRY(overlay, entry) ((unsigned int) (entry) + ((overlay) << 24))

void Game(void);
void runGuardedStep(void);

/* The title screen: loads the title data, runs the menu loop until a group is accepted, then returns the next overlay entry (0 or -1 for no entry). */
unsigned int Title(void)
{
    MoviePlayerRecord movie;
    int save_found[3];
    McSlotState mcStatus[4];
    McRequestParam directoryRequest;
    McRequestParam *directoryRequestPtr;
    CameraTravel *travel;
    struct XenoActor *actor;
    TitleActorAxes *axes;
    int fileSize;
    int inputLockout;
    int moveDir;
    int padRepeat;
    int nextGroup;
    int frames;
    int i;
    int disc;

    frames = 0;
    memset(gGameLoopRuntimeStorage, 0, 0x200);
    xglPadSetDefaults();
    xglRenderGlobalFadeReset();
    slotReleaseFixedSlots();
    xglRenderClearDepth();
    soundMasterVolumeSet(0x3265);
    xglFontPrintDirect(gTitleFontModeText);
    titleSendFrameTags();
    do {
        mcStatus[0].value = xglMcMain();
    } while (mcStatus[0].pair.slot0 == LOGO_MC_STATUS_BUSY || mcStatus[0].pair.slot0 == LOGO_MC_STATUS_ERROR || mcStatus[0].pair.slot1 == LOGO_MC_STATUS_BUSY || mcStatus[0].pair.slot1 == LOGO_MC_STATUS_ERROR);
    directoryRequestPtr = &directoryRequest;
    directoryRequest.file = -1;
    directoryRequest.directoryBuffer = gMcDirectoryBuffer;
    xglMcRequest(0, 2, directoryRequestPtr, &save_found[0]);
    xglMcRequest(1, 2, directoryRequestPtr, &save_found[1]);
    save_found[2] = -1;
    xglFontLoad(1, 0);
    for (;;) {
        disc = xglCdDiskCheck();
        if (disc == 1 || disc == 2) {
            gTitleState.disc = disc;
            break;
        }
    }
    while (xglCdServiceIfPending() != 0) {
    }
    xglGetLanguageCode(gTitleTexturePath + 4);
    xglGetLanguageCode(gTitleMenuTexturePath + 4);
    gTitleState.textures = (void *) 0xE00000;
    fileSize = xglCdGetFileSize(gTitleMenuTexturePath);
    xglCdReadFile(gTitleMenuTexturePath, gTitleState.textures, 0, 0);
    gTitleState.tagValue = (s32) gTitleState.textures + ((fileSize + (TITLE_DATA_ALIGN - 1)) & -TITLE_DATA_ALIGN);
    if (xglCdGetFileSize(gTitleTexturePath) > 0) {
        PngContext pngContext;
        s32 texBase = gTitleState.tagValue;
        s32 pngWork = texBase + TITLE_PNG_WORK_OFFSET;

        pngContext.fileData = (u8 *) (texBase + TITLE_IMAGE_REGION_SIZE);
        pngContext.pixels = (void *) texBase;
        xglCdReadFile(gTitleTexturePath, pngContext.fileData, 0, 0);
        pngContextInit(&pngContext, (void *) pngWork);
        pngContextReadInfo(&pngContext);
        pngContextReadImage(&pngContext, (void *) gTitleState.tagValue);
    }
    gTitleState.backgroundTag = gTitleState.tagValue + TITLE_IMAGE_REGION_SIZE;
    if (xglCdGetFileSize(gTitleBackgroundPath) > 0) {
        PngContext pngContext;
        s32 backgroundBase = gTitleState.backgroundTag;
        s32 pngWork = backgroundBase + TITLE_PNG_WORK_OFFSET;

        pngContext.fileData = (u8 *) (backgroundBase + TITLE_IMAGE_REGION_SIZE);
        pngContext.pixels = (void *) backgroundBase;
        xglCdReadFile(gTitleBackgroundPath, pngContext.fileData, 0, 0);
        pngContextInit(&pngContext, (void *) pngWork);
        pngContextReadInfo(&pngContext);
        pngContextReadImage(&pngContext, (void *) gTitleState.backgroundTag);
    }
    gTitleState.model = (u8 *) (gTitleState.backgroundTag + TITLE_IMAGE_REGION_SIZE);
    fileSize = xglCdGetFileSize(gTitleModelPath);
    gTitleState.motion = gTitleState.model + ((fileSize + (TITLE_DATA_ALIGN - 1)) & -TITLE_DATA_ALIGN);
    fileSize = xglCdGetFileSize(gTitleMotionPath);
    soundWorkSource(0, (int) gTitleState.motion + ((fileSize + (TITLE_DATA_ALIGN - 1)) & -TITLE_DATA_ALIGN), 0x80000);
    {
        u8 *modelBase = gTitleState.model;

        xglCdReadFile(gTitleModelPath, modelBase, 0, 0);
        modelBase += 0x40;
        gTitleState.model = modelBase + ((s32 *) modelBase)[0];
        gTitleState.modelB = modelBase + ((s32 *) modelBase)[2];
        gTitleState.modelC = modelBase + ((s32 *) modelBase)[4];
    }
    xglCdReadFile(gTitleMotionPath, gTitleState.motion, 0, 0);
    XenoActorPoolInitDefault();
    actor = XenoActorAlloc();
    gTitleState.actor = actor;
    axes = (TitleActorAxes *) actor;
    axes->position.vector.x = axes->position.vector.y = axes->position.vector.z = 0.0f;
    axes->rotation.vector.x = axes->rotation.vector.y = axes->rotation.vector.z = 0.0f;
    actor->rsrc[0] = gTitleState.model;
    actor->rsrc[1] = gTitleState.modelB;
    actor->rsrc[2] = gTitleState.modelC;
    actor->rsrc[4] = gTitleState.motion;
    XenoActorRebuildBuffers(actor);
    XenoActorSetMode(actor, 0);
    travel = &xglStudioGetCamera2(0)->travel;
    travel->fov = 0.69813174f;
    travel->position.x = -0.13f;
    travel->position.y = -1.3f;
    travel->position.z = 10.0f;
    travel->fov_velocity = 0.0f;
    travel->scale = 0.0f;
    travel->rotation.x = 0.0f;
    travel->rotation.y = 0.0f;
    travel->rotation.z = 0.0f;
    for (i = 0; i < TITLE_LIGHT_DIRECTION_COUNT; i++) {
        Vector4 direction;
        Matrix4 matrix;

        xglMatrixStackUnit();
        xglMatrixStackRotX(gTitleLightAngles[i][0]);
        xglMatrixStackRotY(gTitleLightAngles[i][1]);
        xglMatrixStackSave(matrix);
        xglVectorMulMat(&direction, matrix, &gTitleLightDirection);
        gTitleState.lights[i][0] = direction.x;
        gTitleState.lights[i][1] = direction.y;
        gTitleState.lights[i][2] = direction.z;
    }
    for (i = 0; i < TITLE_LIGHT_POINT_COUNT; i++) {
        gTitleState.lights[i + TITLE_LIGHT_DIRECTION_COUNT][0] = gTitleLightPoints[i].x;
        gTitleState.lights[i + TITLE_LIGHT_DIRECTION_COUNT][1] = gTitleLightPoints[i].y;
        gTitleState.lights[i + TITLE_LIGHT_DIRECTION_COUNT][2] = gTitleLightPoints[i].z;
    }
    pxySetHeaderScanEnabled(1);
    do {
        xglSleep();
        mcStatus[0].value = xglMcMain();
    } while (mcStatus[0].pair.slot0 == LOGO_MC_STATUS_BUSY || mcStatus[0].pair.slot0 == LOGO_MC_STATUS_ERROR || mcStatus[0].pair.slot1 == LOGO_MC_STATUS_BUSY || mcStatus[0].pair.slot1 == LOGO_MC_STATUS_ERROR);
    if (save_found[0] > 0 || save_found[1] > 0 || save_found[2] > 0) {
        gTitleState.selectedGroup = 1;
    } else {
        gTitleState.selectedGroup = 0;
    }
    gTitleState.unk_24 = -1;
    gTitleState.groupSlot[0] = 0;
    gTitleState.groupSlot[1] = 1;
    gTitleState.groupSlot[2] = 2;
    gTitleState.groupSlot[3] = -1;
    inputLockout = TITLE_INPUT_LOCKOUT_FRAMES;
    titleSendFrameTags();
    gTitleState.fade_level = TITLE_FADE_MAX;
    gTitleState.unk_2A = 96;
    gTitleState.menuAlpha = TITLE_ALPHA_MAX;
    gTitleState.unk_2E = 0;
    moviePlayerSetDimensions(512, 448);
    moviePlayerSetupObject(&movie, 0x1400000, 0);
    movie.origin_y = 20;
    movie.volume = 0;
    titleAdvanceMovie((s32) &movie, 1);
    for (;;) {
        if (PadData[0].held & PAD_SQUARE) {
            gTitleState.menuAlpha -= 16;
            if (gTitleState.menuAlpha < 0) {
                gTitleState.menuAlpha = 0;
            }
        } else {
            gTitleState.menuAlpha += 16;
            if (gTitleState.menuAlpha > TITLE_ALPHA_MAX) {
                gTitleState.menuAlpha = TITLE_ALPHA_MAX;
            }
        }
        if (gTitleState.menuAlpha == TITLE_ALPHA_MAX) {
            if (inputLockout > 0) {
                inputLockout--;
            } else if (gTitleState.fade_level == 0 && (PadData[0].pressed & (PAD_START | PAD_CIRCLE)) != 0 && (PadData[0].held & PAD_SOFT_RESET_HELD) == 0) {
                goto accepted; /* kept: a break here changes the code */
            }
            moveDir = 0;
            padRepeat = PadData[0].directionRepeated;
            if ((padRepeat & PAD_UP) != 0) {
                moveDir = -1;
            }
            if ((padRepeat & PAD_DOWN) != 0) {
                moveDir = 1;
            }
            if (moveDir != 0) {
                nextGroup = gTitleState.selectedGroup;
                for (;;) {
                    nextGroup += moveDir;
                    if (nextGroup < 0) {
                        nextGroup = 0;
                        break;
                    }
                    if (nextGroup >= TITLE_GROUP_COUNT) {
                        nextGroup = gTitleState.selectedGroup;
                        break;
                    }
                    if (gTitleState.groupSlot[nextGroup] != -1) {
                        break;
                    }
                }
                if (nextGroup != gTitleState.selectedGroup) {
                    gTitleState.selectedGroup = nextGroup;
                    seVoiceStartDefault(TITLE_VOICE_CURSOR_MOVE);
                    if (inputLockout < TITLE_INPUT_LOCKOUT_FRAMES) {
                        inputLockout = TITLE_INPUT_LOCKOUT_FRAMES;
                    }
                }
            }
        }
        if (gTitleState.fade_level > 0) {
            gTitleState.fade_level -= 4;
            if (gTitleState.fade_level < 0) {
                gTitleState.fade_level = 0;
            }
        }
        titleFrameHookNoOp();
        if (frames < TITLE_FRAMES_DONE) {
            frames++;
            if (frames > TITLE_SOUND_START_FRAMES) {
                frames = TITLE_FRAMES_DONE;
                soundSlotStop(0);
                soundSlotStartNumbered(0, gTitleSoundFile);
                soundSlotSetVolume(0, 0, 0);
                soundSlotSetVolume(0, 96, 1);
            }
        }
        if (moviePlayerUpdate(&movie) != 0) {
            titleAdvanceMovie((s32) &movie, 0);
        }
        pxyModelRenderStateLoadLight(gTitleState.lights);
        pxyEnableFlag800000();
        nmlModelSetFlagBit80000();
        pxyEnableFlag8();
        XenoActorDoit();
        XenoActorDisp();
        titleDrawMenu();
        frameEndHook();
        xglSleep();
    }
accepted:
    seVoiceStartDefault(TITLE_VOICE_ACCEPT);
    moviePlayerReleaseHandle(&movie);
    soundWorkSource(0, 0, 0);
    XenoActorPoolInitDefault();
    titleSendFrameTags();
    xglSleep();
    switch (gTitleState.selectedGroup) {
    case -2:
        gGameBootMode = -2;
        return titleNoGroupResult();
    case -1:
        return TITLE_ENTRY(1, logoShowSlides);
    case 0:
    case 1:
    case 2:
    case 3:
        switch (i = gTitleState.groupSlot[gTitleState.selectedGroup]) {
        case 0:
            titleFadeTransition(0);
            gGameBootMode = 0;
            if (saveScreenRun(2) == 0) {
                return 0;
            }
            titleSendFrameTags();
            titleFadeTransition(0);
            return TITLE_ENTRY(2, Game);
        case 1:
            titleFadeTransition(0);
            gGameBootMode = 1;
            if (saveScreenRun(1) == 0) {
                return 0;
            }
            return TITLE_ENTRY(2, Game);
        case 2:
            titleFadeTransition(0);
            gGameBootMode = 2;
            return TITLE_ENTRY(2, runGuardedStep);
        case 4:
            titleFadeTransition(1);
            return -1;
        default:
            return 0;
        }
    case 4:
        titleFadeTransition(-1);
        gGameBootMode = -1;
        return TITLE_ENTRY(2, Game);
    default:
        return 0;
    }
}
