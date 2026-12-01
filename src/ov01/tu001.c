#include "common.h"
#include "main/tu007.h"
#include "shared.h"
#include "main/xgl_2.h"
#include "gs.h"
#include "main/xgl_font.h"
#include "main/Packet.h"
#include "main/xenoActor.h"
#include "main/movie_player.h"
#include "main/xc_decode.h"

int xglMcMain(void);
void xglSleep(void);
void deviceCheckStepEmpty(void);
void xglFontPrintDirect(const char *text);
extern const char gDeviceCheckText[];

/* Device check of the logo screen: runs the memory-card query, then prints the device-check text. */
int device_check_sync(void) {
    int memoryCardStatus;

    memoryCardStatus = xglMcMain();
    deviceCheckStepEmpty();
    xglSleep();
    xglFontPrintDirect(gDeviceCheckText);
    return memoryCardStatus;
}

extern PadRecord PadData[2];
extern unsigned char gVsyncsPerFrame;

int logoWaitPad(void)
{
    /* The single-pass loop keeps the original's branch layout. */
    do {
        gVsyncsPerFrame = 2;
        while (PadData[0].setupState != 0xFF && PadData[0].setupState != 0) {
            device_check_sync();
        }
        return 1;
    } while (0);
}

/* Card-check gate of the logo screen: always returns 1 in this build, so the card check always runs. */
int hdd_check(void) {
    return 1;
}

typedef int s32;
typedef signed char s8;
void xglMcReset();

s32 logoMcStatusCheck(s32 memoryCardStatus) {
    if (memoryCardStatus >= 0) {
        xglMcReset();
    }
    return -1;
}

/* The card states of xglMcMain (X2 src/ov02/logo.c). */
#define LOGO_MC_STATUS_READY 1
#define LOGO_MC_STATUS_UNFORMATTED 2
#define LOGO_MC_STATUS_ERROR 0x80
#define LOGO_MC_STATUS_BUSY 0xFF

typedef union McSlotState {
    int value;
    struct {
        short slot0;
        short slot1;
    } slot;
} McSlotState;

typedef struct McRequestParam {
    int file;
    void *data;
    int unk_08;
    s32 (*statusCheck)(s32 memoryCardStatus);
} McRequestParam;

extern unsigned char gMcDirectoryBuffer[];
extern const char **gLogoTexts;
int xglMcRequest(int port, int request, void *param, int *result);
void seVoiceStartDefault(unsigned int voice);
void xglFontPrint(int x, int y, int color, const char *text);

void mc_check(void)
{
    McSlotState screen_state[4];
    int free_kb[2];
    McRequestParam directory_request;
    McRequestParam *request;
    int save_count[2];
    McSlotState wait_state[4];
    const char *warning;
    const char *capacity_warning;
    int warning_mask;
    int busy;
    int i;

    for (i = 7; i >= 0; i--) {
        screen_state[0].value = device_check_sync();
    }
    free_kb[0] = 0;
    free_kb[1] = 0;
    warning = 0;
    save_count[0] = 0;
    save_count[1] = 0;
    request = &directory_request;
    do {
        i = 0;
        xglMcRequest(0, 1, 0, &free_kb[0]);
        xglMcRequest(1, 1, 0, &free_kb[1]);
        busy = 0;
        directory_request.file = -1;
        directory_request.data = gMcDirectoryBuffer;
        directory_request.unk_08 = 0;
        directory_request.statusCheck = logoMcStatusCheck;
        xglMcRequest(0, 3, request, &save_count[0]);
        xglMcRequest(1, 3, request, &save_count[1]);
        /* Nine stable polls in a row; the reset is outside the inner loop, as in the original's block order. */
        for (;;) {
        do {
            screen_state[0].value = device_check_sync();
            if (screen_state[0].slot.slot0 == LOGO_MC_STATUS_ERROR || screen_state[0].slot.slot1 == LOGO_MC_STATUS_ERROR) {
                busy = 1;
                i = 0;
            }
            if (screen_state[0].slot.slot0 == LOGO_MC_STATUS_BUSY || screen_state[0].slot.slot1 == LOGO_MC_STATUS_BUSY) {
                goto reset;
            }
            i++;
        } while (i < 9);
        break;
    reset:
        i = 0;
        }
        if (busy == 0) {
            capacity_warning = gLogoTexts[0];
            if (screen_state[0].slot.slot0 != LOGO_MC_STATUS_READY && screen_state[0].slot.slot0 != LOGO_MC_STATUS_UNFORMATTED && screen_state[0].slot.slot1 != LOGO_MC_STATUS_READY
                && screen_state[0].slot.slot1 != LOGO_MC_STATUS_UNFORMATTED) {
                warning = gLogoTexts[1];
            } else {
                warning_mask = 0;
                do {
                    if (screen_state[0].slot.slot0 == LOGO_MC_STATUS_UNFORMATTED || screen_state[0].slot.slot1 == LOGO_MC_STATUS_UNFORMATTED) {
                        break;
                    }
                    if (screen_state[0].slot.slot0 == LOGO_MC_STATUS_READY) {
                        if (save_count[0] <= 0 && free_kb[0] < 95) {
                            warning_mask = 1;
                        } else {
                            break;
                        }
                    }
                    if (screen_state[0].slot.slot1 == LOGO_MC_STATUS_READY) {
                        if (save_count[1] <= 0 && free_kb[1] < 95) {
                            warning_mask = warning_mask | 2;
                        } else {
                            warning_mask = 0;
                        }
                    }
                } while (0);
                switch (warning_mask) {
                case 0:
                    warning = 0;
                    break;
                case 1:
                    warning = gLogoTexts[2];
                    break;
                case 2:
                    warning = gLogoTexts[3];
                    break;
                case 3:
                    warning = gLogoTexts[4];
                    break;
                }
            }
            while (warning != 0) {
                xglFontPrint(16, 64, -1, warning);
                if (capacity_warning != 0) {
                    xglFontPrintDirect(capacity_warning);
                }
                xglFontPrintDirect(gLogoTexts[5]);
                if (PadData[0].pressed & PAD_CIRCLE) {
                    seVoiceStartDefault(2);
                    warning = 0;
                    break;
                }
                if (PadData[0].pressed & PAD_CROSS) {
                    seVoiceStartDefault(8);
                    do {
                        wait_state[0].value = device_check_sync();
                        xglFontPrint(16, 64, -1, gLogoTexts[6]);
                        if (PadData[0].pressed & PAD_CROSS) {
                            seVoiceStartDefault(8);
                            break;
                        }
                    } while (screen_state[0].value == wait_state[0].value);
                    break;
                }
                wait_state[0].value = device_check_sync();
                if (screen_state[0].value != wait_state[0].value) {
                    break;
                }
            }
        }
    } while (warning != 0);
    device_check_sync();
}

