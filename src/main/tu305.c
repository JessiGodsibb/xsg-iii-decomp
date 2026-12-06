#include "common.h"
#include "shared.h"

/* One value of the scratchpad block at 0x70000000 (the effect work area). */
#define SEF_SCRATCHPAD(type, offset) (*(type *) (0x70000000 + (offset)))

float atan2f(float y, float x);

/* Turns currentAngle toward the heading of (deltaX, deltaY) by at most maxStep, the short way round the circle.
   Returns the heading itself when one step reaches it. Returns currentAngle unchanged when the delta is zero. */
float angleTurnTowardHeading(float deltaY, float deltaX, float currentAngle, float maxStep) {
    float headingTarget;
    float fromWrapped;
    float toWrapped;
    float newAngle;

    newAngle = currentAngle;
    if (deltaY != 0.0f || deltaX != 0.0f) {
        headingTarget = atan2f(deltaY, deltaX);
        fromWrapped = headingTarget;
        toWrapped = currentAngle;
        if (headingTarget < 0.0f) {
            fromWrapped = headingTarget + 3.1415927f + 3.1415927f;
        }
        if (currentAngle < 0.0f) {
            toWrapped = currentAngle + 3.1415927f + 3.1415927f;
        }
        if (__builtin_fabsf(fromWrapped - toWrapped) < 3.1415927f) {
            if (toWrapped - fromWrapped < 0.0f) {
                toWrapped = toWrapped + maxStep;
                newAngle = currentAngle + maxStep;
                if (fromWrapped < toWrapped) {
                    newAngle = headingTarget;
                }
            } else {
                toWrapped = toWrapped - maxStep;
                newAngle = currentAngle - maxStep;
                if (toWrapped < fromWrapped) {
                    newAngle = headingTarget;
                }
            }
        } else if (toWrapped - fromWrapped < 0.0f) {
            newAngle = currentAngle - maxStep;
            toWrapped = toWrapped - maxStep;
            if (toWrapped < 0.0f) {
                toWrapped = toWrapped + 6.2831855f;
                if (toWrapped < fromWrapped) {
                    newAngle = headingTarget;
                }
            }
        } else {
            newAngle = currentAngle + maxStep;
            toWrapped = toWrapped + maxStep;
            if (6.2831855f < toWrapped) {
                toWrapped = toWrapped - 6.2831855f;
                if (fromWrapped < toWrapped) {
                    newAngle = headingTarget;
                }
            }
        }
    }
    return newAngle;
}

/* Moves fromAngle toward toAngle by at most maxStep, the short way round the circle, and returns the new angle. */
float angleStepTowardTarget(float fromAngle, float toAngle, float maxStep) {
    float fromWrapped;
    float toWrapped;

    if (fromAngle == toAngle) {
        return toAngle;
    }
    fromWrapped = fromAngle;
    toWrapped = toAngle;
    if (fromAngle < 0.0f) {
        fromWrapped = fromAngle + 3.1415927f + 3.1415927f;
    }
    if (toAngle < 0.0f) {
        toWrapped = toAngle + 3.1415927f + 3.1415927f;
    }
    if (__builtin_fabsf(fromWrapped - toWrapped) < 3.1415927f) {
        if (toWrapped - fromWrapped < 0.0f) {
            toWrapped = toWrapped + maxStep;
            toAngle = toAngle + maxStep;
            if (fromWrapped < toWrapped) {
                toAngle = fromAngle;
            }
        } else {
            toWrapped = toWrapped - maxStep;
            toAngle = toAngle - maxStep;
            if (toWrapped < fromWrapped) {
                toAngle = fromAngle;
            }
        }
    } else if (toWrapped - fromWrapped < 0.0f) {
        toAngle = toAngle - maxStep;
        toWrapped = toWrapped - maxStep;
        if (toWrapped < 0.0f) {
            toWrapped = toWrapped + 6.2831855f;
            if (toWrapped < fromWrapped) {
                toAngle = fromAngle;
            }
        }
    } else {
        toAngle = toAngle + maxStep;
        toWrapped = toWrapped + maxStep;
        if (6.2831855f < toWrapped) {
            toWrapped = toWrapped - 6.2831855f;
            if (fromWrapped < toWrapped) {
                toAngle = fromAngle;
            }
        }
    }
    return toAngle;
}

u32 xglSRand(void);
float xglSin(float angle);
float xglCos(float angle);

