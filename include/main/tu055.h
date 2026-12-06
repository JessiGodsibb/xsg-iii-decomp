/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU055_H
#define INCLUDE_MAIN_TU055_H

#include "shared.h"

/* Declarations owned by main/tu055 (the pool block tags). A pool block's tag header sits 0x40 bytes before its
 * payload; these take and return the payload address. */

void poolBlockWalkReport(void);
/* The largest free pool block in bytes (0 when none, or when the list holds an unknown block). */
u32 func_001B6840(void);
void *poolBlockAlloc(int size);
void poolBlockFree(void *payload);
int poolBlockTagWordGet(void *payloadAddr, int fieldNumber);
int poolBlockTagWordSet(void *payloadAddr, int fieldNumber, int storedWord);
/* Walks the active pool blocks after previousPayload (0 = from the head) and returns the payload of the next live block
 * whose tag word fieldNumber, ANDed with mask, equals expected; 0 when there is none. */
void *poolBlockFindByTag(void *previousPayload, int fieldNumber, int expected, int mask);

/* Command tag words kept in tag word 1 of a pool block, and the kinds poolBlockWalkReport skips. */
#define POOL_TAG_COMMAND_SUBMIT 0xCF100000
#define POOL_TAG_COMMAND_REPLACE 0xCF101000
#define POOL_TAG_EFFECT_PARAM 0xCF102000
#define POOL_TAG_EFFECT 0xCF102001
#define POOL_TAG_SKIP_800000 0xCF800000
#define POOL_TAG_SKIP_080000 0xCF080000
#define POOL_TAG_ROSTER_CURSOR_PAYLOAD 0xCF010300 /* payload refreshed when the roster cursor entry changes (tu060, tu061) */

#endif