/* The direct-data packet of one title picture, built in the scratchpad. */
typedef struct TitlePicturePacket {
    u32 giftag[4];                          /* 0x00 */
    u64 texflush[2];                        /* 0x10: A+D, data unused */
    u64 tex0[2];                            /* 0x20: packed TEX0_1 */
    u32 rgbaq[4];                           /* 0x30 */
    u32 uv0[4];                             /* 0x40 */
    u32 xyz0[4];                            /* 0x50 */
    u32 uv1[4];                             /* 0x60 */
    u32 xyz1[4];                            /* 0x70 */
} TitlePicturePacket;

#define TITLE_PICTURE_PACKET ((TitlePicturePacket *) (SCRATCHPAD_BASE + 0x100))
#define TITLE_PICTURE_GIFTAG_LO 0x8001       /* NLOOP 1, EOP */
#define TITLE_PICTURE_GIFTAG_HI 0x708B4000   /* PRE, PRIM sprite (textured), 7 registers */
#define TITLE_PICTURE_GIFTAG_REGS 0x0535316E /* A+D, TEX0_1, RGBAQ, UV, XYZ2, UV, XYZ2 */
#define TITLE_PICTURE_TEX0 0x5982E4000ULL
#define TITLE_PICTURE_WIDTH 20
#define TITLE_PICTURE_HEIGHT 24

extern u32 gTitlePictureTextureA[];
extern u32 gTitlePictureTextureB[];
extern u64 gTitlePictureUploadPacket[];
void sceVif1PkCnt(void *packet, unsigned int count);
void sceVif1PkRef(void *packet, const void *data, unsigned int qwc, unsigned int a3, unsigned int a4, unsigned int a5);
void sceVif1PkCloseDirectHLCode(XglPacket *packet);
void sceVif1PkOpenDirectHLCode(XglPacket *packet, unsigned int count);
void sceVif1PkAddDirectDataN(XglPacket *packet, const void *data, unsigned int qwc);

/* Font draw callback: sends one of two title pictures as a sprite at the cursor's position. */
void titlePictureDraw(FontDrawCursor *cursor, s32 second);

