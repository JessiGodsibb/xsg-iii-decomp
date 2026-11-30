#include "common.h"
#include "shared.h"
#include "ov04/board.h"

unsigned short xglSRand(void);
float xglFRand(void);
void xglVectorInner(float *destination, const Vector4 *left, const Vector4 *right);
void xglVectorOuter(Vector4 *destination, const Vector4 *first, const Vector4 *second);
void xglVectorLength(float *destination, const Vector4 *vector);
void xglVectorNormal(Vector4 *destination, const Vector4 *source);

#include "vu0_macro.h"
#include "ov04/get_017.h"
#include "ov04/get_019.h"
#include "ov04/libc.h"

int Get_Rnd(int minimum, int maximum)
{
    return minimum + xglSRand() % (maximum - minimum + 1);
}

int Get_RndFloatRange(float minimum, float maximum)
{
    return minimum + (xglFRand() * (maximum - minimum));
}

typedef int s32;

s32 actorPositionSeededRange(f32 lowBound, f32 highBound) {
    f32 seedPositionSum;

    seedPositionSum = gMovingActorSlots.slots[0].position.vector.x + gMovingActorSlots.slots[0].position.vector.z;
    return lowBound + ((seedPositionSum - (f32) (s32) seedPositionSum) * (highBound - lowBound));
}

void Get_MiddlePoint(const Vector4 *fromPoint, const Vector4 *toPoint,
                     short point_index, short point_count, Vector4 *interpolated)
{
    if (point_index == point_count) {
        interpolated->x = toPoint->x;
        interpolated->y = toPoint->y;
        interpolated->z = toPoint->z;
        interpolated->w = 1.0f;
    } else {
        interpolated->x = fromPoint->x + (toPoint->x - fromPoint->x) * (float)point_index
                    / (float)point_count;
        interpolated->y = fromPoint->y + (toPoint->y - fromPoint->y) * (float)point_index
                    / (float)point_count;
        interpolated->z = fromPoint->z + (toPoint->z - fromPoint->z) * (float)point_index
                    / (float)point_count;
        interpolated->w = 1.0f;
    }
}

void Get_MiddlePoint_Parabora(const Vector4 *startPoint, const Vector4 *endPoint,
                              int arcStepIndex, int arcStepCount, float height,
                              Vector4 *arcPoint)
{
    short arcStepIndexS16 = arcStepIndex;
    short arcStepCountS16 = arcStepCount;
    int midpoint = arcStepCountS16 / 2;
    int delta = midpoint - arcStepIndexS16;
    float adjusted_height = height * (float)(delta * delta)
                           / (float)(midpoint * midpoint);
    height -= adjusted_height;

    if (arcStepIndexS16 == arcStepCountS16) {
        arcPoint->x = endPoint->x;
        arcPoint->y = endPoint->y;
        arcPoint->z = endPoint->z;
        arcPoint->w = endPoint->w;
    } else {
        arcPoint->x = startPoint->x + (endPoint->x - startPoint->x)
                       * (float)arcStepIndexS16 / (float)arcStepCountS16;
        arcPoint->y = startPoint->y + (endPoint->y - startPoint->y)
                       * (float)arcStepIndexS16 / (float)arcStepCountS16 + height;
        arcPoint->z = startPoint->z + (endPoint->z - startPoint->z)
                       * (float)arcStepIndexS16 / (float)arcStepCountS16;
        arcPoint->w = startPoint->w + (endPoint->w - startPoint->w)
                       * (float)arcStepIndexS16 / (float)arcStepCountS16;
    }
}

float Get_ParaboraValue(float startValue, float endValue, short stepIndex, short stepCount, float height)
{
    int midpoint = stepCount / 2;
    int delta = midpoint - stepIndex;
    float adjusted_height = height * (float)(delta * delta) / (float)(midpoint * midpoint);
    height -= adjusted_height;

    if (stepIndex == stepCount) {
        return endValue;
    }
    return startValue + (endValue - startValue) * (float)stepIndex / (float)stepCount + height;
}

