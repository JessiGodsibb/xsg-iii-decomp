#ifndef INCLUDE_OV04_TU001_H
#define INCLUDE_OV04_TU001_H

#include "ov04/board.h"

/* The header of the first file of an actor (0x20 bytes; not sure of its fields). */
typedef struct ActorFileHeaderA {
    int words[8];
} ActorFileHeaderA;

/* The header of the second file of an actor (0x18 bytes; not sure of its fields). */
typedef struct ActorFileHeaderB {
    int words[6];
} ActorFileHeaderB;

/* The two resource files of an actor: their file numbers, loaded data and payload headers (with a copy of each). */
typedef struct ActorFileSet {
    int fileNumberA;               /* 0x00 */
    int fileNumberB;               /* 0x04 */
    void *dataA;                   /* 0x08 */
    void *dataB;                   /* 0x0C */
    ActorFileHeaderA *headerA;     /* 0x10 */
    ActorFileHeaderA headerACopy;  /* 0x14 */
    ActorFileHeaderB *headerB;     /* 0x34 */
    ActorFileHeaderB headerBCopy;  /* 0x38 */
} ActorFileSet;

extern ActorFileSet *gActorFiles;
void actorFilesLoad(s16 index, int fileA, int fileB, signed char preloaded);

/* Functions of ov04/tu001.c that other OV04 files call. */
void actorTableRemoveEntry(s16 actorIndex);
void actorTableCreateEntry(s16 actorIndex, s16 character);

#endif