void titlePictureDraw(FontDrawCursor *cursor, s32 second)
{
    TitlePicturePacket *picture;
    u32 *texture;
    int x0;
    int y0;

    if (cursor->packet->directCode != 0) {
        u32 *state = cursor->packet->directState;
        if (state != 0) {
            sceVif1PkCloseDirectHLCode(cursor->packet);
            if (*state == VIF_CODE_DIRECTHL) {
                cursor->packet->write_cursor -= 4;
            }
        }
    }
    if (second != 0) {
        texture = gTitlePictureTextureB;
    } else {
        texture = gTitlePictureTextureA;
    }
    sceVif1PkRef(cursor->packet, gTitlePictureUploadPacket, 7, 0, 0, 0);
    sceVif1PkRef(cursor->packet, texture, 0x3C, 0, 0x5100003C, 0);
    sceVif1PkCnt(cursor->packet, 0);
    sceVif1PkOpenDirectHLCode(cursor->packet, 0);
    x0 = (((s16) cursor->offset_x + (s16) cursor->x) << 4) - 8;
    y0 = (((s16) cursor->offset_y + (s16) cursor->y) << 4) - 9;
    picture = TITLE_PICTURE_PACKET;
    cursor->x += 20;
    picture->giftag[0] = TITLE_PICTURE_GIFTAG_LO;
    picture->giftag[1] = TITLE_PICTURE_GIFTAG_HI;
    picture->giftag[2] = TITLE_PICTURE_GIFTAG_REGS;
    picture->giftag[3] = 0;
    picture->texflush[1] = GS_TEXFLUSH;
    picture->rgbaq[0] = 0x80;
    picture->rgbaq[1] = 0x80;
    picture->rgbaq[2] = 0x80;
    picture->rgbaq[3] = 0x80;
    picture->tex0[0] = TITLE_PICTURE_TEX0;
    picture->uv0[0] = 0;
    picture->uv0[1] = 0;
    picture->xyz0[0] = x0;
    picture->xyz0[1] = y0;
    picture->xyz0[2] = cursor->depth;
    picture->xyz0[3] = 0;
    picture->uv1[0] = TITLE_PICTURE_WIDTH << 4;
    picture->uv1[1] = TITLE_PICTURE_HEIGHT << 4;
    picture->xyz1[0] = x0 + (TITLE_PICTURE_WIDTH << 4);
    picture->xyz1[1] = y0 + (TITLE_PICTURE_HEIGHT << 4);
    picture->xyz1[2] = cursor->depth;
    picture->xyz1[3] = 0;
    sceVif1PkAddDirectDataN(cursor->packet, picture, 8);
}

extern s8 gLogoShown;
extern char gLogoTextLanguage[];
extern const char gLogoFontModeText[];

int logoWaitPad(void);
void mc_check(void);
void logoShowSlides(void);
int hdd_check(void);
void xglRenderClearFrame(void);
void xglRenderClearColor(u32 color);
void xglRenderDispEnvFlagSet(void);
unsigned short xglGetLanguageCode(char *buffer);

void LogoFirst(void)
{
    u32 *words;
    u32 *limit;
    u8 *dst;
    u8 *src;
    u32 base;
    u32 *first;
    s16 code; /* 16-bit character code: the original does its arithmetic in HImode */

    gLogoShown = 1;
    xglRenderClearFrame();
    xglRenderClearColor(0x80000000);
    xglSleep();
    xglRenderDispEnvFlagSet();
    xglGetLanguageCode(gLogoTextLanguage);
    gLogoTexts = (const char **) 0xE00000;
    xglCdReadFile(gLogoTextLanguage - 4, (void *) 0xE00000, 0, 0);
    limit = (u32 *) gLogoTexts + 0x400;
    words = (u32 *) gLogoTexts;
    while (words < limit) {
        u32 value = *words + (u32) gLogoTexts;

        *words = value;
        if (words == (u32 *) gLogoTexts) {
            limit = (u32 *) value;
        }
        words++;
    }
    words = (u32 *) gLogoTexts;
    while (words < limit) {
        src = (u8 *) *words;
        dst = src;
        do {
            code = (s8) *src++;
            if (code == '\\') {
                code = (s8) *src++;
                if (code == 'n') {
                    code = 0xA;
                } else if (code == 'm') {
                    *dst++ = '9';
                    code = '5';
                } else if (code == 'b') {
                    dst[0] = 0x17;
                    dst[1] = (u32) titlePictureDraw >> 16;
                    dst[2] = (u32) titlePictureDraw >> 8;
                    dst[3] = (u32) titlePictureDraw;
                    dst[4] = 0;
                    dst[5] = 0;
                    dst[6] = 0;
                    dst += 7;
                    code = (s8) src[5] + 0xD0;
                    src += 6;
                } else if ((u32) (code - '0') < 8) {
                    u32 octal = 0;

                    do {
                        octal = octal * 8 + (code & 7);
                        code = (s8) *src++;
                    } while ((u32) (code - '0') < 8);
                    src--;
                    code = (s16) (octal + 0x100);
                }
            } else if ((s8) code < 0) {
                *dst++ = code;
                code = (s8) *src++;
            }
            *dst++ = code;
        } while (code != 0);
        words++;
    }
    logoWaitPad();
    if (hdd_check() != 0) {
        mc_check();
    }
    xglFontPrintDirect(gLogoFontModeText);
    logoShowSlides();
}

