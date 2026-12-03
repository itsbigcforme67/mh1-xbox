/* em08_ai_r01 - monster 8 AI 0x0059A2C0-0x0059A674: em08_init. Whole file in em08_ai_nm.c. */
#include "g_alias.h"
#include "em.h"
#include "game.h"
#include "fl.h"
#include "pl.h"
#include "plf.h"
#include "quest.h"
#ifndef __MWERKS__
unsigned char em08_fly_adjy2(EMW *);   /* (declared before its first use) */
unsigned short em_act_search(void *);   /* (declared before its first use) */
#endif

/* Raw access to EMW fields that em.h does not name yet. */
#define EMF(em, T, o) (*(T *)((u8 *)(em) + MH2_OFS(em, o)))

/* em08's part of the per-monster work at EMW+0x444. */
#ifdef MHG_PS2
void game_func_00549FE0(EMW *em, int no, int a, int b);
int game_func_005499A0(EMW *em, s16 no);
void sub_main_func_004DC5D0(EMW *em, int part);
void game_func_0054A1D0(EMW *em, s16 *tbl);
void game_func_0054A230(EMW *em, s16 *tbl);
extern s16 em08_stay_tm_g[];
extern s16 em08_runaway_tm_g[];
#endif

typedef struct EM08W {
    u8 _pad00[4];
    s16 anim;           /* 0x04 animation the sound/effect script follows */
    u8 _pad06;
    u8 x07;             /* 0x07 */
    u8 _pad08[2];
    u16 dang;           /* 0x0A angle left to turn */
    u8 _pad0C;
    u8 has_tgt;         /* 0x0D */
    u8 _pad0E;
    u8 xF;              /* 0x0F */
    s16 x10;            /* 0x10 */
    u8 _pad12[2];
    s32 x14;            /* 0x14 */
    s32 x18;            /* 0x18 */
    s32 vel[3];         /* 0x1C speed vector */
    s32 x28;            /* 0x28 */
    s32 x2C;            /* 0x2C */
    s32 x30;            /* 0x30 */
    f32 dist;           /* 0x34 distance left to walk */
    s8 x38;             /* 0x38 */
    s8 x39;             /* 0x39 */
    s8 x3A;             /* 0x3A */
    u8 _pad3B[7];
    s16 tm[4];          /* 0x42 hire (helper cat) per-slot timers */
    struct {
        u8 a;
        u8 b;
    } st[4];            /* 0x4A hire slot states */
    struct {
        u16 a;
        u16 b;
    } ang[4];           /* 0x52 hire slot angles */
    s16 cnt[4];         /* 0x62 */
    s8 tmr[4];          /* 0x6A */
} EM08W;

typedef struct HIRE_E {
    u16 t;
    u16 v;
} HIRE_E;



extern GAME_W game_w;


