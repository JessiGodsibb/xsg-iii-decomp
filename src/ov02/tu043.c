/*
 * OV02 original TU 43: 0x00a8ee98..0x00a8fb00 (20 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/tu009.h"
#include "main/xc_decode.h"
#include "main/control_entry.h"
#include "main/tu054.h"
#include "ov02/tu043.h"
#include "ov02/tu018.h"
#include "ov02/tu048.h"
#include "ov02/tu003.h"
#include "ov02/tu071.h"
#include "main/xenoActor.h"
#include "ov02/tu024.h"
#include "ov02/calc.h"

s32 unitChildModelBind(BattleUnit *unit, s32 index, void *handle);

extern struct SbImageHeader *gSbScriptImageHandle;
unsigned char *sbNativeBufferGet(s32 nativeBufferId);

void sbScriptImageInit(void) {
    gSbScriptImageHandle = 0;
    gSbScriptImageHandle = (struct SbImageHeader *) sbNativeBufferGet(1);
}

extern s32 func_001B6520(s32 size);

extern int poolBlockTagWordSet(void *payloadAddr, int fieldNumber, int storedWord);

void scriptImageBlocksAlloc(void)
{
    void *block;
    s32 i;
    s32 j;

    block = (void *) func_001B6520(0x120000);
    if (block == 0) {
        return;
    }
    poolBlockTagWordSet(block, 1, 0xCF010001);
    poolBlockTagWordSet(block, 0, 0);
    for (i = 0; i < 3; i++) {
        block = (void *) func_001B6520(0x70800);
        if (block == 0) {
            return;
        }
        poolBlockTagWordSet(block, 1, i + 0xCF010100);
        poolBlockTagWordSet(block, 0, 0);
        block = (void *) func_001B6520(0xB0000);
        if (block == 0) {
            return;
        }
        poolBlockTagWordSet(block, 1, i + 0xCF020000);
        poolBlockTagWordSet(block, 0, 0);
        for (j = 0; j < 2; j++) {
            block = (void *) func_001B6520(0x10000);
            if (block == 0) {
                return;
            }
            poolBlockTagWordSet(block, 1, i * 16 + 0xCF010200 + j);
            poolBlockTagWordSet(block, 0, 0);
        }
    }
}

s32 func_001B6918();

void monsterModelLoad(s32 arg0) {
    XcLoadCommand cmd;
    s32 block;

    block = func_001B6918(0, 1, 0xCF010001, -1);
    if (block == 0) {
        return;
    }
    cmd.buffer = (void *) block;
    cmd.channel = 0;
    cmd.completionCallback = 0;
    cmd.key = handleMakeType01(arg0);
    cmd.flags = 0;
    if (func_001B6918(0, 0, cmd.key, -1) != 0) {
        return;
    }
    func_001B70F0(&cmd);
    poolBlockTagWordSet(cmd.buffer, 0, cmd.key);
}

int xcLocatePayload(void *payload, void *source);

int XenoActorRebuildBuffers(struct XenoActor *actor);
s32 monsterModelBind(struct MonsActorRecord *monster)
{
    XcPayloadLinks *payload;
    XcPayloadLinks *data;
    XenoActor *actor;
    s32 resource;
    s32 found;

    resource = func_001B6918(0, 1, 0xCF010001, -1);
    if (resource == 0) {
        return resource;
    }
    actor = monster->actor;
    found = xcLocatePayload(&payload, (void *) resource);
    if (found == 0) {
        return found;
    }
    data = payload;
    actor->rsrc[0] = (u8 *) data + data->firstOffset;
    actor->rsrc[1] = (u8 *) data + data->secondOffset;
    if (data->fourthPresent > 0) {
        soundSlotLoadEvent((u8 *) data + data->fourthOffset);
    }
    XenoActorRebuildBuffers(actor);
    return 1;
}

s32 handleMakeType01(s32 battleHandleIndex) {
    return battleHandleIndex + 0x01010000;
}

void actionDispatchByKind(s32 actionKind, s32 actionValue) {
    if (actionKind < 0x12) {
        unitModelLoad(actionKind, actionValue);
        return;
    }
    unitModelPreload(actionKind, actionValue);
}

void actionDispatchDefault(s32 kind, s32 value) {
    unitModelLoad(kind, value);
}

void unitModelLoad(s32 kind, s32 value)
{
    XcLoadCommand request;
    BattleStats *entry;
    s32 handle;
    s32 id;
    s32 i;

    request.channel = 0;
    request.completionCallback = 0;
    request.flags = 0;
    handle = func_001B6918(0, 1, value + 0xCF010100, -1);
    if (handle == 0) {
        return;
    }
    request.buffer = (void *) handle;
    request.key = RgBxxGetTexBase(kind);
    if (func_001B6918(0, 0, request.key, -1) != (s32) request.buffer) {
        func_001B70F0(&request);
        poolBlockTagWordSet(request.buffer, 0, request.key);
    }
    handle = func_001B6918(0, 1, value + 0xCF020000, -1);
    if (handle == 0) {
        return;
    }
    request.buffer = (void *) handle;
    request.key = RgBxxGetTexNum(kind);
    if (func_001B6918(0, 0, request.key, -1) != (s32) request.buffer) {
        func_001B70F0(&request);
        poolBlockTagWordSet(request.buffer, 0, request.key);
    }
    for (i = 0; i < 4; i++) {
        entry = battleEntrySlot(kind);
        if (entry != 0) {
            id = entry->weapons[i];
            if (id != 0) {
                handle = func_001B6918(0, 1, value * 16 + 0xCF010200 + i, -1);
                if (handle == 0) {
                    return;
                }
                request.key = RgBxxGetAltTexBase(id);
                if (request.key != 0) {
                    request.buffer = (void *) handle;
                    if (func_001B6918(0, 0, request.key, -1) != (s32) request.buffer) {
                        func_001B70F0(&request);
                        poolBlockTagWordSet(request.buffer, 0, request.key);
                    }
                }
            }
        }
    }
}

void unitModelPreload(s32 actionKind, s32 actionValue) {
    XcLoadCommand command;
    s32 offset;
    s32 texAddr;
    void *handle;

    offset = actionValue - 3;
    command.channel = 0;
    command.completionCallback = 0;
    command.flags = 0;
    texAddr = RgBxxGetTexBase(actionKind);
    if (func_001B6918(0, 0, texAddr, -1) == 0 && func_001B6118(3, texAddr) == 0) {
        command.key = texAddr;
        handle = func_001B7190(&command);
        if (handle == 0) {
            return;
        }
        poolBlockTagWordSet(handle, 1, offset + 0xCF040000);
    }
    texAddr = RgBxxGetTexNum(actionKind);
    if (func_001B6918(0, 0, texAddr, -1) == 0 && func_001B6118(3, texAddr) == 0) {
        command.key = texAddr;
        handle = func_001B7190(&command);
        if (handle == 0) {
            return;
        }
        poolBlockTagWordSet(handle, 1, offset + 0xCF040100);
    }
}

extern u8 gEmitterModelTable[];

void srsStartResourceLoad(u8 *resource, s32 flag);

s32 poolBlockTagWordGet(s32 block, s32 fieldNumber);

s32 unitModelBind(BattleUnit *unit, s32 key)
{
    XcPayloadLinks *payload;
    XcPayloadLinks *data;
    XcPayloadLinks *motionPayload;
    XenoActor *actor;
    s32 model;
    s32 motion;
    s32 entry;
    s32 texture;
    s32 handle;
    s32 slot;
    s32 i;
    u8 *extra;

    model = func_001B6918(0, 0, RgBxxGetTexBase(key), -1);
    if (model == 0) {
        return 0;
    }
    motion = func_001B6918(0, 0, RgBxxGetTexNum(key), -1);
    if (motion == 0) {
        return 0;
    }
    actor = unit->motionActor;
    if (xcLocatePayload(&payload, (void *) model) == 0) {
        return 0;
    }
    data = payload;
    extra = 0;
    actor->rsrc[0] = (u8 *) data + data->firstOffset;
    actor->rsrc[1] = (u8 *) data + data->secondOffset;
    actor->rsrc[2] = (u8 *) data + data->thirdOffset;
    if (data->fourthPresent != 0) {
        extra = (u8 *) data + data->fourthOffset;
    }
    actor->rsrc[11] = extra;
    if (xcLocatePayload(&motionPayload, (void *) motion) == 0) {
        return 0;
    }
    actor->rsrc[4] = (u8 *) motionPayload + motionPayload->firstOffset;
    actor->rsrc[9] = gEmitterModelTable;
    unitResetMotion(unit);
    if (motionPayload->secondPresent > 0) {
        srsStartResourceLoad((u8 *) motionPayload + motionPayload->secondOffset, 0);
    }
    if (key < BATTLE_UNIT_COUNT) {
        slot = unit->stats->tblSlot;
        for (i = 0; i < 4; i++) {
            entry = unit->stats->weapons[i];
            if (entry != 0) {
                texture = RgBxxGetAltTexBase(entry);
                if (texture != 0) {
                    handle = func_001B6918(0, 1, slot * 16 + i + 0xCF010200, -1);
                    if (handle != 0 && poolBlockTagWordGet(handle, 0) == texture) {
                        unitChildModelBind(unit, i, (void *) handle);
                    }
                }
            }
        }
    }
    if (motionPayload->thirdPresent > 0) {
        unitSoundSlotAssign(unit, (u8 *) motionPayload + motionPayload->thirdOffset);
    }
    return 1;
}

struct XenoActor;

s32 XenoActorAttachChildToJoint(struct XenoActor *parent, struct XenoActor *child, s32 jointId);

s32 unitChildModelBind(BattleUnit *unit, s32 index, void *handle) {
    XenoActor *child;
    XcPayloadLinks *payload;
    XcPayloadLinks *data;
    s32 result;
    unsigned char *slot;

    child = unit->children[index];
    result = xcLocatePayload(&payload, handle);
    if (result != 0) {
        data = payload;
        slot = 0;
        child->rsrc[0] = (unsigned char *) data + data->firstOffset;
        child->rsrc[1] = (unsigned char *) data + data->secondOffset;
        if (data->thirdPresent != 0) {
            slot = ((unsigned char *) data + data->thirdOffset);
        }
        child->rsrc[2] = slot;
        slot = 0;
        if (data->fourthPresent != 0) {
            slot = ((unsigned char *) data + data->fourthOffset);
        }
        child->rsrc[11] = slot;
        slot = 0;
        if (data->fifthPresent != 0) {
            slot = ((unsigned char *) data + data->fifthOffset);
        }
        child->rsrc[4] = slot;
        unitResetActor(child);
        XenoActorAttachChildToJoint(unit->motionActor, child,
                                    unit->stats->joints[index]);
        result = 1;
    }
    return result;
}

s32 *func_001B5C68(s32 kind);

s32 RgBxxGetTexBase(s32 kind) {
    return *func_001B5C68(kind);
}

s32 RgBxxGetTexNum(s32 kind) {
    return func_001B5C68(kind)[1];
}

s32 *gameOverSlotAt(s32 id);

s32 RgBxxGetAltTexBase(s32 id) {
    return *gameOverSlotAt(id);
}

void actionModelLoad(s32 kind, s32 value) {
    XcLoadCommand cmd;
    s32 offset;

    switch (kind) {
    case 3:
        cmd.key = 0x030100E2;
        break;
    case 4:
        cmd.key = 0x0301013A;
        break;
    case 5:
        cmd.key = 0x030100AD;
        break;
    default:
        return;
    }

    offset = value - 1;
    cmd.buffer = (void *) 0x980000;
    cmd.key += offset;
    cmd.channel = 0;
    cmd.completionCallback = 0;
    cmd.flags = 0;

    func_001B70F0(&cmd);

    if (kind == 5 && ov02ActionEntryGet(value)->templateId != 0) {
        cmd.buffer = (void *) 0xA19000;
        cmd.key = *gameOverSlotAt(ov02ActionEntryGet(value)->templateId);
        func_001B70F0(&cmd);
    }
}

s32 actionModelBind(BattleUnit *unit, s32 kind, s32 id)
{
    XcPayloadLinks *payload;
    u8 *model;
    s32 i;
    XenoActor *child;

    if (xcLocatePayload(&payload, (void *) 0x980000) == 0) {
        return 0;
    }
    if (payload->firstPresent > 0) {
        model = (u8 *) payload + payload->firstOffset;
        child = unit->motionActor;
        child->rsrc[5] = model;
        for (i = 0; i < 4; i++) {
            if (unit->stats->weapons[i] != 0 && RgBxxGetAltTexBase(unit->stats->weapons[i]) != 0) {
                child = unit->children[i];
                child->rsrc[5] = model;
            }
        }
    }
    if (payload->secondPresent > 0) {
        srsStartResourceLoad((u8 *) payload + payload->secondOffset, 1);
    }
    if (kind == 5) {
        if (ov02ActionEntryGet(id)->templateId != 0) {
            if (unitChildModelBind(unit, 3, (void *) 0xA19000) == 0) {
                return 0;
            }
            unitResetActor(unit->children[3]);
            unit->children[3]->drawFlags |= ACTOR_STATE_HIDDEN;
        }
    }
    if (payload->thirdPresent > 0) {
        soundSlotSystemInit();
        soundSlotStateSet((u8 *) payload + payload->thirdOffset);
    }
    return 1;
}

void scriptImageLoad(s32 handleIndex) {
    XcLoadCommand command;

    command.channel = 0;
    command.buffer = gSbScriptImageHandle;
    command.key = handleMakeType06(handleIndex);
    command.completionCallback = 0;
    command.flags = 0;
    func_001B70F0(&command);
}

s32 handleMakeType06(s32 battleHandleIndex) {
    return battleHandleIndex + 0x06010000;
}

struct SbImageHeader *sbScriptImageGet(void) {
    return gSbScriptImageHandle;
}

int func_001B60B8(int mode);

void ov02DataSectionsLoad(void) {
    XcLoadCommand command;

    command.buffer = ov02DataSectionTable;
    command.key = 0x06010045;
    command.channel = 0;
    command.completionCallback = 0;
    command.flags = 0;
    func_001B70F0(&command);
    while (func_001B60B8(3) != 0) {
        xglSleep();
    }
}
