#ifndef INCLUDE_MAIN_XC_DECODE_H
#define INCLUDE_MAIN_XC_DECODE_H

/* Payload header returned by xcLocatePayload: four optional sections, each at the header address plus its offset. */
typedef struct XcPayloadLinks {
    int firstOffset;
    int firstPresent;
    int secondOffset;
    int secondPresent;
    int thirdOffset;
    int thirdPresent;
    int fourthOffset;
    int fourthPresent;
    int fifthOffset;
    int fifthPresent;
} XcPayloadLinks;

void xcBlockClear(void *clearedBlock);
char *func_001B6DA0(int requestId);
int func_001B6CA8(const char *name, unsigned int key);
int func_001B6EB8(unsigned int key);
int func_001B6FF8(char *buffer, int key, char *suffix);

/* XcLoadCommand.flags bit: func_001B70F0 releases the read through xcObjectReleaseNotify. */
#define XC_LOAD_FLAG_RELEASE_NOTIFY 0x2

/* Load command handed to func_001B70F0/func_001B7190, cleared by xcBlockClear (0x18 bytes). The word at +0x0C is a
 * completion callback with the same type as CdFileRequest.callback; its pointer type (alias set) is what orders the
 * request stores in the original. */
typedef struct XcLoadCommand {
    int channel;                        /* +0x00: read queue index */
    int key;                            /* +0x04: file key resolved by func_001B6F18 */
    void *buffer;                       /* +0x08: destination (func_001B70F0) */
    void (*completionCallback)(void *); /* +0x0C */
    int callbackParam;                  /* +0x10 */
    int flags;                          /* +0x14: XC_LOAD_FLAG_* */
} XcLoadCommand;

/* func_001B7190 returns the new pool block or 0, func_001B70F0 a success flag. */
void *func_001B7190(XcLoadCommand *command);
int func_001B70F0(XcLoadCommand *command);

#endif /* INCLUDE_MAIN_XC_DECODE_H */