/* A GS direct-data buffer of the title frame: the tag dword at +0x30 and two words at +0x70 and +0x74. */
typedef struct TitleVifBuffer {
    unsigned char unmodeled_00[0x30];
    u64 gs_tag;
    unsigned char unmodeled_38[0x38];
    u32 ofs_70;
    u32 ofs_74;
} TitleVifBuffer;

/* The render-state halfwords read here: the frame width at +0x0c, the height at +0x0e, the display base at +0x16. */
typedef struct TitleRenderBase {
    unsigned char unmodeled_00[0x0c];
    unsigned short width;
    unsigned short height;
    unsigned char unmodeled_10[0x06];
    unsigned short display_base;
} TitleRenderBase;

/* The splat piece gTitleVifPiece: the blank-row words at +0x40..+0x4c and the frame tag buffer at +0xB0. */
typedef struct TitleVifPiece {
    unsigned char unmodeled_00[0x40];
    u32 blank_rows[4];
    unsigned char unmodeled_50[0x60];
    TitleVifBuffer frameTags;               /* +0xB0 */
} TitleVifPiece;

void *xglPacketGetCurrent(void);
void sceVif1PkCnt(void *packet, unsigned int count);
void sceVif1PkAddDataN(void *packet, const void *data, unsigned int qwc);
void sceVif1PkRef(void *packet, const void *data, unsigned int qwc, unsigned int a3, unsigned int a4, unsigned int a5);
extern TitleRenderBase D_4C8390;
extern TitleVifPiece gTitleVifPiece;

extern TitleVifBuffer gTitleSpritePacket;
extern TitleVifBuffer gTitleWidthTagPacket;
extern u64 gCreditHeaderPacket[];
extern u64 gCreditSpacerPacket[];
extern u64 gCreditFooterPacket[];
extern u8 gBlankRowValue;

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

/* One half of the credit roll band: 0x7000 quadwords (0x70000 bytes), so the second half is the next element. */
typedef struct CreditHalf {
    unsigned char quadwords[0x70000];
} CreditHalf;

/* Credit roll band: sends the header and the two credit halves of the band, then the blank rows below it. */
void logoDrawCreditBand(CreditHalf *creditBand, int rowsDrawn) {
    void *packet;

    packet = xglPacketGetCurrent();
    if (creditBand != 0) {
        gCreditHeaderPacket[4] = ((u64)D_4C8390.display_base << 37) | (0x8000ULL << 36);
        sceVif1PkCnt(packet, 0);
        sceVif1PkAddDataN(packet, gCreditHeaderPacket, 0x18);
        sceVif1PkRef(packet, gCreditSpacerPacket, 2, 0, 0, 0);
        sceVif1PkRef(packet, creditBand, 0x7000, 0, 0x51007000, 0);
        sceVif1PkRef(packet, gCreditSpacerPacket, 2, 0, 0, 0);
        sceVif1PkRef(packet, creditBand + 1, 0x7000, 0, 0x51007000, 0);
        sceVif1PkRef(packet, gCreditFooterPacket, 3, 0, 0, 0);
    }
    if (rowsDrawn < 128) {
        gTitleVifPiece.blank_rows[3] = 128 - rowsDrawn;
        gTitleVifPiece.blank_rows[2] = gBlankRowValue;
        gTitleVifPiece.blank_rows[1] = gBlankRowValue;
        gTitleVifPiece.blank_rows[0] = gBlankRowValue;
        sceVif1PkCnt(packet, 0);
        sceVif1PkAddDataN(packet, &gTitleVifPiece, 28);
    }
}

/* Reads mnu\credit.bin, decodes its JPEG frames and scrolls the credits in. */
typedef struct CreditJpegControl {
    u32 source;                              /* +0x00: compressed data address */
    u32 target;                              /* +0x04: decoded frame destination */
    u32 unmodeled_08[6];
} CreditJpegControl;

/* The command built for func_001B70F0: a flag, a size tag and the data it names. */
typedef struct CreditCommand {
    u32 flag;                                /* +0x00 */
    u32 size;                                /* +0x04 */
    void *data;                              /* +0x08 */
    u32 unmodeled_0c[5];
} CreditCommand;

extern s8 gLogoShown;
extern const char gCreditPath[];
extern u8 gEmitterModelTable[];
extern u8 gFontBuffer[];
extern u8 D_3635C0[];
extern u8 D_3935C0[];
extern u8 gBufferArena[];
extern u8 D_3C75C0[];
extern u8 D_3D15C0[];

void xglRenderClearDepth(void);
void xglCdReadQueueClear(void);
void func_001B6BD8(void);
void func_001B5F28(int channel, int debugPrint, void (*callback)(int));
int xglJpegDecode(void *control);
void *memset(void *destination, int value, unsigned int count);

