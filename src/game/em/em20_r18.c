/* em20_r18 - monster 20 AI 0x005F41D0-0x005F691C: em_atk31_005F41D0, em_dmg00_005F4260, em_dmg01_005F42F0, em_dmg02_005F4380, em_dmg03_005F4410, em_dmg04_005F44A0, em_dmg05_005F44B0, em_dmg06_005F45D0, em_dmg07_005F46F0, em_dmg08_005F47E0, em_dmg09_005F4940, em_dmg10_005F4AD0, em_dmg11_005F4B60, em_dmg12_005F4C40, em_dmg13_005F4D70, em_dmg14_005F4EA0, em_dmg15_005F4FC0, em_dmg16_005F5090, em_dmg17_005F5160, em_dmg18_005F5290, em_dmg19_005F5390, em_dmg20_005F5490, em_demo00_005F55D0, em_demo04_005F5870, em_die00_005F5990, em_die01_005F5B30, em_die02_005F5CB0, em_move00_005F5F20, em_move01_005F6180, em_move02_005F6270, em_move03_005F6440, em_move04_005F6680, em_move05_005F6810, em_move06_005F6880. Whole file in em20_ai_nm.c. */
#include "g_alias.h"
#include "version.h"
#include "em.h"
#include "game.h"
#include "fl.h"
#include "pl.h"
#include "plf.h"
#include "quest.h"
#include "em20.h"
#ifdef MHG_PS2
#include "em_revive_g.h"
#endif

typedef struct FLYNEED {
    u8 _pad00[0x14];
    s32 x14;
} FLYNEED;
extern FLYNEED *em_thirst_tbl[];
typedef f32 (*EM_POSP)[3];
EM_POSP gp_ptr_ck(EMW *em, EM_STG_POS *p);
extern u16 gero_tbl[4][2];
typedef struct STAGE_DATA {
    u8 _pad00[0x10];
    f32 width;
    f32 depth;
    f32 floor_y;
} STAGE_DATA;
STAGE_DATA *Stage_data_get(stg_t);
#define GAME_X1E16 (*(u16 *)((u8 *)&game_w + 0x1E))
typedef struct EML {
    s32 v;              /* 0x194 + i * 0x50: layer i is busy while non-zero (as EMW.x194) */
    u8 _pad[0x4C];
} EML;
#define EM_LYR(em, i) (((EML *)&(em)->x194)[i].v)
#define M2C_FIELD(ptr, type, off) (*(type)((u8 *)(ptr) + MH2_OFS(ptr, off)))


f32 CalcDistanceXZ(f32 *, f32 *);
u16 Em_Calc_angY(f32 *, f32 *);
void em_rate_clear(EMW *);
void target_kind_set(EMW *, f32 *);
void cmd_target_kind_set(EMW *, f32 *);
void em_char_set(EMW *, int, int, int);
void em_pl_pos_set(EMW *, u8, f32 *);
void World_calc2(u8, f32 *, f32 *);
void speed_add(EMW *, s32 *);
void speed_add_g(EMW *, s32 *);
int em_frame_check2(EMW *, int, f32);
void em_act_set(EMW *, int, u16);
void eft09_set(EMW *, int);
int em_mode_timer_sub(EMW *);
void em_cmd_reset(EMW *);
u8 Em_Dmg_Sys(EMW *, u8 *);
void em_mahi_dmg_timer_set(EMW *);
void em_sleep_dmg_timer_set(EMW *);
void Em_Sleep_End(EMW *);
void em_cmd_ck(EMW *);
void Em_Sleep_Start(EMW *);
int em_frame_check(EMW *, int, f32);
void Em_Mahi_End(EMW *);
void mot_miration_ret(EMW *, f32 *);
void Shell08_set_ang(EMW *, s16, u8, u8, u16, u16);
void Em_Mahi_Start(EMW *);
void em_sleep_eff_set(EMW *, int, f32 *, f32);
int Code_Make(int, int, int, int);
void Eft13_set_em_scl(EMW *, int, f32, int);
void em_char_set2(EMW *, int, int, int, int);
void flmatGetTrans(f32 *, void *);
void Em_se_req2(EMW *, int, int, f32 *, int, int);
void Em_Mode_Chg(EMW *, int, int);
void Quest_enemy_die(EMW *);
void Em_hagi_point_set(EMW *, int);
int Em_hagi_point_cnt_ck(EMW *);
void em_mahi_eff_set(EMW *, int);
u16 em_act_search(void *);
void em_action_timer_calc(EMW *, int);
void em_rate_clear_g(EMW *);
int Event_flag_ck();
void em_dur_set(EMW *, int);
int Quest_clear_ck();
void em_ikari_add(EMW *, s16);
void Eft20_set(f32, EMW *, int, int);
FLMAT *get_joint_wmat_em(EMW *, int);
void flmatCopy(FLMAT *, FLMAT *);
void flvecApplyMat33_2(f32 *, FLMAT *);
int em_frame_check3(EMW *, int, f32, f32);
void em20_act_set(EMW *em, int kind, u16 no, u16 arg);
void em20_ground_point_search(EMW *em);
s16 em_hp_vital_set2(EMW *, s16, s16);
void em_hinshi_ck(EMW *, f32);
void Eft02_set3(EMW *, u16, int, int, f32 *, f32);
void get_joint_pos_em(EMW *, int, f32 *);
void em_range_set(EMW *em, s8 no);
void NextStage_No_Set(EMW *);
void Em_Next_Stage_Pos(EMW *);
void NextStage_Dir_Set(EMW *, f32 *);
void em_area_move_init(EMW *em);
void xang_calc_pl(EMW *em, int *ang, f32 a, f32 b);
void xang_calc_target(EMW *em, int *ang, f32 a, f32 b);
void em_egg_ck(EMW *em);
void em_hungry_ck(EMW *em);
void em_thirst_ck(EMW *em);
void em_search_data_set(EMW *em, u8 no);
void Em_Sleep2_End(EMW *em);
void Em_Sleep2_Start(EMW *em);
void Em_Sleep_Flag_Ck(EMW *em);
void em_hinshi_end(EMW *em);
void em_suimin_end(EMW *em);
void Em_Suimin_Start(EMW *em);
void em_hungry_add(EMW *em, s32 n);
void em_no_floor_ck(EMW *em);
void em_hp_add(EMW *em, s16 n);
int em_target_pl_samestage_ck(EMW *em);
void em_ana_loop_cnt_set(EMW *em);
int em_hokaku_ck(EMW *em, f32 rate);
int em_sleep_hp_add(EMW *em, s16 n, s16 max, s16 step);
void em_niku_eat_set(EMW *em);
void em_sleep2_dmg_timer_set(EMW *em);
void Eft14_set3(f32 *pos, s16 arg, f32 scale, PLW *pl);
void Quest_enemy_capture();
void Quest_enemy_hagi_set();
extern s16 em20_stay_timer_tbl[];
extern s16 em20_runaway_timer_tbl[];

