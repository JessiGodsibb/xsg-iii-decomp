#include "common.h"
#include "shared.h"
#include "quadword.h"
#include "main/TiDynamicsColl.h"
#include "main/TiMRPackage.h"
#include "main/tu141.h"
#include "main/tu352.h"
#include "main/xenoActor.h"
#include "main/xgl_2.h"
#include "main/tu045.h"
#include "main/undulate.h"
#include "main/TiMotionSolver.h"
#include "vu0_macro.h"
/* Row-major 4x4 float matrix. */
struct TiDrawJointState;
extern void tiDrawJointDrawLists(struct TiDrawJointState *state, float (*pGlobalMat)[4][4], float (*current)[4][4]);
XglCamera *xglStudioSelectGetActiveCamera(int index);
float xglPointLength(Vector4 *a, Vector4 *b);
extern float XenoActorFadeDistanceScale;
void tiMRPackageInit(TiMRPackage *pMRPackage);
void tiMRPackageSetAnimData(TiMRPackage *pMRPackage, TiOffsetEntry *entry);
void xglLightSetDefault(XglLightSet *lightSet);
struct RgHeap;
struct RgHeap *InstanceOfRgHeapById(unsigned int heapId);
void InitRgHeap(struct RgHeap *pHeap, void *pMemory, int size);
void RgHeapFree(void *pPtr, const char *pSourceFile, int line);
void assertFailed(const char *message, const char *file, int line);
void UnduParamInit(MapCollisionObject *object);
struct XenoActor;

/* Indices of XenoActor.rsrc: the model pack (.pxy, xenoActor.c reads it as PxyModelHeader *), the texture (.txy), the
 * hierarchy (.xhr, XenoActorAllocMatrices builds the matrices from it), the motion tables (.xap: slot n is
 * XAct_Rsrc_XAP + n, slots 0..5 = indices 4..9) and a few entries xenoActor.c reads as pointers. The names of the
 * first seven are those of the original's asserts; no assert names the rest. */
enum XActRsrc {
    XAct_Rsrc_MDL,
    XAct_Rsrc_TEX,
    XAct_Rsrc_XHR,
    XAct_Rsrc_3,                            /* entry passed to tiMRPackageSetAnimData */
    XAct_Rsrc_XAP,                          /* OffsetTable * of slot 0 */
    XAct_Rsrc_5,
    XAct_Rsrc_XAP_Ext2,
    XAct_Rsrc_7,
    XAct_Rsrc_SlotEntry,                    /* slot 4, read as an int entry (the motion set's second entry) */
    XAct_Rsrc_SlotTableB,                   /* slot 5, read as another table */
    XAct_Rsrc_PAM,                          /* non-zero when a PAM pose is active */
    XAct_Rsrc_EntryTableC,                  /* tiMRPackage range entry C */
    XAct_Rsrc_Count
};

void XenoActorInit(struct XenoActor *actor);
void XenoActorInitHeap(void *memory, int size);
int XenoActorGetPoolCount(void);
void XenoActorClearHoldFlag(void);
void XenoActorRelease(XenoActor *actor);
void XenoActorReleaseAll(void);
void XenoActorSetHoldFlag(void);

/* Package B of an actor (shadowB, +0x560) as the TiMRPackage of main/TiMRPackage.h. Its state A (+0x570, stateFlags) and
 * state B (+0x5C0) are the TiMRState blocks at +0x10 and +0x60 of the package. */
#define XenoActorPackageB(a) ((TiMRPackage *)&(a)->shadowB)
#define XenoActorStateA(a) (&XenoActorPackageB(a)->bodyAnimBlend)
#define XenoActorStateB(a) (&XenoActorPackageB(a)->faceAnimBlend)
/* Slot index halfword at +0x4C8 (unmodeled_4c8): stored by the attach calls, read by XenoActorPushMatrix. */
#define XenoActorSlotIndex(a) (*(short *)(a)->attachSlotIndex)
/* The model pack of an actor (rsrc slot XAct_Rsrc_MDL). */
#define XenoActorModelPack(a) ((PxyModelHeader *)(a)->rsrc[XAct_Rsrc_MDL])
/* The offset table of rsrc slot `slot` (slots 4 and up hold the motion tables). */
#define XenoActorSlotTable(a, slot) (((OffsetTable **)&(a)->rsrc[4])[slot])
/* The local matrix at +0xB0 as an XenoMatrix. */
#define XenoActorLocalMatrix(a) ((XenoMatrix *)&(a)->localMatrix)
/* The focus vector at +0x590 (colorIndex block) read as a Vector4. */
#define XenoActorFocusVector(a) ((Vector4 *)(a)->colorIndex)
/* The "pxy" tag of a model pack (PxyModelHeader.magic), read as a little-endian 24-bit word. */
#define XENO_PXY_TAG 0x797870

extern int XenoActorPoolCount;
extern XenoActor **XenoActorActiveTable;
extern const char D_0053F9A8[];
extern const char D_0053F910[];
extern unsigned char xenoActorAssertExpr[];
extern int XenoActorHoldFlag;
extern int xenoActorHrcItemLabel[];
extern unsigned char xenoActorAssertExpr[8];
void *memset(void *dst, int value, unsigned int size);
void XenoActorInit(XenoActor *actor);

/* Scaffold .rodata strings of this TU; the names the asserts pass to assertFailed and the strings of the asm functions. */
const char D_0053F910[16] = "xenoActor.euc.c";

const char D_0053F920[24] = "pAct->pDynamics != NIL";

const char D_0053F938[24] = "pAct->pLocalMat != NIL";

const char D_0053F950[24] = "pAct->pGlobalMat != NIL";

const char D_0053F968[24] = "pAct->pBlendMat != NIL";

const char D_0053F980[40] = "pAct->motionPack.pPartsInfo==NULL";

const char D_0053F9A8[8] = "pAct";

const char D_0053F9B0[40] = "*** Cluster is not \"CLST\" %c%c%c%c\n";

const char D_0053F9D8[24] = "bRelease";

const char D_0053FA10[32] = "pAct->motionPack.pHrcData";

const char D_0053FA30[32] = "pAct->motionPack.pGlobalMat";

const char D_0053FA50[80] = "pAct->motionPack.pHrcData->numTransform - 1 >= pPxyHead->nJointMatrix";

void *RgHeapAllocById(unsigned int heapId, unsigned int size, const char *pSourceFile, int line);

/* Allocates index * 0x40 bytes (one 4x4 float matrix per index) from RG heap 5, the actor matrix heap of XenoActorInitHeap. */
void *func_0028D350(int index) {
    return RgHeapAllocById(5, index << 6, D_0053F910, 35);
}

/* Frees a matrix block from func_0028D350 when it is not null. */
void func_0028D378(void *pPtr) {
    if (pPtr != 0) {
        RgHeapFree(pPtr, D_0053F910, 43);
    }
}

extern XenoActor *XenoActorPool;

/* Returns the pool record at index, or null when the index is outside the live pool. */
XenoActor *func_0028D3B0(int index) {
    if (index < 0 || index >= XenoActorPoolCount) {
        return 0;
    }
    return &XenoActorPool[index];
}

/* Pool record stride: 0x6D0 bytes. */
/* Header of resource slot 0: only the offset of its extra block is read here. */
typedef struct XenoRsrcHeader {
    unsigned char unk_00[0xD0];
    int subPackOffset;
} XenoRsrcHeader;

#define XENO_ACTOR_POOL_STRIDE 0x6D0
/* Data-driven byte offset: the offset is read from a resource header at run time. */
#define BYTE_OFFSET(base, off) ((unsigned char *) (base) + (off))

extern unsigned char XenoActorHeapMemory[];
extern unsigned char XenoActorDefaultPool[];
void tiGlobalCollClearCounters(void);
void func_0028F2C8(float value);
void tiMRStateSetValue(TiMRState *motionState, float channelValue);
void tiMRPackageSetXstHeader(TiMRPackage *pMRPackage, int value);
/* Builds the actor transform on the matrix stack from its parent (or from itself), saves it in localMatrix and concatenates * the override matrix; a slot of 2 or more also multiplies by the parent's joint matrix and the pack's joint matrix. */
void XenoActorPushMatrix(XenoActor *actor);
void xglCurMatrixSet(void *matrix);
void xglCurApplyVector(Vector4 *in, Vector4 *out);
void xglCurSetTranslate(Vector4 *point);
void xglCurMatrixGet(void *matrix);
void tiDrawJointDrawAxes(void *matrix, float scale);
int strcmp(unsigned char *entry, const char *name);
void func_001975C8(void *block);
void tiWordClearBits(void *block, int mask);
void tiWordSetBits(void *block, int mask);

/* Sets the pool base and count, places the active table after the pool, initializes every record and clears the heap, the counters and the hold flag. */
unsigned char *XenoActorPoolInit(void *actorPoolMemory, int actorPoolCount) {
    void *actorPoolEnd;
    int i;
    XenoActor *pooledActor;
    XenoActor **activeSlot;

    actorPoolEnd = actorPoolMemory;
    XenoActorPoolCount = actorPoolCount;
    XenoActorPool = actorPoolEnd;
    actorPoolEnd += actorPoolCount * XENO_ACTOR_POOL_STRIDE;
    XenoActorActiveTable = actorPoolEnd;
    actorPoolEnd += actorPoolCount * 4;
    pooledActor = actorPoolMemory;
    for (i = 0; i < XenoActorPoolCount; i++) {
        XenoActorInit(pooledActor);
        pooledActor++;
    }
    if (XenoActorPoolCount > 0) {
        activeSlot = XenoActorActiveTable;
        i = XenoActorPoolCount;
        do {
            *activeSlot++ = 0;
        } while (--i);
    }
    XenoActorInitHeap(XenoActorHeapMemory, 0x40000);
    tiGlobalCollClearCounters();
    XenoActorClearHoldFlag();
    return actorPoolEnd;
}

/* Default pool init: clears the counters, sets the scale to 1.0 and initializes the pool at XenoActorDefaultPool with 128 records. */
unsigned char *XenoActorPoolInitDefault(void) {
    tiGlobalCollClearCounters();
    func_0028F2C8(1.0f);
    return XenoActorPoolInit(XenoActorDefaultPool, 128);
}

/* XenoActorInitHeap: initializes RG heap 5, the heap the actor matrices are allocated from, over the given memory block. */
void XenoActorInitHeap(void *memory, int heapSize) {
    InitRgHeap(InstanceOfRgHeapById(5), memory, heapSize);
}

/* Resets an actor record to its defaults: zeroes it, sets the unit scale, alpha and fade factors, the 0xFF block fills, the motion package, the light set and the collision block. */
void XenoActorInit(XenoActor *actor) {
    TiMRPackage *motionPackage = XenoActorPackageB(actor);

    if (actor == 0) {
        return;
    }
    memset(actor, 0, sizeof(XenoActor));
    actor->position.w = 1.0f;
    actor->unmodeled_0a0 = 0.2f;
    actor->vector60.w = 1.0f;
    actor->alpha = 1.0f;
    actor->unmodeled_098 = 1.0f;
    actor->scale.w = 1.0f;
    actor->scale.z = 1.0f;
    actor->scale.y = 1.0f;
    actor->scale.x = 1.0f;
    actor->unmodeled_0ac = 1.0f;
    actor->alphaScale = 1.0f;
    actor->unmodeled_13c = 1.0f;
    actor->sweepSpeed = 1.0f;
    actor->clipPlaneScale = 1.0f;
    actor->shadowValue3 = 1.0f;
    actor->unmodeled_12c = 1.0f;
    actor->unmodeled_124 = 0.5f;
    actor->unmodeled_128 = -1.0f;
    actor->unmodeled_09c = 0;
    actor->requestedMotionSlot = -1;
    XenoActorSlotIndex(actor) = -1;
    actor->unmodeled_0fc = 0;
    actor->shadowValue = 0;
    actor->sweepPhase = 0;
    actor->shadowCount = 0;
    actor->shadowPlaneA = 0;
    actor->shadowPlaneB = 0;
    actor->unmodeled_0f8 = 0;
    actor->unmodeled_130 = 0;
    actor->fadeRadius = 0;
    memset(&actor->sourceBlock, 255, 16);
    tiMRPackageInit(motionPackage);
    tiMRPackageSetAnimData(motionPackage, 0);
    tiMRPackageSetXstHeader(motionPackage, 0);
    memset(actor->geometryMask, 255, 32);
    memset(actor->partAlpha, 255, 256);
    actor->partFlags = 0;
    actor->partWeights = 0;
    func_001975C8(&actor->light);
    /* kept: XenoActor.collision is the byte block of the MapCollisionObject (xenoActor.h, +0x6A0); func_002A70E8 takes that object. */
    func_002A70E8((MapCollisionObject *) actor->collision);
    actor->unmodeled_004 = 0;
    actor->unmodeled_010 = 0.3f;
}

/* Claims the first pool record whose attr bit 0 is clear: resets it, marks it live, puts it in the first free active-table slot and returns it; null when the pool is full. */
XenoActor *func_0028D670(void) {
    unsigned int i;
    int slot;
    XenoActor *pool;
    XenoActor *actor = 0;

    for (i = 0; i < XenoActorPoolCount; i++) {
        if (XenoActorPool[i].attr & 1) {
            continue;
        }
        XenoActorInit(&XenoActorPool[i]);
        pool = XenoActorPool;
        /* kept: never true (actor is still 0 here); it splits the pool reload from the attr store (decides the emitted order). */
        if (actor != 0) {
            return actor;
        }
        pool[i].attr = 1;
        for (slot = 0; slot < XenoActorPoolCount; slot++) {
            if (XenoActorActiveTable[slot] == 0) {
                XenoActorActiveTable[slot] = &pool[i];
                break;
            }
        }
        XenoActorPool[i].resetFlags |= 0x200;
        return &XenoActorPool[i];
    }
    return 0;
}

void XenoActorSetMode(XenoActor *actor, int motionSlot);
void XenoActorSetSelector(XenoActor *actor, int selector);
void pxyUnscrambleHeader(void *header);

