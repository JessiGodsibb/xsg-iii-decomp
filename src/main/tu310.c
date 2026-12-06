#include "common.h"
#include "main/xgl_render.h"

#include "main/xgl_2.h"
#include "main/tu007.h"
#include "main/tu323.h"

typedef int s32;

typedef unsigned char u8;

typedef unsigned short u16;

typedef float f32;

/* Record returned by channelTableSelectedEndGet / movieFirstStateGet; movieSlotIndex picks an entry of a movie table. */
typedef struct MovieState
{
  u8 unk00[4];
  s32 movieSlotIndex;
} MovieState;

/* gMovieObject holds the address of the movie object; the buffer at its +0x30 receives the text that sprintf formats.
 * Only the address of textBuffer is used; its size is not confirmed. */
typedef struct MovieObject
{
  u8 unk00[0x30];
  u8 textBuffer[1];
} MovieObject;

/* Records of 0xA0 bytes; the parameter word sits at offset 4 of each record. */
typedef struct ChannelParams
{
  const char *name;
  s32 channelSetting;
  u8 unk08[0x7C];
  s32 unk84;
  s32 unk88;
  void *unk8C;
  void *unk90;
  void *unk94;
  void *unk98;
  s32 unk9C;
} ChannelParams;

/* Four f32 slots at +0x80 of a latch record (the float writes of movieTestInit read them as the union view). */
typedef union MovieFloatWord
{
  f32 f;
  s32 i;
} MovieFloatWord;

/* A latch record: gMovieLatchTable05/02 entries point at one. The load results are the words movieTestInit
 * stores from testLoadFile; the gaps are not modelled. */
typedef struct MovieLatchRecord
{
  u8 unk00[0x80];
  MovieFloatWord latchFillSlots[3];
  u8 unk8C[0x504 - 0x8C];
  s32 latchFileWord504;
  s32 latchFileWord508;
  s32 loadResult50C;
  u8 unk510[0x514 - 0x510];
  s32 latchFileWord514;
  u8 unk518[0x530 - 0x518];
  s32 latchFileWord530;
} MovieLatchRecord;

extern s32 gMovieFormatArgs[];
static s32 gMovieLatchTable05[6];
static s32 gMovieLatchTable02[6];
extern s32 gMoviePlayBankOneSelector[];
extern s32 gMoviePlayBankOneOffsets[];
extern s32 gMoviePlayBankTwoSelector[];
extern s32 gMoviePlayBankTwoOffsets[];
extern s32 gMoviePlayBankThreeSelector[];
extern s32 gMoviePlayBankThreeOffsets[];
extern s32 gMoviePlayBankFourSelector[];
extern s32 gMoviePlayBankFourOffsets[];
extern s32 gMoviePlayBankFiveSelector[];
extern s32 gMoviePlayBankFiveOffsets[];
extern s32 gMoviePlayBankSixSelector[];
extern s32 gMoviePlayBankSixOffsets[];
extern s32 gMoviePlayFloatBankASelector[];
extern f32 gMoviePlayFloatBankAValues[];
extern s32 gMoviePlayFloatBankBSelector[];
extern f32 gMoviePlayFloatBankBValues[];
extern PadRecord PadData[2];
extern ChannelParams gMovieChannelsResetA[];
extern ChannelParams gMovieChannelsResetB[];
extern ChannelParams gMovieLatchChannels[];
extern ChannelParams gMovieChannelsResetC[];
extern ChannelParams gMovieChannelsResetD[];
extern ChannelParams gMovieChannelsResetE[];
s32 sprintf();
MovieState *movieFirstStateGet();
s32 channelTableSelectedEndGet();

#define movieSelectedState() ((MovieState *) channelTableSelectedEndGet())

s32 cycleStepARange255();
s32 cycleStepBRange255();
s32 cycleStepARange512();
s32 cycleStepBRange512();
s32 xglCameraSetWindow();
s32 xglStudioSelectGetActiveCamera();
s32 fptodp(f32);
void envCameraSetFullWindow(void);
s32 XenoActorReleaseAll();
s32 slotReleaseAllPools();
extern char gMovieFormatDefault[];
extern const char D_0053C3A8[];
extern const char D_0053C3B8[];
extern const char D_0053C3C8[];
extern const char D_0053C3D8[];
extern const char D_0053C3E8[];
extern const char D_0053C3F8[];
extern const char D_0053C408[];
extern const char D_0053C418[];
extern const char D_0053C428[];
extern const char D_0053C438[];
extern const char D_0053C440[];
extern const char D_0053C450[];
extern const char D_0053C460[];
extern const char D_0053C470[];
extern const char D_0053C480[];
extern const char D_0053C490[];
extern const char D_0053C4A0[];
extern const char D_0053C4B0[];
extern const char D_0053C4C0[];
extern const char D_0053C4D0[];
extern const char D_0053C4D8[];
extern const char D_0053C4E8[];
extern const char D_0053C4F8[];
extern const char D_0053C508[];
extern const char D_0053C518[];
extern const char D_0053C528[];
extern const char D_0053C538[];
extern const char D_0053C548[];
extern const char D_0053C558[];
extern const char D_0053C568[];
extern const char D_0053C578[];
extern const char D_0053C588[];
extern const char D_0053C598[];
extern const char D_0053C5A8[];
extern const char D_0053C5B0[];
extern const char D_0053C5C0[];
extern const char D_0053C5C8[];
extern const char D_0053C5D8[];
extern const char D_0053C5E8[];
extern const char D_0053C5F8[];
extern const char D_0053C608[];
extern const char D_0053C618[];
extern const char D_0053C628[];
extern const char D_0053C638[];
extern const char D_0053C648[];
extern const char D_0053C658[];
extern const char D_0053C670[];
extern const char D_0053C680[];
extern const char D_0053C690[];
extern const char D_0053C6A0[];
extern const char D_0053C6B0[];
extern const char D_0053C6C0[];
extern const char D_0053C6D0[];
extern const char D_0053C6E0[];
extern const char D_0053C6F0[];
extern const char D_0053C700[];
extern const char D_0053C710[];
extern const char D_0053C720[];
extern const char D_0053C730[];
extern const char D_0053C740[];
extern const char D_0053C750[];
extern const char D_0053C760[];
extern const char D_0053C770[];
extern const char D_0053C780[];
extern const char D_0053C790[];
extern const char D_0053C7A0[];
extern const char D_0053C7B0[];
extern const char D_0053C7C0[];
extern const char D_0053C7D8[];
extern const char D_0053C7E0[];
extern const char D_0053C7E8[];
extern const char D_0053C7F8[];
extern const char D_0053C808[];
extern const char D_0053C818[];
extern const char D_0053C828[];
extern const char D_0053C830[];
extern const char D_0053C838[];
extern const char D_0053C848[];
extern const char D_0053C858[];
extern const char D_0053C870[];
extern const char D_0053C880[];
extern const char D_0053C890[];
extern const char D_0053C8A0[];
extern const char D_0053C8A8[];
extern const char D_0053C8B8[];
extern const char D_0053C8C8[];
extern const char D_0053C8D8[];
extern const char D_0053C8E8[];
extern const char D_0053C8F8[];
extern const char D_0053C908[];
extern const char D_0053C918[];
extern const char D_0053C928[];
extern const char D_0053C938[];
extern const char D_0053C948[];
extern const char D_0053C958[];
extern const char D_0053C968[];
extern const char D_0053C978[];
extern const char D_0053C988[];
extern const char D_0053C998[];
extern const char D_0053C9A8[];
extern const char D_0053C9B8[];
extern const char D_0053C9D0[];
extern const char D_0053C9D8[];
extern const char D_0053C9E0[];
extern const char D_0053C9E8[];
extern const char D_0053C9F0[];
extern const char D_0053C9F8[];
extern const char D_0053CA08[];
extern const char D_0053CA18[];
extern const char D_0053CA28[];
extern const char D_0053CA38[];
extern const char D_0053CA48[];
extern const char D_0053CA58[];
extern const char D_0053CA68[];
extern const char D_0053CA78[];
extern const char D_0053CA88[];
extern const char D_0053CA98[];
extern const char D_0053CAA8[];
extern const char D_0053CAB8[];
extern const char D_0053CAC8[];
extern const char D_0053CAD8[];
extern const char D_0053CAE8[];
extern const char D_0053CAF8[];
extern const char D_0053CB08[];
extern const char D_0053CB18[];
extern const char D_0053CB28[];
extern const char D_0053CB38[];
extern const char D_0053CB48[];
extern const char D_0053CB58[];
extern const char D_0053CB68[];
extern const char D_0053CB78[];
extern const char D_0053CB88[];
extern const char D_0053CB98[];
extern const char D_0053CBA8[];
extern const char D_0053CBB8[];
extern const char D_0053CBC8[];
extern const char D_0053CBD8[];
extern const char D_0053CBE8[];
extern const char D_0053CBF8[];
extern const char D_0053CC08[];
extern const char D_0053CC18[];
extern const char D_0053CC28[];
extern const char D_0053CC38[];
extern const char D_0053CC50[];
extern const char D_0053CC68[];
extern const char D_0053CC80[];
extern const char D_0053CC98[];
extern const char D_0053CCB0[];
extern const char D_0053CCC8[];
extern const char D_0053CCE0[];
extern const char D_0053CCF0[];
extern const char D_0053CD00[];
extern const char D_0053CD10[];
extern const char D_0053CD20[];
extern const char D_0053CD30[];
extern const char D_0053CD40[];
extern const char D_0053CD50[];
extern const char D_0053CD60[];
extern const char D_0053CD70[];
extern const char D_0053CD80[];
extern const char D_0053CD90[];
extern const char D_0053CDA0[];
extern const char D_0053CDB0[];
extern const char D_0053CDC0[];
extern const char D_0053CDD0[];
extern const char D_0053CDE0[];
extern const char D_0053CDF0[];
extern const char D_0053CE00[];
extern const char D_0053CE10[];
extern const char D_0053CE20[];
extern const char D_0053CE30[];
extern const char D_0053CE40[];
extern const char D_0053CE50[];
extern const char D_0053CE60[];
extern const char D_0053CE70[];
extern const char D_0053CE80[];
extern const char D_0053CE90[];
extern const char D_0053CEA0[];
extern const char D_0053CEB0[];
extern const char D_0053CEC0[];
extern const char D_0053CED0[];
extern const char D_0053CEE0[];
extern const char D_0053CEF0[];
extern const char D_0053CEF8[];
extern const char D_0053CF00[];
extern const char D_0053CF10[];
extern const char D_0053CF18[];
extern const char D_0053CF20[];
extern const char D_0053CF28[];
extern const char D_0053CF30[];
extern const char D_0053CF38[];
extern const char D_0053CF40[];
extern const char D_0053CF48[];
extern const char D_0053CF80[];
extern const char D_0053CFB8[];
extern const char D_0053CFE8[];
extern const char D_0053D018[];
extern const char D_0053D048[];
extern const char D_0053D078[];
extern const char D_0053D0B0[];
extern const char D_0053D0E8[];
extern const char D_0053D128[];
extern const char D_0053D168[];
extern const char D_0053D1A8[];
extern const char D_0053D1E8[];
extern const char D_0053D228[];
extern const char D_0053D258[];
extern const char D_0053D288[];
extern const char D_0053D2B8[];
extern unsigned char gChannelTableSetStorage[];
extern unsigned char gMovieFormatBank03[];

/* .sdata: the movie menu's small values and texts, in address order. */
XglCamera *gMovieTestCamera = 0;

s32 gMovieLatchValue05 = 0;

s32 gMovieLatchValue02 = 0;

MovieObject *gMovieObject = (MovieObject *) gChannelTableSetStorage;

char D_00550E88[] = "SUB";

char D_00550E90[] = "ADD";

char D_00550E98[] = "MOD";

void moviePlayFromStateTable(void) {
    unsigned char *formatString;
    s32 *formatArgTable;
    unsigned char *textBuffer;
    MovieState *auxFirstMovieSlot;

    formatString = "%s";
    formatArgTable = gMovieFormatArgs;
    textBuffer = gMovieObject->textBuffer;
    auxFirstMovieSlot = movieFirstStateGet();
    sprintf(textBuffer, formatString, formatArgTable[auxFirstMovieSlot->movieSlotIndex]);
}

void movieCueActivate02(void) {
    cyclicValueStepDown(channelTableSelectedEndGet() + 4, 1, 0, 2);
}

void movieCueDeactivate02(void) {
    cyclicValueStepUp(channelTableSelectedEndGet() + 4, 1, 0, 2);
}

void moviePlayStateIndex(void) {
    unsigned char *formatString;
    unsigned char *textBuffer;
    MovieState *auxFirstMovieSlot;

    formatString = "0%04xh";
    textBuffer = gMovieObject->textBuffer;
    auxFirstMovieSlot = movieFirstStateGet();
    sprintf(textBuffer, formatString, auxFirstMovieSlot->movieSlotIndex);
}

/* Three colour channels (red, green, blue); the low byte of each channelSetting is the component. */
extern ChannelParams gEnvParams[];

void envFlagsCopyFromParams(void)
{
  gEnvFlags.color.red = gEnvParams[0].channelSetting;
  gEnvFlags.color.green = gEnvParams[1].channelSetting;
  gEnvFlags.color.blue = gEnvParams[2].channelSetting;
}

void envFlagsRefreshA(void) {
    cycleStepARange255();
    envFlagsCopyFromParams();
}

void envFlagsRefreshB(void) {
    cycleStepBRange255();
    envFlagsCopyFromParams();
}

void envParamsResetAndCopy(void)
{
  gEnvParams[0].channelSetting = 0x30;
  gEnvParams[1].channelSetting = 0x30;
  gEnvParams[2].channelSetting = 0x30;
  envFlagsCopyFromParams();
}

extern ChannelParams gEnvCameraParams[];

void envApplyActiveCameraParams(void)
{
  ChannelParams *channelParams;
  s32 activeCamera;

  activeCamera = xglStudioSelectGetActiveCamera(0);
  channelParams = gEnvCameraParams;
  xglCameraSetWindow(activeCamera, channelParams[0].channelSetting, channelParams[1].channelSetting, channelParams[2].channelSetting, channelParams[3].channelSetting);
}

void envCameraRefreshA(void) {
    cycleStepARange512();
    envApplyActiveCameraParams();
}

void envCameraRefreshB(void) {
    cycleStepBRange512();
    envApplyActiveCameraParams();
}

/* Environment camera window (proposed envCameraSetFullWindow): gEnvCameraParams 0..3 get the window 0, 0, 512, 448
 * and the active camera applies it. */
void envCameraSetFullWindow(void) {
    s32 windowWidth = 512;

    gEnvCameraParams[3].channelSetting = 448;
    gEnvCameraParams[2].channelSetting = windowWidth;
    gEnvCameraParams[1].channelSetting = 0;
    gEnvCameraParams[0].channelSetting = 0;
    envApplyActiveCameraParams();
}

extern ChannelParams gMovieChannelParams00[];
void movieChannelSeed00(void);

/* Seeds channel table gMovieChannelParams00 (gMovieChannelEnable[0] of movieChannelSlotsUpdate, proposed
 * movieChannelSeed00); called by movieChannelsInit. */
void movieChannelSeed00(void) {
    ChannelParams *channelParams = gMovieChannelParams00;
    channelParams[0].channelSetting = 0x40;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0;
    channelParams[4].channelSetting = 0;
    channelParams[5].channelSetting = 0;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
}

void movieNoOpStub01(void) {

}

void movieCueActivateAuto04(void)
{
  cyclicValueStepDown(channelTableSelectedEndGet() + 4, (PadData[0].held & PAD_SQUARE) ? 0xA : 1, 4, 0x200);
}

void movieCueDeactivateAuto04(void)
{
  cyclicValueStepUp(channelTableSelectedEndGet() + 4, (PadData[0].held & PAD_SQUARE) ? 0xA : 1, 4, 0x200);
}

extern ChannelParams gMovieChannelParams01[];
void movieChannelSeed01(void);

/* Seeds channel table gMovieChannelParams01 (gMovieChannelEnable[1], proposed movieChannelSeed01); called by
 * movieChannelsInit. */
void movieChannelSeed01(void) {
    ChannelParams *channelParams = gMovieChannelParams01;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[3].channelSetting = 4;
    channelParams[4].channelSetting = 0x40;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[5].channelSetting = 0;
    channelParams[6].channelSetting = 1;
}

void movieNoOpStub02(void) {

}

void movieCueActivateAuto03(void)
{
  cyclicValueStepDown(channelTableSelectedEndGet() + 4, (PadData[0].held & PAD_SQUARE) ? 0xA : 1, 3, 0x200);
}

void movieCueDeactivateAuto03(void)
{
  cyclicValueStepUp(channelTableSelectedEndGet() + 4, (PadData[0].held & PAD_SQUARE) ? 0xA : 1, 3, 0x200);
}

extern ChannelParams gMovieChannelParams02[];
void movieChannelSeed02(void);

/* Seeds channel table gMovieChannelParams02 (gMovieChannelEnable[2], proposed movieChannelSeed02); called by
 * movieChannelsInit. */
void movieChannelSeed02(void) {
    ChannelParams *channelParams = gMovieChannelParams02;

    channelParams[0].channelSetting = 0xFFFF;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 512;
    channelParams[4].channelSetting = 512;
    channelParams[5].channelSetting = 42;
    channelParams[6].channelSetting = 128;
    channelParams[7].channelSetting = 128;
    channelParams[8].channelSetting = 128;
    channelParams[9].channelSetting = 64;
    channelParams[10].channelSetting = 0;
    channelParams[11].channelSetting = 1;
}

void movieNoOpStub03(void) {

}

extern ChannelParams gMovieChannelParams03[];
void movieChannelSeed03(void);

/* Seeds channel table gMovieChannelParams03 (gMovieChannelEnable[3], proposed movieChannelSeed03); called by
 * movieChannelsInit. */
void movieChannelSeed03(void) {
    ChannelParams *channelParams = gMovieChannelParams03;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[1].channelSetting = 7;
    channelParams[2].channelSetting = 8;
    channelParams[3].channelSetting = 8;
    channelParams[4].channelSetting = 0x40;
    channelParams[5].channelSetting = 0;
    channelParams[6].channelSetting = 0;
}

void movieNoOpStub04(void) {

}

extern ChannelParams gMovieChannelParams04[];
void movieChannelSeed04(void);

/* Seeds channel table gMovieChannelParams04 (gMovieChannelEnable[4], proposed movieChannelSeed04); called by
 * movieChannelsInit. */
