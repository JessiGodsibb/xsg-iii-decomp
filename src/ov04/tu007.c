/*
 * OV04 original TU 7: 0x00a974e0..0x00a98450 (8 functions)
 */
#include "common.h"
#include "ov04/tu007.h"
#include "ov04/board.h"
#include "ov04/get_019.h"
#include "ov04/libc.h"
#include "ov04/tu020.h"
#include "ov04/tu015.h"

extern char D_00AA4A88[];
extern char D_00AA4AB8[];
extern char D_00AA4AE0[];
extern char D_00AA4B08[];
extern char gBoardStatusText[];
extern char gBoardCursorText[];
extern unsigned char D_00AA4EE8[];
extern unsigned char D_00AA4FE8[];
extern s16 D_00AA50E8[];
extern s16 D_00AA5108[];
extern s16 gBoardStatusDigitOffsets[];
extern s16 gBoardCursorDigitOffsets[];

void textTemplatesInit(void)
{
    char *timeText = (char *) (D_00ABCEA0 + D_00ABCE90[0x376]);
    char *scoreText = (char *) (D_00ABCEA0 + D_00ABCE90[0x377]);
    char *statusText = (char *) (D_00ABCEA0 + D_00ABCE90[0x378]);
    char *cursorText = (char *) (D_00ABCEA0 + D_00ABCE90[0x379]);
    s16 i = 0;

    D_00AA4EE8[0] = 0;
    func_0030E3D0((char *) D_00AA4EE8, D_00AA4A88);
    func_0030E3D0((char *) D_00AA4EE8, timeText);
    func_0030E3D0((char *) D_00AA4EE8, D_00AA4AB8);
    D_00AA4FE8[0] = 0;
    func_0030E3D0((char *) D_00AA4FE8, D_00AA4A88);
    func_0030E3D0((char *) D_00AA4FE8, scoreText);
    func_0030E3D0((char *) D_00AA4FE8, D_00AA4AB8);
    gBoardStatusText[0] = 0;
    func_0030E3D0(gBoardStatusText, D_00AA4AE0);
    func_0030E3D0(gBoardStatusText, statusText);
    func_0030E3D0(gBoardStatusText, D_00AA4B08);
    gBoardCursorText[0] = 0;
    func_0030E3D0(gBoardCursorText, D_00AA4AE0);
    func_0030E3D0(gBoardCursorText, cursorText);
    func_0030E3D0(gBoardCursorText, D_00AA4B08);
    D_00AA50E8[0] = textFind((signed char *) timeText, (signed char *) "h1");
    D_00AA50E8[1] = textFind((signed char *) timeText, (signed char *) "m1");
    D_00AA50E8[2] = textFind((signed char *) timeText, (signed char *) "s1");
    D_00AA50E8[3] = textFind((signed char *) timeText, (signed char *) "h2");
    D_00AA50E8[4] = textFind((signed char *) timeText, (signed char *) "m2");
    D_00AA50E8[5] = textFind((signed char *) timeText, (signed char *) "s2");
    D_00AA50E8[6] = textFind((signed char *) timeText, (signed char *) "h3");
    D_00AA50E8[7] = textFind((signed char *) timeText, (signed char *) "m3");
    D_00AA50E8[8] = textFind((signed char *) timeText, (signed char *) "s3");
    D_00AA50E8[9] = textFind((signed char *) timeText, (signed char *) "h4");
    D_00AA50E8[10] = textFind((signed char *) timeText, (signed char *) "m4");
    D_00AA50E8[11] = textFind((signed char *) timeText, (signed char *) "s4");
    D_00AA50E8[12] = textFind((signed char *) timeText, (signed char *) "h5");
    D_00AA50E8[13] = textFind((signed char *) timeText, (signed char *) "m5");
    D_00AA50E8[14] = textFind((signed char *) timeText, (signed char *) "s5");
    for (i = 0; i < 15; i++) {
        D_00AA50E8[i] += strlen(D_00AA4A88);
    }
    D_00AA5108[0] = textFind((signed char *) scoreText, (signed char *) "num1");
    D_00AA5108[1] = textFind((signed char *) scoreText, (signed char *) "num2");
    D_00AA5108[2] = textFind((signed char *) scoreText, (signed char *) "num3");
    D_00AA5108[3] = textFind((signed char *) scoreText, (signed char *) "num4");
    D_00AA5108[4] = textFind((signed char *) scoreText, (signed char *) "num5");
    for (i = 0; i < 5; i++) {
        D_00AA5108[i] += strlen(D_00AA4A88);
    }
    gBoardStatusDigitOffsets[0] = textFind((signed char *) statusText, (signed char *) "#l");
    gBoardStatusDigitOffsets[1] = textFind((signed char *) statusText, (signed char *) "#n");
    gBoardStatusDigitOffsets[2] = textFind((signed char *) statusText, (signed char *) "#bl");
    gBoardStatusDigitOffsets[3] = textFind((signed char *) statusText, (signed char *) "#g");
    gBoardStatusDigitOffsets[4] = textFind((signed char *) statusText, (signed char *) "$");
    gBoardStatusDigitOffsets[5] = textFind((signed char *) statusText, (signed char *) "#m");
    for (i = 0; i < 6; i++) {
        gBoardStatusDigitOffsets[i] += strlen(D_00AA4AE0);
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
    gBoardCursorDigitOffsets[0] = textFind((signed char *) cursorText, (signed char *) "xx");
    gBoardCursorDigitOffsets[1] = textFind((signed char *) cursorText, (signed char *) "yy");
    gBoardCursorDigitOffsets[2] = textFind((signed char *) cursorText, (signed char *) "zz");
    for (i = 0; i < 3; i++) {
        gBoardCursorDigitOffsets[i] += strlen(D_00AA4AE0);
    }
    gBoardCursorText[gBoardCursorDigitOffsets[0]] =
        gBoardCursorText[gBoardCursorDigitOffsets[0] + 1] =
        gBoardCursorText[gBoardCursorDigitOffsets[1]] =
        gBoardCursorText[gBoardCursorDigitOffsets[1] + 1] =
        gBoardCursorText[gBoardCursorDigitOffsets[2]] =
        gBoardCursorText[gBoardCursorDigitOffsets[2] + 1] = '0';
}

typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
struct XenoActor;

s32 XenoActorCheckMode();
s32 XenoActorEnableChannel();
s32 XenoActorSetChannelValue(struct XenoActor *, f32);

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

void actorTableStartChannelSelector(short actorIndex, short actorSelector) {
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

void xglMatrixStackUnit(void);
void xglMatrixStackSave(Matrix4 matrix);

/* Resets all 277 transforms: hidden, at the origin, unrotated, unit scale, at rest, opaque, unit matrix. */
void transformPoolInit(void)
{
    s32 i;
    TransformSlot *transform;

    for (i = 0; i < 277; i++) {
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

    for (i = 245; i < 277; i++) {
        if ((&gTransformPool->slots[i])->kind == -1) {
            break;
        }
    }
    if (i == 277) {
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
