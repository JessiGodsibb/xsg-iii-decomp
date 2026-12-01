/*
 * OV02 original TU 58: 0x00a975d8..0x00a982e8 (14 functions)
 */
#include "common.h"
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

extern unsigned char gEmptyEntry[];
u8 *ov02FindEntryOrDefaultA(s32 id) {
    u8 *entryOrEmpty;

    entryOrEmpty = ov02TemplateEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

u8 *ov02FindEntryOrDefaultB(s32 id) {
    u8 *entryOrEmpty;

    entryOrEmpty = ov02ProfileEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

u8 *ov02FindEntryOrDefaultC(s32 id) {
    u8 *entryOrEmpty;

    entryOrEmpty = ov02TargetEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

u8 *ov02FindEntryOrDefaultD(s32 id) {
    u8 *entryOrEmpty;

    entryOrEmpty = ov02DefEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

u8 *ov02FindEntryOrDefaultE(s32 id) {
    u8 *entryOrEmpty;

    entryOrEmpty = ov02SequenceEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

u8 *ov02FindEntryOrDefaultF(s32 id) {
    u8 *entryOrEmpty;

    entryOrEmpty = ov02EffectEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

u8 *ov02FindEntryOrDefaultG(s32 id) {
    u8 *entryOrEmpty;

    entryOrEmpty = ov02MotionEntryTextGet(id, 0);
    if (entryOrEmpty == 0) {
        entryOrEmpty = gEmptyEntry;
    }
    return entryOrEmpty;
}

extern s32 gEmptyMessageRecord;
s32 *messageTextGet();

/* Message id 0 selects the shared empty message record; any other id goes to the message table. */
s32 *messageGetOrEmpty(s32 messageId) {
    s32 *messageRecord;

    if (messageId == 0) {
        return &gEmptyMessageRecord;
    }
    return messageRecord = messageTextGet();
}

s32 sceWrite(s32, s32, s32);
s32 strlen(s32);

/* Derives a key from seed, then checks that value matches the keyed expectation for it. */
s32 ov02ValidateKeyedValue(s32 keyedValue, s32 seed) {
    s32 recomputedValue;
    s32 key;
    s32 expected;

    key = eucToShiftJis(seed);
    expected = strlen(key);
    recomputedValue = sceWrite(keyedValue, key, expected);
    return recomputedValue == strlen(key);
}

extern char gDumpLine[];

extern char gDumpCell[];

extern char *gDumpDirectory;

extern char *gDumpExtension;

extern char gDumpPathFormat[];

extern char gDumpTitle[];

extern char gDumpMessageFormatA[];

extern char gDumpMessageFormatB[];

extern char gDumpPlayersTitle[];

extern char gDumpPlayersHeader[];

extern char gDumpPlayerFormat[];

extern char gDumpWidesTitle[];

extern char gDumpWidesHeader[];

extern char gDumpWideFormat[];

extern char gDumpBattlesTitle[];

extern char gDumpTimeFormat[];

extern char gDumpBattleCountFormat[];

extern char gDumpEndedCountFormat[];

extern char gDumpRandomFormat[];

extern char gDumpUnk560Format[];

extern char gDumpEventAFormat[];

extern char gDumpEventBFormat[];

extern char gDumpUsesHeader[];

extern char gDumpIndexFormat[];

extern char gDumpUseFormat[];

extern char gDumpNoUse[];

extern char gDumpLineEnd[];

extern int sprintf();

int sceOpen(const char *path, int flags, ...);

extern int func_0030E3D0();

u8 *ov02ItemEntryTextGet(s32 entryNumber, s32 field);

u8 *ov02SlotEntryTextGet(s32 entryNumber, s32 field);

int sceClose(int descriptor);

/* Dumps the battle counter block to a numbered file, one sprintf line at a time. */
void battleCountersDump(s32 arg0) {
    s32 hours;
    s32 minutes;
    s32 seconds;
    Ov02BattleCounterBlock *counters;
    s32 fd;
    s32 i;

    counters = ov02BattleCountersGet();
    sprintf(gDumpLine, gDumpPathFormat, gDumpDirectory, arg0, gDumpExtension);
    fd = sceOpen(gDumpLine, 0x602, 0x1FF);
    if (fd >= 0) {
        sprintf(gDumpLine, gDumpTitle);
        ov02ValidateKeyedValue(fd, (s32)gDumpLine);
        sprintf(gDumpLine, gDumpMessageFormatA, messageGetOrEmpty(counters->unk_000));
        ov02ValidateKeyedValue(fd, (s32)gDumpLine);
        sprintf(gDumpLine, gDumpMessageFormatB, messageGetOrEmpty(counters->unk_004));
        ov02ValidateKeyedValue(fd, (s32)gDumpLine);
        sprintf(gDumpLine, gDumpPlayersTitle);
        ov02ValidateKeyedValue(fd, (s32)gDumpLine);
        sprintf(gDumpLine, gDumpPlayersHeader);
        ov02ValidateKeyedValue(fd, (s32)gDumpLine);

        for (i = 0; i < 10; i++) {
            sprintf(gDumpLine, gDumpPlayerFormat,
                    batUnitNameGet(i + 1),
                    counters->body.players[i].level,
                    counters->body.players[i].battleEntryCount,
                    counters->body.players[i].ownerSlotCount,
                    ov02FindEntryOrDefaultA(counters->body.players[i].unk_0C),
                    ov02FindEntryOrDefaultA(counters->body.players[i].unk_0E),
                    ov02FindEntryOrDefaultB(counters->body.players[i].unk_10),
                    ov02FindEntryOrDefaultC(counters->body.players[i].targetEntries[0]),
                    ov02FindEntryOrDefaultC(counters->body.players[i].targetEntries[1]),
                    ov02FindEntryOrDefaultC(counters->body.players[i].targetEntries[2]));
            ov02ValidateKeyedValue(fd, (s32)gDumpLine);
        }

        battleCountersDumpMode(fd, 0);
        sprintf(gDumpLine, gDumpWidesTitle);
        ov02ValidateKeyedValue(fd, (s32)gDumpLine);
        sprintf(gDumpLine, gDumpWidesHeader);
        ov02ValidateKeyedValue(fd, (s32)gDumpLine);

        for (i = 0; i < 4; i++) {
            sprintf(gDumpLine, gDumpWideFormat,
                    batUnitNameGet(i + 13),
                    counters->body.wides[i].battleEntryCount,
                    ov02FindEntryOrDefaultA(counters->body.wides[i].unk_04),
                    ov02FindEntryOrDefaultA(counters->body.wides[i].unk_06),
                    ov02FindEntryOrDefaultD(counters->body.wides[i].unk_08),
                    ov02FindEntryOrDefaultE(counters->body.wides[i].unk_0A),
                    ov02FindEntryOrDefaultF(counters->body.wides[i].unk_0C),
                    ov02FindEntryOrDefaultG(counters->body.wides[i].motionEntries[0]),
                    ov02FindEntryOrDefaultG(counters->body.wides[i].motionEntries[1]),
                    ov02FindEntryOrDefaultG(counters->body.wides[i].motionEntries[2]),
                    ov02FindEntryOrDefaultG(counters->body.wides[i].motionEntries[3]),
                    ov02FindEntryOrDefaultG(counters->body.wides[i].motionEntries[4]),
                    ov02FindEntryOrDefaultG(counters->body.wides[i].motionEntries[5]),
                    ov02FindEntryOrDefaultG(counters->body.wides[i].motionEntries[6]),
                    ov02FindEntryOrDefaultG(counters->body.wides[i].motionEntries[7]),
                    ov02FindEntryOrDefaultG(counters->body.wides[i].motionEntries[8]),
                    ov02FindEntryOrDefaultG(counters->body.wides[i].motionEntries[9]));
            ov02ValidateKeyedValue(fd, (s32)gDumpLine);
        }

        battleCountersDumpMode(fd, 1);
        sprintf(gDumpLine, gDumpBattlesTitle);
        ov02ValidateKeyedValue(fd, (s32)gDumpLine);

        splitSecondsToHms(counters->unk_550, &hours, &minutes, &seconds);
        sprintf(gDumpLine, gDumpTimeFormat, hours, minutes, seconds);
        ov02ValidateKeyedValue(fd, (s32)gDumpLine);
        sprintf(gDumpLine, gDumpBattleCountFormat, counters->battleCount);
        ov02ValidateKeyedValue(fd, (s32)gDumpLine);
        sprintf(gDumpLine, gDumpEndedCountFormat, counters->endedCount);
        ov02ValidateKeyedValue(fd, (s32)gDumpLine);
        sprintf(gDumpLine, gDumpRandomFormat, counters->random);
        ov02ValidateKeyedValue(fd, (s32)gDumpLine);
        sprintf(gDumpLine, gDumpUnk560Format, counters->unk_560);
        ov02ValidateKeyedValue(fd, (s32)gDumpLine);
        sprintf(gDumpLine, gDumpEventAFormat, counters->eventCountA);
        ov02ValidateKeyedValue(fd, (s32)gDumpLine);
        sprintf(gDumpLine, gDumpEventBFormat, counters->eventCountB);
        ov02ValidateKeyedValue(fd, (s32)gDumpLine);
        sprintf(gDumpLine, gDumpUsesHeader);
        ov02ValidateKeyedValue(fd, (s32)gDumpLine);

        for (i = 0; i < 0x58; i++) {
            sprintf(gDumpLine, gDumpIndexFormat, i + 1);
            if (i < 0x58 && (counters->body.itemUses[i] & 0x80000000)) {
                sprintf(gDumpCell, gDumpUseFormat, ov02ItemEntryTextGet(i + 1, 0), counters->body.itemUses[i] & 0x7FFFFFFF);
            } else {
                sprintf(gDumpCell, gDumpNoUse);
            }
            func_0030E3D0(gDumpLine, gDumpCell);
            if (i < 0x58 && (counters->body.slotUses[i] & 0x80000000)) {
                sprintf(gDumpCell, gDumpUseFormat, ov02SlotEntryTextGet(i + 1, 0), counters->body.slotUses[i] & 0x7FFFFFFF);
            } else {
                sprintf(gDumpCell, gDumpNoUse);
            }
            func_0030E3D0(gDumpLine, gDumpCell);
            if (i < 0x36 && (counters->body.actionUses[i] & 0x80000000)) {
                sprintf(gDumpCell, gDumpUseFormat, ov02ActionEntryTextGet(i + 1, 0), counters->body.actionUses[i] & 0x7FFFFFFF);
            } else {
                sprintf(gDumpCell, gDumpNoUse);
            }
            func_0030E3D0(gDumpLine, gDumpCell);
            func_0030E3D0(gDumpLine, gDumpLineEnd);
            ov02ValidateKeyedValue(fd, (s32)gDumpLine);
        }

        sceClose(fd);
    }
}

extern const char gDumpAverageTimeFormat[];

extern const char gDumpListedTimeFormat[];

extern const char gDumpAverageValueFormat[];

extern const char gDumpListedValueFormat[];

static inline s32 counterSeconds(s32 frames, s32 rate)
{
    return frames / rate;
}

void battleCountersDumpMode(s32 key, s32 slot)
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
    ov02ValidateKeyedValue(key, (s32) gDumpLine);
    value = counterSeconds(counters->body.modes[slot].listedFrames, 30);
    if (counters->body.modes[slot].listedCount > 0) {
        value /= counters->body.modes[slot].listedCount;
    }
    splitSecondsToHms(value, &hours, &minutes, &seconds);
    sprintf(gDumpLine, gDumpListedTimeFormat, hours, minutes, seconds);
    ov02ValidateKeyedValue(key, (s32) gDumpLine);
    average = counters->body.modes[slot].value;
    if (counters->body.modes[slot].count > 0) {
        average /= counters->body.modes[slot].count;
    }
    sprintf(gDumpLine, gDumpAverageValueFormat, average);
    ov02ValidateKeyedValue(key, (s32) gDumpLine);
    value = counters->body.modes[slot].listedValue;
    if (counters->body.modes[slot].listedCount > 0) {
        value /= counters->body.modes[slot].listedCount;
    }
    sprintf(gDumpLine, gDumpListedValueFormat, value);
    ov02ValidateKeyedValue(key, (s32) gDumpLine);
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
s32 eucToShiftJis(s32 text)
{
    const u8 *source = (const u8 *) text;
    int length;
    int in;
    int out;

    length = strlen((s32) source);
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
    return (s32) gShiftJisBuffer;
}
