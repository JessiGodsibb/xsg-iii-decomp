/*
 * OV04 original TU 7: 0x00a974e0..0x00a98450 (8 functions)
 */
#include "common.h"
#include "ov04/tu007.h"
#include "ov04/board.h"
#include "ov04/main_calls.h"
#include "ov04/get_019.h"
#include "ov04/libc.h"
#include "ov04/tu020.h"
#include "ov04/tu015.h"

extern char gRankTextPrefix[];
extern char gRankTextSuffix[];
extern char gBoardTextPrefix[];
extern char gBoardTextSuffix[];

void textTemplatesInit(void)
{
    char *timeText = OV04_TEXT(0x376);
    char *scoreText = OV04_TEXT(0x377);
    char *statusText = OV04_TEXT(0x378);
    char *cursorText = OV04_TEXT(0x379);
    s16 i = 0;

    gBestTimesText[0] = 0;
    strcat(gBestTimesText, gRankTextPrefix);
    strcat(gBestTimesText, timeText);
    strcat(gBestTimesText, gRankTextSuffix);
    gBestScoresText[0] = 0;
    strcat(gBestScoresText, gRankTextPrefix);
    strcat(gBestScoresText, scoreText);
    strcat(gBestScoresText, gRankTextSuffix);
    gBoardStatusText[0] = 0;
    strcat(gBoardStatusText, gBoardTextPrefix);
    strcat(gBoardStatusText, statusText);
    strcat(gBoardStatusText, gBoardTextSuffix);
    gBoardCursorText[0] = 0;
    strcat(gBoardCursorText, gBoardTextPrefix);
    strcat(gBoardCursorText, cursorText);
    strcat(gBoardCursorText, gBoardTextSuffix);
    gBestTimesDigitOffsets[0] = textFind(timeText, "h1");
    gBestTimesDigitOffsets[1] = textFind(timeText, "m1");
    gBestTimesDigitOffsets[2] = textFind(timeText, "s1");
    gBestTimesDigitOffsets[3] = textFind(timeText, "h2");
    gBestTimesDigitOffsets[4] = textFind(timeText, "m2");
    gBestTimesDigitOffsets[5] = textFind(timeText, "s2");
    gBestTimesDigitOffsets[6] = textFind(timeText, "h3");
    gBestTimesDigitOffsets[7] = textFind(timeText, "m3");
    gBestTimesDigitOffsets[8] = textFind(timeText, "s3");
    gBestTimesDigitOffsets[9] = textFind(timeText, "h4");
    gBestTimesDigitOffsets[10] = textFind(timeText, "m4");
    gBestTimesDigitOffsets[11] = textFind(timeText, "s4");
    gBestTimesDigitOffsets[12] = textFind(timeText, "h5");
    gBestTimesDigitOffsets[13] = textFind(timeText, "m5");
    gBestTimesDigitOffsets[14] = textFind(timeText, "s5");
    for (i = 0; i < 15; i++) {
        gBestTimesDigitOffsets[i] += strlen(gRankTextPrefix);
    }
    gBestScoresDigitOffsets[0] = textFind(scoreText, "num1");
    gBestScoresDigitOffsets[1] = textFind(scoreText, "num2");
    gBestScoresDigitOffsets[2] = textFind(scoreText, "num3");
    gBestScoresDigitOffsets[3] = textFind(scoreText, "num4");
    gBestScoresDigitOffsets[4] = textFind(scoreText, "num5");
    for (i = 0; i < 5; i++) {
        gBestScoresDigitOffsets[i] += strlen(gRankTextPrefix);
    }
    gBoardStatusDigitOffsets[0] = textFind(statusText, "#l");
    gBoardStatusDigitOffsets[1] = textFind(statusText, "#n");
    gBoardStatusDigitOffsets[2] = textFind(statusText, "#bl");
    gBoardStatusDigitOffsets[3] = textFind(statusText, "#g");
    gBoardStatusDigitOffsets[4] = textFind(statusText, "$");
    gBoardStatusDigitOffsets[5] = textFind(statusText, "#m");
    for (i = 0; i < 6; i++) {
        gBoardStatusDigitOffsets[i] += strlen(gBoardTextPrefix);
    }
    gBoardStatusText[gBoardStatusDigitOffsets[0]] =
        gBoardStatusText[gBoardStatusDigitOffsets[0] + 1] =
        gBoardStatusText[gBoardStatusDigitOffsets[1]] =
        gBoardStatusText[gBoardStatusDigitOffsets[1] + 1] =
        gBoardStatusText[gBoardStatusDigitOffsets[2]] =
        gBoardStatusText[gBoardStatusDigitOffsets[2] + 1] =
        gBoardStatusText[gBoardStatusDigitOffsets[2] + 2] =
        gBoardStatusText[gBoardStatusDigitOffsets[3]] =
        gBoardStatusText[gBoardStatusDigitOffsets[3] + 1] =
        gBoardStatusText[gBoardStatusDigitOffsets[4]] =
        gBoardStatusText[gBoardStatusDigitOffsets[5]] =
        gBoardStatusText[gBoardStatusDigitOffsets[5] + 1] = '0';
    gBoardCursorDigitOffsets[0] = textFind(cursorText, "xx");
    gBoardCursorDigitOffsets[1] = textFind(cursorText, "yy");
    gBoardCursorDigitOffsets[2] = textFind(cursorText, "zz");
    for (i = 0; i < 3; i++) {
        gBoardCursorDigitOffsets[i] += strlen(gBoardTextPrefix);
    }
    gBoardCursorText[gBoardCursorDigitOffsets[0]] =
        gBoardCursorText[gBoardCursorDigitOffsets[0] + 1] =
        gBoardCursorText[gBoardCursorDigitOffsets[1]] =
        gBoardCursorText[gBoardCursorDigitOffsets[1] + 1] =
        gBoardCursorText[gBoardCursorDigitOffsets[2]] =
        gBoardCursorText[gBoardCursorDigitOffsets[2] + 1] = '0';
}