/* Writes src moved by radius in XZ along a random direction (whole degrees from xglSRand) into dst. */
void vectorRandomOffsetXZ(Vector4 *dst, const Vector4 *src, float radius) {
    float angle;

    angle = (float) (int) (xglSRand() % 360) * 3.1415927f / 180.0f;
    *dst = *src;
    dst->x += radius * xglSin(angle);
    dst->z += radius * xglCos(angle);
}

typedef struct VectorSet {
    u8 unmodeled_00[8];
    u16 vectorIndex[3]; /* indexes of 16-byte vectors in VectorSetList.vectorTable */
    u16 unmodeled_0E;
} VectorSet;

typedef struct VectorSetList {
    u16 vectorSetCount;
    u8 unmodeled_02[2];
    u8 *vectorTable;
    u8 unmodeled_08[8];
    VectorSet vectorSets[1];
} VectorSetList;

extern float gVectorSetScale;
int isOutsideRadiusXZ(const Vector4 *point, int channel, float radius);
void xglVectorScale(Vector4 *destination, const Vector4 *source, float scale);

/* Picks a random vector set of list, sums its three vectors and scales the sum by gVectorSetScale, and writes it to dst when it is
   not outside the radius of the channel. Tries each vector set once and writes nothing when every try is outside. */
void vectorSetPickRandomPoint(Vector4 *dst, int channel, VectorSetList *list, float radius) {
    AlignedVector4 scaled;
    VectorSet *vectorSet;
    u8 *vectorTable;
    int vectorSetIndex;
    int tryCount;
    int isOutside;

    if (list != 0) {
        tryCount = 0;
        vectorSetIndex = (u16) (xglSRand() % list->vectorSetCount);
        if (list->vectorSetCount != 0) {
            do {
                vectorSet = list->vectorSets + vectorSetIndex;
                vectorTable = list->vectorTable;
                scaled = *(const AlignedVector4 *) ((u8 *) ((int) vectorSet->vectorIndex[0] * 16 + (int) vectorTable));
                __asm__ __volatile__("lqc2 $vf1, 0(%0)\n"
                                     "lqc2 $vf2, 0(%1)\n"
                                     "vadd.xyz $vf1, $vf1, $vf2\n"
                                     "sqc2 $vf1, 0(%0)\n"
                                     :
                                     : "r"(&scaled), "r"((u8 *) ((int) vectorSet->vectorIndex[1] * 16 + (int) vectorTable))
                                     : "memory");
                __asm__ __volatile__("lqc2 $vf1, 0(%0)\n"
                                     "lqc2 $vf2, 0(%1)\n"
                                     "vadd.xyz $vf1, $vf1, $vf2\n"
                                     "sqc2 $vf1, 0(%0)\n"
                                     :
                                     : "r"(&scaled), "r"((u8 *) ((int) vectorSet->vectorIndex[2] * 16 + (int) vectorTable))
                                     : "memory");
                vectorSetIndex = vectorSetIndex + 1;
                xglVectorScale(&scaled, &scaled, gVectorSetScale);
                tryCount += 1;
                isOutside = isOutsideRadiusXZ(&scaled, channel, radius);
                if (isOutside == 0) {
                    *dst = scaled;
                    return;
                }
                vectorSetIndex = vectorSetIndex % list->vectorSetCount;
            } while (tryCount < list->vectorSetCount);
        }
    }
}

/* A node of the walk graph: a triangle with three neighbours (-1 when none) and three vertices. */
typedef struct PathNode {
    u16 flags;
    s16 neighbour[3];
    u16 vertex[3];
    u16 pad;
} PathNode;

typedef struct PathGrid {
    u16 count;
    u8 pad0[2];
    Vector4 *vertices;
    u8 pad1[8];
    PathNode nodes[1];
} PathGrid;

typedef struct PathWalker {
    PathNode *current;
    u8 pad0[6];
    u16 field0A;
    u8 pad1[0x10];
    PathGrid *grid;
} PathWalker;

s32 segmentsCrossXZ(Vector4 *start, Vector4 *end, Vector4 *otherStart, Vector4 *otherEnd);
void *memset(void *, int, unsigned int);
void UnduCheck(Vector4 *arg0, int arg1, PathWalker *walker);

