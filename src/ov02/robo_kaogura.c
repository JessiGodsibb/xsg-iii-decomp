/*
 * Original TU 96: 0x00ab6298..0x00ab6770 (11 functions)
 */
#include "common.h"

typedef int s32;

typedef struct RoboNameEntry {
    const char *name;
    float value;
} RoboNameEntry;

typedef struct RoboScriptSlot {
    s32 unk00;
    s32 unk04;
    s32 secondArg;
    s32 thirdArg;
} RoboScriptSlot;

/* Literals named by the pointer tables, defined below in address order. */
extern const char gKaoguraNameEve06[];
extern const char gKaoguraNameEve05[];
extern const char gKaoguraNameEve04[];
extern const char gKaoguraNameEve03[];
extern const char gKaoguraNameEve02[];
extern const char gKaoguraNameEve01[];
extern const char gKaoguraNameEve00[];
extern const char gKaoguraNameDinahFDead[];
extern const char gKaoguraNameDinahF[];
extern const char gKaoguraNameDinahBDead[];
extern const char gKaoguraNameDinahB[];
extern const char gKaoguraNameDinahRDead[];
extern const char gKaoguraNameDinahR[];
extern const char gKaoguraNameDinahDead[];
extern const char gKaoguraNameDinah[];
extern const char gKaoguraNameZebulunDead[];
extern const char gKaoguraNameZebulun[];
extern const char gKaoguraNameReubenDead[];
extern const char gKaoguraNameReuben[];
extern const char gKaoguraNameAsherDead[];
extern const char gKaoguraNameAsher[];
extern const char gKaoguraNameDummy[];
extern const char gKaoguraNameOpe2Din2Reu[];
extern const char gKaoguraNameOpe2Din2Zeb[];
extern const char gKaoguraNameOpe2Din2Ash[];
extern const char gKaoguraNameOpe2ReuZeb[];
extern const char gKaoguraNameOpe2ReuDin1[];
extern const char gKaoguraNameOpe2ZebDin1[];
extern const char gKaoguraNameOpe2ReuAsh[];
extern const char gKaoguraNameOpe2ZebAsh[];
extern const char gKaoguraNameOpe2Din1Ash[];
extern const char gKaoguraNameDinah2Ope[];
extern const char gKaoguraNameDinah2Dead2[];
extern const char gKaoguraNameDinah2Dead1[];
extern const char gKaoguraNameDinah2Cmb2[];
extern const char gKaoguraNameDinah2Cmb1[];
extern const char gKaoguraNameDinah1Ope[];
extern const char gKaoguraNameDinah1Dead2[];
extern const char gKaoguraNameDinah1Dead1[];
extern const char gKaoguraNameDinah1Cmb2[];
extern const char gKaoguraNameDinah1Cmb1[];
extern const char gKaoguraNameZebulunOpe[];
extern const char gKaoguraNameZebulunDead2[];
extern const char gKaoguraNameZebulunDead1[];
extern const char gKaoguraNameZebulunCmb2[];
extern const char gKaoguraNameZebulunCmb1[];
extern const char gKaoguraNameReubenOpe[];
extern const char gKaoguraNameReubenDead2[];
extern const char gKaoguraNameReubenDead1[];
extern const char gKaoguraNameReubenCmb2[];
extern const char gKaoguraNameReubenCmb1[];
extern const char gKaoguraNameAsherOpe[];
extern const char gKaoguraNameAsherDead2[];
extern const char gKaoguraNameAsherDead1[];
extern const char gKaoguraNameAsherCmb2[];
extern const char gKaoguraNameAsherCmb1[];

const RoboNameEntry gRoboKaoguraEntryTable[22] = {
    { gKaoguraNameDummy, 84.0f },
    { gKaoguraNameAsher, 80.0f },
    { gKaoguraNameAsherDead, 80.0f },
    { gKaoguraNameReuben, 84.0f },
    { gKaoguraNameReubenDead, 84.0f },
    { gKaoguraNameZebulun, 80.0f },
    { gKaoguraNameZebulunDead, 80.0f },
    { gKaoguraNameDinah, 81.0f },
    { gKaoguraNameDinahDead, 84.0f },
    { gKaoguraNameDinahR, 81.0f },
    { gKaoguraNameDinahRDead, 84.0f },
    { gKaoguraNameDinahB, 81.0f },
    { gKaoguraNameDinahBDead, 84.0f },
    { gKaoguraNameDinahF, 81.0f },
    { gKaoguraNameDinahFDead, 84.0f },
    { gKaoguraNameEve00, 80.0f },
    { gKaoguraNameEve01, 80.0f },
    { gKaoguraNameEve02, 80.0f },
    { gKaoguraNameEve03, 80.0f },
    { gKaoguraNameEve04, 80.0f },
    { gKaoguraNameEve05, 80.0f },
    { gKaoguraNameEve06, 80.0f }
};

const char gKaoguraNameEve06[8] = "eve06";