int XenoActorRebuildBuffers(XenoActor *actor) {
    XenoHrc *hrc;
    PxyModelHeader *hdr;
    PxyModelHeader *part;
    u8 *clamp;
    int xstHeader;
    void *animData;
    void *animTable;
    void *faceData;
    void *faceTable;
    void *entryTable;

    if (actor->pLocalMat != 0) {
        RgHeapFree(actor->pLocalMat, D_0053F910, 214);
        actor->pLocalMat = 0;
    }
    if (actor->pGlobalMat != 0) {
        RgHeapFree(actor->pGlobalMat, D_0053F910, 215);
        actor->pGlobalMat = 0;
    }
    if (actor->pBlendMat != 0) {
        RgHeapFree(actor->pBlendMat, D_0053F910, 216);
        actor->pBlendMat = 0;
    }
    if (actor->pDynamics != 0) {
        RgHeapFree(actor->pDynamics, D_0053F910, 217);
        actor->pDynamics = 0;
    }
    if (actor->pPartsInfo != 0) {
        RgHeapFree(actor->pPartsInfo, D_0053F910, 218);
        actor->pPartsInfo = 0;
    }

    hrc = (XenoHrc *) actor->rsrc[XAct_Rsrc_XHR];
    if (hrc != 0) {
        animData = (void *) actor->rsrc[XAct_Rsrc_3];
        animTable = (void *) actor->rsrc[XAct_Rsrc_XAP];
        entryTable = (void *) actor->rsrc[XAct_Rsrc_EntryTableC];
        xstHeader = actor->xstHeader;
        faceData = (void *) actor->rsrc[XAct_Rsrc_SlotEntry];
        faceTable = (void *) actor->rsrc[XAct_Rsrc_SlotTableB];
        actor->pLocalMat = RgHeapAllocById(5, hrc->numTransform << 6, D_0053F910, 235);
        actor->pGlobalMat = RgHeapAllocById(5, hrc->numTransform << 6, D_0053F910, 236);
        actor->pBlendMat = RgHeapAllocById(5, hrc->numTransform << 6, D_0053F910, 237);
        if (hrc->jointRecordCount != 0) {
            actor->pDynamics = RgHeapAllocById(5, hrc->jointRecordCount << 6, D_0053F910, 241);
            if (actor->pDynamics == 0) {
                assertFailed(D_0053F920, D_0053F910, 242);
            }
        }
        if (actor->pLocalMat == 0) {
            assertFailed(D_0053F938, D_0053F910, 247);
        }
        if (actor->pGlobalMat == 0) {
            assertFailed(D_0053F950, D_0053F910, 248);
        }
        if (actor->pBlendMat == 0) {
            assertFailed(D_0053F968, D_0053F910, 249);
        }
        tiMRPackageInit(XenoActorPackageB(actor));
        tiMRPackageSetLocalMat(XenoActorPackageB(actor), actor->pLocalMat);
        tiMRPackageSetGlobalMat(XenoActorPackageB(actor), actor->pGlobalMat);
        tiMRPackageSetBlendMat(XenoActorPackageB(actor), actor->pBlendMat);
        tiMRPackageSetHrcData(XenoActorPackageB(actor), hrc);
        tiMRPackageSetAnimData(XenoActorPackageB(actor), animData);
        tiMRPackageSetAnimTable(XenoActorPackageB(actor), animTable);
        tiMRPackageSetFaceAnimData(XenoActorPackageB(actor), faceData);
        tiMRPackageSetFaceAnimTable(XenoActorPackageB(actor), faceTable);
        tiMRPackageSetEntryTableC(XenoActorPackageB(actor), entryTable);
        tiMRPackageSetXstHeader(XenoActorPackageB(actor), xstHeader);
        tiMRPackageBindDynamics(XenoActorPackageB(actor), actor->pDynamics);
        XenoActorSetMode(actor, 0);
        XenoActorSetSelector(actor, 0);
        actor->resetFlags |= 0x200;
    }

    hdr = XenoActorModelPack(actor);
    if (hdr != 0) {
        pxyUnscrambleHeader(hdr);
        part = (PxyModelHeader *) ((u8 *) hdr + hdr->subPackOffset);
        pxyUnscrambleHeader(part);
        if (part->geometryCount != 0 && *(int *) ((u8 *) part + 248) != 0) {
            if (actor->pPartsInfo != 0) {
                assertFailed(D_0053F980, D_0053F910, 282);
            }
            actor->partsMatrix = (u8 *) part + part->entryMatrixOffset;
            clamp = (u8 *) hdr + *(int *) ((u8 *) hdr + 248);
            tiMRPackageInit(XenoActorPackageB(actor));
            tiMRPackageSetPartsMat(XenoActorPackageB(actor), actor->partsMatrix);
            tiMRPackageSetClampRange(XenoActorPackageB(actor), clamp);
            if (*(int *) (clamp + 12) != 0) {
                actor->pPartsInfo = RgHeapAllocById(5, *(int *) (clamp + 12) * 12, D_0053F910, 291);
                xrgPartsResetStates(XenoActorPackageB(actor));
            }
        }
    }
    return 1;
}

/* Links the child into the first free child slot of a live parent and sets child->parent; returns 1, or 0 when a record is not live, the child already has a parent or the slots are full. */
int XenoActorAttachChild(XenoActor *parent, XenoActor *child) {
    int i;

    if (parent != 0 && child != 0 && (parent->attr & 1) && (child->attr & 1) && child->parent == 0) {
        for (i = 0; i < 8; i++) {
            if (parent->children[i] == 0) {
                parent->children[i] = child;
                child->parent = parent;
                return 1;
            }
        }
    }
    return 0;
}

/* Attaches the child like XenoActorAttachChild; its overrideMatrix is the parent's joint matrix (joint * 64 bytes into jointMatrices), or null for a negative joint. */
int XenoActorAppendChildOnJoint(XenoActor *parent, XenoActor *child, int joint) {
    int i;

    if (parent != 0 && child != 0 && (parent->attr & 1) && (child->attr & 1) && child->parent == 0) {
        for (i = 0; i < 8; i++) {
            if (parent->children[i] == 0) {
                if (joint >= 0) {
                    child->overrideMatrix = parent->jointMatrices + joint;
                } else {
                    child->overrideMatrix = 0;
                }
                parent->children[i] = child;
                child->parent = parent;
                return 1;
            }
        }
    }
    return 0;
}

/* One entry of the static joint table of a hierarchy (0x40 bytes); only the joint id at +0x38 is read here. */
typedef struct TiHrcStatic {
    unsigned char unmodeled_00[0x38];
    int id;
    unsigned char unmodeled_3C[0x40 - 0x3C];
} TiHrcStatic;

/* Attaches the child to the joint with the given id: the joint is looked up in the static table of the hierarchy (an
 * index into the joint records), or by number when the hierarchy version is below 2.4. 0 when the joint is not found. */
int XenoActorAttachChildToJoint(XenoActor *actor, XenoActor *child, int jointId) {
    TiHrcData *resource;
    TiHrcStatic *joints;
    int found;
    u32 i;

    resource = (TiHrcData *)actor->rsrc[XAct_Rsrc_XHR];
    if (resource == 0) {
        return 0;
    }
    if (resource->version < 2.4f) {
        XenoHrc *hrc = actor->pHrcData;

        if (jointId >= hrc->jointCount) {
            return 0;
        }
        return XenoActorAppendChildOnJoint(actor, child, hrc->leadCountA + hrc->leadCountB + hrc->focus + hrc->jointRecordCount + jointId);
    }
    joints = (TiHrcStatic *)BYTE_OFFSET(resource, resource->staticOffset);
    found = -1;
    for (i = 0; i < resource->staticCount; i++) {
        if (joints[i].id == jointId) {
            found = i;
            break;
        }
    }
    if (found < 0) {
        return 0;
    }
    return XenoActorAppendChildOnJoint(actor, child, actor->pHrcData->leadCountA + actor->pHrcData->leadCountB + actor->pHrcData->focus + actor->pHrcData->jointRecordCount + found);
}

/* Stores attachSlot in the child, attaches it to the parent and returns 1; 0 on bad arguments. */
int XenoActorAttachAtSlot(XenoActor *parent, XenoActor *child, int attachSlot) {
    if (parent != 0 && child != 0 && attachSlot >= 0) {
        XenoActorSlotIndex(child) = attachSlot;
        XenoActorAttachChild(parent, child);
        return 1;
    }
    return 0;
}

/* Detaches the child from the parent's child slots, clears its parent, slot index and override matrix; returns 1 when it was attached. */
int XenoActorReleaseChild(XenoActor *parent, XenoActor *child) {
    XenoActor **childSlot;
    int n;

    if (parent != 0 && child != 0 && (parent->attr & 1) && (child->attr & 1) && child->parent != 0) {
        childSlot = parent->children;
        for (n = 0; n < 8; n++) {
            if (*childSlot == child) {
                *childSlot = 0;
                child->parent = 0;
                XenoActorSlotIndex(child) = -1;
                child->overrideMatrix = 0;
                return 1;
            }
            childSlot++;
        }
    }
    return 0;
}

/* ORs drawFlagMask into the drawFlags of every live pool record. */
/* kept: the do/while with the reloaded loop limit decides the emitted order; a plain for loop is NOTSTRICT. */
void XenoActorSetFlagAll(int drawFlagMask) {
    unsigned int i;
    unsigned int loopLimit;
    unsigned int poolCountCopy;
    XenoActor *pooledActor;

    loopLimit = XenoActorPoolCount;
    i = 0;
    if (loopLimit != 0) {
        poolCountCopy = loopLimit;
        pooledActor = XenoActorPool;
        do {
            i++;
            if (pooledActor->attr & 1) {
                pooledActor->drawFlags |= drawFlagMask;
                loopLimit = poolCountCopy;
            }
            pooledActor++;
        } while (i < loopLimit);
    }
}

extern int D_00551138;

/* Sets the global flag D_00551138 (name unknown). */
void func_0028DE30(void) {
    D_00551138 = 1;
}

/* Sets or clears bit 0x800 of state A (+0x570) by the flag; returns 1. */
int func_0028DE40(XenoActor *actor, int flag) {
    if (flag != 0) {
        tiWordSetBits(XenoActorStateA(actor), 2048);
    } else {
        tiWordClearBits(XenoActorStateA(actor), 2048);
    }
    return 1;
}

/* Sets the value of state A (+0x570) through tiMRStateSetValue. */
void XenoActorSetChannelValue(XenoActor *actor, float channelValue) {
    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 501);
    }
    tiMRStateSetValue(XenoActorStateA(actor), channelValue);
}

/* Sets the value of state B (+0x5C0) through tiMRStateSetValue; asserts the actor is set. */
void XenoActorSetChannelValueB(XenoActor *actor, float channelValue) {
    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 511);
    }
    tiMRStateSetValue(XenoActorStateB(actor), channelValue);
}

/* Sets flag bits 4 and 2 of state A (+0x570). */
void XenoActorEnableChannel(XenoActor *actor) {
    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 523);
    }
    tiWordSetBits(XenoActorStateA(actor), 4);
    tiWordSetBits(XenoActorStateA(actor), 2);
}

/* Clears flag bit 4 and sets bit 2 of state A (+0x570). */
void XenoActorDisableChannel(XenoActor *actor) {
    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 536);
    }
    tiWordClearBits(XenoActorStateA(actor), 4);
    tiWordSetBits(XenoActorStateA(actor), 2);
}

/* Sets flag bits 4 and 2 of state B (+0x5C0). */
void XenoActorEnableChannelB(XenoActor *actor) {
    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 547);
    }
    tiWordSetBits(XenoActorStateB(actor), 4);
    tiWordSetBits(XenoActorStateB(actor), 2);
}

/* Clears flag bit 4 and sets bit 2 of state B (+0x5C0). */
void XenoActorDisableChannelB(XenoActor *actor) {
    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 558);
    }
    tiWordClearBits(XenoActorStateB(actor), 4);
    tiWordSetBits(XenoActorStateB(actor), 2);
}

void tiMRStateSetRange(void *state, int start, int end);
void tiMRPackageSelectEntryB(TiMRPackage *pMRPackage, int index);
void tiDrawCollisionDrawObjectRing(float weight, void *payload, const char *text);
void func_0028F8C8(XenoActor *actor);
void func_0028FBA0(XenoActor *actor);
void tiMRStateSetPosition(TiMRState *motionState, float position);
void tiMtnBlendSwapLocal(TiMRPackage *pMRPackage, int *blendStateFlags);
void tiMtnBlendSwapGlobal(TiMRPackage *pMRPackage, int *blendStateFlags);

/* Clears flag bits 2 and 64 of both states (A and B). */
void XenoActorResetChannelFlags(XenoActor *actor) {
    tiWordClearBits(XenoActorStateA(actor), 2);
    tiWordClearBits(XenoActorStateA(actor), 64);
    tiWordClearBits(XenoActorStateB(actor), 2);
    tiWordClearBits(XenoActorStateB(actor), 64);
}

/* Clears the anim table, the anim data and the xst header of package B (+0x560). */
void XenoActorClearChannel(XenoActor *actor) {
    tiMRPackageSetAnimTable(XenoActorPackageB(actor), 0);
    tiMRPackageSetAnimData(XenoActorPackageB(actor), 0);
    tiMRPackageSetXstHeader(XenoActorPackageB(actor), 0);
}

void XenoActorWrapRotation(XenoActor *actor);
void tiMRPackageSetAnimTableAndEntry(TiMRPackage *pMRPackage, int table, short slot);