void em20_local_init(EMW *em);
void em20_init(EMW *em);
static u16 *em_act_search2_005EC0A0(EMW *em, u16 *tbl);
void act_dist_select_005EC0E0(EMW *em);
void em20_to_normal(EMW *em, s16 a, s16 b);
void em20_dmg_to_normal(EMW *em, s16 a, s16 b);
void em20_to_fly(EMW *em, int flag);
void item_theft_005EC560(PLW *arg1);
void em20_frame_reset(EMW *em, int i);
void em_act00_005EC740(EMW *em, EM20W *w);
void em_act01_005EC820(EMW *em, EM20W *w);
void em_act02_005EC910(EMW *em, EM20W *w);
void em_act03_005EC9A0(EMW *em, EM20W *w);
void em_act04_005ECA20(EMW *em, EM20W *w);
void em_act05_005ECAC0(EMW *em, EM20W *w);
void em_act06_005ECBB0(EMW *em, EM20W *w);
void em_act07_005ECC80(EMW *em, EM20W *w);
void em_act08_005ECD20(EMW *em, EM20W *w);
void em_act09_005ECD30(EMW *em, EM20W *w);
void em_act10_005ECDE0(EMW *em, EM20W *w);
void em_act11_005ECEF0(EMW *em, EM20W *w);
void em_act12_005ECFC0(EMW *em, EM20W *w);
void em_act13_005ED040(EMW *em, EM20W *w);
void em_act14_005ED110(EMW *em, EM20W *w);
void em_act15_005ED4A0(EMW *em, EM20W *w);
void em_act16_005ED5D0(EMW *em, EM20W *w);
void em_act17_005ED700(EMW *em, EM20W *w);
void em_act18_005ED780(EMW *em, EM20W *w);
void em_act19_005ED940(EMW *em, EM20W *w);
void em_act40_005EDAC0(EMW *em, EM20W *w);
void em_act20_005EDB80(EMW *em, EM20W *w);
void em_act21_005EDC90(EMW *em, EM20W *w);
void em_act22_005EDE50(EMW *em, EM20W *w);
void em_act23_005EDED0(EMW *em, EM20W *w);
void em_act24_005EDFA0(EMW *em, EM20W *w);
void em_act25_005EE070(EMW *em, EM20W *w);
void em_act26_005EE0F0(EMW *em, EM20W *w);
void em_act27_005EE230(EMW *em, EM20W *w);
void em_act28_005EE340(EMW *em, EM20W *w);
void em_act29_005EE410(EMW *em, EM20W *w);
void em_act31_005EE550(EMW *em, EM20W *w);
void em_act33_005EE690(EMW *em, EM20W *w);
void em_act34(EMW *em, EM20W *w);
void em_mv00_005EE7A0(EMW *em, EM20W *w);
void em_mv01_005EE900(EMW *em, EM20W *w);
void em_mv02_005EE920(EMW *em, EM20W *w);
void em_mv03_005EEA80(EMW *em, EM20W *w);
void em_mv04_005EED50(EMW *em, EM20W *w);
void em_mv05_005EEEB0(EMW *em, EM20W *w);
void em_mv06_005EF180(EMW *em, EM20W *w);
void em_mv07_005EF2E0(EMW *em, EM20W *w);
void em_mv09_005EF420(EMW *em, EM20W *w);
void em_mv10_005EF430(EMW *em, EM20W *w);
void em_fly00_005EF5C0(EMW *em, EM20W *w);
void em_fly01_005EF6C0(EMW *em, EM20W *w);
void em_fly02_005EF900(EMW *em, EM20W *w);
void em_fly03_005EFA10(EMW *em, EM20W *w);
void em_fly04_005EFCA0(EMW *em, EM20W *w);
void em_fly05_005EFE10(EMW *em, EM20W *w);
void em_fly06_005EFF80(EMW *em, EM20W *w);
void em_fly07_005F01A0(EMW *em, EM20W *w);
void em_fly08_005F02E0(EMW *em, EM20W *w);
void em_fly09_005F0580(EMW *em, EM20W *w);
void em_fly10_005F0730(EMW *em, EM20W *w);
void em_fly11_005F0940(EMW *em, EM20W *w);
void em_fly12_005F0B90(EMW *em, EM20W *w);
void em_fly13_005F0CF0(EMW *em, EM20W *w);
void em_fly14_005F1050(EMW *em, EM20W *w);
void em_fly15_005F1120(EMW *em, EM20W *w);
void em_fly16_005F11E0(EMW *em, EM20W *w);
void em_fly17_005F12F0(EMW *em, EM20W *w);
void em_fly18_005F1530(EMW *em, EM20W *w);
void em_fly19_005F1700(EMW *em, EM20W *w);
void em_fly20_005F18F0(EMW *em, EM20W *w);
void em_fly21_005F1A40(EMW *em, EM20W *w);
void em_fly22_005F1B80(EMW *em, EM20W *w);
void em_fly23_005F1CE0(EMW *em, EM20W *w);
void em_fly24_005F1F20(EMW *em, EM20W *w);
void em_atk00_005F2040(EMW *em, EM20W *w);
void em_atk02_005F20E0(EMW *em, EM20W *w);
void em_atk03_005F2350(EMW *em, EM20W *w);
void em_atk04_005F23D0(EMW *em, EM20W *w);
void em_atk06_005F24F0(EMW *em, EM20W *w);
void em_atk07_005F25E0(EMW *em, EM20W *w);
void em_atk08_005F2680(EMW *em, EM20W *w);
void em_atk09_005F2FE0(EMW *em, EM20W *w);
void em_atk10_005F30D0(EMW *em, EM20W *w);
void em_atk11_005F3170(EMW *em, EM20W *w);
void em_atk18_005F32A0(EMW *em, EM20W *w);
void em_atk21_005F3440(EMW *em, EM20W *w);
void em_atk26_005F3CE0(EMW *em, EM20W *w, int idx);
void em_atk27_005F3E70(EMW *em, EM20W *w);
void em_atk28_005F3F30(EMW *em, EM20W *w);
void em_atk29_005F3FF0(EMW *em, EM20W *w);
void em_atk30_005F4090(EMW *em, EM20W *w);
static void em_atk31_005F41D0(EMW *em, EM20W *w);
static void em_dmg00_005F4260(EMW *em, EM20W *w);
static void em_dmg01_005F42F0(EMW *em, EM20W *w);
static void em_dmg02_005F4380(EMW *em, EM20W *w);
static void em_dmg03_005F4410(EMW *em, EM20W *w);
static void em_dmg04_005F44A0(EMW *em, EM20W *w);
static void em_dmg05_005F44B0(EMW *em, EM20W *w);
static void em_dmg06_005F45D0(EMW *em, EM20W *w);
static void em_dmg07_005F46F0(EMW *em, EM20W *w);
static void em_dmg08_005F47E0(EMW *em, EM20W *w);
static void em_dmg09_005F4940(EMW *em, EM20W *w);
static void em_dmg10_005F4AD0(EMW *em, EM20W *w);
static void em_dmg11_005F4B60(EMW *em, EM20W *w);
static void em_dmg12_005F4C40(EMW *em, EM20W *w);
static void em_dmg13_005F4D70(EMW *em, EM20W *w);
static void em_dmg14_005F4EA0(EMW *em, EM20W *w);
static void em_dmg15_005F4FC0(EMW *em, EM20W *w);
static void em_dmg16_005F5090(EMW *em, EM20W *w);
static void em_dmg17_005F5160(EMW *em, EM20W *w);
static void em_dmg18_005F5290(EMW *em, EM20W *w);
static void em_dmg19_005F5390(EMW *em, EM20W *w);
static void em_dmg20_005F5490(EMW *em, EM20W *w);
static void em_demo00_005F55D0(EMW *em, EM20W *w);
#ifdef MHG_PS2
void game_func_00622400(EMW *em, EM20W *w);
#endif
static void em_demo04_005F5870(EMW *em, EM20W *w);
static void em_die00_005F5990(EMW *em, EM20W *w);
static void em_die01_005F5B30(EMW *em, EM20W *w);
static void em_die02_005F5CB0(EMW *em, EM20W *w);
void em_move00_005F5F20(EMW *em, EM20W *w);
void em_move01_005F6180(EMW *em, EM20W *w);
void em_move02_005F6270(EMW *em, EM20W *w);
void em_move03_005F6440(EMW *em, EM20W *w);
void em_move04_005F6680(EMW *em, EM20W *w);
void em_move05_005F6810(EMW *em, EM20W *w);
void em_move06_005F6880(EMW *em, EM20W *w);
void em20_main(EMW *em);
void em20_main_sub(EMW *em, EM20W *w);
void em20_uvmove(EMW *em);
void sound_call_sub_005F75F0(EMW *em, int se, int joint);
static void sound_call_005F7660(EMW *em, int frame, int se, int joint);
void sound_call_parts_005F76C0(EMW *em, int frame, int se, int joint, u8 layer);
void Em_set_quake_sub(EMW *, int);
static void quake_call_005F7760(EMW *em, int frame, int arg);
static void move_default_005F77B0(EMW *em);
void ef_move_sub_005F7800(EMW *em, EM20W *w);
void em20_effect_move(EMW *em);
void ground_land_eff_set_005FC860(EMW *em);
void takeoff_eff_set_005FC910(EMW *em);
void takeon_eff_set_005FC980(EMW *em);
void hover_eff_set2_005FCA20(EMW *em);
s32 kyusyu_char_set_005FCA70(EMW *em);
void em20_atk_end_sel(EMW *em, EM20W *w);
void kyusyu_senkai_ret_005FCBA0(EMW *em);
void em20_material_sub(EMW *em, int type, u8 *tbl);
void dummy_em_prog_005FCDB0(void);