// Searches from *cursor toward walker->current across the edges that the XZ segment segmentFrom->segmentTo
// crosses; returns 1 when the walk reaches walker->current, 0 when a crossed edge is a border (neighbour -1).
int func_002861C8(Vector4 *segmentFrom, Vector4 *segmentTo, PathWalker *walker, PathNode **cursor) {
    PathGrid *grid;
    PathNode *nodes;
    PathNode *node;
    Vector4 *vertices;
    u32 *visited;
    u32 startIndex;
    u32 curIndex;
    u32 words;
    u32 visitedBit;
    int prevIndex;
    Vector4 *vertexA;
    Vector4 *vertexB;
    int edge;
    s16 nextIndex;
    u32 *visitedWord;
    u16 savedField;

    if (*cursor == 0) {
        return 0;
    }
    if (walker->current == 0) {
        savedField = walker->field0A;
        walker->field0A = 0;
        UnduCheck(segmentFrom, 0, walker);
        walker->field0A = savedField;
        if (walker->current == 0) {
            return 0;
        }
    }
    if (walker->current == *cursor) {
        return 1;
    }
    prevIndex = -2;
    grid = walker->grid;
    nodes = grid->nodes;
    curIndex = ((u32) *cursor - (u32) nodes) >> 4;
    node = *cursor;
    startIndex = ((u32) walker->current - (u32) nodes) >> 4;
    words = (grid->count >> 5) + 1;
    vertices = grid->vertices;
    if (grid->count < curIndex || grid->count < startIndex) {
        return 0;
    }
    visited = &SEF_SCRATCHPAD(u32, 0x0);
    memset(visited, 0, words * 4);
    visited[curIndex >> 5] |= 1u << (curIndex & 31);
    for (;;) {
        for (edge = 0; edge < 3; edge++) {
            if (prevIndex == node->neighbour[edge]) {
                continue;
            }
            if (edge == 0) {
                vertexA = &vertices[node->vertex[0]];
                vertexB = &vertices[node->vertex[1]];
            } else if (edge == 1) {
                vertexA = &vertices[node->vertex[1]];
                vertexB = &vertices[node->vertex[2]];
            } else {
                vertexA = &vertices[node->vertex[0]];
                vertexB = &vertices[node->vertex[2]];
            }
            if (segmentsCrossXZ(segmentFrom, segmentTo, vertexA, vertexB) == 0) {
                continue;
            }
            nextIndex = node->neighbour[edge];
            if (nextIndex == -1) {
                return 0;
            }
            if (nextIndex == (int) startIndex) {
                return 1;
            }
            visitedWord = &visited[nextIndex >> 5];
            visitedBit = 1 << ((u16) node->neighbour[edge] & 31);
            if (*visitedWord & visitedBit) {
                continue;
            }
            prevIndex = curIndex;
            curIndex = nextIndex;
            *visitedWord |= visitedBit;
            node = nodes + nextIndex;
            edge = 100;
            break;
        }
        if (edge != 100) {
            return 1;
        }
    }
}

void MMathNormalizeVector2();

// dest.xyz = minuend.xyz - subtrahend.xyz (VU0 vsub.xyz); dest.w is the minuend w.
static inline void SubVectorXYZ(Vector4 *dest, Vector4 *minuend, Vector4 *subtrahend) {
    __asm__ __volatile__("lqc2 $vf1,0(%5)\n lqc2 $vf2,0(%6)\n vsub.xyz $vf1,$vf1,$vf2\n sqc2 $vf1,0(%4)"
                         : "=m"(dest->x), "=m"(dest->y), "=m"(dest->z), "=m"(dest->w)
                         : "r"(dest), "r"(minuend), "r"(subtrahend)
                         : "memory");
}

