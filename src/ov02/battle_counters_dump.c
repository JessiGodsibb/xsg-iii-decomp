/*
 * OV02 original TU 58: 0x00a975d8..0x00a982e8 (14 functions)
 */
#include "common.h"
#include "main/runtime.h"
#include "ov02/battle_counters_dump.h"
#include "ov02/battle_counters.h"
#include "ov02/battle_text.h"
#include "main/battle_shared.h"
#include "shared.h"

#define DUMP_FILE_COUNT 50
/* Party and E.S. units of BattleCounterBody, and the frame rate counterSeconds divides by. */
#define PLAYER_COUNTER_COUNT 10
#define ES_UNIT_FIRST_ID 0xD
#define ES_COUNTER_COUNT 4
#define COUNTER_FRAME_RATE 30

void bufferPointersRewind(void);

int stubReturnZeroSecondary(int value);

/* Rewinds the buffer pointers, then dumps the counter file of every number in 0..DUMP_FILE_COUNT-1 that
 * stubReturnZeroSecondary accepts. */
void battleCountersDumpAll(void) {
    int i;

    bufferPointersRewind();
    for (i = 0; i < DUMP_FILE_COUNT; i++) {
        if (stubReturnZeroSecondary(i) != 0) {
            battleCountersDump(i);
        }
    }
}

