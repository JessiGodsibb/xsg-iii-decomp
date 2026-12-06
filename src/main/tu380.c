#include "common.h"

typedef unsigned char u8;

typedef int s32;

#include "main/xc_decode.h"

extern unsigned char D_00402858[];
extern unsigned char gSoundTableRowFlags[];
extern unsigned char D_00403AF0[];
void *memset(void *s, int c, unsigned int n);

typedef struct SeSavedRecord {
    s32 word[3];
} SeSavedRecord;

/* The SE control block at gSeSoundContext: the six saved savedRecords at +0x44C and the workAreaSelector word at +0x1DBC.
 * func_002C7C98 and func_002C7CE8 move the first three savedRecords to the last three and back. */
typedef struct SeChannelBank {
    u8 unmodeled_000[0x44C];
    SeSavedRecord savedRecords[6];
    u8 unmodeled_494[0x1928];
    s32 workAreaSelector;
} SeChannelBank;

void seScriptTablesClear(void) {
    memset(D_00402858, 0, 0x200);
    memset(D_00403AF0, 0, 0xF);
    memset(gSoundTableRowFlags, 0, 0x100);
}

s32 tableGetWord(s32 *indexedWords, s32 wordPosition) {
    return indexedWords[wordPosition];
}

/* Returns the address of entry entryNumber of indexedOffsets (the table holds byte offsets from itself), or 0 when
 * that offset is empty. */
s32 func_002C7C50(void *indexedOffsets, s32 entryNumber) {
    s32 resolvedOffset;

    resolvedOffset = ((s32 *) indexedOffsets)[entryNumber];
    if (resolvedOffset == 0) {
        return 0;
    }
    return (s32) indexedOffsets + resolvedOffset;
}

void seChannelBankClear(void *channelBank) {
    memset(channelBank, 0, 0x1DC4);
}

void seChannelBankSetSelector(SeChannelBank *channelBank, s32 workAreaSelector) {
    channelBank->workAreaSelector = workAreaSelector;
}

void func_002C7C98(SeChannelBank *channelBank) {
    channelBank->savedRecords[4] = channelBank->savedRecords[1];
    channelBank->savedRecords[3] = channelBank->savedRecords[0];
    channelBank->savedRecords[5] = channelBank->savedRecords[2];
}

void func_002C7CE8(SeChannelBank *channelBank) {
    channelBank->savedRecords[1] = channelBank->savedRecords[4];
    channelBank->savedRecords[0] = channelBank->savedRecords[3];
    channelBank->savedRecords[2] = channelBank->savedRecords[5];
}

static unsigned char gSeIopCommandBuffer[400];
void xglCdWaitQueueDrain();

void seSendBufferInit(void) {
    XcLoadCommand commandBlock;

    memset(gSeIopCommandBuffer, 0, 0x800);
    xcBlockClear(&commandBlock);
    commandBlock.buffer = gSeIopCommandBuffer;
    commandBlock.key = 0x09000006;
    xcLoadFile(&commandBlock);
    xglCdWaitQueueDrain(0, 0, 0);
}

s32 tableGetWord(s32 *indexedWords, s32 wordPosition);

s32 seGetChannelHandle(s32 channelIndex) {
    extern s32 func_002C7C50();
    s32 channelEntryOffset;
    channelEntryOffset = tableGetWord((s32 *) gSeIopCommandBuffer, 1);
    return func_002C7C50(&gSeIopCommandBuffer[channelEntryOffset], channelIndex);
}

static s32 gSeIopTransferBuffer;
s32 memPoolAlloc(s32);

void seIopTransferBufferAlloc(void) {
    gSeIopTransferBuffer = memPoolAlloc(0x80000);
}

void seSendWorkAreaInit(SeChannelBank *channelBank) {
    XcLoadCommand commandBlock;

    memset((void *) gSeIopTransferBuffer, 0, 0x80000);
    xcBlockClear(&commandBlock);
    if (channelBank->workAreaSelector == 0) {
        commandBlock.key = 0x09000007;
    } else {
        commandBlock.key = 0x09000008;
    }
    commandBlock.buffer = (void *) gSeIopTransferBuffer;
    xcLoadFile(&commandBlock);
    xglCdWaitQueueDrain(0, 0, 0);
}

