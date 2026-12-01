#include "common.h"
#include "main/tu007.h"
#include "ov02/tu009.h"
#include "ov02/tu047.h"
#include "ov02/tu030.h"
#include "ov02/tu017.h"
#include "ov02/tu013.h"
#include "ov02/tu010.h"
#include "ov02/mons_slot_run.h"
#include "ov02/data_vpad.h"
#include "ov02/battle_task.h"
#include "ov02/boost_gauge.h"
#include "ov02/tu000.h"
#include "ov02/tu003.h"
#include "shared.h"
#include "ov02/tu060.h"
#include "main/battle_shared.h"
#include "ov02/tu071.h"

/* Rebuilds the key list: zeroes the buffer, copies the lookup key of every live unit into it in table order, then walks it. */ void keyBuffClear(void);
void counterSetNonNegative(int mode);
void menuWepSpPanelReset(void);
/* Uninitialized storage of this file, in address order (only this file names these labels). */
extern int keyBuff[8];
extern int keyBuffIdx;
extern int menuWepSpPanelCursor;
extern int menuWepSpPanelRowCount;
extern int padMode;
extern short padData;

void mrPackDispatchMode(s32 mode);

s32 sceneStateTick(void);

s32 seVoiceStartDefaultCall(s32);

s32 vpadMenuInputVertical(void) {
    s32 buttons;
    s32 tail;
    s32 prevState;
    s32 state;

    buttons = dataVPadReadButtons(2);
    tail = dataVPadReadTailWord(2);
    prevState = sceneStateTick();
    if (buttons & PAD_UP) {
        mrPackDispatchMode(1);
    } else if (buttons & PAD_DOWN) {
        mrPackDispatchMode(2);
    } else if (tail & 0x20) {
        mrPackDispatchMode(5);
    } else if (tail & 0x80) {
        mrPackDispatchMode(6);
    }
    state = sceneStateTick();
    if (state != prevState) {
        seVoiceStartDefaultCall(1);
    }
    return state;
}

int vpadMenuInput(void) {
    int buttons;
    int tail;
    int previousState;
    int state;

    buttons = dataVPadReadButtons(2);
    tail = dataVPadReadTailWord(2);
    previousState = sceneStateTick();

    if (buttons & PAD_UP) {
        mrPackDispatchMode(1);
    } else if (buttons & PAD_DOWN) {
        mrPackDispatchMode(2);
    } else if (buttons & PAD_LEFT) {
        mrPackDispatchMode(4);
    } else if (buttons & PAD_RIGHT) {
        mrPackDispatchMode(3);
    } else if (tail & 0x20) {
        mrPackDispatchMode(5);
    } else if (tail & 0x80) {
        mrPackDispatchMode(6);
    }

    state = sceneStateTick();
    if (state != previousState) {
        seVoiceStartDefaultCall(1);
    }
    return state;
}

int sceneStateDispatch(int);
int func_002ACAB0(int);
int stateFlag0010Set(int);
int stateFlag0080Set(int);
void vpadActorSet(int value);
int *targetingSlotGet(void *, int);

void battleUnitVPadEnable(BattleUnitSide *battleUnit) {
    vpadMenuBuild(battleUnit);
    func_002ACAB0(1);
    stateFlag0010Set(1);
    stateFlag0080Set(1);
    vpadActorSet((int) battleUnit->motionActor);
    sceneStateDispatch(*targetingSlotGet(battleUnit, 0));
}

/* One 0x10-byte record of the slot table gVPadSlots (splat name, no config symbol); only the word at +0x00 is read here. */
typedef struct VPadSlot {
    int active;                         /* +0x00 */
    unsigned char pad_04[0xC];
} VPadSlot;
extern VPadSlot gVPadSlots[];
extern s8 gVPadSlotIds[];
void targetingSlotSet(BattleUnitSide *unit, s32 mode, s32 first, s32 second);

signed char vpadSlotValueGet(int unitId) {
    int vpadSlotIndex;

    vpadSlotIndex = vpadMenuInputVertical();
    if (gVPadSlots[vpadSlotIndex].active != 0) {
        targetingSlotSet((BattleUnitSide *) unitId, 0, vpadSlotIndex, 0);
        return gVPadSlotIds[vpadSlotIndex];
    }
    return 0;
}

void vpadDisableChannels(void) {
    func_002ACAB0(0);
    stateFlag0010Set(0);
    stateFlag0080Set(0);
    vpadActorSet(0);
}

void sceneStateBlocksClear(void);

void vpadClearPending(void) {
    sceneStateBlocksClear();
}

