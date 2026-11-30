/*
 * OV04 original TU 1: 0x00a802a0..0x00a80930 (3 functions)
 */
#include "common.h"
#include "ov04/tu001.h"
#include "ov04/tu022.h"
#include "ov04/main_calls.h"
#include "ov04/tu007.h"
#include "ov04/get_019.h"
#include "ov04/board.h"

extern unsigned char gEmitterModelTable[];
extern void *D_00AAD580[];
extern void *D_00AAD594[];

/* Loads the two files of actor `index` (fileA into the buffer D_00AAD580[index], fileB into D_00AAD594[index]),
   or, when `preloaded` is set, takes them from CD read slots 0 and 1, and records them in D_00AA9078[index]. */
void actorFilesLoad(s16 index, int fileA, int fileB, signed char preloaded)
{
    XcLoadCommand request;
    void *data;
    void *payload;
    ActorFileHeaderA *headerA;
    ActorFileHeaderB *headerB;

    if (!preloaded) {
        request.channel = 0;
        request.key = fileA;
        request.buffer = D_00AAD580[index];
        request.completionCallback = 0;
        func_001B70F0(&request);
        data = request.buffer;
        while (func_001B60B8(0) != 0) {
            xglSleep();
        }
    } else {
        xglCdReadFileTable[0].state = 0;
        data = xglCdReadFileTable[0].result;
        fileA = xglCdReadFileTable[0].load.key;
    }
    xcLocatePayload(&payload, data);
    headerA = payload;
    D_00AA9078[index].headerACopy = *headerA;
    D_00AA9078[index].headerA = headerA;
    D_00AA9078[index].dataA = data;
    if (!preloaded) {
        request.channel = 0;
        request.key = fileB;
        request.buffer = D_00AAD594[index];
        request.completionCallback = 0;
        func_001B70F0(&request);
        data = request.buffer;
        while (func_001B60B8(0) != 0) {
            xglSleep();
        }
    } else {
        xglCdReadFileTable[1].state = 0;
        data = xglCdReadFileTable[1].result;
        fileB = xglCdReadFileTable[1].load.key;
    }
    xcLocatePayload(&payload, data);
    headerB = payload;
    D_00AA9078[index].headerBCopy = *headerB;
    D_00AA9078[index].dataB = data;
    D_00AA9078[index].fileNumberB = fileB;
    D_00AA9078[index].fileNumberA = fileA;
    D_00AA9078[index].headerB = headerB;
}