void Eft19_set(EMW *, int, int);
void eft09_set(EMW *);
void Eft20_set(f32, EMW *, int, int);
void shell01_set(EMW *, int);
s16 em_hp_vital_set2(EMW *, s16, s16);
#ifdef __MWERKS__
int em_act_search(void *);
#else
unsigned short em_act_search(void *);   /* the real return type (tools/check_kr_returns.py) */
#endif
void em_char_set(EMW *, int, int, int);
void em_char_set2();
void em_char_set2();
void em_act_set(EMW *, int, u16);
int em_frame_check(EMW *, f32, int);
int em_frame_check2(EMW *, int, f32);
u16 Em_Calc_angY(f32 *, f32 *);
void Em_set_quake_sub(EMW *, int);
void Em_se_req2(EMW *, int, int, f32 *, int, int);
void flmatGetTrans(f32 *, void *);
void em_hp_add(EMW *, s16);
void em_range_set(EMW *, s8);
void em_search_data_set(EMW *, u8);
void em_thirst_add(EMW *, s32);
void em_thirst_end(EMW *);
void em_hungry_add(EMW *, s32);
void em_niku_eat_set(EMW *);
void Em_Suimin_Start(EMW *);
void Em_Sleep_Start(EMW *);
void em_hinshi_end(EMW *);
int em_sleep_hp_add(EMW *, s16, s16, s16);
void cmd_target_kind_set(EMW *, f32 *);
void target_kind_set(EMW *, f32 *);
void Em_Sleep2_Start(EMW *);
void Em_Sleep2_End(EMW *);
void Em_Sleep_End(EMW *);
void Em_Mahi_End(EMW *);
void em_suimin_end(EMW *);
void em_hungry_end(EMW *);
void em_sleep_eff_set(EMW *, int, f32 *, f32);
void mot_miration_ret(EMW *, f32 *);
void em_rate_clear(EMW *);
void em_rate_clear_g(EMW *);
u16 senkai_target(EMW *);
void speed_add(EMW *, s32 *);
void speed_add_g(EMW *, s32 *);
void xang_calc_target(EMW *, int *, f32, f32);
void xang_calc_pl(EMW *, int *, f32, f32);
f32 CalcDistanceXZ(f32 *, f32 *);
void NextStage_Dir_Set(EMW *, f32 *);
void Em_Next_Stage_Pos();
int AreaFieldInCheck(u8, f32 *);
void WyvernAreaMove(PLW *);
typedef struct FLYNEED {
    u8 _pad00[0x14];
    s32 x14;
} FLYNEED;
extern FLYNEED *em_thirst_tbl[];
extern FLYNEED *em_hungry_tbl[];
typedef struct STAGE_DATA {
    u8 _pad00[0x10];
    f32 width;          /* 0x10 */
    f32 depth;          /* 0x14 */
    f32 floor_y;        /* 0x18 */
} STAGE_DATA;
typedef f32 (*EM_POSP)[3];
STAGE_DATA *Stage_data_get(stg_t);
EM_POSP gp_ptr_ck(EMW *em, EM_STG_POS *p);
void em_area_move_init(EMW *);
void get_joint_pos_em(EMW *, int, f32 *);
void eft11_set(EMW *, f32 *, int);
int em_pl_pos_set(EMW *, u8, f32 *);
f32 flvecCalcDistance(f32 *, f32 *);
void Eft17_set(EMW *, int, int, int);
void Shell08_set_ang(EMW *, s16, u8, u8, u16, u16);
int ran_suu();
void em_action_timer_calc(EMW *, int);
f32 flSqrt(f32);
void SetVector(f32 *, f32, f32, f32);
void senkai_player(EMW *);
s8 smell_search(EMW *, int, f32 *);
void ground_point_search(EMW *);
void xang_set_pl(EMW *, int, f32);
int Pl_stg_ck_tw(EMW *, PLW *);
int em_target_pl_samestage_ck(EMW *);
void World_calc2(u8, f32 *, f32 *);
void em_cmd_reset(EMW *);
void Quest_enemy_hagi_set(EMW *, int);
void Em_Sleep_Flag_Ck(EMW *);
void em_ana_loop_cnt_set(EMW *);
void em_mahi_eff_set(EMW *, int);
void em_tail_off_sub(EMW *);
void wyvern_kill_cnt_up(void *, int);
extern EMW em_work[];
#ifdef __MWERKS__
int em08_fly_adjy2(EMW *);
#else
unsigned char em08_fly_adjy2(EMW *);   /* the real return type (tools/check_kr_returns.py) */
#endif
void em08_fly_adjy2_init(EMW *, int);
void Eft08_set(f32 *, int, int, f32);
void shell21_set(EMW *, int);
void shell23_set(EMW *, int);
void vib_set_pl(PLW *, int);
int Code_Make(int, int, int, int);
extern u16 hire_down_angx_003887E8[4];
extern s16 hire_start_timer_tbl0_003887C8[4];
extern s16 hire_start_timer_tbl1_003887D0[4];
extern s16 hire_remove_timer_tbl0_003887D8[4];
extern s16 hire_remove_timer_tbl1_003887E0[4];
extern HIRE_E *hire_normal_add_tbl_00659250[4];
extern HIRE_E *hire_down_add_tbl_00659300[4];
void em08_effect_move(EMW *em);
void hire_req_set_005A6F90(EMW *em, EM08W *w, u8 req);
void atk_shell_set(EMW *em, int no);
void em08_vib_set(EMW *em);
void ground_land_eff_set_005A7050(EMW *em);
void swim_eff_set_005A7070(f32 scale, EMW *em);
void swim_eff_set2_005A7120(f32 scale, EMW *em);
void em21_target_ang_calc(EMW *em, int arg1);
void em08_uvmove(EMW *em);
void sound_call_sub_005A3CA0(EMW *em, int se, int joint);
void sound_call_005A3D10(EMW *em, int frame, int se, int joint);
void quake_call_005A3DB0(EMW *em, int frame, int v);
void move_default_005A3E00(EMW *em);
void ef_move_sub_005A3E50(EMW *em, EM08W *w);

