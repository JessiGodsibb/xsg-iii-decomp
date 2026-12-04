/*
 * Original TU 67 of the battle overlay: 0x00a9e738..0x00a9ff28 (23 functions)
 */
#include "common.h"
#include "quadword.h"
#include "vu0_macro.h"
#include "shared.h"
#include "main/xgl_camera.h"
#include "main/xgl_matrix_stack.h"
#include "ov02/movescript.h"
#include "main/assert_fail.h"
#include "main/runtime.h"

typedef signed char s8;
typedef int s32;
typedef float f32;
typedef unsigned char u8;
typedef unsigned short u16;

s32 sbBaseBlockIdGet(void);
extern const char gMoveScriptSourceFile[];
extern const char gMoveScriptEnableAssert[];

/* Clears the player, then loads the four vectors from +0xB0 on from gDefaultSpringOffset. */
void moveScriptPlayerReset(MoveScriptPlayer *pPl) {
    memset(pPl, 0, sizeof(MoveScriptPlayer));
    pPl->enabled = 0;
    pPl->pMVS = 0;
    QuadwordCopy(&pPl->vectors[0], &gDefaultSpringOffset);
    QuadwordCopy(&pPl->vectors[1], &gDefaultSpringOffset);
    QuadwordCopy(&pPl->vectors[2], &gDefaultSpringOffset);
    QuadwordCopy(&pPl->vectors[3], &gDefaultSpringOffset);
}

void moveScriptParamInit(MoveScriptParam *pParam, s32 category, s32 selectFlags, const Vector4 *pPos,
                         const Vector4 *pTargetPos, f32 distance) {
    s32 baseBlockId;

    memset(pParam, 0, sizeof(MoveScriptParam));
    baseBlockId = sbBaseBlockIdGet();
    pParam->distance = distance;
    pParam->selectFlags = selectFlags;
    pParam->category = category;
    pParam->pPos = pPos;
    pParam->pTargetPos = pTargetPos;
    pParam->baseBlockId = baseBlockId;
}

INCLUDE_ASM("asm/nonmatchings/ov02/movescript", moveScriptStart);

extern const char gMoveScriptPlayerAssert[];

/* True when the script is enabled, its attack has not ended yet and its attack end frame has been reached. */
s32 moveScriptIsAttackEndDue(MoveScriptPlayer *pPl) {
    if (pPl == 0) {
        assertFailed(gMoveScriptPlayerAssert, gMoveScriptSourceFile, 0xE7);
    }
    if (moveScriptIsEnable(pPl) != 0) {
        if (moveScriptIsAttackEnded(pPl) != 0) {
            return 0;
        }
        if (pPl->pMVS->attackEndFrame != 0 && (f32) pPl->pMVS->attackEndFrame <= pPl->currentFrame) {
            return 1;
        }
    }
    return 0;
}

s32 moveScriptIsAttackEnded(MoveScriptPlayer *pPl) {
    return pPl->attackEnded;
}

void moveScriptEndAttack(MoveScriptPlayer *pPl) {
    pPl->attackEnded = 1;
    pPl->motion = MVS_MOTION_ATTACKEND;
}

void moveScriptUpdateVectors(MoveScriptPlayer *pPl, const Vector4 *position, const Vector4 *rotation,
                             const Vector4 *targetPosition) {
    QuadwordCopy(&pPl->vectors[3], &pPl->vectors[0]);
    xglVectorMulMat(&pPl->vectors[0], pPl->inverseMatrix, position);
    xglVectorMulMat(&pPl->vectors[1], pPl->inverseMatrix, targetPosition);
    Vu0SubVectorXYZ(&pPl->vectors[2], rotation, &pPl->lookRotation);
}

INCLUDE_ASM("asm/nonmatchings/ov02/movescript", func_00A9ED00);

INCLUDE_ASM("asm/nonmatchings/ov02/movescript", func_00A9EF60);

INCLUDE_ASM("asm/nonmatchings/ov02/movescript", func_00A9F190);

extern const char gMoveScriptPmvsAssert[]; /* the assert text of moveScriptMotionAtFrameGet */

/* The motion of the last motion key reached at the current frame (STAND before the first one). The keys are
 * (frame, motion) byte pairs. When mirrorSign is negative, the LEFT and UP motions are exchanged. */
/* A motion key is a (frame, motion) byte pair. */
#define MVS_MOTION_KEY_BYTES 2

