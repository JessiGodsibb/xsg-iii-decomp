/* header_harvest: hand-maintained (the voice bank of main/tu374). */
#ifndef INCLUDE_MAIN_TU374_H
#define INCLUDE_MAIN_TU374_H

#include "shared.h"

/* A point of the screen, 8-aligned: passed by value in one register with a doubleword load. */
typedef struct SeVoiceOrigin {
    f32 x;
    f32 y;
    long long align[0];
} SeVoiceOrigin;

void seVoiceBankSetOrigin(SeVoiceOrigin origin);

#endif /* INCLUDE_MAIN_TU374_H */
