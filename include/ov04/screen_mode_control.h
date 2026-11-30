#ifndef INCLUDE_OV04_SCREEN_MODE_CONTROL_H
#define INCLUDE_OV04_SCREEN_MODE_CONTROL_H

#include "shared.h"
#include "main/tu278.h"
#include "ov04/edge_buffer.h"

/* Coordinate of one cell of the board at gEntryCellTable (see ov04/board.h). */
typedef struct EntryCoord {
    s16 cellGroupIndex;
    s16 rowIndex;
    s16 columnIndex;
} EntryCoord;

typedef union TransformPosition {
    Vector4 vector;
    DoublewordAlignedVector4 alignedVector; /* copied to the vectors of XenoActor */
    u64 words[2];
    int ivector[4];
} TransformPosition;

typedef struct Ov04MessageStep {
    TextStep step;
    u8 unmodeled_AC[4];
} Ov04MessageStep;

/* The position of a message; messageShow addresses w as element 3 of an array. */
typedef union MessagePosition {
    Vector4 vector;
    f32 components[4];
} MessagePosition;

typedef struct Ov04MessageTable {
    Ov04MessageStep messages[32];  /* 0x2290 */
    signed char messageActive[32]; /* 0x3890 */
    s16 messageKind[32];           /* 0x38B0 */
    s16 messageActor[32];          /* 0x38F0 */
    s16 messageTransform[32];      /* 0x3930 */
    MessagePosition messagePosition[32];   /* 0x3970 */
} Ov04MessageTable;

/* One line of the message log (0x130 bytes). Positions and heights count lines of text. */
typedef struct MessageLogLine {
    s16 state;                     /* 0x00: 0 in use, -1 free */
    u8 unmodeled_02[0xE];
    TextStep step;                 /* 0x10 */
    u8 unmodeled_BC[4];
    AlignedVector4 extent;         /* 0xC0: width, height, row and the row it moves from */
    f32 rowTo;                     /* 0xD0 */
    f32 top;                       /* 0xD4 */
    f32 scaleX;                    /* 0xD8 */
    f32 scaleY;                    /* 0xDC */
    s16 rowStep;                   /* 0xE0: -1 when the row does not move */
    s16 rowDuration;               /* 0xE2 */
    s16 scaleStep;                 /* 0xE4 */
    s16 scaleDuration;             /* 0xE6 */
    unsigned char text[0x48];      /* 0xE8 */
} MessageLogLine;