typedef struct VPadMenuEntry {
    unsigned char id;
    int nameId;
    int helpId;
} VPadMenuEntry;

typedef struct VPadMenuTable {
    VPadMenuEntry entries[8];
} VPadMenuTable;

typedef struct VPadMenuSlot {
    char *name;
    char *help;
    int cost;
    int isUsable;
} VPadMenuSlot;

extern VPadMenuTable gVPadMenuTable;

extern VPadMenuSlot gVPadMenuSlots[8];

char *stringTableGet(int);

int calcStatGet(BattleUnitSide *battleUnit, int row, int statMask);

int func_00A839D0(BattleUnitSide *battleUnit, int);

void *memset(void *destination, int value, unsigned int count);

int func_002AC328(VPadMenuSlot *, int);

void vpadMenuBuild(BattleUnitSide *battleUnit)
{
    VPadMenuTable table = gVPadMenuTable;
    int key;
    int i;
    int n;

    key = battleUnit->stats->lookupKey;
    memset(gVPadMenuSlots, 0, 0x80);
    for (i = 0; i < 8; i++) {
        gVPadSlotIds[i] = table.entries[i].id;
        gVPadMenuSlots[i].name = stringTableGet(table.entries[i].nameId);
        gVPadMenuSlots[i].help = stringTableGet(table.entries[i].helpId);
    }
    gVPadMenuSlots[0].isUsable = 1;
    for (n = 1; n < 0x58; n++) {
        if (ov02ItemFlagIsSet(key, n) != 0) {
            gVPadMenuSlots[1].isUsable = 1;
            break;
        }
    }
    if (calcStatGet(battleUnit, 0, 0x200) != 0) {
        gVPadMenuSlots[1].isUsable = 0;
    }
    for (n = 1; n < 0x58; n++) {
        if (ov02SlotFlagIsSet(key, n) != 0) {
            gVPadMenuSlots[2].isUsable = 1;
            break;
        }
    }
    if (calcStatGet(battleUnit, 0, 0x400) != 0) {
        gVPadMenuSlots[2].isUsable = 0;
    }
    for (n = 1; n < 0x40; n++) {
        int mask = 0xA;

        if (ov02BattleSlotCountGet(n) != 0) {
            if ((ov02BattleSlotGet(n)->readyFlags & mask) == mask) {
                gVPadMenuSlots[4].isUsable = 1;
                break;
            }
        }
    }
    if (battleUnit->stats->lookupKey >= 0x12) {
        gVPadMenuSlots[4].isUsable = 0;
    }
    for (n = 1; n < 0x36; n++) {
        if (ov02ActionKeyIsHeld(key, n) != 0) {
            gVPadMenuSlots[3].isUsable = 1;
            break;
        }
    }
    gVPadMenuSlots[5].isUsable = 1;
    if (battleUnit->stats->lookupKey < 0x12) {
        gVPadMenuSlots[6].isUsable = func_00A839D0(battleUnit, 0) > 0;
    } else {
        gVPadMenuSlots[6].isUsable = 0;
    }
    if ((gSbThreadBlock.threadFlags & 2) || (battleUnit->targetingFlags & 0x400)) {
        gVPadMenuSlots[7].isUsable = 0;
    } else {
        gVPadMenuSlots[7].isUsable = 1;
    }
    func_002AC328(gVPadMenuSlots, 8);
}

extern struct FadeTask *gVPadTask;

int vpadTaskStart(void) {
    struct FadeTask *task = battleTaskClaim();

    gVPadTask = task;
    if (task == 0) {
        return 0;
    }
    task->update = (void (*)(struct FadeTask *)) vpadTickAll;
}

void vpadTickAll(void) {
    vpadPartyStatsUpdate();
    vpadTargetStatsUpdate();
    vpadBoostGaugesUpdate();
}

void func_002ACAE8(int mode, int bitOn);

int stateFlag0020Set(int);

int func_002ACA80(int);

void vpadTaskStop(void) {
    int i;

    if (gVPadTask != 0) {
        for (i = 0; i < 3; i++) {
            func_002ACAE8(i + 1, 0);
        }
        battleTaskRelease(gVPadTask);
        gVPadTask = 0;
    }
    stateFlag0020Set(0);
    func_002ACA80(0);
}

int stateFlag0008Set(int);

void xglStudioMainCameraEnable(void) {
    stateFlag0008Set(1);
    stateFlag0020Set(1);
}

void xglStudioMainCameraMove(void) {
    stateFlag0008Set(0);
    stateFlag0020Set(0);
}

