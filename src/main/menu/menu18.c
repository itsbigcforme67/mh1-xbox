/* f_menu run (SLPM_654.95 0x00133B40-0x00133FA4): disp_retire, trans_pit_0, trans_pit_1, trans_pit_2, trans_pit_1_lb, trans_pit_2_lb. Whole file in menu_nm.c. */
#include "g_alias.h"
#ifdef MHG_PS2 /* G calls another function here (tools/check.py VERSION=mhg) */
#define func_5B4980 DispLobbyMenu
#endif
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
signed char SoftKeyboard_alive_check(void);   /* (declared before its first use) */
unsigned char Check_hold_item(int);   /* (declared before its first use) */
unsigned char Get_weapon_job2(u8, u16);   /* (declared before its first use) */
#endif
extern u8 Item_data[327][ITEM_ROW];
void PlayerStatusWindow(PLW *, u8);
void DispFrameMessage(void *, int);
void flfntLocate(int, int);
void font_print_sp(void *);
extern u8 frame_retire[];
#ifdef MHG_PS2
/* G keeps these in .data (not the small-data area) */
extern int retire_str[];
#define RETIRE_STR (retire_str[0])
void func_0012BDD0(void *);  /* G: prints the yes/no text (main 0x12BDD0; MH1 font_print_sp) */
extern void *retire_yesno_str[];
#else
extern int retire_str;
extern void *retire_yesno_str[2];
#define RETIRE_STR retire_str
#endif
extern f32 wyvern_area_tbl[][4];
void SetFilterMode(int);
void SetTextureStage(int);
void reload_tex(int, int);
void disp_whole_map(int, f32, f32);
typedef struct PFLPS {
    s16 s[4];
    u32 a;
    u32 b;
    u32 c;
} PFLPS;
void flps0008(void *);
void SetTrnslMode(int, int);
void flSetRenderState(int, int);
void font_set_stack_no(int);
void disp_timer(void);
void disp_pl_vital(void);
void disp_slash_level(void);
void disp_pachinger(void);
void disp_cannon(void);
void disp_others_info(void);
void disp_name(void);
void Pit_disp_chat(void);
void disp_item_stock(void);
void func_5B4980(void);
void func_60CE50(void);
void Disp_NPC_message(void);
void Pit_disp_pit_effect(void);
void Pit_disp_receive_mes(void);
#ifdef __MWERKS__
int SoftKeyboard_alive_check(void);
#else
signed char SoftKeyboard_alive_check(void);   /* the real return type (tools/check_kr_returns.py) */
#endif
void DispSoftkeyboard(u8);
void func_63B470(void);
void disp_map(void);
void disp_menu(int, PIT_W *);
void Disp_menu_help(void);
void disp_item(void);
void disp_item_sub_select_ex(void);
void trans_box(void);
extern void (*disp_menu_jmp[])(int, PIT_W *);
f32 flSin(f32);
extern u16 System_timer;
void Chat_init(void);
void Chat_move(int);
void Join_pl_chk(void);
void Pit_effect_move(void);
void Receive_mess_move(void);
void add_prim2(void *, void *, int, int);
void func_5B3ED0(int);
int kb_chat_in_chk(void);
int softkey_ck(void);
extern int ot6;
extern int ot7;
int Game_clear_ck(int);
int Pit_shot_ok_chk(PLW *);
void Pl_box_select(PLW *);
int UseItemChk(PLW *, u16);
int func_63B0C0(int);
void menu_init(void);
void menu_move(int);
extern int ot5;
void Name_ID_change(void);
int Menu_chatlog_i(void);
extern int (*menu_mv_jmp[])(int);
void Chat_log_clear(void);
void pit_prim_init(void);
u16 pit_key_repeat(u16, u16);
void SoftKeyboard_exit(void);
int Quest_time_get(int);
int Online_ck();
int Pl_Skill_ck(PLW *, int);
void trans_pit_0(void);
void trans_pit_1(void);
void trans_pit_2(void);
void trans_pit_1_lb(void);
void trans_pit_2_lb(void);
#ifdef MHG_PS2
extern u8 D_002FF2B4[];
void func_00126C20(void);
#endif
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

