#include "common.h"
#include "main/xgl_render.h"
#include "main/pad_data.h"

typedef unsigned char u8;

typedef int s32;

typedef struct RenderStepRecord {
    /* 0x00 */ s32 renderHandler;
    /* 0x04 */ u8 unk04[0x20];
} RenderStepRecord;

extern RenderStepRecord gRenderStepTable[];

s32 gRenderStepIndex = 0;

s32 gRenderStepStatus = 0;

extern s32 gRenderCallback;
extern s32 runGuardedStepFallback(void);
extern void eventViewerTestSetup(void);
void xglRenderIoBegin(void);
s32 eventViewerTestStepMenu(void);
void eventViewerTestDrawMenu(void);
void xglFontPrint(int x, int y, unsigned int color, const char *text);
void xglRenderClearFrame(void);
extern char eventViewerStepNames[];
extern const unsigned int D_0053DDC8[4];
extern const char eventViewerDebugBanner[24];
extern const unsigned int D_0053DDF0[4];
extern const char eventViewerExitHint[24];
extern const unsigned int D_0053DE18[4];
extern const unsigned int D_0053DE28[2];
extern const unsigned int D_0053DE30[4];

/* Opens the EventViewer test screen: clears the frame, sets a dark grey background, points the
 * render callback at eventViewerTestStepMenu and resets the menu cursor and the step status. */
s32 eventViewerTestOpen(void) {
    xglRenderClearFrame();
    gEnvFlags.color.red = 64;
    gEnvFlags.color.green = 64;
    gEnvFlags.color.blue = 64;
    gEnvFlags.color.alpha = 0;
    gRenderCallback = (s32) eventViewerTestStepMenu;
    gRenderStepIndex = 0;
    gRenderStepStatus = 0;
    return 0;
}

extern s32 gRenderStepIndex;
extern s32 gRenderStepStatus;

/* Runs the step selected in the menu: installs its handler as the render callback, or finishes at once
 * when the entry has none. Returns 1 when there is no handler or when the cross button confirmed it. */
s32 entryTableSelectCurrent(void) {
    s32 renderHandler;
    s32 isStepFinished;

    renderHandler = gRenderStepTable[gRenderStepIndex].renderHandler;
    isStepFinished = gRenderStepStatus == 2;
    if (renderHandler != 0) {
        gRenderCallback = renderHandler;
    } else {
        isStepFinished = 1;
    }
    xglRenderIoBegin();
    return isStepFinished;
}

/* Step menu callback: D-pad up and down move the cursor over the three steps, circle sets status 1 and
 * cross sets status 2. Once a status is set the callback switches to entryTableSelectCurrent. */
s32 eventViewerTestStepMenu(void) {
    if (PadData[0].repeated & PAD_DOWN) {
        gRenderStepIndex++;
        if (gRenderStepIndex >= 3) {
            gRenderStepIndex = 0;
        }
    }
    if (PadData[0].repeated & PAD_UP) {
        gRenderStepIndex--;
        if (gRenderStepIndex < 0) {
            gRenderStepIndex = 2;
        }
    }
    if (PadData[0].pressed & PAD_CIRCLE) {
        gRenderStepStatus = 1;
    }
    if (PadData[0].pressed & PAD_CROSS) {
        gRenderStepStatus = 2;
    }
    eventViewerTestDrawMenu();
    if (gRenderStepStatus != 0) {
        gRenderCallback = (s32) entryTableSelectCurrent;
    }
    return 0;
}

/* Draws the EventViewer menu: the title and footer lines, then the three step names with the cursor
 * marker on gRenderStepIndex. */
