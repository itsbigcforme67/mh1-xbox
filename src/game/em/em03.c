/* em03 - game.bin 0x005873D0-0x0058B84C. Per-monster AI for monster kind 3
 * (setup, main loop with the damage system, action steps, move states,
 * damage and death, sound/effect script). Names of the steps follow the
 * split (em_act00, em_move00...). em33.c is the same code for monster 33.
 * Field meanings are mostly guesses. Every function matches. */
int Event_flag_ck(int);
#include "g_alias.h"
#include "em.h"
#include "game.h"
#include "fl.h"
#include "pl.h"

/* Per-monster work at EMW+0x444. */
typedef struct EM03W {
    u8 eff;             /* 0x00 em03_effect_move step */
    u8 _pad01[5];
    s16 anim;           /* 0x06 animation the sound/effect script follows */
    s32 spd[3];         /* 0x08 speed handed to speed_add_g ([1] = angle) */
    f32 x14;            /* 0x14 time left (counted down by the motion step) */
    u8 x18;             /* 0x18 non-zero: turn toward the target */
#ifdef MHG_PS2
    u8 x19;             /* 0x19 G: 1 when the monster started angry (x95B) */
#endif
} EM03W;

#ifdef VERSION_MH2
#include "mh2_layouts.h"
#else
typedef struct QUEST_W {
    u8 _pad00[8];
#ifdef MHG_PS2
    u16 x08;            /* 0x08 quest number (u16 in G) */
#else
    qno_t x08;            /* 0x08 quest number (0: free play) */
#endif
} QUEST_W;

#endif

extern QUEST_W quest_w;
extern GAME_W game_w;
extern EMW em_work[];
extern u8 em_boss_tbl[];

void em_char_set(EMW *, int, int, int);
void em_act_set(EMW *, int, u16);
s16 em_hp_vital_set(EMW *, s16);
void em_dur_init(EMW *);
u32 ran_suu(int);
int em_mode_timer_sub(EMW *);
void em_cmd_reset(EMW *);
int Pl_stg_ck_tw(EMW *, PLW *);
void em_escape_mind_set(EMW *, u8, u8);
u8 Em_Dmg_Sys(EMW *, u8 *);
void em_mahi_dmg_timer_set(EMW *);
void em_sleep_dmg_timer_set(EMW *);
void Em_Sleep_End(EMW *);
u8 Em_Smoke_Ck(EMW *);
void em_cmd_ck(EMW *);
void em03_move_sub(EMW *em);
void em03_act_set(EMW *em, int kind, u16 no, u16 arg);
void em03_to_normal(EMW *em);
void em03_char_set(EMW *em, int no, int a, int b);
void Em_Sleep_Start(EMW *);
int em_frame_check(EMW *, int, f32);
void Em_Mahi_End(EMW *);
u16 Em_Calc_angY(f32 *, f32 *);
int em09_dir_calc(s32 *, s32 *, int);
void cpRotMatrix(s32 *, f32 (*)[4]);
void mot_miration_ret(EMW *, f32 *);
int em_frame_check2(EMW *, f32, int);
void em_rate_clear(EMW *);
void speed_add_g(EMW *, s32 *);
void GetGroundHitArea(EMW *, f32 *, f32 *);
void Eft04_set_time(EMW *, int, int, f32);
void Shell08_set_ang(EMW *, s16, u8, u8, u16, u16);
void Em_Mahi_Start(EMW *);
void em_cdm_act_flag_ck(EMW *);
f32 CalcDistanceXZ(f32 *, f32 *);
void em_act_set2(EMW *, int, u16, u16);
void em_sleep_eff_set(EMW *, int, f32 *, f32);
int Code_Make(int, int, int, int);
void shell02_set(EMW *, int);
void Eft13_set_em_scl(EMW *, int, f32, int);
void em_char_set2(EMW *, int, int, int, int);
void flmatGetTrans(f32 *, void *);
void Em_se_req2(EMW *, int, int, f32 *, int, int);
void Em_Mode_Chg(EMW *, int, int);
void Quest_enemy_die(EMW *);
void Em_hagi_point_set(EMW *, int);
int Em_hagi_point_cnt_ck(EMW *);
void Em_hagi_point_clr(EMW *);
int Quest_enemy_revival_ck(EMW *);
void Quest_enemy_revival_set(EMW *);
void em_status_init(EMW *);
void Quest_enemy_escape(EMW *);
void em03_init(EMW *);
void em_mahi_eff_set(EMW *, int);

#ifdef MHG_PS2
void game_func_005B6A30(EMW *em);
void em03_dmg02_g(EMW *em, EM03W *w, int kind);
#ifdef MHG_PS2
void game_func_00549FE0(EMW *em, int no, int a, int b);
int game_func_005499A0(EMW *em, s16 no);
void sub_main_func_004E92D0(EMW *em);
int Event_flag_ck(int);
void em16_act_set(EMW *em, int kind, u16 no, u16 arg);
#endif
#endif