extern char gEmptyEntry[];
/* The template entry text of id, or the empty entry text when there is none. */
char *battleTemplateTextOrEmpty(s32 id) {
    char *entryOrEmpty;

    entryOrEmpty = battleTemplateEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

/* The profile entry text of id, or the empty entry text when there is none. */
char *battleProfileTextOrEmpty(s32 id) {
    char *entryOrEmpty;

    entryOrEmpty = battleProfileEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

/* The target entry text of id, or the empty entry text when there is none. */
char *battleTargetTextOrEmpty(s32 id) {
    char *entryOrEmpty;

    entryOrEmpty = battleTargetEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

/* The definition entry text of id, or the empty entry text when there is none. */
char *battleDefTextOrEmpty(s32 id) {
    char *entryOrEmpty;

    entryOrEmpty = battleDefEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

/* The sequence entry text of id, or the empty entry text when there is none. */
char *battleSequenceTextOrEmpty(s32 id) {
    char *entryOrEmpty;

    entryOrEmpty = battleSequenceEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

/* The effect entry text of id, or the empty entry text when there is none. */
char *battleEffectTextOrEmpty(s32 id) {
    char *entryOrEmpty;

    entryOrEmpty = battleEffectEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

/* The motion entry text of id, or the empty entry text when there is none. */
char *battleMotionTextOrEmpty(s32 id) {
    char *entryOrEmpty;

    entryOrEmpty = battleMotionEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

extern char gEmptyMessage[];
char *messageTextGet(int index);

/* Message 0 is the empty text. */
char *messageGetOrEmpty(s32 messageId) {
    char *text;

    if (messageId == 0) {
        text = gEmptyMessage;
    } else {
        text = messageTextGet(messageId);
    }
    return text;
}

int sceWrite(int descriptor, const void *buffer, int size);

/* Writes an EUC-JP text to the file as Shift-JIS; returns 1 when all of it was written. */
s32 dumpWriteText(s32 descriptor, const char *text) {
    char *shiftJis;
    s32 length;
    s32 written;

    shiftJis = eucToShiftJis(text);
    length = strlen(shiftJis);
    written = sceWrite(descriptor, shiftJis, length);
    return written == strlen(shiftJis);
}

extern char gDumpLine[];
extern char gDumpCell[];
extern char *gDumpDirectory;
extern char *gDumpExtension;
extern char gDumpPathFormat[];
extern char gDumpTitle[];
extern char gDumpStartPositionFormat[];
extern char gDumpEndPositionFormat[];
extern char gDumpPlayersTitle[];
extern char gDumpPlayersHeader[];
extern char gDumpPlayerFormat[];
extern char gDumpEsTitle[];
extern char gDumpEsHeader[];
extern char gDumpEsFormat[];
extern char gDumpTotalsTitle[];
extern char gDumpPlayTimeFormat[];
extern char gDumpBattleCountFormat[];
extern char gDumpEscapeCountFormat[];
extern char gDumpGoldFormat[];
extern char gDumpSegmentCountFormat[];
extern char gDumpBoostCountFormat[];
extern char gDumpChargeCountFormat[];
extern char gDumpUsesHeader[];
extern char gDumpIndexFormat[];
extern char gDumpUseFormat[];
extern char gDumpNoUse[];
extern char gDumpLineEnd[];

int sceOpen(const char *path, int flags, ...);

extern int func_0030E3D0();

int sceClose(int descriptor);

/* Dumps the battle counter block to a numbered file, one sprintf line at a time. */
void battleCountersDump(s32 fileNumber) {
    s32 hours;
    s32 minutes;
    s32 seconds;
    BattleCounterBlock *counterRecord;
    s32 fd;
    s32 i;

    counterRecord = battleCountersGet();
    sprintf(gDumpLine, gDumpPathFormat, gDumpDirectory, fileNumber, gDumpExtension);
    /* 0x602: write, create and truncate; 0x1FF: the file mode. */
    fd = sceOpen(gDumpLine, 0x602, 0x1FF);
    if (fd >= 0) {
        sprintf(gDumpLine, gDumpTitle);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpStartPositionFormat, messageGetOrEmpty(counterRecord->startPosition));
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpEndPositionFormat, messageGetOrEmpty(counterRecord->endPosition));
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpPlayersTitle);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpPlayersHeader);
        dumpWriteText(fd, gDumpLine);

        for (i = 0; i < PLAYER_COUNTER_COUNT; i++) {
            sprintf(gDumpLine, gDumpPlayerFormat,
                    batUnitNameGet(i + 1),
                    counterRecord->body.players[i].level,
                    counterRecord->body.players[i].battleEntryCount,
                    counterRecord->body.players[i].skillCount,
                    battleTemplateTextOrEmpty(counterRecord->body.players[i].weaponLeft),
                    battleTemplateTextOrEmpty(counterRecord->body.players[i].weaponRight),
                    battleProfileTextOrEmpty(counterRecord->body.players[i].armor),
                    battleTargetTextOrEmpty(counterRecord->body.players[i].accessories[0]),
                    battleTargetTextOrEmpty(counterRecord->body.players[i].accessories[1]),
                    battleTargetTextOrEmpty(counterRecord->body.players[i].accessories[2]));
            dumpWriteText(fd, gDumpLine);
        }

        battleCountersDumpMode(fd, 0);
        sprintf(gDumpLine, gDumpEsTitle);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpEsHeader);
        dumpWriteText(fd, gDumpLine);

        for (i = 0; i < ES_COUNTER_COUNT; i++) {
            sprintf(gDumpLine, gDumpEsFormat,
                    batUnitNameGet(i + ES_UNIT_FIRST_ID),
                    counterRecord->body.es[i].battleEntryCount,
                    battleTemplateTextOrEmpty(counterRecord->body.es[i].weaponLeft),
                    battleTemplateTextOrEmpty(counterRecord->body.es[i].weaponRight),
                    battleDefTextOrEmpty(counterRecord->body.es[i].frame),
                    battleSequenceTextOrEmpty(counterRecord->body.es[i].generator),
                    battleEffectTextOrEmpty(counterRecord->body.es[i].cpu),
                    battleMotionTextOrEmpty(counterRecord->body.es[i].disks[0]),
                    battleMotionTextOrEmpty(counterRecord->body.es[i].disks[1]),
                    battleMotionTextOrEmpty(counterRecord->body.es[i].disks[2]),
                    battleMotionTextOrEmpty(counterRecord->body.es[i].disks[3]),
                    battleMotionTextOrEmpty(counterRecord->body.es[i].disks[4]),
                    battleMotionTextOrEmpty(counterRecord->body.es[i].disks[5]),
                    battleMotionTextOrEmpty(counterRecord->body.es[i].disks[6]),
                    battleMotionTextOrEmpty(counterRecord->body.es[i].disks[7]),
                    battleMotionTextOrEmpty(counterRecord->body.es[i].disks[8]),
                    battleMotionTextOrEmpty(counterRecord->body.es[i].disks[9]));
            dumpWriteText(fd, gDumpLine);
        }

        battleCountersDumpMode(fd, 1);
        sprintf(gDumpLine, gDumpTotalsTitle);
        dumpWriteText(fd, gDumpLine);

        splitSecondsToHms(counterRecord->playTime, &hours, &minutes, &seconds);
        sprintf(gDumpLine, gDumpPlayTimeFormat, hours, minutes, seconds);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpBattleCountFormat, counterRecord->battleCount);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpEscapeCountFormat, counterRecord->escapeCount);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpGoldFormat, counterRecord->gold);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpSegmentCountFormat, counterRecord->segmentCount);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpBoostCountFormat, counterRecord->boostCount);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpChargeCountFormat, counterRecord->chargeCount);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpUsesHeader);
        dumpWriteText(fd, gDumpLine);

        for (i = 0; i < ITEM_NUMBER_COUNT; i++) {
            sprintf(gDumpLine, gDumpIndexFormat, i + 1);
            if (i < ITEM_NUMBER_COUNT && (counterRecord->body.artsUses[i] & BATTLE_COUNTER_OWNED_FLAG)) {
                sprintf(gDumpCell, gDumpUseFormat, battleItemEntryTextGet(i + 1, 0), counterRecord->body.artsUses[i] & BATTLE_COUNTER_USE_MASK);
            } else {
                sprintf(gDumpCell, gDumpNoUse);
            }
            func_0030E3D0(gDumpLine, gDumpCell);
            if (i < SLOT_NUMBER_COUNT && (counterRecord->body.etherUses[i] & BATTLE_COUNTER_OWNED_FLAG)) {
                sprintf(gDumpCell, gDumpUseFormat, battleSlotEntryTextGet(i + 1, 0), counterRecord->body.etherUses[i] & BATTLE_COUNTER_USE_MASK);
            } else {
                sprintf(gDumpCell, gDumpNoUse);
            }
            func_0030E3D0(gDumpLine, gDumpCell);
            if (i < ACTION_KEY_NUMBER_COUNT && (counterRecord->body.specialUses[i] & BATTLE_COUNTER_OWNED_FLAG)) {
                sprintf(gDumpCell, gDumpUseFormat, battleActionEntryTextGet(i + 1, 0), counterRecord->body.specialUses[i] & BATTLE_COUNTER_USE_MASK);
            } else {
                sprintf(gDumpCell, gDumpNoUse);
            }
            func_0030E3D0(gDumpLine, gDumpCell);
            func_0030E3D0(gDumpLine, gDumpLineEnd);
            dumpWriteText(fd, gDumpLine);
        }

        sceClose(fd);
    }
}