typedef struct SeScriptSlot {
    s32 keyWord;
    s32 placedBefore;
    s32 unmodeled_08[3];
    s32 scriptRecordCount;
    s32 placedCount;
    s32 percent;
    s32 enabled;
} SeScriptSlot;

typedef struct SeScriptPlacement {
    short slot;
    short index;
} SeScriptPlacement;

typedef struct SeScriptBlock {
    s32 percent;
    s32 bankCount;
    s32 listedSlotCount;
    s32 scriptRecordTotal;
    s32 placedTotal;
    SeScriptSlot bankSlots[30];
    u8 unmodeled_44C[0x54];
    s32 listedSlots[30];
    SeScriptPlacement recordPlacements[512];
    SeScriptPlacement flagPlacements[512];
    s32 placedRecords[512];
} SeScriptBlock;

/* Scans one DBF script bank from the IOP transfer buffer, updates per-record flags in D_00402858 and * placement tables in block, and writes the slot summary fields for bankSlots[slot]. */ void seScriptBankScan(SeScriptBlock *block, s32 bufferOffset, s32 unused, s32 slot);

/* Refreshes the script block from the IOP transfer buffer: each slot (seScriptBankScan) with its record base, placed
 * totals and percentage, the list of slots with placed savedRecords, and at 100% the completion flags in D_00402858. */
void scriptBlockRefresh(SeScriptBlock *scriptBlock) {
    s32 bankRecordOffsets[32];
    s32 i;
    s32 listedSlotCount;
    s32 recordsBeforeSlot;
    s32 placedSoFar;
    s32 placedPercent;

    i = 0;
    scriptBlock->bankCount = tableGetWord((s32 *) gSeIopTransferBuffer, 0);
    if (scriptBlock->bankCount > 0) {
        do {
            bankRecordOffsets[i] = tableGetWord((s32 *) gSeIopTransferBuffer, 2 * i + 1);
            i++;
        } while (i < scriptBlock->bankCount);
    }
    scriptBlock->listedSlotCount = 0;
    scriptBlock->placedTotal = 0;
    scriptBlock->scriptRecordTotal = 0;
    recordsBeforeSlot = 0;
    placedSoFar = 0;
    listedSlotCount = 0;
    i = 0;
    if (scriptBlock->bankCount > 0) {
        do {
            scriptBlock->bankSlots[i].placedBefore = placedSoFar;
            seScriptBankScan(scriptBlock, bankRecordOffsets[i], recordsBeforeSlot, i);
            placedSoFar += scriptBlock->bankSlots[i].placedCount;
            recordsBeforeSlot += scriptBlock->bankSlots[i].scriptRecordCount;
            scriptBlock->scriptRecordTotal += scriptBlock->bankSlots[i].scriptRecordCount;
            scriptBlock->placedTotal += scriptBlock->bankSlots[i].placedCount;
            if (scriptBlock->bankSlots[i].scriptRecordCount > 0) {
                scriptBlock->bankSlots[i].percent =
                    (100 * scriptBlock->bankSlots[i].placedCount) / scriptBlock->bankSlots[i].scriptRecordCount;
            }
            if (scriptBlock->bankSlots[i].placedCount > 0) {
                scriptBlock->listedSlots[listedSlotCount] = i;
                listedSlotCount++;
            }
            i++;
        } while (i < scriptBlock->bankCount);
    }
    placedPercent = (100 * scriptBlock->placedTotal) / scriptBlock->scriptRecordTotal;
    scriptBlock->listedSlotCount = listedSlotCount;
    scriptBlock->percent = placedPercent;
    if (placedPercent == 100) {
        if ((D_00402858[0] & 2) == 0) {
            D_00402858[0] |= 3;
        }
        for (i = 1; i < scriptBlock->scriptRecordTotal + 1 && (D_00402858[i] & 0x10) != 0; i++) {
        }
        if (i == scriptBlock->scriptRecordTotal + 1) {
            D_00402858[0] |= 4;
        }
    }
}

