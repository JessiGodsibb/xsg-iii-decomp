#include "common.h"
#include "shared.h"
#include "main/sound_driver.h"
#include "main/tu057.h"
#include "main/xc_decode.h"


/* Command ring (D_005A63B0): 32 records, written at D_00551410, read at D_00551412, pending count D_00551414. */
#define SOUND_RING_SIZE 0x20

/* Opcodes of struct SoundCommand. */
#define SOUND_CMD_STOP 0
#define SOUND_CMD_START 1
#define SOUND_CMD_PAUSE 2
#define SOUND_CMD_RESUME 3
#define SOUND_CMD_VOLUME 4

/* Driver state flags (D_00551416). */
#define SOUND_STATE_PLAYING 0x1
#define SOUND_STATE_PAUSED 0x2
#define SOUND_STATE_WAITING 0x4

/* Ticks per volume command: the wait (D_00551420) is SOUND_VOLUME_TICKS / fadeStep frames. */
#define SOUND_VOLUME_TICKS 0x80

/* Used when soundDriverPlay / soundDriverFadeStop / soundDriverSetMode get a negative argument. */
#define SOUND_DEFAULT_LEVEL 0x7F
#define SOUND_DEFAULT_FADE_STEP 2

/* A command record for soundCommandPush: the opcode, then two 16-bit parameters. */
struct SoundCommand {
    /* 0x0 */ s32 opcode;
    union {
        struct {
            /* 0x4 */ s16 level;
            /* 0x6 */ s16 driverMode; /* the fade step of a volume command */
        };
        /* 0x4 */ const char *entry; /* both halves written as one word (soundDriverPlay stores the lookup this way) */
    };
};

static s16 D_00551410;
static s16 D_00551412;
static s16 D_00551414;
static s16 D_00551416;
static struct SoundCommand D_005A63B0[SOUND_RING_SIZE];

/* Appends one command record to the 32-entry ring at D_005A63B0 (write index D_00551410, count D_00551414).
   Returns 1 when stored, 0 when the ring is full. */
s32 soundCommandPush(struct SoundCommand *command) {
    if (D_00551414 >= SOUND_RING_SIZE) {
        return 0;
    }
    D_005A63B0[D_00551410] = *command;
    D_00551414++;
    D_00551410 = (s16)(D_00551410 + 1) % SOUND_RING_SIZE;
    return 1;
}

typedef unsigned char u8;
typedef unsigned short u16;

s16 soundStateGetCounter(void) {
    return D_00551414;
}

static s32 D_00551418;
static s32 D_0055141C;
static s32 D_00551420;
void *memset();

void soundStateReset(void) {
    memset(D_005A63B0, 0, sizeof(D_005A63B0));
    D_00551410 = 0;
    D_00551412 = 0;
    D_00551414 = 0;
    D_00551416 = 0;
    D_00551418 = 0;
    D_0055141C = 0;
    D_00551420 = 0;
    soundSlotsReset();
}

void soundStateClearCounters(void) {
    D_00551410 = 0;
    D_00551412 = 0;
    D_00551414 = 0;
    D_00551416 = 0;
    D_00551418 = 0;
    soundSlotStop(0);
}

/* Per-frame sound driver step: while a volume change is waiting, counts its timer down;
   otherwise executes queued commands until the ring is empty or a command starts a wait. */
void soundDriverUpdate(void) {
    struct SoundCommand *rec;

    if (D_00551416 & SOUND_STATE_WAITING) {
        if (--D_00551420 <= 0) {
            D_00551420 = 0;
            D_00551416 = D_00551416 & ~SOUND_STATE_WAITING;
        }
    } else {
        while (D_00551414 != 0) {
            D_00551414--;
            rec = &D_005A63B0[D_00551412];
            D_00551412 = (s16)(D_00551412 + 1) % SOUND_RING_SIZE;
            switch (rec->opcode) {
            case SOUND_CMD_STOP:
                D_00551416 = 0;
                soundSlotStop(0);
                break;
            case SOUND_CMD_START:
                /* the start command carries a 32-bit entry in the two parameter halves */
                soundSlotStartNumbered(0, rec->entry);
                D_00551416 = D_00551416 | SOUND_STATE_PLAYING;
                break;
            case SOUND_CMD_PAUSE:
                soundSlotSetPause(0, 1);
                D_00551416 = D_00551416 | SOUND_STATE_PAUSED;
                break;
            case SOUND_CMD_RESUME:
                soundSlotSetPause(0, 0);
                D_00551416 = D_00551416 & ~SOUND_STATE_PAUSED;
                break;
            case SOUND_CMD_VOLUME:
                if (rec->driverMode == 0) {
                    D_00551420 = 0;
                    soundSlotSetVolume(0, rec->level, rec->driverMode);
                    D_00551416 = D_00551416 & ~SOUND_STATE_WAITING;
                } else {
                    D_00551420 = SOUND_VOLUME_TICKS / rec->driverMode;
                    soundSlotSetVolume(0, rec->level, rec->driverMode);
                    D_00551416 = D_00551416 | SOUND_STATE_WAITING;
                }
                break;
            }
            if (D_00551416 & SOUND_STATE_WAITING) {
                break;
            }
        }
    }
}

