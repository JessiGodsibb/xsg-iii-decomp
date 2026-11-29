#ifndef INCLUDE_OV04_PAD_H
#define INCLUDE_OV04_PAD_H

#include "main/tu007.h"

/* Pad button bits of the PadRecord button halfwords. */
#define PAD_L2 0x0001
#define PAD_R2 0x0002
#define PAD_L1 0x0004
#define PAD_R1 0x0008
#define PAD_TRIANGLE 0x0010
#define PAD_CIRCLE 0x0020
#define PAD_CROSS 0x0040
#define PAD_SQUARE 0x0080
#define PAD_SELECT 0x0100
#define PAD_R3 0x0400
#define PAD_START 0x0800
#define PAD_UP 0x1000
#define PAD_RIGHT 0x2000
#define PAD_DOWN 0x4000
#define PAD_LEFT 0x8000

/* Button bits of the pressed halfword when the pad halfwords are read as one doubleword (heldAndPressed). */
#define PAD_PRESSED(buttons) ((buttons) << 16)

/* The pad records of both controller ports (main). */
extern PadRecord D_4B3470[2];

#endif