/* Selects motion slot motionSlot of motion table 0 and resets the play position to the start of its range (its end when playing backwards). */
void XenoActorSetMode(XenoActor *actor, int motionSlot) {
    TiOffsetEntry *motionKey;

    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 589);
    }
    actor->requestedMotionSlot = -1;
    actor->currentMotionSlot = motionSlot;
    actor->currentMotionTable = 0;
    tiMRPackageSetAnimTableAndEntry(XenoActorPackageB(actor), actor->rsrc[XAct_Rsrc_XAP], motionSlot);
    actor->resetFlags &= ~0x40;
    tiWordClearBits(XenoActorStateA(actor), 8);
    tiWordClearBits(XenoActorStateB(actor), 8);
    motionKey = actor->motionKeys[0];
    if (motionKey != 0) {
        if (XenoActorStateA(actor)->speed < 0.0f) {
            actor->frame = motionKey->rangeMax;
        } else {
            actor->frame = motionKey->rangeMin;
        }
        tiMRStateSetPosition(XenoActorStateA(actor), actor->frame);
        if (!(actor->resetFlags & 0x10)) {
            if (XenoActorStateA(actor)->motionFlags & 2) {
                tiMtnBlendSwapLocal(XenoActorPackageB(actor), &XenoActorStateA(actor)->motionFlags);
                tiMtnBlendSwapGlobal(XenoActorPackageB(actor), &XenoActorStateA(actor)->motionFlags);
                actor->resetFlags |= 0x10;
            }
        }
    }
}

/* Calls XenoActorSetMode only when motionSlot is not the current slot. */
void XenoActorCheckMode(XenoActor *actor, int motionSlot) {
    if (actor->currentMotionSlot != motionSlot) {
        XenoActorSetMode(actor, motionSlot);
    }
}

/* Sets the play range of state A (stateFlags) and clamps the play position into [start, end]: outside it, a backward motion (speed < 0) restarts from end and a forward one from start. */
void XenoActorSetPlayRange(XenoActor *actor, int playStart, int playEnd) {
    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 647);
    }
    actor->resetFlags |= 0x40;
    if (actor->frame < playStart || playEnd < actor->frame) {
        if (XenoActorStateA(actor)->speed < 0.0f) {
            actor->frame = playEnd;
        } else {
            actor->frame = playStart;
        }
    }
    tiMRStateSetRange(XenoActorStateA(actor), playStart, playEnd);
}

void XenoActorConvertSourceRecord(XenoMotionState *record);

/* Sets the frame to the first range bound of state A and converts state A's source record. */
void XenoActorApplySourceValue(XenoActor *actor) {
    actor->frame = XenoActorStateA(actor)->rangeMin;
    XenoActorConvertSourceRecord((XenoMotionState *)XenoActorStateA(actor));
}

/* Like XenoActorSetMode, with motion table motionTableIndex (0..3); does nothing for an index of 4 or more. */
void XenoActorSetModeInSlot(XenoActor *actor, u32 motionTableIndex, int motionSlot) {
    TiOffsetEntry *motionKey;

    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 677);
    }
    if (motionTableIndex >= 4) {
        return;
    }
    actor->requestedMotionSlot = -1;
    actor->currentMotionSlot = motionSlot;
    actor->currentMotionTable = motionTableIndex;
    tiMRPackageSetAnimTableAndEntry(XenoActorPackageB(actor), actor->rsrc[XAct_Rsrc_XAP + motionTableIndex], motionSlot);
    actor->resetFlags &= ~0x40;
    tiWordClearBits(XenoActorStateA(actor), 8);
    tiWordClearBits(XenoActorStateB(actor), 8);
    motionKey = actor->motionKeys[0];
    if (motionKey != 0) {
        if (XenoActorStateA(actor)->speed < 0.0f) {
            actor->frame = motionKey->rangeMax;
        } else {
            actor->frame = motionKey->rangeMin;
        }
        tiMRStateSetPosition(XenoActorStateA(actor), actor->frame);
        if (!(actor->resetFlags & 0x10)) {
            if (XenoActorStateA(actor)->motionFlags & 2) {
                tiMtnBlendSwapLocal(XenoActorPackageB(actor), &XenoActorStateA(actor)->motionFlags);
                tiMtnBlendSwapGlobal(XenoActorPackageB(actor), &XenoActorStateA(actor)->motionFlags);
                actor->resetFlags |= 0x10;
            }
        }
    }
}

/* Selects entry `selector` of package B (shadowB) and stores it as a halfword at +0x500, then copies the entry's range minimum into the cached float at +0x4FC. When state B (+0x5C0) has bit 2 and the blend is not swapped yet, the blend is swapped in and 0x10 is set. */
void XenoActorSetSelector(XenoActor *actor, int selector) {
    TiOffsetEntry *selectorEntry;
    float selectorRangeMin;

    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 725);
    }
    actor->selectedEntry = selector;
    tiMRPackageSelectEntryB(XenoActorPackageB(actor), (short)selector);
    selectorEntry = actor->motionKeys[2];
    if (selectorEntry != 0) {
        selectorRangeMin = selectorEntry->rangeMin;
        actor->selectorRangeMin = selectorRangeMin;
        tiMRStateSetPosition(XenoActorStateB(actor), selectorRangeMin);
        if (!(actor->resetFlags & 0x10) && (XenoActorStateB(actor)->motionFlags & 2)) {
            tiMtnBlendSwapLocal(XenoActorPackageB(actor), &XenoActorStateB(actor)->motionFlags);
            tiMtnBlendSwapGlobal(XenoActorPackageB(actor), &XenoActorStateB(actor)->motionFlags);
            actor->resetFlags |= 0x10;
        }
    }
}

/* Requests a mode for the actor: stores the mode as a halfword at +0x4F8. */
void XenoActorRequestMode(XenoActor *actor, int requestedMode) {
    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 754);
    }
    actor->requestedMotionSlot = requestedMode;
}

/* Returns 1 when state A (stateFlags) has bit 8 set, else 0. */
int XenoActorIsDone(XenoActor *actor) {
    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 765);
    }
    if ((XenoActorStateA(actor)->motionFlags & 8) != 0) {
        return 1;
    }
    return 0;
}

typedef struct XenoSubPack {
    u8 unmodeled_00[0x60];
    int matrixCount;
    u8 unmodeled_64[0x4];
    int matrixOffset;
} XenoSubPack;

typedef struct XenoPlacement {
    u8 unmodeled_00[0x14];
    int count;
    int dataOffset;
} XenoPlacement;

typedef struct XenoPlacementRecord {
    float translate[3];
    float rotate[3];
    float scale[3];
} XenoPlacementRecord;

typedef struct XenoMatrixSlot {
    float matrix[15];
    u32 flags;
} XenoMatrixSlot;

void tiVu0LoadIdentityMatrix(void);
void xglCurMulTranslate(float *translate);
void xglCurMulRotateX(float angle);
void xglCurMulRotateY(float angle);
void xglCurMulRotateZ(float angle);
void xglCurMulScaleXYZ(float *scale);

/* Stores the matrices of a placement list: for each record with a valid translate, builds its transform on the matrix stack (translate, then rotate Z, Y, X, then scale), saves it in matrix slot i and sets the slot's flag bit 1. Does nothing when the count differs from the sub-pack's matrix count. */
void func_0028E5E8(XenoActor *actor, XenoPlacement *placement, int frame) {
    XenoRsrcHeader *rsrcHeader;
    XenoSubPack *subPack;
    XenoMatrixSlot *matrices;
    XenoPlacementRecord record;
    u8 *cursor;
    u32 i;

    rsrcHeader = (XenoRsrcHeader *) actor->rsrc[0];
    if (placement->count == 0) {
        return;
    }
    pxyUnscrambleHeader(rsrcHeader);
    subPack = (XenoSubPack *) ((u8 *) rsrcHeader + rsrcHeader->subPackOffset);
    pxyUnscrambleHeader(subPack);
    if (placement->count != subPack->matrixCount) {
        return;
    }
    matrices = (XenoMatrixSlot *) ((u8 *) subPack + subPack->matrixOffset);
    cursor = (u8 *) placement + placement->dataOffset;
    for (i = 0; i < placement->count; i++) {
        tiMotionReadAnimatedValues(record.translate, &cursor, frame, 9);
        if (record.translate[0] > -99999.0f) {
            tiVu0LoadIdentityMatrix();
            if (record.translate[0] != 0.0f || record.translate[1] != 0.0f || record.translate[2] != 0.0f) {
                xglCurMulTranslate(record.translate);
            }
            if (record.rotate[2] != 0.0f) {
                xglCurMulRotateZ(record.rotate[2]);
            }
            if (record.rotate[1] != 0.0f) {
                xglCurMulRotateY(record.rotate[1]);
            }
            if (record.rotate[0] != 0.0f) {
                xglCurMulRotateX(record.rotate[0]);
            }
            xglCurMulScaleXYZ(record.scale);
            xglCurMatrixGet(&matrices[i]);
            matrices[i].flags |= 1;
        }
    }
}

/* The tag of a cluster entry, "CLST" in the file (the assert of func_0028E788 prints it). */
#define XENO_CLUSTER_TAG_CLST 0x54534C43

typedef struct XenoClusterEntry {
    int tag;
    int startFrame;
    int endFrame;
    int stride;
    u8 unmodeled_010[0x38 - 0x10];
    int flag;
    int dataOffset;
} XenoClusterEntry;

typedef struct XenoCluster {
    u8 unmodeled_00[8];
    int count;
    u8 unmodeled_0C[0x40 - 0x0C];
    XenoClusterEntry entries[0];
} XenoCluster;

typedef struct XenoPlacementTail {
    u8 unmodeled_00[0x1C];
    int countB;
    int dataOffsetB;
} XenoPlacementTail;

int printf(const char *format, ...);

/* Applies the cluster of the actor's motion frame: finds the cluster entry whose frame range holds actor->frame, sets the
 * actor's position, rotation and scale from its placement record, stores the matrices and the two alpha/visibility flags. */
void func_0028E788(XenoActor *actor) {
    XenoCluster *cluster;
    XenoClusterEntry *entry;
    XenoPlacementRecord record;
    float params[16];
    u8 *placement;
    u8 *next;
    u8 *cursor;
    float frame;
    u32 k;
    int t;

    /* kept: the word at +0x53C is the xst header in the rebuild and the cluster pointer here */
    cluster = (XenoCluster *) actor->xstHeader;
    if (cluster == 0 || actor->rsrc[XAct_Rsrc_XHR] != 0) {
        return;
    }
    entry = cluster->entries;
    for (k = 0; k < cluster->count; k++) {
        if (entry->tag != XENO_CLUSTER_TAG_CLST) {
            printf(D_0053F9B0, ((u8 *) &entry->tag)[0], ((u8 *) &entry->tag)[1], ((u8 *) &entry->tag)[2],
                   ((u8 *) &entry->tag)[3]);
            return;
        }
        frame = actor->frame;
        if ((float) entry->startFrame <= frame && frame <= (float) entry->endFrame) {
            if (entry->flag != 1) {
                return;
            }
            t = (int) (frame - (float) entry->startFrame);
            placement = (u8 *) cluster + entry->dataOffset;
            cursor = placement + 96;
            tiMotionReadAnimatedValues(record.translate, &cursor, t, 9);
            if (-99999.0f < record.translate[0]) {
                actor->position.x = record.translate[0];
                actor->position.y = record.translate[1];
                actor->position.z = record.translate[2];
                actor->rotation.x = record.rotate[0];
                actor->rotation.y = record.rotate[1];
                actor->rotation.z = record.rotate[2];
                actor->scale.x = record.scale[0];
                actor->scale.y = record.scale[1];
                actor->scale.z = record.scale[2];
            }
            func_0028E5E8(actor, (XenoPlacement *) placement, t);
            if (((XenoPlacementTail *) placement)->countB == 0) {
                return;
            }
            cursor = placement + ((XenoPlacementTail *) placement)->dataOffsetB;
            tiMotionReadAnimatedValues(params, &cursor, t, 15);
            actor->alpha = params[0];
            if (params[0] < 0.999f) {
                actor->drawFlags |= 0x10000;
            } else {
                actor->drawFlags &= 0xFFFEFFFF;
            }
            if (0.99999f < params[1]) {
                actor->drawFlags |= 0x1000;
            } else {
                actor->drawFlags &= 0xFFFFEFFF;
            }
            return;
        }
        /* kept: 176 is the fixed part of a cluster entry, the stride is added after it */
        next = (u8 *) entry + 176;
        entry = (XenoClusterEntry *) (next + entry->stride);
    }
}

void tiMRPackageAdvanceFrame(TiMRPackage *pMRPackage, float (*matrix)[4]);
void xrgPartsAdvance(int value, TiMRPackage *pMRPackage, int other);

void XenoActorApplyRequestedMode(XenoActor *actor) {
    XenoRsrcHeader *resourceHeader;

    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 910);
    }
    if (actor->requestedMotionSlot >= 0) {
        if (XenoActorIsDone(actor)) {
            XenoActorEnableChannel(actor);
            XenoActorSetMode(actor, actor->requestedMotionSlot);
            actor->requestedMotionSlot = -1;
        }
    }
    if (actor->resetFlags & 0x4000) {
        tiWordSetBits(XenoActorStateA(actor), 1024);
    } else {
        tiWordClearBits(XenoActorStateA(actor), 1024);
    }
    if (actor->pHrcData != 0) {
        actor->resetFlags &= ~0x80;
        actor->currentMatrix = actor->localMatrix;
        tiMRPackageAdvanceFrame(XenoActorPackageB(actor), actor->localMatrix);
        if ((XenoActorStateA(actor)->motionFlags & 0x20) || (XenoActorStateB(actor)->motionFlags & 0x20)) {
            actor->resetFlags |= 0x80;
        }
    }
    if (actor->unmodeled_658 != 0) {
        resourceHeader = (XenoRsrcHeader *)actor->rsrc[0];
        if (resourceHeader != 0) {
            xrgPartsAdvance((int) actor->partsMatrix, XenoActorPackageB(actor),
                          *(int *)BYTE_OFFSET(resourceHeader, resourceHeader->subPackOffset + 96));
        }
    }
    actor->resetFlags &= ~0x10;
    tiWordClearBits(XenoActorStateA(actor), 16);
}

int XenoActorSlotRangeValid(XenoActor *actor, int motionSlot, unsigned int motionRangeIndex) {
    OffsetTable *motionTable;
    TiOffsetEntry *motionRangeEntry;

    motionTable = XenoActorSlotTable(actor, motionSlot);
    if (motionTable == 0) {
        return 0;
    }
    if (motionRangeIndex >= motionTable->count) {
        return 0;
    }
    motionRangeEntry = (TiOffsetEntry *)BYTE_OFFSET(motionTable, *(motionTable->entryOffsets + motionRangeIndex));
    if (motionRangeEntry->rangeMin <= motionRangeEntry->rangeMax) {
        return 1;
    }
    return 0;
}