const char gKaoguraNameEve05[8] = "eve05";

const char gKaoguraNameEve04[8] = "eve04";

const char gKaoguraNameEve03[8] = "eve03";

const char gKaoguraNameEve02[8] = "eve02";

const char gKaoguraNameEve01[8] = "eve01";

const char gKaoguraNameEve00[8] = "eve00";

const char gKaoguraNameDinahFDead[16] = "dinah_f_dead";

const char gKaoguraNameDinahF[8] = "dinah_f";

const char gKaoguraNameDinahBDead[16] = "dinah_b_dead";

const char gKaoguraNameDinahB[8] = "dinah_b";

const char gKaoguraNameDinahRDead[16] = "dinah_r_dead";

const char gKaoguraNameDinahR[8] = "dinah_r";

const char gKaoguraNameDinahDead[16] = "dinah_dead";

const char gKaoguraNameDinah[8] = "dinah";

const char gKaoguraNameZebulunDead[16] = "zebulun_dead";

const char gKaoguraNameZebulun[8] = "zebulun";

const char gKaoguraNameReubenDead[16] = "reuben_dead";

const char gKaoguraNameReuben[8] = "reuben";

const char gKaoguraNameAsherDead[16] = "asher_dead";

const char gKaoguraNameAsher[8] = "asher";

const char gKaoguraNameDummy[8] = "dummy";

const char *const gRoboKaoguraNamePtrTable[36] = {
    gKaoguraNameDummy,
    gKaoguraNameAsherCmb1,
    gKaoguraNameAsherCmb2,
    gKaoguraNameAsherDead1,
    gKaoguraNameAsherDead2,
    gKaoguraNameAsherOpe,
    gKaoguraNameReubenCmb1,
    gKaoguraNameReubenCmb2,
    gKaoguraNameReubenDead1,
    gKaoguraNameReubenDead2,
    gKaoguraNameReubenOpe,
    gKaoguraNameZebulunCmb1,
    gKaoguraNameZebulunCmb2,
    gKaoguraNameZebulunDead1,
    gKaoguraNameZebulunDead2,
    gKaoguraNameZebulunOpe,
    gKaoguraNameDinah1Cmb1,
    gKaoguraNameDinah1Cmb2,
    gKaoguraNameDinah1Dead1,
    gKaoguraNameDinah1Dead2,
    gKaoguraNameDinah1Ope,
    gKaoguraNameDinah2Cmb1,
    gKaoguraNameDinah2Cmb2,
    gKaoguraNameDinah2Dead1,
    gKaoguraNameDinah2Dead2,
    gKaoguraNameDinah2Ope,
    gKaoguraNameOpe2Din1Ash,
    gKaoguraNameOpe2ZebAsh,
    gKaoguraNameOpe2ReuAsh,
    gKaoguraNameOpe2ZebDin1,
    gKaoguraNameOpe2ReuDin1,
    gKaoguraNameOpe2ReuZeb,
    gKaoguraNameOpe2Din2Ash,
    gKaoguraNameOpe2Din2Zeb,
    gKaoguraNameOpe2Din2Reu,
    0
};

const char gKaoguraNameOpe2Din2Reu[16] = "ope2_din2_reu";

const char gKaoguraNameOpe2Din2Zeb[16] = "ope2_din2_zeb";

const char gKaoguraNameOpe2Din2Ash[16] = "ope2_din2_ash";

const char gKaoguraNameOpe2ReuZeb[16] = "ope2_reu_zeb";

const char gKaoguraNameOpe2ReuDin1[16] = "ope2_reu_din1";

const char gKaoguraNameOpe2ZebDin1[16] = "ope2_zeb_din1";

const char gKaoguraNameOpe2ReuAsh[16] = "ope2_reu_ash";

const char gKaoguraNameOpe2ZebAsh[16] = "ope2_zeb_ash";

const char gKaoguraNameOpe2Din1Ash[16] = "ope2_din1_ash";

const char gKaoguraNameDinah2Ope[16] = "dinah2_ope";

const char gKaoguraNameDinah2Dead2[16] = "dinah2_dead2";

const char gKaoguraNameDinah2Dead1[16] = "dinah2_dead1";

const char gKaoguraNameDinah2Cmb2[16] = "dinah2_cmb2";

const char gKaoguraNameDinah2Cmb1[16] = "dinah2_cmb1";

const char gKaoguraNameDinah1Ope[16] = "dinah1_ope";

const char gKaoguraNameDinah1Dead2[16] = "dinah1_dead2";

const char gKaoguraNameDinah1Dead1[16] = "dinah1_dead1";

const char gKaoguraNameDinah1Cmb2[16] = "dinah1_cmb2";

const char gKaoguraNameDinah1Cmb1[16] = "dinah1_cmb1";

const char gKaoguraNameZebulunOpe[16] = "zebulun_ope";

const char gKaoguraNameZebulunDead2[16] = "zebulun_dead2";