void logoShowSlides(void) {
    CreditJpegControl control;
    CreditCommand command;
    u32 *table;
    u32 size;
    int count;
    u32 imageBase;
    u32 dest;
    int i;
    int state;
    int pos;
    CreditHalf *band;
    int brightness;
    int alignMask;

    table = (u32 *)0xE00000;
    dest = 0xF00000;
    xglRenderClearDepth();
    xglCdReadFile(gCreditPath, (void *)0xE00000, 0, CD_NOTIFY_DUMMY);

    size = *table;
    *table = 0;
    count = size >> 2;
    imageBase = ((size + 0x43) & ~0x3F) + (u32)table;
    if (count != 0) {
        alignMask = -64;
        i = count;
        do {
            i--;
            memset(&control, 0, 0x20);
            control.source = imageBase + ((*table + 0x3F) & alignMask);
            control.target = dest;
            xglJpegDecode(&control);
            *table = dest;
            dest += 0x100000;
            table++;
        } while (i != 0);
    }

    if (gLogoShown != 0) {
        xglCdReadQueueClear();
        func_001B6BD8();
        xcBlockClear(&command);
        command.flag = 2;
        command.size = 0x03100001;
        command.data = gEmitterModelTable;
        func_001B70F0((XcLoadCommand *) &command);
        command.size = 0x09000001;
        command.data = gFontBuffer;
        func_001B70F0((XcLoadCommand *) &command);
        command.size = 0x04000002;
        command.data = D_3635C0;
        func_001B70F0((XcLoadCommand *) &command);
        command.size = 0x04000001;
        command.data = D_3935C0;
        func_001B70F0((XcLoadCommand *) &command);
        command.size = 0x09000004;
        command.data = gBufferArena;
        func_001B70F0((XcLoadCommand *) &command);
        command.size = 0x09010004;
        command.data = D_3C75C0;
        func_001B70F0((XcLoadCommand *) &command);
        command.size = 0x09010003;
        command.data = D_3D15C0;
        func_001B70F0((XcLoadCommand *) &command);
    }

    i = 0;
    gBlankRowValue = 0;
    if (count != 0) {
        do {
            state = 0;
            band = ((CreditHalf **) 0xE00000)[i];
            pos = 0;
            do {
                switch (state) {
                case 0:
                    pos = 0;
                    state = 1;
                    /* fall through */
                case 1:
                    brightness = pos;
                    pos += 4;
                    logoDrawCreditBand(band, brightness);
                    if (pos < 0x80)
                        break;
                    pos = 0x3C;
                    state = 2;
                    /* fall through */
                case 2:
                    logoDrawCreditBand(band, 0x80);
                    if (PadData[0].pressed & (PAD_START | PAD_CROSS | PAD_CIRCLE)) {
                        state = 4;
                        break;
                    }
                    if (i <= 0) {
                        gBlankRowValue = 0xFF;
                    } else {
                        gBlankRowValue = 0;
                    }
                    if (pos > 0) {
                        pos--;
                        break;
                    }
                    pos = 0x80;
                    state = 3;
                    /* fall through */
                case 3:
                    brightness = pos;
                    pos -= 4;
                    logoDrawCreditBand(band, brightness);
                    if (pos <= 0)
                        state = 4;
                    break;
                }
                xglSleep();
            } while (state != 4);
            if (i == 0) {
                i = 1;
            }
            i++;
        } while (i < count);
    }
    gBlankRowValue = 0;
    logoDrawCreditBand(0, 0);
    xglSleep();
    logoDrawCreditBand(0, 0);
    xglSleep();
    func_001B5F28(3, 1, 0);
}

int titleNoGroupResult(void) {
    return 0;
}

void titleSendFrameTags(void) {
    void *packet;
    TitleVifBuffer *frameTagBuffer;
    unsigned int tagBit;

    tagBit = 0x80000;

    packet = xglPacketGetCurrent();
    frameTagBuffer = &gTitleVifPiece.frameTags;
    frameTagBuffer->gs_tag = 0x24020000 | (D_4C8390.width << 5) | (0xE400ULL << 20);
    sceVif1PkCnt(packet, 0);
    sceVif1PkAddDataN(packet, frameTagBuffer, 20);
    gTitleSpritePacket.gs_tag = D_4C8390.height | tagBit;
    gTitleSpritePacket.ofs_70 = 0x8FF8;
    gTitleSpritePacket.ofs_74 = 0x8DF7;
    sceVif1PkAddDataN(packet, &gTitleSpritePacket, 32);
    gTitleSpritePacket.gs_tag = 0x400C0;
    gTitleSpritePacket.ofs_70 = 32760;
    gTitleSpritePacket.ofs_74 = 32759;
    sceVif1PkAddDataN(packet, &gTitleSpritePacket, 32);
    gTitleWidthTagPacket.gs_tag = D_4C8390.width | tagBit;
    sceVif1PkAddDataN(packet, &gTitleWidthTagPacket, 16);
}

