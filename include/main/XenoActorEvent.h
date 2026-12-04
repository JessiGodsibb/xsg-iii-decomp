/* header_harvest: hand-maintained (XenoActorEvent.c / XenoActorEvent_Effect.c split 2026-12-04). */
#ifndef INCLUDE_MAIN_XENOACTOREVENT_H
#define INCLUDE_MAIN_XENOACTOREVENT_H

#include "main/xenoActor.h"

/* Actor table of the current event record (actorCount at +0x50). */
typedef struct XenoActorTable {
    u8 unk_00[0x50];
    u32 actorCount;
} XenoActorTable;

typedef struct XenoActorRefA {
    u8 unk_00[0x30];
    s32 id;
} XenoActorRefA;

typedef struct XenoActorRefB {
    u8 unk_00[0x24];
    s32 id;
    s32 kind;
} XenoActorRefB;

typedef struct XenoCdActorSlot {
    u8 unk_000[0x640];
    XenoActorRefA *refA;
    XenoActorRefB *refB;
} XenoCdActorSlot;

/* Global block gXglCdBlockStreamStorage (gXglCdBlockStream: CD block-stream loader; path buffers at +0x1810 are D_003E8B10/50/90). */
extern unsigned char gXglCdBlockStreamStorage[];

typedef struct XglCdBlockStream {
    u8 unk_0000[0x1850];
    u8 cachedFilePath[0x84];
    XenoActorTable *currentActorRecord;
    u8 unk_18D8[0x2648];
    s32 unk_3F20;
    u8 unk_3F24[0xC];
    s32 unk_3F30;
    u8 unk_3F34[0x4];
    s32 unk_3F38;
    u8 unk_3F3C[0x21C];
    s32 cachedFileSize;
} XglCdBlockStream;

#define gXglCdBlockStream (*(XglCdBlockStream *) gXglCdBlockStreamStorage)

#endif