/* Creates an actor model and initializes its transform, motion and interpolation state. */
void actorTableCreateEntry(s16 actorIndex, s16 character)
{
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];
    ActorFileSet *files = &D_00AA9078[character];
    XenoActor *model = func_0028D670();
    int resource;
    int present;

    /* The shared board record stores the partial ActorModel view of this XenoActor. */
    actor->model = (ActorModel *) model;
    /* XenoActor.rsrc holds addresses as integers; the file offsets are in bytes. */
    resource = files->headerACopy.words[1] ? (int) files->headerA + files->headerACopy.words[0] : 0;
    present = files->headerACopy.words[3];
    model->rsrc[0] = resource;
    resource = present ? (int) files->headerA + files->headerACopy.words[2] : 0;
    present = files->headerACopy.words[5];
    model->rsrc[1] = resource;
    resource = present ? (int) files->headerA + files->headerACopy.words[4] : 0;
    present = files->headerACopy.words[7];
    model->rsrc[2] = resource;
    resource = present ? (int) files->headerA + files->headerACopy.words[6] : 0;
    present = files->headerBCopy.words[1];
    model->rsrc[11] = resource;
    model->rsrc[4] = present ? (int) files->headerB + files->headerBCopy.words[0] : 0;
    model->rsrc[9] = (int) gEmitterModelTable;
    XenoActorRebuildBuffers(model);
    XenoActorSetChannelValue(model, 0.0f);
    XenoActorSetMode(model, 0);
    XenoActorPushMatrix(model);
    model->drawFlags = (model->drawFlags | 0x80020008) & ~1;
    model->unmodeled_12c = 0.0f;
    model->unmodeled_0a0 = 0.0f;
    /* This word is cleared through its float view in the original. */
    *(f32 *) &model->unmodeled_0f8 = 0.0f;
    model->unmodeled_09c = 0;
    actor->position.vector.w = 1.0f;
    actor->rotation.vector.w = 1.0f;
    actor->scale.vector.x = actor->scale.vector.y = 1.0f;
    actor->position.vector.x = actor->position.vector.y = actor->position.vector.z = 0.0f;
    actor->rotation.vector.x = actor->rotation.vector.y = actor->rotation.vector.z = 0.0f;
    actor->eventFlags = 0x402;
    /* Copy aligned halves in pairs to retain the original load/store order. */
    ((u64 *) &actor->positionTo)[0] = ((u64 *) &actor->position)[0];
    ((u64 *) &actor->positionFrom)[0] = ((u64 *) &actor->position)[0];
    ((u64 *) &actor->positionTo)[1] = ((u64 *) &actor->position)[1];
    ((u64 *) &actor->positionFrom)[1] = ((u64 *) &actor->position)[1];
    ((u64 *) &actor->rotationTo)[0] = ((u64 *) &actor->rotation)[0];
    ((u64 *) &actor->rotationFrom)[0] = ((u64 *) &actor->rotation)[0];
    ((u64 *) &actor->rotationTo)[1] = ((u64 *) &actor->rotation)[1];
    ((u64 *) &actor->rotationFrom)[1] = ((u64 *) &actor->rotation)[1];
    actor->id = character;
    actor->scale.vector.z = 1.0f;
    actor->scale.vector.w = 1.0f;
    ((u64 *) &actor->scaleTo)[0] = ((u64 *) &actor->scale)[0];
    ((u64 *) &actor->scaleFrom)[0] = ((u64 *) &actor->scale)[0];
    ((u64 *) &actor->scaleTo)[1] = ((u64 *) &actor->scale)[1];
    ((u64 *) &actor->scaleFrom)[1] = ((u64 *) &actor->scale)[1];
    actor->velocity.w = 1.0f;
    actor->fadeAlpha = 1.0f;
    actor->positionStep = -1;
    actor->rotationStep = -1;
    actor->scaleStep = -1;
    actor->alphaStep = -1;
    actor->extent.vector.x = actor->extent.vector.z = 0.2f;
    actor->extent.vector.y = 1.2f;
    /* liftIndex is reset here, apart from the step resets, for the original store order. */
    actor->liftIndex = -1;
    actor->position.vector.y = 10.0f;
    actor->velocity.x = actor->velocity.y = actor->velocity.z = 0.0f;
    actor->targetPitch = 0.0f;
    actor->targetHeading = 0.0f;
    actor->targetRoll = 0.0f;
    actor->motionState = ACTOR_STATE_IDLE;
    actor->timer = 0;
    actor->direction = 0;
    actor->frameCount = 0;
    actorTableStartChannelValue(actorIndex, 1, 1.0f);
    transformSlotSetup(actorIndex + MOVING_ACTOR_TRANSFORM_FIRST, character + 39, &actor->position.vector, 0.0f);
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->flags |= 4;
}

/* Removes actor `actorIndex`: three effects burst from its transform (if shown), the transform is hidden and the
   actor's XenoActor released. */
void actorTableRemoveEntry(s16 actorIndex)
{
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];
    s32 i;

    if ((&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->kind != -1) {
        for (i = 0; i < 3; i++) {
            f32 x = Get_Rnd(-250, 250) / 1000.0f;
            f32 z = Get_Rnd(-250, 250) / 1000.0f;

            transformParticleSpawn(actor->id + 39,
                &(&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->position.vector, x, 0.25f, z, 0.3f);
        }
    }
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->kind = -1;
    XenoActorRelease((struct XenoActor *) actor->model);
    actor->id = -1;
    actor->model = 0;
}
