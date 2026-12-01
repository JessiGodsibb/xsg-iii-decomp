/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_TU089_H
#define INCLUDE_OV02_TU089_H

/* ov02/tu089. */

/* The name string of the battle key, as batUnitNameGet returns it. */
char *RgDispModelFlush(int battleKey);
int RgDispModelFindByName(const char *name);

#endif
