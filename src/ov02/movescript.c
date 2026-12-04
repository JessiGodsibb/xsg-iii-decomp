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
/* Strings of the category and motion tables (.data below) and of the asm functions. */
static const char gMoveScriptPosNameHighest[8] = "HIGHEST";
static const char gMoveScriptPosNameAir[8] = "AIR";
static const char gMoveScriptPosNameGround[8] = "GROUND";
static const char gMoveScriptDirNameUp[8] = "DIR_UP";
static const char gMoveScriptDirNameDownParallel[24] = "DIR_DOWNDIR_PARALLEL";
static const char gMoveScriptCateNameSpecial1[16] = "CATE_SPECIAL1";
static const char gMoveScriptCateNameSpecial0[16] = "CATE_SPECIAL0";
static const char gMoveScriptCateNameShotEscape[24] = "CATE_SHOT_ESCAPE";
static const char gMoveScriptCateNameBlowEscape[24] = "CATE_BLOW_ESCAPE";
static const char gMoveScriptCateNameNearShot[16] = "CATE_NEAR_SHOT";
static const char gMoveScriptCateNameShotDown[16] = "CATE_SHOT_DOWN";
static const char gMoveScriptCateNameShotUp[16] = "CATE_SHOT_UP";
static const char gMoveScriptCateNameShotParallel[24] = "CATE_SHOT_PARALLEL";
static const char gMoveScriptCateNameBlowDown[16] = "CATE_BLOW_DOWN";
static const char gMoveScriptCateNameBlowUp[16] = "CATE_BLOW_UP";
static const char gMoveScriptCateNameBlowParallel[24] = "CATE_BLOW_PARALLEL";
static const char gMoveScriptMotionNameAttackEnd[16] = "ATTACKEND";
static const char gMoveScriptMotionNameDown[8] = "DOWN";
static const char gMoveScriptMotionNameUp[8] = "UP";
static const char gMoveScriptMotionNameLeft[8] = "LEFT";
static const char gMoveScriptMotionNameRight[8] = "RIGHT";
static const char gMoveScriptMotionNameBack[8] = "BACK";
static const char gMoveScriptMotionNameFront[8] = "FRONT";
static const char gMoveScriptMotionNameStand[8] = "STAND";
const char gMoveScriptParamAssert[40] = "pParam->pPos && pParam->pTargetPos";
const char gMoveScriptSourceFile[24] = "movescript.euc.c";
/* JP: カテゴリーが無効です cate:%d
 * EN: Invalid category (cate:%d) */
const char gMoveScriptBadCateMessage[32] = "\245\253\245\306\245\264\245\352\241\274\244\254\314\265\270\372\244\307\244\271 cate:%d";
const char gMoveScriptPHeaderAssert[8] = "pHeader";
/* JP: MVSの検索に失敗 category %d
 * EN: Failed to find the MVS script for category %d */
const char gMoveScriptNotFoundMessage[32] = "MVS\244\316\270\241\272\367\244\313\274\272\307\324 category %d";
const char gMoveScriptDumpPosDirFormat[24] = "%s  pos %s  dir %s";
const char gMoveScriptDumpIndexFormat[24] = "%d  index %d  num %d";
const char gMoveScriptDumpAtkFormat[16] = "atk %g,%g,%g,%g";
const char gMoveScriptDumpDefFormat[16] = "def %g,%g,%g,%g";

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


