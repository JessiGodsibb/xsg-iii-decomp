/* header_harvest: hand-maintained (the functions of ov02/unit_tbl). */
#ifndef INCLUDE_OV02_UNIT_TBL_H
#define INCLUDE_OV02_UNIT_TBL_H

#include "shared.h"

void unitInit(void);
int unitLiveNumGet(int side);
int unitCountFlagged(int side);
s32 unitPlNumGet(void);
s32 unitEnNumGet(void);

#endif /* INCLUDE_OV02_UNIT_TBL_H */
