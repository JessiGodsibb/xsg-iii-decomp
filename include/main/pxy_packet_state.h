/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_PXY_PACKET_STATE_H
#define INCLUDE_MAIN_PXY_PACKET_STATE_H

#include "shared.h"
#include "main/tu045.h"
#include "main/nml_model_set.h"
#include "main/xgl_direct_queue.h"

/* One quadword of a GIF packet, as four words (the tag) or as two register-data pairs. */
typedef union GifQword {
    u32 tagWords[4];
    u64 reg[2];
    float floats[4];
} GifQword;

#define SPR_CURRENT_PXY (*(PxyDrawPacket **) (SCRATCHPAD_BASE + 0x10))
#define SPR_PXY_CHANNEL (*(PxyPart **) (SCRATCHPAD_BASE + 0x1C))

/* The direct queue buffer and count are defined by main/tu045. */

void nmlModelDirectSend(int key, void *packetData, int qwc);

extern XglDirectQueueEntry *xglDirectQueueBuffer;
extern int xglDirectQueueCount;


/* Functions of src/main/pxy_packet_state.c used by other TUs. */

void pxyPacketUploadUnpack(void *unpackData, u32 quadwordCount, s32 vifAddress);
void nmlPacketGsInit(void);
void func_001AACD0(const Vector4 *source);
void func_001AAD00(s32 flag);
void xglPacketAddVifFlushIrq(void);
void nmlPacketAddGsFlush(void);
void nmlPacketAddGsFlushWide(void);
void nmlPacketClrMatrixCache(void);
void nmlPacketClrModelCache(void);
void nmlPacketClrTextureCache(void);
void pxyPacketResetCount(void);
s32 pxyPacketGetCount(void);
void pxyPacketEnterPlainMode(void);
void pxyPacketSetModeFlagThree(s32 modeThreeEnabled);
void pxyPacketSetModeFlagFour(s32 modeFourEnabled);
void pxyPacketSelectMode(PxyDrawPacket *packet);
void pxyPacketSetCacheValue(s32 cacheValue);
void pxyPacketSetPendingIndex(s32 pendingIndex);
void pxyPacketSetPendingValue(s32 pendingValue);
void pxyPacketEnablePending(void);
void pxyPacketDisablePending(void);
void pxyPacketUploadLightTables(s32 alternate);
void pxyDrawPartData(void);
void *xglPacketReserve(int quadwordCount);
void xglPacketAddRefFlagged(void *refDmaBytes, u32 qwc, u32 refControlBits);
float func_001AEE50(void);
float func_001AEF08(void);
void func_001AAE70(s32 mode, PxyDrawPacket *packet);
void func_001AB4E0(void);
void func_001ABD60(s32 flags);
void func_001AC0D0(s32 flags, u8 value);
void func_001ABB48(void);
s32 pxyPacketGetCacheValue(void);
void func_001ACB50(void);
void func_001ACFD8(void);
void func_001AD360(void);
void func_001AD480(void);
void func_001AE090(u32 frameBase, PxyDrawPacket *packet);
void func_001AEFD0(PxyDrawPacket *packet);

#endif
