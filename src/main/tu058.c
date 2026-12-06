#include "common.h"
#include "shared.h"
#include "main/tu059.h"
#include "main/tu065.h"
#include "main/xc_decode.h"
#include "main/runtime.h"
#include "main/tu060.h"

/* The second scratch buffer starts this many bytes after the base address held in gEffectScratchBase. */
#define EFFECT_RECORD_BUFFER_OFFSET 0x100

void *memset(void *s, int c, unsigned int n);

void effectListsClear(EffectLookupLists *effectLists) {
    memset(effectLists, 0, sizeof(EffectLookupLists));
}

/* The format string "%s %s". */
/* Scratch buffer of the script parser: the first word of a line at offset 0, its arguments further on. */
extern char D_005A64B0[];
char *gEffectScratchBase = D_005A64B0;
/* newlib sscanf (identified from its code: it wraps the line in a read-only string FILE and calls __svfscanf_r). */
s32 sscanf(const char *line, const char *format, ...);

/* A key table id is a table number (high halfword) plus an entry index (low halfword); func_001B6CA8 looks a
 * name up in the table with the given number. */
#define EFFECT_KEY_TABLE(group, number) (((group) << 24) | ((number) << 16))
/* When either bit is set in the loop flags words, effectListsAddPair remaps its key through func_001B9590:
 * LOOP_SUBFLAG_ROLL_BYPASS in the high word and LOOP_FLAG_RANDOM_ROLL in the low word. */
#define EFFECT_KEY_REMAP_FLAGS (((unsigned long long) LOOP_SUBFLAG_ROLL_BYPASS << 32) | LOOP_FLAG_RANDOM_ROLL)

/* One entry of the effect command dispatch table: a command name and the routine that parses its line. */
typedef struct EffectCommandEntry {
    const char *name;
    void (*handler)(EffectLookupLists *effectLists, char *text);
} EffectCommandEntry;
void func_001B7DE0(EffectLookupLists *effectLists, char *line);
void effectListsAddPair(EffectLookupLists *table, char *line);
void effectListsAddTriple(EffectLookupLists *effectLists, char *line);
void effectListsAddKeyA(EffectLookupLists *table, char *line);
void lookupListsAddMatch(EffectLookupLists *effectLists, char *line);
void effectListsAddEffectIndex(EffectLookupLists *effectLists, char *line);
void effectListsAddRecord(EffectLookupLists *effectLists, char *line);
void effectListsAddKindRecord(EffectLookupLists *effectLists, char *line);

/* The first five command names are the strings at 0x00550A80..0x00550AA0 of the neighbouring unit. */
extern char D_00550AA0[];
extern char D_00550A98[];
extern char D_00550A90[];
extern char D_00550A88[];
extern char D_00550A80[];

/* The command table, ended by a null name. */
const EffectCommandEntry D_00537328[] = {
    { D_00550AA0, func_001B7DE0 },
    { D_00550A98, effectListsAddPair },
    { D_00550A90, effectListsAddTriple },
    { D_00550A88, effectListsAddKeyA },
    { D_00550A80, lookupListsAddMatch },
    { "effect", effectListsAddEffectIndex },
    { "event", effectListsAddRecord },
    { "mapse", effectListsAddKindRecord },
    { 0, 0 }
};

const s8 D_00537388[] = "TDBERMG";

/* Parses an effect command script: clears the lists, then splits text into lines (CR, LF or NUL terminated),
 * skipping empty lines and '#' comments, until a line starting with '$'. The first word of each line is read into
 * the scratch buffer and looked up in the command table; the matching handler gets the whole line. */
s32 effectScriptParse(EffectLookupLists *effectLists, s32 key, char *text) {
    char *cursor;
    const EffectCommandEntry *entry;

    memset(effectLists, 0, sizeof(EffectLookupLists));
    effectLists->effectKey = key;
    cursor = text;
    for (;;) {
        /* The terminator store inside the loop (not after it) keeps GCC from peeling the first scan iteration. */
        for (;; cursor++) {
            if (*cursor == '\r' || *cursor == '\n' || *cursor == '\0') {
                *cursor = '\0';
                break;
            }
        }
        cursor++;
        if (*text == '\0' || *text == '#') {
            text = cursor;
            continue;
        }
        if (*text == '$') {
            break;
        }
        sscanf(text, "%s", gEffectScratchBase);
        for (entry = D_00537328; entry->name != 0; entry++) {
            if (strcmp(gEffectScratchBase, entry->name) == 0) {
                if (entry->handler != 0) {
                    entry->handler(effectLists, text);
                }
                break;
            }
        }
        text = cursor;
    }
    return 1;
}

/* "%s %c %s", the line shape of the mode line and of the effect kind line. */
/* The seven mode characters; a digit '0'..'6' gives the mode index directly. */
extern const s8 D_00537388[];
#define EFFECT_MODE_COUNT 7
/* The scratch buffer as the mode line and the effect kind line use it. */
typedef struct EffectScratchLine {
    char word[0x200];           /* 0x000: the first word of the line */
    char recordName[0x300];     /* 0x200 */
    s32 index;                  /* 0x500: the parsed mode or kind index, -1 when unknown */
} EffectScratchLine;