void movieChannelSeed04(void) {
    ChannelParams *channelParams = gMovieChannelParams04;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[1].channelSetting = 0x40;
    channelParams[2].channelSetting = 0x10;
    channelParams[3].channelSetting = 0x20;
    channelParams[4].channelSetting = 0x20;
    channelParams[5].channelSetting = 0x80;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
}

void movieNoOpStub05(void) {

}

extern ChannelParams gMovieChannelParams05[];
void movieChannelSeed05(void);

/* Seeds channel table gMovieChannelParams05 (gMovieChannelEnable[5], proposed movieChannelSeed05); called by
 * movieChannelsInit. */
void movieChannelSeed05(void) {
    ChannelParams *channelParams = gMovieChannelParams05;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[1].channelSetting = 0x20;
    channelParams[2].channelSetting = 0xC0;
    channelParams[3].channelSetting = 0x20;
    channelParams[4].channelSetting = 0x20;
    channelParams[5].channelSetting = 0xC0;
    channelParams[6].channelSetting = 0x20;
    channelParams[7].channelSetting = 0x80;
    channelParams[8].channelSetting = 0;
}

void movieNoOpStub06(void) {

}

extern ChannelParams gMovieChannelParams06[];
void movieChannelSeed06(void);

/* Seeds channel table gMovieChannelParams06 (gMovieChannelEnable[6], proposed movieChannelSeed06); called by
 * movieChannelsInit. */
void movieChannelSeed06(void) {
    ChannelParams *channelParams = gMovieChannelParams06;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0x40;
    channelParams[4].channelSetting = 0x20;
    channelParams[5].channelSetting = 0x80;
    channelParams[6].channelSetting = 0x80;
    channelParams[7].channelSetting = 0x20;
    channelParams[8].channelSetting = 0x80;
    channelParams[9].channelSetting = 0;
    channelParams[10].channelSetting = 0;
}

void movieNoOpStub07(void) {

}

extern ChannelParams gMovieChannelParams07[];
void movieChannelSeed07(void);

/* Seeds channel table gMovieChannelParams07 (gMovieChannelEnable[7], proposed movieChannelSeed07); called by
 * movieChannelsInit. */
void movieChannelSeed07(void) {
    ChannelParams *channelParams = gMovieChannelParams07;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0x40;
    channelParams[4].channelSetting = 0x10;
    channelParams[5].channelSetting = 0x80;
    channelParams[6].channelSetting = 0x80;
    channelParams[7].channelSetting = 0x20;
    channelParams[8].channelSetting = 0x80;
    channelParams[9].channelSetting = 0;
    channelParams[10].channelSetting = 0;
}

void movieNoOpStub08(void) {

}

void movieChannelResetA(void)
{
  ChannelParams *channelParams = gMovieChannelsResetA;
  channelParams[0].channelSetting = 0xE0;
  channelParams[1].channelSetting = 3;
  channelParams[2].channelSetting = 0xC0;
  channelParams[3].channelSetting = 0;
}

void movieNoOpStub09(void) {

}

void movieChannelResetB(void)
{
  ChannelParams *channelParams = gMovieChannelsResetB;
  channelParams[0].channelSetting = 0xE0;
  channelParams[1].channelSetting = 0xFF;
  channelParams[2].channelSetting = 0;
}

void moviePlayerLatchStateA(void) {
    ChannelParams *latchChannels;
    s32 selectedSlotA;
    s32 selectedSlotB;
    s32 selectedSlotC;

    latchChannels = gMovieLatchChannels;
    cycleStepARange255();
    latchChannels = gMovieLatchChannels;
    selectedSlotA = movieSelectedState()->movieSlotIndex;
    latchChannels[3].channelSetting = selectedSlotA;
    selectedSlotB = movieSelectedState()->movieSlotIndex;
    latchChannels[4].channelSetting = selectedSlotB;
    selectedSlotC = movieSelectedState()->movieSlotIndex;
    latchChannels[5].channelSetting = selectedSlotC;
}

void moviePlayerLatchStateB(void) {
    ChannelParams *latchChannels;
    s32 selectedSlotA;
    s32 selectedSlotB;
    s32 selectedSlotC;

    latchChannels = gMovieLatchChannels;
    cycleStepBRange255();
    latchChannels = gMovieLatchChannels;
    selectedSlotA = movieSelectedState()->movieSlotIndex;
    latchChannels[3].channelSetting = selectedSlotA;
    selectedSlotB = movieSelectedState()->movieSlotIndex;
    latchChannels[4].channelSetting = selectedSlotB;
    selectedSlotC = movieSelectedState()->movieSlotIndex;
    latchChannels[5].channelSetting = selectedSlotC;
}

void movieChannelSeed10(void);

/* Seeds the latch channel table gMovieLatchChannels (gMovieChannelEnable[10], proposed
 * movieChannelSeed10); called by movieChannelsInit. */
void movieChannelSeed10(void) {
    ChannelParams *channelParams = gMovieLatchChannels;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[1].channelSetting = 1;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0x80;
    channelParams[4].channelSetting = 0x80;
    channelParams[5].channelSetting = 0x80;
    channelParams[6].channelSetting = 0x80;
    channelParams[7].channelSetting = 0x80;
    channelParams[8].channelSetting = 1;
    channelParams[9].channelSetting = 0;
}

void movieNoOpStub10(void) {

}

void movieCueActivate02Twin(void) {
    cyclicValueStepDown(channelTableSelectedEndGet() + 4, 1, 0, 2);
}

void movieCueDeactivate02Twin(void) {
    cyclicValueStepUp(channelTableSelectedEndGet() + 4, 1, 0, 2);
}

void moviePlayBank01(void) {
    sprintf(gMovieObject->textBuffer, "%s", gMoviePlayBankOneOffsets[gMoviePlayBankOneSelector[0]]);
}

extern ChannelParams gMovieChannelParams11[];
void movieChannelSeed11(void);

/* Seeds channel table gMovieChannelParams11 (gMovieChannelEnable[11], proposed movieChannelSeed11); called by
 * movieChannelsInit. */
void movieChannelSeed11(void) {
    ChannelParams *channelParams = gMovieChannelParams11;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[1].channelSetting = 1024;
    channelParams[2].channelSetting = 255;
    channelParams[3].channelSetting = 255;
    channelParams[4].channelSetting = 255;
    channelParams[8].channelSetting = 256;
    channelParams[9].channelSetting = 224;
    channelParams[5].channelSetting = 128;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
    channelParams[10].channelSetting = 128;
    channelParams[11].channelSetting = 128;
}

void movieNoOpStub11(void) {

}

void movieCueActivate01(void) {
    cyclicValueStepDown(channelTableSelectedEndGet() + 4, 1, 0, 1);
}

void movieCueDeactivate01(void) {
    cyclicValueStepUp(channelTableSelectedEndGet() + 4, 1, 0, 1);
}

void moviePlayBank02(void) {
    sprintf(gMovieObject->textBuffer, "%s", gMoviePlayBankTwoOffsets[gMoviePlayBankTwoSelector[0]]);
}

void movieChannelResetC(void)
{
  ChannelParams *channelParams = gMovieChannelsResetC;
  channelParams[0].channelSetting = 0xFFFF;
  channelParams[2].channelSetting = 0x14;
  channelParams[3].channelSetting = 5;
  channelParams[4].channelSetting = 0x80;
  channelParams[1].channelSetting = 0;
  channelParams[5].channelSetting = 0;
  channelParams[6].channelSetting = 0;
}

void movieNoOpStub12(void) {

}

extern ChannelParams gMovieChannelParams13[];
void movieChannelSeed13(void);

/* Seeds channel table gMovieChannelParams13 (gMovieChannelEnable[13], proposed movieChannelSeed13); called by
 * movieChannelsInit. */
void movieChannelSeed13(void) {
    ChannelParams *channelParams = gMovieChannelParams13;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 192;
    channelParams[5].channelSetting = 128;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
    channelParams[8].channelSetting = 128;
    channelParams[9].channelSetting = 128;
    channelParams[10].channelSetting = 128;
    channelParams[12].channelSetting = 0;
    channelParams[4].channelSetting = 192;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[11].channelSetting = 128;
    channelParams[13].channelSetting = 0;
}

void movieNoOpStub13(void) {

}

extern ChannelParams gMovieChannelParams14[];
void movieChannelSeed14(void);

/* Seeds channel table gMovieChannelParams14 (gMovieChannelEnable[14], proposed movieChannelSeed14); called by
 * movieChannelsInit. */
void movieChannelSeed14(void) {
    ChannelParams *channelParams = gMovieChannelParams14;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 128;
    channelParams[4].channelSetting = 128;
    channelParams[7].channelSetting = 0;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[5].channelSetting = 192;
    channelParams[6].channelSetting = 128;
    channelParams[8].channelSetting = 0;
}

void movieNoOpStub14(void) {

}

extern ChannelParams gMovieChannelParams15[];
void movieChannelSeed15(void);

/* Seeds channel table gMovieChannelParams15 (gMovieChannelEnable[15], proposed movieChannelSeed15); called by
 * movieChannelsInit. */
void movieChannelSeed15(void) {
    ChannelParams *channelParams = gMovieChannelParams15;
    channelParams[0].channelSetting = 0;
    channelParams[4].channelSetting = 16;
    channelParams[6].channelSetting = 128;
    channelParams[10].channelSetting = 128;
    channelParams[11].channelSetting = 128;
    channelParams[12].channelSetting = 128;
    channelParams[1].channelSetting = 224;
    channelParams[2].channelSetting = 0xFFFF;
    channelParams[3].channelSetting = -46;
    channelParams[5].channelSetting = 48;
    channelParams[7].channelSetting = 256;
    channelParams[8].channelSetting = 16;
    channelParams[9].channelSetting = 100;
    channelParams[13].channelSetting = 128;
    channelParams[14].channelSetting = 0;
}

void movieNoOpStub15(void) {

}

void movieCueActivate08(void) {
    cyclicValueStepDown(channelTableSelectedEndGet() + 4, 1, 0, 8);
}

void movieCueDeactivate08(void) {
    cyclicValueStepUp(channelTableSelectedEndGet() + 4, 1, 0, 8);
}

void moviePlayBank03(void) {
    sprintf(gMovieObject->textBuffer, gMovieFormatBank03, gMoviePlayBankThreeOffsets[gMoviePlayBankThreeSelector[0]]);
}

extern ChannelParams gMovieChannelParams16[];
void movieChannelSeed16(void);

/* Seeds channel table gMovieChannelParams16 (gMovieChannelEnable[16], proposed movieChannelSeed16); called by
 * movieChannelsInit. */
void movieChannelSeed16(void) {
    ChannelParams *channelParams = gMovieChannelParams16;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[6].channelSetting = 128;
    channelParams[7].channelSetting = 128;
    channelParams[8].channelSetting = 128;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[3].channelSetting = 256;
    channelParams[4].channelSetting = 224;
    channelParams[5].channelSetting = 2;
    channelParams[9].channelSetting = 128;
    channelParams[10].channelSetting = 0;
}

void movieNoOpStub16(void) {

}

extern ChannelParams gMovieChannelParams17[];
void movieChannelSeed17(void);

/* Seeds channel table gMovieChannelParams17 (gMovieChannelEnable[17], proposed movieChannelSeed17);
 * called by movieChannelsInit. */
void movieChannelSeed17(void) {
    ChannelParams *channelParams = gMovieChannelParams17;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[3].channelSetting = 512;
    channelParams[4].channelSetting = 448;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[5].channelSetting = 255;
    channelParams[6].channelSetting = 255;
    channelParams[7].channelSetting = 255;
}

void movieNoOpStub17(void) {

}

void movieChannelResetD(void)
{
  ChannelParams *channelParams = gMovieChannelsResetD;
  s32 clearedSetting;
  clearedSetting = 0;
  channelParams[2].channelSetting = 0x80;
  channelParams[4].channelSetting = clearedSetting;
  do { channelParams[0].channelSetting = clearedSetting; channelParams[1].channelSetting = clearedSetting; } while (0);
  channelParams[3].channelSetting = clearedSetting;
}

void movieNoOpStub18(void) {

}

extern ChannelParams gMovieChannelParams19[];
void movieChannelSeed19(void);

/* Seeds channel table gMovieChannelParams19 (gMovieChannelEnable[19], proposed movieChannelSeed19);
 * called by movieChannelsInit. */
void movieChannelSeed19(void) {
    ChannelParams *channelParams = gMovieChannelParams19;
    channelParams[0].channelSetting = 0;
    channelParams[1].channelSetting = 0x40;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0;
    channelParams[4].channelSetting = 0;
}

void movieNoOpStub19(void) {

}

void movieCueActivate03(void) {
    cyclicValueStepDown(channelTableSelectedEndGet() + 4, 1, 0, 3);
}

void movieCueDeactivate03(void) {
    cyclicValueStepUp(channelTableSelectedEndGet() + 4, 1, 0, 3);
}

void moviePlayBank04(void) {
    sprintf(gMovieObject->textBuffer, "%s", gMoviePlayBankFourOffsets[gMoviePlayBankFourSelector[0]]);
}

void movieChannelResetE(void)
{
  ChannelParams *channelParams = gMovieChannelsResetE;
  channelParams[0].channelSetting = 0;
  channelParams[1].channelSetting = 0;
  channelParams[2].channelSetting = 0;
}

void movieNoOpStub20(void) {

}

void movieNoOpStub21(void) {

}

void movieNoOpStub22(void) {

}

void movieNoOpStub23(void) {

}

void movieNoOpStub24(void) {

}

extern ChannelParams gMovieChannelParams23[];
extern s32 D_003FB1B0[];
void movieChannelSeed23(void);

/* Seeds channel table gMovieChannelParams23 (gMovieChannelEnable[23], proposed movieChannelSeed23); index 14
 * holds the table address D_003FB1B0; called by movieChannelsInit. */
void movieChannelSeed23(void) {
    ChannelParams *channelParams = gMovieChannelParams23;
    channelParams[30].channelSetting = 44;
    channelParams[0].channelSetting = 0;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0;
    channelParams[4].channelSetting = 0;
    channelParams[5].channelSetting = 0;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
    channelParams[8].channelSetting = 0;
    channelParams[9].channelSetting = 0;
    channelParams[10].channelSetting = 0;
    channelParams[11].channelSetting = 0;
    channelParams[12].channelSetting = 0;
    channelParams[13].channelSetting = 0;
    channelParams[15].channelSetting = 0;
    channelParams[16].channelSetting = 0;
    channelParams[17].channelSetting = 0;
    channelParams[18].channelSetting = 0;
    channelParams[19].channelSetting = 0;
    channelParams[20].channelSetting = 0;
    channelParams[21].channelSetting = 0;
    channelParams[22].channelSetting = 0;
    channelParams[23].channelSetting = 0;
    channelParams[24].channelSetting = 0;
    channelParams[25].channelSetting = 0;
    channelParams[26].channelSetting = 0;
    channelParams[27].channelSetting = 0;
    channelParams[28].channelSetting = 0;
    channelParams[29].channelSetting = 0;
    channelParams[14].channelSetting = D_003FB1B0;
}

void movieNoOpStub25(void) {

}

extern ChannelParams gMovieChannelParams24[];
extern s32 D_003FC750[];
void movieChannelSeed24(void);

/* Seeds channel table gMovieChannelParams24 (gMovieChannelEnable[24], proposed movieChannelSeed24); index 14
 * holds the address of D_003FC750; called by movieChannelsInit. */
void movieChannelSeed24(void) {
    ChannelParams *channelParams = gMovieChannelParams24;
    channelParams[30].channelSetting = 45;
    channelParams[0].channelSetting = 0;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0;
    channelParams[4].channelSetting = 0;
    channelParams[5].channelSetting = 0;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
    channelParams[8].channelSetting = 0;
    channelParams[9].channelSetting = 0;
    channelParams[10].channelSetting = 0;
    channelParams[11].channelSetting = 0;
    channelParams[12].channelSetting = 0;
    channelParams[13].channelSetting = 0;
    channelParams[15].channelSetting = 0;
    channelParams[16].channelSetting = 0;
    channelParams[17].channelSetting = 0;
    channelParams[18].channelSetting = 0;
    channelParams[19].channelSetting = 0;
    channelParams[20].channelSetting = 0;
    channelParams[21].channelSetting = 0;
    channelParams[22].channelSetting = 0;
    channelParams[23].channelSetting = 0;
    channelParams[24].channelSetting = 0;
    channelParams[25].channelSetting = 0;
    channelParams[26].channelSetting = 0;
    channelParams[27].channelSetting = 0;
    channelParams[28].channelSetting = 0;
    channelParams[29].channelSetting = 0;
    channelParams[14].channelSetting = D_003FC750;
}

void movieNoOpStub26(void) {

}

extern ChannelParams gMovieChannelParams25[];
extern s32 D_003FDCF0[];
void movieChannelSeed25(void);

/* Seeds channel table gMovieChannelParams25 (gMovieChannelEnable[25], proposed movieChannelSeed25); index 14
 * holds the address of D_003FDCF0; called by movieChannelsInit. */
void movieChannelSeed25(void) {
    ChannelParams *channelParams = gMovieChannelParams25;
    channelParams[30].channelSetting = 46;
    channelParams[0].channelSetting = 0;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0;
    channelParams[4].channelSetting = 0;
    channelParams[5].channelSetting = 0;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
    channelParams[8].channelSetting = 0;
    channelParams[9].channelSetting = 0;
    channelParams[10].channelSetting = 0;
    channelParams[11].channelSetting = 0;
    channelParams[12].channelSetting = 0;
    channelParams[13].channelSetting = 0;
    channelParams[15].channelSetting = 0;
    channelParams[16].channelSetting = 0;
    channelParams[17].channelSetting = 0;
    channelParams[18].channelSetting = 0;
    channelParams[19].channelSetting = 0;
    channelParams[20].channelSetting = 0;
    channelParams[21].channelSetting = 0;
    channelParams[22].channelSetting = 0;
    channelParams[23].channelSetting = 0;
    channelParams[24].channelSetting = 0;
    channelParams[25].channelSetting = 0;
    channelParams[26].channelSetting = 0;
    channelParams[27].channelSetting = 0;
    channelParams[28].channelSetting = 0;
    channelParams[29].channelSetting = 0;
    channelParams[14].channelSetting = D_003FDCF0;
}

void movieNoOpStub27(void) {

}

extern ChannelParams gMovieChannelParams26[];
extern s32 D_003FF290[];
void movieChannelSeed26(void);

