#include "common.h"
#include "main/battle_shared.h"

BattleStats gBattleKeySlots[BATTLE_UNIT_COUNT] = { { 0 } };

ExpRecord gExpRecords[BATTLE_UNIT_COUNT] = { { { 0 } } };

int partyRecordTable[PARTY_RECORD_WORDS] = { 0 };

int enemyRecordTable[ENEMY_RECORD_WORDS] = { 0 };

BattleStatusBlock gBattleStatusBlock = { { 0 } };

BattleCounterBlock gBattleCounters = { { 0 } };

unsigned char battleDataSectionTable[BATTLE_DATA_BYTES] = { 0 };