extern const char gDumpAverageTimeFormat[];

extern const char gDumpBossTimeFormat[];

extern const char gDumpAverageTurnsFormat[];

extern const char gDumpBossTurnsFormat[];

/* Frames to seconds at the given frame rate. */
static inline s32 counterSeconds(s32 frames, s32 rate)
{
    return frames / rate;
}

/* Writes the average time and turns of mode slot, then the same for its boss battles. */
void battleCountersDumpMode(s32 fileDescriptor, s32 modeSlot)
{
    s32 hours;
    s32 minutes;
    s32 seconds;
    BattleCounterBlock *counterRecord;
    s32 averageValue;
    s32 averageTurns;

    counterRecord = battleCountersGet();
    averageValue = counterSeconds(counterRecord->body.modes[modeSlot].frames, COUNTER_FRAME_RATE);
    if (counterRecord->body.modes[modeSlot].count > 0) {
        averageValue /= counterRecord->body.modes[modeSlot].count;
    }
    splitSecondsToHms(averageValue, &hours, &minutes, &seconds);
    sprintf(gDumpLine, gDumpAverageTimeFormat, hours, minutes, seconds);
    dumpWriteText(fileDescriptor, gDumpLine);
    averageValue = counterSeconds(counterRecord->body.modes[modeSlot].bossFrames, COUNTER_FRAME_RATE);
    if (counterRecord->body.modes[modeSlot].bossCount > 0) {
        averageValue /= counterRecord->body.modes[modeSlot].bossCount;
    }
    splitSecondsToHms(averageValue, &hours, &minutes, &seconds);
    sprintf(gDumpLine, gDumpBossTimeFormat, hours, minutes, seconds);
    dumpWriteText(fileDescriptor, gDumpLine);
    averageTurns = counterRecord->body.modes[modeSlot].turns;
    if (counterRecord->body.modes[modeSlot].count > 0) {
        averageTurns /= counterRecord->body.modes[modeSlot].count;
    }
    sprintf(gDumpLine, gDumpAverageTurnsFormat, averageTurns);
    dumpWriteText(fileDescriptor, gDumpLine);
    averageValue = counterRecord->body.modes[modeSlot].bossTurns;
    if (counterRecord->body.modes[modeSlot].bossCount > 0) {
        averageValue /= counterRecord->body.modes[modeSlot].bossCount;
    }
    sprintf(gDumpLine, gDumpBossTurnsFormat, averageValue);
    dumpWriteText(fileDescriptor, gDumpLine);
}