/* Seeds channel table gMovieChannelParams26 (gMovieChannelEnable[26], proposed movieChannelSeed26); index 14
 * holds the address of D_003FF290; called by movieChannelsInit. */
void movieChannelSeed26(void) {
    ChannelParams *channelParams = gMovieChannelParams26;
    channelParams[14].channelSetting = D_003FF290;
    channelParams[0].channelSetting = 0;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0;
    channelParams[4].channelSetting = 0;
    channelParams[5].channelSetting = 0;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
    channelParams[8].channelSetting = 0;
    channelParams[9].channelSetting = 0;
    channelParams[10].channelSetting = 0;
    channelParams[11].channelSetting = 0;
    channelParams[12].channelSetting = 0;
    channelParams[13].channelSetting = 0;
    channelParams[15].channelSetting = 0;
    channelParams[16].channelSetting = 0;
    channelParams[17].channelSetting = 0;
    channelParams[18].channelSetting = 0;
    channelParams[19].channelSetting = 0;
    channelParams[20].channelSetting = 0;
    channelParams[21].channelSetting = 0;
    channelParams[22].channelSetting = 0;
    channelParams[23].channelSetting = 0;
    channelParams[24].channelSetting = 0;
    channelParams[25].channelSetting = 0;
    channelParams[26].channelSetting = 0;
    channelParams[27].channelSetting = 0;
    channelParams[28].channelSetting = 0;
    channelParams[29].channelSetting = 0;
    channelParams[30].channelSetting = 47;
}

void movieNoOpStub28(void) {

}

extern ChannelParams gMovieChannelParams27[];
extern s32 D_00400830[];
void movieChannelSeed27(void);

/* Seeds channel table gMovieChannelParams27 (gMovieChannelEnable[27], proposed movieChannelSeed27); index 14
 * holds the address of D_00400830; called by movieChannelsInit. */
void movieChannelSeed27(void) {
    ChannelParams *channelParams = gMovieChannelParams27;
    channelParams[14].channelSetting = D_00400830;
    channelParams[0].channelSetting = 0;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0;
    channelParams[4].channelSetting = 0;
    channelParams[5].channelSetting = 0;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
    channelParams[8].channelSetting = 0;
    channelParams[9].channelSetting = 0;
    channelParams[10].channelSetting = 0;
    channelParams[11].channelSetting = 0;
    channelParams[12].channelSetting = 0;
    channelParams[13].channelSetting = 0;
    channelParams[15].channelSetting = 0;
    channelParams[16].channelSetting = 0;
    channelParams[17].channelSetting = 0;
    channelParams[18].channelSetting = 0;
    channelParams[19].channelSetting = 0;
    channelParams[20].channelSetting = 0;
    channelParams[21].channelSetting = 0;
    channelParams[22].channelSetting = 0;
    channelParams[23].channelSetting = 0;
    channelParams[24].channelSetting = 0;
    channelParams[25].channelSetting = 0;
    channelParams[26].channelSetting = 0;
    channelParams[27].channelSetting = 0;
    channelParams[28].channelSetting = 0;
    channelParams[29].channelSetting = 0;
    channelParams[30].channelSetting = 48;
}

void movieNoOpStub29(void) {

}

void movieCueActivate0C(void) {
    cyclicValueStepDown(channelTableSelectedEndGet() + 4, 1, 0, 0xC);
}

void movieCueDeactivate0C(void) {
    cyclicValueStepUp(channelTableSelectedEndGet() + 4, 1, 0, 0xC);
}

/* Debug menu texts read by no code of this file, in address order. */
/* JP: Ｂ　　　　　：
 * EN: B: */
const char D_0053C3A8[16] = "\xa3" "\xc2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｇ　　　　　：
 * EN: G: */
const char D_0053C3B8[16] = "\xa3" "\xc7" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｒ　　　　　：
 * EN: R: */
const char D_0053C3C8[16] = "\xa3" "\xd2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: クリアカラー
 * EN: Clear colour */
const char D_0053C3D8[16] = "\xa5" "\xaf" "\xa5" "\xea" "\xa5" "\xa2" "\xa5" "\xab" "\xa5" "\xe9" "\xa1" "\xbc" "";

/* JP: Ｙ１　　　　：
 * EN: Y1: */
const char D_0053C3E8[16] = "\xa3" "\xd9" "\xa3" "\xb1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘ１　　　　：
 * EN: X1: */
const char D_0053C3F8[16] = "\xa3" "\xd8" "\xa3" "\xb1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｙ０　　　　：
 * EN: Y0: */
const char D_0053C408[16] = "\xa3" "\xd9" "\xa3" "\xb0" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘ０　　　　：
 * EN: X0: */
const char D_0053C418[16] = "\xa3" "\xd8" "\xa3" "\xb0" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: シザリング
 * EN: Scissoring (wipe) */
const char D_0053C428[16] = "\xa5" "\xb7" "\xa5" "\xb6" "\xa5" "\xea" "\xa5" "\xf3" "\xa5" "\xb0" "";

/* JP: 出力
 * EN: Output */
const char D_0053C438[8] = "\xbd" "\xd0" "\xce" "\xcf" "";

/* JP: リセット
 * EN: Reset */
const char D_0053C440[16] = "\xa5" "\xea" "\xa5" "\xbb" "\xa5" "\xc3" "\xa5" "\xc8" "";

/* JP: Ｙ方向　　　：
 * EN: Y direction: */
const char D_0053C450[16] = "\xa3" "\xd9" "\xca" "\xfd" "\xb8" "\xfe" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘ方向　　　：
 * EN: X direction: */
const char D_0053C460[16] = "\xa3" "\xd8" "\xca" "\xfd" "\xb8" "\xfe" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 拡大率　↓　：
 * EN: Zoom rate down: */
const char D_0053C470[16] = "\xb3" "\xc8" "\xc2" "\xe7" "\xce" "\xa8" "\xa1" "\xa1" "\xa2" "\xad" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 拡大率　↑　：
 * EN: Zoom rate up: */
const char D_0053C480[16] = "\xb3" "\xc8" "\xc2" "\xe7" "\xce" "\xa8" "\xa1" "\xa1" "\xa2" "\xac" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 拡大率　→　：
 * EN: Zoom rate right: */
const char D_0053C490[16] = "\xb3" "\xc8" "\xc2" "\xe7" "\xce" "\xa8" "\xa1" "\xa1" "\xa2" "\xaa" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 拡大率　←　：
 * EN: Zoom rate left: */
const char D_0053C4A0[16] = "\xb3" "\xc8" "\xc2" "\xe7" "\xce" "\xa8" "\xa1" "\xa1" "\xa2" "\xab" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ブレンド　　：
 * EN: Blend: */
const char D_0053C4B0[16] = "\xa5" "\xd6" "\xa5" "\xec" "\xa5" "\xf3" "\xa5" "\xc9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: α　　　　　：
 * EN: Alpha: */
const char D_0053C4C0[16] = "\xa6" "\xc1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ブラー
 * EN: Blur */
const char D_0053C4D0[8] = "\xa5" "\xd6" "\xa5" "\xe9" "\xa1" "\xbc" "";

/* JP: ブラー　　　：
 * EN: Blur: */
const char D_0053C4D8[16] = "\xa5" "\xd6" "\xa5" "\xe9" "\xa1" "\xbc" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 間隔　　　　：
 * EN: Interval: */
const char D_0053C4E8[16] = "\xb4" "\xd6" "\xb3" "\xd6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｙ位置　　　：
 * EN: Y position: */
const char D_0053C4F8[16] = "\xa3" "\xd9" "\xb0" "\xcc" "\xc3" "\xd6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘ位置　　　：
 * EN: X position: */
const char D_0053C508[16] = "\xa3" "\xd8" "\xb0" "\xcc" "\xc3" "\xd6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｚ　　　　　：
 * EN: Z: */
const char D_0053C518[16] = "\xa3" "\xda" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 波状ブラー
 * EN: Wave blur */
const char D_0053C528[16] = "\xc7" "\xc8" "\xbe" "\xf5" "\xa5" "\xd6" "\xa5" "\xe9" "\xa1" "\xbc" "";

/* JP: ずらし幅　　：
 * EN: Shift width: */
const char D_0053C538[16] = "\xa4" "\xba" "\xa4" "\xe9" "\xa4" "\xb7" "\xc9" "\xfd" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 分割数　　　：
 * EN: Split count: */
const char D_0053C548[16] = "\xca" "\xac" "\xb3" "\xe4" "\xbf" "\xf4" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: サイズ　　　：
 * EN: Size: */
const char D_0053C558[16] = "\xa5" "\xb5" "\xa5" "\xa4" "\xa5" "\xba" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 波状ブラー２
 * EN: Wave blur 2 */
const char D_0053C568[16] = "\xc7" "\xc8" "\xbe" "\xf5" "\xa5" "\xd6" "\xa5" "\xe9" "\xa1" "\xbc" "\xa3" "\xb2" "";

/* JP: Ｙ速度　　　：
 * EN: Y speed: */
const char D_0053C578[16] = "\xa3" "\xd9" "\xc2" "\xae" "\xc5" "\xd9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘ速度　　　：
 * EN: X speed: */
const char D_0053C588[16] = "\xa3" "\xd8" "\xc2" "\xae" "\xc5" "\xd9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 波長　　　　：
 * EN: Wavelength: */
const char D_0053C598[16] = "\xc7" "\xc8" "\xc4" "\xb9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 歪曲
 * EN: Distortion */
const char D_0053C5A8[8] = "\xcf" "\xc4" "\xb6" "\xca" "";

/* JP: 振幅　　　　：
 * EN: Amplitude: */
const char D_0053C5B0[16] = "\xbf" "\xb6" "\xc9" "\xfd" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: うねり
 * EN: Undulation */
const char D_0053C5C0[8] = "\xa4" "\xa6" "\xa4" "\xcd" "\xa4" "\xea" "";

/* JP: Ｙ波長　　　：
 * EN: Y wavelength: */
const char D_0053C5C8[16] = "\xa3" "\xd9" "\xc7" "\xc8" "\xc4" "\xb9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｙ振幅　　　：
 * EN: Y amplitude: */
const char D_0053C5D8[16] = "\xa3" "\xd9" "\xbf" "\xb6" "\xc9" "\xfd" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘ波長　　　：
 * EN: X wavelength: */
const char D_0053C5E8[16] = "\xa3" "\xd8" "\xc7" "\xc8" "\xc4" "\xb9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘ振幅　　　：
 * EN: X amplitude: */
const char D_0053C5F8[16] = "\xa3" "\xd8" "\xbf" "\xb6" "\xc9" "\xfd" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: うねり２
 * EN: Undulation 2 */
const char D_0053C608[16] = "\xa4" "\xa6" "\xa4" "\xcd" "\xa4" "\xea" "\xa3" "\xb2" "";

/* JP: 速度　　　　：
 * EN: Speed: */
const char D_0053C618[16] = "\xc2" "\xae" "\xc5" "\xd9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｙサイズ　　：
 * EN: Y size: */
const char D_0053C628[16] = "\xa3" "\xd9" "\xa5" "\xb5" "\xa5" "\xa4" "\xa5" "\xba" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘサイズ　　：
 * EN: X size: */
const char D_0053C638[16] = "\xa3" "\xd8" "\xa5" "\xb5" "\xa5" "\xa4" "\xa5" "\xba" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 波紋 (SCR指定)
 * EN: Ripple (set by the SCR script) */
const char D_0053C648[16] = "\xc7" "\xc8" "\xcc" "\xe6" " (SCR\xbb" "\xd8" "\xc4" "\xea" ")";

/* JP: 波紋２ (SCR指定)
 * EN: Ripple 2 (set by the SCR script) */
const char D_0053C658[24] = "\xc7" "\xc8" "\xcc" "\xe6" "\xa3" "\xb2" " (SCR\xbb" "\xd8" "\xc4" "\xea" ")";

/* JP: フロント　　：
 * EN: Front: */
const char D_0053C670[16] = "\xa5" "\xd5" "\xa5" "\xed" "\xa5" "\xf3" "\xa5" "\xc8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 回数　　　　：
 * EN: Count: */
const char D_0053C680[16] = "\xb2" "\xf3" "\xbf" "\xf4" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 被写界深度
 * EN: Depth of field */
const char D_0053C690[16] = "\xc8" "\xef" "\xbc" "\xcc" "\xb3" "\xa6" "\xbf" "\xbc" "\xc5" "\xd9" "";

/* JP: 被写界深度２
 * EN: Depth of field 2 */
const char D_0053C6A0[16] = "\xc8" "\xef" "\xbc" "\xcc" "\xb3" "\xa6" "\xbf" "\xbc" "\xc5" "\xd9" "\xa3" "\xb2" "";

/* JP: 減光色　一括：
 * EN: Dimming colour, all: */
const char D_0053C6B0[16] = "\xb8" "\xba" "\xb8" "\xf7" "\xbf" "\xa7" "\xa1" "\xa1" "\xb0" "\xec" "\xb3" "\xe7" "\xa1" "\xa7" "";

/* JP: 減光色　Ｂ　：
 * EN: Dimming colour B: */
const char D_0053C6C0[16] = "\xb8" "\xba" "\xb8" "\xf7" "\xbf" "\xa7" "\xa1" "\xa1" "\xa3" "\xc2" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 減光色　Ｇ　：
 * EN: Dimming colour G: */
const char D_0053C6D0[16] = "\xb8" "\xba" "\xb8" "\xf7" "\xbf" "\xa7" "\xa1" "\xa1" "\xa3" "\xc7" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 減光色　Ｒ　：
 * EN: Dimming colour R: */
const char D_0053C6E0[16] = "\xb8" "\xba" "\xb8" "\xf7" "\xbf" "\xa7" "\xa1" "\xa1" "\xa3" "\xd2" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: スペキュラー
 * EN: Specular */
const char D_0053C6F0[16] = "\xa5" "\xb9" "\xa5" "\xda" "\xa5" "\xad" "\xa5" "\xe5" "\xa5" "\xe9" "\xa1" "\xbc" "";

/* JP: ブレンド　：
 * EN: Blend: */
const char D_0053C700[16] = "\xa5" "\xd6" "\xa5" "\xec" "\xa5" "\xf3" "\xa5" "\xc9" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: α　　　　：
 * EN: Alpha: */
const char D_0053C710[16] = "\xa6" "\xc1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｂ　　　　：
 * EN: B: */
const char D_0053C720[16] = "\xa3" "\xc2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｇ　　　　：
 * EN: G: */
const char D_0053C730[16] = "\xa3" "\xc7" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｒ　　　　：
 * EN: R: */
const char D_0053C740[16] = "\xa3" "\xd2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 個数　　　：
 * EN: Count: */
const char D_0053C750[16] = "\xb8" "\xc4" "\xbf" "\xf4" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｙサイズ　：
 * EN: Y size: */
const char D_0053C760[16] = "\xa3" "\xd9" "\xa5" "\xb5" "\xa5" "\xa4" "\xa5" "\xba" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘサイズ　：
 * EN: X size: */
const char D_0053C770[16] = "\xa3" "\xd8" "\xa5" "\xb5" "\xa5" "\xa4" "\xa5" "\xba" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: タイプ　　：
 * EN: Type: */
const char D_0053C780[16] = "\xa5" "\xbf" "\xa5" "\xa4" "\xa5" "\xd7" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｙ位置　　：
 * EN: Y position: */
const char D_0053C790[16] = "\xa3" "\xd9" "\xb0" "\xcc" "\xc3" "\xd6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘ位置　　：
 * EN: X position: */
const char D_0053C7A0[16] = "\xa3" "\xd8" "\xb0" "\xcc" "\xc3" "\xd6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｚ　　　　：
 * EN: Z: */
const char D_0053C7B0[16] = "\xa3" "\xda" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ノイズ (SCR指定)
 * EN: Noise (set by the SCR script) */
const char D_0053C7C0[24] = "\xa5" "\xce" "\xa5" "\xa4" "\xa5" "\xba" " (SCR\xbb" "\xd8" "\xc4" "\xea" ")";

/* JP: 四角
 * EN: Square */
const char D_0053C7D8[8] = "\xbb" "\xcd" "\xb3" "\xd1" "";

/* JP: 全体
 * EN: Whole */
const char D_0053C7E0[8] = "\xc1" "\xb4" "\xc2" "\xce" "";

/* JP: 発生率（％）：
 * EN: Occurrence rate (%): */
const char D_0053C7E8[16] = "\xc8" "\xaf" "\xc0" "\xb8" "\xce" "\xa8" "\xa1" "\xca" "\xa1" "\xf3" "\xa1" "\xcb" "\xa1" "\xa7" "";

/* JP: 幅　　　　　：
 * EN: Width: */
const char D_0053C7F8[16] = "\xc9" "\xfd" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: タイプ　　　：
 * EN: Type: */
const char D_0053C808[16] = "\xa5" "\xbf" "\xa5" "\xa4" "\xa5" "\xd7" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ノイズ２
 * EN: Noise 2 */
const char D_0053C818[16] = "\xa5" "\xce" "\xa5" "\xa4" "\xa5" "\xba" "\xa3" "\xb2" "";

/* JP: 縦ずれ
 * EN: Vertical shift */
const char D_0053C828[8] = "\xbd" "\xc4" "\xa4" "\xba" "\xa4" "\xec" "";

/* JP: 横ずれ
 * EN: Horizontal shift */
const char D_0053C830[8] = "\xb2" "\xa3" "\xa4" "\xba" "\xa4" "\xec" "";

/* JP: ずらし率　　：
 * EN: Shift rate: */
const char D_0053C838[16] = "\xa4" "\xba" "\xa4" "\xe9" "\xa4" "\xb7" "\xce" "\xa8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 歪み率　　　：
 * EN: Distortion rate: */
const char D_0053C848[16] = "\xcf" "\xc4" "\xa4" "\xdf" "\xce" "\xa8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: トーラス (SCR指定)
 * EN: Torus (set by the SCR script) */
const char D_0053C858[24] = "\xa5" "\xc8" "\xa1" "\xbc" "\xa5" "\xe9" "\xa5" "\xb9" " (SCR\xbb" "\xd8" "\xc4" "\xea" ")";

/* JP: 拡張　　　：
 * EN: Expansion: */
const char D_0053C870[16] = "\xb3" "\xc8" "\xc4" "\xa5" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ブラー　　：
 * EN: Blur: */
const char D_0053C880[16] = "\xa5" "\xd6" "\xa5" "\xe9" "\xa1" "\xbc" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 屈曲率　　：
 * EN: Bend rate: */