/* XenoActorSetHoldFlag: sets the global update hold XenoActorHoldFlag; XenoActorDoit skips every tree update while it is set. */
void XenoActorSetHoldFlag(void) {
    XenoActorHoldFlag = 1;
}

/* XenoActorClearHoldFlag: clears the global update hold XenoActorHoldFlag; XenoActorPoolInit clears it when the pool is built. */
void XenoActorClearHoldFlag(void) {
    XenoActorHoldFlag = 0;
}

/* Flag bit 0x800 of resetFlags (+0x4EC): set by XenoActorWrapRotation; the next update only snapshots the joint rows. */
#define XENO_FLAG_SKIP_DELTA 0x800

void XenoActorRelease(XenoActor *actor) {
    int i;
    int j;
    int found;
    XenoActor *parent;

    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 1016);
    }
    if (actor->pLocalMat != 0) {
        RgHeapFree(actor->pLocalMat, D_0053F910, 1018);
        actor->pLocalMat = 0;
    }
    if (actor->pGlobalMat != 0) {
        RgHeapFree(actor->pGlobalMat, D_0053F910, 1019);
        actor->pGlobalMat = 0;
    }
    if (actor->pBlendMat != 0) {
        RgHeapFree(actor->pBlendMat, D_0053F910, 1020);
        actor->pBlendMat = 0;
    }
    if (actor->pDynamics != 0) {
        RgHeapFree(actor->pDynamics, D_0053F910, 1021);
        actor->pDynamics = 0;
    }
    if (actor->pPartsInfo != 0) {
        RgHeapFree(actor->pPartsInfo, D_0053F910, 1022);
        actor->pPartsInfo = 0;
    }
    found = 0;
    for (i = 0; i < XenoActorPoolCount; i++) {
        if (XenoActorActiveTable[i] == actor) {
            XenoActorActiveTable[i] = 0;
            found = 1;
            break;
        }
    }
    if (!found) {
        assertFailed(&D_0053F9A8[0x30], D_0053F910, 1050);
    }
    parent = actor->parent;
    if (parent != 0) {
        for (j = 0; j < 8; j++) {
            if (parent->children[j] == actor) {
                parent->children[j] = 0;
                break;
            }
        }
    }
    for (j = 0; j < 8; j++) {
        if (actor->children[j] != 0) {
            actor->children[j]->parent = 0;
        }
    }
    XenoActorInit(actor);
}

void xglMatrixStackUnit(void);
void xglMatrixStackRotY(float angle);
void xglMatrixStackMulVector(Vector4 *destination, const Vector4 *source);

/* Updates the actor's sweep clip planes (clipPlaneA/B) from sweepPhase and moveState: the range is the model sphere radius (1.0 without a pxy pack), and the eight moveState patterns set the plane angles. */
void func_0028ED20(XenoActor *actor) {
    float sweepFraction;
    float sweepRange;
    float sweepSpeed;

    if (actor->shadowCount == 0) {
        return;
    }
    sweepSpeed = 0.0f;
    sweepRange = 1.0f;
    actor->clipPlaneScale = sweepRange;
    if (XenoActorModelPack(actor) != 0 && XenoActorModelPack(actor)->magic[0] == 'p' &&
        XenoActorModelPack(actor)->magic[1] == 'x' && XenoActorModelPack(actor)->magic[2] == 'y') {
        sweepRange = XenoActorModelPack(actor)->sphere.w;
        if (sweepSpeed < sweepRange) {
            actor->clipPlaneScale = sweepRange;
        }
    }
    sweepSpeed = actor->sweepSpeed;
    actor->sweepPhase += __builtin_fabsf(sweepSpeed) * 0.033333335f;
    if (sweepSpeed < 0.0f) {
        if (actor->sweepPhase >= 1.0f) {
            actor->sweepPhase = 0.0f;
            actor->shadowCount = 0;
        }
    }
    switch (actor->moveState) {
    case 0:
        if (sweepSpeed < 0.0f) {
            sweepSpeed = actor->sweepPhase * sweepRange - sweepRange * 0.5f;
        } else {
            sweepSpeed = (1.0f - actor->sweepPhase) * sweepRange - sweepRange * 0.5f;
        }
        actor->clipPlaneB.y = actor->rotation.y;
        actor->clipPlaneA.z = sweepSpeed;
        actor->clipPlaneA.w = 1.0f;
        actor->clipPlaneB.x = 0.0f;
        actor->clipPlaneB.z = 0.0f;
        actor->clipPlaneA.x = 0.0f;
        actor->clipPlaneA.y = 0.0f;
        xglMatrixStackUnit();
        xglMatrixStackRotY(actor->rotation.y);
        xglMatrixStackMulVector(&actor->clipPlaneA, &actor->clipPlaneA);
        break;
    case 1:
        if (sweepSpeed < 0.0f) {
            sweepSpeed = actor->sweepPhase * sweepRange - sweepRange * 0.5f;
        } else {
            sweepSpeed = (1.0f - actor->sweepPhase) * sweepRange - sweepRange * 0.5f;
        }
        actor->clipPlaneB.y = actor->rotation.y + 3.1415920f;
        actor->clipPlaneA.z = sweepSpeed;
        actor->clipPlaneA.w = 1.0f;
        actor->clipPlaneB.x = 0.0f;
        actor->clipPlaneB.z = 0.0f;
        actor->clipPlaneA.x = 0.0f;
        actor->clipPlaneA.y = 0.0f;
        xglMatrixStackUnit();
        xglMatrixStackRotY(actor->rotation.y + 3.1415920f);
        xglMatrixStackMulVector(&actor->clipPlaneA, &actor->clipPlaneA);
        break;
    case 2:
        sweepFraction = (sweepSpeed < 0.0f ? actor->sweepPhase : 1.0f - actor->sweepPhase) * sweepRange * 2.0f;
        actor->clipPlaneB.x = -1.5707960f;
        actor->clipPlaneB.y = 0.0f;
        actor->clipPlaneA.y = sweepFraction;
        actor->clipPlaneA.w = 1.0f;
        actor->clipPlaneB.z = 0.0f;
        actor->clipPlaneA.x = 0.0f;
        actor->clipPlaneA.z = 0.0f;
        break;
    case 3:
        sweepFraction = (sweepSpeed < 0.0f ? 1.0f - actor->sweepPhase : actor->sweepPhase) * sweepRange * 2.0f;
        actor->clipPlaneB.x = 1.5707960f;
        actor->clipPlaneB.y = 0.0f;
        actor->clipPlaneA.y = sweepFraction;
        actor->clipPlaneA.w = 1.0f;
        actor->clipPlaneB.z = 0.0f;
        actor->clipPlaneA.x = 0.0f;
        actor->clipPlaneA.z = 0.0f;
        break;
    case 4:
        sweepFraction = (sweepSpeed < 0.0f ? actor->sweepPhase : 1.0f - actor->sweepPhase) * sweepRange * 2.0f;
        actor->clipPlaneB.x = -0.7853980f;
        actor->clipPlaneB.y = -1.5707960f;
        actor->clipPlaneA.y = sweepFraction;
        actor->clipPlaneA.w = 1.0f;
        actor->clipPlaneB.z = 0.0f;
        actor->clipPlaneA.x = 0.0f;
        actor->clipPlaneA.z = 0.0f;
        break;
    case 5:
        sweepFraction = (sweepSpeed < 0.0f ? 1.0f - actor->sweepPhase : actor->sweepPhase) * sweepRange * 2.0f;
        actor->clipPlaneB.x = 0.7853980f;
        actor->clipPlaneB.y = 1.5707960f;
        actor->clipPlaneA.y = sweepFraction;
        actor->clipPlaneA.w = 1.0f;
        actor->clipPlaneB.z = 0.0f;
        actor->clipPlaneA.x = 0.0f;
        actor->clipPlaneA.z = 0.0f;
        break;
    case 6:
        sweepFraction = (sweepSpeed < 0.0f ? actor->sweepPhase : 1.0f - actor->sweepPhase) * sweepRange * 2.0f;
        actor->clipPlaneB.x = -2.3561940f;
        actor->clipPlaneB.y = -1.5707960f;
        actor->clipPlaneA.y = sweepFraction;
        actor->clipPlaneA.w = 1.0f;
        actor->clipPlaneB.z = 0.0f;
        actor->clipPlaneA.x = 0.0f;
        actor->clipPlaneA.z = 0.0f;
        break;
    case 7:
        sweepFraction = (sweepSpeed < 0.0f ? 1.0f - actor->sweepPhase : actor->sweepPhase) * sweepRange * 2.0f;
        actor->clipPlaneB.x = 0.7853980f;
        actor->clipPlaneB.y = -1.5707960f;
        actor->clipPlaneA.y = sweepFraction;
        actor->clipPlaneA.w = 1.0f;
        actor->clipPlaneB.z = 0.0f;
        actor->clipPlaneA.x = 0.0f;
        actor->clipPlaneA.z = 0.0f;
        break;
    default:
        break;
    }
    actor->clipPlaneB.y += actor->rotation.y;
    Vu0AddVectorXYZ(&actor->clipPlaneA, &actor->clipPlaneA, &actor->vector70);
    Vu0AddVectorXYZ(&actor->clipPlaneA, &actor->clipPlaneA, (Vector4 *) actor->localMatrix[3]);
}

/* Sets the distance fade (unmodeled_13c) of a root actor with draw flag 0x4000 from its distance to the active camera: 1.0 inside 20 times unmodeled_010, fading out beyond. */
void func_0028F1A8(XenoActor *actor) {
    XglCamera *camera;
    PxyModelHeader *pack;
    DoublewordAlignedVector4 target;
    DoublewordVector4 cameraPosition;
    float radius;
    float distance;
    float alpha;

    if (actor->unmodeled_004 != 0) {
        return;
    }
    if ((actor->drawFlags & 0x4000) == 0) {
        return;
    }
    if (actor->parent != 0) {
        return;
    }
    camera = xglStudioSelectGetActiveCamera(0);
    pack = XenoActorModelPack(actor);
    if (pack == 0 || (*(u64 *) pack & 0xFFFFFF) != XENO_PXY_TAG || (pack->flags & 0x81) != 0) {
        return;
    }
    radius = actor->unmodeled_010 * 20.0f;
    target = actor->position;
    cameraPosition = *(DoublewordVector4 *) &camera->travel.position;
    target.w = 1.0f;
    distance = xglPointLength(&cameraPosition.vector, &target);
    if (radius < distance) {
        alpha = 1.0f - (distance - radius) / radius;
        actor->unmodeled_13c = alpha;
        if (actor->unmodeled_13c < 0.0f) {
            actor->unmodeled_13c = 0.0f;
        }
    } else {
        actor->unmodeled_13c = 1.0f;
    }
}

/* Sets the global fade distance scale (XenoActorFadeDistanceScale). */
void func_0028F2C8(float value) {
    XenoActorFadeDistanceScale = value;
}

/* Fades the actor with its distance to the active camera: alphaScale ramps from 0 at the fade radius to 1 at 1.6 times it
 * (drawFlags bit 0x8000000), or from 1 down to 0 past 25 * XenoActorFadeDistanceScale (bit 0x8000). */
void XenoActorUpdateDistanceFade(XenoActor *actor)
{
    XglCamera *camera;
    PxyModelHeader *pack;
    DoublewordAlignedVector4 fadeTarget;
    DoublewordVector4 cameraPosition;
    float radius;
    float distance;
    float fadeEnd;
    float alpha;

    camera = xglStudioSelectGetActiveCamera(0);
    if (camera == 0 || actor->parent != 0) {
        return;
    }
    if (actor->drawFlags & 0x8000000) {
        actor->alphaScale = 1.0f;
        pack = XenoActorModelPack(actor);
        if (pack != 0 && pack->magic[0] == 'p' && pack->magic[1] == 'x' && pack->magic[2] == 'y' && (pack->flags & 0x81) == 0) {
            radius = pack->sphere.w;
            fadeTarget = actor->position;
            cameraPosition = *(DoublewordVector4 *)&camera->travel.position;
            if (actor->fadeRadius != 0.0f) {
                radius = actor->fadeRadius;
            }
            Vu0AddVectorXYZ(&fadeTarget, &fadeTarget, &actor->vector70);
            fadeTarget.w = 1.0f;
            distance = xglPointLength(&cameraPosition.vector, &fadeTarget);
            if (distance < radius) {
                actor->alphaScale = 0.0f;
            } else {
                fadeEnd = radius * 1.6f;
                if (distance < fadeEnd) {
                    actor->alphaScale = 1.0f - (fadeEnd - distance) / (fadeEnd - radius);
                }
            }
            if (actor->alphaScale < 0.0f) {
                actor->alphaScale = 0.0f;
            }
        }
    }
    if (actor->drawFlags & 0x8000) {
        float alphaDistance;

        alpha = 1.0f;
        pack = XenoActorModelPack(actor);
        if (pack == 0 || pack->magic[0] != 'p' || pack->magic[1] != 'x' || pack->magic[2] != 'y' || (pack->flags & 0x81) != 0) {
            actor->alphaScale = alpha;
            return;
        }
        radius = XenoActorFadeDistanceScale * 25.0f;
        cameraPosition.vector = actor->position;
        cameraPosition.vector.w = 1.0f;
        alphaDistance = xglPointLength(&camera->travel.position, &cameraPosition.vector);
        if (radius < alphaDistance) {
            alpha = 1.0f - (alphaDistance - radius) / radius;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            }
        }
        actor->alphaScale = alpha;
    }
}

/* Fades the per-part alpha table (partAlpha) of the stage parts by their distance to the camera. The parts flagged in partFlags
 * are reset to 255 first; a part only lowers its alpha. */
