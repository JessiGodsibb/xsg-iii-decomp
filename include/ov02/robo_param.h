/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_ROBO_PARAM_H
#define INCLUDE_OV02_ROBO_PARAM_H

/* The battle unit of a robo actor and its stats block, shared by ov02/robo_battle and ov02/robo_param. */
typedef struct RoboBattleStats RoboBattleStats;
typedef struct RoboBattleUnit RoboBattleUnit;

/* The stats block behind RoboBattleUnit.battleStats (+0x2B0 of the unit). */
struct RoboBattleStats {
    int currentCap;                    /* +0x00 */
    unsigned char unk_04[0x0E];
    signed char rollBias;               /* +0x12 */
    unsigned char unk_13[0x18 - 0x13];
    short percent;                      /* +0x18: roboCurrentPercentRatio divides it by 100 */
    unsigned char unk_1A[0x34 - 0x1A];
    unsigned char fallbackValue;        /* +0x34 */
    unsigned char unk_35[0x76 - 0x35];
    unsigned char unk_76[0x88 - 0x76];
    short currentPoints;                /* +0x88 */
    short unk_8A;                       /* +0x8A: mode number passed to roboModeCostGet by roboParamCurrentModeCost */
    short activeMode;                   /* +0x8C: 1..3, positive while a activeMode runs */
    short unk_8E;                       /* +0x8E: func_00AA6F08 compares it with 3 */
};

/* The battle unit that a robo actor points at (+0xA0 of the actor). */
struct RoboBattleUnit {
    unsigned char unk_000[0x2B0];
    RoboBattleStats *battleStats;       /* +0x2B0 */
    void *motionActor;                  /* +0x2B4: zero when the unit has no motion actor */
};

#endif /* INCLUDE_OV02_ROBO_PARAM_H */