s32 moveScriptMotionAtFrameGet(MoveScriptPlayer *pPl) {
    const u8 *motionKeyBytes;
    s32 motion = MVS_MOTION_STAND;
    s32 i;

    if (pPl->pMVS == 0) {
        assertFailed(gMoveScriptPmvsAssert, gMoveScriptSourceFile, 0x1C0);
    }
    motionKeyBytes = pPl->motionKeys + pPl->pMVS->motionKeyIndex * MVS_MOTION_KEY_BYTES;
    /* The motion is taken in the increment: with it at the end of the body (the plain form) the loop test is not
     * duplicated before the loop and 39 words differ. */
    for (i = 0; i < pPl->pMVS->motionKeyCount; motion = motionKeyBytes[i * MVS_MOTION_KEY_BYTES + 1], i++) {
        if (pPl->currentFrame < (f32) motionKeyBytes[i * MVS_MOTION_KEY_BYTES]) {
            break;
        }
    }
    if (pPl->mirrorSign < 0.0f) {
        if (motion == MVS_MOTION_UP) {
            motion = MVS_MOTION_LEFT;
        } else if (motion == MVS_MOTION_LEFT) {
            motion = MVS_MOTION_UP;
        }
    }
    return motion;
}

INCLUDE_ASM("asm/nonmatchings/ov02/movescript", func_00A9F4F0);

void moveScriptSetMotion(MoveScriptPlayer *pPl, s32 motion) {
    pPl->motion = motion;
}

extern const char gMoveScriptTotalFrameAssert[];

void moveScriptAdvance(MoveScriptPlayer *pPl, f32 frames) {
    if (moveScriptIsEnable(pPl) != 0) {
        pPl->currentFrame += frames;
        if (pPl->pMVS->nTotalFrame == 0) {
            assertFailed(gMoveScriptTotalFrameAssert, gMoveScriptSourceFile, 0x22C);
        }
        if ((f32) pPl->pMVS->nTotalFrame < pPl->currentFrame) {
            pPl->currentFrame = (f32) pPl->pMVS->nTotalFrame;
        }
    }
}

s32 moveScriptIsEnable(MoveScriptPlayer *pPl) {
    return pPl->enabled;
}

s32 moveScriptIsFinished(MoveScriptPlayer *pPl) {
    if (moveScriptIsEnable(pPl) == 0) {
        assertFailed(gMoveScriptEnableAssert, gMoveScriptSourceFile, 0x23D);
    }
    if (pPl->pMVS->nTotalFrame <= pPl->currentFrame) {
        return 1;
    }
    return 0;
}

extern const char *gMoveScriptMotionNames[];    /* s_aszMotionName in the assert text, MVS_MOTION_COUNT names */
extern const char gMoveScriptMotionNameAssert[];

const char *moveScriptMotionNameGet(unsigned int motion) {
    if (motion >= MVS_MOTION_COUNT) {
        assertFailed(gMoveScriptMotionNameAssert, gMoveScriptSourceFile, 0x247);
    }
    return gMoveScriptMotionNames[motion];
}

/* The height range moveScriptClampHeight keeps a position in. */
#define MVS_HEIGHT_MAX 45.0f

s32 moveScriptClampHeight(Vector4 *position) {
    f32 height;

    height = position->y;
    if (height > MVS_HEIGHT_MAX) {
        position->y = MVS_HEIGHT_MAX;
        return 1;
    }
    if (height < 0.0f) {
        position->y = 0.0f;
        return -1;
    }
    return 0;
}

/* The y of the script's last position key; keys are four bytes (frame, x, y, z). */
#define MVS_POSITION_KEY_BYTES 4

f32 moveScriptLastKeyHeight(s8 *positionKeys, const MoveScript *pMVS) {
    return (positionKeys + (pMVS->positionKeyIndex + pMVS->positionKeyCount) * MVS_POSITION_KEY_BYTES)[-2];
}

INCLUDE_ASM("asm/nonmatchings/ov02/movescript", func_00A9F8B8);

INCLUDE_ASM("asm/nonmatchings/ov02/movescript", func_00A9FC88);

/* Height differences within this either way count as none. */
#define MVS_DIFFHEIGHT_LIMIT 3.0f

s32 moveScriptDiffHeightGet(f32 difference) {
    if (difference < -MVS_DIFFHEIGHT_LIMIT) {
        return MVS_DIFFHEIGHT_DOWN;
    }
    if (difference > MVS_DIFFHEIGHT_LIMIT) {
        return MVS_DIFFHEIGHT_UP;
    }
    return MVS_DIFFHEIGHT_NONE;
}

#define MVS_CATEGORY_BIT_COUNT 0x20

extern s32 gMoveScriptCategoryList[];   /* s_aCateList in the assert text: one category per flag bit */
extern const char gMoveScriptCategoryBitAssert[];

s32 moveScriptCategoryGet(unsigned int bit) {
    if (bit >= MVS_CATEGORY_BIT_COUNT) {
        assertFailed(gMoveScriptCategoryBitAssert, gMoveScriptSourceFile, 0x337);
    }
    return gMoveScriptCategoryList[bit];
}
