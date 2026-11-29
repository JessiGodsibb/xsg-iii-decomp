#include "common.h"

typedef int s32;

#include "main/tu347.h"

/* Native with an empty body: the script call has no effect. */
void sbNativeIgnoredCall(void) {
}

s32 VM_PLUGIN_CNT_GET();
s32 vmArgGet(s32 vm, s32 argIndex);
s32 sbSlotJumpRequest(s32 vm, s32 jumpCode);
void mapFlagSetBit0(s32 mapFlagIndex, s32 bitIsSet);
s32 mapFlagFindValue();

/* Native: sets bit 0 of the map flag of mapFlagIndex argument 1 to argument 2; needs exactly 2 arguments. Returns 1, or 0 after a jump request for a bad argument count or mapFlagIndex. */
s32 mapFlagBitSetLowNative(s32 vm) {
    s32 mapFlagIndex;

    if (VM_PLUGIN_CNT_GET(vm) != 2) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    mapFlagIndex = mapFlagFindValue(vmArgGet(vm, 1));
    if (mapFlagIndex == -1) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    mapFlagSetBit0(mapFlagIndex, vmArgGet(vm, 2));
    return 1;
}

void mapFlagSetBit1(s32 mapFlagIndex, s32 bitIsSet);

/* Native: sets bit 1 of the map flag of mapFlagIndex argument 1 to argument 2; needs exactly 2 arguments. Returns 1, or 0 after a jump request for a bad argument count or mapFlagIndex. */
s32 mapFlagBitSetHighNative(s32 vm) {
    s32 mapFlagIndex;

    if (VM_PLUGIN_CNT_GET(vm) != 2) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    mapFlagIndex = mapFlagFindValue(vmArgGet(vm, 1));
    if (mapFlagIndex == -1) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    mapFlagSetBit1(mapFlagIndex, vmArgGet(vm, 2));
    return 1;
}

s32 mapFlagSetupRow();
s32 vmArgTagGet();

/* Argument block of sbNativeSlotStartWithArgs, passed to mapFlagSetupRow as a whole. */
struct VmArgRecord {
    /* 0x00 */ s32 hasVmArgSecond;
    /* 0x04 */ s32 vmArgSecond;
    /* 0x08 */ s32 hasVmArgThird;
    /* 0x0C */ s32 vmArgThird;
    /* 0x10 */ s32 hasVmArgFourth;
    /* 0x14 */ s32 vmArgFourth;
    /* 0x18 */ s32 vmArgFifth;
    /* 0x1C */ s32 slotId;
};

/* Native: starts a mapFlagIndex with up to four optional arguments; each optional argument is present only when its tag (vmArgTagGet) is set. Needs exactly 5 arguments. */
s32 sbNativeSlotStartWithArgs(s32 vm) {
    struct VmArgRecord startCallArgs;
    s32 slotId;
    s32 slotNumber;

    /* kept: the comma form orders the mapFlagIndex lookup inside the guard; the split form is NOTSTRICT. */
    if ((VM_PLUGIN_CNT_GET(vm) != 5) || (slotId = vmArgGet(vm, 1), slotNumber = mapFlagFindValue(slotId), (slotNumber == -1))) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    if (vmArgTagGet(vm, 2) != 0) {
        startCallArgs.hasVmArgSecond = 1;
        startCallArgs.vmArgSecond = vmArgGet(vm, 2);
    } else {
        startCallArgs.hasVmArgSecond = 0;
        startCallArgs.vmArgSecond = 0;
    }
    if (vmArgTagGet(vm, 3) != 0) {
        startCallArgs.hasVmArgThird = 1;
        startCallArgs.vmArgThird = vmArgGet(vm, 3);
    } else {
        startCallArgs.hasVmArgThird = 0;
        startCallArgs.vmArgThird = 0;
    }
    if (vmArgTagGet(vm, 4) != 0) {
        startCallArgs.hasVmArgFourth = 1;
        startCallArgs.vmArgFourth = vmArgGet(vm, 4);
    } else {
        startCallArgs.hasVmArgFourth = 0;
        startCallArgs.vmArgFourth = 0;
    }
    startCallArgs.vmArgFifth = vmArgGet(vm, 5);
    startCallArgs.slotId = slotId;
    mapFlagSetupRow(slotNumber, &startCallArgs.hasVmArgSecond);
    return 1;
}

void mapFlagSetBits(s32 mapFlagIndex, s32 *mapFlagPairWords);

/* Native: passes two arguments (mapFlagPairWords 2 and 3) to the map flag pair setter mapFlagSetBits for mapFlagIndex argument 1; needs exactly 3 arguments. */
s32 mapFlagPairSetNative(s32 vm) {
    s32 mapFlagIndex;
    s32 mapFlagPairWords[2];

    if (VM_PLUGIN_CNT_GET(vm) != 3) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    mapFlagIndex = mapFlagFindValue(vmArgGet(vm, 1));
    if (mapFlagIndex == -1) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    mapFlagPairWords[0] = vmArgGet(vm, 2);
    mapFlagPairWords[1] = vmArgGet(vm, 3);
    mapFlagSetBits(mapFlagIndex, mapFlagPairWords);
    return 1;
}