const char D_0053C890[16] = "\xb6" "\xfe" "\xb6" "\xca" "\xce" "\xa8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 屈曲
 * EN: Bend */
const char D_0053C8A0[8] = "\xb6" "\xfe" "\xb6" "\xca" "";

/* JP: 寿命　　　　：
 * EN: Lifetime: */
const char D_0053C8A8[16] = "\xbc" "\xf7" "\xcc" "\xbf" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 範囲　　　　：
 * EN: Range: */
const char D_0053C8B8[16] = "\xc8" "\xcf" "\xb0" "\xcf" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 個数　　　　：
 * EN: Count: */
const char D_0053C8C8[16] = "\xb8" "\xc4" "\xbf" "\xf4" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 速度範囲　　：
 * EN: Speed range: */
const char D_0053C8D8[16] = "\xc2" "\xae" "\xc5" "\xd9" "\xc8" "\xcf" "\xb0" "\xcf" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 陽炎 (SCR指定)
 * EN: Heat haze (set by the SCR script) */
const char D_0053C8E8[16] = "\xcd" "\xdb" "\xb1" "\xea" " (SCR\xbb" "\xd8" "\xc4" "\xea" ")";

/* JP: サイズ　　：
 * EN: Size: */
const char D_0053C8F8[16] = "\xa5" "\xb5" "\xa5" "\xa4" "\xa5" "\xba" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: モザイク
 * EN: Mosaic */
const char D_0053C908[16] = "\xa5" "\xe2" "\xa5" "\xb6" "\xa5" "\xa4" "\xa5" "\xaf" "";

/* JP: 高さ　　　　：
 * EN: Height: */
const char D_0053C918[16] = "\xb9" "\xe2" "\xa4" "\xb5" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ネガポジ
 * EN: Negative/positive */
const char D_0053C928[16] = "\xa5" "\xcd" "\xa5" "\xac" "\xa5" "\xdd" "\xa5" "\xb8" "";

/* JP: Ｖ　　　　　：
 * EN: V: */
const char D_0053C938[16] = "\xa3" "\xd6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｓ　　　　　：
 * EN: S: */
const char D_0053C948[16] = "\xa3" "\xd3" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｈ　　　　　：
 * EN: H: */
const char D_0053C958[16] = "\xa3" "\xc8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: モノクロ
 * EN: Monochrome */
const char D_0053C968[16] = "\xa5" "\xe2" "\xa5" "\xce" "\xa5" "\xaf" "\xa5" "\xed" "";

/* JP: コントラスト：
 * EN: Contrast: */
const char D_0053C978[16] = "\xa5" "\xb3" "\xa5" "\xf3" "\xa5" "\xc8" "\xa5" "\xe9" "\xa5" "\xb9" "\xa5" "\xc8" "\xa1" "\xa7" "";

/* JP: 明度　　　　：
 * EN: Brightness: */
const char D_0053C988[16] = "\xcc" "\xc0" "\xc5" "\xd9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 画像補正
 * EN: Image correction */
const char D_0053C998[16] = "\xb2" "\xe8" "\xc1" "\xfc" "\xca" "\xe4" "\xc0" "\xb5" "";

/* JP: ブラー値　　：
 * EN: Blur value: */
const char D_0053C9A8[16] = "\xa5" "\xd6" "\xa5" "\xe9" "\xa1" "\xbc" "\xc3" "\xcd" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ソフトフォーカス
 * EN: Soft focus */
const char D_0053C9B8[24] = "\xa5" "\xbd" "\xa5" "\xd5" "\xa5" "\xc8" "\xa5" "\xd5" "\xa5" "\xa9" "\xa1" "\xbc" "\xa5" "\xab" "\xa5" "\xb9" "";

const char D_0053C9D0[8] = "Column";

const char D_0053C9D8[8] = "line";

const char D_0053C9E0[8] = "Cross";

const char D_0053C9E8[8] = "Normal";

/* JP: ロード
 * EN: Load */
const char D_0053C9F0[8] = "\xa5" "\xed" "\xa1" "\xbc" "\xa5" "\xc9" "";

/* JP: ＥＸ１４：
 * EN: EX14: */
const char D_0053C9F8[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb1" "\xa3" "\xb4" "\xa1" "\xa7" "";

/* JP: ＥＸ１３：
 * EN: EX13: */
const char D_0053CA08[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb1" "\xa3" "\xb3" "\xa1" "\xa7" "";

/* JP: ＥＸ１２：
 * EN: EX12: */
const char D_0053CA18[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb1" "\xa3" "\xb2" "\xa1" "\xa7" "";

/* JP: ＥＸ１１：
 * EN: EX11: */
const char D_0053CA28[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb1" "\xa3" "\xb1" "\xa1" "\xa7" "";

/* JP: ＥＸ１０：
 * EN: EX10: */
const char D_0053CA38[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb1" "\xa3" "\xb0" "\xa1" "\xa7" "";

/* JP: ＥＸ９　：
 * EN: EX9: */
const char D_0053CA48[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb9" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ８　：
 * EN: EX8: */
const char D_0053CA58[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb8" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ７　：
 * EN: EX7: */
const char D_0053CA68[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb7" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ６　：
 * EN: EX6: */
const char D_0053CA78[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb6" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ５　：
 * EN: EX5: */
const char D_0053CA88[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb5" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ４　：
 * EN: EX4: */
const char D_0053CA98[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb4" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ３　：
 * EN: EX3: */
const char D_0053CAA8[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb3" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ２　：
 * EN: EX2: */
const char D_0053CAB8[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb2" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ１　：
 * EN: EX1: */
const char D_0053CAC8[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ０　：
 * EN: EX0: */
const char D_0053CAD8[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb0" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: １３　　：
 * EN: 13: */
const char D_0053CAE8[16] = "\xa3" "\xb1" "\xa3" "\xb3" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: １２　　：
 * EN: 12: */
const char D_0053CAF8[16] = "\xa3" "\xb1" "\xa3" "\xb2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: １１　　：
 * EN: 11: */
const char D_0053CB08[16] = "\xa3" "\xb1" "\xa3" "\xb1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: １０　　：
 * EN: 10: */
const char D_0053CB18[16] = "\xa3" "\xb1" "\xa3" "\xb0" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ９　　　：
 * EN: 9: */
const char D_0053CB28[16] = "\xa3" "\xb9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ８　　　：
 * EN: 8: */
const char D_0053CB38[16] = "\xa3" "\xb8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ７　　　：
 * EN: 7: */
const char D_0053CB48[16] = "\xa3" "\xb7" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ６　　　：
 * EN: 6: */
const char D_0053CB58[16] = "\xa3" "\xb6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ５　　　：
 * EN: 5: */
const char D_0053CB68[16] = "\xa3" "\xb5" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ４　　　：
 * EN: 4: */
const char D_0053CB78[16] = "\xa3" "\xb4" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ３　　　：
 * EN: 3: */
const char D_0053CB88[16] = "\xa3" "\xb3" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ２　　　：
 * EN: 2: */
const char D_0053CB98[16] = "\xa3" "\xb2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: １　　　：
 * EN: 1: */
const char D_0053CBA8[16] = "\xa3" "\xb1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ０　　　：
 * EN: 0: */
const char D_0053CBB8[16] = "\xa3" "\xb0" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 第１実験室
 * EN: Laboratory 1 */
const char D_0053CBC8[16] = "\xc2" "\xe8" "\xa3" "\xb1" "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "";

/* JP: 第２実験室
 * EN: Laboratory 2 */
const char D_0053CBD8[16] = "\xc2" "\xe8" "\xa3" "\xb2" "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "";

/* JP: 第３実験室
 * EN: Laboratory 3 */
const char D_0053CBE8[16] = "\xc2" "\xe8" "\xa3" "\xb3" "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "";

/* JP: 第４実験室
 * EN: Laboratory 4 */
const char D_0053CBF8[16] = "\xc2" "\xe8" "\xa3" "\xb4" "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "";

/* JP: 第５実験室
 * EN: Laboratory 5 */
const char D_0053CC08[16] = "\xc2" "\xe8" "\xa3" "\xb5" "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "";

/* JP: 第６実験室
 * EN: Laboratory 6 */
const char D_0053CC18[16] = "\xc2" "\xe8" "\xa3" "\xb6" "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "";

/* JP: 第７実験室
 * EN: Laboratory 7 */
const char D_0053CC28[16] = "\xc2" "\xe8" "\xa3" "\xb7" "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "";

/* JP: シザリング　　　
 * EN: Scissoring (wipe) */
const char D_0053CC38[24] = "\xa5" "\xb7" "\xa5" "\xb6" "\xa5" "\xea" "\xa5" "\xf3" "\xa5" "\xb0" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "";

/* JP: クリアカラー　　
 * EN: Clear colour */
const char D_0053CC50[24] = "\xa5" "\xaf" "\xa5" "\xea" "\xa5" "\xa2" "\xa5" "\xab" "\xa5" "\xe9" "\xa1" "\xbc" "\xa1" "\xa1" "\xa1" "\xa1" "";

/* JP: グリッド　　　：
 * EN: Grid: */
const char D_0053CC68[24] = "\xa5" "\xb0" "\xa5" "\xea" "\xa5" "\xc3" "\xa5" "\xc9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 回転速度　　　：
 * EN: Rotation speed: */
const char D_0053CC80[24] = "\xb2" "\xf3" "\xc5" "\xbe" "\xc2" "\xae" "\xc5" "\xd9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 移動速度　　　：
 * EN: Movement speed: */
const char D_0053CC98[24] = "\xb0" "\xdc" "\xc6" "\xb0" "\xc2" "\xae" "\xc5" "\xd9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: グロー描画　　：
 * EN: Glow drawing: */
const char D_0053CCB0[24] = "\xa5" "\xb0" "\xa5" "\xed" "\xa1" "\xbc" "\xc9" "\xc1" "\xb2" "\xe8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: オプション
 * EN: Options */
const char D_0053CCC8[16] = "\xa5" "\xaa" "\xa5" "\xd7" "\xa5" "\xb7" "\xa5" "\xe7" "\xa5" "\xf3" "";

void moviePlayFloatBankA(void)
{
  sprintf(gMovieObject->textBuffer, "%.3f", fptodp(gMoviePlayFloatBankAValues[gMoviePlayFloatBankASelector[0]]));
}

void movieCueActivate09(void) {
    cyclicValueStepDown(channelTableSelectedEndGet() + 4, 1, 0, 9);
}

void movieCueDeactivate09(void) {
    cyclicValueStepUp(channelTableSelectedEndGet() + 4, 1, 0, 9);
}

void moviePlayFloatBankB(void)
{
  sprintf(gMovieObject->textBuffer, "%.3f", fptodp(gMoviePlayFloatBankBValues[gMoviePlayFloatBankBSelector[0]]));
}

extern ChannelParams gMovieSetupChannels[];

void movieSetupChannels(void)
{
  ChannelParams *channelParams = gMovieSetupChannels;
  channelParams[0].channelSetting = 1;
  channelParams[1].channelSetting = 6;
  channelParams[2].channelSetting = 4;
  channelParams[3].channelSetting = 0;
  envParamsResetAndCopy();
  envCameraSetFullWindow();
}

void movieCueActivate05Latch(void) {
    s32 selectedTableEnd;
    s32 movieLatchValue;

    selectedTableEnd = channelTableSelectedEndGet();
    cyclicValueStepDown(selectedTableEnd + 4, 1, 0, 5);
    movieLatchValue = gMovieLatchTable05[movieSelectedState()->movieSlotIndex];
    gMovieLatchValue05 = movieLatchValue;
}

void movieCueDeactivate05Latch(void) {
    s32 selectedTableEnd;
    s32 movieLatchValue;

    selectedTableEnd = channelTableSelectedEndGet();
    cyclicValueStepUp(selectedTableEnd + 4, 1, 0, 5);
    movieLatchValue = gMovieLatchTable05[movieSelectedState()->movieSlotIndex];
    gMovieLatchValue05 = movieLatchValue;
}

void moviePlayBank05(void) {
    sprintf(gMovieObject->textBuffer, "%s", gMoviePlayBankFiveOffsets[gMoviePlayBankFiveSelector[0]]);
}

void movieCueActivate02Latch(void) {
    s32 selectedTableEnd;
    s32 movieLatchValue;

    selectedTableEnd = channelTableSelectedEndGet();
    cyclicValueStepDown(selectedTableEnd + 4, 1, 0, 2);
    movieLatchValue = gMovieLatchTable02[movieSelectedState()->movieSlotIndex];
    gMovieLatchValue02 = movieLatchValue;
}

void movieCueDeactivate02Latch(void) {
    s32 selectedTableEnd;
    s32 movieLatchValue;

    selectedTableEnd = channelTableSelectedEndGet();
    cyclicValueStepUp(selectedTableEnd + 4, 1, 0, 2);
    movieLatchValue = gMovieLatchTable02[movieSelectedState()->movieSlotIndex];
    gMovieLatchValue02 = movieLatchValue;
}

void moviePlayBank06(void) {
    sprintf(gMovieObject->textBuffer, "%s", gMoviePlayBankSixOffsets[gMoviePlayBankSixSelector[0]]);
}

void movieStateSetActive(void) {
    movieSelectedState()->movieSlotIndex = 1;
}

void moviePlayDefault(void) {
    sprintf(gMovieObject->textBuffer, gMovieFormatDefault);
}

/* The blank text the movie menu prints, also the name of the empty channel rows. */
char gMovieFormatDefault[4] = " ";

/* JP: 円
 * EN: Circle */
char D_00550EB0[] = "\xb1\xdf";

unsigned char gMovieFormatBank03[] = "%d";

char D_00550EC0[] = "OFF";

extern ChannelParams gMovieChannelEnable[];

/* Movie channel setup (proposed movieChannelsInit): clears gMovieChannelEnable 0..34, enables entries 29 and 30,
 * seeds every channel table through the func_002879xx/func_002882xx helpers and the reset functions, then calls
 * movieSetupChannels and envParamsResetAndCopy. Called by movieTestInit. */
void movieChannelsInit(void) {
    s32 i;

    for (i = 0; i < 35; i++) {
        gMovieChannelEnable[i].channelSetting = 0;
    }
    gMovieChannelEnable[30].channelSetting = 1;
    gMovieChannelEnable[34].channelSetting = 0;
    /* kept: the empty do/while orders the entry 29 store after entry 34. */
    do {
    } while (0);
    gMovieChannelEnable[29].channelSetting = 1;
    movieSetupChannels();
    envParamsResetAndCopy();
    movieChannelSeed00();
    movieChannelSeed01();
    movieChannelSeed02();
    movieChannelSeed03();
    movieChannelSeed04();
    movieChannelSeed05();
    movieChannelSeed06();
    movieChannelSeed07();
    movieChannelResetA();
    movieChannelResetB();
    movieChannelSeed10();
    movieChannelSeed11();
    movieChannelResetC();
    movieChannelSeed13();
    movieChannelSeed14();
    movieChannelSeed15();
    movieChannelSeed16();
    movieChannelSeed17();
    movieChannelResetD();
    movieChannelSeed19();
    movieChannelResetE();
    movieNoOpStub21();
    movieNoOpStub23();
    movieChannelSeed23();
    movieChannelSeed24();
    movieChannelSeed25();
    movieChannelSeed26();
    movieChannelSeed27();
}

void xglSetOffsetValue(f32 value);
void channelTableBegin(void *table);
void XenoActorPoolInitDefault(void);
s32 XenoActorAlloc();
s32 testLoadFile(s32 *buf, const char *name);
void xglStudioReset(void);
void setCurrentStudio(s32 studio);
void xglStudioMainCameraInit(void);
void xglRenderIoBegin();
void sefResetEffectSystem();
void func_001E7268();
extern f32 D_0054F9E0;
extern s32 D_00402518[8];

/* Movie init (proposed movieTestInit): resets the effect system, seeds the channel tables through movieChannelsInit,
 * loads the latch records of both latch sets with testLoadFile and points gMovieTestCamera at the active camera. */
s32 movieTestInit(void) {
    s32 latchLoadBuffer[4];
    s32 latchLoadStatus;
    f32 latchFillValue;
    MovieLatchRecord *lastLatchRecord;
    MovieLatchRecord *fillLatchRecord;
    MovieLatchRecord *latchRecord;

    sefResetEffectSystem();
    func_001E7268();
    xglSetOffsetValue(30.0f);
    channelTableBegin(D_00402518);
    movieChannelsInit();
    latchLoadBuffer[0] = 0x00E00000;
    XenoActorPoolInitDefault();
    gMovieLatchTable05[0] = 0;
    gMovieLatchTable05[1] = XenoActorAlloc();
    gMovieLatchTable05[2] = XenoActorAlloc();
    gMovieLatchTable05[3] = XenoActorAlloc();
    gMovieLatchTable05[4] = XenoActorAlloc();
    gMovieLatchTable05[5] = XenoActorAlloc();
    gMovieLatchTable02[0] = 0;
    gMovieLatchTable02[1] = XenoActorAlloc();
    gMovieLatchTable02[2] = XenoActorAlloc();
    gMovieLatchValue05 = gMovieLatchTable05[1];
    gMovieLatchValue02 = gMovieLatchTable02[1];

    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053CF48);
    latchRecord = (MovieLatchRecord *) gMovieLatchTable05[1];
    latchRecord->latchFileWord504 = latchLoadStatus;
    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053CF80);
    latchRecord = (MovieLatchRecord *) gMovieLatchTable05[1];
    latchRecord->latchFileWord508 = latchLoadStatus;
    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053CFB8);
    latchRecord = (MovieLatchRecord *) gMovieLatchTable05[2];
    latchRecord->latchFileWord504 = latchLoadStatus;
    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053CFE8);
    latchRecord = (MovieLatchRecord *) gMovieLatchTable05[2];
    latchRecord->latchFileWord508 = latchLoadStatus;
    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053D018);
    latchRecord = (MovieLatchRecord *) gMovieLatchTable05[3];
    latchRecord->latchFileWord504 = latchLoadStatus;
    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053D048);
    latchRecord = (MovieLatchRecord *) gMovieLatchTable05[3];
    latchRecord->latchFileWord508 = latchLoadStatus;
    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053D078);
    latchRecord = (MovieLatchRecord *) gMovieLatchTable05[4];
    latchRecord->latchFileWord504 = latchLoadStatus;
    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053D0B0);
    latchRecord = (MovieLatchRecord *) gMovieLatchTable05[4];
    latchRecord->latchFileWord508 = latchLoadStatus;
    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053D0E8);
    latchRecord = (MovieLatchRecord *) gMovieLatchTable05[5];
    latchRecord->latchFileWord504 = latchLoadStatus;
    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053D128);
    latchRecord = (MovieLatchRecord *) gMovieLatchTable05[5];
    latchRecord->latchFileWord508 = latchLoadStatus;
    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053D168);
    latchRecord = (MovieLatchRecord *) gMovieLatchTable05[5];
    latchRecord->latchFileWord514 = latchLoadStatus;
    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053D1A8);
    latchRecord = (MovieLatchRecord *) gMovieLatchTable05[5];
    latchRecord->loadResult50C = latchLoadStatus;
    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053D1E8);
    lastLatchRecord = (MovieLatchRecord *) gMovieLatchTable05[5];
    fillLatchRecord = (MovieLatchRecord *) gMovieLatchTable05[2];
    latchFillValue = D_0054F9E0;
    lastLatchRecord->latchFileWord530 = latchLoadStatus;
    fillLatchRecord->latchFillSlots[0].f = latchFillValue;
    ((MovieLatchRecord *) gMovieLatchTable05[2])->latchFillSlots[1].f = latchFillValue;
    ((MovieLatchRecord *) gMovieLatchTable05[2])->latchFillSlots[2].f = latchFillValue;
    ((MovieLatchRecord *) gMovieLatchTable05[3])->latchFillSlots[0].f = latchFillValue;
    ((MovieLatchRecord *) gMovieLatchTable05[3])->latchFillSlots[1].f = latchFillValue;
    ((MovieLatchRecord *) gMovieLatchTable05[3])->latchFillSlots[2].f = latchFillValue;

    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053D228);
    latchRecord = (MovieLatchRecord *) gMovieLatchTable02[1];
    latchRecord->latchFileWord504 = latchLoadStatus;
    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053D258);
    latchRecord = (MovieLatchRecord *) gMovieLatchTable02[1];
    latchRecord->latchFileWord508 = latchLoadStatus;
    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053D288);
    latchRecord = (MovieLatchRecord *) gMovieLatchTable02[2];
    latchRecord->latchFileWord504 = latchLoadStatus;
    latchLoadStatus = testLoadFile(latchLoadBuffer, D_0053D2B8);
    latchRecord = (MovieLatchRecord *) gMovieLatchTable02[2];
    latchRecord->latchFileWord508 = latchLoadStatus;

    xglStudioReset();
    setCurrentStudio(0);
    xglStudioMainCameraInit();
    gMovieTestCamera = xglStudioSelectGetActiveCamera(0);
    xglRenderIoBegin();
    ((s32 *) gMovieTestCamera)[1] = 2;
    return 1;
}

