/* header_harvest: hand-maintained (owner header of main/tu183; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_TU183_H
#define INCLUDE_MAIN_TU183_H

/* Types and functions owned by main/tu183: SaveLoadMenu, the 0x10E0-byte menu block at gSaveLoadMenuStorage, and
   SaveLoadPage, its 0xB0-byte page record. */

#include "shared.h"
#include "main/battle_stats.h"
#include "main/tu160.h"
#include "main/tu163.h"
#include "main/tu166.h"
#include "main/tu173.h"
#include "main/tu176.h"
#include "main/tu185.h"

/* Number of pages (SaveLoadMenu.pages, SaveLoadMenu.pageDraw). */
#define SAVE_LOAD_PAGE_COUNT 11

/* Page numbers (SaveLoadMenu.currentPage). Main list entry n opens page n + 1. Only the pages whose role the code
   shows have a name; 5, 7 and 8 are still numbers. */
#define SAVE_LOAD_PAGE_MAIN 0           /* +0x0F0: the main list */
#define SAVE_LOAD_PAGE_ITEM 1           /* +0x1A0: category 0 items (itemCharacterUse, inventoryCountAdd) */
#define SAVE_LOAD_PAGE_ETHER 2          /* +0x250: a caster's ethers and their target (etherHealUse) */
#define SAVE_LOAD_PAGE_SKILL_BOARD 3    /* +0x300: cameraActorAttach, skillBoardRow* */
#define SAVE_LOAD_PAGE_EQUIP 4          /* +0x3B0: equipMenuTableFill, equipSlotGet, savedStats */
#define SAVE_LOAD_PAGE_ROSTER_ORDER 6   /* +0x510: battleRosterEntrySwap, battleRosterCursorSet */
#define SAVE_LOAD_PAGE_VOICE 9          /* +0x720: vibration and stream-mode settings (seVoiceDrawAlpha draws it) */
#define SAVE_LOAD_PAGE_PROMPT 10        /* +0x7D0: no page functions; opening it starts the Yes/No prompt */

/* SaveLoadMenu.voiceControlBits. */
#define SAVE_LOAD_CONTROL_ROSTER_KEYS 0x1       /* pad 0x4/0x8 move the cursor of rosterTable[swapTargets] */
#define SAVE_LOAD_CONTROL_MAIN_KEYS 0x2         /* pad 0x1/0x2 step the main list and switch the page */
#define SAVE_LOAD_CONTROL_NO_EXIT 0x4           /* pad 0x10 does not close the menu */
#define SAVE_LOAD_CONTROL_ROSTER_MARKS 0x8      /* set by the item pages, cleared by page 6: roster bars draw with flags 3 */
#define SAVE_LOAD_CONTROL_ROSTER_MOVED 0x10     /* cleared every frame, set when the roster cursor moved */
#define SAVE_LOAD_CONTROL_ROSTER_LOCKED 0x20    /* sceneLockRosterEntries: roster ids 8..12 are skipped */
#define SAVE_LOAD_CONTROL_PROMPT_OPEN 0x40      /* set while page 10 is current, cleared by every other page */
#define SAVE_LOAD_CONTROL_AUTOPLAY 0x100        /* startOptions bit 0x2: autoplayTick runs */
#define SAVE_LOAD_CONTROL_SYNOPSIS 0x200        /* PAD_L2 / PAD_R2 on the main list opens synopsisViewer */
#define SAVE_LOAD_CONTROL_ROSTER_ORDER_RETURN 0x400 /* page 6: cancel on the roster returns to step 1, not page 0 */
/* Bit 0x80 is read and written too; its role is not settled. */

/* One page of the menu, 0xB0 bytes: a short list and a long (detail) list, each with the fade level and the mode
   byte its drawing uses, the frame sheet of the detail list, the step of the page's own state machine and the two
   alpha values of the page. */
