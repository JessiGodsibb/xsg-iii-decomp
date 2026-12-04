/* header_harvest: hand-maintained (ov01 logo.c, shared with title.c). */
#ifndef INCLUDE_OV01_LOGO_H
#define INCLUDE_OV01_LOGO_H

#include "shared.h"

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
    } pair;
} McSlotState;

typedef struct McRequestParam {
    int file;
    void *directoryBuffer;
    int unk_08;
    s32 (*statusCheck)(s32 memoryCardStatus);
} McRequestParam;

extern unsigned char gMcDirectoryBuffer[];

/* The memory-card API of main used by the logo and title screens. */
int xglMcMain(void);
int xglMcRequest(int port, int request, void *param, int *result);

/* A GS direct-data buffer of the title frame: the tag dword at +0x30 and two words at +0x70 and +0x74. */
typedef struct TitleVifBuffer {
    unsigned char unmodeled_00[0x30];
    u64 gs_tag;
    unsigned char unmodeled_38[0x38];
    u32 ofs_70;
    u32 ofs_74;
} TitleVifBuffer;

/* The splat piece gTitleVifPiece: the blank-row words at +0x40..+0x4c and the frame tag buffer at +0xB0. */
typedef struct TitleVifPiece {
    unsigned char unmodeled_00[0x40];
    u32 blank_rows[4];
    unsigned char unmodeled_50[0x60];
    TitleVifBuffer frameTags;               /* +0xB0 */
} TitleVifPiece;

extern TitleVifPiece gTitleVifPiece;

void logoShowSlides(void);

#endif /* INCLUDE_OV01_LOGO_H */