s32 XenoActorCheckMode(struct XenoActor *actor, int motionSlot);
s32 XenoActorEnableChannel(struct XenoActor *actor);

void actorTableStartChannelValue(s16 actorIndex, s16 actorSelector, f32 channelValue) {
    MovingActorSlot *actorSlot;
    f32 saved_value;
    s16 saved_selector;
    ActorModel *model;
    struct XenoActor *actor;

    saved_selector = actorSelector;
    actorSlot = &gMovingActorSlots.slots[actorIndex];
    saved_value = channelValue;
    /* The model is the actor's XenoActor (main/xenoActor.h); ActorModel names the one float OV04 writes. */
    model = actorSlot->model;
    actor = (struct XenoActor *) model;
    XenoActorSetChannelValue(actor, 5.0f);
    XenoActorEnableChannel(actor);
    XenoActorCheckMode(actor, saved_selector);
    model->stateValue = saved_value;
}

void XenoActorSetChannelValueB(struct XenoActor *actor, float channelValue);
void XenoActorEnableChannelB(struct XenoActor *actor);
void XenoActorSetSelector(struct XenoActor *actor, int actorSelector);

void actorTableStartChannelSelector(s16 actorIndex, s16 actorSelector) {
    MovingActorSlot *actorSlot;
    ActorModel *model;
    struct XenoActor *actor;

    actorSlot = gMovingActorSlots.slots + actorIndex;
    /* The model is the actor's XenoActor (main/xenoActor.h); ActorModel names the one float OV04 writes. */
    model = actorSlot->model;
    actor = (struct XenoActor *) model;
    XenoActorSetChannelValueB(actor, 5.0f);
    XenoActorEnableChannelB(actor);
    XenoActorSetSelector(actor, actorSelector);
}