// Breadth-first search of the path grid from walker->current for a border triangle whose centroid lies
// beyond radius from segmentFrom in the segmentFrom->segmentTo direction; stores it in *centroidOut and returns 1, else 0.
int pathGridFindExitCentroid(Vector4 *centroidOut, Vector4 *segmentFrom, Vector4 *segmentTo, PathWalker *walker, float radius) {
    Vector4 segmentDir;
    Vector4 toCentroid;
    AlignedVector4 centroid;
    s16 *neighbours;
    Vector4 *toCentroidPtr;
    Vector4 *centroidPtr;
    PathGrid *grid;
    PathNode *nodes;
    PathNode *node;
    Vector4 *vertices;
    s16 *queue;
    s8 *enteredFrom;
    u32 *visited;
    u32 startIndex;
    u32 words;
    int levelHead;
    int levelTail;
    int nextTail;
    int i;
    int edge;
    int neighbourSlotIndex;
    s16 *neighbourSlot;
    int nextIndex;
    u32 visitedBit;
    Vector4 *vertexA;
    Vector4 *vertexB;
    Vector4 *vertexC;

    if (walker->current == 0) {
        return 0;
    }
    grid = walker->grid;
    nodes = grid->nodes;
    queue = &SEF_SCRATCHPAD(s16, 0xF0);
    startIndex = ((u32) walker->current - (u32) nodes) >> 4;
    words = (grid->count >> 5) + 1;
    enteredFrom = (s8 *) (queue + grid->count);
    visited = (u32 *) (((u32) enteredFrom + grid->count + 15) & ~15);
    vertices = grid->vertices;
    SubVectorXYZ(&segmentDir, segmentFrom, segmentTo);
    MMathNormalizeVector2(&segmentDir, &segmentDir);
    memset(visited, 0, words * 4);
    queue[0] = startIndex;
    visited[(s16) startIndex >> 5] |= 1u << (startIndex & 31);
    enteredFrom[0] = 4;
    levelTail = 1;
    levelHead = 0;
    nextTail = 1;
    for (;;) {
        for (i = levelHead; i < levelTail; i++) {
            node = nodes + queue[i];
            for (edge = 0; edge < 3; edge++) {
                if (enteredFrom[i] == edge) {
                    continue;
                }
                nextIndex = (s16) node->neighbour[edge];
                if (nextIndex == -1) {
                    if (edge == 0) {
                        vertexA = &vertices[node->vertex[0]];
                        vertexB = &vertices[node->vertex[1]];
                        vertexC = &vertices[node->vertex[2]];
                    } else if (edge == 1) {
                        vertexA = &vertices[node->vertex[1]];
                        vertexB = &vertices[node->vertex[2]];
                        vertexC = &vertices[node->vertex[0]];
                    } else {
                        vertexA = &vertices[node->vertex[0]];
                        vertexB = &vertices[node->vertex[2]];
                        vertexC = &vertices[node->vertex[1]];
                    }
                    centroidPtr = &centroid;
                    centroid.x = 0.3333333f;
                    __asm__ __volatile__(
                        "lqc2 $vf12,0(%4)\n lqc2 $vf1,0(%1)\n lqc2 $vf2,0(%2)\n lqc2 $vf3,0(%3)\n vadd.xyz $vf11,$vf1,$vf2\n vadd.xyz $vf11,$vf11,$vf3\n vmulx.xyz $vf11,$vf11,$vf12x\n sqc2 $vf11,0(%0)"
                        :
                        : "r"(centroidPtr), "r"(vertexA), "r"(vertexB), "r"(vertexC), "r"(centroidPtr));
                    if (isOutsideRadiusXZ(centroidPtr, (int) segmentFrom, radius) == 0) {
                        continue;
                    }
                    toCentroidPtr = &toCentroid;
                    SubVectorXYZ(toCentroidPtr, centroidPtr, segmentTo);
                    if (!(toCentroid.x * segmentDir.x + toCentroid.z * segmentDir.z <= 0.0f)) {
                        continue;
                    }
                    if (segmentsCrossXZ(segmentFrom, centroidPtr, vertexA, vertexB) == 0) {
                        continue;
                    }
                    *centroidOut = centroid;
                    return 1;
                }
                visitedBit = 1u << ((u16) node->neighbour[edge] & 31);
                if (visited[nextIndex >> 5] & visitedBit) {
                    continue;
                }
                visited[nextIndex >> 5] |= visitedBit;
                queue[nextTail] = node->neighbour[edge];
                neighbours = nodes[nextIndex].neighbour;
                for (neighbourSlotIndex = 0; neighbourSlotIndex < 3; neighbourSlotIndex++) {
                    neighbourSlot = &neighbours[neighbourSlotIndex];
                    if (*neighbourSlot == queue[i]) {
                        enteredFrom[nextTail] = neighbourSlotIndex;
                        break;
                    }
                }
                nextTail++;
            }
        }
        if (nextTail == levelTail) {
            break;
        }
        levelHead = levelTail;
        levelTail = nextTail;
    }
    return 0;
}