s32 memPoolFree(s32);

void seIopTransferBufferFree(void) {
    memPoolFree(gSeIopTransferBuffer);
}

extern s32 masterFlagValueGet(void);

/* Stores one word at scriptSlotBase + byteOffset inside a script slot record (raw layout write). */
static inline void seScriptSlotStoreWord(u8 *scriptSlotBase, s32 byteOffset, s32 value) {
    *(s32 *) (scriptSlotBase + byteOffset) = value;
}

/* Stores one pointer at scriptSlotBase + byteOffset inside a script slot record (raw layout write). */
static inline void seScriptSlotStorePtr(u8 *scriptSlotBase, s32 byteOffset, void *value) {
    *(void **) (scriptSlotBase + byteOffset) = value;
}

/* Scans one DBF script bank from the IOP transfer buffer, updates per-record flags in D_00402858 and
 * placement tables in block, and writes the slot summary fields for bankSlots[slot]. */
void seScriptBankScan(SeScriptBlock *block, s32 bufferOffset, s32 unused, s32 slot) {
    s32 recordCount;
    char *bankBytes;
    s32 keyWord;
    s32 slotByteOffset;
    char *recordStatusByte;
    s32 placed;
    s32 tier;
    s32 index;
    s32 limit;
    s32 flagValue;
    unsigned int flagBit;
    s32 done;
    s32 slotHeadOffset;
    s32 slotCountsOffset;
    u8 *enabledBasePtr;
    u8 *placedBasePtr;

    bankBytes = (char *) gSeIopTransferBuffer + bufferOffset;
    slotByteOffset = slot * 36;
    {
        u8 *slotBasePtr;
        char *recordFlags;
        s32 enabledByteOffset;
        u8 *countBasePtr;
        char *bankRecordBytes;
        s32 wordBase;

        slotBasePtr = (u8 *) &block->bankCount;
        keyWord = 0;
        flagValue = slotByteOffset + 48;
        block->bankSlots[slot].enabled = 0;
        enabledByteOffset = flagValue;
        placed = 0;
        recordCount = 0;
        countBasePtr = (u8 *) &block->listedSlotCount;
        bankRecordBytes = bankBytes;
        wordBase = 0;
        goto scan;
        for (;;) {
            index = 0;
        scan:
            if (bankRecordBytes[0] != 'D' || bankRecordBytes[1] != 'B' || bankRecordBytes[2] != 'F') {
                goto finish;
            }
            index = tableGetWord((s32 *) bankBytes, wordBase * 4 + 1);
            block->recordPlacements[index].slot = slot;
            block->recordPlacements[index].index = recordCount;
            if (recordCount == 0) {
                keyWord = func_002C7C50((s32) bankBytes, 3);
            }
            done = 0;
            tier = 0;
            enabledBasePtr = (u8 *) &block->bankCount;
            do {
                limit = tableGetWord((s32 *) bankBytes, wordBase * 4 + 15 + tier);
                if (limit >= 0) {
                    flagValue = masterFlagValueGet();
                    if (flagValue >= limit) {
                        recordStatusByte = (char *) &D_00402858[index];
                        flagBit = 2 << tier;
                        if ((*recordStatusByte & flagBit) == 0) {
                            *recordStatusByte |= flagBit;
                            if ((*recordStatusByte & 1) == 0) {
                                *recordStatusByte |= 1;
                            }
                        }
                        if (done == 0) {
                            block->flagPlacements[index].slot = slot;
                            block->flagPlacements[index].index = placed;
                            block->placedRecords[block->placedTotal + placed] = index;
                            done = 1;
                            placed++;
                        }
                        recordFlags = (char *) &D_00402858[index];
                        if ((*recordFlags & 1) != 0) {
                            seScriptSlotStoreWord(enabledBasePtr, enabledByteOffset, 1);
                        }
                    } else {
                        if (limit == 0x200) {
                            recordStatusByte = (char *) &D_00402858[index];
                            if ((*recordStatusByte & 0xE) != 0) {
                                if (done == 0) {
                                    block->flagPlacements[index].slot = slot;
                                    block->flagPlacements[index].index = placed;
                                    block->placedRecords[block->placedTotal + placed] = index;
                                    done = 1;
                                    placed++;
                                }
                                if ((*recordStatusByte & 1) != 0) {
                                    seScriptSlotStoreWord(enabledBasePtr, enabledByteOffset, 1);
                                }
                            }
                        }
                    }
                } else {
                    if (recordCount > 0) {
                        recordStatusByte = (char *) &D_00402858[index];
                        if ((*recordStatusByte & 0xE) != 0) {
                            *recordStatusByte |= 0x10;
                        }
                    }
                }
                tier++;
            } while (tier < 3);
            bankRecordBytes += 208;
            wordBase += 13;
            recordCount++;
        }
    finish:
        placedBasePtr = (u8 *) &block->scriptRecordTotal;
        slotCountsOffset = slot * 36 + 32;
        slotHeadOffset = slot * 36 + 16;
        {
            u8 *tailFirstBasePtr = (u8 *) &block->placedTotal;
            u8 *tailSecondBasePtr = (u8 *) &block->bankSlots[0].keyWord;

            seScriptSlotStoreWord(countBasePtr, slotCountsOffset, recordCount);
            seScriptSlotStoreWord(placedBasePtr, slotCountsOffset, placed);
            seScriptSlotStoreWord(placedBasePtr, slotHeadOffset, 0);
            seScriptSlotStorePtr(slotBasePtr, slotHeadOffset, (void *) keyWord);
            seScriptSlotStoreWord(tailFirstBasePtr, slotHeadOffset, 0);
            seScriptSlotStoreWord(tailSecondBasePtr, slotHeadOffset, 0);
        }
    }
}