#if !defined(G_PART) || G_PART == 11
void em03_init(EMW *em) {
#ifdef MHG_PS2
    EM03W *w = (EM03W *)em->ex;
#endif

    if (quest_w.x08 == 0) {
        switch (game_w.stage) {
        case 0xF:
            em->pos[0] = 9500.0f + 150.0f * (f32)(s32)((u32)em->x13 >> 3);
            em->pos[1] = 0.0f;
            em->pos[2] = 9200.0f + 150.0f * (f32)(em->x13 & 7);
            break;
        case 0x10:
            em->pos[0] = 6000.0f + 150.0f * (f32)(s32)((u32)em->x13 >> 3);
            em->pos[1] = 0.0f;
            em->pos[2] = 7000.0f + 150.0f * (f32)(em->x13 & 7);
            break;
        case 0x13:
            em->pos[0] = 11000.0f + 150.0f * (f32)(s32)((u32)em->x13 >> 3);
            em->pos[1] = 0.0f;
            em->pos[2] = 10000.0f + 150.0f * (f32)(em->x13 & 7);
            break;
        case 0x25:
            em->pos[0] = 9500.0f + 150.0f * (f32)(s32)((u32)em->x13 >> 3);
            em->pos[1] = 0.0f;
            em->pos[2] = 10000.0f + 150.0f * (f32)(em->x13 & 7);
            break;
        default:
            em->pos[0] = 5000.0f - 80.0f * (f32)(u32)em->x13;
            em->pos[1] = 0.0f;
            em->pos[2] = 5000.0f - 80.0f * (f32)(u32)em->x13;
            break;
        }
    }
    em->x88B = 1;
    em->x388 = 0;
    em->act_spd = 1.0f;
    if (em->kind == 3) {
        em->x8C3 = 0;
        if (quest_w.x08 == 0) {
            em->x11 = (u16)ran_suu(1) & 1;
            em->x11 = 0;
        } else {
            em->x11 = em->type;
        }
#ifdef MHG_PS2      /* G: hit points from the vital table, size scale, init-time char set */
        em->x792 = em->x302 = game_func_005499A0(em, 0);
        if (em->x11 != 0) {
            em->x792 = em->x302 = game_func_005499A0(em, 1);
            em->scale[0] *= 0.85f;
            em->scale[1] *= 0.85f;
            em->scale[2] *= 0.85f;
        }
        em->base_scale = em->scale[0];
    }
    sub_main_func_004E92D0(em);
    game_func_00549FE0(em, 1, 0, 0);
    if (em->x11 != 0) {
        em_char_set2(em, 0x4B1, 0, 0, 1);
    }
    em_dur_init(em);
    em_act_set(em, 0, 1);
    switch (em->x95B) {
    case 1:
        w->x19 = 1;
        break;
    default:
        w->x19 = 0;
        break;
    }
#else
        em->x792 = em->x302 = em_hp_vital_set(em, 0x30);
        if (em->x11 != 0) {
            em->x792 = em->x302 = em_hp_vital_set(em, 0x30);
            em->scale[0] *= 0.85f;
            em->scale[1] *= 0.85f;
            em->scale[2] *= 0.85f;
        }
    }
    em03_char_set(em, 1, 0, 0);
    em_dur_init(em);
    em_act_set(em, 0, 1);
#endif
}
#endif

#define EM03_HAGI0(em) ((em)->hagi[0].hp)

#if !defined(G_PART) || G_PART == 12
void em03_main(EMW *em) {
#ifdef MHG_PS2
    EM03W *w = (EM03W *)em->ex;
#endif
    u8 dmg[4];
    u8 b = 0;
    u8 c = 0;
    u8 a = 0;
    s16 i;
    EMW *p = em_work;
    s8 pn;

    if (em_mode_timer_sub(em)) {
        em_cmd_reset(em);
        for (pn = 0; pn < game_w.pl_num; pn++) {
            if (em->stg == ((PLW *)player_work)[pn].stg) {
                break;
            }
            if (pn == game_w.pl_num - 1) {
                em->x839 = 1;
            }
        }
    }
    if (em->x889 != 1 && em->mode != 6) {
        for (i = 0; i < 20; i++, p++) {
            if (p->be_flag && p->x01 && (u8)Pl_stg_ck_tw(em, (PLW *)p)) {
                if (em_boss_tbl[p->kind]) {
                    if (p->x888 == 1) {
                        b = 1;
                        break;
                    }
                    if (p->x888 == 0) {
                        a = 1;
                    }
                }
                if (p->type == 0 && p->mode == 6) {
                    c = 1;
                }
            }
        }
        if ((b & 0xFF) || ((a & 0xFF) && (c & 0xFF))) {
            em_escape_mind_set(em, 1, 0x90);
            em_cmd_reset(em);
            em->x839 = 1;
        }
    }
    switch (Em_Dmg_Sys(em, dmg)) {
    case 0:
    case 3:
    case 4:
    case 5:
    case 7:
    case 9:
    case 11:
        break;
    case 1:
    case 2:
        em_act_set(em, 5, 0);
        break;
    case 6:
        em_mahi_dmg_timer_set(em);
        em03_act_set(em, 4, 3, 2);
        break;
    case 8:
        em_sleep_dmg_timer_set(em);
        em03_act_set(em, 0, 8, 2);
        break;
    case 10:
#ifndef MHG_PS2     /* G: no wake-up here */
        em->x88B = 1;
        Em_Sleep_End(em);
#endif
        em03_act_set(em, 4, 2, 2);
        break;
    case 12:
    case 13: {
        s32 d = (u16)em->dm_ang - em->ang[1];

        if ((u16)(d - 0x4000) < 0x8000 && EM03_HAGI0(em) > 0 && em->x388 == 0) {
            if ((u16)d < 0x8000) {
                em_act_set(em, 4, 0);
            } else {
                em_act_set(em, 4, 1);
            }
        } else {
            em_act_set(em, 4, 2);
        }
        break;
    }
    case 14:
        if (em->x388 == 0) {
            s32 d = (u16)(em->dm_ang - em->ang[1]);

            em->x839 = 0;
            if (d < 0x8000) {
                em_act_set(em, 4, 0);
            } else {
                em_act_set(em, 4, 1);
            }
        }
        break;
    }
    if (em->x889 != 1 && Em_Smoke_Ck(em) == 1) {
        em_escape_mind_set(em, 2, 0x90);
        em_cmd_reset(em);
        em->x839 = 1;
    }
#ifdef MHG_PS2      /* G: quest 10008 on stage 0x26, before event 0x15: scripted acts */
    switch (quest_w.x08) {
    case 10008:
        if (em->stg == 0x26 && !Event_flag_ck(0x15)) {
            if (game_w.info_stop == 1 && em->mode != 6) {
                if (w->x19 == 0) {
                    em16_act_set(em, 6, 2, 0);
                } else {
                    em16_act_set(em, 6, 1, 0);
                }
            }
            break;
        }
    default:
        if (em->x839 != 0) {
            em_cmd_ck(em);
            em->x839 = 0;
        }
        break;
    }
#else
#if defined(VERSION_MHG) && !defined(__MWERKS__)
    /* G (game 0x5B3FA0, written from the asm; agent D, 21 Oct 2026): its scene in quest 10008 (G calls the act set at
     * game 0x612FC0, which is MH1's em16_act_set unchanged) */
    if ((u16)quest_w.x08 == 10008 && em->stg == 38 && Event_flag_ck(21) == 0) {
        void em16_act_set(EMW *, int, int, int);
        if (game_w.info_stop == 1 && em->mode != 6)
            em16_act_set(em, 6, ((u8 *)em + 0x444)[25] == 0 ? 2 : 1, 0);
    } else
#endif
    if (em->x839 != 0) {
        em_cmd_ck(em);
        em->x839 = 0;
    }
#endif
    em03_move_sub(em);
    if (em->x6FF != 0) {
        em03_move_sub(em);
        em->x6FF = 0;
    }
}
#endif

