/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU057_H
#define INCLUDE_MAIN_TU057_H

/* Functions of src/main/tu057.c (the sound command queue) used by other TUs. */

void soundDriverUpdate(void);
int soundDriverPlay(int key, int level, int fadeOutStep, int fadeInStep);
int soundDriverFadeStop(int fadeStep);

#endif
