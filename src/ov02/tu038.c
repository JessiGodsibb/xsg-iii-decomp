/*
 * OV02 original TU 38: 0x00a8ddb8..0x00a8dee8 (4 functions)
 */
#include "common.h"
#include "main/srs.h"
#include "main/tu060.h"

#include "main/tu054.h"

int sbNativeSrsPrepare(void)
{
    struct CdFileRequest request;

    if ((unsigned int) (saveStateIndexGet() - 0xDA) >= 12) {
        return 1;
    }
    {
        request.path = (const char *) srsEffectPrepare(0x1003200A);
        request.fileBuffer = (void *) 0xA7C000;
        request.channel = 0;
        request.callback = 0;
        request.requestFlags = 0;
        xglCdReadRecordPrepare(&request);
    }
    return 1;
}

typedef int s32;
s32 func_001B60B8(s32 channel);

s32 cdChannelPollFlag(s32 unused, s32 *channelBusyFlag) {
    if (func_001B60B8(3) != 0) {
        *channelBusyFlag = 1;
    }
    return 1;
}

typedef struct SefRequest {
    unsigned char unmodeled_00[0x2C];
    int resource;                       /* +0x2C */
    unsigned char unmodeled_30[0x80 - 0x30];
} SefRequest;

void srsStartResourceLoad(int address, int arg1);
void sefObjectSetStateIdle(SefRequest *request);
void sefSpawnEffectFromRequest(SefRequest *request);

int sbNativeSrsSpawn(void)
{
    SefRequest request;
    int resource;

    if ((unsigned int) (saveStateIndexGet() - 0xDA) >= 12) {
        return 1;
    }
    {
        resource = 0x1003200A;
        srsStartResourceLoad(0xA7C000, 0);
        sefObjectSetStateIdle(&request);
        request.resource = resource;
        sefSpawnEffectFromRequest(&request);
    }
    return 1;
}

s32 srsReleaseEffectRecordsByResource(s32 address, s32 enable);

s32 overlayBlockEnable(void) {
    srsReleaseEffectRecordsByResource(0xA7C000, 1);
    return 1;
}