void eventViewerTestDrawMenu(void) {
    s32 i;

    xglFontPrint(0, 0, 0xFFFFF0, (const char *) D_0053DDC8);
    xglFontPrint(0, 0, 0xFFFFF0, eventViewerDebugBanner);
    xglFontPrint(0, 0, 0xFFFFF0, (const char *) D_0053DDF0);
    xglFontPrint(400, 420, 0xFFFFF0, eventViewerExitHint);
    xglFontPrint(0, 0, 0xFFFFF0, "\022\020\020");
    xglFontPrint(0, 0, 0xFFFFF0, (const char *) D_0053DE18);

    for (i = 0; i < 3; i++) {
        if (i == gRenderStepIndex) {
            xglFontPrint(0, 0, 0xFFFFF0, (const char *) D_0053DE28);
            xglFontPrint(20, i * 20 + 30, 0xFFFFF0, eventViewerStepNames + i * 36);
        } else {
            xglFontPrint(0, 0, 0xFFFFF0, (const char *) D_0053DE30);
            xglFontPrint(30, i * 20 + 30, 0xFFFFF0, eventViewerStepNames + i * 36);
        }
    }
}

const unsigned int D_0053DDC8[4] = {
    0x10E030Du, 0x80000001u, 793, 0
};

const char eventViewerDebugBanner[24] = "*** NAKAJIMA_TEST ***";

const unsigned int D_0053DDF0[4] = {
    0x10E030Du, 1, 0x190C0C12u, 3
};

/* JP: ×ボタンでもExit
 * EN: Exit also works with the cross button */
const char eventViewerExitHint[24] = "\xa1" "\xdf" "\xa5" "\xdc" "\xa5" "\xbf" "\xa5" "\xf3" "\xa4" "\xc7" "\xa4" "\xe2" "Exit";

const unsigned int D_0053DE18[4] = {
    0x10E030Du, 0x40000001u, 793, 0
};

const unsigned int D_0053DE28[2] = {
    0x7880480Cu, 0
};

const unsigned int D_0053DE30[4] = {
    0x8080800Cu, 0, 0, 0
};

/* JP: クレスケンスススス
 * EN: Crescens (name label) */
const char D_0053DE40[24] = "\xa5" "\xaf" "\xa5" "\xec" "\xa5" "\xb9" "\xa5" "\xb1" "\xa5" "\xf3" "\xa5" "\xb9" "\xa5" "\xb9" "\xa5" "\xb9" "\xa5" "\xb9";

const char D_0053DE58[16] = "E.S.Zebulun";

const char D_0053DE68[16] = "E.S.Asher";

const char D_0053DE78[16] = "E.S.Reuben";

/* JP: 戦闘から離脱します。
 * EN: Leaves the battle. */
const char D_0053DE88[24] = "\xc0" "\xef" "\xc6" "\xae" "\xa4" "\xab" "\xa4" "\xe9" "\xce" "\xa5" "\xc3" "\xa6" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 離脱
 * EN: Leave */
const char D_0053DEA0[8] = "\xce" "\xa5" "\xc3" "\xa6";

/* JP: 作戦を変更します。
 * EN: Changes the tactics. */
const char D_0053DEA8[24] = "\xba" "\xee" "\xc0" "\xef" "\xa4" "\xf2" "\xca" "\xd1" "\xb9" "\xb9" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 作戦
 * EN: Tactics */
const char D_0053DEC0[8] = "\xba" "\xee" "\xc0" "\xef";

/* JP: 武器を変更します。
 * EN: Changes the weapon. */
const char D_0053DEC8[24] = "\xc9" "\xf0" "\xb4" "\xef" "\xa4" "\xf2" "\xca" "\xd1" "\xb9" "\xb9" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 武器変更
 * EN: Change weapon */
const char D_0053DEE0[16] = "\xc9" "\xf0" "\xb4" "\xef" "\xca" "\xd1" "\xb9" "\xb9";

/* JP: 消費エネルギー選択ウィンドウを開きます。
 * EN: Opens the energy-cost selection window. */
const char D_0053DEF0[48] = "\xbe" "\xc3" "\xc8" "\xf1" "\xa5" "\xa8" "\xa5" "\xcd" "\xa5" "\xeb" "\xa5" "\xae" "\xa1" "\xbc" "\xc1" "\xaa" "\xc2" "\xf2" "\xa5" "\xa6" "\xa5" "\xa3" "\xa5" "\xf3" "\xa5" "\xc9" "\xa5" "\xa6" "\xa4" "\xf2" "\xb3" "\xab" "\xa4" "\xad" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: チャージ
 * EN: Charge */
