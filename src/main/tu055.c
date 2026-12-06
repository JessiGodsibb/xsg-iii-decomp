#include "common.h"
#include "main/tu055.h"
#include "main/xc_decode.h"
#include "main/srs.h"
#include "main/runtime.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef int s32;

/*
 * Block header that sits 0x40 bytes before the payload handed to these functions.
 * magic is 0xAAAA while the block is live; nextTag links the active list; tagWords[] is
 * indexed by a field number (field N is at header + 0x10 + 4 * N).
 */
typedef struct PoolBlockTag PoolBlockTag;
struct PoolBlockTag {
    u16 magic;                  /* 0x00 */
    u8 unk_02[2];               /* 0x02 */
    s32 blockUnits;             /* 0x04: payload size in 0x40-byte units */
    PoolBlockTag *prevTag;      /* 0x08 */
    PoolBlockTag *nextTag;            /* 0x0C */
    s32 tagWords[12];             /* 0x10..0x3F; the payload starts at 0x40 */
};

#define POOL_BLOCK_MAGIC_LIVE 0xAAAA   /* magic of an allocated block */
#define POOL_BLOCK_MAGIC_FREE 0x1111   /* magic of a free block */
#define POOL_BLOCK_UNIT_SHIFT 6        /* block size units are 0x40 bytes */

extern PoolBlockTag *gPoolActiveTagHead;
extern s32 D_0055029C;

/* Initialises the pool: the whole region becomes one free block (blockUnits excludes its own header). */
void poolInit(PoolBlockTag *poolBase, unsigned int poolBytes) {
    PoolBlockTag *blockTag;

    gPoolActiveTagHead = poolBase;
    D_0055029C = poolBytes >> POOL_BLOCK_UNIT_SHIFT;
    memset(poolBase, 0, 0x40);
    blockTag = gPoolActiveTagHead;
    blockTag->magic = POOL_BLOCK_MAGIC_FREE;
    blockTag->blockUnits = D_0055029C - 1;
}


/*
 * Allocates size bytes from the pool: best-fit search of the block list (an exact fit ends it), the chosen block
 * becomes live and the unused tail is split off as a new free block. Returns the payload, or 0 when nothing fits.
 * An unknown block magic aborts the search after poolBlockWalkReport reports the list.
 */
void *poolBlockAlloc(s32 size) {
    PoolBlockTag *next;
    unsigned int total;
    PoolBlockTag *blockTag;
    unsigned int bestUnits;
    PoolBlockTag *found;
    unsigned int unitsNeeded;

    unitsNeeded = ((unsigned int)size + 0x3F) >> POOL_BLOCK_UNIT_SHIFT;
    blockTag = gPoolActiveTagHead;
    found = 0;
    bestUnits = D_0055029C;

    while (blockTag != 0) {
        if (blockTag->magic == POOL_BLOCK_MAGIC_FREE) {
            if (blockTag->blockUnits >= unitsNeeded && blockTag->blockUnits < bestUnits) {
                bestUnits = blockTag->blockUnits;
                found = blockTag;
                if (bestUnits == unitsNeeded) {
                    break;
                }
            }
        } else if (blockTag->magic != POOL_BLOCK_MAGIC_LIVE) {
            poolBlockWalkReport();
            break;
        }
        blockTag = blockTag->nextTag;
    }
    if (found == 0) {
        return 0;
    }
    found->magic = POOL_BLOCK_MAGIC_LIVE;
    memset(&found->tagWords[0], 0, 12);
    total = found->blockUnits;
    if (total != unitsNeeded) {
        /* The list walker is reused for the split-off tail block (matches the original register use). */
        blockTag = found + unitsNeeded + 1;
        blockTag->magic = POOL_BLOCK_MAGIC_FREE;
        blockTag->blockUnits = total - unitsNeeded - 1;
        blockTag->prevTag = found;
        next = found->nextTag;
        blockTag->nextTag = next;
        if (next != 0) {
            next->prevTag = blockTag;
        }
        found->blockUnits = unitsNeeded;
        found->nextTag = blockTag;
    }
    return &found[1];
}


/*
 * Resizes a pool allocation. size 0 frees it; a null payload allocates; a same-size request only clears the tag
 * words; a larger one allocates a new block, copies the old payload and frees it; a smaller one splits the tail off
 * as a free block (merged with a free successor). Returns the payload, or 0.
 */
