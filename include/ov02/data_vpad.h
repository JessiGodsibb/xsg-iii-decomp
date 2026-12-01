/* header_harvest: hand-maintained (the functions of ov02/data_vpad). */
#ifndef INCLUDE_OV02_DATA_VPAD_H
#define INCLUDE_OV02_DATA_VPAD_H

#include "ov02/tu071.h"
#include "shared.h"

s32 vpadMenuInputVertical(void);
int vpadMenuInput(void);
signed char vpadSlotValueGet(int unitId);
void vpadDisableChannels(void);
void vpadClearPending(void);
void vpadMenuBuild(BattleUnitSide *battleUnit);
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

#endif /* INCLUDE_OV02_DATA_VPAD_H */