extern s16 em08_stay_timer_tbl[];
extern s16 em08_runaway_timer_tbl[];
void em08_act_set(EMW *em, int kind, u16 no, u16 arg);
void em08_to_normal(EMW *em);
void em08_to_swim(EMW *em);
int em08_act_sub(EMW *em, int arg1);
void em08_main_sub(EMW *em, EM08W *w);
void Quest_enemy_capture();
void Em_Mode_Chg(EMW *, int, int);
void Quest_enemy_die(EMW *);
void Em_hagi_point_set(EMW *, int);
int Em_hagi_point_cnt_ck(EMW *);
void cpRotMatrixYXZ2(s32 *, FLMAT *);
void Eft13_set_em(EMW *, int, int);
int Event_flag_ck(int);
int em_mode_timer_sub(EMW *);
void em_no_floor_ck(EMW *);
void em_hinshi_ck(EMW *, f32);
void em_egg_ck(EMW *);
void em_thirst_ck(EMW *);
void em_hungry_ck(EMW *);
void em_sleep_ck(EMW *);
u8 Em_Dmg_Sys(EMW *, u8 *);
void em_mahi_dmg_timer_set(EMW *);
void em_sleep_dmg_timer_set(EMW *);
void em_sleep2_dmg_timer_set(EMW *);
int em_hokaku_ck(EMW *, f32);
void em_ikari_add(EMW *, s16);
void em_cmd_ck(EMW *);
void em_dur_set(EMW *, int);
void Eft13_set_em_scl(EMW *, int, f32, int);
void Eft15_set3(EMW *, int, f32, int);
int em_frame_check3(EMW *, int, f32, f32);

extern s8 hagi_tbl_003886B0[3][2];
extern f32 hagi_r_tbl_00657788[3];
void get_joint_pos_em(EMW *, int, f32 *);
f32 *get_joint_wmat_em(EMW *, int);
void flvecApplyMat33(f32 *, f32 *, f32 *);
void Ext_pick_point_st(int, int);
int Ext_pick_point_set(STIEM *, f32 *);
void Ext_pick_point_pos(int, f32 *);
int Ext_pick_point_cnt_ck(int);
void Ext_pick_point_clr(int);
int softdip_ck(int);
void eft01_set(PLW *, int);
void em_uvmove(EMW *em);
void net_send_em(EMW *, int, int);
int Quest_clear_ck(int);
void RedDragonEscapeCamera(EMW *);
void Eft02_set3(f32, EMW *, int, int, int, f32 *);
void Eft13_set_pos2(f32, EMW *, f32 *, int);
void Eft10_set(f32, EMW *, int, int);
void Shell22_set3(EMW *, int, int);
void shell05_set4(EMW *, int, int);
void bridge_eff_set(EMW *);
void toride_eff_set(EMW *);