extern u8 *em20_act_add[3];
extern u16 *em20_rail_add[2];
extern u16 *em20_rail_half_add[1];








extern u8 *em20_act_add[3];




















































extern FLYNEED *em_hungry_tbl[];





























































































#if !defined(G_PART) || G_PART == 1
static void em_atk31_005F41D0(EMW *em, EM20W *w) {
    u8 temp_a1;

    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em->x3F4 = 0;
        em_char_set(em, 0x69, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x3F4 = 0;
            em->x05 += 1;
            em20_to_normal(em, 0, 0);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg00_005F4260(EMW *em, EM20W *w) {
    u8 temp_a1;

    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em->x3F4 = 0;
        em_cmd_reset(em);
        em_char_set(em, 0x3C, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05 = temp_a1 + 1;
            em20_dmg_to_normal(em, 0, 0);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg01_005F42F0(EMW *em, EM20W *w) {
    u8 temp_a1;

    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em->x3F4 = 0;
        em_cmd_reset(em);
        em_char_set(em, 0x42, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05 = temp_a1 + 1;
            em20_dmg_to_normal(em, 0, 0);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg02_005F4380(EMW *em, EM20W *w) {
    u8 temp_a1;

    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em->x3F4 = 0;
        em_cmd_reset(em);
        em_char_set(em, 0x3F, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05 = temp_a1 + 1;
            em20_dmg_to_normal(em, 0, 0);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg03_005F4410(EMW *em, EM20W *w) {
    u8 temp_a1;

    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em->x3F4 = 0;
        em_cmd_reset(em);
        em_char_set(em, 0x40, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05 = temp_a1 + 1;
            em20_dmg_to_normal(em, 0, 0);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg04_005F44A0(EMW *em, EM20W *w) {

}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg05_005F44B0(EMW *em, EM20W *w) {
    u8 temp_a1;

    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em->x3F4 = 0;
        em_cmd_reset(em);
        em_char_set(em, 0x4A, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05 = temp_a1 + 1;
            em->work08 = 0;
            em_char_set(em, 0x4B, 0, 0);
        }
        break;
    case 2:
        em->work08 += 1;
        if (em->work08 >= 0x78) {
            em->x05 += 1;
            em_char_set(em, 0x48, 0, 0);
            return;
        }
        break;
    case 3:
        if (em->x194 == 0) {
            em->x05 = temp_a1 + 1;
            em20_to_normal(em, 0, 0);
            em->mode_old = em->mode;
            em->x15_old = em->x15;
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg06_005F45D0(EMW *em, EM20W *w) {
    u8 temp_a1;

    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em->x3F4 = 0;
        em_cmd_reset(em);
        em_char_set(em, 0x45, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05 = temp_a1 + 1;
            em->work08 = 0;
            em_char_set(em, 0x46, 0, 0);
        }
        break;
    case 2:
        em->work08 += 1;
        if (em->work08 >= 0x78) {
            em->x05 += 1;
            em_char_set(em, 0x47, 0, 0);
            return;
        }
        break;
    case 3:
        if (em->x194 == 0) {
            em->x05 = temp_a1 + 1;
            em20_to_normal(em, 0, 0);
            em->mode_old = em->mode;
            em->x15_old = em->x15;
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg07_005F46F0(EMW *em, EM20W *w) {
    u8 temp_a1;

    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 2;
        em->x3F4 = 0;
        em_char_set(em, 0x4D, 0, 0);
        if (!(em->adj_y <= -50.0f)) {
            em->adj_y = -50.0f;
        }
        em_cmd_reset(em);
        break;
    case 1:
        if (em_frame_check(em, 0, 14.0f) != 0) {
            em->x05 += 1;
            em20_to_fly(em, 1);
            em->adj_y = 0.0f;
        }
        speed_add(em, w->spd);
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg08_005F47E0(EMW *em, EM20W *w) {
    u8 temp_a3;

    temp_a3 = em->x05;
    switch (temp_a3) {                              /* irregular */
    case 0:
        em->x05 = temp_a3 + 1;
        em->x388 = 2;
        em->x3F4 = 0;
        em_cmd_reset(em);
        em_char_set(em, 0x4D, 0, 0);
        if (!(em->adj_y <= -50.0f)) {
            em->adj_y = -50.0f;
        }
        em->x3C0[1] = -10.0f;
        break;
    case 1:
        speed_add_g(em, w->spd);
        if (em->pos[1] <= em->x5AC) {
            em->x05 += 1;
            em->pos[1] = em->x5AC;
            em->x388 = 0;
            em_char_set(em, 0x4E, 0, 0);
            em_rate_clear(em);
        }
        break;
    case 2:
        if (em->x194 == 0) {
            em->x05 = temp_a3 + 1;
            em_char_set(em, 0x47, 0, 0);
            return;
        }
        break;
    case 3:
        if (em->x194 == 0) {
            em->x05 = temp_a3 + 1;
            em20_dmg_to_normal(em, 0, 0);
            em_rate_clear(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg09_005F4940(EMW *em, EM20W *w) {
    u8 temp_a2;

    temp_a2 = em->x05;
    switch (temp_a2) {                              /* irregular */
    case 0:
        em->x05 = temp_a2 + 1;
        em->x388 = 2;
        em->x3F4 = 0;
        em->x88B = 0;
        em_cmd_reset(em);
        em_char_set(em, 0x4D, 0, 0);
        if (!(em->adj_y <= -50.0f)) {
            em->adj_y = -50.0f;
        }
        em->x3C0[0] = 0.0f;
        em->x3C0[1] = -10.0f;
        em->x3C0[2] = 0.0f;
        w->spd[0] = 0;
        w->spd[2] = 0;
        break;
    case 1:
        w->spd[1] = (s32) em->ang[1];
        speed_add_g(em, w->spd);
        if (em->pos[1] <= em->x5AC) {
            em->x05 += 1;
            em->pos[1] = em->x5AC;
            em->x388 = 0;
            em_char_set(em, 0x4E, 0, 0);
            em_rate_clear(em);
        }
        break;
    case 2:
        if (em->x194 == 0) {
            em->x05 = temp_a2 + 1;
            em_char_set(em, 0x47, 0, 0);
            return;
        }
        break;
    case 3:
        if (em->x194 == 0) {
            em->x05 = temp_a2 + 1;
            em20_dmg_to_normal(em, 0, 0);
            em_rate_clear(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg10_005F4AD0(EMW *em, EM20W *w) {
    u8 temp_a1;

    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em->x3F4 = 0;
        em_cmd_reset(em);
        em_char_set(em, 0x3D, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05 = temp_a1 + 1;
            em20_to_normal(em, 0, 0);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg11_005F4B60(EMW *em, EM20W *w) {
    s32 temp_v1;
    u8 temp_a1;

    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em->x3F4 = 0;
        em_cmd_reset(em);
        em_char_set(em, 0x4C, 0, 0);
        Em_Mahi_Start(em);
        em->x8BD = 1;
        break;
    case 1:
        temp_v1 = em->work08 - 1;
        em->work08 = temp_v1;
        if (temp_v1 <= 0) {
            em->x05 += 1;
            em->x8BD = 0;
            em20_act_set(em, 0, 0x22, 4);
        }
        break;
    case 2:
        if (em->x8C3 == 0) {
            em20_act_set(em, 0, 0x22, 4);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg12_005F4C40(EMW *em, EM20W *w) {
    u8 temp_a1;

    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em->x3F4 = 0;
        em_cmd_reset(em);
        em_char_set(em, 0x5F, 0, 0);
        em->x762 = 3;
        em->x8BD = 1;
        em->x9EA = 0x32;
        em->x88B = 1;
        Em_Sleep_Flag_Ck(em);
        break;
    case 1:
        if (em->x9EA < 5) {
            em->x9EA = 5;
        }
        if (em->x194 == 0) {
            em->x05 += 1;
            em20_act_set(em, 4, 0xD, 3);
        }
        break;
    case 2:
        if (em->x9EA < 5) {
            em->x9EA = 5;
        }
        if (em->x8C3 == 0) {
            em20_act_set(em, 4, 0xD, 3);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg13_005F4D70(EMW *em, EM20W *w) {
    s8 temp_v0;
    u8 temp_a1;

    em->x9EA = 5;
    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em_char_set(em, 0x60, 0, 0);
        em->x8BD = 1;
        break;
    case 1:
        if (em->x194 == 0) {
            temp_v0 = em->x95A - 1;
            em->x95A = temp_v0;
            if ((s8)temp_v0 <= 0) {
                em->x05 += 1;
                em_char_set(em, 0x60, 0, 0);
                em20_act_set(em, 2, 0x17, 4);
                return;
            }
            em_char_set(em, 0x60, 0, 0);
        }
        break;
    case 2:
        if ((em->x194 == 0) && (em->x8C3 == 0)) {
            em_char_set(em, 0x60, 0, 0);
            em20_act_set(em, 2, 0x17, 4);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg14_005F4EA0(EMW *em, EM20W *w) {
    s32 temp_v0;
    u8 temp_v1;

    em->x9EA = 5;
    temp_v1 = em->x05;
    switch (temp_v1) {                              /* irregular */
    case 0:
        em->x05 = temp_v1 + 1;
        em->x388 = 0;
        em_char_set(em, 0x61, 0, 0);
        Em_Mahi_Start(em);
        em->x8BD = 1;
        em_cmd_reset(em);
        break;
    case 1:
        temp_v0 = em->work08 - 1;
        em->work08 = temp_v0;
        if (temp_v0 <= 0) {
            em->x05 += 1;
            if (em->x8B6 != 0) {
                em->x95A = 4;
            } else {
                em->x95A = 6;
            }
            em_ana_loop_cnt_set(em);
            em20_act_set(em, 4, 0x11, 3);
        }
        break;
    case 2:
        if (em->x8C3 == 0) {
            em20_act_set(em, 4, 0x11, 3);
        }
        break;
    }
    em_mahi_eff_set(em, 2);
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg15_005F4FC0(EMW *em, EM20W *w) {
    u8 temp_a1;

    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em->x3F4 = 0;
        em_cmd_reset(em);
        em_char_set(em, 0x6C, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05 = temp_a1 + 1;
            em_char_set(em, 0x64, 0xA, 0);
        }
        break;
    case 2:
        if (em->x194 == 0) {
            em->x05 = temp_a1 + 1;
            em20_to_normal(em, 0, 0);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg16_005F5090(EMW *em, EM20W *w) {
    u8 temp_a1;

    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em->x3F4 = 0;
        em_cmd_reset(em);
        em_char_set(em, 0x44, 0, 0);
        em->x40C = 5;
        break;
    case 1:
        em->x40C = 5;
        if (em_frame_check(em, 0, 350.0f) != 0) {
            em->x05 += 1;
        }
        break;
    case 2:
        em->x40C = 5;
        if (em->x194 == 0) {
            em20_act_set(em, 3, 9, 4);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg17_005F5160(EMW *em, EM20W *w) {
    s8 temp_v0;
    u8 temp_a1;

    em->x9EA = 5;
    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em_char_set(em, 0x60, 0, 0);
        Em_Mahi_End(em);
        em->x8BD = 1;
        break;
    case 1:
        if (em->x194 == 0) {
            temp_v0 = em->x95A - 1;
            em->x95A = temp_v0;
            if ((s8)temp_v0 <= 0) {
                em->x05 += 1;
                em_char_set(em, 0x60, 0, 0);
                em20_act_set(em, 2, 0x17, 4);
                return;
            }
            em_char_set(em, 0x60, 0, 0);
        }
        break;
    case 2:
        if ((em->x194 == 0) && (em->x8C3 == 0)) {
            em_char_set(em, 0x60, 0, 0);
            em20_act_set(em, 2, 0x17, 4);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg18_005F5290(EMW *em, EM20W *w) {
    u8 temp_a1;

    em->x9EA = 5;
    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em->x3F4 = 0;
        em_char_set(em, 0x62, 0, 0);
        em->x88B = 1;
        EM_SLEEP_END(em);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05 = temp_a1 + 1;
            if (em->x8B6 != 0) {
                em->x95A = 4;
            } else {
                em->x95A = 6;
            }
            em_ana_loop_cnt_set(em);
            em20_act_set(em, 4, 0xD, 3);
        }
        break;
    case 2:
        if (em->x8C3 == 0) {
            em20_act_set(em, 4, 0xD, 3);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg19_005F5390(EMW *em, EM20W *w) {
    u8 temp_a1;

    em->x9EA = 5;
    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em->x3F4 = 0;
        em_char_set(em, 0x62, 0, 0);
        em->x88B = 1;
        EM_SLEEP2_END(em);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05 = temp_a1 + 1;
            if (em->x8B6 != 0) {
                em->x95A = 4;
            } else {
                em->x95A = 6;
            }
            em_ana_loop_cnt_set(em);
            em20_act_set(em, 4, 0xD, 3);
        }
        break;
    case 2:
        if (em->x8C3 == 0) {
            em20_act_set(em, 4, 0xD, 3);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_dmg20_005F5490(EMW *em, EM20W *w) {
    FLMAT m40;
    f32 v[3];
    f32 v2[3];
    u8 temp_a1;

    temp_a1 = em->x05;
    switch (temp_a1) {                              /* irregular */
    case 0:
        em->x05 = temp_a1 + 1;
        em->x388 = 0;
        em->x3F4 = 0;
        em_cmd_reset(em);
        em_char_set(em, 0x3F, 0, 0);
        w->x1B = 0;
        v[0] = 0.0f;
        v[1] = 90.0f;
        v[2] = 0.0f;
        flmatCopy(&m40, get_joint_wmat_em(em, 0x27));
        flvecApplyMat33_2(v, &m40);
        v2[0] = m40[3][0] + v[0];
        v2[1] = m40[3][1] + v[1];
        v2[2] = m40[3][2] + v[2];
        Eft02_set3(em, 0, 0xA, 0, v2, 1.0f);
        Quest_enemy_hagi_set(em, 0x100);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05 = temp_a1 + 1;
            em20_dmg_to_normal(em, 0, 0);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_demo00_005F55D0(EMW *em, EM20W *w) {
    f32 temp_f0;
    f32 temp_f1;
    s32 temp_v1;
    u8 temp_a2;

    em->x9E1 = 5;
    em->x40C = 5;
    temp_a2 = em->x05;
    switch (temp_a2) {
    case 0:
        em->x05 = temp_a2 + 1;
        em->x3F4 = 0;
        em->x388 = 2;
        em->pos[0] = 8600.0f;
        em->pos[1] = 1500.0f;
        em->pos[2] = 4300.0f;
        em->tgt_pos[0] = 8600.0f;
        em->tgt_pos[1] = 1500.0f;
        em->tgt_pos[2] = 15000.0f;
        em->ang[0] = 0;
        em->ang[1] = Em_Calc_angY(em->pos, em->tgt_pos) & 0xFFFF;
        em->ang[2] = 0;
        em_char_set(em, 0xC, 0, 0);
        em_rate_clear(em);
        em->adj_z = 50.0f;
        w->spd[0] = 0;
        w->spd[2] = 0;
        em->work08 = 0x12C;
        em->ex[0x90] = 0;
        break;
    case 1:
        w->spd[1] = (s32) em->ang[1];
        speed_add(em, w->spd);
        temp_f0 = CalcDistanceXZ(em->pos, em->tgt_pos);
        temp_v1 = em->work08 - 1;
        em->work08 = temp_v1;
        if (temp_v1 > 0) {
            if (temp_f0 <= 1000.0f) {
                goto block_8;
            }
        } else {
block_8:
            em->x05 += 1;
            em->ex[0x90] = 1;
            em->x388 = 0;
            em->pos[0] = 8000.0f;
            em->pos[1] = 0.0f;
            em->pos[2] = 13984.0f;
            em->tgt_pos[0] = 8000.0f;
            em->tgt_pos[1] = 0.0f;
            em->tgt_pos[2] = 15468.0f;
            em_char_set(em, 0x29, 0, 0);
        }
        break;
    case 2:
        if (em->x194 == 0) {
            em->x05 = temp_a2 + 1;
            em_char_set(em, 0x50, 0, 0);
        }
        break;
    case 3:
        if (em->x194 == 0) {
            em->x05 = temp_a2 + 1;
            em_char_set(em, 0x33, 0, 0);
        }
        break;
    case 4:
        if (em->x194 == 0) {
            em->x05 = temp_a2 + 1;
            em_char_set(em, 1, 0, 0);
        }
        break;
    case 5:
        if (Event_flag_ck(0x10) == 1) {
            em->x05 += 1;
            em->x9E1 = 0;
            em->x40C = 0;
            em20_to_normal(em, 0, 0);
        }
        break;
    }
    temp_f1 = em->x5AC;
    if (em->pos[1] < temp_f1) {
        em->pos[1] = temp_f1;
    }
}
#endif

#if !defined(G_PART) || G_PART == 2
static void em_demo04_005F5870(EMW *em, EM20W *w) {
    f32 v[3];
    s32 temp_a0;
    u8 temp_v1;

    em->x40C = 5;
    em->x9EA = 5;
    temp_v1 = em->x05;
    switch (temp_v1) {                              /* irregular */
    case 0:
        em->x05 = temp_v1 + 1;
        em->x3F4 = 0;
        em_char_set(em, 0x61, 0, 0);
        em_range_set(em, 1);
        em->x88B = 0;
        Em_Sleep2_Start(em);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05 = temp_v1 + 1;
            Quest_enemy_capture();
        }
        break;
    case 2:
        break;
    }
    v[1] = 10.0f;
    v[2] = 140.0f;
    v[0] = 0.0f;
    em_sleep_eff_set(em, 0x22, v, 1.60000002f);
    temp_a0 = em->work08 + 1;
    em->work08 = temp_a0;
    if ((temp_a0 % 135) == 0) {
        sound_call_sub_005F75F0(em, 0x57, 0x23);
    }
}
#endif

#if !defined(G_PART) || G_PART == 5
static void em_die00_005F5990(EMW *em, EM20W *w) {
    s32 temp_v1;
    u8 temp_a0;

    em->x40E = 5;
    Em_Mode_Chg(em, 0, 0);
    temp_a0 = em->x05;
    switch (temp_a0) {                              /* irregular */
    case 0x0:
        em->x05 = temp_a0 + 1;
        em_char_set(em, 0x44, 0, 0);
        em->x3F4 = 0;
        em->x388 = 3;
        Quest_enemy_die(em);
        break;
    case 0x1:
        if (em_frame_check(em, 0, 212.0f) != 0) {
            Em_set_quake_sub(em, 2);
        }
        if (em->x194 == 0) {
            em->work08 = GV(0x1C2, EMG_CARVE_TIME);
            em->x05 += 1;
            Em_hagi_point_set(em, 0);
            em->ex[0x90] = 0;
        }
        break;
    case 0x2:
        Em_hagi_point_cnt_ck(em);
#ifdef MHG_PS2
        EMG_DIE_REVIVE_WAIT(em, 0);
#endif
        break;
    case 0x3:
#ifdef MHG_PS2
        EMG_DIE_REVIVE_FADE(em, em20_act_set);
#else
        temp_v1 = em->work08 - 1;
        em->work08 = temp_v1;
        if (temp_v1 <= 0) {
            em->x04 += 1;
            em->x01 = 0;
            return;
        }
        em->x798 = (f32) em->work08 / 150.0f;
#endif
        break;
    case 0x63:
        if (em->x194 == 0) {
            em->x388 = 0;
            em20_to_normal(em, 0, 0);
            em->mode_old = em->mode;
            em->x15_old = em->x15;
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 6
static void em_die01_005F5B30(EMW *em, EM20W *w) {
    s32 temp_v1;
    u8 temp_a0;

#ifndef MHG_PS2
    em->x9EA = 5;
#endif
    em->x40E = 5;
    Em_Mode_Chg(em, 0, 0);
    temp_a0 = em->x05;
    switch (temp_a0) {                              /* irregular */
    case 0x0:
        em->x05 = temp_a0 + 1;
        em_char_set(em, 0x61, 0, 0);
        em->x3F4 = 0;
        em->x388 = 3;
        Quest_enemy_die(em);
#ifdef MHG_PS2
        em->x9EA = 5;
#endif
        break;
    case 0x1:
#ifdef MHG_PS2
        em->x9EA = 5;
        if (em->x194 == 0) {
            em->x05 += 1;
            Em_hagi_point_set(em, 0);
            em->ex[0x90] = 0;
            em->work08 = EMG_CARVE_TIME;
        }
#else
        if (em->x194 == 0) {
            em->work08 = 0x1C2;
            em->x05 += 1;
            Em_hagi_point_set(em, 0);
            em->ex[0x90] = 0;
        }
#endif
        break;
    case 0x2:
        Em_hagi_point_cnt_ck(em);
#ifdef MHG_PS2
        EMG_DIE_REVIVE_WAIT(em, 1);
#endif
        break;
    case 0x3:
#ifdef MHG_PS2
        EMG_DIE_REVIVE_FADE(em, em20_act_set);
#else
        temp_v1 = em->work08 - 1;
        em->work08 = temp_v1;
        if (temp_v1 <= 0) {
            em->x04 += 1;
            em->x01 = 0;
            return;
        }
        em->x798 = (f32) em->work08 / 150.0f;
#endif
        break;
    case 0x63:
        if (em->x194 == 0) {
            em->x388 = 0;
            em20_to_normal(em, 0, 0);
            em->mode_old = em->mode;
            em->x15_old = em->x15;
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 7
static void em_die02_005F5CB0(EMW *em, EM20W *w) {
    s32 temp_v1;
    u8 temp_a0;

    em->x40E = 5;
    Em_Mode_Chg(em, 0, 0);
    temp_a0 = em->x05;
    switch (temp_a0) {                              /* irregular */
    case 0x0:
        em->x05 = temp_a0 + 1;
        em->x388 = 2;
        em->x3F4 = 0;
        em_char_set(em, 0x4D, 0, 0);
        if (!(em->adj_y <= -50.0f)) {
            em->adj_y = -50.0f;
        }
        em->x3C0[1] = -10.0f;
#ifdef MHG_PS2
        w->spd[0] = 0;
        w->spd[2] = 0;
#endif
        break;
    case 0x1:
#ifdef MHG_PS2
        w->spd[1] = em->ang[1];
#endif
        speed_add_g(em, w->spd);
        if (em->pos[1] <= em->x5AC) {
            em->x05 += 1;
            em->pos[1] = em->x5AC;
            em->x388 = 0;
            em_char_set(em, 0x4E, 0, 0);
            em_rate_clear(em);
        }
        break;
    case 0x2:
        if (em_frame_check(em, 0, 60.0f) != 0) {
            em->x05 += 1;
            em->work08 = 0;
            em_char_set(em, 0x52, 6, 0);
            em->x388 = 3;
            Quest_enemy_die(em);
            return;
        }
        break;
    case 0x3:
        if (em->x194 == 0) {
            em->work08 = GV(0x1C2, EMG_CARVE_TIME);
            em->x05 += 1;
            Em_hagi_point_set(em, 0);
            em->ex[0x90] = 0;
            return;
        }
        break;
    case 0x4:
        Em_hagi_point_cnt_ck(em);
#ifdef MHG_PS2
        if (Quest_enemy_revival_ck(em) != 0 && --em->work08 <= 0) {
            em->x05 += 1;
            Em_hagi_point_clr(em);
            em->work08 = 150;
        }
#endif
        break;
    case 0x5:
#ifdef MHG_PS2
        EMG_DIE_REVIVE_FADE(em, em20_act_set);
#else
        temp_v1 = em->work08 - 1;
        em->work08 = temp_v1;
        if (temp_v1 <= 0) {
            em->x04 += 1;
            em->x01 = 0;
            return;
        }
        em->x798 = (f32) em->work08 / 150.0f;
#endif
        break;
    case 0x63:
        if (em->x194 == 0) {
            em->x388 = 0;
            em20_to_normal(em, 0, 0);
            em->mode_old = em->mode;
            em->x15_old = em->x15;
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 3
void em_move00_005F5F20(EMW *em, EM20W *w) {
    u8 temp_v1;

    temp_v1 = em->x15;
    switch (temp_v1) {
    case 0:
        em_act00_005EC740(em, w);
        break;
    case 1:
        em_act01_005EC820(em, w);
        break;
    case 2:
        em_act02_005EC910(em, w);
        break;
    case 3:
        em_act03_005EC9A0(em, w);
        break;
    case 4:
        em_act04_005ECA20(em, w);
        break;
    case 5:
        em_act05_005ECAC0(em, w);
        break;
    case 6:
        em_act06_005ECBB0(em, w);
        break;
    case 7:
        em_act07_005ECC80(em, w);
        break;
    case 8:
        em_act08_005ECD20(em, w);
        break;
    case 9:
        em_act09_005ECD30(em, w);
        break;
    case 10:
        em_act10_005ECDE0(em, w);
        break;
    case 11:
        em_act11_005ECEF0(em, w);
        break;
    case 12:
        em_act12_005ECFC0(em, w);
        break;
    case 13:
        em_act13_005ED040(em, w);
        break;
    case 14:
        em_act14_005ED110(em, w);
        break;
    case 15:
        em_act15_005ED4A0(em, w);
        break;
    case 16:
        em_act16_005ED5D0(em, w);
        break;
    case 17:
        em_act17_005ED700(em, w);
        break;
    case 18:
        em_act18_005ED780(em, w);
        break;
    case 19:
        em_act19_005ED940(em, w);
        break;
    case 20:
        em_act20_005EDB80(em, w);
        break;
    case 21:
        em_act21_005EDC90(em, w);
        break;
    case 22:
        em_act22_005EDE50(em, w);
        break;
    case 23:
        em_act23_005EDED0(em, w);
        break;
    case 24:
        em_act24_005EDFA0(em, w);
        break;
    case 25:
        em_act25_005EE070(em, w);
        break;
    case 26:
        em_act26_005EE0F0(em, w);
        break;
    case 27:
        em_act27_005EE230(em, w);
        break;
    case 28:
        em_act28_005EE340(em, w);
        break;
    case 29:
        em_act29_005EE410(em, w);
        break;
    case 31:
        em_act31_005EE550(em, w);
        break;
    case 33:
        em_act33_005EE690(em, w);
        break;
    case 34:
        em_act34(em, w);
        break;
    case 40:
        em_act40_005EDAC0(em, w);
        /* fallthrough */
    default:
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 3
void em_move01_005F6180(EMW *em, EM20W *w) {
    u8 temp_v1;

    temp_v1 = em->x15;
    switch (temp_v1) {
    case 0:
        em_mv00_005EE7A0(em, w);
        break;
    case 1:
        em_mv01_005EE900(em, w);
        break;
    case 2:
        em_mv02_005EE920(em, w);
        break;
    case 3:
        em_mv03_005EEA80(em, w);
        break;
    case 4:
        em_mv04_005EED50(em, w);
        break;
    case 5:
        em_mv05_005EEEB0(em, w);
        break;
    case 6:
        em_mv06_005EF180(em, w);
        break;
    case 7:
        em_mv07_005EF2E0(em, w);
        break;
    case 8:
        em_mv04_005EED50(em, w);
        break;
    case 9:
        em_mv09_005EF420(em, w);
        break;
    case 10:
        em_mv10_005EF430(em, w);
        /* fallthrough */
    default:
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 3
void em_move02_005F6270(EMW *em, EM20W *w) {
    u8 temp_v1;

    temp_v1 = em->x15;
    switch (temp_v1) {
    case 0:
        em_fly00_005EF5C0(em, w);
        break;
    case 1:
        em_fly01_005EF6C0(em, w);
        break;
    case 2:
        em_fly02_005EF900(em, w);
        break;
    case 3:
        em_fly03_005EFA10(em, w);
        break;
    case 4:
        em_fly04_005EFCA0(em, w);
        break;
    case 5:
        em_fly05_005EFE10(em, w);
        break;
    case 6:
        em_fly06_005EFF80(em, w);
        break;
    case 7:
        em_fly07_005F01A0(em, w);
        break;
    case 8:
        em_fly08_005F02E0(em, w);
        break;
    case 9:
        em_fly09_005F0580(em, w);
        break;
    case 10:
        em_fly10_005F0730(em, w);
        break;
    case 11:
        em_fly11_005F0940(em, w);
        break;
    case 12:
        em_fly12_005F0B90(em, w);
        break;
    case 13:
        em_fly13_005F0CF0(em, w);
        break;
    case 14:
        em_fly14_005F1050(em, w);
        break;
    case 15:
        em_fly15_005F1120(em, w);
        break;
    case 16:
        em_fly16_005F11E0(em, w);
        break;
    case 17:
        em_fly17_005F12F0(em, w);
        break;
    case 18:
        em_fly18_005F1530(em, w);
        break;
    case 19:
        em_fly19_005F1700(em, w);
        break;
    case 20:
        em_fly20_005F18F0(em, w);
        break;
    case 21:
        em_fly21_005F1A40(em, w);
        break;
    case 22:
        em_fly22_005F1B80(em, w);
        break;
    case 23:
        em_fly23_005F1CE0(em, w);
        break;
    case 24:
        em_fly24_005F1F20(em, w);
        /* fallthrough */
    default:
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 3
void em_move03_005F6440(EMW *em, EM20W *w) {
    u8 temp_a2;

    temp_a2 = em->x15;
    switch (temp_a2) {                              /* irregular */
    case 0:
        em_atk00_005F2040(em, w);
        break;
    case 2:
        em_atk02_005F20E0(em, w);
        break;
    case 3:
        em_atk03_005F2350(em, w);
        break;
    case 4:
        em_atk04_005F23D0(em, w);
        break;
    case 6:
        em_atk06_005F24F0(em, w);
        break;
    case 7:
        em_atk07_005F25E0(em, w);
        break;
    case 8:
        em_atk08_005F2680(em, w);
        break;
    case 9:
        em_atk09_005F2FE0(em, w);
        break;
    case 10:
        em_atk10_005F30D0(em, w);
        break;
    case 11:
        em_atk11_005F3170(em, w);
        break;
    case 18:
        em_atk18_005F32A0(em, w);
        break;
    case 21:
        em_atk21_005F3440(em, w);
        break;
    case 23:
        em_atk26_005F3CE0(em, w, 1);
        break;
    case 24:
        em_atk26_005F3CE0(em, w, 2);
        break;
    case 25:
        em_atk26_005F3CE0(em, w, 3);
        break;
    case 26:
        em_atk26_005F3CE0(em, w, 0);
        break;
    case 27:
        em_atk27_005F3E70(em, w);
        break;
    case 28:
        em_atk28_005F3F30(em, w);
        break;
    case 29:
        em_atk29_005F3FF0(em, w);
        break;
    case 30:
        em_atk30_005F4090(em, w);
        break;
    case 31:
        em_atk31_005F41D0(em, w);
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 3
void em_move04_005F6680(EMW *em, EM20W *w) {
    u8 temp_v1;

    temp_v1 = em->x15;
    switch (temp_v1) {
    case 0:
        em_dmg00_005F4260(em, w);
        break;
    case 1:
        em_dmg01_005F42F0(em, w);
        break;
    case 2:
        em_dmg02_005F4380(em, w);
        break;
    case 3:
        em_dmg03_005F4410(em, w);
        break;
    case 4:
        em_dmg04_005F44A0(em, w);
        break;
    case 5:
        em_dmg05_005F44B0(em, w);
        break;
    case 6:
        em_dmg06_005F45D0(em, w);
        break;
    case 7:
        em_dmg07_005F46F0(em, w);
        break;
    case 8:
        em_dmg08_005F47E0(em, w);
        break;
    case 9:
        em_dmg09_005F4940(em, w);
        break;
    case 10:
        em_dmg10_005F4AD0(em, w);
        break;
    case 11:
        em_dmg11_005F4B60(em, w);
        break;
    case 12:
        em_dmg12_005F4C40(em, w);
        break;
    case 13:
        em_dmg13_005F4D70(em, w);
        break;
    case 14:
        em_dmg14_005F4EA0(em, w);
        break;
    case 15:
        em_dmg15_005F4FC0(em, w);
        break;
    case 16:
        em_dmg16_005F5090(em, w);
        break;
    case 17:
        em_dmg17_005F5160(em, w);
        break;
    case 18:
        em_dmg18_005F5290(em, w);
        break;
    case 19:
        em_dmg19_005F5390(em, w);
        break;
    case 20:
        em_dmg20_005F5490(em, w);
        /* fallthrough */
    default:
        break;
    }
}
#endif

#if !defined(G_PART)
void em_move05_005F6810(EMW *em, EM20W *w) {
    u8 temp_a2;

    em->x40E = 5;
    temp_a2 = em->x15;
    switch (temp_a2) {                              /* irregular */
    case 0:
        em_die00_005F5990(em, w);
        break;
    case 1:
        em_die01_005F5B30(em, w);
        break;
    case 2:
        em_die02_005F5CB0(em, w);
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 4
void em_move06_005F6880(EMW *em, EM20W *w) {
    u8 temp_a2;

    temp_a2 = em->x15;
    switch (temp_a2) {                              /* irregular */
    case 0:
        em_demo00_005F55D0(em, w);
        break;
    case 1:
        GV(em_demo00_005F55D0, game_func_00622400)(em, w);
        break;
    case 2:
        em_demo00_005F55D0(em, w);
        break;
    case 3:
        em_demo00_005F55D0(em, w);
        break;
    case 4:
        em_demo04_005F5870(em, w);
        break;
    }
}
#endif
