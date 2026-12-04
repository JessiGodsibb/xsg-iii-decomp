/*
 * OV02 original TU 38: 0x00a8ddb8..0x00a8dee8 (4 functions)
 */
#include "common.h"
#include "main/tu118.h"
#include "shared.h"
#include "main/srs.h"
#include "main/tu060.h"

#include "main/tu054.h"

/* The SRS effect group id, and the address its resource is loaded to and released from. */
#define SRS_EFFECT_GROUP_ID 0x1003200A
#define SRS_RESOURCE_ADDRESS 0xA7C000

/* Script command: prepares the SRS resource read for the save state indices 0xDA to 0xE5; other states return at once. */
int sbNativeSrsPrepare(void)
{
    struct CdFileRequest cdResourceRead;

    if ((unsigned int) (saveStateIndexGet() - 0xDA) >= 12) {
        return 1;
    }
    cdResourceRead.path = (const char *) srsEffectPrepare(SRS_EFFECT_GROUP_ID);
    cdResourceRead.fileBuffer = (void *) SRS_RESOURCE_ADDRESS;
    cdResourceRead.channel = 0;
    cdResourceRead.callback = 0;
    cdResourceRead.requestFlags = 0;
    xglCdReadRecordPrepare(&cdResourceRead);
    return 1;
}

s32 xglCdReadQueuedCount(s32 channel);

/* Wait step: sets the busy flag while CD channel 3 still has queued reads. */
s32 cdChannelPollFlag(s32 unused, s32 *channelBusyFlag) {
    if (xglCdReadQueuedCount(3) != 0) {
        *channelBusyFlag = 1;
    }
    return 1;
}

void srsStartResourceLoad(int address, int arg1);
void sefObjectSetStateIdle(SefSpawnRequest *request);
s32 sefSpawnEffectFromRequest(SefSpawnRequest *request);

/* Script command: loads the SRS resource and spawns its effect group, for the save state indices 0xDA to 0xE5. */
int sbNativeSrsSpawn(void)
{
    SefSpawnRequest spawnRequest;
    int effectGroupId;

    if ((unsigned int) (saveStateIndexGet() - 0xDA) >= 12) {
        return 1;
    }
    effectGroupId = SRS_EFFECT_GROUP_ID;
    srsStartResourceLoad(SRS_RESOURCE_ADDRESS, 0);
    sefObjectSetStateIdle(&spawnRequest);
    spawnRequest.groupId = effectGroupId;
    sefSpawnEffectFromRequest(&spawnRequest);
    return 1;
}

s32 srsReleaseEffectRecordsByResource(s32 address, s32 enable);

/* Releases the effect records of the SRS resource (the name is kept; the body only releases records). */
s32 overlayBlockEnable(void) {
    srsReleaseEffectRecordsByResource(SRS_RESOURCE_ADDRESS, 1);
    return 1;
}
