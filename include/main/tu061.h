/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU061_H
#define INCLUDE_MAIN_TU061_H

/* Types owned by main/tu061 (the stream/payload loader) and shared with main/tu060. */

/* Payload header returned by xcLocatePayload. */
typedef struct XcDataSection {
    unsigned char unk_00[0x8];
    int headerWord08;              /* 0x08: read by func_001B9228 */
    int headerWord0C;              /* 0x0C: read by func_001B9228 */
    int contentOffset;             /* 0x10, added to the header address */
    int contentSize;               /* 0x14 */
} XcDataSection;

int func_001B9850(void);
int vmStreamPoll(int resetRequested);

#endif