void undulateVectorSetInScale(s32 vectorIndex, s32 *callArgs);

/* Native: sets undulate vector (argument 1, 1-based) from three arguments through undulateVectorSetInScale; needs exactly 4 arguments. */
s32 undulateVectorSetInScaleNative(s32 vm) {
    s32 vectorIndex;
    s32 scriptIndex;
    s32 callArgs[3];

    if (VM_PLUGIN_CNT_GET(vm) != 4) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    scriptIndex = vmArgGet(vm, 1);
    if ((unsigned int) (scriptIndex - 1) >= 16) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    vectorIndex = scriptIndex - 1;
    /* kept: this copy decides the argument register of the call below */
    scriptIndex = vectorIndex;
    callArgs[0] = vmArgGet(vm, 2);
    callArgs[1] = vmArgGet(vm, 3);
    callArgs[2] = vmArgGet(vm, 4);
    undulateVectorSetInScale(scriptIndex, callArgs);
    return 1;
}

void undulateVectorSetPointScale(s32 vectorIndex, s32 *callArgs);

/* Native: sets undulate vector (argument 1, 1-based) from three arguments through undulateVectorSetPointScale; needs exactly 4 arguments. */
s32 undulateVectorSetPointScaleNative(s32 vm) {
    s32 vectorIndex;
    s32 scriptIndex;
    s32 callArgs[3];

    if (VM_PLUGIN_CNT_GET(vm) != 4) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    scriptIndex = vmArgGet(vm, 1);
    if ((unsigned int) (scriptIndex - 1) >= 16) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    vectorIndex = scriptIndex - 1;
    /* kept: this copy decides the argument register of the call below */
    scriptIndex = vectorIndex;
    callArgs[0] = vmArgGet(vm, 2);
    callArgs[1] = vmArgGet(vm, 3);
    callArgs[2] = vmArgGet(vm, 4);
    undulateVectorSetPointScale(scriptIndex, callArgs);
    return 1;
}

void undulateSetVectorEnabled(s32 vectorIndex, s32 enabled);

/* Native: enables or disables undulate vector (argument 1, 1-based) with argument 2; needs exactly 2 arguments. */
s32 undulateVectorEnableNative(s32 vm) {
    s32 vectorIndex;
    s32 scriptIndex;

    if (VM_PLUGIN_CNT_GET(vm) != 2) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    scriptIndex = vmArgGet(vm, 1);
    if ((unsigned int) (scriptIndex - 1) >= 16) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    vectorIndex = scriptIndex - 1;
    /* kept: this copy decides the argument register of the call below */
    scriptIndex = vectorIndex;
    undulateSetVectorEnabled(scriptIndex, vmArgGet(vm, 2));
    return 1;
}

void undulateSetFlag(s32 flagNumber, s32 flagBits);

/* Native: sets undulate flag (argument 1, 1-based, up to 32) to the low byte of argument 2; needs exactly 2 arguments. */
s32 undulateFlagSetNative(s32 vm) {
    s32 flagNumber;
    s32 flagBits;
    s32 scriptIndex;

    if (VM_PLUGIN_CNT_GET(vm) != 2) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    scriptIndex = vmArgGet(vm, 1);
    flagBits = (unsigned char) vmArgGet(vm, 2);
    flagNumber = scriptIndex - 1;
    if ((unsigned int) flagNumber >= 32) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    undulateSetFlag(flagNumber, flagBits);
    return 1;
}

/* Native: stores the low byte of argument 2 into undulate flag (argument 1, 1-based, up to 32) through undulateMaskSetBit; needs exactly 2 arguments. */
s32 undulateFlagByteSetNative(s32 vm) {
    s32 flagNumber;
    s32 flagBits;
    s32 scriptIndex;

    if (VM_PLUGIN_CNT_GET(vm) != 2) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    scriptIndex = vmArgGet(vm, 1);
    flagBits = (unsigned char) vmArgGet(vm, 2);
    flagNumber = scriptIndex - 1;
    if ((unsigned int) flagNumber >= 32) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    undulateMaskSetBit(flagNumber, flagBits);
    return 1;
}

s32 mapStaticStoreProbe(s32);

/* Native: passes map group argument 1 to mapStaticStoreProbe; needs exactly 1 argument. */
s32 undulateNativeSetIndex(s32 vm) {
    s32 mapGroupId;

    if (VM_PLUGIN_CNT_GET() != 1) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    mapGroupId = vmArgGet(vm, 1);
    mapStaticStoreProbe(mapGroupId);
    return 1;
}