#define EM08_TURN(em, tgt)                                                \
    do {                                                                  \
        int d;                                                            \
        d = (u16)((u16)(tgt) - (em)->ang[1]);                             \
        if (d <= 0x8000) {                                                \
            if (d <= 0x3F) {                                              \
                (em)->ang[1] += d;                                        \
            } else {                                                      \
                (em)->ang[1] += 0x40;                                     \
            }                                                             \
        } else if (d > 0xFFC0) {                                          \
            (em)->ang[1] += d;                                            \
        } else {                                                          \
            (em)->ang[1] -= 0x40;                                         \
        }                                                                 \
    } while (0)

#define EM08_TURNN(em, tgt, st)                                           \
    do {                                                                  \
        int d;                                                            \
        d = (u16)((u16)(tgt) - (em)->ang[1]);                             \
        if (d <= 0x8000) {                                                \
            if (d < (st)) {                                               \
                (em)->ang[1] += d;                                        \
            } else {                                                      \
                (em)->ang[1] += (st);                                     \
            }                                                             \
        } else if (d > 0x10000 - (st)) {                                  \
            (em)->ang[1] += d;                                            \
        } else {                                                          \
            (em)->ang[1] -= (st);                                         \
        }                                                                 \
    } while (0)





































































































#define UV_RESET(i)       \
    do {                  \
        uv[i][0] = 0.0f;  \
        uv[i][1] = 0.0f;  \
        tm[i] = 0xFFFF;   \
        ty[i] = 0xFF;     \
    } while (0)

#define UVR(i) \
    do { \
        em->uv[i][0] = 0.0f; \
        em->uv[i][1] = 0.0f; \
        em->uvtm[i] = 0xFFFF; \
        em->uvty[i] = 0xFF; \
    } while (0)



















