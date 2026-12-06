#include "common.h"

void tu356HeadEmpty(void) {

}

typedef struct RingCursor {
    int position;
    unsigned char unmodeled_04[0x08];
    int limit;
} RingCursor;

/* Moves a ring cursor one step back (direction 0) or forward (direction 1), wrapping
   at either end. wide makes the step two entries long. */
void ringCursorMove(RingCursor *cursor, int direction, int wide) {
    int cursorStep = wide ? 2 : 1;
    int limit = cursor->limit;
    int newPosition;

    switch (direction) {
    case 0:
        newPosition = cursor->position - cursorStep;
        cursor->position = newPosition;
        if (newPosition < 0) {
            cursor->position = limit - 1;
        }
        break;
    case 1:
        newPosition = cursor->position + cursorStep;
        cursor->position = newPosition;
        if (newPosition >= limit) {
            cursor->position = 0;
        }
        break;
    }
}

void tu356TailEmpty(void) {

}
