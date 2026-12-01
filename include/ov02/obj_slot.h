/* header_harvest: hand-maintained (the functions of ov02/obj_slot). */
#ifndef INCLUDE_OV02_OBJ_SLOT_H
#define INCLUDE_OV02_OBJ_SLOT_H

#include "ov02/tu030.h"

#include "shared.h"

struct SaveStack;

struct SaveStack *battleStackNew(void);
void battleStackPop(struct SaveStack *stack);
void battleStackPush(struct SaveStack *stack, SaveStackStep pushedStep);
void battleStackSetSuccessorStep(struct SaveStack *stack, SaveStackStep successorStep);

#endif /* INCLUDE_OV02_OBJ_SLOT_H */