void Get_One_Step(float length, const Vector4 *fromPoint,
                  const Vector4 *toPoint, Vector4 *stepVector)
{
    float x_step = toPoint->x - fromPoint->x;
    float z_step = toPoint->z - fromPoint->z;
    float inverse_distance = 1.0f / Get_Distance(fromPoint, toPoint);

    stepVector->x = x_step * inverse_distance * length;
    stepVector->y = 0.0f;
    stepVector->z = z_step * inverse_distance * length;
    stepVector->w = 1.0f;
}

#define GET_TWO_PI 6.2831855f

/* Whether angle lies in the sector from..to, after normalising the three angles with
   Get_Decimal_Surplus_for_Radius; a sector spanning a full turn or more contains every angle. */
int unduCheckAngle(float angle, float fromAngle, float toAngle)
{
    double sectorSpan = toAngle - fromAngle;
    int inside;

    if (sectorSpan < 0.0) {
        sectorSpan = -sectorSpan;
    }
    if (sectorSpan >= GET_TWO_PI) {
        return 1;
    }

    fromAngle = Get_Decimal_Surplus_for_Radius(fromAngle);
    toAngle = Get_Decimal_Surplus_for_Radius(toAngle);
    angle = Get_Decimal_Surplus_for_Radius(angle);
    if (fromAngle <= toAngle) {
        if (fromAngle <= angle) {
            return angle <= toAngle;
        }
        return 0;
    }
    if (fromAngle <= angle) {
        return 1;
    }
    inside = 0;
    if (angle <= toAngle) {
        inside = 1;
    }
    return inside;
}

typedef struct SourceWithPoint {
    unsigned char unmodeled_00[0x30];
    Vector4 point;
} SourceWithPoint;

void vectorCopyPoint(const SourceWithPoint *pointHolder, Vector4 *copiedPoint)
{
    float z;

    copiedPoint->x = pointHolder->point.x;
    copiedPoint->y = pointHolder->point.y;
    z = pointHolder->point.z;
    copiedPoint->w = 1.0f;
    copiedPoint->z = z;
}

typedef struct PoseMatrix {
    float matrix[4][4];
} PoseMatrix;

extern float asinf(float x);
extern double sqrt(double value);

void uwamonoPoseAnglesGet(const PoseMatrix *pose, Vector4 *angles)
{
    float roll;

    if (pose->matrix[1][1] >= 0.0f) {
        double sine = pose->matrix[0][1];

        roll = asinf(sine / sqrt(1.0f - pose->matrix[2][1] * pose->matrix[2][1]));
    } else {
        double sine = pose->matrix[0][1];

        roll = 3.1415927f - asinf(sine / sqrt(1.0f - pose->matrix[2][1] * pose->matrix[2][1]));
    }
    angles->x = asinf(pose->matrix[2][1]);
    angles->y = atan2f(pose->matrix[2][0], pose->matrix[2][2]);
    angles->w = 1.0f;
    angles->z = roll;
}

/* 1 when the heights of two actors overlap, else 0. */
f32 actorsOverlapVertically(s32 firstActor, s32 secondActor)
{
    f32 firstPosition = gMovingActorSlots.slots[firstActor].position.vector.y;
    f32 secondPosition = gMovingActorSlots.slots[secondActor].position.vector.y;
    f32 firstMaximum = firstPosition + gMovingActorSlots.slots[firstActor].extent.vector.y;
    f32 secondMaximum = secondPosition + gMovingActorSlots.slots[secondActor].extent.vector.y;

    if (firstMaximum < secondPosition) {
        return 0.0f;
    }
    if (secondMaximum < firstPosition) {
        return 0.0f;
    }
    return 1.0f;
}

