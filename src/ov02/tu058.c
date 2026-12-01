/*
 * OV02 original TU 58: 0x00a975d8..0x00a982e8 (14 functions)
 */
#include "common.h"
#include "main/runtime.h"
#include "ov02/tu058.h"
#include "ov02/tu057.h"
#include "ov02/tu010.h"
#include "main/battle_shared.h"
#include "shared.h"

void bufferPointersRewind(void);

int stubReturnZeroSecondary(int value);

/* Runs the 50-frame zero-test sweep, invoking the per-frame handler when the test fires. */
void battleCountersDumpAll(void) {
    int i;

    bufferPointersRewind();
    for (i = 0; i < 50; i++) {
        if (stubReturnZeroSecondary(i) != 0) {
            battleCountersDump(i);
        }
    }
}

extern char gEmptyEntry[];
char *ov02FindEntryOrDefaultA(s32 id) {
    char *entryOrEmpty;

    entryOrEmpty = ov02TemplateEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

char *ov02FindEntryOrDefaultB(s32 id) {
    char *entryOrEmpty;

    entryOrEmpty = ov02ProfileEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

char *ov02FindEntryOrDefaultC(s32 id) {
    char *entryOrEmpty;

    entryOrEmpty = ov02TargetEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

char *ov02FindEntryOrDefaultD(s32 id) {
    char *entryOrEmpty;

    entryOrEmpty = ov02DefEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

char *ov02FindEntryOrDefaultE(s32 id) {
    char *entryOrEmpty;

    entryOrEmpty = ov02SequenceEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

char *ov02FindEntryOrDefaultF(s32 id) {
    char *entryOrEmpty;

    entryOrEmpty = ov02EffectEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

char *ov02FindEntryOrDefaultG(s32 id) {
    char *entryOrEmpty;

    entryOrEmpty = ov02MotionEntryTextGet(id, 0);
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
    Ov02BattleCounterBlock *counters;
    s32 fd;
    s32 i;

    counters = ov02BattleCountersGet();
    sprintf(gDumpLine, gDumpPathFormat, gDumpDirectory, fileNumber, gDumpExtension);
    fd = sceOpen(gDumpLine, 0x602, 0x1FF);
    if (fd >= 0) {
        sprintf(gDumpLine, gDumpTitle);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpStartPositionFormat, messageGetOrEmpty(counters->startPosition));
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpEndPositionFormat, messageGetOrEmpty(counters->endPosition));
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpPlayersTitle);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpPlayersHeader);
        dumpWriteText(fd, gDumpLine);

        for (i = 0; i < 10; i++) {
            sprintf(gDumpLine, gDumpPlayerFormat,
                    batUnitNameGet(i + 1),
                    counters->body.players[i].level,
                    counters->body.players[i].battleEntryCount,
                    counters->body.players[i].skillCount,
                    ov02FindEntryOrDefaultA(counters->body.players[i].weaponLeft),
                    ov02FindEntryOrDefaultA(counters->body.players[i].weaponRight),
                    ov02FindEntryOrDefaultB(counters->body.players[i].armor),
                    ov02FindEntryOrDefaultC(counters->body.players[i].accessories[0]),
                    ov02FindEntryOrDefaultC(counters->body.players[i].accessories[1]),
                    ov02FindEntryOrDefaultC(counters->body.players[i].accessories[2]));
            dumpWriteText(fd, gDumpLine);
        }

        battleCountersDumpMode(fd, 0);
        sprintf(gDumpLine, gDumpEsTitle);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpEsHeader);
        dumpWriteText(fd, gDumpLine);

        for (i = 0; i < 4; i++) {
            sprintf(gDumpLine, gDumpEsFormat,
                    batUnitNameGet(i + 13),
                    counters->body.es[i].battleEntryCount,
                    ov02FindEntryOrDefaultA(counters->body.es[i].weaponLeft),
                    ov02FindEntryOrDefaultA(counters->body.es[i].weaponRight),
                    ov02FindEntryOrDefaultD(counters->body.es[i].frame),
                    ov02FindEntryOrDefaultE(counters->body.es[i].generator),
                    ov02FindEntryOrDefaultF(counters->body.es[i].cpu),
                    ov02FindEntryOrDefaultG(counters->body.es[i].disks[0]),
                    ov02FindEntryOrDefaultG(counters->body.es[i].disks[1]),
                    ov02FindEntryOrDefaultG(counters->body.es[i].disks[2]),
                    ov02FindEntryOrDefaultG(counters->body.es[i].disks[3]),
                    ov02FindEntryOrDefaultG(counters->body.es[i].disks[4]),
                    ov02FindEntryOrDefaultG(counters->body.es[i].disks[5]),
                    ov02FindEntryOrDefaultG(counters->body.es[i].disks[6]),
                    ov02FindEntryOrDefaultG(counters->body.es[i].disks[7]),
                    ov02FindEntryOrDefaultG(counters->body.es[i].disks[8]),
                    ov02FindEntryOrDefaultG(counters->body.es[i].disks[9]));
            dumpWriteText(fd, gDumpLine);
        }

        battleCountersDumpMode(fd, 1);
        sprintf(gDumpLine, gDumpTotalsTitle);
        dumpWriteText(fd, gDumpLine);

        splitSecondsToHms(counters->playTime, &hours, &minutes, &seconds);
        sprintf(gDumpLine, gDumpPlayTimeFormat, hours, minutes, seconds);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpBattleCountFormat, counters->battleCount);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpEscapeCountFormat, counters->escapeCount);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpGoldFormat, counters->gold);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpSegmentCountFormat, counters->segmentCount);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpBoostCountFormat, counters->boostCount);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpChargeCountFormat, counters->chargeCount);
        dumpWriteText(fd, gDumpLine);
        sprintf(gDumpLine, gDumpUsesHeader);
        dumpWriteText(fd, gDumpLine);

        for (i = 0; i < 0x58; i++) {
            sprintf(gDumpLine, gDumpIndexFormat, i + 1);
            if (i < 0x58 && (counters->body.artsUses[i] & 0x80000000)) {
                sprintf(gDumpCell, gDumpUseFormat, ov02ItemEntryTextGet(i + 1, 0), counters->body.artsUses[i] & 0x7FFFFFFF);
            } else {
                sprintf(gDumpCell, gDumpNoUse);
            }
            func_0030E3D0(gDumpLine, gDumpCell);
            if (i < 0x58 && (counters->body.etherUses[i] & 0x80000000)) {
                sprintf(gDumpCell, gDumpUseFormat, ov02SlotEntryTextGet(i + 1, 0), counters->body.etherUses[i] & 0x7FFFFFFF);
            } else {
                sprintf(gDumpCell, gDumpNoUse);
            }
            func_0030E3D0(gDumpLine, gDumpCell);
            if (i < 0x36 && (counters->body.specialUses[i] & 0x80000000)) {
                sprintf(gDumpCell, gDumpUseFormat, ov02ActionEntryTextGet(i + 1, 0), counters->body.specialUses[i] & 0x7FFFFFFF);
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

static inline s32 counterSeconds(s32 frames, s32 rate)
{
    return frames / rate;
}

void battleCountersDumpMode(s32 descriptor, s32 slot)
{
    s32 hours;
    s32 minutes;
    s32 seconds;
    Ov02BattleCounterBlock *counters;
    s32 value;
    s32 average;

    counters = ov02BattleCountersGet();
    value = counterSeconds(counters->body.modes[slot].frames, 30);
    if (counters->body.modes[slot].count > 0) {
        value /= counters->body.modes[slot].count;
    }
    splitSecondsToHms(value, &hours, &minutes, &seconds);
    sprintf(gDumpLine, gDumpAverageTimeFormat, hours, minutes, seconds);
    dumpWriteText(descriptor, gDumpLine);
    value = counterSeconds(counters->body.modes[slot].bossFrames, 30);
    if (counters->body.modes[slot].bossCount > 0) {
        value /= counters->body.modes[slot].bossCount;
    }
    splitSecondsToHms(value, &hours, &minutes, &seconds);
    sprintf(gDumpLine, gDumpBossTimeFormat, hours, minutes, seconds);
    dumpWriteText(descriptor, gDumpLine);
    average = counters->body.modes[slot].turns;
    if (counters->body.modes[slot].count > 0) {
        average /= counters->body.modes[slot].count;
    }
    sprintf(gDumpLine, gDumpAverageTurnsFormat, average);
    dumpWriteText(descriptor, gDumpLine);
    value = counters->body.modes[slot].bossTurns;
    if (counters->body.modes[slot].bossCount > 0) {
        value /= counters->body.modes[slot].bossCount;
    }
    sprintf(gDumpLine, gDumpBossTurnsFormat, value);
    dumpWriteText(descriptor, gDumpLine);
}

/* Splits a count of seconds into hours, minutes and seconds (0xE10 = 3600 s, 0x3C = 60 s). */
void splitSecondsToHms(s32 total_seconds, s32 *hours, s32 *minutes, s32 *seconds) {
    s32 remaining_seconds;
    s32 remaining_minutes_seconds;
    s32 seconds_part;
    s32 minutes_part;
    s32 hours_part;

    remaining_seconds = total_seconds;
    hours_part = remaining_seconds / 3600;
    *hours = hours_part;
    remaining_minutes_seconds = remaining_seconds - (hours_part * 0xE10);
    minutes_part = remaining_minutes_seconds / 60;
    *minutes = minutes_part;
    seconds_part = remaining_minutes_seconds - (minutes_part * 0x3C);
    *seconds = seconds_part;
}

extern u8 gShiftJisBuffer[];

/* Converts an EUC-JP string to Shift-JIS in gShiftJisBuffer. */
char *eucToShiftJis(const char *text)
{
    const u8 *source = (const u8 *) text;
    int length;
    int in;
    int out;

    length = strlen(text);
    out = 0;
    in = 0;
    while (in < length) {
        if (source[in] == 0x8E) {
            gShiftJisBuffer[out] = source[in + 1];
            in += 2;
            out += 1;
        } else if (source[in] >= 1 && source[in] <= 0x7E) {
            gShiftJisBuffer[out] = source[in];
            in += 1;
            out += 1;
        } else {
            if (source[in] < 0xDF) {
                gShiftJisBuffer[out] = ((source[in] + 1) >> 1) + 0x30;
            } else {
                gShiftJisBuffer[out] = ((source[in] + 1) >> 1) + 0x70;
            }
            if (source[in] % 2 == 1) {
                gShiftJisBuffer[out + 1] = source[in + 1] + 0x9F;
                if (gShiftJisBuffer[out + 1] >= 0x7F) {
                    gShiftJisBuffer[out + 1]++;
                }
            } else {
                gShiftJisBuffer[out + 1] = source[in + 1] + 0xFE;
            }
            in += 2;
            out += 2;
        }
    }
    gShiftJisBuffer[out] = 0;
    return (char *) gShiftJisBuffer;
}