void titleFrameHookNoOp(void) {

}

extern s32 gTitleDirectBlock;

void titleSendDirectBlock(void) {
    void *packet;

    packet = xglPacketGetCurrent();
    sceVif1PkCnt(packet, 0U);
    sceVif1PkAddDataN(packet, &gTitleDirectBlock, 0x20U);
}

extern short gTitleBackgroundAlpha;
extern int gTitleBackgroundPacket[];
extern unsigned char gTitleBackgroundUploadPacket[];

void titleSendBackground(XglPacket *packet, s32 tagValue, s32 mode)
{
    int offset = 0;
    int row;

    gTitleBackgroundPacket[27] = gTitleBackgroundAlpha;
    gTitleBackgroundPacket[34] = mode;
    gTitleBackgroundPacket[42] = mode;
    for (row = -0xE0; row < 0xE0; row += 0x70) {
        if (row == 0x70) {
            gTitleBackgroundPacket[27] = 0x80;
        }
        sceVif1PkRef(packet, gTitleBackgroundUploadPacket, 7, 0, 0, 0);
        sceVif1PkRef(packet, (void *) (tagValue + offset), 0x3800, 0, 0x51003800, 0);
        offset += 0x38000;
        gTitleBackgroundPacket[33] = row * 16 + 0x7FF7;
        gTitleBackgroundPacket[41] = row * 16 + 0x86F7;
        sceVif1PkCnt(packet, 0);
        sceVif1PkAddDataN(packet, gTitleBackgroundPacket, 0x2C);
    }
}