#if !defined(G_PART)
static void em_act00(EMW *em, EM03W *w) {
}
#endif

#if !defined(G_PART)
static void em_act01(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 1, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_act02(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 2, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_act03(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 3, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_act04(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 4, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_act05(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 5, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_act06(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 6, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_act07(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em->horm_ang = (u16)Em_Calc_angY(em->pos, em->tgt_pos);
        if ((u16)(em->horm_ang - em->ang[1]) < 0x8001) {
            em03_char_set(em, 7, 0, 0);
        } else {
            em03_char_set(em, 8, 0, 0);
        }
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_act08(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em->x88B = 0;
        Em_Sleep_Start(em);
        em_char_set(em, 65, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em_char_set(em, 67, 0, 0);
        }
        break;
    case 2:
        if (--em->work08 <= 0) {
            em->x05++;
            em_act_set(em, 0, 9);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_act09(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em->x88B = 1;
        Em_Sleep_End(em);
        em_char_set(em, 64, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_act10(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em_char_set(em, 69, 0, 0);
        Em_Mahi_End(em);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x8BD = 0;
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_act11(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 38, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 1
static void em_move00_00588180(EMW *em, EM03W *w) {
    em->mode_old = em->mode;
    em->x15_old = em->x15;
    switch (em->x15) {
    case 0: em_act00(em, w); break;
    case 1: em_act01(em, w); break;
    case 2: em_act02(em, w); break;
    case 3: em_act03(em, w); break;
    case 4: em_act04(em, w); break;
    case 5: em_act05(em, w); break;
    case 6: em_act06(em, w); break;
    case 7: em_act07(em, w); break;
    case 8: em_act08(em, w); break;
    case 9: em_act09(em, w); break;
    case 10: em_act10(em, w); break;
    case 11: em_act11(em, w); break;
    }
}
#endif

#if !defined(G_PART)
static void em_mv00(EMW *em) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em->horm_ang = (u16)Em_Calc_angY(em->pos, em->tgt_pos);
        em03_char_set(em, 9, 0, 0);
        break;
    case 1:
        if (em09_dir_calc(&em->ang[1], &em->horm_ang, 0x100) < 0x100) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
    cpRotMatrix(em->ang, em->mat);
}
#endif

/* Turn toward the target by at most 0x40 per frame. */
#define EM03_TURN(em) \
    do { \
        int d; \
        d = (u16)((u16)Em_Calc_angY((em)->pos, (em)->tgt_pos) - (em)->ang[1]); \
        if (d <= 0x8000) { \
            if (d <= 0x3F) { \
                (em)->ang[1] += d; \
            } else { \
                (em)->ang[1] += 0x40; \
            } \
        } else if (d > 0xFFC0) { \
            (em)->ang[1] += d; \
        } else { \
            (em)->ang[1] -= 0x40; \
        } \
    } while (0)

#if !defined(G_PART) || G_PART == 2
static void em_mv01_00588350(EMW *em, EM03W *w) {
    f32 mv[4];

    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 9, 0, 0);
        break;
    case 1:
        if (w->x18) {
            EM03_TURN(em);
        }
        mot_miration_ret(em, mv);
        w->x14 = w->x14 - mv[2];
        if (w->x14 <= 0.0f) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 2
static void em_mv02_00588480(EMW *em, EM03W *w, int mode) {
    f32 mv[4];

    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 10, 0, 0);
        break;
    case 1:
        if (w->x18) {
            EM03_TURN(em);
        }
        mot_miration_ret(em, mv);
        w->x14 = w->x14 - mv[2];
        if (w->x14 <= 0.0f && em->x194 == 0) {
            em->x05++;
            em03_char_set(em, 14, 4, 0);
        }
        break;
    case 2:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 2
static void em_mv03_005885F0(EMW *em, EM03W *w, int mode) {
    f32 mv[4];

    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 11, 0, 0);
        break;
    case 1:
        if (w->x18) {
            EM03_TURN(em);
        }
        mot_miration_ret(em, mv);
        w->x14 = w->x14 - mv[2];
        if (w->x14 <= 0.0f && em->x194 == 0) {
            em->x05++;
            em03_char_set(em, 14, 4, 0);
        }
        break;
    case 2:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_mv04(EMW *em) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 12, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_char_set(em, 14, 0, 26);
        }
        break;
    case 2:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_mv05(EMW *em) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 13, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_char_set(em, 14, 0, 26);
        }
        break;
    case 2:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_mv06(EMW *em) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 15, 0, 0);
        break;
    case 1:
        if (em->x1C4 == 0) {
            em->ang[1] = em->ang[1] + 0x888;
            if (em_frame_check2(em, 30.0f, 0)) {
                em->x05++;
                em->ang[1] = em->ang[1] + 8;
            }
        }
        break;
    case 2:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_mv07(EMW *em) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 22, 0, 0);
        break;
    case 1:
        if (em->x1C4 == 0) {
            em->ang[1] = em->ang[1] - 0x888;
            if (em_frame_check2(em, 30.0f, 0)) {
                em->x05++;
                em->ang[1] = em->ang[1] - 8;
            }
        }
        break;
    case 2:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_mv08(EMW *em) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 18, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_mv11(EMW *em) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 12, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_char_set(em, 13, 0, 0);
        }
        break;
    case 2:
        if (em->x194 == 0) {
            em->x05++;
            em03_char_set(em, 12, 0, 0);
        }
        break;
    case 3:
        if (em->x194 == 0) {
            em->x05++;
            em03_char_set(em, 13, 0, 0);
        }
        break;
    case 4:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_mv12(EMW *em) {
    s32 spd;
    f32 fr;
    u32 d;
    u32 dd;
    u32 h;
    u32 ang;

    switch (em->x05) {
    case 0:
        em->x05++;
        em->x388 = 0;
        em->x3F4 = 0;
        em->horm_ang = (u16)Em_Calc_angY(em->pos, em->tgt_pos);
        d = (u16)(em->horm_ang - em->ang[1]);
        if (d <= 0x3000 || d >= 0xD000) {
            em03_char_set(em, 18, 0, 0);
        } else if (d >= 0x8000) {
            em03_char_set(em, 22, 0, 0);
        } else {
            em03_char_set(em, 15, 0, 0);
        }
        break;
    case 1:
        if (em->x1C4 == 0) {
            if (em->char0 == 0x3FA) {
                fr = 26.0f;
                spd = 0x4000 / (u32)(fr / 2.0f);
            } else {
                fr = 30.0f;
                spd = 0x8000 / (u32)(fr / 2.0f);
            }
            ang = em->ang[1];
            h = em->horm_ang;
            dd = (u16)(h - (u16)ang);
            if ((u16)(dd + spd) < (u32)spd * 2) {
                em->ang[1] = h;
            } else if (dd < 0x8000) {
                em->ang[1] = (u16)(ang + spd);
            } else {
                em->ang[1] = (u16)(ang - spd);
            }
            if (em_frame_check2(em, fr, 0)) {
                em->x05++;
            }
        }
        break;
    case 2:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_mv13(EMW *em, EM03W *w) {
    u8 f = 0;

    switch (em->x05) {
    case 0:
        em->x05++;
        em->x388 = 0;
        em_char_set(em, 20, 0, 0);
        em_rate_clear(em);
        em->adj_y = 75.0f;
        em->x3C0[1] = -10.0f;
        em->adj_z = 50.0f;
        w->spd[0] = 0;
        w->spd[2] = 0;
        break;
    case 1:
        if (em_frame_check2(em, 26.0f, 0)) {
            em->x388 = 2;
            w->spd[1] = em->ang[1];
            f = 1;
            speed_add_g(em, w->spd);
        }
        if (em_frame_check2(em, 36.0f, 0)) {
            em->act_spd = 0.0f;
        }
        GetGroundHitArea(em, em->pos, &em->x5AC);
        if (f) {
            if (em->pos[1] <= em->x5AC) {
                em->x05++;
                em->x388 = 0;
                em->pos[1] = em->x5AC;
                em->act_spd = 1.0f;
            }
        }
        break;
    case 2:
        if (em_frame_check2(em, 44.0f, 0)) {
            em->x05++;
            em_char_set(em, 14, 4, 10);
        }
        break;
    case 3:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 3
static void em_move01_00589040(EMW *em, EM03W *w) {
    em->mode_old = em->mode;
    em->x15_old = em->x15;
    switch (em->x15) {
    case 0: em_mv00(em); break;
    case 1: em_mv01_00588350(em, w); break;
    case 2: em_mv02_00588480(em, w, 0); break;
    case 3: em_mv03_005885F0(em, w, 0); break;
    case 4: em_mv04(em); break;
    case 5: em_mv05(em); break;
    case 6: em_mv06(em); break;
    case 7: em_mv07(em); break;
    case 8: em_mv08(em); break;
    case 9: em_mv02_00588480(em, w, 1); break;
    case 10: em_mv03_005885F0(em, w, 1); break;
    case 11: em_mv11(em); break;
    case 12: em_mv12(em); break;
    case 13: em_mv13(em, w); break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 3
static void em_atk00_00589170(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        if (em->kind == 3) {
            em03_char_set(em, 16, 0, 0);
        } else {
            em03_char_set(em, 38, 0, 0);
        }
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_atk01(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 17, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_char_set(em, 14, 0, 26);
        }
        break;
    case 2:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_atk02(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 20, 0, 0);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_char_set(em, 24, 0, 8);
        }
        break;
    case 2:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_atk03(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 24, 0, 0);
        Eft04_set_time(em, 8, (int)(90.0f / (2.0f * em->act_spd)), 1.0f);
        break;
    case 1:
        if (em_frame_check(em, 0, 22.0f)) {
            Shell08_set_ang(em, 23, 8, 0, 0, 0);
        }
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_atk04(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 39, 0, 0);
        Eft04_set_time(em, 8, (int)(90.0f / (2.0f * em->act_spd)), 1.0f);
        break;
    case 1:
        if (em_frame_check(em, 0, 90.0f)) {
            Shell08_set_ang(em, 23, 8, 1, 0, 0);
        }
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_atk05(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 39, 0, 0);
        Eft04_set_time(em, 8, (int)(90.0f / (2.0f * em->act_spd)), 1.0f);
        break;
    case 1:
        if (em_frame_check(em, 0, 90.0f)) {
            Shell08_set_ang(em, 23, 8, 2, 0, 0);
        }
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_atk06(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 39, 0, 0);
        Eft04_set_time(em, 8, (int)(90.0f / (2.0f * em->act_spd)), 1.0f);
        break;
    case 1:
        if (em_frame_check(em, 0, 90.0f)) {
            Shell08_set_ang(em, 23, 8, 3, 0, 0);
        }
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_atk07(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 39, 0, 0);
        Eft04_set_time(em, 8, (int)(90.0f / (2.0f * em->act_spd)), 1.0f);
        break;
    case 1:
        if (em_frame_check(em, 0, 90.0f)) {
            Shell08_set_ang(em, 23, 8, 4, 0, 0);
        }
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_atk08(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 39, 0, 0);
        Eft04_set_time(em, 8, (int)(90.0f / (2.0f * em->act_spd)), 1.0f);
        break;
    case 1:
        if (em_frame_check(em, 0, 90.0f)) {
            Shell08_set_ang(em, 23, 8, 5, 0, 0);
        }
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 4
static void em_move03_00589910(EMW *em, EM03W *w) {
    em->mode_old = em->mode;
    em->x15_old = em->x15;
    switch (em->x15) {
    case 0: em_atk00_00589170(em, w); break;
    case 1: em_atk01(em, w); break;
    case 2: em_atk02(em, w); break;
    case 3: em_atk03(em, w); break;
    case 4: em_atk04(em, w); break;
    case 5: em_atk05(em, w); break;
    case 6: em_atk06(em, w); break;
    case 7: em_atk07(em, w); break;
    case 8: em_atk08(em, w); break;
    }
}
#endif

#if !defined(G_PART)
static void em_dmg00(EMW *em) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 60, 0, 0);
        em_cmd_reset(em);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_dmg01(EMW *em) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 61, 0, 0);
        em_cmd_reset(em);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_dmg02(EMW *em, EM03W *w) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 62, 0, 0);
        em_rate_clear(em);
        em->rate_x = 0.0f;
        em->adj_y = 17.0f;
        em->adj_z = -20.0f;
        em->x3C0[1] = -2.38f;
        em->x3C0[2] = 0.11f;
        em->x388 = 2;
        em_cmd_reset(em);
        w->spd[0] = 0;
        w->spd[2] = 0;
        break;
    case 1:
        w->spd[1] = em->ang[1];
        speed_add_g(em, w->spd);
        if (em->adj_z * em->x3C0[2] >= 0.0f) {
            em->x3C0[2] = 0.0f;
        }
        if (em->pos[1] <= em->x5AC) {
            em->x05++;
            em->x388 = 0;
            em03_char_set(em, 63, 0, 0);
            em->work08 = 90;
        }
        break;
    case 2:
        if (--em->work08 <= 0) {
            em->x05++;
            em03_char_set(em, 64, 0, 0);
        }
        break;
    case 3:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_dmg03(EMW *em) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em_char_set(em, 68, 0, 0);
        Em_Mahi_Start(em);
        em->x8BD = 1;
        em_cmd_reset(em);
        break;
    case 1:
        em_mahi_eff_set(em, 2);
        if (--em->work08 <= 0) {
            em->x05++;
            em03_act_set(em, 0, 10, 4);
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_dmg04(EMW *em) {
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 65, 0, 0);
        em_cmd_reset(em);
        break;
    case 1:
        if (em->x194 == 0) {
            em->x05++;
            em03_char_set(em, 64, 0, 0);
        }
        break;
    case 2:
        if (em->x194 == 0) {
            em->x05++;
            em03_to_normal(em);
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 10
static void em_move04_00589E00(EMW *em, EM03W *w) {
    switch (em->x15) {
    case 0: em_dmg00(em); break;
    case 1: em_dmg01(em); break;
#ifdef MHG_PS2
    case 2: em03_dmg02_g(em, w, 0); break;
#else
    case 2: em_dmg02(em, w); break;
#endif
    case 3: em_dmg03(em); break;
    case 4: em_dmg04(em); break;
#ifdef MHG_PS2
    case 5: em03_dmg02_g(em, w, 1); break;     /* G: em_dmg02 takes a kind */
#endif
    }
}
#endif

#if !defined(G_PART) || G_PART == 13
static void em_die00_00589EA0(EMW *em, EM03W *w) {
    em->x40C = 10;
    em->x40E = 10;
    Em_Mode_Chg(em, 0, 0);
    switch (em->x05) {
    case 0:
        em->x05++;
        em03_char_set(em, 62, 0, 0);
#ifdef MHG_PS2      /* G: fall facing away from the hit */
        em->ang[1] = (u16)em->dm_ang + 0x8000;
#endif
        em->act_spd = 1.0f;
        em_rate_clear(em);
        em->rate_x = 0.0f;
        em->adj_y = 17.0f;
        em->adj_z = -23.0f;
        em->x3C0[1] = -3.15f;
        em->x3C0[2] = 0.08f;
        em->x388 = 2;
        Quest_enemy_die(em);
        w->spd[0] = 0;
        w->spd[2] = 0;
        break;
    case 1:
        w->spd[1] = em->ang[1];
        speed_add_g(em, w->spd);
        if (em->adj_z * em->x3C0[2] >= 0.0f) {
            em->x3C0[2] = 0.0f;
        }
        if (em->pos[1] <= em->x5AC) {
            em->x05++;
            em->x388 = 0;
            em03_char_set(em, 63, 0, 0);
        }
        break;
    case 2:
        if (em->x194 == 0) {
            em->x05++;
            em->work08 = 2400;
            em->act_spd = 0.0f;
            Em_hagi_point_set(em, 0);
            em->ex[0x90] = 0;
        }
        break;
    case 3:
        if (--em->work08 <= 0 || Em_hagi_point_cnt_ck(em) <= 0) {
            em->x05++;
            Em_hagi_point_clr(em);
        }
        break;
    case 4:
        em->x798 -= 0.016666668f;
        if (em->x798 <= 0.0f) {
            em->x01 = 0;
            em_act_set(em, 5, 4);
        }
        break;
    }
    if (em->pos[1] < em->x5AC) {
        em->pos[1] = em->x5AC;
    }
}
#endif

#if !defined(G_PART) || G_PART == 5
static void em_die04_0058A0E0(EMW *em) {
    switch (em->x05) {
    case 0:
        if (Quest_enemy_revival_ck(em) == 1) {
            em_status_init(em);
            em03_init(em);
            Quest_enemy_revival_set(em);
            Quest_enemy_escape(em);
        }
        em->x04++;
        em->x01 = 0;
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 5
static void em_die05_0058A160(EMW *em) {
    em->x40C = 5;
    switch (em->x05) {
    case 0:
        em->x05++;
        em->work08 = 100;
        break;
    case 1:
        em->work08--;
        em->x798 = (f32)em->work08 / 100.0f;
        if (em->work08 <= 0) {
            Quest_enemy_escape(em);
            em->x04++;
            em->x01 = 0;
        }
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 5
static void em_move05_0058A210(EMW *em, EM03W *w) {
    switch (em->x15) {
    case 0: em_die00_00589EA0(em, w); break;
    case 4: em_die04_0058A0E0(em); break;
    case 5: em_die05_0058A160(em); break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 5
static void em_demo00_0058A280(EMW *em) {
    switch (em->x05) {
    case 0:
        em->x05++;
        break;
    case 1:
        em->x798 -= 0.016666668f;
        if (em->x798 <= 0.0f) {
            Quest_enemy_escape(em);
            em->x04++;
            em->x01 = 0;
        }
        break;
    }
}
#endif

#if !defined(G_PART)
static void em_move06_0058A310(EMW *em) {
    switch (em->x15) {
    case 0:
        em_demo00_0058A280(em);
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 9
void em03_move_sub(EMW *em) {
    EM03W *w = (EM03W *)em->ex;

    switch (em->mode) {
    case 0: em_move00_00588180(em, w); break;
    case 1: em_move01_00589040(em, w); break;
    case 2: em_move00_00588180(em, w); break;
    case 3: em_move03_00589910(em, w); break;
    case 4: em_move04_00589E00(em, w); break;
    case 5: em_move05_0058A210(em, w); break;
    case 6: GV(em_move06_0058A310, game_func_005B6A30)(em); break;
    case 7: GV(em_move06_0058A310, game_func_005B6A30)(em); break;
    }
}
#endif

/* Sets the monster's next action: first the distance / time it moves for
 * (from the target), then the generic em_act_set2. */
#if !defined(G_PART) || G_PART == 6
void em03_act_set(EMW *em, int kind, u16 no, u16 arg) {
    EM03W *w = (EM03W *)em->ex;
    f32 v;

    if (em->x8C3 == 0) {
        em_cdm_act_flag_ck(em);
    }
    switch ((u16)kind) {
    case 0:
        break;
    case 1:
        switch ((u16)no) {
        case 0:
            if (em->x881 == 0) {
                w->x18 = 0;
                em->work08 = ((u16)em->x39A % 120 + 180) / 2;
                w->x14 = 1000.0f;
                break;
            }
            w->x18 = 1;
            w->x14 = CalcDistanceXZ(em->pos, em->tgt_pos);
            if (em->x881 == 1 && em->x882 == 0) {
                if (em->x617 == -1) {
                    w->x18 = 0;
                    w->x14 = 1000.0f;
                    break;
                }
                w->x14 = w->x14 - 100.0f;
                if (w->x14 <= 0.0f) {
                    w->x14 = 0.0f;
                }
            }
            if (em->x881 == 7) {
                w->x14 = w->x14 - 100.0f;
                if (w->x14 <= 0.0f) {
                    w->x14 = 0.0f;
                }
            }
            em->work08 = (s32)w->x14 / 7;
            break;
        case 1:
        case 2:
        case 3:
            v = 100.0f;
            goto common;
        case 9:
        case 10:
            v = 300.0f;
        common:
            if (em->x881 == 0) {
                w->x18 = 0;
                em->work08 = ((u16)em->x39A % 120 + 180) / 2;
                w->x14 = 1000.0f;
                break;
            }
            w->x18 = 1;
            w->x14 = CalcDistanceXZ(em->pos, em->tgt_pos);
            if (em->x881 == 1 && em->x882 == 0) {
                if (em->x617 == -1) {
                    w->x18 = 0;
                    w->x14 = 1000.0f;
                    break;
                }
                w->x14 = w->x14 - v;
                if (w->x14 <= 0.0f) {
                    w->x14 = 0.0f;
                }
            }
            if (em->x881 == 7) {
                w->x14 = w->x14 - v;
                if (w->x14 <= 0.0f) {
                    w->x14 = 0.0f;
                }
            }
            em->work08 = (s32)w->x14 / 7;
            break;
        }
        break;
    case 3:
        break;
    }
    em->act_spd = 1.0f;
    em_act_set2(em, kind, no, arg);
}
#endif

#if !defined(G_PART) || G_PART == 6
void em03_to_normal(EMW *em) {
    em->act_spd = 1.0f;
    em->x388 = 0;
    em->x3F4 = 0;
    em->x839 = 1;
    em03_act_set(em, 0, 1, 0);
}
#endif

#if !defined(G_PART) || G_PART == 6
void em03_char_set(EMW *em, int no, int a, int b) {
    int n;

    em_char_set(em, no, a, b);
    if (em->x11 != 0) {
        switch (em->char0) {
        case 0x3E9: n = 0x4B1; break;
        case 0x3EA: n = 0x4B2; break;
        case 0x3EB: n = 0x4B3; break;
        case 0x3ED: n = 0x4B5; break;
        case 0x3F1: n = 0x4B9; break;
        case 0x3F2: n = 0x4BA; break;
        case 0x3F3: n = 0x4BB; break;
        default: n = 0; break;
        }
        if (n != 0) {
            em_char_set2(em, n, a, b, 1);
        }
    }
}
#endif

#if !defined(G_PART) || G_PART == 7
void em03_local_init(void) {
}
#endif

#if !defined(G_PART)
void dummy_em_prog_0058A8D0(void) {
}
#endif

#if !defined(G_PART) || G_PART == 7
static void sound_call_sub_0058A8E0(EMW *em, int se, int idx) {
    f32 pos[3];

    flmatGetTrans(pos, (u8 *)em->mdl->bone + idx * 400);
    Em_se_req2(em, se, 0, pos, 6, 0);
}
#endif

#if !defined(G_PART) || G_PART == 7
static void sound_call_0058A950(EMW *em, int frame, int se, int idx) {
    if (em_frame_check(em, 0, (f32)frame)) {
        sound_call_sub_0058A8E0(em, se, idx);
    }
}
#endif

#if !defined(G_PART) || G_PART == 7
static void move_default_0058A9B0(EMW *em) {
}
#endif

/* Sound and effect script per animation (sound_call_0058A950(em, frame, se, joint)
 * plays a sound at the joint's position once the animation reaches the
 * frame; Eft13_set_em_scl and shell02_set spawn effects). */
#if !defined(G_PART) || G_PART == 14
static void ef_move_sub_0058A9C0(EMW *em, EM03W *w) {
    f32 v[3];

    if (em->char0 != w->anim) {
        w->anim = em->char0;
    }
    switch (w->anim) {
    case 0x3E9:
        break;
    case 0x3EA:
        sound_call_0058A950(em, 92, 13, 23);
        sound_call_0058A950(em, 122, 13, 23);
        sound_call_0058A950(em, 146, 13, 23);
        sound_call_0058A950(em, 182, 13, 23);
        sound_call_0058A950(em, 210, 13, 23);
        sound_call_0058A950(em, 240, 13, 23);
        sound_call_0058A950(em, 270, 13, 23);
        break;
    case 0x3EB:
        sound_call_0058A950(em, 14, 11, 23);
        break;
    case 0x3EC:
        sound_call_0058A950(em, 6, 4, 23);
        sound_call_0058A950(em, 26, 19, 0);
        sound_call_0058A950(em, 32, 19, 0);
        sound_call_0058A950(em, 50, 0, 0);
        break;
    case 0x3ED:
        sound_call_0058A950(em, 4, Code_Make(16,4,17,4), 23);
        sound_call_0058A950(em, 84, Code_Make(17,4,18,4), 23);
        sound_call_0058A950(em, 200, Code_Make(16,4,18,4), 23);
        break;
    case 0x3EE:
        sound_call_0058A950(em, 22, 14, 23);
        sound_call_0058A950(em, 58, 14, 23);
        break;
    case 0x3F1:
        sound_call_0058A950(em, 10, 0, 0);
        sound_call_0058A950(em, 28, 0, 0);
        sound_call_0058A950(em, 58, 0, 0);
        sound_call_0058A950(em, 64, 0, 0);
        break;
    case 0x3F2:
        sound_call_0058A950(em, 6, 19, 0);
        sound_call_0058A950(em, 14, 19, 0);
        sound_call_0058A950(em, 18, 19, 0);
        sound_call_0058A950(em, 26, 19, 0);
        if (em_frame_check(em, 0, 4.0f)) {
            Eft13_set_em_scl(em, 21, 0.6f, 3);
        }
        if (em_frame_check(em, 0, 28.0f)) {
            Eft13_set_em_scl(em, 17, 0.6f, 3);
        }
        break;
    case 0x3F3:
        sound_call_0058A950(em, 16, 19, 0);
        sound_call_0058A950(em, 26, 19, 0);
        sound_call_0058A950(em, 12, 19, 0);
        sound_call_0058A950(em, 20, 19, 0);
        if (em_frame_check(em, 0, 12.0f)) {
            Eft13_set_em_scl(em, 21, 0.7f, 3);
        }
        if (em_frame_check(em, 0, 18.0f)) {
            Eft13_set_em_scl(em, 17, 0.7f, 3);
        }
        break;
    case 0x3F4:
    case 0x3F5:
        sound_call_0058A950(em, 12, 1, 0);
#ifdef MHG_PS2
        sound_call_0058A950(em, 32, 19, 0);
        sound_call_0058A950(em, 36, 19, 0);
#else
        sound_call_0058A950(em, 10, 19, 0);
        sound_call_0058A950(em, 14, 19, 0);
#endif
        if (w->anim == 0x3F7) {
            if (em_frame_check(em, 0, 12.0f)) {
                Eft13_set_em_scl(em, 21, 0.9f, 3);
            }
        } else {
            if (em_frame_check(em, 0, 12.0f)) {
                Eft13_set_em_scl(em, 17, 0.9f, 3);
            }
        }
        break;
    case 0x3F6:
        sound_call_0058A950(em, 12, 19, 0);
        sound_call_0058A950(em, 16, 19, 0);
        sound_call_0058A950(em, 46, 0, 0);
        if (em_frame_check(em, 0, 12.0f)) {
            Eft13_set_em_scl(em, 11, 0.6f, 3);
        }
        if (em_frame_check(em, 0, 16.0f)) {
            Eft13_set_em_scl(em, 11, 0.6f, 3);
        }
        if (em_frame_check(em, 0, 12.0f)) {
            Eft13_set_em_scl(em, 7, 0.6f, 3);
        }
        if (em_frame_check(em, 0, 16.0f)) {
            Eft13_set_em_scl(em, 7, 0.6f, 3);
        }
        break;
    case 0x3F7:
    case 0x3FE:
        sound_call_0058A950(em, 12, 0, 0);
        sound_call_0058A950(em, 16, 0, 0);
        sound_call_0058A950(em, 22, 19, 0);
        sound_call_0058A950(em, 30, 1, 0);
        sound_call_0058A950(em, 56, 19, 0);
        sound_call_0058A950(em, 58, 19, 0);
        if (w->anim == 0x3F7) {
            if (em_frame_check(em, 0, 34.0f)) {
                Eft13_set_em_scl(em, 21, 0.6f, 3);
            }
        } else {
            if (em_frame_check(em, 0, 34.0f)) {
                Eft13_set_em_scl(em, 17, 0.6f, 3);
            }
        }
        break;
    case 0x3F8:
        sound_call_0058A950(em, 4, 7, 23);
        sound_call_0058A950(em, 62, 8, 23);
        sound_call_0058A950(em, 76, 9, 23);
        sound_call_0058A950(em, 148, 10, 23);
        sound_call_0058A950(em, 18, 0, 0);
        sound_call_0058A950(em, 24, 0, 0);
        break;
    case 0x3F9:
        sound_call_0058A950(em, 14, 2, 23);
        sound_call_0058A950(em, 24, 1, 0);
        sound_call_0058A950(em, 46, 0, 0);
        sound_call_0058A950(em, 48, 0, 0);
        if (em_frame_check(em, 0, 20.0f)) {
            if (em->kind == 3) {
                shell02_set(em, 5);
            } else {
                shell02_set(em, 11);
            }
        }
        if (em_frame_check(em, 0, 24.0f)) {
            Eft13_set_em_scl(em, 22, 0.9f, 3);
        }
        break;
    case 0x3FA:
        sound_call_0058A950(em, 24, 1, 0);
        sound_call_0058A950(em, 26, 19, 0);
        sound_call_0058A950(em, 44, 19, 0);
        sound_call_0058A950(em, 46, 19, 0);
        if (em_frame_check(em, 0, 26.0f)) {
            Eft13_set_em_scl(em, 22, 0.9f, 3);
        }
        break;
    case 0x3FC:
        sound_call_0058A950(em, 12, 19, 0);
        sound_call_0058A950(em, 14, 19, 0);
        sound_call_0058A950(em, 24, 19, 0);
        break;
    case 0x400:
        sound_call_0058A950(em, 12, 3, 23);
        sound_call_0058A950(em, 54, 0, 0);
        sound_call_0058A950(em, 58, 0, 0);
        if (em_frame_check(em, 0, 14.0f)) {
            if (em->kind == 3) {
                shell02_set(em, 6);
            } else {
                shell02_set(em, 12);
            }
        }
        break;
    case 0x40E:
        sound_call_0058A950(em, 12, 0, 0);
        sound_call_0058A950(em, 46, 0, 0);
        sound_call_0058A950(em, 64, 1, 0);
        sound_call_0058A950(em, 4, 17, 0);
        break;
    case 0x40F:
        sound_call_0058A950(em, 2, 11, 0);
        sound_call_0058A950(em, 4, 23, 0);
        sound_call_0058A950(em, 90, 2, 0);
        break;
    case 0x424:
    case 0x425:
        sound_call_0058A950(em, 4, 5, 23);
        sound_call_0058A950(em, 20, 0, 0);
        sound_call_0058A950(em, 28, 0, 0);
        sound_call_0058A950(em, 34, 0, 0);
        break;
    case 0x426:
#ifdef MHG_PS2
        sound_call_0058A950(em, 4, 1, 23);
        sound_call_0058A950(em, 4, 5, 0);
#else
        sound_call_0058A950(em, 4, 12, 23);
#endif
        break;
    case 0x427:
        sound_call_0058A950(em, 4, 6, 0);
        sound_call_0058A950(em, 44, 20, 0);
        if (em_frame_check(em, 0, 44.0f)) {
            Eft13_set_em_scl(em, 2, 0.5f, 6);
        }
        break;
    case 0x428:
        sound_call_0058A950(em, 14, 1, 0);
        sound_call_0058A950(em, 50, 1, 0);
        sound_call_0058A950(em, 24, 0, 0);
        sound_call_0058A950(em, 44, 0, 0);
        sound_call_0058A950(em, 58, 0, 0);
        sound_call_0058A950(em, 76, 0, 0);
        break;
    case 0x429:
        sound_call_0058A950(em, 14, 0, 0);
        sound_call_0058A950(em, 38, 0, 0);
        sound_call_0058A950(em, 66, 0, 0);
        sound_call_0058A950(em, 124, 20, 0);
        sound_call_0058A950(em, 98, 1, 0);
        sound_call_0058A950(em, 4, 4, 0);
        break;
    case 0x42B:
        v[0] = 0.0f;
        v[1] = 0.0f;
        v[2] = 10.0f;
        em_sleep_eff_set(em, 23, v, 1.0f);
        break;
    case 0x42C:
        sound_call_0058A950(em, 4, 15, 23);
        sound_call_0058A950(em, 88, 19, 0);
        sound_call_0058A950(em, 138, 15, 23);
        break;
    case 0x42D:
        sound_call_0058A950(em, 4, Code_Make(16,4,17,4), 23);
        sound_call_0058A950(em, 10, 0, 0);
        sound_call_0058A950(em, 20, 0, 0);
        break;
    default:
        move_default_0058A9B0(em);
        break;
    }
}
#endif

#if !defined(G_PART) || G_PART == 8
void em03_effect_move(EMW *em) {
    EM03W *w = (EM03W *)em->ex;

    switch (w->eff) {
    case 0:
        w->eff++;
        break;
    case 1:
        ef_move_sub_0058A9C0(em, w);
        break;
    }
}
#endif
