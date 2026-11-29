/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_RG_DISPMODEL_H
#define INCLUDE_MAIN_RG_DISPMODEL_H

/* Declarations owned by main/rg_dispmodel. */

/* Model iterator: returns the next model of the given kind after previous (0 = from the first), or 0 at the end. */
void *RgDispModelNextByKind(int kind, void *previous);

#endif
