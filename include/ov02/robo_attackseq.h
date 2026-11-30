/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_ROBO_ATTACKSEQ_H
#define INCLUDE_OV02_ROBO_ATTACKSEQ_H

/* The attack sequence of ov02/robo_attackseq (also used by tu078 and tu079). */

#include "ov02/robo_battle_table.h"

/* The request volume of roboAttackSeqSetupFlags for a far or unlevel attack (else 0). */
#define ROBO_ATTACK_REQUEST_VOLUME 80.0f
/* Entries of the state table gRoboAttackSeqStates. */
#define ROBO_ATTACK_SEQ_STATE_COUNT 7

/* RoboAttackSeq.attackFlags. */
#define ROBO_ATTACK_FLAG_REFRESH_ON_DONE 0x01 /* the slot record asks for OV02_SLOT_REFRESH_ON_DONE */
#define ROBO_ATTACK_FLAG_NEAR 0x04          /* the actors are within range of each other (roboActorsAreNear) */
#define ROBO_ATTACK_FLAG_TARGET_ABOVE 0x08  /* the second actor is higher */
#define ROBO_ATTACK_FLAG_TARGET_BELOW 0x10  /* the second actor is lower */

/* An entry of the state table gRoboAttackSeqStates: the handler and its "as_state_..." name. */
typedef struct RoboAttackSeqHandler {
    void (*callback)(void);
    const char *name;
} RoboAttackSeqHandler;

/* BattleStats.unk_10/unk_11 of one unit, kept while the sequence runs. */
typedef struct RoboAttackSavedStats {
    int unk_11;
    int unk_10;
} RoboAttackSavedStats;

/* Attack sequence state at gRoboAttackSeq (0xE8 bytes). */
typedef struct RoboAttackSeq {
    int attackPhase;                    /* 0x00: 1 while the callback runs in roboAttackSeqUpdate */
    RoboAttackSeqHandler handler;       /* 0x04 */
    int idleFrames;                     /* 0x0C: counts up to 0x14 before the start poll */
    signed char *unk_10;                /* 0x10: func_00AAB628 tests its byte at +7 */
    int unk_14;                         /* 0x14: printed by roboAttackSeqStartSoundRecord when the request fails */
    int unk_18;                         /* 0x18: set to 1 when a record state is posted */
    unsigned int unk_1C;                /* 0x1C: 0..2, selects the result of func_00AAB628 */
    unsigned char pad_20[0x4];
    int startRequested;                 /* 0x24 */
    int unk_28;                         /* 0x28: the start poll in tu078 waits until it is <= 0 */
    int unk_2C;                         /* 0x2C: set to 1 by func_00AA8180 */
    int unk_30;                         /* 0x30: set to 1 by func_00AA8348 */
    int unk_34;                         /* 0x34: non-zero requests the key-range reset in roboAttackSeqResetKeyRanges */
    unsigned char pad_38[0x8];
    int pendingHandle;                  /* 0x40 */
    int pendingCount;                   /* 0x44 */
    unsigned char pad_48[0x4];
    BattleActor *attackActor;           /* 0x4C */
    int attackFlags;                    /* 0x50: ROBO_ATTACK_FLAG_*, set by roboAttackSeqSetupFlags */
    BattleActor *requestTarget;         /* 0x54: the actor roboAttackSeqApplyParams sends the request for */
    int categoryBit;                    /* 0x58: moveScriptCategoryGet turns it into the request's playbackMode */
    BattleActor *targetActor;           /* 0x5C */
    unsigned char pad_60[0x10];
    int unk_70;                         /* 0x70: func_00AAB628 returns 2 for 1 and 3 for 2 */
    unsigned char pad_74[0x4];
    float requestVolume;                /* 0x78: the volume of the sound request, 0 or 80 */
    int hasSavedStats;                  /* 0x7C: set by roboAttackSeqSaveStats, cleared by roboAttackSeqRestoreStats */
    RoboAttackSavedStats savedStats[ROBO_BATTLE_UNIT_COUNT]; /* 0x80: one per battle slot */
} RoboAttackSeq;

RoboAttackSeq *roboAttackSeqGetState(void);

#endif /* INCLUDE_OV02_ROBO_ATTACKSEQ_H */
