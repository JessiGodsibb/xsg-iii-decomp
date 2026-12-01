/* header_harvest: hand-maintained (the stats record shared by main and the ov02 battle overlay). */
#ifndef INCLUDE_MAIN_BATTLE_STATS_H
#define INCLUDE_MAIN_BATTLE_STATS_H

/* The stats of a battle unit (BattleUnit.stats, 0xE8 bytes): one entry of the key slots and of the two pools of ov02/calc,
 * X2's StatBlock. */
typedef struct BattleStats {
    int maxHp;                     /* +0x00: the upper clamp of hp (calcHp) */
    short maxEp;                 /* +0x04: the upper clamp of ep (calcEp) */
    short physAttack;                   /* +0x06: this and the next five are named after X2's StatBlock */
    short physDefence;                  /* +0x08 */
    short magAttack;                    /* +0x0A */
    short magDefence;                   /* +0x0C */
    short maxBreak;                     /* +0x0E: the cap of breakAmount */
    signed char hitRate;                /* +0x10 */
    signed char evadeRate;              /* +0x11 */
    signed char rollBias;               /* +0x12: also the rank roboActorCompareRank sorts by */
    signed char critRate;               /* +0x13: calcCritRoll adds it to its roll */
    signed char expLevel;               /* +0x14 */
    signed char unk_15;                 /* +0x15 */
    unsigned char unmodeled_16[0x18 - 0x16];
    short percent;                      /* +0x18: roboCurrentPercentRatio divides it by 100 */
    unsigned short motionFlags;         /* +0x1A: bit 0x80 read by roboDeadseqStart */
    short sequenceIndex;                /* +0x1C: the high part of the effect key (srsReleaseEffectRecordsByKey, unitSpawnSef) */
    signed char resist[6];              /* +0x1E: indexed by the first set bit of an element mask */
    int unk_24;                         /* +0x24 */
    int unk_28;                         /* +0x28 */
    unsigned char extraEntries[3];      /* +0x2C */
    unsigned char entryNumbers[5];      /* +0x2F: entry numbers handed to ov02SlotEntryGet */
    unsigned char fallbackValue;        /* +0x34 */
    unsigned char unk_35[0x38 - 0x35];
    int hp;                  /* +0x38: the HP; calcHp adds to it and clamps */
    short ep;              /* +0x3C: the EP; calcEp adds to it and clamps */
    short lookupKey;                    /* +0x3E: below 0x12 a party unit, else a monster */
    short weapons[4];                   /* +0x40: left, right and two more; also indexed through queueSlotValueIndices (queueGetSlotValue) */
    short joints[4];                    /* +0x48: the joint each child actor is attached to */
    short armor;                        /* +0x50 */
    short accessories[3];             /* +0x52 */
    short frame;                        /* +0x58: E.S. parts from here */
    short generator;                    /* +0x5A */
    short cpu;                          /* +0x5C */
    short disks[10];            /* +0x5E */
    short tblSlot;                      /* +0x72: the slot unitTblSet returned for the unit */
    short turnPriority;                 /* +0x74: calcWct */
    short waitWeight;                   /* +0x76: the wait weight calcWct multiplies by */
    float targetX;                      /* +0x78: first percent / 100 */
    float targetZ;                      /* +0x7C: second percent / 100 */
    short breakAmount;                  /* +0x80: calcBreak adds to it; the unit breaks at maxBreak, arriving clears it */
    short skillPoints;                  /* +0x82: 0..999; ov02LevelFromPoints turns it into a level */
    short linkedUnit;                   /* +0x84: the unit index targetPickLinked looks up */
    short gaugePercent;                 /* +0x86: items raise it up to 100 */
    short currentPoints;                /* +0x88 */
    short modeNumber;                   /* +0x8A: the mode roboParamCurrentModeCost prices */
    short activeMode;                   /* +0x8C: 1..3, positive while a mode runs */
    short unk_8E;                       /* +0x8E: func_00AA6F08 compares it with 3 */
    signed char byBit[2][32];           /* +0x90 */
    /* +0xD0: the BattleUnit of the last hit and its CombatCommand, ints: calcHitDmg matches neither with pointers nor with a
     * union of both. */
    int mainEntryUnit;                  /* +0xD0 */
    int mainEntryLink;                  /* +0xD4 */
    short unk_D8;                       /* +0xD8 */
    short soundSlot;                    /* +0xDA: -1 when the unit is attached */
    unsigned char unmodeled_DC[0xE0 - 0xDC];
    int lastDamage;                     /* +0xE0: the damage total of its last action */
    unsigned char unmodeled_E4[0xE8 - 0xE4];
} BattleStats;

#endif /* INCLUDE_MAIN_BATTLE_STATS_H */