const char gKaoguraNameZebulunDead1[16] = "zebulun_dead1";

const char gKaoguraNameZebulunCmb2[16] = "zebulun_cmb2";

const char gKaoguraNameZebulunCmb1[16] = "zebulun_cmb1";

const char gKaoguraNameReubenOpe[16] = "reuben_ope";

const char gKaoguraNameReubenDead2[16] = "reuben_dead2";

const char gKaoguraNameReubenDead1[16] = "reuben_dead1";

const char gKaoguraNameReubenCmb2[16] = "reuben_cmb2";

const char gKaoguraNameReubenCmb1[16] = "reuben_cmb1";

const char gKaoguraNameAsherOpe[16] = "asher_ope";

const char gKaoguraNameAsherDead2[16] = "asher_dead2";

const char gKaoguraNameAsherDead1[16] = "asher_dead1";

const char gKaoguraNameAsherCmb2[16] = "asher_cmb2";

const char gKaoguraNameAsherCmb1[16] = "asher_cmb1";

const RoboScriptSlot gRoboScriptSlotTable[16] = {
    { 0, 0, 1, 1 },
    { 0, 0, 1, 2 },
    { 0, 0, 2, 3 },
    { 0, 0, 2, 4 },
    { 0, 0, 5, 11 },
    { 0, 0, 5, 12 },
    { 0, 0, 6, 13 },
    { 0, 0, 6, 14 },
    { 0, 0, 7, 16 },
    { 0, 0, 7, 17 },
    { 0, 0, 8, 18 },
    { 0, 0, 8, 19 },
    { 0, 0, 3, 6 },
    { 0, 0, 3, 7 },
    { 0, 0, 4, 8 },
    { 0, 0, 4, 9 }
};

const s32 gRoboKaoguraIndexMap[4][4] = {
    { 13, 0, 1, 5 },
    { 15, 1, 7, 20 },
    { 14, 2, 5, 15 },
    { 16, 3, 3, 10 }
};

const s32 gRoboKaoguraPairCodes[4][4] = {
    { 0, 26, 27, 28 },
    { 26, 0, 29, 30 },
    { 27, 29, 0, 31 },
    { 28, 30, 31, 0 }
};

const s32 gRoboKaoguraSecondArgTable[2][4] = {
    { 7, 9, 11, 9 },
    { 8, 10, 12, 10 }
};

const char gRoboKaoguraSecondArgAssertMessage[32] = "(0 <= nMode) && (nMode < 4)";

const char gRoboKaoguraSourceFile[24] = "robo_kaogura.euc.c";

const s32 gRoboKaoguraThirdArgTable[8][2] = {
    { 16, 21 },
    { 17, 22 },
    { 18, 23 },
    { 19, 24 },
    { 20, 25 },
    { 26, 32 },
    { 29, 33 },
    { 30, 34 }
};

const char gRoboKaoguraThirdArgAssertMessage[32] = "(0 <= nMode) && (nMode < 2)";

INCLUDE_ASM("asm/nonmatchings/ov02/robo_kaogura", func_00AB6298);
INCLUDE_ASM("asm/nonmatchings/ov02/robo_kaogura", func_00AB62E8);
INCLUDE_ASM("asm/nonmatchings/ov02/robo_kaogura", func_00AB63A0);
INCLUDE_ASM("asm/nonmatchings/ov02/robo_kaogura", func_00AB6460);
INCLUDE_ASM("asm/nonmatchings/ov02/robo_kaogura", func_00AB64E8);
INCLUDE_ASM("asm/nonmatchings/ov02/robo_kaogura", func_00AB65A8);
INCLUDE_ASM("asm/nonmatchings/ov02/robo_kaogura", func_00AB66B0);
INCLUDE_ASM("asm/nonmatchings/ov02/robo_kaogura", func_00AB66E0);

/* The size of the script buffer that roboScriptBufferClear zeroes. */
#define ROBO_SCRIPT_BUFFER_BYTES 0x44

s32 func_00AB62E8();
s32 func_00AB66B0(s32);

/* Applies the second script argument: resolves it with func_00AB62E8 and passes it to func_00AB66B0. */
void roboScriptApplySecond(void) {
    s32 resolvedSecondArg;

    resolvedSecondArg = func_00AB62E8();
    func_00AB66B0(resolvedSecondArg);
}

s32 func_00AB63A0();
s32 func_00AB66E0(s32);

/* Applies the third script argument: resolves it with func_00AB63A0 and passes it to func_00AB66E0. */
void roboScriptApplyThird(void) {
    s32 resolvedThirdArg;

    resolvedThirdArg = func_00AB63A0();
    func_00AB66E0(resolvedThirdArg);
}

s32 memset();

/* Zeroes the script buffer. */
void roboScriptBufferClear(void *scriptBuffer) {
    memset(scriptBuffer, 0, ROBO_SCRIPT_BUFFER_BYTES);
}