s32 seIopTransferBufferGet(void) {
    return gSeIopTransferBuffer;
}

/* One 200-byte DBF voice record of the IOP transfer buffer: the magic bytes, then 49 words. thresholdBase, thresholdMid and thresholdHigh are
 * the thresholds the voice code reads; the other words are not modelled yet. */
typedef struct SeVoiceThresholds {
    u8 magic[4];
    s32 unk_04;  /* +0x04 */
    s32 unk_08;  /* +0x08 */
    s32 unk_0C;  /* +0x0C: offset-table entry */
    s32 unk_10;  /* +0x10 */
    s32 unk_14;  /* +0x14: offset-table entry */
    s32 unk_18;  /* +0x18 */
    s32 unk_1C;  /* +0x1C */
    s32 unk_20;  /* +0x20 */
    s32 unk_24;  /* +0x24: offset-table entry */
    s32 unk_28;  /* +0x28: offset-table entry */
    s32 unk_2C;  /* +0x2C: offset-table entry */
    s32 unk_30;  /* +0x30: offset-table entry */
    s32 unk_34;  /* +0x34: offset-table entry */
    s32 unk_38;  /* +0x38: offset-table entry */
    s32 thresholdBase;  /* +0x3C: threshold base */
    s32 thresholdMid;  /* +0x40: threshold mid */
    s32 thresholdHigh;  /* +0x44: threshold high */
    s32 unk_48;  /* +0x48 */
    s32 unk_4C;  /* +0x4C */
    s32 unk_50;  /* +0x50 */
    s32 unk_54;  /* +0x54 */
    s32 unk_58;  /* +0x58 */
    s32 unk_5C;  /* +0x5C */
    s32 unk_60;  /* +0x60 */
    s32 unk_64;  /* +0x64 */
    s32 unk_68;  /* +0x68 */
    s32 unk_6C;  /* +0x6C */
    s32 unk_70;  /* +0x70 */
    s32 unk_74;  /* +0x74 */
    s32 unk_78;  /* +0x78 */
    s32 unk_7C;  /* +0x7C */
    s32 unk_80;  /* +0x80 */
    s32 unk_84;  /* +0x84 */
    s32 unk_88;  /* +0x88 */
    s32 unk_8C;  /* +0x8C */
    s32 unk_90;  /* +0x90 */
    s32 unk_94;  /* +0x94 */
    s32 unk_98;  /* +0x98 */
    s32 unk_9C;  /* +0x9C */
    s32 unk_A0;  /* +0xA0 */
    s32 unk_A4;  /* +0xA4 */
    s32 unk_A8;  /* +0xA8 */
    s32 unk_AC;  /* +0xAC */
    s32 unk_B0;  /* +0xB0 */
    s32 unk_B4;  /* +0xB4 */
    s32 unk_B8;  /* +0xB8 */
    s32 unk_BC;  /* +0xBC */
    s32 unk_C0;  /* +0xC0 */
    s32 unk_C4;  /* +0xC4 */
} SeVoiceThresholds;