void actorTableResetChannel(s16 actorIndex) {
    MovingActorSlot *actorSlot;
    ActorModel *model;
    struct XenoActor *actor;

    actorSlot = &gMovingActorSlots.slots[actorIndex];
    /* The model is the actor's XenoActor (main/xenoActor.h); ActorModel names the one float OV04 writes. */
    model = actorSlot->model;
    actor = (struct XenoActor *) model;
    XenoActorCheckMode(actor, 0);
    XenoActorSetChannelValue(actor, 4.0f);
    model->stateValue = 1.0f;
}

/* Resets all 277 transforms: hidden, at the origin, unrotated, unit scale, at rest, opaque, unit matrix. */
void transformPoolInit(void)
{
    s32 i;
    TransformSlot *transform;

    for (i = 0; i < TRANSFORM_POOL_COUNT; i++) {
        transform = &gTransformPool->slots[i];
        transform->kind = -1;
        transform->flags = 0;
        transform->lifetime = -1;
        transform->phase = 0;
        transform->position.vector.x = transform->position.vector.y = transform->position.vector.z = 0.0f;
        transform->position.vector.w = 1.0f;
        transform->rotation.vector.x = transform->rotation.vector.y = transform->rotation.vector.z = 0.0f;
        transform->rotation.vector.w = 1.0f;
        transform->scale.vector.x = transform->scale.vector.y = transform->scale.vector.z = 1.0f;
        transform->scale.vector.w = 1.0f;
        transform->velocity.x = transform->velocity.y = transform->velocity.z = 0.0f;
        transform->velocity.w = 1.0f;
        transform->opacity = 1.0f;
        xglMatrixStackUnit();
        xglMatrixStackSave(transform->matrix);
    }
}

void transformSlotSetup(s16 slot, s16 kind, const Vector4 *position, f32 scale)
{
    TransformSlot *transform = &gTransformPool->slots[slot];

    transform->kind = kind;
    transform->flags = 0;
    if (position != 0) {
        transform->position.vector = *position;
    }
    transform->rotation.vector.x = transform->rotation.vector.y = transform->rotation.vector.z = 0.0f;
    transform->rotation.vector.w = 1.0f;
    transform->scale.vector.x = transform->scale.vector.y = transform->scale.vector.z = scale;
    transform->scale.vector.w = 1.0f;
    transform->velocity.x = transform->velocity.y = transform->velocity.z = 0.0f;
    transform->velocity.w = 1.0f;
    transform->phase = Get_Rnd(0, 59);
    xglMatrixStackUnit();
    xglMatrixStackSave(transform->matrix);
}

void transformParticleSpawn(s16 kind, Vector4 *position, f32 x, f32 y, f32 z, f32 scale)
{
    s32 i;
    TransformSlot *transform;

    for (i = PARTICLE_FIRST_SLOT; i < TRANSFORM_POOL_COUNT; i++) {
        if ((&gTransformPool->slots[i])->kind == -1) {
            break;
        }
    }
    if (i == TRANSFORM_POOL_COUNT) {
        return;
    }
    transform = &gTransformPool->slots[i];
    transform->kind = kind;
    transform->flags = 10;
    if (position != 0) {
        transform->position.vector = *position;
    }
    transform->rotation.vector.x = transform->rotation.vector.y = transform->rotation.vector.z = 0.0f;
    transform->rotation.vector.w = 1.0f;
    transform->scale.vector.x = transform->scale.vector.y = transform->scale.vector.z = scale;
    transform->scale.vector.w = 1.0f;
    transform->velocity.x = x;
    transform->velocity.y = y;
    transform->velocity.z = z;
    transform->velocity.w = 1.0f;
    transform->lifetime = 30;
    xglMatrixStackUnit();
    xglMatrixStackSave(transform->matrix);
}

INCLUDE_ASM("asm/nonmatchings/ov04/tu007", func_00A97EB8);