void func_0028F510(XenoActor *actor) {
    Vector4 *cameraPosition;
    PxyModelHeader *subPack;
    PxyPart *parts;
    PxyPart *part;
    XenoMatrix *matrices;
    XenoMatrix *partMatrix;
    DoublewordVector4 minPoint;
    DoublewordVector4 maxPoint;
    DoublewordVector4 extent;
    Vector4 delta;
    float weight;
    float fade;
    float fullFade;
    float distance;
    float nearDistance;
    float farDistance;
    int i;

    if ((actor->drawFlags & 0x40000000) == 0) {
        return;
    }
    if (actor->partFlags == 0) {
        return;
    }
    cameraPosition = &xglStudioSelectGetActiveCamera(0)->travel.position;
    subPack =
        (PxyModelHeader *) BYTE_OFFSET(XenoActorModelPack(actor), XenoActorModelPack(actor)->subPackOffset);
    parts = (PxyPart *) BYTE_OFFSET(subPack, subPack->partOffset);
    matrices = (XenoMatrix *) BYTE_OFFSET(subPack, subPack->entryMatrixOffset);
    for (i = 0; i < 256; i++) {
        if (actor->partFlags[i] & 1) {
            actor->partAlpha[i] = 255;
        }
    }
    i = 0;
    if (subPack->partCount > 0) {
        fullFade = 1.0f;
        do {
            part = &parts[i];
            weight = 1.0f;
            if (part->matrixIndex >= 256 || (actor->partFlags[part->matrixIndex] & 1) == 0) {
                continue;
            }
            if (actor->partWeights != 0) {
                weight = actor->partWeights[part->matrixIndex];
            }
            minPoint = *(DoublewordVector4 *) &part->boundsMin;
            maxPoint = *(DoublewordVector4 *) &part->boundsMax;
            minPoint.vector.x += matrices[part->matrixIndex].m[3][0];
            minPoint.vector.y += matrices[part->matrixIndex].m[3][1];
            minPoint.vector.z += matrices[part->matrixIndex].m[3][2];
            maxPoint.vector.x += matrices[part->matrixIndex].m[3][0];
            maxPoint.vector.y += matrices[part->matrixIndex].m[3][1];
            maxPoint.vector.z += matrices[part->matrixIndex].m[3][2];
            extent.vector.x = __builtin_fabsf(maxPoint.vector.x - minPoint.vector.x);
            extent.vector.z = __builtin_fabsf(maxPoint.vector.z - minPoint.vector.z);
            extent.vector.w = extent.vector.x;
            extent.vector.w = extent.vector.w < extent.vector.z ? extent.vector.z : extent.vector.w;
            fade = 1.0f;
            partMatrix = matrices + part->matrixIndex;
            delta.x = partMatrix->m[3][0] - cameraPosition->x;
            delta.z = partMatrix->m[3][2] - cameraPosition->z;
            distance = __builtin_sqrtf(delta.x * delta.x + delta.z * delta.z);
            nearDistance = weight * extent.vector.w;
            if (distance < nearDistance) {
                fade = 0.0f;
            } else {
                farDistance = weight * 1.5f * extent.vector.w;
                if (distance < farDistance) {
                    fade -= (farDistance - distance) / (farDistance - nearDistance);
                }
            }
            if (fade < 0.0f) {
                fade = 0.0f;
            }
            if (fade < fullFade) {
                unsigned char partAlphaByte = (unsigned int) (fade * 255.0f);

                if (partAlphaByte < actor->partAlpha[part->matrixIndex]) {
                    actor->partAlpha[part->matrixIndex] = partAlphaByte;
                }
            }
        } while (++i < subPack->partCount);
    }
}

/* Stores the stage-part flag table that func_0028F510 reads. */
void func_0028F8B8(XenoActor *actor, unsigned char *partFlags) {
    actor->partFlags = partFlags;
}

/* Stores the stage-part weight table that func_0028F510 reads (null = weight 1.0). */
void func_0028F8C0(XenoActor *actor, float *partWeights) {
    actor->partWeights = partWeights;
}

void xrgObjectUpdateParts(XenoActor *actor);

/* Re-attaches the actor to its parent at the joint of the last motion key whose frame has been reached (keys of format 1.6 and up),
 * then runs xrgObjectUpdateParts and func_0028E788. */
void func_0028F8C8(XenoActor *actor) {
    TiOffsetEntry *entry;
    XenoActor *parent;
    XenoJointKeyTable *keyTable;
    int jointId;
    int i;
    int *idPtr;
    float *framePtr;

    if (actor != 0) {
        if (actor->pLocalMat != 0 && (entry = actor->motionKeys[0]) != 0 && 1.6f <= entry->version &&
            entry->tables.second.flags != 0 && (parent = actor->parent) != 0) {
            keyTable = (XenoJointKeyTable *) BYTE_OFFSET(entry, entry->keyTableOffset);
            framePtr = &keyTable->keys[0].frame;
            idPtr = &keyTable->keys[0].jointId;
            if (keyTable->count != 0) {
                jointId = *idPtr;
                i = 0;
                if (keyTable->count > 0 && *framePtr <= actor->frame) {
                /* kept: the goto loop is the original's key scan; a for loop changes the emitted order */
                top:
                    jointId = *idPtr;
                    i++;
                    framePtr = (float *) idPtr + 1;
                    idPtr += 2;
                    if (i < keyTable->count && *framePtr <= actor->frame) {
                        goto top;
                    }
                }
                XenoActorReleaseChild(parent, actor);
                XenoActorAttachChildToJoint(parent, actor, jointId);
            }
        }
        xrgObjectUpdateParts(actor);
        func_0028E788(actor);
    }
}

/* Clears resetFlags bits 0x20000 and 0x40000. */
void XenoActorClearResetBits(XenoActor *actor) {
    actor->resetFlags &= 0xFFFDFFFF;
    actor->resetFlags &= 0xFFFBFFFF;
}

typedef struct XenoKey {
    float frame;
    int value;
} XenoKey;

typedef struct XenoKeyList {
    int count;
    XenoKey keys[1];
} XenoKeyList;

/* For the key tables flagged 2 and 4 of a version 1.6+ offset entry, sets resetFlags 0x20000 (table 2) or 0x40000 (table 4)
 * when a key of that table lies in [frame, frame + speed) of state A. The tables follow one another; flag 1 skips the first. */
void func_0028FA28(XenoActor *actor) {
    TiOffsetEntry *entry;
    XenoKeyList *keyList;
    float *frameCursor;
    int *valueCursor;
    int hitValue;
    int i;
    int keyCountA;
    int keyCountB;

    entry = actor->motionKeys[0];
    if (entry == 0) {
        return;
    }
    if (entry->version < 1.6f) {
        return;
    }
    hitValue = 0;
    keyList = (XenoKeyList *) BYTE_OFFSET(entry, entry->keyTableOffset);
    frameCursor = &keyList->keys[0].frame;
    valueCursor = &keyList->keys[0].value;
    if (entry->tables.second.flags & 1) {
        keyList = (XenoKeyList *) &keyList->keys[keyList->count];
        frameCursor = &keyList->keys[0].frame;
        valueCursor = &keyList->keys[0].value;
    }
    if (entry->tables.second.flags & 2) {
        keyCountA = keyList->count;
        for (i = 0; i < keyCountA; i++) {
            if (actor->frame <= *frameCursor && *frameCursor < actor->frame + XenoActorStateA(actor)->speed) {
                hitValue = *valueCursor;
                break;
            }
            frameCursor = (float *) (valueCursor + 1);
            valueCursor += 2;
        }
        if (hitValue != 0) {
            actor->resetFlags |= 0x20000;
        }
        keyList = (XenoKeyList *) &keyList->keys[keyList->count];
        frameCursor = &keyList->keys[0].frame;
        valueCursor = &keyList->keys[0].value;
    }
    if (actor->motionKeys[0]->tables.second.flags & 4) {
        hitValue = 0;
        keyCountB = keyList->count;
        for (i = 0; i < keyCountB; i++) {
            if (actor->frame <= *frameCursor && *frameCursor < actor->frame + XenoActorStateA(actor)->speed) {
                hitValue = *valueCursor;
                break;
            }
            frameCursor = (float *) (valueCursor + 1);
            valueCursor += 2;
        }
        if (hitValue != 0) {
            actor->resetFlags |= 0x40000;
        }
        keyList = (XenoKeyList *) &keyList->keys[keyList->count];
        frameCursor = &keyList->keys[0].frame;
        valueCursor = &keyList->keys[0].value;
    }
}

void xglMatrixStackTrans(const Vector4 *vector);
void xglMatrixStackRotX(float angle);
void xglMatrixStackRotZ(float angle);
void xglMatrixStackScale(const Vector4 *vector);
void xglMatrixStackSave(Matrix4 matrix);
void xglMatrixInverse(Matrix4 *out, Matrix4 *in);
void xglVectorMulMat(Vector4 *dst, Matrix4 matrix, Vector4 *src);
void xglCurSetRotateZ(float angle);
void xglVectorAddXYZ(Vector4 *out, Vector4 *first, Vector4 *second);
void tiMRPackageAdvanceAnim(TiMRPackage *package);
void tiMRPackageAdvanceAnimUnwrapped(TiMRPackage *package);
void tiMRPackageAdvanceFaceAnim(TiMRPackage *package);
void tiMRPackageAdvanceFaceAnimUnwrapped(TiMRPackage *package);
void func_0028F1A8(XenoActor *actor);
void XenoActorShiftJoints(XenoActor *actor, int shiftDirection, int moveX, int moveY, int moveZ);

/* Advances the actor one frame: rebuilds its matrix stack, updates the joint rest rows and the root vector (vector70) from the
 * joint matrices, steps the motion of packages A and B, runs the sweep, fade and part-fade updates and recurses into the children. */
void func_0028FBA0(XenoActor *actor) {
    Matrix4 stackMatrix;
    Matrix4 inverseMatrix;
    Vector4 posDelta;
    Vector4 angleDelta;
    Vector4 angles;
    Vector4 jointDelta;
    float one;
    Vector4 *localPosition;
    float zero;
    unsigned char *subPack;
    XenoRsrcHeader *resourceHeader;
    int isActive;
    int hasSolver;
    XenoHrc *hrc;
    unsigned int i;
    Vector4 *previousPosition;
    Vector4 *position;
    XenoActor *child;
    XenoActor **childSlot;
    int remaining;

    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 1684);
    }
    hasSolver = 0;
    isActive = 1;
    actor->drawFlags &= 0xFDFFFFFF;
    resourceHeader = (XenoRsrcHeader *) actor->rsrc[XAct_Rsrc_MDL];
    XenoActorClearResetBits(actor);
    if (resourceHeader != 0) {
        subPack = BYTE_OFFSET(resourceHeader, resourceHeader->subPackOffset);
        hasSolver = *(int *) (subPack + 0xF8) != 0;
    }
    actor->animTime += actor->unmodeled_0ac;
    if (actor->pLocalMat == 0 || (actor->resetFlags & 0x2000)) {
        isActive = 0;
    } else if (actor->resetFlags & 0x8000) {
        if (actor->resetFlags & 0x10000) {
            isActive = 0;
        }
    }

    if (isActive) {
        XenoActorPushMatrix(actor);
        hrc = actor->pHrcData;
        if (hrc->jointRecordCount != 0) {
            if (actor->resetFlags & 0x1000) {
                XenoActorStateA(actor)->motionFlags |= 0x100;
            } else {
                XenoActorStateA(actor)->motionFlags &= ~0x100;
            }
            actor->resetFlags &= ~0x1000;
            position = &actor->position;
            previousPosition = &actor->previousPosition;
            xglMatrixStackUnit();
            xglMatrixStackTrans(position);
            xglMatrixStackRotZ(actor->rotation.z);
            xglMatrixStackRotY(actor->rotation.y);
            xglMatrixStackRotX(actor->rotation.x);
            xglMatrixStackScale(&actor->scale);
            xglMatrixStackSave(stackMatrix);
            xglMatrixInverse(&inverseMatrix, &stackMatrix);
            xglVectorMulMat(&posDelta, inverseMatrix, previousPosition);
            posDelta.x *= 0.15f;
            posDelta.y *= 0.15f;
            posDelta.z *= 0.15f;
            QuadwordCopy(&angles, &actor->rotation);
            while (angles.x < 0.0f) {
                angles.x = angles.x + 6.2831855f;
            }
            while (angles.y < 0.0f) {
                angles.y = angles.y + 6.2831855f;
            }
            while (angles.z < 0.0f) {
                angles.z = angles.z + 6.2831855f;
            }
            if ((actor->resetFlags & 0x800) == 0) {
                angleDelta.x = actor->angle[0] - angles.x;
                angleDelta.y = actor->angle[1] - angles.y;
                angleDelta.z = actor->angle[2] - angles.z;
                xglCurSetRotateZ(angleDelta.z);
                xglCurMulRotateY(angleDelta.y);
                xglCurMulRotateX(angleDelta.x);
                for (i = 0; i < actor->pHrcData->jointRecordCount; i++) {
                    xglVectorAddXYZ((Vector4 *) actor->jointRecords[i].rest,
                                    (Vector4 *) actor->jointRecords[i].rest, &posDelta);
                    xglCurApplyVector(&jointDelta, &actor->jointRecords[i].translation.vector);
                    jointDelta.x = (jointDelta.x - actor->jointRecords[i].translation.vector.x) * 0.3f;
                    jointDelta.y = (jointDelta.y - actor->jointRecords[i].translation.vector.y) * 0.3f;
                    jointDelta.z = (jointDelta.z - actor->jointRecords[i].translation.vector.z) * 0.3f;
                    Vu0AddVector(actor->jointRecords[i].rest, actor->jointRecords[i].rest, &jointDelta);
                }
            }
            QuadwordCopy(&actor->previousPosition, &actor->position);
            QuadwordCopy(actor->angle, &angles);
            actor->resetFlags &= ~0x800;
        }
        if (actor->resetFlags & 0x200) {
            XenoActorResetChannelFlags(actor);
            actor->resetFlags &= ~0x200;
        }
        tiMRStateSetPosition(XenoActorStateA(actor), actor->frame);
        tiMRStateSetPosition(XenoActorStateB(actor), actor->selectorRangeMin);
        XenoActorApplyRequestedMode(actor);
        if (actor->resetFlags & 0x400) {
            XenoActorShiftJoints(actor, 1, 1, 1, 1);
            actor->resetFlags &= ~0x400;
        }
        actor->vector70.x = actor->jointMatrices[1].m[3][0];
        actor->vector70.y = actor->jointMatrices[1].m[3][1];
        actor->vector70.z = actor->jointMatrices[1].m[3][2];
        actor->vector70.w = 1.0f;
        func_0028FA28(actor);
    } else {
        if (hasSolver && !(actor->resetFlags & 0x2000)) {
            tiMRStateSetPosition(XenoActorStateA(actor), actor->frame);
            tiMRStateSetPosition(XenoActorStateB(actor), actor->selectorRangeMin);
            XenoActorApplyRequestedMode(actor);
            actor->resetFlags &= ~0x200;
            /* kept: zero and one are loaded before the stores (decides the emitted order) */
            zero = 0.0f;
            one = 1.0f;
            actor->vector70.z = zero;
            actor->vector70.y = zero;
            actor->vector70.x = zero;
            actor->vector70.w = one;
        } else if (actor->jointMatrices != 0 && actor->pLocalMat != 0 && !(actor->resetFlags & 0x200)) {
            actor->vector70.x = actor->jointMatrices[1].m[3][0];
            actor->vector70.y = actor->jointMatrices[1].m[3][1];
            actor->vector70.z = actor->jointMatrices[1].m[3][2];
            actor->vector70.w = 1.0f;
        } else {
            /* kept: zero and one are loaded before the stores (decides the emitted order) */
            zero = 0.0f;
            one = 1.0f;
            actor->vector70.z = zero;
            actor->vector70.y = zero;
            actor->vector70.x = zero;
            actor->vector70.w = one;
        }
    }

    actor->localPosition = actor->position;
    if ((((actor->pHrcData && (actor->motionKeys[0] || actor->motionKeys[1])) || hasSolver) ||
         (actor->unmodeled_63c != 0)) &&
        !(actor->resetFlags & 0x2000)) {
        ((DoublewordVector4 *) &actor->localPosition)->words[0] =
            ((DoublewordVector4 *) &actor->vector70)->words[0];
        ((DoublewordVector4 *) &actor->localPosition)->words[1] =
            ((DoublewordVector4 *) &actor->vector70)->words[1];
        actor->localPosition.y = 0.0f;
        localPosition = &actor->localPosition;
        xglVectorScaleXYZ(&angleDelta, localPosition, 1.0f / actor->scale.x);
        angleDelta.w = 1.0f;
        xglVectorMulMat(localPosition, actor->localMatrix, &angleDelta);
        QuadwordCopy(&angleDelta, localPosition);
        ((DoublewordVector4 *) localPosition)->words[0] = ((DoublewordVector4 *) &angleDelta)->words[0];
        ((DoublewordVector4 *) &actor->localPosition)->words[1] =
            ((DoublewordVector4 *) &angleDelta)->words[1];
        if ((actor->resetFlags & 1) == 0) {
            if (actor->resetFlags & 2) {
                tiMRPackageAdvanceAnimUnwrapped((TiMRPackage *) XenoActorPackageB(actor));
            } else {
                tiMRPackageAdvanceAnim((TiMRPackage *) XenoActorPackageB(actor));
            }
            actor->frame = ((XenoMotionState *) XenoActorStateA(actor))->frame;
        }
    }
    if (actor->pHrcData && ((actor->motionKeys[2] || actor->motionKeys[3])) &&
        !(actor->resetFlags & 0x2000)) {
        if (!(actor->resetFlags & 4)) {
            if (actor->resetFlags & 8) {
                tiMRPackageAdvanceFaceAnimUnwrapped((TiMRPackage *) XenoActorPackageB(actor));
            } else {
                tiMRPackageAdvanceFaceAnim((TiMRPackage *) XenoActorPackageB(actor));
            }
            actor->selectorRangeMin = ((XenoMotionState *) XenoActorStateB(actor))->frame;
        }
    }

    func_0028ED20(actor);
    XenoActorUpdateDistanceFade(actor);
    func_0028F1A8(actor);
    func_0028F510(actor);
    childSlot = actor->children;
    remaining = 7;
    do {
        child = *childSlot;
        childSlot++;
        if (child != 0) {
            func_0028FBA0(child);
        }
        remaining--;
    } while (remaining >= 0);
}