int soundDriverPlay(int key, int level, int fadeOutStep, int fadeInStep) {
    struct SoundCommand command;
    const char *lookup;

    if (level < 0) {
        level = SOUND_DEFAULT_LEVEL;
    }
    if (fadeOutStep < 0) {
        fadeOutStep = SOUND_DEFAULT_FADE_STEP;
    }
    if (fadeInStep < 0) {
        fadeInStep = SOUND_DEFAULT_FADE_STEP;
    }
    if (key != 0) {
        lookup = xcKeyRecordName(key);
        if (lookup == 0) {
            key = 0;
        }
    }
    if (key == 0) {
        command.opcode = SOUND_CMD_VOLUME;
        command.level = 0;
        command.driverMode = fadeOutStep;
        D_00551418 = 0;
        soundCommandPush(&command);
        command.opcode = SOUND_CMD_STOP;
        soundCommandPush(&command);
        return 1;
    }
    if (key == D_00551418) {
        D_0055141C = level;
        command.opcode = SOUND_CMD_VOLUME;
        command.level = level;
        command.driverMode = fadeInStep;
        soundCommandPush(&command);
        return 1;
    }
    command.opcode = SOUND_CMD_VOLUME;
    command.level = 0;
    command.driverMode = fadeOutStep;
    soundCommandPush(&command);
    command.opcode = SOUND_CMD_START;
    command.entry = lookup;
    soundCommandPush(&command);
    command.opcode = SOUND_CMD_VOLUME;
    command.driverMode = fadeInStep;
    command.level = level;
    soundCommandPush(&command);
    D_00551418 = key;
    D_0055141C = level;
    return 1;
}

/* Queues a volume fade to 0 (default fade step when negative), then stop. */
int soundDriverFadeStop(int fadeStep) {
    struct SoundCommand command;
    D_00551418 = 0;
    if (fadeStep < 0) {
        fadeStep = SOUND_DEFAULT_FADE_STEP;
    }
    command.opcode = SOUND_CMD_VOLUME;
    command.level = 0;
    command.driverMode = fadeStep;
    soundCommandPush(&command);
    command.opcode = SOUND_CMD_STOP;
    soundCommandPush(&command);
    return 1;
}

s32 soundDriverSendOpcode2(void) {
    struct SoundCommand command;

    command.opcode = 2;
    soundCommandPush(&command);
    return 1;
}

s32 soundDriverSetMode(s32 requestedMode)
{
  struct SoundCommand command;
  s32 driverMode;
  driverMode = requestedMode;
  if (driverMode < 0)
  {
    if (requestedMode)
    {
      driverMode = 2;
    }
    else
    {
      driverMode = 2;
    }
  }
  command.opcode = 4;
  command.level = 0;
  command.driverMode = 0;
  soundCommandPush(&command);
  command.opcode = 3;
  soundCommandPush(&command);
  command.opcode = 4;
  command.driverMode = driverMode;
  command.level = D_0055141C;
  soundCommandPush(&command);
  return 1;
}

/* .bss/.sbss, autobss: the uninitialized data of this file, in address order. */
static s16 D_00551410;
static s16 D_00551412;
static s16 D_00551414;
static s16 D_00551416;
static s32 D_00551418;
static s32 D_0055141C;
static s32 D_00551420;
static struct SoundCommand D_005A63B0[SOUND_RING_SIZE];
u64 D_005A64B0[162];