typedef struct SaveLoadPage {
    PagedTable table;               /* +0x00: the list of the page */
    SteppedValue tableFade;         /* +0x3C: alpha of table, level / 0x80 of the page alpha */
    u8 tableMode;                   /* +0x40: 0 = table is not animated; 1, 2 pick the form the draw callback draws */
    PagedTable detailTable;         /* +0x44: the second, long list (equipMenuTableFill fills the equip page's) */
    SteppedValue detailFade;        /* +0x80: alpha of detailTable and sheet */
    u8 detailMode;                  /* +0x84: 0 = detailTable is not animated or drawn; 1, 2, 3 pick the drawn form */
    TiFrameSheet sheet;             /* +0x88: frame sheet of detailTable */
    u32 step : 4;                   /* +0xA8 bits 0..3: step of the page, the argument of its enter function */
    u32 previousStep : 4;           /* +0xA8 bits 4..7: the step before it */
    u32 selectedEntry : 4;          /* +0xA8 bits 8..11: pages 4 and 5; page 5 sets it to its saved table cursor */
    u32 roster : 1;                 /* +0xA8 bit 12: the roster the page works on (0 or 1, index of rosterTable) */
    u32 choice : 3;                 /* +0xA8 bits 13..15: pages 3, 4 and 5; page 4 shows message 0x383 + choice */
    s16 drawAlpha;                  /* +0xAA: 0..0x80, raised while the page is current; the draw callback gets it */
    SteppedValue alpha;             /* +0xAC: the table is drawn at (0x80 - alpha.level) / 0x80 of the page alpha */
} SaveLoadPage;

/* Draw callback of a page: rawAlpha is the page's drawAlpha (the callbacks mask it with 0xFF). */
typedef void (*SaveLoadPageDraw)(s32 rawAlpha);
/* Update callback of the current page: status is what pagedTableUpdate stored for the active table (entry + 1 when
   one was chosen, negative on cancel, 0 otherwise) and statusBits is its return value. Every page's update has
   both parameters, also the two that read neither (seVoiceRestart, seVoiceRefreshState). */
typedef void (*SaveLoadPageUpdate)(s32 status, s32 statusBits);
/* Draws the message window shown over the pages (one of the sceneShowMsgPair* functions). */
typedef void (*SaveLoadMessageDraw)(void);

/* The menu block at gSaveLoadMenuStorage: 0x10E0 bytes, allocated and cleared by seEngineAllocate. */
typedef struct SaveLoadMenu {
    PagedTable *activeRecord;                   /* 0x0000: the table that takes the pad (sceneSetActiveRecord) */
    BattleStats savedStats;                     /* 0x0004: stats of the character before the previewed change */
    u16 openingTick;                            /* 0x00EC: frames since the menu opened, stops at 0xFF */
    u8 currentPage;                             /* 0x00EE: index of pages and pageDraw */
    u8 previousPage;                            /* 0x00EF: the page that was current before */
    SaveLoadPage pages[SAVE_LOAD_PAGE_COUNT];   /* 0x00F0 */
    PagedTable rosterTable[2];                  /* 0x0880: the entries of roster 0 and roster 1 */
    PagedTable rosterPickTable[2];              /* 0x08F8: second cursor on the same entries (the one picked first) */
    PagedTable inventoryTable;                  /* 0x0970: keys (category << 8) | item */
    SteppedValue inventoryFade;                 /* 0x09AC: alpha of inventoryTable and inventorySheet */
    TiFrameSheet inventorySheet;                /* 0x09B0: frame sheet of inventoryTable */
    s16 inventoryBuiltKind;                     /* 0x09D0: list kind + 1 of the last build of inventoryTable */
    s16 applicableEntryCount;                   /* 0x09D2: roster entries the current item applies to */
    SaveLoadPageDraw pageDraw[SAVE_LOAD_PAGE_COUNT]; /* 0x09D4: by page; null for page 10 */
    SaveLoadPageUpdate pageUpdate;              /* 0x0A00: update of the current page, called every frame */
    SaveLoadMessageDraw messageDraw;            /* 0x0A04: null when no message window is shown */
    u8 requestedMode;                           /* 0x0A08: startOptions bit 0x1: the roster the menu opened on */
    u8 swapTargets;                             /* 0x0A09: the roster shown (index of rosterTable) */
    SteppedValue primaryStep;                   /* 0x0A0A: alpha of the roster 0 bar */
    SteppedValue secondaryStep;                 /* 0x0A0E: alpha of the roster 1 bar */
    SteppedValue colorScaleStep;                /* 0x0A12: xglFontSetColorScale level of the roster bars */
    u8 unmodeled_A16[0xA20 - 0xA16];
    DecodeBlock voiceStartBlock;                /* 0x0A20: the block of shardFieldInit / shardFieldUpdate */
    CameraActor cameraActor;                    /* 0x0D60: skill-board camera; its character (0x0DA0) is the roster
                                                   id sceneRosterCursorSkipReserved stores */
    McGauge prompt;                             /* 0x0DC0: Yes/No prompt (choicePromptInit / Update / Draw) */
    u8 collectedIds[0xFCC - 0xDCC];             /* 0x0DCC: id list of inventoryHeldItemsCollect,
                                                   characterSlotValuesCollect and equipMenuTableFill */
    char sheetText[0x10CC - 0xFCC];             /* 0x0FCC: the text movieStartPlayback formats and shows as the sheet */
    u16 autoplayTick;                           /* 0x10CC: frames of the SAVE_LOAD_CONTROL_AUTOPLAY run */
    u16 voiceControlBits;                       /* 0x10CE: SAVE_LOAD_CONTROL_* */
    u8 itemPageOpened;                          /* 0x10D0: set on the first entry of the item list from step 1 */
    u8 etherCursor;                             /* 0x10D1: cursor the ether list returns to */
    u8 equipCursor[2];                          /* 0x10D2: by roster, cursor pages[4].table returns to */
    u8 page5Cursor[2];                          /* 0x10D4: by roster, cursor pages[5].table returns to */
    u8 pendingMode;                             /* 0x10D6: cleared by every page's enter function */
    u8 activeMode;                              /* 0x10D7: the roster bit the current page keeps (sceneCommitMode) */
    u8 gatedMainEntry;                          /* 0x10D8: main list entry kept disabled until recordIsLoaded */
    u8 equipPairOpen;                           /* 0x10D9: equipPairSlotOpen result stored by statusReadSync */
    u8 startPending;                            /* 0x10DA: nonzero ends the frame loop (1 closed, 2 aborted) */
    u8 unmodeled_10DB[0x10E0 - 0x10DB];
} SaveLoadMenu;