/* One 0x30-byte item of the HRC table: a radius word and the ring data drawn with it. */
typedef struct XenoHrcItem {
    unsigned char unk_00[4];
    float radius;
    unsigned char unk_08[0x18];
    unsigned char ring[0x10];
} XenoHrcItem;

/* Draws each item of the HRC table at actor+0x630 (0x30 bytes each, from its dataOffset) at the item's weight through tiDrawCollisionDrawObjectRing. */
void XenoActorRefreshItems(XenoActor *actor) {
    XenoHrc *hrcData;
    unsigned int hrcItemIndex;
    XenoHrcItem *hrcItem;

    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 0x77D);
    }
    hrcData = actor->pHrcData;
    hrcItemIndex = 0;
    if (hrcData != 0) {
        hrcItem = (XenoHrcItem *) BYTE_OFFSET(hrcData, hrcData->dataOffset);
        if (hrcData->count != 0) {
            do {
                tiDrawCollisionDrawObjectRing(hrcItem->radius, hrcItem->ring,
                                              (const char *) xenoActorHrcItemLabel);
                hrcItemIndex++;
                hrcItem++;
            } while (hrcItemIndex < actor->pHrcData->count);
        }
    }
}

int tiMRPackageGetNodeMatrix(Vector4 *block, void *arg);
void xglMatrixMul(XenoMatrix *dst, XenoMatrix *a, XenoMatrix *b);

int XenoActorMulMatrix(XenoActor *actor, void *nodeKey, XenoMatrix *matrix) {
    if (tiMRPackageGetNodeMatrix(&actor->shadowB, nodeKey) == 0) {
        return 0;
    }
    if (actor->overrideMatrix != 0) {
        xglMatrixMul(matrix, matrix, actor->overrideMatrix);
    } else {
        xglMatrixMul(matrix, matrix, XenoActorLocalMatrix(actor));
    }
    return 1;
}

int tiMRPackageGetNodePoint(Vector4 *block, void *arg);

int XenoActorMulVector(XenoActor *actor, void *nodeKey, Vector4 *vector) {
    if (tiMRPackageGetNodePoint(&actor->shadowB, nodeKey) == 0) {
        return 0;
    }
    if (actor->overrideMatrix != 0) {
        xglVectorMulMat(vector, actor->overrideMatrix, vector);
    } else {
        xglVectorMulMat(vector, actor->localMatrix, vector);
    }
    return 1;
}

void xglMatrixStackLoad(Matrix4 matrix);
void xglMatrixStackMul(Matrix4 matrix);

/* Builds the actor transform on the matrix stack from its parent (or from itself), saves it in localMatrix and concatenates
 * the override matrix; a slot of 2 or more also multiplies by the parent's joint matrix and the pack's joint matrix. */
void XenoActorPushMatrix(XenoActor *actor) {
    XenoActor *transformOrigin;
    PxyModelHeader *pack;

    transformOrigin = actor->parent;
    xglMatrixStackUnit();
    if (transformOrigin == 0) {
        transformOrigin = actor;
    }
    xglMatrixStackTrans(&transformOrigin->position);
    xglMatrixStackRotZ(transformOrigin->rotation.z);
    xglMatrixStackRotY(transformOrigin->rotation.y);
    xglMatrixStackRotX(transformOrigin->rotation.x);
    xglMatrixStackScale(&transformOrigin->scale);
    xglMatrixStackTrans(&transformOrigin->vector60);
    xglMatrixStackSave(actor->localMatrix);
    if (actor->overrideMatrix != 0) {
        xglMatrixMul(XenoActorLocalMatrix(actor), XenoActorLocalMatrix(actor), actor->overrideMatrix);
    }
    if (XenoActorSlotIndex(actor) >= 2 && actor->parent != 0 && actor->parent->jointMatrices != 0) {
        pack = XenoActorModelPack(actor->parent);
        xglMatrixStackLoad(actor->localMatrix);
        xglMatrixStackMul(actor->parent->jointMatrices[XenoActorSlotIndex(actor)].m);
        xglMatrixStackMul(((XenoMatrix *)(BYTE_OFFSET(pack, pack->jointMatrixOffset)))[XenoActorSlotIndex(actor) - 2].m);
        xglMatrixStackSave(actor->localMatrix);
    }
}

void tiMRPackageSetFirstWord(TiMRPackage *pMRPackage, int value);

/* Sets the first word of package B (shadowB) of the actor. */
void XenoActorSetFirstWord(XenoActor *actor, int value) {
    tiMRPackageSetFirstWord(XenoActorPackageB(actor), value);
}

void tiMRPackageSetVectorUniform(TiMRPackage *pMRPackage, float value);

/* Sets the uniform scale of package B (shadowB) of the actor to value. */
void XenoActorSetVectorUniform(XenoActor *actor, float value) {
    tiMRPackageSetVectorUniform(XenoActorPackageB(actor), value);
}

void tiMRPackageSetVector(TiMRPackage *pMRPackage, float x, float y, float z);

/* Sets the scale vector of package B (shadowB) of the actor. */
void XenoActorSetVector(XenoActor *actor, float x, float y, float z) {
    tiMRPackageSetVector(XenoActorPackageB(actor), x, y, z);
}

void pxySetClipPlaneWithAngle(Vector4 *plane, Vector4 *angle, Vector4 *rotation);
void pxyAddClipPlanePair(Vector4 *plane, Vector4 *angle);
void pxySetClipPlaneMasked(Vector4 *plane, Vector4 *angle, int maskedPlaneCount, float x, float y, float z, u32 *planeMask);
void xenoActorLightBindActor(XenoActor *actor, unsigned char *data);
void tiDrawJointDrawActor(XenoActor *actor, XenoMatrix *joints, XenoMatrix *localMatrix);
void pxySetShadowMode(int mode, float a, float b, float c);
void pxySetShadowOffset(float x, float y);
void pxySetPlaneParams(float a, float b);
void pxySetJointMatrices(XenoMatrix *joints, XenoMatrix *global);
void pxySetMotionGlobalMatrices(XenoMatrix *global);
void nmlModelSetFogDist(float fogNear, float fogFar, float fogMin, float fogMax);
void nmlModelSetFogCol(void *color);
void nmlModelSetStoredFlag(XglLightSet *light);
void nmlModelSetScale(const Vector4 *scale);
void nmlModelSetSortOffset(float value);
void nmlModelSetCurrentPtr(void *visibility);
void nmlModelSetTransparency(float value);
void nmlModelSetStencil(int value);
void nmlModelSetZwrite(int value);
void nmlModelSetFlagBit40(void);
void nmlModelSetFlagBit80000(void);
void nmlModelSetFlagBit200000(void);
void nmlModelSetDrawMatrix(float matrix[4][4]);
void nmlModelSetTexture(void *texture);
void nmlModelSetStoredMode(void *mode);
void *xglPacketReserve(int size);
void pxySetModelPosition(Vector4 *position);
void pxySetAnimTime(float value);
void pxyAddRenderLevel(int level);
int pxySubmitModel(PxyModelHeader *pack);
void pxyStateSetWord0(unsigned char *block);
void pxySetLightPtr(void *light);
void pxyAbortModel(void);
void pxyEnableRenderFlag10000(void);
void pxyEnableRenderFlag20000(void);
void pxyEnableRenderFlag40000(void);
void pxyFreezeAnimation(void);
int pxyIsModelHidden(void);
void pxyStateSetFlag3E4Bit3(void);
void pxySetStateFlag4(void);
void pxyRenderStatusSetBit10(void);
void tiMotionUpdateVisibility(TiMRPackage *pMRPack, unsigned char *pVisible);

/* Draws one actor: sets the alpha and distance fade of its parts and shadow, then the joint matrices, focus and clip planes,
 * submits its model pack and draws its children. Returns early when the alpha reaches zero or the record is not a pxy model. */