/* True when the script is enabled, its attack has not ended yet and its attack end frame has been reached. */
s32 moveScriptIsAttackEndDue(MoveScriptPlayer *pPl) {
    if (pPl == 0) {
        assertFailed("pPl", gMoveScriptSourceFile, 0xE7);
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

const char gMoveScriptResultIndexAssert0[64] = "0 <= pResult->anIndex[0] && pResult->anIndex[0] < nKeyNum";
const char gMoveScriptResultIndexAssert1[64] = "0 <= pResult->anIndex[1] && pResult->anIndex[1] < nKeyNum";
const char gMoveScriptResultIndexAssert2[64] = "0 <= pResult->anIndex[2] && pResult->anIndex[2] < nKeyNum";
const char gMoveScriptResultIndexAssert3[64] = "0 <= pResult->anIndex[3] && pResult->anIndex[3] < nKeyNum";
const char gMoveScriptPmvsAssert[16] = "pPl->pMVS";
INCLUDE_ASM("asm/nonmatchings/ov02/movescript", func_00A9ED00);

INCLUDE_ASM("asm/nonmatchings/ov02/movescript", func_00A9EF60);

INCLUDE_ASM("asm/nonmatchings/ov02/movescript", func_00A9F190);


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

const s32 gMoveScriptMotionIndexTable[8] = { 0, 0, 1, 2, 3, 4, 5, 6 };
INCLUDE_ASM("asm/nonmatchings/ov02/movescript", func_00A9F4F0);

void moveScriptSetMotion(MoveScriptPlayer *pPl, s32 motion) {
    pPl->motion = motion;
}


void moveScriptAdvance(MoveScriptPlayer *pPl, f32 frames) {
    if (moveScriptIsEnable(pPl) != 0) {
        pPl->currentFrame += frames;
        if (pPl->pMVS->nTotalFrame == 0) {
            assertFailed("pPl->pMVS->nTotalFrame", gMoveScriptSourceFile, 0x22C);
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
        assertFailed("MVSIsEnable(pPl)", gMoveScriptSourceFile, 0x23D);
    }
    if (pPl->pMVS->nTotalFrame <= pPl->currentFrame) {
        return 1;
    }
    return 0;
}

extern const char *gMoveScriptMotionNames[];    /* s_aszMotionName in the assert text, MVS_MOTION_COUNT names */

const char *moveScriptMotionNameGet(unsigned int motion) {
    if (motion >= MVS_MOTION_COUNT) {
        assertFailed("eMotion < (int)NUM_OF(s_aszMotionName)", gMoveScriptSourceFile, 0x247);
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

const char gMoveScriptGroundDownAssert[64] = "!(ePosMode == GROUND && eDirMode == MVS_DIFFHEIGHT_DOWN)";
const char gMoveScriptHighestUpAssert[56] = "!(ePosMode == HIGHEST && eDirMode == MVS_DIFFHEIGHT_UP)";
const char gMoveScriptMVSNumAssert[16] = "0 < nMVSNum";
/* JP: %d このカテゴリーにはスクリプトが存在しません
 * EN: %d: no script exists for this category */
const char gMoveScriptNoScriptFormat[48] = "%d \244\263\244\316\245\253\245\306\245\264\245\352\241\274\244\313\244\317\245\271\245\257\245\352\245\327\245\310\244\254\302\270\272\337\244\267\244\336\244\273\244\363";
const char gMoveScriptFirstSelectFormat[40] = "[MVS] first select cate:%d %d/%d";
const char gMoveScriptLastSelectFormat[32] = "[MVS] last select cate:%d %d/%d";
const char gMoveScriptSecondOverFormat[32] = "[MVS] second over cate:%d %d/%d";
const char gMoveScriptRandomSelectFormat[40] = "[MVS] random cate:%d %d/%d";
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

const s32 gMoveScriptCategoryList[32] = { 0, 3, 7, 8, 0, 6, 7, 8, 1, 4, 7, 8, 1, 6, 7, 8, 2, 5, 7, 8, 2, 6, 7, 8, -1, -1, -1, -1, -1, -1, -1, -1 };

s32 moveScriptCategoryGet(unsigned int bit) {
    if (bit >= MVS_CATEGORY_BIT_COUNT) {
        assertFailed("nBit < (int)NUM_OF(s_aCateList)", gMoveScriptSourceFile, 0x337);
    }
    return gMoveScriptCategoryList[bit];
}

const char *gMoveScriptPosDirNames[5] = { gMoveScriptPosNameGround, gMoveScriptPosNameAir, gMoveScriptPosNameHighest, 0, gMoveScriptDirNameDownParallel };
const char *gMoveScriptDirUpNamePtr = gMoveScriptDirNameUp;
const char *gMoveScriptCateNames[12] = {
    gMoveScriptCateNameBlowParallel, gMoveScriptCateNameBlowUp, gMoveScriptCateNameBlowDown, gMoveScriptCateNameShotParallel, gMoveScriptCateNameShotUp, gMoveScriptCateNameShotDown, gMoveScriptCateNameNearShot, gMoveScriptCateNameBlowEscape,
    gMoveScriptCateNameShotEscape, gMoveScriptCateNameSpecial0, gMoveScriptCateNameSpecial1, 0,
};
const char *gMoveScriptMotionNames[8] = {
    gMoveScriptMotionNameStand, gMoveScriptMotionNameFront, gMoveScriptMotionNameBack, gMoveScriptMotionNameRight, gMoveScriptMotionNameLeft, gMoveScriptMotionNameUp, gMoveScriptMotionNameDown, gMoveScriptMotionNameAttackEnd,
};