void *func_001B6628(void *payloadAddr, s32 size) {
    PoolBlockTag *blockTag;
    PoolBlockTag *header;
    PoolBlockTag *next;
    void *result;
    unsigned int unitsNeeded;

    blockTag = (PoolBlockTag *)payloadAddr - 1;
    if (size == 0) {
        poolBlockFree(payloadAddr);
        return 0;
    }
    if (payloadAddr == 0) {
        return poolBlockAlloc(size);
    }
    unitsNeeded = ((unsigned int)size + 0x3F) >> POOL_BLOCK_UNIT_SHIFT;
    if (blockTag->blockUnits == unitsNeeded) {
        memset(&blockTag->tagWords[0], 0, 12);
        return payloadAddr;
    }
    if (blockTag->blockUnits < unitsNeeded) {
        result = poolBlockAlloc(size);
        if (result == 0) {
            return 0;
        }
        bcopy(payloadAddr, result, blockTag->blockUnits << POOL_BLOCK_UNIT_SHIFT);
        poolBlockFree(payloadAddr);
    } else {
        /* blockTag is reused for the split-off tail block (matches the original register use). */
        header = blockTag;
        blockTag = header + unitsNeeded + 1;
        blockTag->prevTag = header;
        blockTag->magic = POOL_BLOCK_MAGIC_FREE;
        blockTag->blockUnits = header->blockUnits - unitsNeeded - 1;
        blockTag->nextTag = header->nextTag;
        memset(&header->tagWords[0], 0, 12);
        header->blockUnits = unitsNeeded;
        header->nextTag = blockTag;
        next = blockTag->nextTag;
        if (next != 0) {
            next->prevTag = blockTag;
            if (next->magic == POOL_BLOCK_MAGIC_FREE) {
                blockTag->blockUnits = blockTag->blockUnits + next->blockUnits + 1;
                next = next->nextTag;
                blockTag->nextTag = next;
                if (next != 0) {
                    next->prevTag = blockTag;
                }
            }
        }
        result = &header[1];
    }
    return result;
}

void poolBlockFree(void *payload) {
    PoolBlockTag *tag = payload;
    PoolBlockTag *other;
    if (tag == 0) return;
    tag--;
    if (tag->magic == POOL_BLOCK_MAGIC_FREE) return;
    if (tag->magic != POOL_BLOCK_MAGIC_LIVE) return;
    other = tag->nextTag;
    tag->magic = POOL_BLOCK_MAGIC_FREE;
    if (other != 0 && other->magic == POOL_BLOCK_MAGIC_FREE) {
        tag->blockUnits = tag->blockUnits + other->blockUnits + 1;
        other = other->nextTag;
        tag->nextTag = other;
        if (other != 0) other->prevTag = tag;
    }
    other = tag->prevTag;
    if (other != 0 && other->magic == POOL_BLOCK_MAGIC_FREE) {
        PoolBlockTag *after = tag->nextTag;
        other->blockUnits = other->blockUnits + tag->blockUnits + 1;
        other->nextTag = after;
        if (after != 0) after->prevTag = other;
    }
}

/* Returns the largest free block size in bytes (0 when none, or when the list holds an unknown block). */
u32 func_001B6840(void) {
    PoolBlockTag *blockTag;
    unsigned int largest;
    unsigned int blockSize;

    largest = 0;
    blockTag = gPoolActiveTagHead;
    if (blockTag != 0) {
        do {
            if (blockTag->magic != POOL_BLOCK_MAGIC_FREE) {
                if (blockTag->magic != POOL_BLOCK_MAGIC_LIVE) {
                    return 0;
                }
            } else {
                blockSize = blockTag->blockUnits << POOL_BLOCK_UNIT_SHIFT;
                if (largest < blockSize) {
                    largest = blockSize;
                }
            }
            blockTag = blockTag->nextTag;
        } while (blockTag != 0);
    }
    return largest;
}

s32 func_001B6890(void *payloadAddr) {
    PoolBlockTag *blockTag;
    s32 payloadSize = 0;

    if (payloadAddr == 0) {
        return payloadSize;
    }
    blockTag = (PoolBlockTag *)payloadAddr - 1;
    if (blockTag->magic != POOL_BLOCK_MAGIC_LIVE) {
        return payloadSize;
    }
    return blockTag->blockUnits << POOL_BLOCK_UNIT_SHIFT;
}


s32 poolBlockTagWordGet(void *payloadAddr, s32 fieldNumber) {
    PoolBlockTag *blockTag;

    blockTag = payloadAddr;
    blockTag = blockTag - 1;   /* sizeof(PoolBlockTag) == 0x40: the header is one block before the payload */
    if (blockTag->magic == POOL_BLOCK_MAGIC_LIVE) {
        return blockTag->tagWords[fieldNumber];
    }
    return -1;
}

