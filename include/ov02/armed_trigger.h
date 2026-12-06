#ifndef INCLUDE_OV02_ARMED_TRIGGER_H
#define INCLUDE_OV02_ARMED_TRIGGER_H

/* Armed trigger poll: an active trigger is cleared for this frame; otherwise a trigger that is armed runs one battle
 * update step. */
void battleFlagPoll(void);

#endif /* INCLUDE_OV02_ARMED_TRIGGER_H */