#if !defined(G_PART) || G_PART == 3
void disp_retire(void) {
    DispFrameMessage(frame_retire, RETIRE_STR);
    flfntLocate(0x18F, 0x106);
    GV(font_print_sp, func_0012BDD0)(retire_yesno_str[lpPit->yn]);
}
#endif

#if !defined(G_PART) || G_PART == 1
void trans_pit_0(void) {
    flSetRenderState(0x60, 0);
    SetTrnslMode(4, 5);
    font_set_stack_no(0);
    if (lpPit->x83 == 0) {
        disp_timer();
        disp_pl_vital();
        disp_slash_level();
        disp_pachinger();
        disp_cannon();
        disp_others_info();
        disp_name();
        return;
    }
    disp_pachinger();
    if (lpPit->x2A == 0) {
        disp_cannon();
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
void trans_pit_1(void) {
    u8 c;

    SetTrnslMode(4, 5);
    font_set_stack_no(1);
    if (game_w.x1E7 != 0) {
        func_63B470();
    }
    if (PitMenu.open != 0) {
        if (game_w.x1E7 == 0) {
            Pit_disp_chat();
            disp_map();
        }
    } else {
        if (lpPit->x07 != 0) {
            disp_item_stock();
            return;
        }
        if (lpPit->x05 != 0) {
            c = lpPit->x40;
            switch (c) {
            case 0:
                disp_menu(0, lpPit);
                break;
            case 1:
                disp_menu_jmp[lpPit->x41](c, lpPit);
                break;
            }
            if (PitMenu.x10 != 0) {
                Disp_menu_help();
            }
        } else {
            disp_map();
            if (FLD8(*lpPit->pl, 0x8C2) == 0) {
                disp_item();
            }
        }
    }
}
#endif

#if !defined(G_PART) || G_PART == 4
void trans_pit_2(void) {
    font_set_stack_no(2);
    disp_item_sub_select_ex();
    if (PitMenu.open == 0 && lpPit->x07 == 0 && lpPit->x05 == 0) {
        trans_box();
    }
    if (PitMenu.x06 != 0) {
        Disp_NPC_message();
        PitMenu.x06 = 0;
    } else {
        Pit_disp_receive_mes();
    }
    if (PitMenu.open == 0) {
        Pit_disp_pit_effect();
    }
    if ((s8)SoftKeyboard_alive_check() != 0) {
        SetTrnslMode(4, 5);
        DispSoftkeyboard(FLD8(system_w, 0x31));
#ifdef MHG_PS2
        if (D_002FF2B4[0] != 0) {  /* G: one more soft keyboard layer (main 0x126C20, G only) */
            func_00126C20();
        }
#endif
    }
}
#endif

#if !defined(G_PART) || G_PART == 2
void trans_pit_1_lb(void) {
    flSetRenderState(0x60, 0);
    SetTrnslMode(4, 5);
    font_set_stack_no(1);
    if (PitMenu.open != 0) {
        Pit_disp_chat();
        return;
    }
    if (lpPit->x07 != 0) {
        disp_item_stock();
    } else if (GW8(0xE) != 0) {
        func_5B4980();
    }
    func_60CE50();
}
#endif

#if !defined(G_PART) || G_PART == 5
void trans_pit_2_lb(void) {
    font_set_stack_no(2);
    if (PitMenu.x06 != 0) {
        Disp_NPC_message();
        PitMenu.x06 = 0;
    } else {
        Pit_disp_receive_mes();
    }
    if (PitMenu.open == 0) {
        Pit_disp_pit_effect();
    }
    if ((s8)SoftKeyboard_alive_check() != 0) {
        SetTrnslMode(4, 5);
        DispSoftkeyboard(FLD8(system_w, 0x31));
#ifdef MHG_PS2
        if (D_002FF2B4[0] != 0) {  /* G: one more soft keyboard layer (main 0x126C20, G only) */
            func_00126C20();
        }
#endif
    }
}
#endif