/* Parse an effect mode line ("<name> <mode> <record name>"): store the mode index (0 when the character is
 * unknown) and look the record name up in key table 1. */
void func_001B7DE0(EffectLookupLists *effectLists, char *line) {
    u8 modeChar;
    char **scratchSlot;
    char *scratch;
    s32 i;

    /* The base is re-read through scratchSlot, as in effectListsAddKindRecord (the original's base reloads). */
    scratchSlot = &gEffectScratchBase;
    scratch = *scratchSlot;
    ((EffectScratchLine *) scratch)->index = -1;
    sscanf(line, "%s %c %s", scratch, &modeChar, ((EffectScratchLine *) scratch)->recordName);
    if ((u32)(modeChar - '0') < EFFECT_MODE_COUNT) {
        ((EffectScratchLine *) *scratchSlot)->index = (s8)modeChar - '0';
    } else {
        for (i = 0; i < EFFECT_MODE_COUNT; i++) {
            /* A fresh copy of the character per iteration: the original sign-extends it again in the loop. */
            u8 ch = modeChar;

            if ((s8)ch == D_00537388[i]) {
                ((EffectScratchLine *) *scratchSlot)->index = i;
                break;
            }
        }
    }
    scratch = *scratchSlot;
    if (((EffectScratchLine *) scratch)->index < 0) {
        ((EffectScratchLine *) scratch)->index = 0;
    }
    effectLists->mode = ((EffectScratchLine *) *scratchSlot)->index;
    effectLists->modeRecordKey = func_001B6CA8(((EffectScratchLine *) scratch)->recordName, EFFECT_KEY_TABLE(1, 0));
}

char *nameMapLookup(char *name);

/* Adds a key to pairKeysA/pairKeysB of a EffectLookupLists after nine lookups (the first nonzero wins),
   then to pairKeysB[count - 1] from one more lookup on the resolved buffer. */
void effectListsAddPair(EffectLookupLists *table, char *line) {
    char *buffer;
    s32 matchId;

    sscanf(line, "%s %s", gEffectScratchBase, gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET);
    buffer = gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET;
    if (table->pairCount >= COMMAND_KEY_PAIR_MAX) {
        return;
    }
    if ((matchId = func_001B6CA8(buffer, EFFECT_KEY_TABLE(2, 0))) == 0 &&
        (matchId = func_001B6CA8(buffer, EFFECT_KEY_TABLE(2, 1))) == 0 &&
        (matchId = func_001B6CA8(buffer, EFFECT_KEY_TABLE(2, 2))) == 0 &&
        (matchId = func_001B6CA8(buffer, EFFECT_KEY_TABLE(2, 3))) == 0 &&
        (matchId = func_001B6CA8(buffer, EFFECT_KEY_TABLE(2, 4))) == 0 &&
        (matchId = func_001B6CA8(buffer, EFFECT_KEY_TABLE(2, 5))) == 0 &&
        (matchId = func_001B6CA8(buffer, EFFECT_KEY_TABLE(2, 6))) == 0 &&
        (matchId = func_001B6CA8(buffer, EFFECT_KEY_TABLE(2, 7))) == 0) {
        matchId = func_001B6CA8(buffer, EFFECT_KEY_TABLE(2, 8));
    }
    /* Both flag words as one 64-bit load. A union member in GameLoopBlock would put every flag access in the alias set
     * that conflicts with everything, which changes the code of tu065.c and tu066.c. */
    if (*(unsigned long long *) &GAME_LOOP_BLOCK->loopFlags & EFFECT_KEY_REMAP_FLAGS) {
        matchId = func_001B9590(matchId);
        buffer = (char *)xcKeyRecordName(matchId);
    }
    if (matchId == 0) {
        return;
    }
    table->pairKeysA[table->pairCount] = matchId;
    table->pairKeysB[table->pairCount++] = 0;
    buffer = nameMapLookup(buffer);
    if (buffer == 0) {
        return;
    }
    matchId = func_001B6CA8(buffer, EFFECT_KEY_TABLE(3, 0));
    if (matchId == 0) {
        matchId = func_001B6CA8(buffer, EFFECT_KEY_TABLE(3, 1));
    }
    if (matchId == 0) {
        return;
    }
    table->pairKeysB[table->pairCount - 1] = matchId;
}


/* Appends one (key, B, C) triple to the effect table, then resolves the follow-up keys of key tables 3/0
 * and 3/1. */
