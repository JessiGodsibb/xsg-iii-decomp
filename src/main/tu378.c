#include "common.h"

typedef int s32;

typedef long long s64;

typedef signed char s8;

extern s64 gMovieAutoSelectFlags;

/* Decode counter: a [start, end) window over decoded indices. Accessors below read and write these fields. */
typedef struct DecodeCounter {
    /* 0x00 */ s32 voiceStartPending; /* set while a voice flag fires; seVoiceStartDefault(1) then runs */
    /* 0x04 */ s32 decodedCount;
    /* 0x08 */ s32 decodedLastIndex;
    /* 0x0C */ s32 decodeStartIndex;
    /* 0x10 */ s32 decodeEndIndex;
    /* 0x14 */ s32 decodeLastIndex;
    /* 0x18 */ s32 decodedCountSaved;
    /* 0x1C */ s32 maskPairIndex;
    /* 0x20 */ s32 stepSource;
    /* 0x24 */ s8 wrapMode;
} DecodeCounter;

/* Halfword table: (up, down) mask pairs per maskPairIndex, read by decodeCounterStep. */
const unsigned short gDecodeCounterMaskTable[16] = {
    4096, 16384, 32768, 8192, 4, 8, 0, 0,
    0, 0, 32768, 8192, 128, 32, 0, 0
};

s32 counterGlobalMaskIsClear(void) {
    return (~gMovieAutoSelectFlags & 0x90C) == 0;
}

void decodeCounterClear(DecodeCounter *decodeCounter) {
    decodeCounter->decodedLastIndex = 0;
    decodeCounter->decodedCount = 0;
    decodeCounter->decodeLastIndex = 0;
    decodeCounter->decodeEndIndex = 0;
    decodeCounter->decodeStartIndex = 0;
    decodeCounter->maskPairIndex = 0;
    decodeCounter->stepSource = 0;
    decodeCounter->decodedCountSaved = 0;
    decodeCounter->voiceStartPending = 0;
}

void decodeCounterSetFlagC(DecodeCounter *decodeCounter, s8 decodeFlagValue) {
    decodeCounter->wrapMode = decodeFlagValue;
}

s32 decodeCounterGetCount(DecodeCounter *decodeCounter) {
    return decodeCounter->decodedCount;
}

s32 decodeCounterGetEnd(DecodeCounter *decodeCounter) {
    return decodeCounter->decodeEndIndex;
}

s32 decodeCounterGetStart(DecodeCounter *decodeCounter) {
    return decodeCounter->decodeStartIndex;
}

void decodeCounterSetFlagA(DecodeCounter *decodeCounter, s8 decodeFlagValue) {
    decodeCounter->maskPairIndex = decodeFlagValue;
}

void decodeCounterSetFlagB(DecodeCounter *decodeCounter, s8 decodeFlagValue) {
    decodeCounter->stepSource = decodeFlagValue;
}

void decodeCounterSetCount(DecodeCounter *decodeCounter, s32 newDecodedCount) {
    decodeCounter->decodedCount = newDecodedCount;
}

void decodeCounterSetDecodedLastIndex(DecodeCounter *decodeCounter, s32 newDecodedCount) {
    decodeCounter->decodedLastIndex = newDecodedCount - 1;
}

void decodeCounterSet(DecodeCounter *decodeCounter, s32 newDecodeStart, s32 newDecodeEnd, s32 newDecodeCount) {
    s32 storedDecodeStart;
    s32 storedDecodeEnd;
    s32 storedDecodeLastIndex;

    storedDecodeStart = newDecodeStart;
    storedDecodeEnd = newDecodeEnd;
    storedDecodeLastIndex = newDecodeCount - 1;
    decodeCounter->decodeLastIndex = storedDecodeLastIndex;
    decodeCounter->decodeEndIndex = storedDecodeEnd;
    decodeCounter->decodeStartIndex = storedDecodeStart;
}

void decodeCounterSetStart(DecodeCounter *decodeCounter, s32 newDecodeStart) {
    decodeCounter->decodeStartIndex = newDecodeStart;
}