void pxyEnableFlag8(void);
void xglRenderClearFrame(void);
void channelTableMenuUpdate(void);
void func_00290590(s32 value);
s32 sceneCallbackReset();
void movieTestCameraMove(void);
extern s32 D_004023DC[8];
void movieChannelSlotsUpdate(void);

/* Per-frame update of the movie test menu entry (proposed movieTestUpdate, handler 2 of gEffectTestMenuRows): runs the
 * channel slots, the pad camera move (movieTestCameraMove) and the latch callbacks. Returns 0 after resetting the scene
 * callback when D_004023DC[0] is set, otherwise 1. */
s32 movieTestUpdate(void) {
    ((void (*)(s32 unused)) movieChannelSlotsUpdate)(0);
    if (gMovieSetupChannels[0].channelSetting != 0) {
        pxyEnableFlag8();
    }
    xglRenderClearFrame();
    channelTableMenuUpdate();
    movieTestCameraMove();
    if (gMovieLatchValue05 != 0) {
        func_00290590(gMovieLatchValue05);
    }
    if (gMovieLatchValue02 != 0) {
        func_00290590(gMovieLatchValue02);
    }
    if (D_004023DC[0] != 0) {
        sceneCallbackReset();
        return 0;
    }
    return 1;
}

s32 movieReleaseActors(void) {
    XenoActorReleaseAll();
    slotReleaseAllPools();
    return 1;
}

f32 sinf(f32);
f32 cosf(f32);
double func_00304070(double);

/* Pad 0 camera move of the movie test (proposed movieTestCameraMove, called by movieTestUpdate): packets 4 and 5
 * turn the camera yaw and pitch of gMovieTestCamera, packets 6 and 7 walk it on the ground plane and packets 0x11 and
 * 0x13 raise or lower it. Packet offsets are as read; the stick names are proposals. */
void movieTestCameraMove(void) {
    f32 moveBankValue;
    f32 turnBankValue;
    f32 turnRate;
    f32 moveRate;
    f32 heightRate;
    f32 turnStick;
    s32 turnStickMagnitude;
    s32 pitchStickMagnitude;
    s32 walkForwardInt;
    s32 walkSideInt;
    f32 walkStick;
    f32 velocityX;
    f32 velocityZ;
    f32 walkScale;
    f32 walkSpeed;
    Vector4 *position;

    turnBankValue = gMoviePlayFloatBankBValues[gMovieSetupChannels[2].channelSetting];
    moveBankValue = gMoviePlayFloatBankAValues[gMovieSetupChannels[1].channelSetting];
    turnRate = turnBankValue / 127.0f;
    moveRate = moveBankValue / 127.0f;
    heightRate = moveBankValue * 0.00390625f;

    turnStick = (f32) (PadData[0].packet[4] - 0x7F);
    turnStickMagnitude = (s32) turnStick;
    turnStickMagnitude = turnStickMagnitude < 0 ? -turnStickMagnitude : turnStickMagnitude;
    if ((f32) turnStickMagnitude > 30.0f) {
        gMovieTestCamera->travel.rotation.y -= turnRate * turnStick;
    }

    turnStick = (f32) (PadData[0].packet[5] - 0x7F);
    pitchStickMagnitude = (s32) turnStick;
    pitchStickMagnitude = pitchStickMagnitude < 0 ? -pitchStickMagnitude : pitchStickMagnitude;
    if ((f32) pitchStickMagnitude > 30.0f) {
        gMovieTestCamera->travel.rotation.x -= turnRate * turnStick;
    }

    velocityX = 0.0f;
    velocityZ = 0.0f;
    walkScale = 1.0f;

    walkForwardInt = PadData[0].packet[7] - 0x7F;
    if ((f32) (walkForwardInt < 0 ? -walkForwardInt : walkForwardInt) > 30.0f) {
        walkStick = (f32) (PadData[0].packet[7] - 0x7F);
        velocityX += walkStick * sinf(gMovieTestCamera->travel.rotation.y);
        velocityZ += walkStick * cosf(gMovieTestCamera->travel.rotation.y);
    }

    walkSideInt = PadData[0].packet[6] - 0x7F;
    if ((f32) (walkSideInt < 0 ? -walkSideInt : walkSideInt) > 30.0f) {
        walkStick = (f32) (PadData[0].packet[6] - 0x7F);
        velocityX += walkStick * cosf(gMovieTestCamera->travel.rotation.y);
        velocityZ -= walkStick * sinf(gMovieTestCamera->travel.rotation.y);
    }

    walkSpeed = (f32) (func_00304070((double) (velocityX * velocityX + velocityZ * velocityZ)) / 127.0);
    if (walkSpeed <= 1.0) {
        walkScale = walkSpeed;
    }

    position = &gMovieTestCamera->travel.position;
    position->x += moveRate * velocityX * walkScale;
    position->z += moveRate * velocityZ * walkScale;

    walkStick = (f32) PadData[0].packet[0x11];
    if (walkStick != 0.0f) {
        position->y += heightRate * walkStick;
    }
    walkStick = (f32) PadData[0].packet[0x13];
    if (walkStick != 0.0f) {
        position->y -= heightRate * walkStick;
    }
}

void *memset(void *destination, int value, unsigned int size);
s32 slotSetupMode0(s32 slotIndex, s32 setupValue, s32 *values);
void slotReleaseChecked(s32 slotIndex, s32 forceRelease);
extern ChannelParams D_003F7110[];
extern s32 D_003F8670[];
extern ChannelParams D_003F86B0[];
extern s32 D_003F9C10[];

/* Debug/test table driver: for each of 28 channels, when its enable word in gMovieChannelEnable is set, gather the
 * channel's parameter words into setupArgs (some copied through to second tables) and start the slot with
 * slotSetupMode0; START on pad 0 calls the channel's no-op stub; a disabled channel releases its slot. */
/* A channel whose setting is a long value: read through its long view, which does not
 * alias the s32 argument block. */
#define CHANNEL_LONG_SETTING(table, index) (*(long *)&(table)[index].channelSetting)