/* Splits a count of seconds into hours, minutes and seconds (SECONDS_PER_HOUR and SECONDS_PER_MINUTE). */
void splitSecondsToHms(s32 total_seconds, s32 *hours, s32 *minutes, s32 *seconds) {
    s32 remaining_seconds;
    s32 remaining_minutes_seconds;
    s32 seconds_part;
    s32 minutes_part;
    s32 hours_part;

    remaining_seconds = total_seconds;
    hours_part = remaining_seconds / SECONDS_PER_HOUR;
    *hours = hours_part;
    remaining_minutes_seconds = remaining_seconds - (hours_part * SECONDS_PER_HOUR);
    minutes_part = remaining_minutes_seconds / SECONDS_PER_MINUTE;
    *minutes = minutes_part;
    seconds_part = remaining_minutes_seconds - (minutes_part * SECONDS_PER_MINUTE);
    *seconds = seconds_part;
}

/* The EUC-JP single shift 2 byte, which introduces a half-width katakana. */
#define EUC_SS2 0x8E

extern u8 gShiftJisBuffer[];

/* Converts an EUC-JP string to Shift-JIS in gShiftJisBuffer: EUC_SS2 introduces a half-width katakana (one byte),
 * a byte of 0x01..0x7E is ASCII, and any other byte starts a two-byte JIS character whose lead and trail bytes are
 * computed with the constants of the JIS to Shift-JIS formula (kept as written). */
char *eucToShiftJis(const char *text)
{
    const u8 *eucSource = (const u8 *) text;
    int length;
    int inPos;
    int outPos;

    length = strlen(text);
    outPos = 0;
    inPos = 0;
    while (inPos < length) {
        if (eucSource[inPos] == EUC_SS2) {
            gShiftJisBuffer[outPos] = eucSource[inPos + 1];
            inPos += 2;
            outPos += 1;
        } else if (eucSource[inPos] >= 1 && eucSource[inPos] <= 0x7E) {
            gShiftJisBuffer[outPos] = eucSource[inPos];
            inPos += 1;
            outPos += 1;
        } else {
            if (eucSource[inPos] < 0xDF) {
                gShiftJisBuffer[outPos] = ((eucSource[inPos] + 1) >> 1) + 0x30;
            } else {
                gShiftJisBuffer[outPos] = ((eucSource[inPos] + 1) >> 1) + 0x70;
            }
            if (eucSource[inPos] % 2 == 1) {
                gShiftJisBuffer[outPos + 1] = eucSource[inPos + 1] + 0x9F;
                if (gShiftJisBuffer[outPos + 1] >= 0x7F) {
                    gShiftJisBuffer[outPos + 1]++;
                }
            } else {
                gShiftJisBuffer[outPos + 1] = eucSource[inPos + 1] + 0xFE;
            }
            inPos += 2;
            outPos += 2;
        }
    }
    gShiftJisBuffer[outPos] = 0;
    return (char *) gShiftJisBuffer;
}
