/* header_harvest: hand-maintained (the functions of ov02/scene_load). */
#ifndef INCLUDE_OV02_SCENE_LOAD_H
#define INCLUDE_OV02_SCENE_LOAD_H

#include "shared.h"

void battleInit(void);
void battleStepChainStart(void);
s32 battleSceneIsDone(void);
void battleSceneInit(void);
void sceneStartSubsystem(void);
void battleSceneTeardown(void);
void sceneStateSpinWait(void);

/* The script block at gSceneScriptHandlerBlock: battleStepSceneScript stores the script handler, gameOverSceneEnter the
 * clear colour. */
typedef struct SceneScriptBlock {
    unsigned char unmodeled_00[0x40];
    unsigned char color_b;              /* +0x40 */
    unsigned char color_g;              /* +0x41 */
    unsigned char color_r;              /* +0x42 */
    unsigned char color_a;              /* +0x43 */
    unsigned char unmodeled_44[0x190 - 0x44];
    void (*scriptHandler)(void);        /* +0x190 */
} SceneScriptBlock;

extern SceneScriptBlock gSceneScriptHandlerBlock[];

#endif /* INCLUDE_OV02_SCENE_LOAD_H */
