#ifndef INCLUDE_OV04_PAD_H
#define INCLUDE_OV04_PAD_H

#include "main/tu007.h"

/* The PAD_* button bits are in main/tu007.h. PAD_PRESSED gives the bits of the pressed halfword when the pad
   halfwords are read as one doubleword (heldAndPressed). */
#define PAD_PRESSED(buttons) ((buttons) << 16)

/* The pad records of both controller ports (main). */
extern PadRecord D_4B3470[2];

#endif
