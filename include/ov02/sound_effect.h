#ifndef INCLUDE_OV02_SOUND_EFFECT_H
#define INCLUDE_OV02_SOUND_EFFECT_H

#include "shared.h"

/* Starts the default sound effect voice `voice`. */
void seStartDefaultVoice(s32 voice);
/* The sound bank (the payload section) the sound state and the state index are set from. */
void seSetSoundStateValue(void *bank);
void seSetStateIndex(void *bank);

void seResetInitialized(void);
void seInitOnce(void);

#endif /* INCLUDE_OV02_SOUND_EFFECT_H */
