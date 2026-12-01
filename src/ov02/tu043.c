/*
 * OV02 original TU 43: 0x00a8ee98..0x00a8fb00 (20 functions)
 */
#include "common.h"
#include "ov02/tu009.h"
#include "main/xc_decode.h"
#include "main/control_entry.h"
#include "main/tu054.h"
#include "ov02/tu043.h"
#include "ov02/tu048.h"
#include "ov02/tu003.h"
#include "ov02/tu071.h"
#include "main/xenoActor.h"

/* Called with and without its unused argument. */
s32 RgBxxGetTexBase();

typedef struct ScriptJointTable {
    unsigned char unmodeled_00[0x48];
    short joints[8];
} ScriptJointTable;

typedef struct ScriptUnitView {
    unsigned char unmodeled_000[0x2B0];
    ScriptJointTable *jointTable;       /* +0x2B0 */
    struct XenoActor *motionActor;      /* +0x2B4 */
    struct XenoActor *children[4];      /* +0x2B8 */
} ScriptUnitView;

s32 unitChildModelBind(ScriptUnitView *unit, s32 index, void *handle);

extern s32 gSbScriptImageHandle;
s32 sbNativeBufferGet(s32);

void sbScriptImageInit(void) {
    gSbScriptImageHandle = 0;
    gSbScriptImageHandle = sbNativeBufferGet(1);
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
    poolBlockTagWordSet((void *) cmd.buffer, 0, cmd.key);
}

typedef struct SbPayload {
    s32 offset0;
    s32 unk_04;
    s32 offset8;
    s32 unk_0C;
    s32 unk_10;
    s32 unk_14;
    s32 offset18;
    s32 count;
} SbPayload;

/* XenoActor.rsrc as pointers: with the int stores of XenoActor, unitModelBind differs. */
typedef struct ActorResources {
    u8 unmodeled_000[0x504];
    void *resources[12];                /* +0x504: XenoActor.rsrc */
} ActorResources;

typedef struct SbScriptContext {
    unsigned char unmodeled_00[0x14];
    XenoActor *actor;
} SbScriptContext;

int xcLocatePayload(void *payload, void *source);