const char D_0053DF20[16] = "\xa5" "\xc1" "\xa5" "\xe3" "\xa1" "\xbc" "\xa5" "\xb8";

/* JP: アイテム選択ウィンドウを開きます。
 * EN: Opens the item selection window. */
const char D_0053DF30[40] = "\xa5" "\xa2" "\xa5" "\xa4" "\xa5" "\xc6" "\xa5" "\xe0" "\xc1" "\xaa" "\xc2" "\xf2" "\xa5" "\xa6" "\xa5" "\xa3" "\xa5" "\xf3" "\xa5" "\xc9" "\xa5" "\xa6" "\xa4" "\xf2" "\xb3" "\xab" "\xa4" "\xad" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: アイテム
 * EN: Item */
const char D_0053DF58[16] = "\xa5" "\xa2" "\xa5" "\xa4" "\xa5" "\xc6" "\xa5" "\xe0";

/* JP: 必殺技選択ウィンドウが開きます。
 * EN: Opens the special-move selection window. */
const char D_0053DF68[40] = "\xc9" "\xac" "\xbb" "\xa6" "\xb5" "\xbb" "\xc1" "\xaa" "\xc2" "\xf2" "\xa5" "\xa6" "\xa5" "\xa3" "\xa5" "\xf3" "\xa5" "\xc9" "\xa5" "\xa6" "\xa4" "\xac" "\xb3" "\xab" "\xa4" "\xad" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: アニマ覚醒
 * EN: Anima awakening */
const char D_0053DF90[16] = "\xa5" "\xa2" "\xa5" "\xcb" "\xa5" "\xde" "\xb3" "\xd0" "\xc0" "\xc3";

/* JP: 通常攻撃を行います。
 * EN: Performs a normal attack. */
const char D_0053DFA0[24] = "\xc4" "\xcc" "\xbe" "\xef" "\xb9" "\xb6" "\xb7" "\xe2" "\xa4" "\xf2" "\xb9" "\xd4" "\xa4" "\xa4" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 攻撃
 * EN: Attack */
const char D_0053DFB8[8] = "\xb9" "\xb6" "\xb7" "\xe2";

/* JP: 戻ります。
 * EN: Goes back. */
const char D_0053DFC0[16] = "\xcc" "\xe1" "\xa4" "\xea" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 戻る
 * EN: Back */
const char D_0053DFD0[8] = "\xcc" "\xe1" "\xa4" "\xeb";

/* JP: 特殊攻撃です。
 * EN: Special attack. */
const char D_0053DFD8[16] = "\xc6" "\xc3" "\xbc" "\xec" "\xb9" "\xb6" "\xb7" "\xe2" "\xa4" "\xc7" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 特殊
 * EN: Special */
const char D_0053DFE8[8] = "\xc6" "\xc3" "\xbc" "\xec";

/* JP: 射撃攻撃です。
 * EN: Shooting attack. */
const char D_0053DFF0[16] = "\xbc" "\xcd" "\xb7" "\xe2" "\xb9" "\xb6" "\xb7" "\xe2" "\xa4" "\xc7" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 射撃
 * EN: Shoot */
const char D_0053E000[8] = "\xbc" "\xcd" "\xb7" "\xe2";

/* JP: 格闘攻撃です。
 * EN: Melee attack. */
const char D_0053E008[16] = "\xb3" "\xca" "\xc6" "\xae" "\xb9" "\xb6" "\xb7" "\xe2" "\xa4" "\xc7" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 格闘
 * EN: Melee */
const char D_0053E018[8] = "\xb3" "\xca" "\xc6" "\xae";

/* JP: 戻る30
 * EN: Back 30 */
const char D_0053E020[8] = "\xcc" "\xe1" "\xa4" "\xeb" "30";

/* JP: 特殊29
 * EN: Special 29 */