void func_00290590(XenoActor *actor) {
    int keepDepthWrite;
    int renderLevel;
    float drawAlpha;
    float distanceFade;
    float alphaFactor;
    PxyModelHeader *pack;
    PxyModelHeader *submitPack;
    XenoMatrix *focusMatrix;
    XenoActor *child;
    unsigned char *visibility;
    XenoMatrix *localMatrix;
    int i;

    keepDepthWrite = 0;
    drawAlpha = 1.0f;
    distanceFade = 1.0f;
    alphaFactor = 1.0f;

    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 2061);
    }
    {
        int flags;

        flags = actor->drawFlags & ~0x20000000;
        actor->drawFlags = flags;
        if (flags & 0x6) {
            actor->drawFlags = flags & ~0x2;
            return;
        }
    }
    XenoActorPushMatrix(actor);
    if (actor->jointMatrices != 0 && (actor->attr & 0x2)) {
        if (actor->pHrcData == 0) {
            assertFailed(D_0053FA10, D_0053F910, 2079);
        }
        if (actor->jointMatrices == 0) {
            assertFailed(D_0053FA30, D_0053F910, 2080);
        }
        tiDrawJointDrawActor(actor, actor->jointMatrices, XenoActorLocalMatrix(actor));
        if (actor->attr & 0x4) {
            XenoActorRefreshItems(actor);
        }
    }
    if (actor != 0 && (pack = XenoActorModelPack(actor)) != 0 && (*(u64 *) pack & 0xFFFFFF) == XENO_PXY_TAG) {
        localMatrix = XenoActorLocalMatrix(actor);
        nmlModelSetDrawMatrix(localMatrix->m);
        nmlModelSetScale(&actor->scale);
        if (((unsigned char *) &actor->sourceBlock)[0] != 0xFF) {
            pxyStateSetWord0((unsigned char *) &actor->sourceBlock);
        }
        if (actor->parent != 0) {
            pxySetLightPtr(XenoActorModelPack(actor->parent));
            if (actor->parent->drawFlags & 0x08008000) {
                if (actor->parent->alphaScale < 1.0f) {
                    drawAlpha = actor->parent->alphaScale;
                    keepDepthWrite = 1;
                    if (drawAlpha <= 0.0f) {
                        pxyAbortModel();
                        return;
                    }
                }
            }
        } else {
            if (actor->drawFlags & 0x8) {
                xenoActorLightBindActor(actor, (unsigned char *) &actor->localPosition);
                nmlModelSetStoredFlag((XglLightSet *) &actor->light);
                if (actor->light.intensity > 0.0f) {
                    actor->drawFlags |= 0x20;
                } else {
                    actor->drawFlags &= ~0x20;
                }
                if (actor->drawFlags & 0x20) {
                    nmlModelSetFlagBit40();
                }
            }
            if (actor->drawFlags & 0x200000) {
                nmlModelSetFlagBit80000();
            }
            if (actor->drawFlags & 0x08008000) {
                if (actor->alphaScale < 1.0f) {
                    drawAlpha = actor->alphaScale;
                    keepDepthWrite = 1;
                    if (drawAlpha <= 0.0f) {
                        pxyAbortModel();
                        return;
                    }
                }
            }
        }
        if (actor->drawFlags & 0x1) {
            if (D_00551138 == 0) {
                nmlModelSetFogCol(&actor->colorBlock);
                nmlModelSetFogDist(actor->color[0], actor->color[1], actor->color[2], actor->color[3]);
            }
        }
        if (actor->drawFlags & 0x30000) {
            int *rangeEntry;

            rangeEntry = (int *) ((unsigned char *) pack + pack->rangeOffset);
            if (rangeEntry[6] != 0) {
                keepDepthWrite = 1;
            }
            if (actor->drawFlags & 0x20000) {
                distanceFade = actor->unmodeled_098;
            }
            if (actor->drawFlags & 0x10000) {
                alphaFactor = actor->alpha;
            }
        }
        drawAlpha = drawAlpha * distanceFade * alphaFactor;
        if (drawAlpha <= 0.0f) {
            pxyAbortModel();
            return;
        }
        if (drawAlpha < 1.0f) {
            nmlModelSetStencil(1);
            if (keepDepthWrite != 0) {
                nmlModelSetZwrite(1);
            }
            nmlModelSetTransparency(drawAlpha);
        }
        if (actor->drawFlags & 0x400000) {
            pxyEnableRenderFlag10000();
        }
        visibility = (unsigned char *) actor->visibility;
        if (actor->drawFlags & 0x1000000) {
            pxyEnableRenderFlag20000();
        }
        nmlModelSetCurrentPtr(visibility);
        nmlModelSetSortOffset(actor->unmodeled_0fc);
        {
            Vector4 modelPosition;

            modelPosition = actor->vector70;
            modelPosition.y = modelPosition.y + actor->unmodeled_118;
            pxySetModelPosition(&modelPosition);
        }
        if (actor->resetFlags & 0x80) {
            nmlModelSetFlagBit200000();
        }
        if (actor->drawFlags & 0x200) {
            pxyFreezeAnimation();
        }
        if (actor->pLocalMat != 0) {
            actor->unmodeled_124 = actor->vector70.y;
            actor->unmodeled_128 = ((XenoMatrix *) actor->pLocalMat)->m[3][1] - 0.5f;
        }
        if (0.0f < actor->unmodeled_0a0 * actor->unmodeled_13c &&
            ((actor->drawFlags & 0x4000) == 0 || 0.7f <= actor->unmodeled_098)) {
            switch (actor->unmodeled_09c) {
            case 1:
                pxySetShadowMode(1, actor->unmodeled_0a0 * actor->unmodeled_13c, actor->unmodeled_0f8,
                                 actor->unmodeled_12c);
                if (actor->shadowPlaneA != 0.0f || actor->shadowPlaneB != 0.0f) {
                    pxySetPlaneParams(actor->shadowPlaneA, actor->shadowPlaneB);
                } else {
                    float planeScale;

                    planeScale = 1.0f;
                    if (3.0f <= pack->sphere.w) {
                        planeScale = 5.0f;
                    }
                    pxySetPlaneParams(actor->unmodeled_124 * planeScale, actor->unmodeled_128 * planeScale);
                }
                break;
            case 9:
                pxySetShadowMode(5, actor->unmodeled_0a0 * actor->unmodeled_13c, actor->unmodeled_0f8,
                                 actor->unmodeled_12c);
                break;
            case 8:
                pxySetShadowMode(4, actor->unmodeled_0a0 * actor->unmodeled_13c, actor->unmodeled_0f8,
                                 actor->unmodeled_12c);
                pxySetPlaneParams(actor->shadowPlaneA, actor->shadowPlaneB);
                break;
            case 2:
                pxySetShadowMode(2, actor->unmodeled_0a0 * actor->unmodeled_13c, actor->unmodeled_0f8,
                                 actor->unmodeled_12c);
                break;
            case 3:
                pxySetShadowMode(3, actor->unmodeled_0a0 * actor->unmodeled_13c, actor->unmodeled_0f8,
                                 actor->unmodeled_12c);
                break;
            default:
                break;
            }
        }
        if (actor->pHrcData != 0) {
            XenoHrc *hrc;
            PxyModelHeader *hrcPack;

            hrcPack = XenoActorModelPack(actor);
            hrc = actor->pHrcData;
            if (hrc->numTransform - 1 < (unsigned int) hrcPack->nJointMatrix) {
                assertFailed(D_0053FA50, D_0053F910, 2327);
            }
            if (hrcPack->nJointMatrix != 0) {
                XenoMatrix *packet;
                XenoMatrix *srcMatrices;

                packet = (XenoMatrix *) xglPacketReserve(hrcPack->nJointMatrix * 4);
                srcMatrices = (XenoMatrix *) ((unsigned char *) hrcPack + hrcPack->jointMatrixOffset);
                for (i = 0; i < hrcPack->nJointMatrix; i++) {
                    xglMatrixMul(packet + i, actor->jointMatrices + i + 2, srcMatrices + i);
                }
                pxySetJointMatrices(packet, actor->jointMatrices + 2);
                pxySetMotionGlobalMatrices(actor->jointMatrices + 2);
            }
            if (actor->attr & 0x4) {
                XenoActorRefreshItems(actor);
            }
            tiMotionUpdateVisibility(XenoActorPackageB(actor), visibility);
            if ((actor->drawFlags & 0x100) == 0) {
                if (actor->pHrcData->focus == 0) {
                    actor->focusX = 0.0f;
                    actor->focusY = 0.0f;
                } else {
                    if (actor->pHrcData->flags & 0x4) {
                        focusMatrix =
                            (XenoMatrix *) ((unsigned char *) actor->focusMatrices +
                                            ((actor->pHrcData->leadCountA + actor->pHrcData->leadCountB +
                                              actor->pHrcData->leadCountC)
                                             << 6));
                        actor->drawFlags |= 0x40;
                        actor->focusX = focusMatrix->m[3][2];
                        actor->focusY = focusMatrix->m[3][1];
                    } else {
                        actor->focusX = 0.0f;
                        actor->focusY = 0.0f;
                    }
                }
            }
        }
        if (actor->rsrc[1] != 0) {
            nmlModelSetTexture((void *) actor->rsrc[1]);
        }
        if ((actor->drawFlags & 0x141801C0) != 0 || actor->shadowCount != 0) {
            if (actor->drawFlags & 0x4000000) {
                pxyEnableRenderFlag40000();
            }
            if (actor->drawFlags & 0x140) {
                pxySetShadowOffset(actor->focusX, actor->focusY);
                actor->drawFlags &= ~0x40;
                actor->drawFlags &= ~0x100;
            }
            if (actor->drawFlags & 0x80) {
                pxySetShadowOffset(actor->unmodeled_0f8, actor->unmodeled_0fc);
            }
            if (actor->drawFlags & 0x80000) {
                nmlModelSetStencil(1);
                nmlModelSetZwrite(1);
                nmlModelSetTransparency(actor->alpha);
                pxySetClipPlaneWithAngle(&actor->clipPlaneA, &actor->clipPlaneB,
                                         &actor->clipRotation);
                actor->drawFlags &= ~0x80000;
            } else if (actor->drawFlags & 0x100000) {
                pxyAddClipPlanePair(&actor->clipPlaneA, &actor->clipPlaneB);
                pxyAddClipPlanePair(&actor->clipPlaneSecondA, &actor->clipPlaneSecondB);
                actor->drawFlags &= ~0x100000;
            }
            if (actor->shadowCount != 0) {
                if (pack->flags & 0x2000) {
                    unsigned char *geometry;
                    int geometryIndex;

                    geometry = (unsigned char *) pack + pack->geometryOffset;
                    memset(actor->geometryMask, 0, sizeof(actor->geometryMask));
                    for (geometryIndex = 0; geometryIndex < pack->geometryCount; geometryIndex++) {
                        if (*(u32 *) (geometry + 0x20) & 0x100000) {
                            actor->geometryMask[geometryIndex >> 5] |= 1 << (geometryIndex & 0x1F);
                        }
                        geometry += 0x70;
                    }
                }
                pxySetClipPlaneMasked(&actor->clipPlaneA, &actor->clipPlaneB, actor->shadowCount,
                                      actor->shadowValue, actor->clipPlaneScale, actor->shadowValue3,
                                      actor->geometryMask);
            }
            if (actor->drawFlags & 0x10000000) {
                pxyRenderStatusSetBit10();
            }
        }
        renderLevel = actor->renderLevel;
        if (actor->drawFlags & 0x40000) {
            renderLevel = renderLevel | 0x2;
        }
        submitPack = XenoActorModelPack(actor);
        if (actor->drawFlags & 0x800) {
            pxySetStateFlag4();
        }
        if (actor->drawFlags & 0x1000) {
            pxyStateSetFlag3E4Bit3();
        }
        if (actor->drawFlags & 0x2000) {
            pxyStateSetDirty();
            renderLevel = renderLevel | 0x40;
        }
        if ((actor->drawFlags & 0x80000000) != 0) {
            pxyForceCameraVisibleSet();
        }
        pxySetAnimTime(actor->animTime);
        pxyAddRenderLevel(renderLevel);
        pxySubmitModel(submitPack);
        if (pxyIsModelHidden() != 0) {
            if ((actor->drawFlags & 0x80000000) == 0) {
                actor->resetFlags |= 0x10000;
            }
        } else {
            actor->resetFlags &= ~0x10000;
        }
        if (submitPack->subPackOffset != 0) {
            pxySetLightPtr(submitPack);
            nmlModelSetDrawMatrix(localMatrix->m);
            if (actor->drawFlags & 0x1) {
                if (D_00551138 == 0) {
                    nmlModelSetFogCol(&actor->colorBlock);
                    nmlModelSetFogDist(actor->color[0], actor->color[1], actor->color[2], actor->color[3]);
                }
            }
            if (actor->drawFlags & 0x8) {
                nmlModelSetStoredFlag((XglLightSet *) &actor->light);
            }
            if (actor->rsrc[1] != 0) {
                nmlModelSetTexture((void *) actor->rsrc[1]);
            }
            if (actor->drawFlags & 0x10000) {
                nmlModelSetStencil(1);
                nmlModelSetZwrite(1);
                nmlModelSetTransparency(actor->alpha);
                if (actor->alpha <= 0.0f) {
                    pxyAbortModel();
                    return;
                }
            } else if (actor->drawFlags & 0x40000000) {
                nmlModelSetStoredMode(actor->partAlpha);
                nmlModelSetTransparency(1.0f);
            }
            nmlModelSetCurrentPtr(actor->subVisibility);
            pxySetAnimTime(actor->animTime);
            pxyAddRenderLevel(renderLevel);
            pxySubmitModel((PxyModelHeader *) ((unsigned char *) submitPack + submitPack->subPackOffset));
        }
    }
    for (i = 0; i < 8; i++) {
        child = actor->children[i];
        if (child != 0) {
            func_00290590(child);
        }
    }
}

/* Sets the shadow plane parameters (shadowPlaneA, shadowPlaneB) of every active record. */
void XenoActorSetShadowPlanes(float planeA, float planeB) {
    int i;

    for (i = 0; i < XenoActorPoolCount; i++) {
        XenoActor *actor = ((XenoActor **) XenoActorActiveTable)[i];
        if (actor != 0) {
            actor->shadowPlaneA = planeA;
            actor->shadowPlaneB = planeB;
        }
    }
}

/* XenoActorReleaseAll: releases every record in the active table. */
void XenoActorReleaseAll(void) {
    int activeIndex;
    XenoActor *activeRecord;

    activeIndex = 0;
    if (XenoActorPoolCount > 0) {
        do {
            activeRecord = XenoActorActiveTable[activeIndex];
            activeIndex += 1;
            if (activeRecord != 0) {
                XenoActorRelease(activeRecord);
            }
        } while (activeIndex < XenoActorPoolCount);
    }
}

/* Per-frame update of the active records: func_0028F8C8 for every live record without drawFlags 0x400, then, unless the hold
 * flag is set, func_0028FBA0 for every live root record (no parent) without drawFlags 0x400. */
void func_002911C0(void) {
    XenoActor *actor;
    int i;

    i = 0;
    if (XenoActorPoolCount > 0) {
        do {
            actor = XenoActorActiveTable[i];
            i++;
            if (actor != 0 && !(actor->attr & 0x8) && (actor->drawFlags & 0x400) == 0) {
                func_0028F8C8(actor);
            }
        } while (i < XenoActorPoolCount);
    }
    if (XenoActorHoldFlag == 0) {
        i = 0;
        if (XenoActorPoolCount > 0) {
            do {
                actor = XenoActorActiveTable[i];
                i++;
                if (actor != 0 && !(actor->attr & 0x8) && !(actor->drawFlags & 0x400) && !actor->parent) {
                    func_0028FBA0(actor);
                }
            } while (i < XenoActorPoolCount);
        }
    }
}

void ACT_DrawShadowBegin(void);
void ACT_DrawShadowEnd(void);
void func_0028D2C8(XenoActor *actor);