void decodeCounterSetEnd(DecodeCounter *decodeCounter, s32 newDecodeEnd) {
    decodeCounter->decodeEndIndex = newDecodeEnd;
}

void decodeCounterSetLastIndex(DecodeCounter *decodeCounter, s32 newDecodeCount) {
    decodeCounter->decodeLastIndex = newDecodeCount - 1;
}

void decodeCounterStep(DecodeCounter *counter);

s32 counterRangeSnapshot(DecodeCounter *decodeCounter) {
    s32 decodedCount;

    decodeCounterStep(decodeCounter);
    decodedCount = decodeCounter->decodedCount;
    decodeCounter->decodedCountSaved = decodedCount;
    return decodedCount;
}

typedef struct SeVoiceStatusView {
    unsigned short statusBits00;
    unsigned short statusBits02;
    unsigned short voiceFlags;
    unsigned short statusBits06;
    unsigned char unmodeled_08[2];
    unsigned short statusBits0A;
} SeVoiceStatusView;

extern SeVoiceStatusView gSeVoiceStatus[];
extern const unsigned short gStepStatusMasks[8];
void seVoiceStartDefault(unsigned int voice);

/* Advances the decode counter one step from the voice status flags: the up or down
 * mask of its maskPairIndex moves the end index and the start index (wrapping), and
 * stepSource picks the status bits that step the start index. Sets the counter total. */
