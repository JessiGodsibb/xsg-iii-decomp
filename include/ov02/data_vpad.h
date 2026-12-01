/* header_harvest: hand-maintained (the functions of ov02/data_vpad). */
#ifndef INCLUDE_OV02_DATA_VPAD_H
#define INCLUDE_OV02_DATA_VPAD_H

#include "ov02/tu071.h"
#include "shared.h"
#include "ov02/tu060.h"

/* A line of a command menu. */
typedef struct VPadMenuSlot {
    char *name;
    char *help;
    int cost;
    int isUsable;
} VPadMenuSlot;

/* The stats a panel shows. */
typedef struct VPadStatSnapshot {
    char *name;               /* +0x00 */
    int hp;       /* +0x04 */
    int maxHp;          /* +0x08 */
    int ep;     /* +0x0C */
    int maxEp;        /* +0x10 */
    int field14;             /* +0x14 */
    int field18;             /* +0x18 */
    int field1C;             /* +0x1C */
    int field20;             /* +0x20 */
    int rowMask1;            /* +0x24 */
    int rowMask0;            /* +0x28 */
    unsigned char byte2C;    /* +0x2C */
    unsigned char byte2D;    /* +0x2D */
    unsigned char byte2E;    /* +0x2E */
    unsigned char byte2F;    /* +0x2F */
    unsigned char byte30;    /* +0x30 */
} VPadStatSnapshot;

s32 vpadMenuInputVertical(void);
int vpadMenuInput(void);
s8 vpadSlotValueGet(BattleUnit *unit);
void vpadDisableChannels(void);
void vpadClearPending(void);
void vpadMenuBuild(BattleUnit *battleUnit);
int vpadTaskStart(void);
void vpadTickAll(void);
void vpadTaskStop(void);
void xglStudioMainCameraEnable(void);
void xglStudioMainCameraMove(void);
void vpadPartyStatsUpdate(void);
void vpadTargetStatsUpdate(void);
s32 vpadInfoLevelGet(void);
void dataVPadReset(void);
void vpadTurnOrderPanelUpdate(int arg0);
void vpadActionEnable(void);
void vpadActionDisable(void);
void vpadBoostGaugesUpdate(void);
void vpadBindLookupKey(BattleUnit *battleUnit, int wepSpPanelIndex, int mode);
void vpadUnitPanelClear(BattleUnit *unit);
void battleUnitVPadEnable(BattleUnit *battleUnit);
void vpadStatSnapshotFill(BattleUnit *battleUnit, VPadStatSnapshot *out);
void vpadApplyCountLimit(BattleUnit *battleUnit, s32 count);

#endif /* INCLUDE_OV02_DATA_VPAD_H */