/* Draws the root records of the active table (func_00290590), then their shadows when one has shadow mode 6 or 7
 * (ACT_DrawShadowBegin and ACT_DrawShadowEnd around func_0028D2C8). Clears D_00551138 at the end. */
void func_002912B0(void) {
    int i;
    int drawShadows;
    XenoActor *actor;

    drawShadows = 0;
    pxyAbortModel();
    for (i = 0; i < XenoActorPoolCount; i++) {
        actor = ((XenoActor **) XenoActorActiveTable)[i];
        if (actor != 0 && !(actor->attr & 0x8) && actor->parent == 0) {
            func_00290590(actor);
            if (0.0f < actor->unmodeled_0a0 * actor->unmodeled_13c) {
                if ((unsigned short) (actor->unmodeled_09c - 6) < 2) {
                    drawShadows = 1;
                }
            }
        }
    }
    if (drawShadows) {
        ACT_DrawShadowBegin();
        for (i = 0; i < XenoActorPoolCount; i++) {
            actor = ((XenoActor **) XenoActorActiveTable)[i];
            if (actor != 0 && !(actor->attr & 0x8)) {
                func_0028D2C8(actor);
            }
        }
        ACT_DrawShadowEnd();
    }
    D_00551138 = 0;
}

/* Returns the index of the first geometry entry (112 bytes each, from the model pack's geometryOffset) whose name matches partName; -1 when none matches or the record has no pxy model. */
int XenoActorFindPart(XenoActor *actor, const char *partName) {
    PxyModelHeader *partPack;
    unsigned char *partGeometryEntry;
    int i;

    if (actor != 0 && partName != 0) {
        partPack = XenoActorModelPack(actor);
        if (partPack != 0 && (*(u64 *)partPack & 0xFFFFFF) == XENO_PXY_TAG) {
            partGeometryEntry = BYTE_OFFSET(partPack, partPack->geometryOffset);
            i = 0;
            if (partPack->geometryCount > 0) {
                for (; i < partPack->geometryCount; i++) {
                    if (strcmp(partGeometryEntry, partName) == 0) {
                        return i;
                    }
                    partGeometryEntry += 112;
                }
            }
        }
    }
    return -1;
}

int XenoActorHidePart(XenoActor *actor, const char *partName) {
    PxyModelHeader *pack;
    PxyModelHeader *subPack;
    unsigned char *geom;
    unsigned char *subGeom;
    int i;

    if (actor != 0 && partName != 0 && (pack = XenoActorModelPack(actor)) != 0 && (*(u64 *)pack & 0xFFFFFF) == XENO_PXY_TAG) {
        geom = BYTE_OFFSET(pack, pack->geometryOffset);
        if (pack->subPackOffset != 0) {
            subPack = (PxyModelHeader *)BYTE_OFFSET(pack, pack->subPackOffset);
            subGeom = BYTE_OFFSET(subPack, subPack->geometryOffset);
            for (i = 0; i < subPack->geometryCount; i++) {
                if (strcmp(subGeom, partName) == 0) {
                    actor->subVisibility[i >> 5] |= 1 << (i & 31);
                    return 1;
                }
                subGeom += 112;
            }
        }
        for (i = 0; i < pack->geometryCount; i++) {
            if (strcmp(geom, partName) == 0) {
                actor->visibility[i >> 5] |= 1 << (i & 31);
                return 1;
            }
            geom += 112;
        }
    }
    return 0;
}

int XenoActorShowPart(XenoActor *actor, const char *partName) {
    PxyModelHeader *pack;
    PxyModelHeader *subPack;
    unsigned char *geom;
    unsigned char *subGeom;
    int i;

    if (actor != 0 && partName != 0 && (pack = XenoActorModelPack(actor)) != 0 && (*(u64 *)pack & 0xFFFFFF) == XENO_PXY_TAG) {
        geom = BYTE_OFFSET(pack, pack->geometryOffset);
        if (pack->subPackOffset != 0) {
            subPack = (PxyModelHeader *)BYTE_OFFSET(pack, pack->subPackOffset);
            subGeom = BYTE_OFFSET(subPack, subPack->geometryOffset);
            for (i = 0; i < subPack->geometryCount; i++) {
                if (strcmp(subGeom, partName) == 0) {
                    actor->subVisibility[i >> 5] &= ~(1 << (i & 31));
                    return 1;
                }
                subGeom += 112;
            }
        }
        for (i = 0; i < pack->geometryCount; i++) {
            if (strcmp(geom, partName) == 0) {
                actor->visibility[i >> 5] &= ~(1 << (i & 31));
                return 1;
            }
            geom += 112;
        }
    }
    return 0;
}

void XenoActorRequestJointShift(XenoActor *actor) {
    actor->resetFlags |= 0x400;
}

void XenoActorShiftJoints(XenoActor *actor, int shiftDirection, int moveX, int moveY, int moveZ) {
    XenoHrc *hrcData;
    XenoJointRecord *jointRecordBase;
    u32 i;

    hrcData = actor->pHrcData;
    if (hrcData == 0) {
        return;
    }
    if (shiftDirection > 0) {
        for (i = 0; i < hrcData->jointRecordCount; i++) {
            if (moveX) {
                jointRecordBase = actor->jointRecords;
                jointRecordBase[i].translation.vector.x += actor->vector70.x;
            }
            if (moveY) {
                jointRecordBase = actor->jointRecords;
                jointRecordBase[i].translation.vector.y += actor->vector70.y;
            }
            if (moveZ) {
                jointRecordBase = actor->jointRecords;
                jointRecordBase[i].translation.vector.z += actor->vector70.z;
            }
        }
    } else {
        for (i = 0; i < hrcData->jointRecordCount; i++) {
            if (moveX) {
                jointRecordBase = actor->jointRecords;
                jointRecordBase[i].translation.vector.x -= actor->vector70.x;
            }
            if (moveY) {
                jointRecordBase = actor->jointRecords;
                jointRecordBase[i].translation.vector.y -= actor->vector70.y;
            }
            if (moveZ) {
                jointRecordBase = actor->jointRecords;
                jointRecordBase[i].translation.vector.z -= actor->vector70.z;
            }
        }
    }
}

/* Resets the solver bodies of the actor's package from the hierarchy dynamics: runs XenoActorWrapRotation, then for each dynamics
 * body copies its position to the solver body's position and previous position and sets its accumulator to (0, 0, 0, 1). */
void XenoActorResetSolverBodies(XenoActor *actor) {
    TiMRPackage *package;
    TiHrcDynamics *dynamics;
    TiSolverState *solverBody;
    TiCollEntry *collEntries;
    unsigned int i;
    AlignedVector4 unitVector;

    package = XenoActorPackageB(actor);
    if (package->hrcData == 0) {
        return;
    }
    dynamics = (TiHrcDynamics *) BYTE_OFFSET(package->hrcData, package->hrcData->dynamicsOffset);
    solverBody = package->dynMat;
    XenoActorWrapRotation(actor);
    if (solverBody == 0) {
        return;
    }
    for (i = 0; i < package->hrcData->dynamicsCount; i++) {
        memset(&unitVector, 0, sizeof(unitVector));
        unitVector.w = 1.0f;
        QuadwordCopy(&solverBody[i].position, &dynamics->bodyPosition);
        QuadwordCopy(solverBody[i].previous_position, &dynamics->bodyPosition);
        QuadwordCopy(&solverBody[i].accumulator, &unitVector);
        collEntries = dynamics->entries;
        dynamics = (TiHrcDynamics *) BYTE_OFFSET(collEntries,
                               (dynamics->sphereCount + dynamics->matrixCount + dynamics->capsuleCount) *
                                   sizeof(TiCollEntry));
    }
}

/* Copies position to previousPosition and rotation to angle, wraps the three angles into [0, 2*pi) and sets XENO_FLAG_SKIP_DELTA. */
void XenoActorWrapRotation(XenoActor *actor) {
    QuadwordCopy(&actor->previousPosition, &actor->position);
    QuadwordCopy(actor->angle, &actor->rotation);
    while (actor->angle[0] < 0.0f) {
        actor->angle[0] += 6.2831855f;
    }
    while (actor->angle[1] < 0.0f) {
        actor->angle[1] += 6.2831855f;
    }
    while (actor->angle[2] < 0.0f) {
        actor->angle[2] += 6.2831855f;
    }
    actor->resetFlags |= XENO_FLAG_SKIP_DELTA;
}

/* Moves the actor to its transformed position on the selected axes (moveX, moveY, moveZ) and shifts every joint record
 * back by the actor's offset on those axes. */
void XenoActorApplyRootOffset(XenoActor *actor, int moveX, int moveY, int moveZ) {
    Vector4 point;
    XenoHrc *hrcData;
    XenoJointRecord *jointRecordBase;
    u32 i;

    hrcData = actor->pHrcData;
    XenoActorPushMatrix(actor);
    xglCurMatrixSet(actor->localMatrix);
    xglCurApplyVector(&point, &actor->vector70);
    if (moveX) {
        actor->position.x = point.x;
    }
    if (moveY) {
        actor->position.y = point.y;
    }
    if (moveZ) {
        actor->position.z = point.z;
    }
    for (i = 0; i < hrcData->jointRecordCount; i++) {
        if (moveX) {
            jointRecordBase = actor->jointRecords;
            jointRecordBase[i].translation.vector.x -= actor->vector70.x;
        }
        if (moveY) {
            jointRecordBase = actor->jointRecords;
            jointRecordBase[i].translation.vector.y -= actor->vector70.y;
        }
        if (moveZ) {
            jointRecordBase = actor->jointRecords;
            jointRecordBase[i].translation.vector.z -= actor->vector70.z;
        }
    }
}

/* Sets bit 0x200 of state A. */
void func_00291BC0(XenoActor *actor) {
    tiWordSetBits(XenoActorStateA(actor), 512);
}

/* Sets flag 0x10 on the first state, copies the target into the state at +0x590 and shifts the point at +0x5B0 into +0x5A0;
 * with resetFlags bit 0x100, draws the point's axes at 1.5. */
void XenoActorSetFocusTarget(XenoActor *actor, Vector4 *focusPoint) {
    f32 matrix[4][4];

    tiWordSetBits(XenoActorStateA(actor), 16);
    QuadwordCopy(XenoActorFocusVector(actor), focusPoint);
    QuadwordCopy(&actor->focusCopy, &actor->focusSource);
    if (actor->resetFlags & 0x100) {
        xglCurSetTranslate(XenoActorFocusVector(actor));
        xglCurMatrixGet(matrix);
        tiDrawJointDrawAxes(matrix, 1.5f);
    }
}

/* Sets the node index that the aim solver of package B targets (TiMRPackage.targetNode, read by TiMotionSolver). */
void XenoActorSetAimTargetNode(XenoActor *actor, int value) {
    XenoActorPackageB(actor)->targetNode = value;
}

/* Reads the two bounds of entry idx of the slot's range table as ints; 0 when the table or entry is missing or the bounds are inverted. */
int XenoActorGetSlotRange(XenoActor *actor, int motionSlot, unsigned int motionRangeIndex, int *motionRangeStart, int *motionRangeEnd) {
    OffsetTable *motionTable;
    TiOffsetEntry *motionRangeEntry;

    if (actor == 0) {
        assertFailed(D_0053F9A8, D_0053F910, 2988);
    }
    motionTable = XenoActorSlotTable(actor, motionSlot);
    if (motionTable == 0) {
        return 0;
    }
    if (motionRangeIndex < motionTable->count) {
        motionRangeEntry = (TiOffsetEntry *)BYTE_OFFSET(motionTable, *(motionTable->entryOffsets + motionRangeIndex));
        if (!(motionRangeEntry->rangeMin > motionRangeEntry->rangeMax)) {
            *motionRangeStart = motionRangeEntry->rangeMin;
            *motionRangeEnd = motionRangeEntry->rangeMax;
            return 1;
        }
    }
    return 0;
}

/* XenoActorGetPoolCount: returns the pool count XenoActorPoolCount. */
int XenoActorGetPoolCount(void) {
    return XenoActorPoolCount;
}

/* Calls XenoActorPushMatrix with the actor and vector, sets the matrix at +0xB0 and applies it to the vector through +0x70. */
void XenoActorTransformOffset(XenoActor *actor, Vector4 *vector) {
    XenoActorPushMatrix(actor);
    xglCurMatrixSet(&actor->localMatrix);
    xglCurApplyVector(vector, &actor->vector70);
}

/* Scaffold .bss items of this TU as objects; each run of items that starts off an 8-byte boundary is one object. */
unsigned char XenoActorDefaultPool[60896];
static unsigned char D_00780060[1952];
static unsigned char D_00780800[2048];
static unsigned char D_00781000[25720];
static unsigned char D_00787478[37768];
static unsigned char D_00790800[28784];
static unsigned char D_00797870[36752];
static unsigned char D_007A0800[29312];
XenoActor *D_007A7A80[128];
unsigned char XenoActorHeapMemory[35712];
static unsigned char D_007B0800[65536];
static unsigned char D_007C0800[65536];
static unsigned char D_007D0800[65536];
static unsigned char D_007E0800[29824];

int xenoActorHrcItemLabel[] = { 96, 170, 96, 255 };

XenoActor *XenoActorPool = (XenoActor *) XenoActorDefaultPool;

XenoActor **XenoActorActiveTable = D_007A7A80;

int XenoActorHoldFlag = 0;

int D_00551138 = 0;

float XenoActorFadeDistanceScale = 1.0f;

/* Strings of short names the original keeps in .sdata: no reader here, so each 4-byte word is its own int. */
int D_00551140 = 7233896;

int D_00551144 = 0;

int D_00551148 = 30840;

int D_0055114C = 0;

int D_00551150 = 26466;

int D_00551154 = 0;

int D_00551158 = 7106403;

int D_0055115C = 0;

int D_00551160 = 31090;

int D_00551164 = 0;

int D_00551168 = 30834;

int D_0055116C = 0;

int D_00551170 = 31329;

int D_00551174 = 0;

int D_00551178 = 31073;

int D_0055117C = 0;

int D_00551180 = 30817;
