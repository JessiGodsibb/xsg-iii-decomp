/* header_harvest: hand-maintained (owner header of main/tu158; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU158_H
#define INCLUDE_MAIN_TU158_H

/* Functions of main/tu158 used by other TUs. */

/* Text of message index in the loaded message table; the empty string when no table is loaded or index is out of range. */
char *messageTextGet(int index);

void bufferPointersRewind(void);

#endif /* INCLUDE_MAIN_TU158_H */
