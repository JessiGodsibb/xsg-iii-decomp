#ifndef INCLUDE_MAIN_TU323_H
#define INCLUDE_MAIN_TU323_H

/* Step *cyclicValue by a signed amount within [minimum, maximum], wrapping at the ends (defined in tu323.c). */
void cyclicValueStepUp(int *cyclicValue, int increment, int minimum, int maximum);
void cyclicValueStepDown(int *cyclicValue, int decrement, int minimum, int maximum);

#endif /* INCLUDE_MAIN_TU323_H */