void titleSendBackground(XglPacket *packet, s32 tagValue, s32 mode);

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
            if (*openTagWord == 0x51000000) {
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

void titleDrawMenu(void)
{
    XglPacket *packet;
    int group;

    packet = xglPacketGetCurrent();
    sceVif1PkCnt(packet, 0);
    sceVif1PkAddDataN(packet, gTitleMenuPacket, 0xB4);
    xglPacketTextureTrans(gTitleState.textures);
    gTitleSlotPacket.u1 = 0x8C0;
    gTitleSlotPacket.alpha = gTitleState.menuAlpha;
    for (group = 0; group < 4; group++) {
        int posX;
        int posY;
        int width;
        int height;
        int u;
        int y;

        y = gTitleGroupRows[group];
        gTitleSlotPacket.tex0 = 0x2007618669343800;
        height = 0x11;
        u = 0x700;
        posX = 0xB7;
        posY = y + 1;
        width = 0x8D;
        if (gTitleState.selectedGroup != group) {
            gTitleSlotPacket.tex0 = 0x2007630669343800;
            posY = y + 4;
            u = 0x810;
            posX = 0xCF;
            width = 0x5D;
            height = 0xB;
        }
        if (gTitleState.groupSlot[group] != -1) {
            int xPos = posX * 16 + 0x6FF8;
            int yPos = posY * 16 + 0x71F7;

            gTitleSlotPacket.v1 = u + 0x110;
            gTitleSlotPacket.x1 = xPos + width * 16;
            gTitleSlotPacket.y1 = yPos + height * 16;
            gTitleSlotPacket.v0 = u;
            gTitleSlotPacket.x0 = xPos;
            gTitleSlotPacket.y0 = yPos;
            sceVif1PkCnt(packet, 0);
            sceVif1PkAddDataN(packet, &gTitleSlotPacket, 0x34);
        }
    }
    gTitleSlotPacket.u1 = 0x780;
    gTitleSlotPacket.tex0 = 0x2007610669343800;
    for (group = 0; group < 5; group++) {
        int posX;
        int posY;
        int width;
        int height;
        int slot;

        posX = 0xC3;
        posY = gTitleGroupRows[group];
        width = 0x78;
        height = 0x12;
        if (gTitleState.selectedGroup != group) {
            posX = 0xD7;
            width = 0x50;
            posY += 3;
            height = 0xC;
        }
        if (group == 4) {
            break;
        }
        slot = gTitleState.groupSlot[group];
        if (slot != -1) {
            int slotOffset = slot * 0x120;
            int xPos = posX * 16 + 0x6FF8;
            int yPos = posY * 16 + 0x71F7;

            gTitleSlotPacket.x1 = xPos + width * 16;
            gTitleSlotPacket.v1 = slotOffset + 0x120;
            gTitleSlotPacket.y1 = yPos + height * 16;
            gTitleSlotPacket.v0 = slotOffset;
            gTitleSlotPacket.x0 = xPos;
            gTitleSlotPacket.y0 = yPos;
            sceVif1PkCnt(packet, 0);
            sceVif1PkAddDataN(packet, &gTitleSlotPacket, 0x34);
        }
    }
    gTitleSlotPacket.x0 = 0x7C28;
    gTitleSlotPacket.y0 = 0x8577;
    gTitleSlotPacket.x1 = 0x83A8;
    gTitleSlotPacket.y1 = 0x8697;
    gTitleSlotPacket.v0 = gTitleState.disc * 0x120 + 0x360;
    gTitleSlotPacket.v1 = gTitleState.disc * 0x120 + 0x480;
    sceVif1PkCnt(packet, 0);
    sceVif1PkAddDataN(packet, &gTitleSlotPacket, 0x34);
    titleSendBackground(packet, gTitleState.backgroundTag, 0);
    xglFontPrintExtFunc(0, titleVifPacketReopen, 0);
    if (gTitleState.menuAlpha < 0x80) {
        gTitleState.actor->drawFlags |= 0x10000;
        gTitleState.actor->alpha = gTitleState.menuAlpha * 0.0078125f;
    } else {
        gTitleState.actor->drawFlags &= ~0x10000;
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
            gTitleFadeBuffer[6] = 0x24120000 | (D_4C8390.height << 5) | (0xC800ULL << 19);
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
s32 xglSRand();

void titleAdvanceMovie(s32 movie, s32 restartMovie) {
    if (restartMovie != 0) {
        gTitleMovieSlot->movieIndex = 0x31;
    } else {
        gTitleMovieSlot->movieIndex = gMovieIndexTable[(gTitleMovieSlot->movieIndex * 2) + (xglSRand() & 1)];
    }
    moviePlayerStartFile(movie, gTitleMovieSlot);
}

typedef struct PngContext {
    u8 *source;
    void *pixels;
    u8 unmodeled_08[0x58];
} PngContext;

/* titleRun zeroes the actor's position and rotation through float arrays (an alias-0 access). */
typedef union VectorElements {
    float elements[4];
    Vector4 vector;
} VectorElements;

typedef struct TitleActorAxesView {
    unsigned char unmodeled_000[0x20];
    VectorElements position;                /* +0x20 */
    unsigned char unmodeled_030[0x20];
    VectorElements rotation;                /* +0x50 */
} TitleActorAxesView;

void func_00193028(PngContext *context, void *workBuffer);
void func_001930A8(PngContext *context);
void func_001932A8(PngContext *context, void *pixels);
extern unsigned char gGameLoopRuntimeStorage[];
extern const char gTitleFontModeText[];
extern const char gTitleSoundFile[];
extern char *gTitleTexturePath;
extern char *gTitleMenuTexturePath;
extern char *gTitleBackgroundPath;
extern char *gTitleModelPath;
extern char *gTitleMotionPath;
extern float gTitleLightAngles[7][2];
extern Vector4 gTitleLightPoints[8];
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
struct XenoActor *func_0028D670(void);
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
void func_002911C0(void);
void func_002912B0(void);
int saveScreenRun(int mode);

/* The result of Title: the overlay in the top byte, the entry address in the low 24 bits (control_entry.c). */
#define TITLE_ENTRY(overlay, entry) ((unsigned int) (entry) + ((overlay) << 24))

void func_001BAFB8(void);
void runGuardedStep(void);

unsigned int Title(void)
{
    MoviePlayerRecord movie;
    int save_found[3];
    McSlotState mc_status[4];
    McRequestParam mc_request;
    McRequestParam *request;
    CameraTravel *travel;
    struct XenoActor *actor;
    int size;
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
        mc_status[0].value = xglMcMain();
    } while (mc_status[0].slot.slot0 == LOGO_MC_STATUS_BUSY || mc_status[0].slot.slot0 == LOGO_MC_STATUS_ERROR || mc_status[0].slot.slot1 == LOGO_MC_STATUS_BUSY || mc_status[0].slot.slot1 == LOGO_MC_STATUS_ERROR);
    request = &mc_request;
    mc_request.file = -1;
    mc_request.data = gMcDirectoryBuffer;
    xglMcRequest(0, 2, request, &save_found[0]);
    xglMcRequest(1, 2, request, &save_found[1]);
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
    size = xglCdGetFileSize(gTitleMenuTexturePath);
    xglCdReadFile(gTitleMenuTexturePath, gTitleState.textures, 0, 0);
    gTitleState.tagValue = (s32) gTitleState.textures + ((size + 63) & -64);
    if (xglCdGetFileSize(gTitleTexturePath) > 0) {
        PngContext context;
        s32 base = gTitleState.tagValue;
        s32 work = base + 0x1E0000;

        context.source = (u8 *) (base + 0xE0000);
        context.pixels = (void *) base;
        xglCdReadFile(gTitleTexturePath, context.source, 0, 0);
        func_00193028(&context, (void *) work);
        func_001930A8(&context);
        func_001932A8(&context, (void *) gTitleState.tagValue);
    }
    gTitleState.backgroundTag = gTitleState.tagValue + 0xE0000;
    if (xglCdGetFileSize(gTitleBackgroundPath) > 0) {
        PngContext context;
        s32 base = gTitleState.backgroundTag;
        s32 work = base + 0x1E0000;

        context.source = (u8 *) (base + 0xE0000);
        context.pixels = (void *) base;
        xglCdReadFile(gTitleBackgroundPath, context.source, 0, 0);
        func_00193028(&context, (void *) work);
        func_001930A8(&context);
        func_001932A8(&context, (void *) gTitleState.backgroundTag);
    }
    gTitleState.model = (u8 *) (gTitleState.backgroundTag + 0xE0000);
    size = xglCdGetFileSize(gTitleModelPath);
    gTitleState.motion = gTitleState.model + ((size + 63) & -64);
    size = xglCdGetFileSize(gTitleMotionPath);
    soundWorkSource(0, (int) gTitleState.motion + ((size + 63) & -64), 0x80000);
    {
        u8 *base = gTitleState.model;

        xglCdReadFile(gTitleModelPath, base, 0, 0);
        base += 0x40;
        gTitleState.model = base + ((s32 *) base)[0];
        gTitleState.modelB = base + ((s32 *) base)[2];
        gTitleState.modelC = base + ((s32 *) base)[4];
    }
    xglCdReadFile(gTitleMotionPath, (void *) gTitleState.motion, 0, 0);
    XenoActorPoolInitDefault();
    actor = func_0028D670();
    gTitleState.actor = actor;
    ((TitleActorAxesView *) actor)->position.elements[0] = ((TitleActorAxesView *) actor)->position.elements[1] = ((TitleActorAxesView *) actor)->position.elements[2] = 0.0f;
    ((TitleActorAxesView *) actor)->rotation.elements[0] = ((TitleActorAxesView *) actor)->rotation.elements[1] = ((TitleActorAxesView *) actor)->rotation.elements[2] = 0.0f;
    actor->rsrc[0] = (int) gTitleState.model;
    actor->rsrc[1] = (s32) gTitleState.modelB;
    actor->rsrc[2] = (s32) gTitleState.modelC;
    actor->rsrc[4] = (s32) gTitleState.motion;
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
    for (i = 0; i < 7; i++) {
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
    for (i = 0; i < 8; i++) {
        gTitleState.lights[i + 7][0] = gTitleLightPoints[i].x;
        gTitleState.lights[i + 7][1] = gTitleLightPoints[i].y;
        gTitleState.lights[i + 7][2] = gTitleLightPoints[i].z;
    }
    pxySetHeaderScanEnabled(1);
    do {
        xglSleep();
        mc_status[0].value = xglMcMain();
    } while (mc_status[0].slot.slot0 == LOGO_MC_STATUS_BUSY || mc_status[0].slot.slot0 == LOGO_MC_STATUS_ERROR || mc_status[0].slot.slot1 == LOGO_MC_STATUS_BUSY || mc_status[0].slot.slot1 == LOGO_MC_STATUS_ERROR);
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
    inputLockout = 4;
    titleSendFrameTags();
    gTitleState.fade_level = 128;
    gTitleState.unk_2A = 96;
    gTitleState.menuAlpha = 128;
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
            if (gTitleState.menuAlpha > 128) {
                gTitleState.menuAlpha = 128;
            }
        }
        if (gTitleState.menuAlpha == 128) {
            if (inputLockout > 0) {
                inputLockout--;
            } else if (gTitleState.fade_level == 0 && (PadData[0].pressed & (PAD_START | PAD_CIRCLE)) != 0 && (PadData[0].held & PAD_SOFT_RESET_HELD) == 0) {
                goto accepted;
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
                    if (nextGroup >= 4) {
                        nextGroup = gTitleState.selectedGroup;
                        break;
                    }
                    if (gTitleState.groupSlot[nextGroup] != -1) {
                        break;
                    }
                }
                if (nextGroup != gTitleState.selectedGroup) {
                    gTitleState.selectedGroup = nextGroup;
                    seVoiceStartDefault(1);
                    if (inputLockout < 4) {
                        inputLockout = 4;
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
        if (frames < 0x1000) {
            frames++;
            if (frames > 150) {
                frames = 0x1000;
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
        func_002911C0();
        func_002912B0();
        titleDrawMenu();
        deviceCheckStepEmpty();
        xglSleep();
    }
accepted:
    seVoiceStartDefault(2);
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
            return TITLE_ENTRY(2, func_001BAFB8);
        case 1:
            titleFadeTransition(0);
            gGameBootMode = 1;
            if (saveScreenRun(1) == 0) {
                return 0;
            }
            return TITLE_ENTRY(2, func_001BAFB8);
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
        return TITLE_ENTRY(2, func_001BAFB8);
    default:
        return 0;
    }
}
