#ifndef INCLUDE_MAIN_TU073_H
#define INCLUDE_MAIN_TU073_H

typedef int s32;

typedef float f32;

/* Point slot of tu067.c: the key and the three weights of the blend. */
typedef struct PointSlot {
    s32 key;
    f32 x;
    f32 y;
    f32 z;
} PointSlot;

#endif /* INCLUDE_MAIN_TU073_H */