s32 poolBlockTagWordSet(void *payloadAddr, s32 fieldNumber, s32 storedWord) {
    PoolBlockTag *blockTag;

    blockTag = payloadAddr;
    blockTag = blockTag - 1;   /* sizeof(PoolBlockTag) == 0x40: the header is one block before the payload */
    if (blockTag->magic == POOL_BLOCK_MAGIC_LIVE) {
        blockTag->tagWords[fieldNumber] = storedWord;
        return 1;
    }
    return 0;
}

void *poolBlockFindByTag(void *previousPayload, s32 fieldNumber, s32 expected, s32 mask) {
    PoolBlockTag *blockTag;

    blockTag = gPoolActiveTagHead;
    if (previousPayload != 0) {
        blockTag = (PoolBlockTag *)previousPayload - 1;
        blockTag = blockTag->nextTag;
    }
    while (blockTag != 0) {
        if (blockTag->magic == POOL_BLOCK_MAGIC_LIVE) {
            if ((blockTag->tagWords[fieldNumber] & mask) == expected) {
                return blockTag + 1;
            }
        }
        blockTag = blockTag->nextTag;
    }
    return 0;
}

s32 poolReleaseMatching(s32 fieldNumber, s32 expected, s32 mask) {
    s32 releasedCount;
    PoolBlockTag *blockTag;

    blockTag = gPoolActiveTagHead;
    releasedCount = 0;
    if (blockTag != 0) {
        do {
            if ((blockTag->magic == POOL_BLOCK_MAGIC_LIVE) && ((blockTag->tagWords[fieldNumber] & mask) == expected)) {
                releasedCount += 1;
                poolBlockFree(&blockTag->tagWords[12]);
                blockTag = gPoolActiveTagHead;
            } else {
                blockTag = blockTag->nextTag;
            }
        } while (blockTag != 0);
    }
    return releasedCount;
}

s32 poolReleaseNonMatching(s32 fieldNumber, s32 expected, s32 mask) {
    s32 releasedCount;
    PoolBlockTag *blockTag;

    blockTag = gPoolActiveTagHead;
    releasedCount = 0;
    if (blockTag != 0) {
        do {
            if ((blockTag->magic == POOL_BLOCK_MAGIC_LIVE) && ((blockTag->tagWords[fieldNumber] & mask) != expected)) {
                releasedCount += 1;
                poolBlockFree(&blockTag->tagWords[12]);
                blockTag = gPoolActiveTagHead;
            } else {
                blockTag = blockTag->nextTag;
            }
        } while (blockTag != 0);
    }
    return releasedCount;
}

/*
 * Inline form of poolBlockTagWordGet: the tag word fieldNumber of a live block, -1 otherwise. poolBlockWalkReport reads
 * tag words through it; the extra RTL it leaves for the loop optimizer (later folded away) is what keeps
 * 0xCF800000 from being hoisted into a saved register, as in the original.
 */
static inline s32 tagWordGet(void *payloadAddr, s32 fieldNumber) {
    PoolBlockTag *blockTag;

    blockTag = payloadAddr;
    blockTag = blockTag - 1;   /* the header is one block before the payload */
    if (blockTag->magic == POOL_BLOCK_MAGIC_LIVE) {
        return blockTag->tagWords[fieldNumber];
    }
    return -1;
}
/*
 * Walks the pool's live blocks and reports each by its owner key (tag word 1): an srs effect block looks up its
 * effect name and scans it back to the last '\\' path separator; three keys are skipped; any other key whose
 * id (tag word 0) xcKeyRecordName recognises is passed to func_001B6EB8. Stops at a block with an unknown magic.
 * Case order and the per-case continue statements are kept as written: they fix the original case-tree layout
 * and loop-invariant hoisting.
 */
void poolBlockWalkReport(void) {
    PoolBlockTag *blockTag;
    unsigned int key;
    signed char *name;
    signed char *separator;

    blockTag = gPoolActiveTagHead;
    while (blockTag != 0) {
        if (blockTag->magic == POOL_BLOCK_MAGIC_FREE) {
            blockTag = blockTag->nextTag;
            continue;
        }
        if (blockTag->magic != POOL_BLOCK_MAGIC_LIVE) {
            return;
        }
        key = tagWordGet(&blockTag[1], 1);
        switch (key) {
        case POOL_TAG_SKIP_800000:
            blockTag = blockTag->nextTag;
            continue;
        case POOL_TAG_EFFECT_PARAM:
            name = srsEffectPrepare(tagWordGet(&blockTag[1], 2));
            separator = name + strlen((char *)name);
            do {
                separator--;
            } while (*separator != '\\');
            break;
        case POOL_TAG_EFFECT:
            blockTag = blockTag->nextTag;
            continue;
        case POOL_TAG_SKIP_080000:
            blockTag = blockTag->nextTag;
            continue;
        default:
            if (xcKeyRecordName(blockTag->tagWords[0]) != 0) {
                func_001B6EB8(blockTag->tagWords[0]);
            }
            blockTag = blockTag->nextTag;
            continue;
        }
        blockTag = blockTag->nextTag;
    }
}