/* The OV04 screen state block at gScreenModeControlStorage (0x00AA9320). */
typedef struct ScreenModeControl {
    int modeBits;                  /* 0x0000: SCREEN_MODE_* */
    int previousModeBits;
    int pulseTimer;                /* 0x0008: frames, counted up every update */
    int waveStep;                  /* 0x000C: step of the title wave, 0..31 */
    int frameParity;                    /* 0x0010: not sure; 0 and 1 in turn, every frame */
    u8 unmodeled_0014[2];
    s16 screenMode;                /* 0x0016 */
    s16 returnScreenMode;          /* 0x0018 */
    s16 countdownTicks;            /* 0x001A: frames, -1 once the countdown has ended */
    s16 inputDelayTicks;           /* 0x001C: frames counted down every update; menu input waits while positive */
    s16 resultRows[2];             /* 0x001E: not sure; rows marked on the result screen */
    u8 unmodeled_0022[4];
    s16 unlockedStages;            /* 0x0026 */
    s16 liftTravel;                /* 0x0028: cells a lift travels */
    s16 menuTexts[11];             /* 0x002A: text handles of the menu entries, -1 after the last */
    u8 unmodeled_0040[2];
    s16 optionValueTexts[10];      /* 0x0042: text handles of the option values */
    u8 unmodeled_0056[6];
    int menuTextColors[10];        /* 0x005C: not sure; the colour each entry text was drawn with */
    u8 unmodeled_0084[0xA];
    s16 selectedStageGroup;        /* 0x008E */
    s16 stageMenuCount;           /* 0x0090: stages in selected group */
    s16 colorPulseFrame;           /* 0x0092: 0..254, steps by 8; pulses the selected menu entry */
    s16 unlockStep;                /* 0x0094: next unlock announcement, 26 when done */
    u8 unmodeled_0096[2];
    s16 menuColumn;                /* 0x0098 */
    s16 queuedRecordCount;         /* 0x009A: not sure; entries of gTitleInputCharacters in use, at most 8 */
    u8 unmodeled_009C[2];
    s16 menuCursor;                /* 0x009E: the selected entry of the open menu (menuCursorUpdate) */
    u8 unmodeled_00A0[4];
    s16 cancelButtons;             /* 0x00A4 */
    s16 savedMenuCursors[11];      /* 0x00A6: the cursor each menu returns to (menuCursorInit with mode 1) */
    s16 buttonHistory[32];         /* 0x00BC: pad buttons pressed on the screen, newest first */
    s16 soundTestHandle;           /* 0x00FC: voice of the playing sound test track */
    s16 boardLoadState;            /* 0x00FE: 0 idle, 1 old board leaves, 2 swap, 3 new board grows, 4 done */
    s16 boardLoadTimer;            /* 0x0100: frames in boardLoadState */
    s16 loadStage;                 /* 0x0102 */
    s16 loadMode;                  /* 0x0104 */
    EntryCoord cursor;             /* 0x0106 */
    EntryCoord target;             /* 0x010C: the placement target while SCREEN_MODE_PLACING is set */
    s16 targetDirection;           /* 0x0112: LIFT_DIRECTION_* of the last target move */
    s16 cachedCellEntry;           /* 0x0114: also the selected entry of gScreenEffectTable */
    s16 lastMessage;               /* 0x0116 */
    f32 cameraMoveHeading;          /* 0x0118: heading used for camera-relative movement */
    s16 backgroundEnabled;         /* 0x011C */
    s16 backgroundFrame;           /* 0x011E */
    s16 fadeFrame;                 /* 0x0120 */
    s16 nextKind;                  /* 0x0122 */
    int soundHandle;               /* 0x0124 */
    s16 unk_0128;                  /* 0x0128: cleared by the OV04 main loop */
    s16 music;                     /* 0x012A */
    u8 unmodeled_012C[4];
    u64 unk_130;                   /* 0x0130: not sure; only cleared (messageLogInit) */
    s16 messageLogNext;            /* 0x0138: the line of messageLog written next */
    u8 unmodeled_013A[2];
    f32 messageLogScroll;          /* 0x013C: first row shown */
    f32 messageLogRows;            /* 0x0140: rows shown */
    u8 unmodeled_0144[0xC];
    f32 messageLogX;               /* 0x0150 */
    f32 messageLogY;               /* 0x0154 */
    u8 unmodeled_0158[8];
    f32 messageLogTargetX;         /* 0x0160 */
    f32 messageLogTargetY;         /* 0x0164 */
    u8 unmodeled_0168[8];
    f32 unk_170;                   /* 0x0170: not sure; approaches unk_174, only the reset reads it */
    f32 unk_174;
    f32 messageLogScale;           /* 0x0178 */
    f32 messageLogTargetScale;     /* 0x017C */
    s16 messageLogTimer;           /* 0x0180: frames until the log moves off the screen */
    u8 unmodeled_0182[0xE];
    MessageLogLine messageLog[8];  /* 0x0190 */
    Vector4 cameraPosition;        /* 0x0B10 */
    TransformPosition cameraSmoothedFocus; /* 0x0B20: smoothed camera focus */
    /* 0x0B30: the camera. Not sure of the roles of the three values: they are saved with a board (BoardImage at
       +0x1700) and set by script command 0, which gives the two angles in degrees and the third in hundredths. */
    TransformPosition cameraFocus; /* 0x0B30 */
    TransformPosition cameraFocusTarget; /* 0x0B40 */
    f32 cameraDistance;            /* 0x0B50 */
    f32 cameraDistanceTarget;      /* 0x0B54 */
    f32 cameraPitch;               /* 0x0B58 */
    f32 cameraPitchTarget;         /* 0x0B5C */
    f32 cameraYaw;                 /* 0x0B60: radians */
    f32 cameraYawTarget;           /* 0x0B64 */
    f32 cameraDistanceHome;        /* 0x0B68 */
    f32 cameraPitchHome;           /* 0x0B6C */
    f32 cameraYawHome;             /* 0x0B70 */
    s16 stageGroup;                /* 0x0B74 */
    s16 stageNumber;               /* 0x0B76: not sure; other screens split it as stageNumber / 10 */
    u8 unmodeled_0B78[8];
    TransformPosition boardOrigin; /* 0x0B80: world position of cell (0, 0, 0) */
    s16 placedKindAD;              /* 0x0B90 */
    s16 placedKindC;               /* 0x0B92 */
    s16 placedKindD;               /* 0x0B94 */
    s16 cellTransforms[19 * 8 * 19]; /* 0x0B96: the transform slot of each board cell (boardCellTransformSetup) */
    EntryCoord spawnPoints[4];     /* 0x2226: the start cells of the moving actors, used in turn (actorTableSpawn) */
    s16 spawnCharacters[4];        /* 0x223E: the character each start spawns, 4 a random one */
    s16 unk_2246[5];               /* 0x2246: cleared by the OV04 main loop */
    u8 unmodeled_2250[2];
    s16 speedLevel;                /* 0x2252: index of the speed tables; slow lift sounds when > 0 */
    s16 liftState[4];              /* 0x2254: LIFT_STATE_* of each lane */
    s16 liftHeight[4];             /* 0x225C: cells each lane's lifts are raised */
    s16 liftTimer[4];              /* 0x2264: frames in the current lane state */
    s16 liftPad[4];                /* 0x226C: controller port of each lift lane */
    s16 spawnDelayTicks;          /* 0x2274: initialized to 30 for play */
    s16 comboCount;                /* 0x2276 */
    s16 comboTimer;                /* 0x2278 */
    s16 displayLimit;              /* 0x227A: final denominator in the HUD text; not sure what limits it */
    s16 progressCount;             /* 0x227C: capped at 9999 */
    s16 displayCount;              /* 0x227E: capped at 99 */
    s16 spawnedCount;              /* 0x2280: not sure; actors spawned while SCREEN_MODE 0x100 is clear */
    s16 spawnCursor;               /* 0x2282: the spawn point used last, 0..3 */
    s16 spawnRateIndex;           /* 0x2284: cleared for play */
    s16 score[2];                  /* 0x2286: capped at 10000 */
    /* 0x228A: demo input. Held buttons of both pads while SCREEN_MODE_DEMO_INPUT (0x10) is set; while recording
       (flag 0x400), the pad button of the lift lane under the standing actor. */
    u16 demoButtons;
    u8 unmodeled_228C[4];
    Ov04MessageTable messageTable; /* 0x2290 */
    f32 textX[32];                 /* 0x3B70 */
    f32 textY[32];                 /* 0x3BF0 */
    f32 textWidth[32];             /* 0x3C70 */
    f32 textHeight[32];            /* 0x3CF0 */
    u8 unmodeled_3D70[0x60];
    EdgeVertexBuffer edgeBuffers[3]; /* 0x3DD0: light set and edge endpoints */
    Vector4 fadeColor;             /* 0x4250 */
    void *modelBuffers[5];         /* 0x4260: the model file buffers of the character select (characterSelectUpdate) */
    void *motionBuffers[5];        /* 0x4274: the motion file buffers, as modelBuffers */
    s8 stageCacheLoaded[100];      /* 0x4288: not sure; one flag per stage */
    u8 unmodeled_42EC[4];
} ScreenModeControl;                /* 0x42F0: gEffectRecordBase follows */

extern ScreenModeControl gScreenModeControlStorage;

/* Bits of ScreenModeControl.modeBits whose meaning the code shows; the others stay literal. */
#define SCREEN_MODE_PAUSED 0x1               /* the actors, lifts and transforms stand still */
#define SCREEN_MODE_DEMO_INPUT 0x10          /* the pads are replaced by demoButtons (script command) */
#define SCREEN_MODE_PLACING 0x01000000
#define SCREEN_MODE_LOCKED 0x02000000
#define SCREEN_MODE_SOUND_TEST 0x10000000

#endif
