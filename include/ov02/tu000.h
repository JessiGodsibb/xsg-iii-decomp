/* header_harvest: hand-maintained (the battle advance block of tu000, read by tu040, tu045, tu057 and data_vpad). */
#ifndef INCLUDE_OV02_TU000_H
#define INCLUDE_OV02_TU000_H

#include "shared.h"
#include "ov02/tu003.h"
#include "ov02/tu071.h"

typedef struct AdvanceBlock {
    s32 advanceStatus;                  /* +0x00 */
    s32 unk_04;
    s32 pending;                        /* +0x08 */
    s32 advanceState;                   /* +0x0C */
    s32 step;                           /* +0x10: the step machine state */
    s32 unk_14;
    s32 entryKind;                      /* +0x18: selects the command (1..9) */
    s32 entryIndex;                     /* +0x1C */
    CombatCommand *entry;               /* +0x20: the selected entry */
    void *target;                       /* +0x24 */
    void *unk_28;
    s32 queueCursor;                    /* +0x2C */
    s32 releaseSide;                    /* +0x30: 1 and 2 end the battle with status 3 and 4 */
    void *unk_34;
    s32 blockEntryNumber;               /* +0x38: the picked formation entry (formationPickEntry) */
} AdvanceBlock;

AdvanceBlock *advanceBlockGet(void);

void advanceInit(void);
void advanceStepPending(void);
void advanceNextUnit(void);
s32 advanceTargetReady(void);
void advanceRunCurrentEntry(s32 advanceArg);
s32 contextQueueEnd(void *entry);
s32 advanceEntryEnd(void *arg0);
s32 advanceScriptWait(void *arg0);
s32 advanceMenuUpdate(BattleUnitSide *entry);
s32 advanceBoostInput(void);
void advanceReset(BattleUnitSide *entry);
void advanceMainMenuUpdate(BattleUnitSide *entry);
void contextSetPhaseNine(BattleUnitSide *entry);
void advanceSetPhaseOne(BattleUnitSide *entry);
void advanceSetPhaseTwo(BattleUnitSide *entry);
void advanceSetPhaseThree(BattleUnitSide *entry);
void contextSetPhaseFive(BattleUnitSide *entry);
void contextSetPhaseFour(BattleUnitSide *entry);
void contextSetPhaseSix(BattleUnitSide *entry);
void contextSetPhaseSeven(BattleUnitSide *entry);
void contextSetPhaseEight(BattleUnitSide *entry);
void contextAdvanceState(void);
void contextStartAdvance(void);
s32 contextPollAdvance(void);
s32 contextFinishAdvance(void);
s32 advanceIsFinished(void);
void advanceCheckResult(void);
void advanceQueueResultMotion(void);
s32 advanceStatusGet(void);

#endif /* INCLUDE_OV02_TU000_H */