extern SaveLoadMenu *gSaveLoadMenuStorage;
/* Bits 0x1 and 0x2 are read after the menu closed; seStartEngine clears it. */
extern s8 gSeStartInProgress;

/* 0x00226100 */ s32 seEngineAllocate(s32 startOptions);
/* builds every table, sets the callbacks and opens page 0: saveLoadMenuInit */
/* 0x00226190 */ void func_00226190(s32 startOptions);
/* stores the three cursors in gSaveGameHeader and frees the block: saveLoadMenuFree */
/* 0x00226958 */ void func_00226958(void);
/* CompletionCallback: draws the frame (pages, roster bars, prompt, help): saveLoadMenuDraw */
/* 0x002269F8 */ void func_002269F8(void);
/* makes page current and enters it: saveLoadMenuSetPage */
/* 0x00226F18 */ void func_00226F18(s32 page);
/* leaves the current page for page (main list stepped): saveLoadMenuSwitchPage */
/* 0x00227450 */ void func_00227450(s32 page);
/* SaveLoadPageUpdate of page 0: mainPageUpdate */
/* 0x002277E0 */ void func_002277E0(s32 status, s32 statusBits);
/* SaveLoadPageDraw of page 0: mainPageDraw */
/* 0x00227A38 */ void func_00227A38(s32 rawAlpha);
/* equipMenuTableFill for the selected roster entry and slot: equipPageFillDetail */
/* 0x00227B60 */ void func_00227B60(void);
/* 0x00227BD8 */ void movieStartPlayback(char *sheetText, s32 audioTrack);
/* fills table with (category << 8) | item keys: inventoryTableBuild */
/* 0x00227C40 */ void func_00227C40(PagedTable *table, s32 recentOnly, s32 roster);
/* marks the roster entries the table's current item applies to; null clears the marks: rosterEntriesMarkApplicable */
/* 0x00227E60 */ void func_00227E60(PagedTable *table);
/* 1 when any entry of either roster can equip the item: rosterAnyCanEquip */
/* 0x00228058 */ s32 func_00228058(s32 category, s32 itemId);
/* opens the equip page on the item (category << 8) | item: equipPageSelectItem */
/* 0x00228110 */ void func_00228110(u32 itemKey);
/* 0x00228248 */ void statusReadSync(u8 *statusOut, s32 statusIndex);
/* enabled && (gPadDataPressed[0] & 0x1F): padDirectionPressedIf. Parameter is s32, not u8: the asm never masks
   it on entry, which a u8 parameter would. */
/* 0x002282A0 */ s32 func_002282A0(s32 enabled);
/* SaveLoadPageUpdate of page 4: equipPageUpdate */
/* 0x002282C8 */ void func_002282C8(s32 status, s32 statusBits);
/* enters step 1..12 of page 4: equipPageSetStep */
/* 0x00228E18 */ void func_00228E18(s32 step);
/* draws an equip page: equipPageDrawPanel */
/* 0x00229828 */ void func_00229828(u8 rawAlpha, SaveLoadPage *page, PagedTable *rosterTable,
                                    BattleStats *savedStats);
