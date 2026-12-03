/* f_menu run (SLPM_654.95 0x0012A2F0-0x0012A390): menu_equip_get_equip. Whole file in menu_nm.c. */
#include "menu.h"
#include "em.h"
#include "pl.h"
#include "fl.h"

extern u8 Psw[];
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
extern int retire_str;
extern void *retire_yesno_str[2];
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
typedef struct PFLPS2 {
    s16 s[4];
    u32 col;
    s16 uv[4];
} PFLPS2;
void efct_circle(int, int, int, f32, f32);
typedef struct PFLP12 {
    s16 p[6];
    u32 col;
    s16 uv[6];
} PFLP12;
void flps000C(void *);
void flmatSetZYX33(f32, f32, f32, void *);
extern u8 enemy_icon_tbl[];
extern u32 enemy_icon_color[];
extern s16 enemy_icon_tex_u[];
void maru_disp_sub(int, f32, f32, f32);
void SetTrnslMode(int, int);
void flSetRenderState(int, u32);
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

#if !defined(G_PART)
u8 *menu_equip_get_equip(u8 no) {
    u16 idx;
    u8 *u = User_data;

    switch (no) {
    case 0:
        idx = u[0x456];
        break;
    case 1:
        idx = u[0x458];
        break;
    case 2:
        idx = u[0x459];
        break;
    case 3:
        idx = u[0x45A];
        break;
    case 4:
        idx = u[0x45B];
        break;
    case 5:
        idx = u[0x457];
        break;
    default:
        return 0;
    }
    if (idx != 0xFF) {
        return u + idx * 6 + 0x44;
    }
    return 0;
}
#endif

#if !defined(G_PART) || G_PART == 1
#ifdef VERSION_MHG
/* G (main 0x11C720, PC build; G's name is menu_equip_get_equip): the six rows (weapon, head, body, arm, waist, leg) as a 6-byte equipment
 * entry {1, kind, id, w4} made from the hunter's own work (pl+0x35E weapon, pl+0x352.. the armour ids); NULL for an empty slot */
typedef struct EQENT { u8 on; u8 kind; u16 id; u16 w4; } EQENT;
u8 *menu_equip_get_equip_g(u8 *out, u8 no, PLW *pl) {
    EQENT *e = (EQENT *)out;

    e->on = e->w4 = 0;
    switch (no) {
    case 0:
        *e = *(EQENT *)((u8 *)pl + 0x35E);
        e->on = 1;
        return out;
    case 1:
        e->kind = 2;
        break;
    case 2:
        e->kind = 3;
        break;
    case 3:
        e->kind = 4;
        break;
    case 4:
        e->kind = 5;
        break;
    case 5:
        e->kind = 0;
        break;
    default:
        return 0;
    }
    if ((e->id = pl->work352[e->kind]) == 0) {
        return 0;
    }
    e->on = 1;
    return out;
}
#endif
#endif