/* Copies the DBF record of sound (52 words per record) of bank into voiceThresholds. Returns 0 when the magic is not DBF. */
s32 seVoiceThresholdsLoad(SeVoiceThresholds *voiceThresholds, s32 bank, s32 sound) {
    s32 bankRecordOffsets[32];
    char *dbfRecord;
    s32 remaining;
    s32 dbfWordIndex;
    s32 loopIndex;
    s32 *offsetCursor;
    s32 bankCount;
    s32 fetchIndex;

    /* The bank offsets sit at the odd words 1, 3, 5, ... of the transfer buffer after the bank count. */
    bankCount = tableGetWord((s32 *) gSeIopTransferBuffer, 0);
    if (bankCount > 0) {
        remaining = bankCount;
        offsetCursor = bankRecordOffsets;
        loopIndex = 1;
        do {
            *offsetCursor = tableGetWord((s32 *) gSeIopTransferBuffer, loopIndex);
            loopIndex = loopIndex + 2;
            offsetCursor = offsetCursor + 1;
            remaining = remaining - 1;
        } while (remaining != 0);
    }
    dbfRecord = (char *) gSeIopTransferBuffer + bankRecordOffsets[bank];
    dbfWordIndex = ((((sound << 1) + sound) << 2) + sound) << 2;
    if (dbfRecord[0] != 'D' || dbfRecord[1] != 'B' || dbfRecord[2] != 'F') {
        return 0;
    }
    voiceThresholds->magic[0] = dbfRecord[0];
    dbfWordIndex = dbfWordIndex + 1;
    fetchIndex = dbfWordIndex;
    dbfWordIndex = dbfWordIndex + 1;
    voiceThresholds->magic[1] = dbfRecord[1];
    voiceThresholds->magic[2] = dbfRecord[2];
    voiceThresholds->magic[3] = dbfRecord[3];
    voiceThresholds->unk_04 = tableGetWord((s32 *) dbfRecord, fetchIndex);
    voiceThresholds->unk_08 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_0C = func_002C7C50((s32) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_10 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_14 = func_002C7C50((s32) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_18 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_1C = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_20 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_24 = func_002C7C50((s32) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_30 = func_002C7C50((s32) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_28 = func_002C7C50((s32) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_34 = func_002C7C50((s32) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_2C = func_002C7C50((s32) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_38 = func_002C7C50((s32) dbfRecord, dbfWordIndex++);
    voiceThresholds->thresholdBase = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->thresholdMid = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->thresholdHigh = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_48 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_54 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_60 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_6C = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_78 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_84 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_90 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_9C = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_A8 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_B4 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_4C = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_58 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_64 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_70 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_7C = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_88 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_94 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_A0 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_AC = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_B8 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_50 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_5C = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_68 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_74 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_80 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_8C = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_98 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_A4 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_B0 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_BC = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_C0 = tableGetWord((s32 *) dbfRecord, dbfWordIndex++);
    voiceThresholds->unk_C4 = tableGetWord((s32 *) dbfRecord, dbfWordIndex);
    return 1;
}

void seIdleNoop(void) {

}

void seIopTransferChannelLookup(s32 channelIndex) {
    s32 channelEntryOffset;
    channelEntryOffset = tableGetWord((s32 *) gSeIopTransferBuffer, 0x3D);
    func_002C7C50(gSeIopTransferBuffer + channelEntryOffset, channelIndex);
}

static u8 D_005F0050[0x670];