void decodeCounterStep(DecodeCounter *counter) {
    s32 decodeStart;
    s32 startLimit;
    s32 clampedWrapStart;
    s32 wrapStartIndex;
    s32 endTarget;
    s32 shiftedStart;
    unsigned int upMask;
    s32 voiceFlags;
    unsigned int downMask;

    upMask = gDecodeCounterMaskTable[counter->maskPairIndex * 2];
    voiceFlags = gSeVoiceStatus->voiceFlags;
    if (voiceFlags & upMask) {
        counter->voiceStartPending = 1;
        /* kept: one local carries the voice flags, then the wrap mode; a second local changes the registers. */
        voiceFlags = counter->wrapMode;
        switch (voiceFlags) {
        case 0:
            counter->decodeEndIndex--;
            if (counter->decodeEndIndex < 0) {
                counter->decodeEndIndex = 0;
                if (counter->decodeStartIndex >= 0) {
                    counter->decodeStartIndex--;
                    if (counter->decodeStartIndex < 0) {
                        counter->decodeStartIndex = 0;
                        counter->voiceStartPending = 0;
                    }
                }
            }
            break;
        case 1:
            counter->decodeEndIndex--;
            if (counter->decodeEndIndex < 0) {
                counter->decodeEndIndex = 0;
                if (counter->decodeStartIndex >= 0) {
                    counter->decodeStartIndex--;
                    if (counter->decodeStartIndex < 0) {
                        counter->decodeEndIndex = counter->decodeLastIndex;
                        counter->decodeStartIndex = counter->decodedLastIndex - counter->decodeLastIndex;
                        counter->voiceStartPending = 0;
                    }
                } else {
                    counter->decodeEndIndex = counter->decodeLastIndex;
                    counter->decodeStartIndex = counter->decodedLastIndex - counter->decodeLastIndex;
                }
            }
            break;
        case 2:
            counter->decodeEndIndex--;
            if (counter->decodeEndIndex < 0) {
                counter->decodeEndIndex = 0;
                if (counter->decodeStartIndex >= 0) {
                    counter->decodeStartIndex--;
                    if (counter->decodeStartIndex < 0) {
                        counter->voiceStartPending = 0;
                        counter->decodeStartIndex = 0;
                        if (gSeVoiceStatus->statusBits02 & upMask) {
                            counter->decodeStartIndex = counter->decodedLastIndex - counter->decodeLastIndex;
                            counter->decodeEndIndex = counter->decodeLastIndex;
                            counter->voiceStartPending = 1;
                        }
                    }
                }
            }
            break;
        }
    } else {
        downMask = gDecodeCounterMaskTable[counter->maskPairIndex * 2 + 1];
        if (voiceFlags & downMask) {
            counter->voiceStartPending = 1;
            switch (counter->wrapMode) {
            case 0:
                startLimit = counter->decodeLastIndex;
                counter->decodeEndIndex++;
                if (counter->decodeEndIndex > startLimit) {
                    counter->decodeEndIndex = startLimit;
                    if (counter->decodeStartIndex >= 0) {
                        counter->decodeStartIndex++;
                        wrapStartIndex = counter->decodedLastIndex - startLimit;
                        if (wrapStartIndex < counter->decodeStartIndex) {
                            counter->decodeStartIndex = wrapStartIndex;
                            counter->voiceStartPending = 0;
                        }
                    }
                }
                break;
            case 1:
                startLimit = counter->decodeLastIndex;
                counter->decodeEndIndex++;
                if (counter->decodeEndIndex > startLimit) {
                    counter->decodeEndIndex = startLimit;
                    if (counter->decodeStartIndex >= 0) {
                        counter->decodeStartIndex++;
                        if (counter->decodedLastIndex - startLimit < counter->decodeStartIndex) {
                            counter->decodeStartIndex = 0;
                            counter->decodeEndIndex = 0;
                            counter->voiceStartPending = 0;
                        }
                    }
                }
                break;
            case 2:
                startLimit = counter->decodeLastIndex;
                counter->decodeEndIndex++;
                if (counter->decodeEndIndex > startLimit) {
                    counter->decodeEndIndex = startLimit;
                    if (counter->decodeStartIndex >= 0) {
                        counter->decodeStartIndex++;
                        clampedWrapStart = counter->decodedLastIndex - startLimit;
                        if (clampedWrapStart < counter->decodeStartIndex) {
                            counter->voiceStartPending = 0;
                            counter->decodeStartIndex = clampedWrapStart;
                            if (gSeVoiceStatus->statusBits02 & downMask) {
                                counter->voiceStartPending = 1;
                                counter->decodeStartIndex = 0;
                                counter->decodeEndIndex = 0;
                            }
                        }
                    }
                }
                break;
            }
        }
    }
    decodeStart = counter->decodeStartIndex;
    switch (counter->stepSource) {
    case 1:
        if (gSeVoiceStatus->voiceFlags & gStepStatusMasks[2]) {
            counter->voiceStartPending = 1;
            if (decodeStart == 0) {
                if (counter->decodeEndIndex == 0) {
                    counter->voiceStartPending = 0;
                }
                counter->decodeEndIndex = 0;
            } else {
                shiftedStart = decodeStart - counter->decodeLastIndex - 1;
                counter->decodeStartIndex = shiftedStart;
                if (shiftedStart < 0) {
                    counter->decodeStartIndex = 0;
                    decodeStart = 0;
                } else {
                    decodeStart = shiftedStart;
                }
            }
        } else if (gSeVoiceStatus->voiceFlags & gStepStatusMasks[3]) {
            counter->voiceStartPending = 1;
            startLimit = counter->decodedLastIndex - counter->decodeLastIndex;
            if (decodeStart == startLimit) {
                endTarget = counter->decodedLastIndex - decodeStart;
                if (counter->decodeEndIndex == endTarget) {
                    counter->voiceStartPending = 0;
                }
                counter->decodeEndIndex = endTarget;
            } else {
                shiftedStart = decodeStart + counter->decodeLastIndex + 1;
                counter->decodeStartIndex = shiftedStart;
                if (startLimit < shiftedStart) {
                    counter->decodeStartIndex = startLimit;
                    decodeStart = startLimit;
                } else {
                    decodeStart = shiftedStart;
                }
            }
        }
        break;
    case 2:
        if (gSeVoiceStatus->statusBits0A & gStepStatusMasks[4]) {
            counter->voiceStartPending = 1;
            if (decodeStart == 0) {
                if (counter->decodeEndIndex == 0) {
                    counter->voiceStartPending = 0;
                }
                counter->decodeEndIndex = 0;
            } else {
                shiftedStart = decodeStart - counter->decodeLastIndex - 1;
                counter->decodeStartIndex = shiftedStart;
                if (shiftedStart < 0) {
                    counter->decodeStartIndex = 0;
                    decodeStart = 0;
                } else {
                    decodeStart = shiftedStart;
                }
            }
        } else if (gSeVoiceStatus->statusBits0A & gStepStatusMasks[5]) {
            counter->voiceStartPending = 1;
            startLimit = counter->decodedLastIndex - counter->decodeLastIndex;
            if (decodeStart == startLimit) {
                endTarget = counter->decodedLastIndex - decodeStart;
                if (counter->decodeEndIndex == endTarget) {
                    counter->voiceStartPending = 0;
                }
                counter->decodeEndIndex = endTarget;
            } else {
                shiftedStart = decodeStart + counter->decodeLastIndex + 1;
                counter->decodeStartIndex = shiftedStart;
                if (startLimit < shiftedStart) {
                    counter->decodeStartIndex = startLimit;
                    decodeStart = startLimit;
                } else {
                    decodeStart = shiftedStart;
                }
            }
        }
        break;
    case 3:
        if ((gSeVoiceStatus->voiceFlags & gStepStatusMasks[2]) || (gSeVoiceStatus->statusBits0A & gStepStatusMasks[4])) {
            counter->voiceStartPending = 1;
            if (decodeStart == 0) {
                if (counter->decodeEndIndex == 0) {
                    counter->voiceStartPending = 0;
                }
                counter->decodeEndIndex = 0;
            } else {
                shiftedStart = decodeStart - counter->decodeLastIndex - 1;
                counter->decodeStartIndex = shiftedStart;
                if (shiftedStart < 0) {
                    counter->decodeStartIndex = 0;
                    decodeStart = 0;
                } else {
                    decodeStart = shiftedStart;
                }
            }
        }
        if ((gSeVoiceStatus->voiceFlags & gStepStatusMasks[3]) || (gSeVoiceStatus->statusBits0A & gStepStatusMasks[5])) {
            counter->voiceStartPending = 1;
            startLimit = counter->decodedLastIndex - counter->decodeLastIndex;
            if (decodeStart == startLimit) {
                endTarget = counter->decodedLastIndex - decodeStart;
                if (counter->decodeEndIndex == endTarget) {
                    counter->voiceStartPending = 0;
                }
                counter->decodeEndIndex = endTarget;
            } else {
                shiftedStart = decodeStart + counter->decodeLastIndex + 1;
                counter->decodeStartIndex = shiftedStart;
                if (startLimit < shiftedStart) {
                    counter->decodeStartIndex = startLimit;
                    decodeStart = startLimit;
                } else {
                    decodeStart = shiftedStart;
                }
            }
        }
        break;
    }
    counter->decodedCount = decodeStart + counter->decodeEndIndex;
    if (counter->voiceStartPending != 0) {
        seVoiceStartDefault(1);
    }
    counter->voiceStartPending = 0;
}

extern s32 Get_Rnd_001B8CD0(s32 rollKey, s32 rollArg);
extern s32 func_00222848(s32 index, s32 rollKey, s32 rollArg);

/* Roll test: 1 when Get_Rnd_001B8CD0 hits; otherwise the first nonzero func_00222848
 * result over the indices 1..7, then 13..16 (0 when none hits). */
s32 rollHitAny(s32 rollKey, s32 rollArg) {
    s32 index;
    s32 result;

    result = 0;
    if (Get_Rnd_001B8CD0(rollKey, rollArg) != 0) {
        result = 1;
    } else {
        for (index = 0; index < 7; index++) {
            result = func_00222848(index + 1, rollKey, rollArg);
            if (result != 0) {
                break;
            }
        }
        if (result != 0) {
            return result;
        }
        index = 0;
        while (index < 4) {
            result = func_00222848(index + 13, rollKey, rollArg);
            index++;
            if (result != 0) {
                break;
            }
        }
        if (result != 0) {
            return result;
        }
    }
    return result;
}