void em08_init(EMW *em) {
#ifdef MHG_PS2
    /* G: init-time char set, both part resets, hit points from the vital table, stage timer lists, hire slots cleared */
    EM08W *w = (EM08W *)em->ex;
    u8 t;

    game_func_00549FE0(em, 1, 0, 0);
    sub_main_func_004DC5D0(em, 3);
    sub_main_func_004DC5D0(em, 4);
    if (quest_w.no == 0) {
        em->ang[1] = 0x8000;
        switch (game_w.stage) {
        case 0x36:
            em->pos[0] = 6000.0f + (1500.0f * (f32)(u32)em->x13);
            em->pos[1] = 0.0f;
            em->pos[2] = 10000.0f;
            em->ang[1] = 0x4000;
            em->x388 = 4;
            em08_act_set(em, 2, 0, 0);
            break;
        default:
            em->pos[0] = 5000.0f + (1500.0f * (f32)(u32)em->x13);
            em->pos[1] = 0.0f;
            em->pos[2] = 9000.0f;
            em->x388 = 0;
            em08_act_set(em, 2, 0, 0);
            break;
        }
    } else {
        switch (game_w.stage) {
        case 0x36:
            em->x388 = 4;
            em08_act_set(em, 2, 0, 0);
            break;
        case 0x2D:
            em->x388 = 4;
            em08_act_set(em, 2, 0, 0);
            break;
        default:
            em->x388 = 4;
            em08_act_set(em, 2, 0, 0);
            break;
        }
    }
    w->x10 = 0;
    em->x839 = 1;
    em->x88B = 1;
    em->x792 = em->x302 = game_func_005499A0(em, 0);
    if (em->kind == 8) {
        em->x765 = 1;
    } else {
        em->x8C3 = 0;
        em->x765 = 0;
    }
    em->x8C2 = 0;
    em->x56A = 0;
    game_func_0054A1D0(em, em08_stay_tm_g);
    game_func_0054A230(em, em08_runaway_tm_g);
    w->dang = 0x4000;
    w->x28 = 0x100;
    w->x2C = 0x200;
    w->x30 = 0x100;
    w->x18 = 0x2000;
    w->x14 = 0;
    w->x38 = 0;
    w->x39 = 0;
    w->x3A = 0;
    w->xF = 0;
    for (t = 0; t < 4; t++) {
        w->tm[t] = 0;
        w->st[t].a = 0;
        w->st[t].b = 0;
        w->ang[t].a = 0;
        w->ang[t].b = 0;
    }
    if (em->kind == 8) {
        em->x7E0 = 450.0f;
    } else {
        em->x7E0 = 250.0f;
    }
    t = em->x948 & 1;
    em->x948 = t;
    if (t == 0 && em->kind != 0x27 && em->kind != 0x14) {
        switch (em->kind) {
        case 1:
        case 0x2A:
        case 0x25:
        case 6:
        case 0x26:
        case 8:
        case 0xB:
        case 0x29:
        case 0x31:
        case 0xF:
        case 0x2D:
        case 0xE:
        case 0x2B:
        case 0x11:
        case 0x2F:
        case 0x15:
        case 0x2E:
        case 0x16:
        case 0x30:
        case 0x22:
            em->ex[0xA3] = 0;
            eft09_set(em);
            break;
        }
    }
}
#else
    EM08W *w = (EM08W *)em->ex;
    u8 t;

    em_char_set(em, 1, 0, 0);
    if (quest_w.no == 0) {
        em->ang[1] = 0x8000;
        switch (game_w.stage) {
        case 0x36:
            em->pos[0] = 6000.0f + (1500.0f * (f32)(u32)em->x13);
            em->pos[1] = 0.0f;
            em->pos[2] = 10000.0f;
            em->ang[1] = 0x4000;
            em->x388 = 4;
            em08_act_set(em, 2, 0, 0);
            break;
        default:
            em->pos[0] = 5000.0f + (1500.0f * (f32)(u32)em->x13);
            em->pos[1] = 0.0f;
            em->pos[2] = 9000.0f;
            em->x388 = 0;
            em08_act_set(em, 2, 0, 0);
            break;
        }
    } else {
        switch (game_w.stage) {
        case 0x36:
            em->x388 = 4;
            em08_act_set(em, 2, 0, 0);
            break;
        case 0x2D:
            em->x388 = 4;
            em08_act_set(em, 2, 0, 0);
            break;
        default:
            em->x388 = 4;
            em08_act_set(em, 2, 0, 0);
            break;
        }
    }
    w->x10 = 0;
    em->x839 = 1;
    em->x88B = 1;
    if (em->kind == 8) {
        em->x765 = 1;
        em->x792 = em->x302 = em_hp_vital_set2(em, 0x578, 0x258);
    } else {
        em->x8C3 = 0;
        em->x765 = 0;
        em->x792 = em->x302 = em_hp_vital_set2(em, 0x8C, 0x64);
    }
    em->x8C2 = 0;
    em->x56A = 0;
    em->stay_tm = em08_stay_timer_tbl[em->stg];
    em->runaway_tm = em08_runaway_timer_tbl[em->stg];
    w->dang = 0x4000;
    w->x28 = 0x100;
    w->x2C = 0x200;
    w->x30 = 0x100;
    w->x18 = 0x2000;
    w->x14 = 0;
    w->x38 = 0;
    w->x39 = 0;
    w->x3A = 0;
    if (em->kind == 8) {
        em->x7E0 = 450.0f;
    } else {
        em->x7E0 = 250.0f;
    }
    t = em->x948 & 1;
    em->x948 = t;
    if (t == 0 && em->kind != 0x14) {
        switch (em->kind) {
        case 1:
        case 6:
        case 8:
        case 0xB:
        case 0xF:
        case 0xE:
        case 0x11:
        case 0x15:
        case 0x16:
        case 0x22:
            em->ex[0xA3] = 0;
            eft09_set(em);
            break;
        }
    }
}
#endif