s32 Check_RangeOverlap(f32 leftMin, f32 leftMax, f32 rightMin, f32 rightMax) {
    s32 overlaps;

    overlaps = 0;
    if (!(leftMax < rightMin)) {
        if (!(rightMax < leftMin)) {
            overlaps = 1;
        }
    }
    return overlaps;
}

/* True when the origin sees the midpoint of each edge of the quad (cornerA..cornerD) without that
   ray crossing another edge: the four midpoints are tested against the three other edges. */
int uwamonoQuadEdgesVisible(const Vector4 *origin, const Vector4 *cornerA, const Vector4 *cornerB,
                  const Vector4 *cornerC, const Vector4 *cornerD)
{
    Vector4 edge_midpoints[4];

    Get_MiddlePoint(cornerA, cornerB, 1, 2, &edge_midpoints[0]);
    Get_MiddlePoint(cornerB, cornerC, 1, 2, &edge_midpoints[1]);
    Get_MiddlePoint(cornerC, cornerD, 1, 2, &edge_midpoints[2]);
    Get_MiddlePoint(cornerD, cornerA, 1, 2, &edge_midpoints[3]);

    if (Check_CrossingOver(origin, &edge_midpoints[0], cornerB, cornerC) == 1)
        return 0;
    if (Check_CrossingOver(origin, &edge_midpoints[0], cornerC, cornerD) == 1)
        return 0;
    if (Check_CrossingOver(origin, &edge_midpoints[0], cornerD, cornerA) == 1)
        return 0;
    if (Check_CrossingOver(origin, &edge_midpoints[1], cornerC, cornerD) == 1)
        return 0;
    if (Check_CrossingOver(origin, &edge_midpoints[1], cornerD, cornerA) == 1)
        return 0;
    if (Check_CrossingOver(origin, &edge_midpoints[1], cornerA, cornerB) == 1)
        return 0;
    if (Check_CrossingOver(origin, &edge_midpoints[2], cornerD, cornerA) == 1)
        return 0;
    if (Check_CrossingOver(origin, &edge_midpoints[2], cornerA, cornerB) == 1)
        return 0;
    if (Check_CrossingOver(origin, &edge_midpoints[2], cornerB, cornerC) == 1)
        return 0;
    if (Check_CrossingOver(origin, &edge_midpoints[3], cornerA, cornerB) == 1)
        return 0;
    if (Check_CrossingOver(origin, &edge_midpoints[3], cornerB, cornerC) == 1)
        return 0;
    return Check_CrossingOver(origin, &edge_midpoints[3], cornerC, cornerD) != 1;
}

void CalcVerticalVector(const Vector4 *vertexA, const Vector4 *vertexB,
                        const Vector4 *vertexC, Vector4 *vertical)
{
    Vector4 first_edge;
    Vector4 second_edge;
    Vector4 normal;

    Vu0SubVectorXYZ(&first_edge, vertexB, vertexA);
    Vu0SubVectorXYZ(&second_edge, vertexC, vertexA);
    xglVectorOuter(&normal, &first_edge, &second_edge);
    xglVectorOuter(vertical, &first_edge, &normal);
}

float CalcLength(const Vector4 *vertexA, const Vector4 *vertexB, const Vector4 *vertexC)
{
    Vector4 vertical;
    Vector4 delta;
    float length;

    CalcVerticalVector(vertexA, vertexB, vertexC, &vertical);
    xglVectorNormal(&vertical, &vertical);
    Vu0SubVectorXYZ(&delta, vertexA, vertexC);
    xglVectorInner(&length, &vertical, &delta);
    return length;
}

