#include "common.h"
#include "shared.h"

/* Upper part of the XenoActorUnpack text [0x28D2C8,0x28D350); its jump table is its own .rodata run
 * (0x53FCA0), so it is a separate object. */

typedef struct ActShadowMatrixSet ActShadowMatrixSet;

/* The XenoActor fields the shadow dispatcher reads (the full view is in XenoActorUnpack.c). */
typedef struct ActShadowActor {
    u8 unmodeled_000[0x9c];
    s16 shadow_type;
    u8 unmodeled_09e[0x650 - 0x9e];
    ActShadowMatrixSet *shadow_matrices;
} ActShadowActor;

void DrawCircleShadow(ActShadowActor *actor);
void DrawZeldaShadow(ActShadowActor *actor);
void DrawDropCircle(ActShadowActor *actor);
void DrawDropShadow(ActShadowActor *actor);

/* Draws the actor's shadow by its shadow type; types 0-3, 8 and 9 have none. */
void actorDrawShadowByType(ActShadowActor *actor) {
    if (actor->shadow_matrices == 0) {
        return;
    }
    switch (actor->shadow_type) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 8:
    case 9:
        break;
    case 4:
    default:
        DrawCircleShadow(actor);
        break;
    case 5:
        DrawZeldaShadow(actor);
        break;
    case 6:
        DrawDropCircle(actor);
        break;
    case 7:
        DrawDropShadow(actor);
        break;
    }
}

void tiCameraSolverDummy(void) {
}