void movieChannelSlotsUpdate(void)
{
    s32 setupArgs[15];

    memset(setupArgs, 0, sizeof(setupArgs));
    if (gMovieChannelEnable[0].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams00[0].channelSetting;
        setupArgs[1] = gMovieChannelParams00[1].channelSetting;
        setupArgs[2] = gMovieChannelParams00[2].channelSetting;
        setupArgs[3] = gMovieChannelParams00[3].channelSetting;
        setupArgs[4] = gMovieChannelParams00[4].channelSetting;
        setupArgs[5] = gMovieChannelParams00[5].channelSetting;
        setupArgs[6] = gMovieChannelParams00[6].channelSetting;
        setupArgs[7] = gMovieChannelParams00[7].channelSetting;
        slotSetupMode0(204, 4, setupArgs);
    } else {
        slotReleaseChecked(4, 0);
    }
    if (gMovieChannelEnable[1].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams01[0].channelSetting << 8;
        setupArgs[1] = gMovieChannelParams01[1].channelSetting + 256;
        setupArgs[2] = gMovieChannelParams01[2].channelSetting + 224;
        setupArgs[3] = gMovieChannelParams01[3].channelSetting;
        setupArgs[4] = gMovieChannelParams01[4].channelSetting;
        setupArgs[5] = gMovieChannelParams01[5].channelSetting;
        setupArgs[6] = CHANNEL_LONG_SETTING(gMovieChannelParams01, 6);
        slotSetupMode0(212, 12, setupArgs);
    } else {
        slotReleaseChecked(12, 0);
    }
    if (gMovieChannelEnable[2].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams02[0].channelSetting << 8;
        setupArgs[1] = gMovieChannelParams02[1].channelSetting + 256;
        setupArgs[2] = gMovieChannelParams02[2].channelSetting + 224;
        setupArgs[3] = gMovieChannelParams02[3].channelSetting;
        setupArgs[4] = gMovieChannelParams02[4].channelSetting;
        setupArgs[5] = gMovieChannelParams02[5].channelSetting;
        setupArgs[6] = CHANNEL_LONG_SETTING(gMovieChannelParams02, 6);
        setupArgs[7] = CHANNEL_LONG_SETTING(gMovieChannelParams02, 7);
        setupArgs[8] = CHANNEL_LONG_SETTING(gMovieChannelParams02, 8);
        setupArgs[9] = CHANNEL_LONG_SETTING(gMovieChannelParams02, 9);
        setupArgs[10] = CHANNEL_LONG_SETTING(gMovieChannelParams02, 10);
        setupArgs[11] = CHANNEL_LONG_SETTING(gMovieChannelParams02, 11);
        slotSetupMode0(238, 38, setupArgs);
    } else {
        slotReleaseChecked(38, 0);
    }
    if (gMovieChannelEnable[3].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams03[0].channelSetting << 8;
        setupArgs[1] = gMovieChannelParams03[1].channelSetting;
        setupArgs[2] = gMovieChannelParams03[2].channelSetting;
        setupArgs[3] = gMovieChannelParams03[3].channelSetting;
        setupArgs[4] = gMovieChannelParams03[4].channelSetting;
        setupArgs[5] = gMovieChannelParams03[5].channelSetting;
        setupArgs[6] = CHANNEL_LONG_SETTING(gMovieChannelParams03, 6);
        slotSetupMode0(219, 19, setupArgs);
    } else {
        slotReleaseChecked(19, 0);
    }
    if (gMovieChannelEnable[4].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams04[0].channelSetting << 8;
        setupArgs[1] = gMovieChannelParams04[1].channelSetting;
        setupArgs[2] = gMovieChannelParams04[2].channelSetting;
        setupArgs[3] = gMovieChannelParams04[3].channelSetting;
        setupArgs[4] = gMovieChannelParams04[4].channelSetting;
        setupArgs[5] = gMovieChannelParams04[5].channelSetting;
        setupArgs[6] = gMovieChannelParams04[6].channelSetting;
        setupArgs[7] = CHANNEL_LONG_SETTING(gMovieChannelParams04, 7);
        slotSetupMode0(220, 20, setupArgs);
    } else {
        slotReleaseChecked(20, 0);
    }
    if (gMovieChannelEnable[5].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams05[0].channelSetting << 8;
        setupArgs[1] = gMovieChannelParams05[1].channelSetting;
        setupArgs[2] = gMovieChannelParams05[2].channelSetting;
        setupArgs[3] = gMovieChannelParams05[3].channelSetting;
        setupArgs[4] = gMovieChannelParams05[4].channelSetting;
        setupArgs[5] = gMovieChannelParams05[5].channelSetting;
        setupArgs[6] = gMovieChannelParams05[6].channelSetting;
        setupArgs[7] = CHANNEL_LONG_SETTING(gMovieChannelParams05, 7);
        setupArgs[8] = CHANNEL_LONG_SETTING(gMovieChannelParams05, 8);
        slotSetupMode0(211, 11, setupArgs);
    } else {
        slotReleaseChecked(11, 0);
    }
    if (gMovieChannelEnable[6].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams06[0].channelSetting << 8;
        setupArgs[1] = gMovieChannelParams06[1].channelSetting + 256;
        setupArgs[2] = gMovieChannelParams06[2].channelSetting + 224;
        setupArgs[3] = gMovieChannelParams06[3].channelSetting;
        setupArgs[4] = gMovieChannelParams06[4].channelSetting;
        setupArgs[5] = gMovieChannelParams06[5].channelSetting;
        setupArgs[6] = gMovieChannelParams06[6].channelSetting;
        setupArgs[7] = gMovieChannelParams06[7].channelSetting;
        setupArgs[8] = gMovieChannelParams06[8].channelSetting;
        setupArgs[9] = gMovieChannelParams06[9].channelSetting;
        setupArgs[10] = CHANNEL_LONG_SETTING(gMovieChannelParams06, 10);
        slotSetupMode0(217, 17, setupArgs);
    } else {
        slotReleaseChecked(17, 0);
    }
    if (gMovieChannelEnable[7].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams07[0].channelSetting << 8;
        setupArgs[1] = gMovieChannelParams07[1].channelSetting + 256;
        setupArgs[2] = gMovieChannelParams07[2].channelSetting + 224;
        setupArgs[3] = gMovieChannelParams07[3].channelSetting;
        setupArgs[4] = gMovieChannelParams07[4].channelSetting;
        setupArgs[5] = gMovieChannelParams07[5].channelSetting;
        setupArgs[6] = gMovieChannelParams07[6].channelSetting;
        setupArgs[7] = gMovieChannelParams07[7].channelSetting;
        setupArgs[8] = gMovieChannelParams07[8].channelSetting;
        setupArgs[9] = gMovieChannelParams07[9].channelSetting;
        setupArgs[10] = CHANNEL_LONG_SETTING(gMovieChannelParams07, 10);
        slotSetupMode0(218, 18, setupArgs);
    } else {
        slotReleaseChecked(18, 0);
    }
    if (gMovieChannelEnable[8].channelSetting != 0) {
        setupArgs[0] = gMovieChannelsResetA[0].channelSetting << 8;
        setupArgs[1] = gMovieChannelsResetA[1].channelSetting;
        setupArgs[2] = gMovieChannelsResetA[2].channelSetting;
        setupArgs[3] = gMovieChannelsResetA[3].channelSetting;
        slotSetupMode0(221, 21, setupArgs);
    } else {
        slotReleaseChecked(21, 0);
    }
    if (gMovieChannelEnable[9].channelSetting != 0) {
        setupArgs[0] = gMovieChannelsResetB[0].channelSetting << 8;
        setupArgs[1] = gMovieChannelsResetB[1].channelSetting;
        setupArgs[2] = gMovieChannelsResetB[2].channelSetting;
        slotSetupMode0(237, 37, setupArgs);
    } else {
        slotReleaseChecked(37, 0);
    }
    if (gMovieChannelEnable[10].channelSetting != 0) {
        setupArgs[0] = gMovieLatchChannels[0].channelSetting << 8;
        setupArgs[1] = gMovieLatchChannels[1].channelSetting;
        setupArgs[2] = gMovieLatchChannels[2].channelSetting;
        setupArgs[3] = gMovieLatchChannels[3].channelSetting;
        setupArgs[4] = gMovieLatchChannels[4].channelSetting;
        setupArgs[5] = gMovieLatchChannels[5].channelSetting;
        setupArgs[6] = gMovieLatchChannels[7].channelSetting;
        setupArgs[7] = gMovieLatchChannels[8].channelSetting;
        setupArgs[8] = gMovieLatchChannels[9].channelSetting;
        slotSetupMode0(224, 24, setupArgs);
    } else {
        slotReleaseChecked(24, 0);
    }
    if (gMovieChannelEnable[11].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams11[0].channelSetting << 8;
        setupArgs[1] = gMovieChannelParams11[1].channelSetting;
        setupArgs[2] = gMovieChannelParams11[2].channelSetting;
        setupArgs[3] = gMovieChannelParams11[3].channelSetting;
        setupArgs[4] = gMovieChannelParams11[4].channelSetting;
        setupArgs[5] = gMovieChannelParams11[5].channelSetting;
        setupArgs[6] = gMovieChannelParams11[6].channelSetting;
        setupArgs[7] = gMovieChannelParams11[7].channelSetting;
        setupArgs[8] = gMovieChannelParams11[8].channelSetting;
        setupArgs[9] = gMovieChannelParams11[9].channelSetting;
        setupArgs[10] = gMovieChannelParams11[10].channelSetting;
        setupArgs[11] = gMovieChannelParams11[11].channelSetting;
        slotSetupMode0(222, 22, setupArgs);
    } else {
        slotReleaseChecked(22, 0);
    }
    if (gMovieChannelEnable[12].channelSetting != 0) {
        setupArgs[0] = gMovieChannelsResetC[0].channelSetting << 8;
        setupArgs[1] = gMovieChannelsResetC[1].channelSetting;
        setupArgs[2] = gMovieChannelsResetC[2].channelSetting;
        setupArgs[3] = gMovieChannelsResetC[3].channelSetting;
        setupArgs[4] = gMovieChannelsResetC[4].channelSetting;
        setupArgs[5] = gMovieChannelsResetC[5].channelSetting;
        setupArgs[6] = gMovieChannelsResetC[6].channelSetting;
        slotSetupMode0(223, 23, setupArgs);
    } else {
        slotReleaseChecked(23, 0);
    }
    if (gMovieChannelEnable[13].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams13[0].channelSetting << 8;
        setupArgs[1] = gMovieChannelParams13[1].channelSetting + 256;
        setupArgs[2] = gMovieChannelParams13[2].channelSetting + 224;
        setupArgs[3] = gMovieChannelParams13[3].channelSetting;
        setupArgs[4] = gMovieChannelParams13[4].channelSetting;
        setupArgs[5] = gMovieChannelParams13[5].channelSetting;
        setupArgs[6] = gMovieChannelParams13[6].channelSetting;
        setupArgs[7] = gMovieChannelParams13[7].channelSetting;
        setupArgs[8] = gMovieChannelParams13[8].channelSetting;
        setupArgs[9] = gMovieChannelParams13[9].channelSetting;
        setupArgs[10] = gMovieChannelParams13[10].channelSetting;
        setupArgs[11] = gMovieChannelParams13[11].channelSetting;
        setupArgs[12] = gMovieChannelParams13[12].channelSetting;
        setupArgs[13] = gMovieChannelParams13[13].channelSetting;
        slotSetupMode0(213, 13, setupArgs);
    } else {
        slotReleaseChecked(13, 0);
    }
    if (gMovieChannelEnable[14].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams14[0].channelSetting << 8;
        setupArgs[1] = gMovieChannelParams14[1].channelSetting + 256;
        setupArgs[2] = gMovieChannelParams14[2].channelSetting + 224;
        setupArgs[3] = gMovieChannelParams14[3].channelSetting;
        setupArgs[4] = gMovieChannelParams14[4].channelSetting;
        setupArgs[5] = gMovieChannelParams14[5].channelSetting;
        setupArgs[6] = gMovieChannelParams14[6].channelSetting;
        setupArgs[7] = gMovieChannelParams14[7].channelSetting;
        setupArgs[8] = gMovieChannelParams14[8].channelSetting;
        setupArgs[9] = gMovieChannelParams14[9].channelSetting;
        slotSetupMode0(226, 26, setupArgs);
    } else {
        slotReleaseChecked(26, 0);
    }
    if (gMovieChannelEnable[15].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams15[0].channelSetting;
        setupArgs[1] = gMovieChannelParams15[1].channelSetting;
        setupArgs[2] = gMovieChannelParams15[2].channelSetting << 8;
        setupArgs[3] = gMovieChannelParams15[3].channelSetting;
        setupArgs[4] = gMovieChannelParams15[4].channelSetting;
        setupArgs[5] = gMovieChannelParams15[5].channelSetting;
        setupArgs[6] = gMovieChannelParams15[6].channelSetting;
        setupArgs[7] = gMovieChannelParams15[7].channelSetting;
        setupArgs[8] = gMovieChannelParams15[8].channelSetting;
        setupArgs[9] = gMovieChannelParams15[9].channelSetting;
        setupArgs[10] = gMovieChannelParams15[10].channelSetting | (gMovieChannelParams15[11].channelSetting << 8) | (gMovieChannelParams15[12].channelSetting << 16) | (gMovieChannelParams15[13].channelSetting << 24);
        setupArgs[11] = 8;
        setupArgs[14] = gMovieChannelParams15[14].channelSetting;
        slotSetupMode0(225, 25, setupArgs);
    } else {
        slotReleaseChecked(25, 0);
    }
    if (gMovieChannelEnable[16].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams16[0].channelSetting << 8;
        setupArgs[1] = gMovieChannelParams16[1].channelSetting + 256;
        setupArgs[2] = gMovieChannelParams16[2].channelSetting + 224;
        setupArgs[3] = gMovieChannelParams16[3].channelSetting;
        setupArgs[4] = gMovieChannelParams16[4].channelSetting;
        setupArgs[5] = gMoviePlayBankThreeOffsets[gMovieChannelParams16[5].channelSetting];
        setupArgs[6] = gMovieChannelParams16[6].channelSetting;
        setupArgs[7] = gMovieChannelParams16[7].channelSetting;
        setupArgs[8] = gMovieChannelParams16[8].channelSetting;
        setupArgs[9] = gMovieChannelParams16[9].channelSetting;
        setupArgs[10] = gMovieChannelParams16[10].channelSetting;
        slotSetupMode0(205, 5, setupArgs);
    } else {
        slotReleaseChecked(5, 0);
    }
    if (gMovieChannelEnable[17].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams17[0].channelSetting << 8;
        setupArgs[1] = gMovieChannelParams17[1].channelSetting + 256;
        setupArgs[2] = gMovieChannelParams17[2].channelSetting + 224;
        setupArgs[3] = gMovieChannelParams17[3].channelSetting;
        setupArgs[4] = gMovieChannelParams17[4].channelSetting;
        setupArgs[5] = gMovieChannelParams17[5].channelSetting;
        setupArgs[6] = gMovieChannelParams17[6].channelSetting;
        setupArgs[7] = gMovieChannelParams17[7].channelSetting;
        slotSetupMode0(206, 6, setupArgs);
    } else {
        slotReleaseChecked(6, 0);
    }
    if (gMovieChannelEnable[18].channelSetting != 0) {
        setupArgs[0] = gMovieChannelsResetD[0].channelSetting;
        setupArgs[1] = gMovieChannelsResetD[1].channelSetting;
        setupArgs[2] = gMovieChannelsResetD[2].channelSetting;
        setupArgs[3] = gMovieChannelsResetD[3].channelSetting;
        setupArgs[4] = gMovieChannelsResetD[4].channelSetting;
        slotSetupMode0(209, 9, setupArgs);
    } else {
        slotReleaseChecked(9, 0);
    }
    if (gMovieChannelEnable[19].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams19[0].channelSetting;
        setupArgs[1] = gMovieChannelParams19[1].channelSetting;
        setupArgs[2] = gMovieChannelParams19[2].channelSetting;
        setupArgs[3] = gMovieChannelParams19[3].channelSetting;
        setupArgs[4] = gMovieChannelParams19[4].channelSetting;
        setupArgs[5] = 0;
        setupArgs[6] = gMovieChannelParams19[5].channelSetting;
        slotSetupMode0(229, 29, setupArgs);
    } else {
        slotReleaseChecked(29, 0);
    }
    if (gMovieChannelEnable[20].channelSetting != 0) {
        setupArgs[0] = gMovieChannelsResetE[0].channelSetting;
        setupArgs[1] = gMovieChannelsResetE[1].channelSetting;
        setupArgs[2] = gMovieChannelsResetE[2].channelSetting;
        slotSetupMode0(230, 30, setupArgs);
    } else {
        slotReleaseChecked(30, 0);
    }
    if (gMovieChannelEnable[21].channelSetting != 0) {
        setupArgs[0] = D_003F7110[0].channelSetting;
        setupArgs[1] = D_003F7110[1].channelSetting;
        setupArgs[2] = D_003F7110[2].channelSetting;
        setupArgs[3] = D_003F7110[3].channelSetting;
        setupArgs[4] = D_003F7110[4].channelSetting;
        setupArgs[5] = D_003F7110[5].channelSetting;
        setupArgs[6] = D_003F7110[6].channelSetting;
        setupArgs[7] = D_003F7110[7].channelSetting;
        setupArgs[8] = D_003F7110[8].channelSetting;
        setupArgs[9] = D_003F7110[9].channelSetting;
        setupArgs[10] = D_003F7110[10].channelSetting;
        setupArgs[11] = D_003F7110[11].channelSetting;
        setupArgs[12] = D_003F7110[12].channelSetting;
        setupArgs[13] = D_003F7110[13].channelSetting;
        setupArgs[14] = D_003F7110[14].channelSetting;
        D_003F8670[0] = D_003F7110[15].channelSetting;
        D_003F8670[1] = D_003F7110[16].channelSetting;
        D_003F8670[2] = D_003F7110[17].channelSetting;
        D_003F8670[3] = D_003F7110[18].channelSetting;
        D_003F8670[4] = D_003F7110[19].channelSetting;
        D_003F8670[5] = D_003F7110[20].channelSetting;
        D_003F8670[6] = D_003F7110[21].channelSetting;
        D_003F8670[7] = D_003F7110[22].channelSetting;
        D_003F8670[8] = D_003F7110[23].channelSetting;
        D_003F8670[9] = D_003F7110[24].channelSetting;
        D_003F8670[10] = D_003F7110[25].channelSetting;
        D_003F8670[11] = D_003F7110[26].channelSetting;
        D_003F8670[12] = D_003F7110[27].channelSetting;
        D_003F8670[13] = D_003F7110[28].channelSetting;
        D_003F8670[14] = D_003F7110[29].channelSetting;
        slotSetupMode0(242, D_003F7110[30].channelSetting, setupArgs);
    } else {
        slotReleaseChecked(42, 0);
    }
    if (gMovieChannelEnable[22].channelSetting != 0) {
        setupArgs[0] = D_003F86B0[0].channelSetting;
        setupArgs[1] = D_003F86B0[1].channelSetting;
        setupArgs[2] = D_003F86B0[2].channelSetting;
        setupArgs[3] = D_003F86B0[3].channelSetting;
        setupArgs[4] = D_003F86B0[4].channelSetting;
        setupArgs[5] = D_003F86B0[5].channelSetting;
        setupArgs[6] = D_003F86B0[6].channelSetting;
        setupArgs[7] = D_003F86B0[7].channelSetting;
        setupArgs[8] = D_003F86B0[8].channelSetting;
        setupArgs[9] = D_003F86B0[9].channelSetting;
        setupArgs[10] = D_003F86B0[10].channelSetting;
        setupArgs[11] = D_003F86B0[11].channelSetting;
        setupArgs[12] = D_003F86B0[12].channelSetting;
        setupArgs[13] = D_003F86B0[13].channelSetting;
        setupArgs[14] = D_003F86B0[14].channelSetting;
        D_003F9C10[0] = D_003F86B0[15].channelSetting;
        D_003F9C10[1] = D_003F86B0[16].channelSetting;
        D_003F9C10[2] = D_003F86B0[17].channelSetting;
        D_003F9C10[3] = D_003F86B0[18].channelSetting;
        D_003F9C10[4] = D_003F86B0[19].channelSetting;
        D_003F9C10[5] = D_003F86B0[20].channelSetting;
        D_003F9C10[6] = D_003F86B0[21].channelSetting;
        D_003F9C10[7] = D_003F86B0[22].channelSetting;
        D_003F9C10[8] = D_003F86B0[23].channelSetting;
        D_003F9C10[9] = D_003F86B0[24].channelSetting;
        D_003F9C10[10] = D_003F86B0[25].channelSetting;
        D_003F9C10[11] = D_003F86B0[26].channelSetting;
        D_003F9C10[12] = D_003F86B0[27].channelSetting;
        D_003F9C10[13] = D_003F86B0[28].channelSetting;
        D_003F9C10[14] = D_003F86B0[29].channelSetting;
        slotSetupMode0(243, D_003F86B0[30].channelSetting, setupArgs);
        if (PadData[0].pressed & PAD_START) {
            movieNoOpStub24();
        }
    } else {
        slotReleaseChecked(43, 0);
    }
    if (gMovieChannelEnable[23].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams23[0].channelSetting;
        setupArgs[1] = gMovieChannelParams23[1].channelSetting;
        setupArgs[2] = gMovieChannelParams23[2].channelSetting;
        setupArgs[3] = gMovieChannelParams23[3].channelSetting;
        setupArgs[4] = gMovieChannelParams23[4].channelSetting;
        setupArgs[5] = gMovieChannelParams23[5].channelSetting;
        setupArgs[6] = gMovieChannelParams23[6].channelSetting;
        setupArgs[7] = gMovieChannelParams23[7].channelSetting;
        setupArgs[8] = gMovieChannelParams23[8].channelSetting;
        setupArgs[9] = gMovieChannelParams23[9].channelSetting;
        setupArgs[10] = gMovieChannelParams23[10].channelSetting;
        setupArgs[11] = gMovieChannelParams23[11].channelSetting;
        setupArgs[12] = gMovieChannelParams23[12].channelSetting;
        setupArgs[13] = gMovieChannelParams23[13].channelSetting;
        setupArgs[14] = gMovieChannelParams23[14].channelSetting;
        D_003FB1B0[0] = gMovieChannelParams23[15].channelSetting;
        D_003FB1B0[1] = gMovieChannelParams23[16].channelSetting;
        D_003FB1B0[2] = gMovieChannelParams23[17].channelSetting;
        D_003FB1B0[3] = gMovieChannelParams23[18].channelSetting;
        D_003FB1B0[4] = gMovieChannelParams23[19].channelSetting;
        D_003FB1B0[5] = gMovieChannelParams23[20].channelSetting;
        D_003FB1B0[6] = gMovieChannelParams23[21].channelSetting;
        D_003FB1B0[7] = gMovieChannelParams23[22].channelSetting;
        D_003FB1B0[8] = gMovieChannelParams23[23].channelSetting;
        D_003FB1B0[9] = gMovieChannelParams23[24].channelSetting;
        D_003FB1B0[10] = gMovieChannelParams23[25].channelSetting;
        D_003FB1B0[11] = gMovieChannelParams23[26].channelSetting;
        D_003FB1B0[12] = gMovieChannelParams23[27].channelSetting;
        D_003FB1B0[13] = gMovieChannelParams23[28].channelSetting;
        D_003FB1B0[14] = gMovieChannelParams23[29].channelSetting;
        slotSetupMode0(244, gMovieChannelParams23[30].channelSetting, setupArgs);
        if (PadData[0].pressed & PAD_START) {
            movieNoOpStub25();
        }
    } else {
        slotReleaseChecked(44, 0);
    }
    if (gMovieChannelEnable[24].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams24[0].channelSetting;
        setupArgs[1] = gMovieChannelParams24[1].channelSetting;
        setupArgs[2] = gMovieChannelParams24[2].channelSetting;
        setupArgs[3] = gMovieChannelParams24[3].channelSetting;
        setupArgs[4] = gMovieChannelParams24[4].channelSetting;
        setupArgs[5] = gMovieChannelParams24[5].channelSetting;
        setupArgs[6] = gMovieChannelParams24[6].channelSetting;
        setupArgs[7] = gMovieChannelParams24[7].channelSetting;
        setupArgs[8] = gMovieChannelParams24[8].channelSetting;
        setupArgs[9] = gMovieChannelParams24[9].channelSetting;
        setupArgs[10] = gMovieChannelParams24[10].channelSetting;
        setupArgs[11] = gMovieChannelParams24[11].channelSetting;
        setupArgs[12] = gMovieChannelParams24[12].channelSetting;
        setupArgs[13] = gMovieChannelParams24[13].channelSetting;
        setupArgs[14] = gMovieChannelParams24[14].channelSetting;
        D_003FC750[0] = gMovieChannelParams24[15].channelSetting;
        D_003FC750[1] = gMovieChannelParams24[16].channelSetting;
        D_003FC750[2] = gMovieChannelParams24[17].channelSetting;
        D_003FC750[3] = gMovieChannelParams24[18].channelSetting;
        D_003FC750[4] = gMovieChannelParams24[19].channelSetting;
        D_003FC750[5] = gMovieChannelParams24[20].channelSetting;
        D_003FC750[6] = gMovieChannelParams24[21].channelSetting;
        D_003FC750[7] = gMovieChannelParams24[22].channelSetting;
        D_003FC750[8] = gMovieChannelParams24[23].channelSetting;
        D_003FC750[9] = gMovieChannelParams24[24].channelSetting;
        D_003FC750[10] = gMovieChannelParams24[25].channelSetting;
        D_003FC750[11] = gMovieChannelParams24[26].channelSetting;
        D_003FC750[12] = gMovieChannelParams24[27].channelSetting;
        D_003FC750[13] = gMovieChannelParams24[28].channelSetting;
        D_003FC750[14] = gMovieChannelParams24[29].channelSetting;
        slotSetupMode0(245, gMovieChannelParams24[30].channelSetting, setupArgs);
        if (PadData[0].pressed & PAD_START) {
            movieNoOpStub26();
        }
    } else {
        slotReleaseChecked(45, 0);
    }
    if (gMovieChannelEnable[25].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams25[0].channelSetting;
        setupArgs[1] = gMovieChannelParams25[1].channelSetting;
        setupArgs[2] = gMovieChannelParams25[2].channelSetting;
        setupArgs[3] = gMovieChannelParams25[3].channelSetting;
        setupArgs[4] = gMovieChannelParams25[4].channelSetting;
        setupArgs[5] = gMovieChannelParams25[5].channelSetting;
        setupArgs[6] = gMovieChannelParams25[6].channelSetting;
        setupArgs[7] = gMovieChannelParams25[7].channelSetting;
        setupArgs[8] = gMovieChannelParams25[8].channelSetting;
        setupArgs[9] = gMovieChannelParams25[9].channelSetting;
        setupArgs[10] = gMovieChannelParams25[10].channelSetting;
        setupArgs[11] = gMovieChannelParams25[11].channelSetting;
        setupArgs[12] = gMovieChannelParams25[12].channelSetting;
        setupArgs[13] = gMovieChannelParams25[13].channelSetting;
        setupArgs[14] = gMovieChannelParams25[14].channelSetting;
        D_003FDCF0[0] = gMovieChannelParams25[15].channelSetting;
        D_003FDCF0[1] = gMovieChannelParams25[16].channelSetting;
        D_003FDCF0[2] = gMovieChannelParams25[17].channelSetting;
        D_003FDCF0[3] = gMovieChannelParams25[18].channelSetting;
        D_003FDCF0[4] = gMovieChannelParams25[19].channelSetting;
        D_003FDCF0[5] = gMovieChannelParams25[20].channelSetting;
        D_003FDCF0[6] = gMovieChannelParams25[21].channelSetting;
        D_003FDCF0[7] = gMovieChannelParams25[22].channelSetting;
        D_003FDCF0[8] = gMovieChannelParams25[23].channelSetting;
        D_003FDCF0[9] = gMovieChannelParams25[24].channelSetting;
        D_003FDCF0[10] = gMovieChannelParams25[25].channelSetting;
        D_003FDCF0[11] = gMovieChannelParams25[26].channelSetting;
        D_003FDCF0[12] = gMovieChannelParams25[27].channelSetting;
        D_003FDCF0[13] = gMovieChannelParams25[28].channelSetting;
        D_003FDCF0[14] = gMovieChannelParams25[29].channelSetting;
        slotSetupMode0(246, gMovieChannelParams25[30].channelSetting, setupArgs);
        if (PadData[0].pressed & PAD_START) {
            movieNoOpStub27();
        }
    } else {
        slotReleaseChecked(46, 0);
    }
    if (gMovieChannelEnable[26].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams26[0].channelSetting;
        setupArgs[1] = gMovieChannelParams26[1].channelSetting;
        setupArgs[2] = gMovieChannelParams26[2].channelSetting;
        setupArgs[3] = gMovieChannelParams26[3].channelSetting;
        setupArgs[4] = gMovieChannelParams26[4].channelSetting;
        setupArgs[5] = gMovieChannelParams26[5].channelSetting;
        setupArgs[6] = gMovieChannelParams26[6].channelSetting;
        setupArgs[7] = gMovieChannelParams26[7].channelSetting;
        setupArgs[8] = gMovieChannelParams26[8].channelSetting;
        setupArgs[9] = gMovieChannelParams26[9].channelSetting;
        setupArgs[10] = gMovieChannelParams26[10].channelSetting;
        setupArgs[11] = gMovieChannelParams26[11].channelSetting;
        setupArgs[12] = gMovieChannelParams26[12].channelSetting;
        setupArgs[13] = gMovieChannelParams26[13].channelSetting;
        setupArgs[14] = gMovieChannelParams26[14].channelSetting;
        D_003FF290[0] = gMovieChannelParams26[15].channelSetting;
        D_003FF290[1] = gMovieChannelParams26[16].channelSetting;
        D_003FF290[2] = gMovieChannelParams26[17].channelSetting;
        D_003FF290[3] = gMovieChannelParams26[18].channelSetting;
        D_003FF290[4] = gMovieChannelParams26[19].channelSetting;
        D_003FF290[5] = gMovieChannelParams26[20].channelSetting;
        D_003FF290[6] = gMovieChannelParams26[21].channelSetting;
        D_003FF290[7] = gMovieChannelParams26[22].channelSetting;
        D_003FF290[8] = gMovieChannelParams26[23].channelSetting;
        D_003FF290[9] = gMovieChannelParams26[24].channelSetting;
        D_003FF290[10] = gMovieChannelParams26[25].channelSetting;
        D_003FF290[11] = gMovieChannelParams26[26].channelSetting;
        D_003FF290[12] = gMovieChannelParams26[27].channelSetting;
        D_003FF290[13] = gMovieChannelParams26[28].channelSetting;
        D_003FF290[14] = gMovieChannelParams26[29].channelSetting;
        slotSetupMode0(247, gMovieChannelParams26[30].channelSetting, setupArgs);
        if (PadData[0].pressed & PAD_START) {
            movieNoOpStub28();
        }
    } else {
        slotReleaseChecked(47, 0);
    }
    if (gMovieChannelEnable[27].channelSetting != 0) {
        setupArgs[0] = gMovieChannelParams27[0].channelSetting;
        setupArgs[1] = gMovieChannelParams27[1].channelSetting;
        setupArgs[2] = gMovieChannelParams27[2].channelSetting;
        setupArgs[3] = gMovieChannelParams27[3].channelSetting;
        setupArgs[4] = gMovieChannelParams27[4].channelSetting;
        setupArgs[5] = gMovieChannelParams27[5].channelSetting;
        setupArgs[6] = gMovieChannelParams27[6].channelSetting;
        setupArgs[7] = gMovieChannelParams27[7].channelSetting;
        setupArgs[8] = gMovieChannelParams27[8].channelSetting;
        setupArgs[9] = gMovieChannelParams27[9].channelSetting;
        setupArgs[10] = gMovieChannelParams27[10].channelSetting;
        setupArgs[11] = gMovieChannelParams27[11].channelSetting;
        setupArgs[12] = gMovieChannelParams27[12].channelSetting;
        setupArgs[13] = gMovieChannelParams27[13].channelSetting;
        setupArgs[14] = gMovieChannelParams27[14].channelSetting;
        D_00400830[0] = gMovieChannelParams27[15].channelSetting;
        D_00400830[1] = gMovieChannelParams27[16].channelSetting;
        D_00400830[2] = gMovieChannelParams27[17].channelSetting;
        D_00400830[3] = gMovieChannelParams27[18].channelSetting;
        D_00400830[4] = gMovieChannelParams27[19].channelSetting;
        D_00400830[5] = gMovieChannelParams27[20].channelSetting;
        D_00400830[6] = gMovieChannelParams27[21].channelSetting;
        D_00400830[7] = gMovieChannelParams27[22].channelSetting;
        D_00400830[8] = gMovieChannelParams27[23].channelSetting;
        D_00400830[9] = gMovieChannelParams27[24].channelSetting;
        D_00400830[10] = gMovieChannelParams27[25].channelSetting;
        D_00400830[11] = gMovieChannelParams27[26].channelSetting;
        D_00400830[12] = gMovieChannelParams27[27].channelSetting;
        D_00400830[13] = gMovieChannelParams27[28].channelSetting;
        D_00400830[14] = gMovieChannelParams27[29].channelSetting;
        slotSetupMode0(248, gMovieChannelParams27[30].channelSetting, setupArgs);
        if (PadData[0].pressed & PAD_START) {
            movieNoOpStub29();
        }
    } else {
        slotReleaseChecked(48, 0);
    }
}