const char D_0053E028[8] = "\xc6" "\xc3" "\xbc" "\xec" "29";

/* JP: 射撃28
 * EN: Shoot 28 */
const char D_0053E030[8] = "\xbc" "\xcd" "\xb7" "\xe2" "28";

/* JP: 格闘27
 * EN: Melee 27 */
const char D_0053E038[8] = "\xb3" "\xca" "\xc6" "\xae" "27";

/* JP: 特殊26
 * EN: Special 26 */
const char D_0053E040[8] = "\xc6" "\xc3" "\xbc" "\xec" "26";

/* JP: 射撃25
 * EN: Shoot 25 */
const char D_0053E048[8] = "\xbc" "\xcd" "\xb7" "\xe2" "25";

/* JP: 格闘24
 * EN: Melee 24 */
const char D_0053E050[8] = "\xb3" "\xca" "\xc6" "\xae" "24";

/* JP: 特殊23
 * EN: Special 23 */
const char D_0053E058[8] = "\xc6" "\xc3" "\xbc" "\xec" "23";

/* JP: 射撃22
 * EN: Shoot 22 */
const char D_0053E060[8] = "\xbc" "\xcd" "\xb7" "\xe2" "22";

/* JP: 格闘21
 * EN: Melee 21 */
const char D_0053E068[8] = "\xb3" "\xca" "\xc6" "\xae" "21";

/* JP: 特殊20
 * EN: Special 20 */
const char D_0053E070[8] = "\xc6" "\xc3" "\xbc" "\xec" "20";

/* JP: 射撃19
 * EN: Shoot 19 */
const char D_0053E078[8] = "\xbc" "\xcd" "\xb7" "\xe2" "19";

/* JP: 格闘18
 * EN: Melee 18 */
const char D_0053E080[8] = "\xb3" "\xca" "\xc6" "\xae" "18";

/* JP: 特殊17
 * EN: Special 17 */
const char D_0053E088[8] = "\xc6" "\xc3" "\xbc" "\xec" "17";

/* JP: 射撃16
 * EN: Shoot 16 */
const char D_0053E090[8] = "\xbc" "\xcd" "\xb7" "\xe2" "16";

/* JP: 格闘15
 * EN: Melee 15 */
const char D_0053E098[8] = "\xb3" "\xca" "\xc6" "\xae" "15";

/* JP: 特殊14
 * EN: Special 14 */
const char D_0053E0A0[8] = "\xc6" "\xc3" "\xbc" "\xec" "14";

/* JP: 射撃13
 * EN: Shoot 13 */
const char D_0053E0A8[8] = "\xbc" "\xcd" "\xb7" "\xe2" "13";

/* JP: 格闘12
 * EN: Melee 12 */
const char D_0053E0B0[8] = "\xb3" "\xca" "\xc6" "\xae" "12";

/* JP: 特殊11
 * EN: Special 11 */
const char D_0053E0B8[8] = "\xc6" "\xc3" "\xbc" "\xec" "11";

/* JP: 射撃10
 * EN: Shoot 10 */
const char D_0053E0C0[8] = "\xbc" "\xcd" "\xb7" "\xe2" "10";

/* JP: 格闘9
 * EN: Melee 9 */
const char D_0053E0C8[8] = "\xb3" "\xca" "\xc6" "\xae" "9";

/* JP: 特殊8
 * EN: Special 8 */
const char D_0053E0D0[8] = "\xc6" "\xc3" "\xbc" "\xec" "8";

/* JP: 射撃7
 * EN: Shoot 7 */
const char D_0053E0D8[8] = "\xbc" "\xcd" "\xb7" "\xe2" "7";

/* JP: 格闘6
 * EN: Melee 6 */
const char D_0053E0E0[8] = "\xb3" "\xca" "\xc6" "\xae" "6";

/* JP: 特殊5
 * EN: Special 5 */
const char D_0053E0E8[8] = "\xc6" "\xc3" "\xbc" "\xec" "5";

