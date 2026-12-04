/*
 * VS.EXE's memory card screens: the card state they keep at the head of
 * the menu scratchpad block (versus/menu/menu.h) and the two players' card file
 * headers and save records, which are ST.EXE's (CardHeader, game/save/card.h;
 * StSaveData, game/save/save.h). Only proven fields are spelled.
 */
#ifndef VS_CARD_H
#define VS_CARD_H

#include <kf/lib/types.h>
#include <kf/lib/offsetof.h>
#include <sys/types.h>
#include <game/player/equip_slots.h>
#include <game/save/card.h>
#include <game/save/save.h>

/* One save file listed on a card: its name and three header values. */
typedef struct {
    char name[21];       /* 0x00: the directory entry's name */
    u8 area;             /* 0x15: header byte 0x3d */
    u16 sp_total;        /* 0x16: header halfword 0x3e */
    u16 items_found;     /* 0x18: header halfword 0x40 */
    u8 unk1A[2];
} VsCardFileEntry;

/* One card slot: up to 7 listed save files and the scan results. */
typedef struct {
    VsCardFileEntry files[7]; /* 0x00 */
    u16 status;          /* 0xc4: 0 ready, 1 new card, 2 error, 3, 4 no file, 5 full */
    s16 count;           /* 0xc6: save files found */
    s16 has_room;        /* 0xc8: set while the card has room */
} VsCardDirectory;

/* The card screens' state at the head of the menu scratchpad block. */
typedef struct {
    u8 unk0[4];
    long sw_events[4];   /* 0x04: SwCARD IOE, ERROR, TIMOUT, NEW */
    long hw_events[4];   /* 0x14: HwCARD IOE, ERROR, TIMOUT, NEW */
    VsCardDirectory ports[2]; /* 0x24 */
} VsCardState;

/* Layout checks: the offsets and strides the code proves. */
KF_LAYOUT(VsCardDirectorySize, sizeof(VsCardDirectory) == 0xca);
KF_RETAIL_LAYOUT(VsCardStateSize, sizeof(VsCardState) == 0x1b8);

/* The two players' card file names (0x801a0a30, bss). */
extern char save_file_names[2][40];
extern StSaveData saves[2];

/* The file list rows the two players' saves were loaded from
 * (card_screen_run; bss). */
extern u16 save_source_rows[2];

/* The card file headers of the two players' saves (0x8015ffc0, bss). */
extern CardHeader save_headers[2];

/* src/versus/save/card.c */
void card_check_player_save(int port);
int card_screen_run(int mode, int port);
int card_check_saves_changed(void);
int match_award_requested_item(int won, int again);
s16 card_ask_yes_no(int first);
int card_choose_port(int first);
int card_choose_file(int first);
int card_load_game(StSaveData *save);
int card_save_game(StSaveData *save);
void card_format(int port);
int card_overwrite_player_save(StSaveData *save);

#endif