/* .sdata: the pool block tag words and the 4-byte name strings (each array is followed by its alignment fill). */
PoolBlockTag *gPoolActiveTagHead = 0;
s32 D_0055029C = 0;
/* Two more zero words before the "cf\\" string; nothing reads them. */
s32 D_005502A0 = 0;
s32 D_005502A4 = 0;
char D_005502A8[4] = "cf\\";
char D_005502B0[4] = "B22";
char D_005502B8[4] = "B21";
char D_005502C0[4] = "B20";
char D_005502C8[4] = "B19";
char D_005502D0[4] = "B18";
char D_005502D8[4] = "B17";
char D_005502E0[4] = "B16";
char D_005502E8[4] = "B15";
char D_005502F0[4] = "B14";
char D_005502F8[4] = "B13";
char D_00550300[4] = "B12";
char D_00550308[4] = "B11";
char D_00550310[4] = "B10";
char D_00550318[4] = "B09";
char D_00550320[4] = "B08";
char D_00550328[4] = "B07";
char D_00550330[4] = "B06";
char D_00550338[4] = "B05";
char D_00550340[4] = "B04";
char D_00550348[4] = "B03";
char D_00550350[4] = "B02";
char D_00550358[4] = "B01";
char D_00550360[4] = "M78";
char D_00550368[4] = "M57";
char D_00550370[4] = "M56";
char D_00550378[4] = "M55";
char D_00550380[4] = "M32";
char D_00550388[4] = "M11";
char D_00550390[4] = "M09";
char D_00550398[4] = "M02";
char D_005503A0[4] = "S04";
char D_005503A8[4] = "S02";
char D_005503B0[4] = "S01";
char D_005503B8[4] = "A01";
char D_005503C0[4] = "C24";
char D_005503C8[4] = "C23";
char D_005503D0[4] = "C22";
char D_005503D8[4] = "C21";
char D_005503E0[4] = "C20";
char D_005503E8[4] = "C19";
char D_005503F0[4] = "C18";
char D_005503F8[4] = "C17";
char D_00550400[4] = "C16";
char D_00550408[4] = "C15";
char D_00550410[4] = "C14";
char D_00550418[4] = "C13";
char D_00550420[4] = "C12";
char D_00550428[4] = "C11";
char D_00550430[4] = "C10";
char D_00550438[4] = "C09";
char D_00550440[4] = "C08";
char D_00550448[4] = "C07";
char D_00550450[4] = "C06";
char D_00550458[4] = "C05";
char D_00550460[4] = "C04";
char D_00550468[4] = "C03";
char D_00550470[4] = "C02";
char D_00550478[4] = "C01";
char D_00550480[4] = "E54";
char D_00550488[4] = "E53";
char D_00550490[4] = "E52";
char D_00550498[4] = "E50";
char D_005504A0[4] = "E49";
char D_005504A8[4] = "E47";
char D_005504B0[4] = "E45";
char D_005504B8[4] = "E44";
char D_005504C0[4] = "E43";
char D_005504C8[4] = "E42";
char D_005504D0[4] = "E39";
char D_005504D8[4] = "E38";
char D_005504E0[4] = "E37";
char D_005504E8[4] = "E35";
char D_005504F0[4] = "E32";
char D_005504F8[4] = "E31";
char D_00550500[4] = "E30";
char D_00550508[4] = "E28";
char D_00550510[4] = "E27";
char D_00550518[4] = "E26";
char D_00550520[4] = "E25";
char D_00550528[4] = "E22";
char D_00550530[4] = "E21";
char D_00550538[4] = "E20";
char D_00550540[4] = "E19";
char D_00550548[4] = "E18";
char D_00550550[4] = "E16";
char D_00550558[4] = "E15";
char D_00550560[4] = "E14";
char D_00550568[4] = "E12";
char D_00550570[4] = "E11";
char D_00550578[4] = "E10";
char D_00550580[4] = "E08";
char D_00550588[4] = "E07";
char D_00550590[4] = "E06";
char D_00550598[4] = "E05";
char D_005505A0[4] = "E04";
char D_005505A8[4] = "E03";
char D_005505B0[4] = "E02";
char D_005505B8[4] = "E01";
char D_005505C0[4] = ".sb";
