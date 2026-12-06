/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_MAIN_TIMOTIONSOLVER_H
#define INCLUDE_MAIN_TIMOTIONSOLVER_H

/* Animated value reader (defined in TiMotionSolver.c): reads valueCount animated values from *ppCursor (a mode word each; mode >= 2 reads the value of frame frameIndex) and advances it. */
void tiMotionReadAnimatedValues(float *animatedValues, unsigned char **ppCursor, int frameIndex, int valueCount);

#endif /* INCLUDE_MAIN_TIMOTIONSOLVER_H */
