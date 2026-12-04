/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_ROBO_CMD_H
#define INCLUDE_OV02_ROBO_CMD_H

#include "ov02/robo.h"

/* Command ids ROBO_COMMAND_WEAPON_FIRST.. are the weapon commands, whose data queueGetSlotValue selects. */
#define ROBO_COMMAND_WEAPON_FIRST 6
#define ROBO_COMMAND_WEAPON_COUNT 6

/* What queueGetCommandInfo reports about one command (0x14 bytes, cleared as a whole). */
typedef struct RoboCommandInfo {
    int hasTech;                        /* +0x00: the actor has a tech for the command */
    int affordable;                     /* +0x04: the energy covers it on top of the queued commands */
    int cost;                           /* +0x08: its energy cost */
    const char *name;                   /* +0x0C */
    const char *secondText;             /* +0x10: second string of the record */
} RoboCommandInfo;

void queueReset(BattleActor *commandUnit);
void queueClearCommands(BattleActor *commandUnit);
int queueGetCurrent(BattleActor *commandUnit);
void queueAdvance(BattleActor *commandUnit);
void queueRestartWithValue(BattleActor *commandUnit, int commandId);
void queuePush(BattleActor *commandUnit, int commandId);
void queueSetPair(BattleActor *commandUnit, int commandTargetIndex, int secondarySlot);
void queuePop(BattleActor *commandUnit);
void queueAssertNotEmptyAndFlag(BattleActor *commandUnit);
int queueIsEmpty(BattleActor *commandUnit);
int queueIsAtStart(BattleActor *commandUnit);
int queueIsExhausted(BattleActor *commandUnit);
short queueGetSlotValue(BattleActor *commandUnit, int slotId);
/* The tech number of the command, 0 without one. */
int queueGetTechNumber(BattleActor *commandUnit, int commandId);
/* The first weapon command id, ROBO_COMMAND_WEAPON_FIRST; the parameter is not read, the callers pass the actor. */
int roboCommandWeaponFirstGet(BattleActor *unusedActor);
void queueGetCommandInfo(BattleActor *commandUnit, int commandId, RoboCommandInfo *info);

#endif /* INCLUDE_OV02_ROBO_CMD_H */
