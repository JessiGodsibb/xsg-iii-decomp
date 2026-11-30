#ifndef INCLUDE_OV04_EDGE_BUFFER_H
#define INCLUDE_OV04_EDGE_BUFFER_H

#include "main/tu141.h"
#include "main/xenoActor.h"

/* Integer stores used by the initializer to clear float components. */
typedef struct EdgeVectorBits {
    int x;
    int y;
    int z;
    int w;
} EdgeVectorBits;

/* Three consecutive 0x180-byte records at 0x00AAD0F0, 0x00AAD270 and 0x00AAD3F0.
   tu004 passes the first to nmlModelSetStoredFlag as an XglLightSet. The third
   stores segment starts in vectors 0..2 and ends in 7..9, over light.colors.
   actorTableUpdate copies the third record into each moving actor's model as its light set (actorLight). */
typedef union EdgeVertexBuffer {
    XglLightSet light;
    XenoLight actorLight;          /* the third record: the light set copied into each moving actor's model */
    Vector4 vertices[24];
    /* SDK vectors: traversal includes viewDirection after directions[0..5]. */
    XglFVector lightVectors[24];
    /* Named integer view preserves the initializer's word stores. */
    struct {
        EdgeVectorBits directions[6];      /* 0x000 */
        EdgeVectorBits viewDirection;      /* 0x060 */
        u8 unmodeled_070[0x80];
        EdgeVectorBits shadows[3];         /* 0x0F0 */
        EdgeVectorBits pointPositions[3];  /* 0x120 */
        EdgeVectorBits pointColors[3];     /* 0x150 */
    } clearBits;
} EdgeVertexBuffer;

/* D_00AAD270 labels the second entry of this adjacent current/target pair. */
extern EdgeVertexBuffer D_00AAD0F0[2];
extern EdgeVertexBuffer D_00AAD270;
extern EdgeVertexBuffer gEdgeVertexBuffers;

#endif