void effectListsAddTriple(EffectLookupLists *effectLists, char *line) {
    s32 key;
    char *buffer;

    sscanf(line, "%s %s", gEffectScratchBase, gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET);
    if (effectLists->tripleCount >= COMMAND_KEY_TRIPLE_MAX) {
        return;
    }
    key = 0;
    if (strcasecmp(gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET, "NULL") != 0) {
        key = func_001B6CA8(gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET, EFFECT_KEY_TABLE(2, 5));
        if (key == 0) {
            return;
        }
    }
    effectLists->tripleKeysA[effectLists->tripleCount] = key;
    effectLists->tripleKeysB[effectLists->tripleCount] = 0;
    effectLists->tripleKeysC[effectLists->tripleCount++] = 0;
    if (key == 0) {
        return;
    }
    buffer = nameMapLookup(gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET);
    if (buffer == 0) {
        return;
    }
    key = func_001B6CA8(buffer, EFFECT_KEY_TABLE(3, 0));
    if (key == 0) {
        return;
    }
    effectLists->tripleKeysB[effectLists->tripleCount - 1] = key;
    buffer = nameMapLookup(gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET);
    if (buffer == 0) {
        return;
    }
    key = func_001B6CA8(buffer, EFFECT_KEY_TABLE(3, 1));
    if (key == 0) {
        return;
    }
    effectLists->tripleKeysC[effectLists->tripleCount - 1] = key;
}

/* Appends to listKeysA the first match of the line's second word in key tables 2/4, 2/8 or 2/0xB. */
void effectListsAddKeyA(EffectLookupLists *table, char *line) {
    s32 matchId;

    sscanf(line, "%s %s", gEffectScratchBase, gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET);
    if (table->listCountA < COMMAND_KEY_LIST_MAX) {
        if ((matchId = func_001B6CA8(gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET, EFFECT_KEY_TABLE(2, 4))) != 0 ||
            (matchId = func_001B6CA8(gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET, EFFECT_KEY_TABLE(2, 8))) != 0 ||
            (matchId = func_001B6CA8(gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET, EFFECT_KEY_TABLE(2, 0xB))) != 0) {
            table->listKeysA[table->listCountA++] = matchId;
        }
    }
}

/* Appends to matchIds the first match of the line's second word in key tables 3/0 or 3/1. */
void lookupListsAddMatch(EffectLookupLists *effectLists, char *line) {
    s32 matchId;

    sscanf(line, "%s %s", gEffectScratchBase, gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET);
    if (effectLists->matchIdCount < COMMAND_KEY_LIST_MAX &&
        ((matchId = func_001B6CA8(gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET, EFFECT_KEY_TABLE(3, 0))) != 0 ||
         (matchId = func_001B6CA8(gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET, EFFECT_KEY_TABLE(3, 1))) != 0)) {
        effectLists->matchIds[effectLists->matchIdCount++] = matchId;
    }
}

s32 srsParseEffectFileName(void *dest);

/* Appends the effect index srsParseEffectFileName gives for the line's second word to effectIndexes. */
void effectListsAddEffectIndex(EffectLookupLists *effectLists, char *line) {
    s32 effectIndex;

    sscanf(line, "%s %s", gEffectScratchBase, gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET);
    if (effectLists->effectIndexCount < COMMAND_KEY_LIST_MAX) {
        effectIndex = srsParseEffectFileName(gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET);
        effectLists->effectIndexes[effectLists->effectIndexCount++] = effectIndex;
    }
}

/* strncpy (identified from its code). */
char *strncpy(char *destination, const char *source, s32 count);

/* Copies the line's second word into effect record 0; nothing happens once a record is counted. */
void effectListsAddRecord(EffectLookupLists *effectLists, char *line) {
    s32 recordCount;

    sscanf(line, "%s %s", gEffectScratchBase, gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET);
    recordCount = effectLists->effectRecordCount;
    if (recordCount <= 0) {
        strncpy((char *)&effectLists->effectRecords[recordCount],
                      gEffectScratchBase + EFFECT_RECORD_BUFFER_OFFSET, sizeof(EffectRecordHead));
        effectLists->effectRecords[effectLists->effectRecordCount++].nameTerminator = 0;
    }
}

/* The kind characters; the index of the one read is stored in EffectScratchLine.index. */
s8 D_00550AB0[2] = { 'C', 'L' }; /* "CL" */

#define EFFECT_KIND_COUNT 2

/* Parse an effect kind line and copy its record name into effectLists->effectRecords[kind + 1]. */
void effectListsAddKindRecord(EffectLookupLists *effectLists, char *line) {
    s8 kindChar;
    char **scratchSlot;
    char *scratch;
    s32 i;
    s32 kind;

    /* The base is re-read through scratchSlot rather than from gEffectScratchBase directly: only this form gives the
       index store and the read after the loop the original's shared base register (a direct read reloads it at the
       loop exit). */
    scratchSlot = &gEffectScratchBase;
    scratch = *scratchSlot;
    ((EffectScratchLine *) scratch)->index = -1;
    sscanf(line, "%s %c %s", scratch, &kindChar, ((EffectScratchLine *) scratch)->recordName);
    for (i = 0; i < EFFECT_KIND_COUNT; i++) {
        if (kindChar == D_00550AB0[i]) {
            ((EffectScratchLine *) *scratchSlot)->index = i;
            break;
        }
    }
    scratch = *scratchSlot;
    kind = ((EffectScratchLine *) scratch)->index;
    if (kind >= 0) {
        strncpy((char *)&effectLists->effectRecords[kind + 1], ((EffectScratchLine *) scratch)->recordName,
                      sizeof(EffectRecordHead));
        effectLists->effectRecords[((EffectScratchLine *) gEffectScratchBase)->index + 1].nameTerminator = 0;
    }
}