int XenoActorRebuildBuffers(struct XenoActor *actor);
s32 monsterModelBind(SbScriptContext *arg0)
{
    SbPayload *payload;
    SbPayload *data;
    ActorResources *actor;
    s32 resource;
    s32 found;

    resource = func_001B6918(0, 1, 0xCF010001, -1);
    if (resource == 0) {
        return resource;
    }
    actor = (ActorResources *) arg0->actor;
    found = xcLocatePayload(&payload, (void *) resource);
    if (found == 0) {
        return found;
    }
    data = payload;
    actor->resources[0] = (u8 *) data + data->offset0;
    actor->resources[1] = (u8 *) data + data->offset8;
    if (data->count > 0) {
        soundSlotLoadEvent((u8 *) data + data->offset18);
    }
    XenoActorRebuildBuffers((XenoActor *) actor);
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

typedef struct TexRequest {
    s32 unk_00;
    s32 texture;                        /* +0x04 */
    s32 handle;                         /* +0x08 */
    s32 unk_0C;
    s32 unk_10;
    s32 unk_14;
    s32 unk_18[2];
} TexRequest;

typedef struct TexEntry {
    unsigned char unmodeled_00[0x40];
    s16 unk_40[4];                      /* +0x40 */
} TexEntry;

TexEntry *battleEntrySlot(s32 kind);

void unitModelLoad(s32 kind, s32 value)
{
    TexRequest request;
    TexEntry *entry;
    s32 handle;
    s32 id;
    s32 i;

    request.unk_00 = 0;
    request.unk_0C = 0;
    request.unk_14 = 0;
    handle = func_001B6918(0, 1, value + 0xCF010100, -1);
    if (handle == 0) {
        return;
    }
    request.handle = handle;
    request.texture = RgBxxGetTexBase(kind);
    if (func_001B6918(0, 0, request.texture, -1) != request.handle) {
        func_001B70F0((XcLoadCommand *) &request);
        poolBlockTagWordSet((void *) request.handle, 0, request.texture);
    }
    handle = func_001B6918(0, 1, value + 0xCF020000, -1);
    if (handle == 0) {
        return;
    }
    request.handle = handle;
    request.texture = RgBxxGetTexNum(kind);
    if (func_001B6918(0, 0, request.texture, -1) != request.handle) {
        func_001B70F0((XcLoadCommand *) &request);
        poolBlockTagWordSet((void *) request.handle, 0, request.texture);
    }
    for (i = 0; i < 4; i++) {
        entry = battleEntrySlot(kind);
        if (entry != 0) {
            id = entry->unk_40[i];
            if (id != 0) {
                handle = func_001B6918(0, 1, value * 16 + 0xCF010200 + i, -1);
                if (handle == 0) {
                    return;
                }
                request.texture = RgBxxGetAltTexBase(id);
                if (request.texture != 0) {
                    request.handle = handle;
                    if (func_001B6918(0, 0, request.texture, -1) != request.handle) {
                        func_001B70F0((XcLoadCommand *) &request);
                        poolBlockTagWordSet((void *) request.handle, 0, request.texture);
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
    texAddr = RgBxxGetTexBase();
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

void unitResetMotion(BattleUnitSide *unit);

void srsStartResourceLoad(u8 *resource, s32 flag);

s32 poolBlockTagWordGet(s32 block, s32 fieldNumber);

void unitSoundSlotAssign(BattleUnitSide *unit, u8 *sound);

s32 unitModelBind(BattleUnitSide *unit, s32 key)
{
    SbPayload *payload;
    SbPayload *data;
    SbPayload *motionPayload;
    ActorResources *actor;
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
    actor = (ActorResources *) unit->motionActor;
    if (xcLocatePayload(&payload, (void *) model) == 0) {
        return 0;
    }
    data = payload;
    extra = 0;
    actor->resources[0] = (u8 *) data + data->offset0;
    actor->resources[1] = (u8 *) data + data->offset8;
    actor->resources[2] = (u8 *) data + data->unk_10;
    if (data->count != 0) {
        extra = (u8 *) data + data->offset18;
    }
    actor->resources[11] = extra;
    if (xcLocatePayload(&motionPayload, (void *) motion) == 0) {
        return 0;
    }
    actor->resources[4] = (u8 *) motionPayload + motionPayload->offset0;
    actor->resources[9] = gEmitterModelTable;
    unitResetMotion(unit);
    if (motionPayload->unk_0C > 0) {
        srsStartResourceLoad((u8 *) motionPayload + motionPayload->offset8, 0);
    }
    if (key < 0x12) {
        slot = unit->stats->targetId;
        for (i = 0; i < 4; i++) {
            entry = unit->stats->parameterValues[i];
            if (entry != 0) {
                texture = RgBxxGetAltTexBase(entry);
                if (texture != 0) {
                    handle = func_001B6918(0, 1, slot * 16 + i + 0xCF010200, -1);
                    if (handle != 0 && poolBlockTagWordGet(handle, 0) == texture) {
                        unitChildModelBind((ScriptUnitView *) unit, i, (void *) handle);
                    }
                }
            }
        }
    }
    if (motionPayload->unk_14 > 0) {
        unitSoundSlotAssign(unit, (u8 *) motionPayload + motionPayload->unk_10);
    }
    return 1;
}

struct XenoActor;

/* The payload located by xcLocatePayload: words relative to its own address (offset/size pairs). */
typedef struct ScriptPayload {
    int unk_00;
    int unk_04;
    int unk_08;
    int unk_0C;
    int unk_10;
    int unk_14;
    int unk_18;
    int unk_1C;
    int unk_20;
    int unk_24;
} ScriptPayload;

/* The joint ids the script attaches children to (at +0x48). */

/* The unit a script entry drives: joint table, motion actor and the four child slots. */

void unitResetActor(struct XenoActor *actor);

s32 XenoActorAttachChildToJoint(struct XenoActor *parent, struct XenoActor *child, s32 jointId);

s32 unitChildModelBind(ScriptUnitView *unit, s32 index, void *handle) {
    ActorResources *child;
    ScriptPayload *payload;
    ScriptPayload *data;
    s32 result;
    struct XenoActor *slot;

    child = (ActorResources *)unit->children[index];
    result = xcLocatePayload(&payload, handle);
    if (result != 0) {
        data = payload;
        slot = 0;
        child->resources[0] = ((unsigned char *)data + data->unk_00);
        child->resources[1] = ((unsigned char *)data + data->unk_08);
        if (data->unk_14 != 0) {
            slot = (struct XenoActor *)((unsigned char *)data + data->unk_10);
        }
        child->resources[2] = slot;
        slot = 0;
        if (data->unk_1C != 0) {
            slot = (struct XenoActor *)((unsigned char *)data + data->unk_18);
        }
        child->resources[11] = slot;
        slot = 0;
        if (data->unk_24 != 0) {
            slot = (struct XenoActor *)((unsigned char *)data + data->unk_20);
        }
        child->resources[4] = slot;
        unitResetActor((struct XenoActor *)child);
        XenoActorAttachChildToJoint(unit->motionActor, (struct XenoActor *)child,
                                    unit->jointTable->joints[index]);
        result = 1;
    }
    return result;
}

s32 * func_001B5C68();

s32 RgBxxGetTexBase(s32 unusedKind) {
    return *func_001B5C68();
}

s32 RgBxxGetTexNum(s32 unusedKind) {
    return func_001B5C68()[1];
}

s32 *gameOverSlotAt();

s32 RgBxxGetAltTexBase(s32 unusedId) {
    return *gameOverSlotAt();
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

    func_001B70F0((XcLoadCommand *) &cmd);

    if (kind == 5 && ov02ActionEntryGet(value)->templateId != 0) {
        cmd.buffer = (void *) 0xA19000;
        cmd.key = *gameOverSlotAt(ov02ActionEntryGet(value)->templateId);
        func_001B70F0((XcLoadCommand *) &cmd);
    }
}

s32 actionModelBind(BattleUnitSide *unit, s32 kind, s32 id)
{
    SbPayload *payload;
    u8 *model;
    s32 i;
    XenoActor *child;

    if (xcLocatePayload(&payload, (void *) 0x980000) == 0) {
        return 0;
    }
    if (payload->unk_04 > 0) {
        model = (u8 *) payload + payload->offset0;
        child = (XenoActor *) unit->motionActor;
        child->rsrc[5] = (int) model;
        for (i = 0; i < 4; i++) {
            if (unit->stats->parameterValues[i] != 0 && RgBxxGetAltTexBase(unit->stats->parameterValues[i]) != 0) {
                child = (XenoActor *) unit->children[i];
                child->rsrc[5] = (int) model;
            }
        }
    }
    if (payload->unk_0C > 0) {
        srsStartResourceLoad((u8 *) payload + payload->offset8, 1);
    }
    if (kind == 5) {
        if (ov02ActionEntryGet(id)->templateId != 0) {
            if (unitChildModelBind((ScriptUnitView *) unit, 3, (void *) 0xA19000) == 0) {
                return 0;
            }
            unitResetActor(unit->children[3]);
            unit->children[3]->drawFlags |= ACTOR_STATE_HIDDEN;
        }
    }
    if (payload->unk_14 > 0) {
        soundSlotSystemInit();
        soundSlotStateSet((u8 *) payload + payload->unk_10);
    }
    return 1;
}

typedef struct LoadCommandBlock {
    s32 kind;         /* +0x00 */
    s32 handle;       /* +0x04: the type-06 handle made from the argument */
    s32 imageHandle;  /* +0x08 */
    s32 unk_0C;
    s32 unk_10;
    s32 unk_14;
    s32 unk_18;
    s32 unk_1C;
} LoadCommandBlock;

void scriptImageLoad(s32 handleIndex) {
    LoadCommandBlock command;

    command.kind = 0;
    command.imageHandle = gSbScriptImageHandle;
    command.handle = handleMakeType06(handleIndex);
    command.unk_0C = 0;
    command.unk_14 = 0;
    func_001B70F0((XcLoadCommand *) &command);
}

s32 handleMakeType06(s32 battleHandleIndex) {
    return battleHandleIndex + 0x06010000;
}

s32 sbScriptImageGet(void) {
    return gSbScriptImageHandle;
}

int func_001B60B8(int mode);
extern unsigned char ov02DataSectionTable[];

void ov02DataSectionsLoad(void) {
    int command[6];

    command[2] = (int)ov02DataSectionTable;
    command[1] = 0x06010045;
    command[0] = 0;
    command[3] = 0;
    command[5] = 0;
    func_001B70F0((XcLoadCommand *) command);
    while (func_001B60B8(3) != 0) {
        xglSleep();
    }
}
