/* f_menu run (SLPM_654.95 0x0012AFC0-0x0012B1AC): MapSignRequest, Menu_chatcnfg_i, Menu_chatcnfg_mv. Whole file in menu_nm.c. */
#include "menu.h"
#include "em.h"
#include "pl.h"

extern u8 Psw[];
extern u8 enemy_icon_tbl[];
extern f32 map_size[][2];
extern u8 room_member_id[];

void *memset(void *, int, int);
void se_req(int, int, int);
#include "version.h"
#ifndef __MWERKS__
signed char Monster_list_search(s8, int);   /* (declared before its first use) */
unsigned char Check_hold_item(int);   /* (declared before its first use) */
unsigned char Get_weapon_job2(u8, u16);   /* (declared before its first use) */
#endif
extern u8 Item_data[327][ITEM_ROW];
void Chat_log_clear(void);
void pit_prim_init(void);
u16 pit_key_repeat(u16, u16);
void SoftKeyboard_exit(void);
int Quest_time_get(int);
int Online_ck(void);
int Pl_Skill_ck(PLW *, int);
void trans_pit_0();
void trans_pit_1();
void trans_pit_2();
void trans_pit_1_lb();
void trans_pit_2_lb();
void func_5B3D70();
void func_609750();
int Item_ok_chk(PLW *);
void ListSelect(u8 *, int, int);
void Menu_select_mv(u8 *, int, int);
void Pl_item_erase(PLW *, u8);
void func_5B3E60();
int func_5D8370(s8);
int Item_preparation_one_ck(s16);
void *Item_preparation_adrs(s16, s16, PLW *);
int Item_preparation_list_chk_0(void *);
int ItemPickingDeclaration(int, s16 *);
int Game_clear_ck(int);
void Quest_retire_set(void);
int func_5BD520(void);
void PageSelect(u8 *, int, int);
extern u8 quest_w[];
void font_print_uf(char *, int);
u8 *func_5B4D30(u8);
extern u8 User_data[];
int Item_preparation_list_search(s8 *, s8, u16 *, u16 *);
#ifdef __MWERKS__
int Monster_list_search(s8, int);
#else
signed char Monster_list_search(s8, int);   /* the real return type (tools/check_kr_returns.py) */
#endif
#ifdef __MWERKS__
int Get_weapon_job2(u8, u16);
#else
unsigned char Get_weapon_job2(u8, u16);   /* the real return type (tools/check_kr_returns.py) */
#endif
void vib_set(int, int);
int Reibun_Edit_Core(u8);
int Reibun_Edit_Start(u8);
u8 Reibun_select_mv(u8);
extern u16 item_pick_declaration_code;
extern s16 item_pick_declaration_timer;
int Pl_master_ck(void);
#ifdef __MWERKS__
int Check_hold_item(int);
#else
unsigned char Check_hold_item(int);   /* the real return type (tools/check_kr_returns.py) */
#endif
void Pl_item_get_se(PLW *, int);
int Pl_item_stack(PLW *, int, int);
u8 set01_set(int, int, s16);
int item_stock_mv();
int Info_stack_ck(void);
void ItemCopy_Pl2Ud(PLW *);
void net_send_sys(int, u8);
f32 flSqrt(f32);
void menu_data_mix_sub(int);
void menu_data_monster_sub(int);
int menu_chcnfg_sendpl(int sw);
int menu_chcnfg_reibun(int sw);

#if !defined(G_PART) || G_PART == 1
void MapSignRequest(int no) {
    (&lpPit->x34)[no] = 0;
}
#endif

#if !defined(G_PART) || G_PART == 2
int Menu_chatcnfg_i(void) {
    if (Online_ck() == 0) {
        return -1;
    }
#ifdef VERSION_MHG
    lpPit->x7F = 0;     /* G: the page byte moved to 0x7F, the cursor starts at 0 */
    lpPit->x7E = 0;
    PitMenu.x10 = 1;
    PitMenu.x11 = 3;
    PitMenu.x12 = 0;
    PitMenu.x1B = 0;
#else
    lpPit->x7D = 0;
    lpPit->x7E = 0;
    PitMenu.x10 = 1;
    PitMenu.x11 = 3;
    PitMenu.x12 = lpPit->x7D;
    PitMenu.x1B = 0;
#endif
    return 0;
}
#endif

int menu_chcnfg_sendpl(int sw);
int menu_chcnfg_reibun(int sw);

/* 0x12B060: chat settings: row 0 toggles between the two pages, row 1 runs the page; returns the pad bits left. */
#if !defined(G_PART)
u16 Menu_chatcnfg_mv(int sw) {
    u16 r;
    u16 t;

    switch (lpPit->x7E) {
    case 0:
        t = sw;
        if (t & 0x3000) {
            lpPit->x7D = (lpPit->x7D + 1) & 1;
            se_req(7, 0x16, 0);
        }
        r = sw;
        PitMenu.x12 = lpPit->x7D;
        if (t & 0x20) {
            lpPit->x7E++;
            lpPit->x7F = 0;
            lpPit->x80 = -1;
            se_req(7, 0x13, 0);
        }
        break;
    case 1:
        switch (lpPit->x7D) {
        case 0:
            r = menu_chcnfg_sendpl(sw);
            break;
        case 1:
            r = menu_chcnfg_reibun(sw);
            break;
        }
        if (r & 0x40) {
            lpPit->x7E = 0;
            r &= 0xFFBF;
            se_req(7, 0x14, 0);
        }
        break;
    }
    return r;
}
#endif