/* Side of the XZ directed line first->second that point lies on: 1 left (cross > 0), 2 right (cross < 0), 0 on the line. */
int CheckPointLine(const Vector4 *lineStart, const Vector4 *lineEnd,
                   const Vector4 *point)
{
    Vector4 lineDelta;
    Vector4 pointDelta;
    float cross;
    float lineStartX = lineStart->x;
    int side = 1;

    lineDelta.x = lineEnd->x - lineStartX;
    pointDelta.x = point->x - lineStartX;
    lineDelta.z = lineEnd->z - lineStart->z;
    pointDelta.z = point->z - lineStart->z;
    cross = lineDelta.x * pointDelta.z
          - lineDelta.z * pointDelta.x;

    if (!(0.0f < cross)) {
        if (cross < 0.0f) {
            side = 2;
        } else {
            side = 0;
        }
    }
    return side;
}

int Check_CrossingOver(const Vector4 *firstLineStart, const Vector4 *firstLineEnd,
                       const Vector4 *secondLineStart, const Vector4 *secondLineEnd)
{
    int first_start_side = CheckPointLine(firstLineStart, firstLineEnd, secondLineStart);
    int first_end_side = CheckPointLine(firstLineStart, firstLineEnd, secondLineEnd);

    if (first_start_side != first_end_side) {
        int second_start_side = CheckPointLine(secondLineStart, secondLineEnd, firstLineStart);
        int second_end_side = CheckPointLine(secondLineStart, secondLineEnd, firstLineEnd);

        if (second_start_side != second_end_side)
            return 1;
    }
    return 0;
}

void CalcCrossPoint(const Vector4 *vertexA, const Vector4 *vertexB,
                    const Vector4 *vertexC, const Vector4 *lineEnd,
                    Vector4 *cross_point)
{
    Vector4 normal;
    /* Reused pair: [1] holds the plane length first, then the length of cross_point;
       [0] holds the dot product of the edge with the normal, then the scale ratio. */
    float intersection_scale[2];

    intersection_scale[1] = CalcLength(vertexA, vertexB, vertexC);
    CalcVerticalVector(vertexA, vertexB, vertexC, &normal);
    xglVectorNormal(&normal, &normal);
    Vu0SubVectorXYZ(cross_point, lineEnd, vertexC);
    xglVectorInner(&intersection_scale[0], cross_point, &normal);
    intersection_scale[0] = intersection_scale[1] / intersection_scale[0];
    xglVectorLength(&intersection_scale[1], cross_point);
    xglVectorNormal(cross_point, cross_point);
    cross_point->x *= intersection_scale[0] * intersection_scale[1];
    cross_point->y *= intersection_scale[0] * intersection_scale[1];
    cross_point->z *= intersection_scale[0] * intersection_scale[1];
    Vu0AddVector(cross_point, cross_point, vertexC);
}

int CheckCrossCircle(const Vector4 *lineStart, const Vector4 *lineEnd,
                     const Vector4 *center, float radius)
{
    Vector4 middle;
    Vector4 direction;
    float projection_x;
    float half_length;
    float along;
    float x;
    float z;
    int crossesCircle;

    direction.x = lineEnd->x - lineStart->x;
    direction.y = 0.0f;
    direction.z = lineEnd->z - lineStart->z;
    direction.w = 1.0f;
    /* Builtins emit the original scalar FPU operations; library calls differ. */
    half_length = __builtin_sqrtf(direction.x * direction.x
                                  + direction.z * direction.z) * 0.5f;
    xglVectorNormal(&direction, &direction);
    half_length += radius;
    crossesCircle = 0;
    middle.x = lineStart->x + (lineEnd->x - lineStart->x) * 0.5f;
    middle.z = lineStart->z + (lineEnd->z - lineStart->z) * 0.5f;
    x = center->x - middle.x;
    z = center->z - middle.z;
    along = x * direction.x + z * direction.z;
    if (!(half_length < __builtin_fabsf(along))) {
        projection_x = along * direction.x;
        x = center->x - (projection_x + middle.x);
        z = center->z - (along * direction.z + middle.z);
        crossesCircle = x * x + z * z < radius * radius;
    }
    return crossesCircle;
}