typedef struct VPadStatSnapshot {
    u8 *name;                /* +0x00 */
    int currentAmount;       /* +0x04 */
    int currentCap;          /* +0x08 */
    int secondaryAmount;     /* +0x0C */
    int secondaryCap;        /* +0x10 */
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

int calcStatRowMask(BattleUnitSide *battleUnit, int row);

void vpadStatSnapshotFill(BattleUnitSide *battleUnit, VPadStatSnapshot *out);

void vpadStatSnapshotFill(BattleUnitSide *battleUnit, VPadStatSnapshot *out) {
    out->name = batUnitNameGet(battleUnit->stats->lookupKey);
    out->currentAmount = battleUnit->stats->currentAmount;
    out->currentCap = battleUnit->stats->currentCap;
    out->secondaryAmount = battleUnit->stats->secondaryAmount;
    out->secondaryCap = battleUnit->stats->secondaryCap;
    out->field14 = battleUnit->stats->breakAmount;
    out->field18 = battleUnit->stats->maxBreak;
    out->field1C = battleUnit->stats->lookupKey;
    out->rowMask1 = calcStatRowMask(battleUnit, 1);
    out->rowMask0 = calcStatRowMask(battleUnit, 0);
    out->byte2C = calcStatGet(battleUnit, 1, 0x1000) == 0 ? battleUnit->stats->resist[0] : 2;
    out->byte2D = battleUnit->stats->resist[1];
    out->byte2E = battleUnit->stats->resist[2];
    out->byte2F = battleUnit->stats->resist[3];
    out->byte30 = battleUnit->stats->resist[4];
    out->field20 = battleUnit->stats->unk_24;
}

int unitTblGet(int side, struct BattleUnit ***sideUnitTable);

void sceneSlotParamApply(int slotIndex, void *slotParams);

void sceneCellBytesSet(s8 cellByte);

extern unsigned char gVPadPartyStats[0x38];

void vpadPartyStatsUpdate(void) {
    struct BattleUnit **records;
    struct BattleUnit *record;
    int count;
    int i;

    count = unitTblGet(0, &records);
    i = 0;
    if (count > 0) {
        do {
            record = records[i];
            if (record == 0 || (record->targetingFlags & 0x4000)) {
                func_002ACAE8(i + 1, 0);
            } else {
                vpadStatSnapshotFill((BattleUnitSide *) record, (VPadStatSnapshot *) gVPadPartyStats);
                func_002ACAE8(i + 1, 1);
                sceneSlotParamApply(i + 1, gVPadPartyStats);
            }
            i++;
        } while (i < count);
    }
    sceneCellBytesSet((dataVPadReadButtons(0) & 5) != 0);
}

struct VPadSceneSlotParam {
    unsigned char unmodeled_00[0x38];
};

extern struct VPadSceneSlotParam gVPadTargetStats;

void sceneDataByteSet(signed char value);

void vpadTargetStatsUpdate(void) {
    int temp;

    temp = advanceBlockGet()->queueCursor;
    if (temp != 0) {
        vpadStatSnapshotFill((BattleUnitSide *) temp, (VPadStatSnapshot *) &gVPadTargetStats);
        sceneSlotParamApply(5, &gVPadTargetStats);
        sceneDataByteSet(vpadInfoLevelGet());
    }
}

s32 vpadInfoLevelGet(void) {
    struct BattleUnit **units;
    struct BattleUnit *unit;
    int count;
    int i;
    s32 result;

    if (advanceBlockGet()->entry != 0 &&
        (advanceBlockGet()->entry->flags & 0x88) != 0)
        return 0;

    count = unitTblGet(0, &units);
    result = 2;
    for (i = 0; i < count; i++) {
        unit = units[i];
        if (unit == 0)
            continue;
        if (unitPoolBonusGet((BattleUnitSide *) unit, 0xB, 2, 0) != 0) {
            result = 3;
            break;
        }
        if (unitPoolBonusGet((BattleUnitSide *) units[i], 0xB, 1, 0) != 0) {
            result = 2;
            break;
        }
    }
    return result;
}

/* Virtual pad reset: pad mode and pad data, then the two counter pairs (prototype in battle_init.h). */
void dataVPadReset(void) {
    counterSetNonNegative(0);
    keyBuffClear();
    menuWepSpPanelReset();
}

/* Zero-filled 128-byte key list written by keyBuffClear; splat name, no config symbol. */
extern int gBattleUnitLookupKeys[32];

struct BattleUnit *battleUnitGet(int index);
void menuWepSpPanelApplySlots(int *list);

/* Rebuilds the key list: zeroes the buffer, copies the lookup key of every live unit into it in table order, then walks it. */
void keyBuffClear(void) {
    int *keyListCursor;
    int i;
    struct BattleUnit *battleUnit;

    memset(gBattleUnitLookupKeys, 0, 0x80);
    keyListCursor = gBattleUnitLookupKeys;
    for (i = 0; i < battleUnitCount(); i++) {
        battleUnit = battleUnitGet(i);
        if (battleUnit != 0 && !(battleUnit->targetingFlags & 0x8000)) {
            *keyListCursor = battleUnit->lookupKeyRecord->lookupKey;
            keyListCursor++;
        }
    }
    menuWepSpPanelApplySlots(gBattleUnitLookupKeys);
}

void menuWepSpPanelResetTable(int entry, int kind);

int unitIsBroken();

/* Walks the unit table once: remembers the table slot of the counter unit, feeds one record per live
 * unit to menuWepSpPanelResetTable with a kind (4 normally, 3 when a flag is set, 2 before / 1 after
 * the counter unit otherwise), then sets the counter from arg0. */
void vpadTurnOrderPanelUpdate(int arg0) {
    int i;
    int count;
    int result;
    int remaining;
    int kind;
    struct BattleUnit *unit;

    i = 0;
    count = 0;
    result = 0;
    remaining = battleCounterGetRemaining();
    for (; i < battleUnitCount(); i++) {
        unit = battleUnitGet(i);
        if (unit != 0) {
            if (unit == battleUnitGet(remaining)) {
                result = count;
            }
            kind = 4;
            if (!(unit->targetingFlags & 0x8000)) {
                if (unitIsBroken(unit) != 0) {
                    kind = 3;
                } else {
                    kind = (i < remaining) ? 2 : 1;
                }
            }
            menuWepSpPanelResetTable(count, kind);
            count++;
        }
    }
    counterSetNonNegative(arg0 > 0 ? remaining : result);
}

struct BattleUnit *battleTableCellGet(int row, int column);

void menuWepSpPanelSetAltState(int requestedState);

void vpadUnitPanelClear(struct BattleUnit *unit) {
    int i;
    int col;

    for (i = 0; i < battleUnitCount(); i++) {
        if (battleUnitGet(i) == unit) {
            menuWepSpPanelResetTable(i, 4);
        }
    }

    for (i = 0; i < 2; i++) {
        for (col = 0; col < 2; col++) {
            if (battleTableCellGet(i, col) == unit) {
                menuWepSpPanelSetAltState(unit->lookupKeyRecord->lookupKey >= 0x12);
            }
        }
    }
}

void vpadActionEnable(void) {
    func_002ACA80(1);
}

void vpadActionDisable(void) {
    func_002ACA80(0);
}

int menuWepSpPanelSetActive(int, short, int);

void vpadBindLookupKey(struct BattleUnit *battleUnit, int wepSpPanelIndex, int mode) {
    menuWepSpPanelSetActive(wepSpPanelIndex, battleUnit->lookupKeyRecord->lookupKey, mode != 1);
}

int menuWepSpPanelSetLimitState(int);
int menuWepSpPanelSetLimitIndex(int);

/* Selects the 0x12-threshold flag of the record at 0x2B0 (1 when its 16-bit count is at least 0x12),
 * then calls menuWepSpPanelSetLimitState or menuWepSpPanelSetLimitIndex with it, chosen by unitIsBroken. */
void vpadApplyCountLimit(struct BattleUnit *battleUnit)
{
    int limitReached;

    limitReached = 0;
    limitReached = (battleUnit->lookupKeyRecord->lookupKey < 0x12) == limitReached;
    if (unitIsBroken() != 0)
    {
        menuWepSpPanelSetLimitState(limitReached);
        return;
    }
    menuWepSpPanelSetLimitIndex(limitReached);
}

typedef struct SceneWordQuad {
    int unk_00;
    int unk_04;
    int unk_08;
    int unk_0C;
} SceneWordQuad;

void sceneQuadPairSet(s32 mode, SceneWordQuad *source);

void vpadBoostGaugesUpdate(void) {
    SceneWordQuad quad;
    struct BoostGauge *gauge;

    gauge = boostGaugeAt(0);
    quad.unk_00 = gauge->progress;
    quad.unk_04 = 100;
    quad.unk_08 = gauge->stock;
    quad.unk_0C = gauge->maxStock;
    sceneQuadPairSet(0, &quad);

    gauge = boostGaugeAt(1);
    quad.unk_00 = gauge->progress;
    quad.unk_04 = 100;
    quad.unk_08 = gauge->stock;
    quad.unk_0C = gauge->maxStock;
    sceneQuadPairSet(1, &quad);
}
