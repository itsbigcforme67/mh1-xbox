/* SLPM_654.95 0x00274E10-0x00274EBC: load_pit .. load_pit. See pit_nm.c. */
#include "g_alias.h"
#include "types.h"
#include "game.h"
#include "pl.h"

#include "version.h"
#ifndef __MWERKS__
short Pl_item_num_ck();   /* (declared before its first use) */
short act_ck();   /* (declared before its first use) */
#endif
extern u8 Item_data[327][ITEM_ROW];
extern u8 PIT_TEX[];
extern u8 PitMenu[];

int load_texlist();
#ifdef MHG_PS2
void func_0010EF50();
#endif
int mkTexture();
int mkmapTexture();
int se_req();
#ifdef __MWERKS__
int act_ck();
#else
short act_ck();   /* the real return type (tools/check_kr_returns.py) */
#endif
#ifdef __MWERKS__
int Pl_item_num_ck();
#else
short Pl_item_num_ck();   /* the real return type (tools/check_kr_returns.py) */
#endif
int pl_flag_ck();
s16 Pl_trap_use_ck();
int Nikuyaki_ck();
int Niku_ok_ck();
int Taru_ok_ck();
int Modori_dama_ck();
int St_pick_ck();
int ListSelect();











#ifdef VERSION_MH2
void load_pit(void) {
    load_texlist(*(s32 *)(PIT_TEX + 4), 0x144, 0);
    if (game_w.x1DC == 0) {
        mkmapTexture(game_w.x2E, game_w.quest, 0x145, 0);
        mkTexture(2, 0x146, 0);
    } else {
        mkTexture(9, 0x168, 0);
        mkTexture(10, 0x169, 0);
        mkTexture(11, 0x16A, 0);
        mkTexture(12, 0x16B, 0);
        mkTexture(13, 0x16C, 0);
    }
    mkTexture(7, 0x147, 0);
}
#else
void load_pit(void) {
#ifdef MHG_PS2
    /* G (main 0x21D7D0): slots 0x13F.., the lobby gets texture 5 only, then texture 7 for both */
    func_0010EF50(*(s32 *)(PIT_TEX + 4), 0x13F, 0);
    if (game_w.x1DC == 0) {
        mkmapTexture(game_w.x2E, game_w.quest, 0x140, 0);
        mkTexture(2, 0x141, 0);
    } else {
        mkTexture(5, 0x141, 0);
    }
    mkTexture(7, 0x142, 0);
#else
    load_texlist(*(s32 *)(PIT_TEX + 4), 0x118, 0);
    if (game_w.x1DC == 0) {
        mkmapTexture(game_w.x2E, game_w.quest, 0x119, 0);
        mkTexture(2, 0x11A, 0);
    } else {
        mkTexture(7, 0x119, 0);
        mkTexture(5, 0x11A, 0);
    }
    mkTexture(8, 0x11B, 0);
    mkTexture(4, 0x11C, 0);
#endif
}
#endif