/* JP: 射撃4
 * EN: Shoot 4 */
const char D_0053E0F0[8] = "\xbc" "\xcd" "\xb7" "\xe2" "4";

/* JP: 格闘3
 * EN: Melee 3 */
const char D_0053E0F8[8] = "\xb3" "\xca" "\xc6" "\xae" "3";

/* JP: 特殊2
 * EN: Special 2 */
const char D_0053E100[8] = "\xc6" "\xc3" "\xbc" "\xec" "2";

/* JP: 射撃1
 * EN: Shoot 1 */
const char D_0053E108[8] = "\xbc" "\xcd" "\xb7" "\xe2" "1";

/* JP: 格闘0
 * EN: Melee 0 */
const char D_0053E110[8] = "\xb3" "\xca" "\xc6" "\xae" "0";

/* JP: 命令します。
 * EN: Gives the order. */
const char D_0053E118[16] = "\xcc" "\xbf" "\xce" "\xe1" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 防衛します。
 * EN: Defends. */
const char D_0053E128[16] = "\xcb" "\xc9" "\xb1" "\xd2" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 殲滅します。
 * EN: Annihilates. */
const char D_0053E138[16] = "\xdd" "\xd3" "\xcc" "\xc7" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 警戒します。
 * EN: Stays on alert. */
const char D_0053E148[16] = "\xb7" "\xd9" "\xb2" "\xfc" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 命令
 * EN: Order */
const char D_0053E158[8] = "\xcc" "\xbf" "\xce" "\xe1";

/* JP: 防衛
 * EN: Defend */
const char D_0053E160[8] = "\xcb" "\xc9" "\xb1" "\xd2";

/* JP: 殲滅
 * EN: Annihilate */
const char D_0053E168[8] = "\xdd" "\xd3" "\xcc" "\xc7";

/* JP: 警戒
 * EN: Alert */
const char D_0053E170[8] = "\xb7" "\xd9" "\xb2" "\xfc";

const char D_0053E178[8] = "REUBEN";

/* JP: メッセージ\nてすとてすとてすと\nてすとてすとてすとてす\nです。\n\000\000\000\000\000技名の\n改行テスト
 * EN: Message record: name ASHER, a float, then the message text */
const char D_0053E180[112] = "ASHER\x00" "\x00" "\x00" "<\xa1" "\xfb" ">\xa5" "\xe1" "\xa5" "\xc3" "\xa5" "\xbb" "\xa1" "\xbc" "\xa5" "\xb8" "\\n\xa4" "\xc6" "\xa4" "\xb9" "\xa4" "\xc8" "\xa4" "\xc6" "\xa4" "\xb9" "\xa4" "\xc8" "\xa4" "\xc6" "\xa4" "\xb9" "\xa4" "\xc8" "\\n\xa4" "\xc6" "\xa4" "\xb9" "\xa4" "\xc8" "\xa4" "\xc6" "\xa4" "\xb9" "\xa4" "\xc8" "\xa4" "\xc6" "\xa4" "\xb9" "\xa4" "\xc8" "\xa4" "\xc6" "\xa4" "\xb9" "\\n\xa4" "\xc7" "\xa4" "\xb9" "\xa1" "\xa3" "\x0a" "\x00" "\x00" "\x00" "\x00" "\x00" "\xb5" "\xbb" "\xcc" "\xbe" "\xa4" "\xce" "\\n\xb2" "\xfe" "\xb9" "\xd4" "\xa5" "\xc6" "\xa5" "\xb9" "\xa5" "\xc8";

char eventViewerStepNames[32] = "EventViewer Test";

/* Render step table: two 36-byte records (handler, 32-byte name field).
 * D_00403B68 below holds the 8 zero bytes that end the 80-byte label. */
RenderStepRecord gRenderStepTable[2] = {
    { (s32) runGuardedStepFallback, "Battle test Robo" },
    { (s32) eventViewerTestSetup, "Exit" },
};

s32 D_00403B68[2] = { 0, 0 };

s32 gRenderCallback = 0;