/* SaveLoadPageDraw of page 4: equipPageDraw */
/* 0x0022A490 */ void func_0022A490(s32 rawAlpha);
/* 1 when page 5's selection can be confirmed (list kind of selectedEntry, choice 0): page5CanConfirm */
/* 0x0022A810 */ s32 func_0022A810(void);
/* 1 when one record 1..0x3C holds the pair (kind, id) for character 1..12: page5EntryFind */
/* 0x0022A888 */ s32 func_0022A888(s32 character, s32 kind, s32 id);
/* fills pages[5].detailTable for a D_003E6E80 kind: page5ListBuild */
/* 0x0022A928 */ void func_0022A928(s32 listKind);
/* SaveLoadPageUpdate of page 5: page5Update */
/* 0x0022AE58 */ void func_0022AE58(s32 status, s32 statusBits);
/* enters a step of page 5: page5SetStep */
/* 0x0022B3A0 */ void func_0022B3A0(s32 step);
/* SaveLoadPageDraw of page 5: page5Draw */
/* 0x0022B768 */ void func_0022B768(s32 rawAlpha);
/* SaveLoadPageUpdate of page 6: rosterOrderPageUpdate */
/* 0x0022C130 */ void func_0022C130(s32 status, s32 statusBits);
/* enters a step of page 6: rosterOrderPageSetStep */
/* 0x0022C438 */ void func_0022C438(s32 step);
/* SaveLoadPageDraw of page 6: rosterOrderPageDraw */
/* 0x0022C878 */ void func_0022C878(s32 rawAlpha);
/* fills pages[1].detailTable from collectedIds: page1ListBuild */
/* 0x0022C938 */ void func_0022C938(void);
/* SaveLoadPageUpdate of page 1: page1Update */
/* 0x0022CBC0 */ void func_0022CBC0(s32 status, s32 statusBits);
/* enters a step of page 1: page1SetStep */
/* 0x0022D1C8 */ void func_0022D1C8(s32 step);
/* SaveLoadPageDraw of page 1: page1Draw */
/* 0x0022D540 */ void func_0022D540(s32 rawAlpha);
/* fills pages[2].table from characterSlotValuesCollect: page2ListBuild */
/* 0x0022D970 */ void func_0022D970(void);
/* SaveLoadPageUpdate of page 2: page2Update */
/* 0x0022DAF8 */ void func_0022DAF8(s32 status, s32 statusBits);
/* enters a step of page 2: page2SetStep */
/* 0x0022DF20 */ void func_0022DF20(s32 step);
/* SaveLoadPageDraw of page 2: page2Draw */
/* 0x0022E320 */ void func_0022E320(s32 rawAlpha);
/* fills pages[3].detailTable for cameraActor's page and row: skillBoardPageListFill */
/* 0x0022E5D8 */ void func_0022E5D8(void);
/* SaveLoadPageUpdate of page 3: skillBoardPageUpdate */
/* 0x0022E740 */ void func_0022E740(s32 status, s32 statusBits);
/* enters a step of page 3: skillBoardPageSetStep */
/* 0x0022EF20 */ void func_0022EF20(s32 step);
/* SaveLoadPageDraw of page 3: skillBoardPageDraw */
/* 0x0022F498 */ void func_0022F498(s32 rawAlpha);
/* SaveLoadPageUpdate of page 9 (vibration, stream mode): voicePageUpdate */
/* 0x0022F910 */ void func_0022F910(s32 status, s32 statusBits);
/* 0x0022FBF8 */ void seVoiceDrawAlpha(s32 rawAlpha);
/* 0x0022FC60 */ void seVoiceRestart(s32 status, s32 statusBits);
/* 0x0022FCF0 */ void seFontApplyAlpha(s32 rawAlpha);
/* 0x0022FD18 */ void seVoiceRefreshState(s32 status, s32 statusBits);
/* 0x0022FDC0 */ void seFontApplyFullAlpha(s32 rawAlpha);
/* one frame of input, page update and fades: saveLoadMenuUpdate */
/* 0x0022FE10 */ void func_0022FE10(void);
/* VM entry: pool, seStartEngine, gSeStartInProgress follow-up: saveLoadMenuRun */
/* 0x00230218 */ s32 func_00230218(s32 startOptions);
/* 0x002302B0 */ s32 seStartEngine(s32 requested);
/* frame loop until startPending; returns 0: saveLoadMenuLoop */
/* 0x00230348 */ s32 func_00230348(s32 startOptions);

#endif /* INCLUDE_MAIN_TU183_H */