s32 cycleStepARange100();
s32 cycleStepARange128();
s32 cycleStepARange360();
s32 cycleStepARange448();
s32 cycleStepARange65535();
s32 cycleStepASymRange128();
s32 cycleStepASymRange256();
s32 cycleStepASymRange4095();
s32 cycleStepASymRange512();
s32 cycleStepBRange100();
s32 cycleStepBRange128();
s32 cycleStepBRange360();
s32 cycleStepBRange448();
s32 cycleStepBRange65535();
s32 cycleStepBSymRange128();
s32 cycleStepBSymRange256();
s32 cycleStepBSymRange4095();
s32 cycleStepBSymRange512();
s32 channelTableEnterChild();
s32 channelTableToggleTerminator();
s32 slotHookNoop();
s32 tu356HeadEmpty();
s32 tu356TailEmpty();
extern char D_00550E88[];
extern char D_00550E90[];
extern char D_00550E98[];
extern char D_00550EB0[];
extern char D_00550EC0[];

s32 gMovieFormatArgs[4] = {
    D_00550E98, D_00550E90, D_00550E88, 0
};

ChannelParams gEnvParams[4] = {
    { D_0053C3C8, 0, { 0 }, 0, 1, 0, 0, envFlagsRefreshA, envFlagsRefreshB, 0 },
    { D_0053C3B8, 0, { 0 }, 0, 1, 0, 0, envFlagsRefreshA, envFlagsRefreshB, 0 },
    { D_0053C3A8, 0, { 0 }, 0, 1, 0, 0, envFlagsRefreshA, envFlagsRefreshB, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003EC660[8] = {
    D_0053C3D8, gEnvParams, 0, 0, 0, 0, 0, 0
};

ChannelParams gEnvCameraParams[5] = {
    { D_0053C418, 0, { 0 }, 0, 1, 0, 0, envCameraRefreshA, envCameraRefreshB, 0 },
    { D_0053C408, 0, { 0 }, 0, 1, 0, 0, envCameraRefreshA, envCameraRefreshB, 0 },
    { D_0053C3F8, 0, { 0 }, 0, 1, 0, 0, envCameraRefreshA, envCameraRefreshB, 0 },
    { D_0053C3E8, 0, { 0 }, 0, 1, 0, 0, envCameraRefreshA, envCameraRefreshB, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003EC9A0[8] = {
    D_0053C428, gEnvCameraParams, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams00[12] = {
    { D_0053C4C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4B0, 0, { 0 }, 0, 1, moviePlayFromStateTable, 0, movieCueActivate02, movieCueDeactivate02, 0 },
    { D_0053C4A0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C490, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C480, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C470, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C460, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { D_0053C450, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed00, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub01, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003ED140[8] = {
    D_0053C4D0, gMovieChannelParams00, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams01[11] = {
    { D_0053C518, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C508, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C4F8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C4E8, 0, { 0 }, 0, 1, 0, 0, movieCueActivateAuto04, movieCueDeactivateAuto04, 0 },
    { D_0053C4C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4B0, 0, { 0 }, 0, 1, moviePlayFromStateTable, 0, movieCueActivate02, movieCueDeactivate02, 0 },
    { D_0053C4D8, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed01, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub02, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003ED840[8] = {
    D_0053C528, gMovieChannelParams01, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams02[16] = {
    { D_0053C518, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C508, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C4F8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C558, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C548, 0, { 0 }, 0, 1, 0, 0, movieCueActivateAuto03, movieCueDeactivateAuto03, 0 },
    { D_0053C538, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { D_0053C3C8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C3B8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C3A8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4B0, 0, { 0 }, 0, 1, moviePlayFromStateTable, 0, movieCueActivate02, movieCueDeactivate02, 0 },
    { D_0053C4D8, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed02, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub03, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003EE260[8] = {
    D_0053C568, gMovieChannelParams02, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams03[11] = {
    { D_0053C518, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C598, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C588, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C578, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C4C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4B0, 0, { 0 }, 0, 1, moviePlayFromStateTable, 0, movieCueActivate02, movieCueDeactivate02, 0 },
    { D_0053C4D8, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed03, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub04, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003EE960[8] = {
    D_0053C5A8, gMovieChannelParams03, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams04[12] = {
    { D_0053C518, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C598, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C5B0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C588, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C578, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C4C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4B0, 0, { 0 }, 0, 1, moviePlayFromStateTable, 0, movieCueActivate02, movieCueDeactivate02, 0 },
    { D_0053C4D8, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed04, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub05, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003EF100[8] = {
    D_0053C5C0, gMovieChannelParams04, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams05[13] = {
    { D_0053C518, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C5F8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C5E8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053C588, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C5D8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C5C8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053C578, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C4C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4B0, 0, { 0 }, 0, 1, moviePlayFromStateTable, 0, movieCueActivate02, movieCueDeactivate02, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed05, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub06, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003EF940[8] = {
    D_0053C608, gMovieChannelParams05, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams06[15] = {
    { D_0053C518, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C508, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { D_0053C4F8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { D_0053C598, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C5B0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C638, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C628, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C618, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C4C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4B0, 0, { 0 }, 0, 1, moviePlayFromStateTable, 0, movieCueActivate02, movieCueDeactivate02, 0 },
    { D_0053C4D8, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed06, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub07, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F02C0[8] = {
    D_0053C648, gMovieChannelParams06, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams07[15] = {
    { D_0053C518, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C508, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { D_0053C4F8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { D_0053C598, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C5B0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C638, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C628, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C618, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C4C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4B0, 0, { 0 }, 0, 1, moviePlayFromStateTable, 0, movieCueActivate02, movieCueDeactivate02, 0 },
    { D_0053C4D8, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed07, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub08, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F0C40[8] = {
    D_0053C658, gMovieChannelParams07, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelsResetA[8] = {
    { D_0053C518, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C680, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C670, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelResetA, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub09, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F1160[8] = {
    D_0053C690, gMovieChannelsResetA, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelsResetB[6] = {
    { D_0053C518, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C4C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C670, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelResetB, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F1540[8] = {
    D_0053C6A0, gMovieChannelsResetB, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieLatchChannels[14] = {
    { D_0053C518, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C680, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C670, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { D_0053C6E0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C6D0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C6C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C6B0, 0, { 0 }, 0, 1, 0, 0, moviePlayerLatchStateA, moviePlayerLatchStateB, 0 },
    { D_0053C4C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4B0, 0, { 0 }, 0, 1, moviePlayFromStateTable, 0, movieCueActivate02, movieCueDeactivate02, 0 },
    { D_0053C4D8, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed10, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub10, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F1E20[8] = {
    D_0053C6F0, gMovieLatchChannels, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams11[16] = {
    { D_0053C7B0, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C7A0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C790, 0, { 0 }, 0, 1, 0, 0, cycleStepARange448, cycleStepBRange448, 0 },
    { D_0053C780, 0, { 0 }, 1, 1, moviePlayBank01, 0, movieCueActivate02Twin, movieCueDeactivate02Twin, 0 },
    { D_0053C770, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C760, 0, { 0 }, 0, 1, 0, 0, cycleStepARange448, cycleStepBRange448, 0 },
    { D_0053C750, 0, { 0 }, 0, 1, 0, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C740, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C730, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C720, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C710, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C700, 0, { 0 }, 0, 1, moviePlayFromStateTable, 0, movieCueActivate02, movieCueDeactivate02, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed11, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub11, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F2840[8] = {
    D_0053C7C0, gMovieChannelParams11, 0, 0, 0, 0, 0, 0
};

s32 gMoviePlayBankOneOffsets[4] = {
    D_0053C7E0, D_0053C7D8, D_00550EB0, 0
};

ChannelParams gMovieChannelsResetC[11] = {
    { D_0053C518, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C808, 0, { 0 }, 4, 1, moviePlayBank02, 0, movieCueActivate01, movieCueDeactivate01, 0 },
    { D_0053C7F8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C7E8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange100, cycleStepBRange100, 0 },
    { D_0053C4C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4B0, 0, { 0 }, 0, 1, moviePlayFromStateTable, 0, movieCueActivate02, movieCueDeactivate02, 0 },
    { D_0053C4D8, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelResetC, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub12, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F2F50[8] = {
    D_0053C818, gMovieChannelsResetC, 0, 0, 0, 0, 0, 0
};

s32 gMoviePlayBankTwoOffsets[2] = {
    D_0053C830, D_0053C828
};

ChannelParams gMovieChannelParams13[18] = {
    { D_0053C518, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C508, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C4F8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { D_0053C638, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C628, 0, { 0 }, 0, 1, 0, 0, cycleStepARange448, cycleStepBRange448, 0 },
    { D_0053C7F8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C848, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { D_0053C838, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C3C8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C3B8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C3A8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4B0, 0, { 0 }, 0, 1, moviePlayFromStateTable, 0, movieCueActivate02, movieCueDeactivate02, 0 },
    { D_0053C4D8, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed13, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub13, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F3AB8[8] = {
    D_0053C858, gMovieChannelParams13, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams14[14] = {
    { D_0053C7B0, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C7A0, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { D_0053C790, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { D_0053C770, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C760, 0, { 0 }, 0, 1, 0, 0, cycleStepARange448, cycleStepBRange448, 0 },
    { D_0053C890, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C710, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C700, 0, { 0 }, 0, 1, moviePlayFromStateTable, 0, movieCueActivate02, movieCueDeactivate02, 0 },
    { D_0053C880, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { D_0053C870, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed14, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub14, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F4398[8] = {
    D_0053C8A0, gMovieChannelParams14, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams15[19] = {
    { D_0053C508, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { D_0053C4F8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { D_0053C518, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C450, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { D_0053C8D8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C558, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C8C8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange128, cycleStepBRange128, 0 },
    { D_0053C8B8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C848, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C8A8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange128, cycleStepBRange128, 0 },
    { D_0053C3C8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C3B8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C3A8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4B0, 0, { 0 }, 0, 1, moviePlayFromStateTable, 0, movieCueActivate02, movieCueDeactivate02, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed15, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub15, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F4F98[8] = {
    D_0053C8E8, gMovieChannelParams15, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams16[15] = {
    { D_0053C7B0, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C7A0, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { D_0053C790, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { D_0053C770, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C760, 0, { 0 }, 0, 1, 0, 0, cycleStepARange448, cycleStepBRange448, 0 },
    { D_0053C8F8, 0, { 0 }, 0, 1, moviePlayBank03, 0, movieCueActivate08, movieCueDeactivate08, 0 },
    { D_0053C740, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C730, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C720, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C710, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C700, 0, { 0 }, 0, 1, moviePlayFromStateTable, 0, movieCueActivate02, movieCueDeactivate02, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed16, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub16, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F5918[8] = {
    D_0053C908, gMovieChannelParams16, 0, 0, 0, 0, 0, 0
};

s32 gMoviePlayBankThreeOffsets[10] = {
    1, 3, 7, 15, 31, 63, 127, 255,
    511, 0
};

ChannelParams gMovieChannelParams17[12] = {
    { D_0053C518, 0, { 0 }, 1, 1, moviePlayStateIndex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { D_0053C508, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { D_0053C4F8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { D_0053C7F8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { D_0053C918, 0, { 0 }, 0, 1, 0, 0, cycleStepARange448, cycleStepBRange448, 0 },
    { D_0053C3C8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C3B8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C3A8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed17, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub17, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F60E0[8] = {
    D_0053C928, gMovieChannelParams17, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelsResetD[9] = {
    { D_0053C958, 0, { 0 }, 0, 1, 0, 0, cycleStepARange360, cycleStepBRange360, 0 },
    { D_0053C948, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C938, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C4B0, 0, { 0 }, 0, 1, moviePlayFromStateTable, 0, movieCueActivate02, movieCueDeactivate02, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelResetD, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub18, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F66A0[8] = {
    D_0053C968, gMovieChannelsResetD, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams19[9] = {
    { D_0053C988, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange128, cycleStepBSymRange128, 0 },
    { D_0053C978, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange128, cycleStepBSymRange128, 0 },
    { D_0053C958, 0, { 0 }, 0, 1, 0, 0, cycleStepARange360, cycleStepBRange360, 0 },
    { D_0053C948, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C938, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange128, cycleStepBSymRange128, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed19, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub19, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F6C60[8] = {
    D_0053C998, gMovieChannelParams19, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelsResetE[7] = {
    { D_0053C4C0, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053C808, 0, { 0 }, 4, 1, moviePlayBank04, 0, movieCueActivate03, movieCueDeactivate03, 0 },
    { D_0053C9A8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelResetE, 0, 0, 0 },
    { D_0053C438, 0, { 0 }, 5, 1, 0, movieNoOpStub20, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F70E0[8] = {
    D_0053C9B8, gMovieChannelsResetE, 0, 0, 0, 0, 0, 0
};

s32 gMoviePlayBankFourOffsets[4] = {
    D_0053C9E8, D_0053C9E0, D_0053C9D8, D_0053C9D0
};

ChannelParams D_003F7110[34] = {
    { D_0053CBB8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053CBA8, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053CB98, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { D_0053CB88, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB78, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB68, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB58, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB48, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB38, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB28, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB18, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB08, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAF8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAE8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053CAD8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAC8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAB8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAA8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA98, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA88, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA78, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA68, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA58, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA48, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA38, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA28, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA18, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA08, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053C9F8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C9F0, 0, { 0 }, 5, 1, 0, movieNoOpStub22, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieNoOpStub21, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F8650[8] = {
    D_0053CBC8, D_003F7110, 0, 0, 0, 0, 0, 0
};

s32 D_003F8670[16] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

ChannelParams D_003F86B0[34] = {
    { D_0053CBB8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CBA8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB98, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB88, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB78, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB68, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB58, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB48, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB38, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB28, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB18, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB08, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAF8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAE8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053CAD8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAC8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAB8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAA8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA98, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA88, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA78, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA68, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA58, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA48, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA38, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA28, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA18, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA08, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053C9F8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C9F0, 0, { 0 }, 5, 1, 0, movieNoOpStub24, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieNoOpStub23, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003F9BF0[8] = {
    D_0053CBD8, D_003F86B0, 0, 0, 0, 0, 0, 0
};

s32 D_003F9C10[16] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams23[34] = {
    { D_0053CBB8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CBA8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB98, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB88, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB78, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB68, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB58, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB48, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB38, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB28, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB18, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB08, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAF8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAE8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053CAD8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAC8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAB8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAA8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA98, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA88, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA78, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA68, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA58, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA48, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA38, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA28, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA18, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA08, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053C9F8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C9F0, 0, { 0 }, 5, 1, 0, movieNoOpStub25, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed23, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003FB190[8] = {
    D_0053CBE8, gMovieChannelParams23, 0, 0, 0, 0, 0, 0
};

s32 D_003FB1B0[16] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams24[34] = {
    { D_0053CBB8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CBA8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB98, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB88, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB78, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB68, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB58, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB48, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB38, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB28, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB18, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB08, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAF8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAE8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053CAD8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAC8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAB8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAA8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA98, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA88, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA78, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA68, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA58, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA48, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA38, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA28, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA18, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA08, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053C9F8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C9F0, 0, { 0 }, 5, 1, 0, movieNoOpStub26, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed24, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003FC730[8] = {
    D_0053CBF8, gMovieChannelParams24, 0, 0, 0, 0, 0, 0
};

s32 D_003FC750[16] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams25[34] = {
    { D_0053CBB8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CBA8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB98, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB88, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB78, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB68, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB58, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB48, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB38, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB28, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB18, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB08, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAF8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAE8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053CAD8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAC8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAB8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAA8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA98, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA88, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA78, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA68, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA58, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA48, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA38, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA28, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA18, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA08, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053C9F8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C9F0, 0, { 0 }, 5, 1, 0, movieNoOpStub27, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed25, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003FDCD0[8] = {
    D_0053CC08, gMovieChannelParams25, 0, 0, 0, 0, 0, 0
};

s32 D_003FDCF0[16] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams26[34] = {
    { D_0053CBB8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CBA8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB98, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB88, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB78, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB68, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB58, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB48, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB38, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB28, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB18, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB08, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAF8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAE8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053CAD8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAC8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAB8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAA8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA98, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA88, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA78, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA68, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA58, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA48, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA38, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA28, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA18, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA08, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053C9F8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C9F0, 0, { 0 }, 5, 1, 0, movieNoOpStub28, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed26, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_003FF270[8] = {
    D_0053CC18, gMovieChannelParams26, 0, 0, 0, 0, 0, 0
};

s32 D_003FF290[16] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieChannelParams27[34] = {
    { D_0053CBB8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CBA8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB98, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB88, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB78, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB68, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB58, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB48, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB38, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB28, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB18, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CB08, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAF8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAE8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053CAD8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAC8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAB8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CAA8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA98, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA88, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA78, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA68, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA58, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA48, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA38, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA28, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA18, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053CA08, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { D_0053C9F8, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C9F0, 0, { 0 }, 5, 1, 0, movieNoOpStub29, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieChannelSeed27, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_00400810[8] = {
    D_0053CC28, gMovieChannelParams27, 0, 0, 0, 0, 0, 0
};

s32 D_00400830[16] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

ChannelParams gMovieSetupChannels[9] = {
    { D_0053CCB0, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { D_0053CC98, 0, { 0 }, 0, 1, moviePlayFloatBankA, 0, movieCueActivate0C, movieCueDeactivate0C, 0 },
    { D_0053CC80, 0, { 0 }, 0, 1, moviePlayFloatBankB, 0, movieCueActivate09, movieCueDeactivate09, 0 },
    { D_0053CC68, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { D_0053CC50, 0, { 0 }, 5, 1, 0, channelTableEnterChild, 0, 0, 0x3EC660 },
    { D_0053CC38, 0, { 0 }, 5, 1, 0, channelTableEnterChild, 0, 0, 0x3EC9A0 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053C440, 0, { 0 }, 5, 1, 0, movieSetupChannels, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_00400E10[8] = {
    D_0053CCC8, gMovieSetupChannels, 0, 0, 0, 0, 0, 0
};

f32 gMoviePlayFloatBankAValues[14] = {
    0.00100000005f, 0.00200000009f, 0.00499999989f, 0.00999999978f, 0.0199999996f, 0.0500000007f, 0.100000001f, 0.200000003f,
    0.5f, 1.0f, 2.0f, 5.0f, 10.0f, 0.0f
};

f32 gMoviePlayFloatBankBValues[12] = {
    0.00100000005f, 0.00200000009f, 0.00499999989f, 0.00999999978f, 0.0199999996f, 0.0500000007f, 0.100000001f, 0.200000003f,
    0.5f, 1.0f, 0.0f, 0.0f
};

ChannelParams gMovieChannelEnable[36] = {
    { D_0053C4D8, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3ED140 },
    { D_0053CEE0, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3ED840 },
    { D_0053CED0, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3EE260 },
    { D_0053CEC0, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3EE960 },
    { D_0053CEB0, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3EF100 },
    { D_0053CEA0, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3EF940 },
    { D_0053CE90, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F02C0 },
    { D_0053CE80, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F0C40 },
    { D_0053CE70, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F1160 },
    { D_0053CE60, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F1540 },
    { D_0053CE50, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F1E20 },
    { D_0053CE40, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F2840 },
    { D_0053CE30, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F2F50 },
    { D_0053CE20, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F3AB8 },
    { D_0053CE10, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F4398 },
    { D_0053CE00, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F4F98 },
    { D_0053CDF0, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F5918 },
    { D_0053CDE0, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F60E0 },
    { D_0053CDD0, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F66A0 },
    { D_0053CDC0, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F6C60 },
    { D_0053CDB0, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F70E0 },
    { D_0053CDA0, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F8650 },
    { D_0053CD90, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F9BF0 },
    { D_0053CD80, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3FB190 },
    { D_0053CD70, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3FC730 },
    { D_0053CD60, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3FDCD0 },
    { D_0053CD50, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3FF270 },
    { D_0053CD40, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x400810 },
    { gMovieFormatDefault, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { D_0053CD30, 0, { 0 }, 0, 1, moviePlayBank05, 0, movieCueActivate05Latch, movieCueDeactivate05Latch, 0 },
    { D_0053CD20, 0, { 0 }, 0, 1, moviePlayBank06, 0, movieCueActivate02Latch, movieCueDeactivate02Latch, 0 },
    { D_0053CD10, 0, { 0 }, 5, 1, 0, channelTableEnterChild, 0, 0, 0x400E10 },
    { D_0053CD00, 0, { 0 }, 5, 1, 0, slotHookNoop, 0, 0, 0 },
    { D_0053CCF0, 0, { 0 }, 5, 1, 0, sceneCallbackReset, 0, 0, 0 },
    { D_0053CCE0, 0, { 0 }, 3, 1, moviePlayDefault, movieStateSetActive, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 D_00402518[8] = {
    D_0053CEF0, gMovieChannelEnable, 0, 0, 0, 0, 0, 0
};

s32 gMoviePlayBankFiveOffsets[6] = {
    D_00550EC0, D_0053CF20, D_0053CF18, D_0053CF10, D_0053CF00, D_0053CEF8
};

s32 gMoviePlayBankSixOffsets[20] = {
    D_00550EC0, D_0053CF40, D_0053CF38, D_0053CF30, D_0053CF28, 0, 0, 0x53D358,
    0, 0, tu356HeadEmpty, tu356TailEmpty, 0, 0x53D368, 0, 0,
    tu356HeadEmpty, 0, 0, 0
};

s32 gHudOffsetLimits[8] = {
    18, 0, 21, 19, 21, 44, 21, 69
};

/* Menu texts after the float format, in address order (the D_0053CF48.. ones are read by asm movieTestInit). */
/* JP: ＥＸＩＴ　　　
 * EN: EXIT */
const char D_0053CCE0[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xc9" "\xa3" "\xd4" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "";

/* JP: エンカウント　
 * EN: Encounter */
const char D_0053CCF0[16] = "\xa5" "\xa8" "\xa5" "\xf3" "\xa5" "\xab" "\xa5" "\xa6" "\xa5" "\xf3" "\xa5" "\xc8" "\xa1" "\xa1" "";

/* JP: ＳＰ列挙　　　
 * EN: SP enumeration */
const char D_0053CD00[16] = "\xa3" "\xd3" "\xa3" "\xd0" "\xce" "\xf3" "\xb5" "\xf3" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "";

/* JP: オプション　　
 * EN: Options */
const char D_0053CD10[16] = "\xa5" "\xaa" "\xa5" "\xd7" "\xa5" "\xb7" "\xa5" "\xe7" "\xa5" "\xf3" "\xa1" "\xa1" "\xa1" "\xa1" "";

/* JP: マップ　　　：
 * EN: Map: */
const char D_0053CD20[16] = "\xa5" "\xde" "\xa5" "\xc3" "\xa5" "\xd7" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: キャラ　　　：
 * EN: Character: */
const char D_0053CD30[16] = "\xa5" "\xad" "\xa5" "\xe3" "\xa5" "\xe9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 実験室７　　：
 * EN: Laboratory 7: */
const char D_0053CD40[16] = "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "\xa3" "\xb7" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 実験室６　　：
 * EN: Laboratory 6: */
const char D_0053CD50[16] = "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "\xa3" "\xb6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 実験室５　　：
 * EN: Laboratory 5: */
const char D_0053CD60[16] = "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "\xa3" "\xb5" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 実験室４　　：
 * EN: Laboratory 4: */
const char D_0053CD70[16] = "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "\xa3" "\xb4" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 実験室３　　：
 * EN: Laboratory 3: */
const char D_0053CD80[16] = "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "\xa3" "\xb3" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 実験室２　　：
 * EN: Laboratory 2: */
const char D_0053CD90[16] = "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "\xa3" "\xb2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 実験室　　　：
 * EN: Laboratory: */
const char D_0053CDA0[16] = "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ソフト　　　：
 * EN: Soft: */
const char D_0053CDB0[16] = "\xa5" "\xbd" "\xa5" "\xd5" "\xa5" "\xc8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 画像補正　　：
 * EN: Image correction: */
const char D_0053CDC0[16] = "\xb2" "\xe8" "\xc1" "\xfc" "\xca" "\xe4" "\xc0" "\xb5" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: モノクロ　　：
 * EN: Monochrome: */
const char D_0053CDD0[16] = "\xa5" "\xe2" "\xa5" "\xce" "\xa5" "\xaf" "\xa5" "\xed" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ネガポジ　　：
 * EN: Negative/positive: */
const char D_0053CDE0[16] = "\xa5" "\xcd" "\xa5" "\xac" "\xa5" "\xdd" "\xa5" "\xb8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: モザイク　　：
 * EN: Mosaic: */
const char D_0053CDF0[16] = "\xa5" "\xe2" "\xa5" "\xb6" "\xa5" "\xa4" "\xa5" "\xaf" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 陽炎　　　　：
 * EN: Heat haze: */
const char D_0053CE00[16] = "\xcd" "\xdb" "\xb1" "\xea" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 屈曲　　　　：
 * EN: Bend: */
const char D_0053CE10[16] = "\xb6" "\xfe" "\xb6" "\xca" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: トーラス　　：
 * EN: Torus: */
const char D_0053CE20[16] = "\xa5" "\xc8" "\xa1" "\xbc" "\xa5" "\xe9" "\xa5" "\xb9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ノイズ２　　：
 * EN: Noise 2: */
const char D_0053CE30[16] = "\xa5" "\xce" "\xa5" "\xa4" "\xa5" "\xba" "\xa3" "\xb2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ノイズ　　　：
 * EN: Noise: */
const char D_0053CE40[16] = "\xa5" "\xce" "\xa5" "\xa4" "\xa5" "\xba" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: スペキュラー：
 * EN: Specular: */
const char D_0053CE50[16] = "\xa5" "\xb9" "\xa5" "\xda" "\xa5" "\xad" "\xa5" "\xe5" "\xa5" "\xe9" "\xa1" "\xbc" "\xa1" "\xa7" "";

/* JP: 被写界深度２：
 * EN: Depth of field 2: */
const char D_0053CE60[16] = "\xc8" "\xef" "\xbc" "\xcc" "\xb3" "\xa6" "\xbf" "\xbc" "\xc5" "\xd9" "\xa3" "\xb2" "\xa1" "\xa7" "";

/* JP: 被写界深度　：
 * EN: Depth of field: */
const char D_0053CE70[16] = "\xc8" "\xef" "\xbc" "\xcc" "\xb3" "\xa6" "\xbf" "\xbc" "\xc5" "\xd9" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 波紋２　　　：
 * EN: Ripple 2: */
const char D_0053CE80[16] = "\xc7" "\xc8" "\xcc" "\xe6" "\xa3" "\xb2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 波紋　　　　：
 * EN: Ripple: */
const char D_0053CE90[16] = "\xc7" "\xc8" "\xcc" "\xe6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: うねり２　　：
 * EN: Undulation 2: */
const char D_0053CEA0[16] = "\xa4" "\xa6" "\xa4" "\xcd" "\xa4" "\xea" "\xa3" "\xb2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: うねり　　　：
 * EN: Undulation: */
const char D_0053CEB0[16] = "\xa4" "\xa6" "\xa4" "\xcd" "\xa4" "\xea" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 歪曲　　　　：
 * EN: Distortion: */
const char D_0053CEC0[16] = "\xcf" "\xc4" "\xb6" "\xca" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 波状ブラー２：
 * EN: Wave blur 2: */
const char D_0053CED0[16] = "\xc7" "\xc8" "\xbe" "\xf5" "\xa5" "\xd6" "\xa5" "\xe9" "\xa1" "\xbc" "\xa3" "\xb2" "\xa1" "\xa7" "";

/* JP: 波状ブラー　：
 * EN: Wave blur: */
const char D_0053CEE0[16] = "\xc7" "\xc8" "\xbe" "\xf5" "\xa5" "\xd6" "\xa5" "\xe9" "\xa1" "\xbc" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 設定
 * EN: Settings */
const char D_0053CEF0[8] = "\xc0" "\xdf" "\xc4" "\xea" "";

const char D_0053CEF8[8] = "ZIGGY";

/* JP: ネピリム
 * EN: Nephilim */
const char D_0053CF00[16] = "\xa5" "\xcd" "\xa5" "\xd4" "\xa5" "\xea" "\xa5" "\xe0" "";

/* JP: ゾハル
 * EN: Zohar */
const char D_0053CF10[8] = "\xa5" "\xbe" "\xa5" "\xcf" "\xa5" "\xeb" "";

/* JP: ロボ
 * EN: Robo */
const char D_0053CF18[8] = "\xa5" "\xed" "\xa5" "\xdc" "";

const char D_0053CF20[8] = "KOS-MOS";

const char D_0053CF28[8] = "OMG19";

const char D_0053CF30[8] = "MOM28";

const char D_0053CF38[8] = "MOM24";

const char D_0053CF40[8] = "MOM14";

const char D_0053CF48[56] = "host0:/home/xeno/work/tetsuya/chara/C3kosmos01.pxy";

const char D_0053CF80[56] = "host0:/home/xeno/work/tetsuya/chara/C3kosmos01.txy";

const char D_0053CFB8[48] = "host0:/home/xeno/work/tetsuya/chara/pcr02a.pxy";

const char D_0053CFE8[48] = "host0:/home/xeno/work/tetsuya/chara/pcr02a.txy";

const char D_0053D018[48] = "host0:/home/xeno/work/tetsuya/chara/mobj163.pxy";

const char D_0053D048[48] = "host0:/home/xeno/work/tetsuya/chara/mobj163.txy";

const char D_0053D078[56] = "host0:/home/xeno/work/tetsuya/chara/nephilim01.pxy";

const char D_0053D0B0[56] = "host0:/home/xeno/work/tetsuya/chara/nephilim01.txy";

const char D_0053D0E8[64] = "host0:/home/xeno/work/tetsuya/chara/fe_test/ziggy/ziggy.pxy";

const char D_0053D128[64] = "host0:/home/xeno/work/tetsuya/chara/fe_test/ziggy/ziggy.txy";

const char D_0053D168[64] = "host0:/home/xeno/work/tetsuya/chara/fe_test/ziggy/ziggy.xap";

const char D_0053D1A8[64] = "host0:/home/xeno/work/tetsuya/chara/fe_test/ziggy/ziggy.xhr";

const char D_0053D1E8[64] = "host0:/home/xeno/work/tetsuya/chara/fe_test/ziggy/ziggy.epf";

const char D_0053D228[48] = "host0:/home/xeno/work/tetsuya/map/E2_MOM14.pxy";

const char D_0053D258[48] = "host0:/home/xeno/work/tetsuya/map/E2_MOM14.txy";

const char D_0053D288[48] = "host0:/home/xeno/work/tetsuya/map/E2_MOM24.pxy";

/* JP: host0:/home/xeno/work/tetsuya/map/E2_MOM24.txy\000\000  ある\n
 * EN: Map file path on the host, with a trailing 'aru' (is present) note. */
const char D_0053D2B8[56] = "host0:/home/xeno/work/tetsuya/map/E2_MOM24.txy\x00" "\x00" "  \xa4" "\xa2" "\xa4" "\xeb" "\n";
