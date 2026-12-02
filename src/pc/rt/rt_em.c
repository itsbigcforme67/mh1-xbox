/*
 * rt_em.c - the monster side of the port runtime: what the monster loop
 * (enemy_mv, src/main/em/f_em_nm.c) and game.bin's monster code call that is
 * not decompiled yet. Weak stand-ins are replaced by the real C when it is
 * linked in (per-monster AI files, the command interpreter em_cmd).
 */
#include "rt.h"
#include "types.h"
#include "em.h"
#include "game.h"
#include "gwx.h"
#include "quest.h"
#include "fl.h"
#include "clay.h"
#include "eft.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WEAK __attribute__((weak))
static void once(const char *n) { rt_log_standin(n); if (getenv("RT_TRACE")) fprintf(stderr, "rt_em: %s not ported (stand-in)\n", n); }
#define WSTUB(name) WEAK void name(EMW *em) { static int o; (void)em; if (!o++) once(#name); }

#define PU8(p, o) (*(u8 *)((u8 *)(p) + (o)))
#define PS8(p, o) (*(s8 *)((u8 *)(p) + (o)))
#define PS16(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define PU16(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define PS32(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define PF(p, o) (*(f32 *)((u8 *)(p) + (o)))
#define PP(p, o) (*(void **)((u8 *)(p) + (o)))

void rt_motion_attach(void *w);
void *Stage_data_get(int);

/* ------------------------------------------------ monster program entries not linked yet
 * em_prog_tbl (game.bin) names these; the monster files that are linked do not define them (yet), so the
 * table gets these do-nothing stand-ins. Every emNN_init / emNN_main and the other act_set /
 * local_area_move_init entries are the game's own C now. */
#define EM_ACT_SET(nn) WEAK void em##nn##_act_set(EMW *em, int a, int b, int c) { (void)em; (void)a; (void)b; (void)c; }
EM_ACT_SET(10) EM_ACT_SET(18)
WSTUB(em02_local_area_move_init) WSTUB(em03_local_area_move_init) WSTUB(em04_local_area_move_init)
WSTUB(em09_local_area_move_init) WSTUB(em10_local_area_move_init) WSTUB(em12_local_area_move_init)
WSTUB(em16_local_area_move_init) WSTUB(em18_local_area_move_init) WSTUB(em19_local_area_move_init)
WSTUB(em29_local_area_move_init) WSTUB(em33_local_area_move_init)

/* ------------------------------------------------ main f_em / f_pl helpers */



/* hit_line2_pk (0x28CC40): packs a line p0..p1: +0 p0, +0xC p1, +0x18
 * p1 - p0, +0x24 centre, +0x30 half length. */
f32 flvecCalcDistance(f32 *, f32 *);
void flvecCopy(f32 *, f32 *);
void hit_line2_pk(f32 *p0, f32 *p1, f32 *pk)
{
    flvecCopy(pk, p0);
    flvecCopy(pk + 3, p1);
    pk[6] = p1[0] - p0[0];
    pk[7] = p1[1] - p0[1];
    pk[8] = p1[2] - p0[2];
    pk[9] = 0.5f * (p0[0] + p1[0]);
    pk[10] = 0.5f * (p0[1] + p1[1]);
    pk[11] = 0.5f * (p0[2] + p1[2]);
    pk[12] = flvecCalcDistance(pk, pk + 9);
}

/* GetEmMaterialData (0x16AB30): only kinds 9 and 23 take the ground's
 * diffuse colour (GetPlayerDiffuseData); the host lights monsters itself. */
void GetEmMaterialData(EMW *em) { (void)em; }

/* ------------------------------------------------ per-material state (enemy_trans)
 * enemy_trans (main 0x168B10) draws clay i of a monster only while EMW+0x4E6+i
 * is set (em_init sets all; em29 keeps one per type); kind 3 draws only clay
 * EMW+0x11. Before each clay it calls a per-kind material function on the
 * clay's materials (CLAY+8 = the AMO part's 0x50000 list, index m below):
 * em09_material_sub (game 0x5ACA60) for kinds 9/18/23, em20_material_sub
 * (game 0x5FCBB0, compiled game C) for 20, em_material_sub (main 0x10CEA0,
 * asm only, ported here) for the rest. They write the material's alpha
 * (flMATERIAL +0x10, the diffuse colour's alpha) = EMW+0x798 (1.0; the AI
 * counts it down to fade a carved corpse out), then 0 for the materials not
 * shown; a few also set the diffuse colour (+0x04..0x0C) or the texture
 * (+0x44). Field meanings from the game C where known: hagi[k].cnt (EMW
 * 0x30A + 8k) = times part k was broken; EMW+0x948 bit 0 = the tail is cut
 * (em_tail_off_sub and the cut-tail damage actions set it): the cut-surface
 * caps of the body and of the cut tail show then; the rest is named by offset. */
#define HAGI(k) PU8(em, 0x30A + 8 * (k))
#define TAIL_CUT (PU8(em, 0x948) & 1)
#define OFF(mm) (o[mm].alpha = 0.0f)

int em_frame_check2(void *w, int n, f32 f);
void em20_material_sub(EMW *em, int type, u8 *tbl);

/* em09_material_sub (game 0x5ACA60, asm only): clays 0 and 1 show one of
 * the eye/mouth states m 1-4 picked by EX+0x4A */
static void em09_mat(u8 *em, int clay, int n, rt_em_mat *o)
{
    int m, s = PU8(em, 0x444 + 0x4A);
    if (clay != 0 && clay != 1)
        return;
    for (m = 0; m < n; m++) {
        int a = s == 1 ? (m == 4 || m == 3 || m == 1) : s == 2 ? (m == 4 || m == 2 || m == 1)
              : s == 3 ? (m == 3 || m == 2 || m == 1) : (m == 4 || m == 3 || m == 2);
        if (a)
            OFF(m);
    }
}

/* em20_material_sub (Gypceros) is game C: run it on a stand-in material
 * table (flMATERIAL 0x4C bytes) and clay list, then read the alphas back */
static void em20_mat(u8 *em, int clay, int n, rt_em_mat *o)
{
    static u8 mat[32][0x4C];
    static CLAY cl[32];
    struct { u8 pad[0x10]; u8 *mat; } mdl;
    void *keep = PP(em, 0x50C);
    int m;
    if (clay >= 32)
        return;
    memset(&mdl, 0, sizeof mdl);
    mdl.mat = &mat[0][0];
    cl[clay].mat_num = n;
    for (m = 0; m < n; m++)
        cl[clay].mat_no[m] = m;
    PP(em, 0x50C) = &mdl;
    em20_material_sub((EMW *)em, clay, (u8 *)cl);
    PP(em, 0x50C) = keep;
    for (m = 0; m < n; m++)
        memcpy(&o[m].alpha, &mat[m][0x10], 4);
}

#if defined(VERSION_MHG) && !defined(VERSION_MH2)
/* G's em_material_sub (sub_main, its 51-entry kind jump table lit_1837) sends each subspecies to its original's
 * case; kind 36 has its own case (em36_mat) and 39 goes to em20's
 * (enemy_trans). Only the case choice is mapped: whether a case tests the kind again inside is not read. */
static int em_mat_kind_g(int kind)
{
    static const u8 base[16] = {   /* kinds 35..50 */
        13, 36, 1, 6, 39, 40, 11, 1, 14, 26, 15, 21, 17, 22, 11, 7
    };
    return kind >= 35 && kind <= 50 ? base[kind - 35] : kind;
}
#endif

#if defined(VERSION_MHG) && !defined(VERSION_MH2)
extern s16 em36_mat_tex_tbl[32];   /* sub_main 0x5208D0: per model material, the APX picture kind 36's case sets */

/* G em_material_sub's own case for kind 36 (sub_main 0x4EC5E0..0x4ECAD8) [asm]. Its clay-0 step writes the colour
 * and the picture of all 32 materials of the model (by model material number, hence matlist): a colour by the
 * counter EX+0x57 (s8, 0 or less = 1.0; materials 1 and 14 at 0.7 of it) and the picture of em36_mat_tex_tbl, 8
 * further on while `alt`. Then per clay as the other cases (HAGI 0 / 5 / 7 broken counts). What EX+0x57 and
 * EMW+0x8B6 / 0x8B7 are: [guess] a charge / rage counter and its mode. The PS2 keeps a picture set in clay 3 for
 * the clays drawn after it when they share that material; the host sets it per clay [not checked whether any do]. */
static void em36_mat(u8 *em, int clay, int n, const uint32_t *matlist, rt_em_mat *o)
{
    int m, alt, c = PS8(em, 0x444 + 0x57);
    float f = 1.0f;

    if (PU8(em, 0x8B6) != 0)
        alt = PU8(em, 0x8B7) != 0 || c >= 30;
    else
        alt = c != -1 && c < 30;
    if (c > 0)
        f = c < 30 ? 1.1f - 0.9f * ((f32)c / 30.0f) : 0.1f + 0.9f * ((f32)(c - 30) / (PU8(em, 0x8B6) ? 10.0f : 20.0f));
    for (m = 0; m < n; m++) {
        int g = matlist ? (int)matlist[m] : -1;
        if (g >= 0 && g < 32) {
            int t = em36_mat_tex_tbl[g];
            o[m].has_col = 1;
            o[m].col[0] = o[m].col[1] = o[m].col[2] = (g == 1 || g == 14) ? 0.7f * f : f;
            o[m].tex = alt && t < 8 ? t + 8 : t;
        }
        if (clay == 1) {
            if (((m == 0 || m == 1) && HAGI(5) >= 3) || (m == 2 && HAGI(5) > 0) || (m == 3 && HAGI(5) >= 2))
                OFF(m);
        } else if (clay == 3) {
            if ((m == 3 || m == 8) && HAGI(0) > 0)
                OFF(m);
            else if (m == 1 || m == 5)
                o[m].tex = (HAGI(7) < 10 ? 1 : 2) + (alt ? 8 : 0);
        } else if (clay == 4) {
            if ((m == 0 && HAGI(0) <= 0) || (m == 1 && HAGI(5) < 3) || (m == 2 && HAGI(5) != 1) || (m == 3 && HAGI(5) < 2))
                OFF(m);
        }
    }
}
#endif

/* em_material_sub (main 0x10CEA0): the cases per kind */
static void em_mat(u8 *em, int clay, int n, rt_em_mat *o)
{
    int kind = PU8(em, 2), m, sel = 0, flag = 0;
#if defined(VERSION_MHG) && !defined(VERSION_MH2)
    kind = em_mat_kind_g(kind);
#endif
    s16 hp;
    float t;
    switch (kind) {
    case 13: case 16: case 27: case 28: case 30: case 31:  /* raptors: blink, see below */
        sel = PU8(em, 0x444 + (kind == 31 || kind == 28 || kind == 27 ? 0x50 : 0x60)) ? 0 : (s16)(PU16(&game_w, 0x1E) % 98);
        break;
    case 14: case 26:               /* Diablos / Monoblos: frame 10 of motion 0x459 */
        flag = PU16(em, 0x2DC) == 0x459 && !em_frame_check2(em, 0, 10.0f);
        break;
    case 19: case 24:
        sel = (s16)(PU16(&game_w, 0x1E) % 9);
        break;
    }
    for (m = 0; m < n; m++) {
        switch (kind) {
        case 1:                     /* Rathian: broken head / back variants, tail-cut caps */
            if (clay == 0) {
                if ((m == 0 && HAGI(1) > 0) || (m == 1 && HAGI(2) > 0) || m == 5 || (m == 6 && !TAIL_CUT))
                    OFF(m);
            } else if (clay == 1) {
                if (m == 1 && !TAIL_CUT)
                    OFF(m);
            } else if (clay == 2) {
                if (m == 3)
                    OFF(m);
            } else if (clay == 3) {
                if (((m == 0 || m == 1) && HAGI(6) < 2) || (m == 2 && HAGI(2) == 0) || (m == 3 && HAGI(1) == 0))
                    OFF(m);
            } else if (clay == 4) {
                if (m == 0 && HAGI(6) >= 2)
                    OFF(m);
            }
            break;
        case 2:                     /* Fatalis: damage by the hit points at EX+0x52 */
            hp = PS16(em, 0x444 + 0x52);
            if (clay == 1) {
                if (((m == 0 || m == 1) && hp < 0x6401) || (m == 2 && hp < 0x4B01) || (m == 3 && hp < 0x3201))
                    OFF(m);
            } else if (clay == 3) {
                if (m == 1 || m == 5)
                    o[m].tex = hp < 0x1901 ? 2 : 1;     /* mem_tex[0x9A + EMW+0x34F + k]: APX k of the model's textures */
                else if ((m == 3 || m == 8) && hp < 0x1901)
                    OFF(m);
            } else if (clay == 4) {
                if ((m == 1 && hp >= 0x6401) || (m == 2 && (hp >= 0x4B01 || hp < 0x3201)) || (m == 3 && hp >= 0x3201)
                    || (m == 0 && hp >= 0x1901))
                    OFF(m);
            }
            break;
        case 6:                     /* Yian Kut-Ku */
            if (clay == 0) {
                if ((m == 5 && !TAIL_CUT) || m == 6)
                    OFF(m);
            } else if (clay == 1) {
                if (m == 1 || ((m == 2 || m == 3) && !TAIL_CUT))
                    OFF(m);
            } else if (clay == 2) {
                if (m == 0)
                    OFF(m);
            }
            break;
        case 7:                     /* Lao-Shan Lung: broken parts */
            if (clay == 2) {
                if ((m == 0 && HAGI(6) >= 2) || (m == 1 && HAGI(5) >= 2) || (m == 2 && HAGI(0) >= 2) || (m == 3 && HAGI(0) > 0))
                    OFF(m);
            } else if (clay == 4) {
                if (m == 0 && HAGI(4) >= 3)
                    OFF(m);
            } else if (clay == 5) {
                if ((m == 0 && HAGI(6) < 2) || (m == 1 && HAGI(5) < 2) || (m == 2 && HAGI(0) < 2) || (m == 3 && HAGI(0) <= 0)
                    || (m == 4 && HAGI(4) < 3))
                    OFF(m);
            }
            break;
        case 8: case 34:            /* Cephadrome / Cephalos (one model); the drome is darker */
            if (kind == 8) {
                o[m].has_col = 1;
                o[m].col[0] = 0.39607844f;      /* 0x3ECACACB */
                o[m].col[1] = 0.37647063f;      /* 0x3EC0C0C1 */
                o[m].col[2] = 0.25490198f;      /* 0x3E828283 */
            }
            if ((clay == 0 && (m == 2 || (m == 3 && !TAIL_CUT))) || (clay == 1 && m == 2 && !TAIL_CUT) || (clay == 2 && m == 2))
                OFF(m);
            break;
        case 11:                    /* Rathalos */
            if (clay == 0) {
                if ((m == 3 && HAGI(1) > 0) || (m == 4 && HAGI(2) > 0))
                    OFF(m);
            } else if (clay == 1) {
                if (m == 1 && !TAIL_CUT)
                    OFF(m);
            } else if (clay == 2) {
                if (((m == 4 || m == 0) && HAGI(6) < 2) || m == 1 || (m == 5 && HAGI(1) == 0) || (m == 6 && HAGI(2) == 0))
                    OFF(m);
            } else if (clay == 3) {
                if (m == 4 || (m == 5 && !TAIL_CUT))
                    OFF(m);
            } else if (clay == 4) {
                if (m == 0 && HAGI(6) >= 2)
                    OFF(m);
            }
            break;
        case 13: case 16: case 27: case 28: case 30: case 31:
            if (m == (kind == 30 || kind == 16 || kind == 13 ? 5 : 4))   /* the other kind's crest / claws */
                OFF(m);
            if ((u32)sel < 4 ? (m == 3 || m == 1 || m == 0) : sel < 6 ? (m == 3 || m == 2 || m == 0)
                : sel < 8 ? (m == 2 || m == 1 || m == 0) : (m == 3 || m == 2 || m == 1))      /* eyes */
                OFF(m);
            if (m == 9 && PU16(em, 0x2DC) != 0x410 && PU16(em, 0x2DC) != 0x415)
                OFF(m);
            break;
        case 14: case 26: {         /* Diablos / Monoblos: horns by EX+0x1A (broken count), tail-cut caps */
            int h = PU8(em, 0x444 + 0x1A);
            if (clay == 0) {
                if (kind == 14 && m == 3 && h >= 2 && (!flag || h != 2))
                    OFF(m);
                if (m == 4 && h > 0 && (!flag || h != 1))
                    OFF(m);
                if (m == (kind == 14 ? 6 : 7))
                    OFF(m);
                if (kind == 26 && m == 0) {     /* Monoblos: reddens with EX+0x1B (s8) / 60 */
                    t = (f32)PS8(em, 0x45F) / 60.0f;
                    o[m].has_col = 1;
                    o[m].col[0] = 1.0f - 0.17254902f * t;   /* 0x3E30B0B0 */
                    o[m].col[1] = o[m].col[2] = 1.0f - 0.8039216f * t;  /* 0x3F4DCDCE */
                }
            } else if (clay == 1) {
                if (m == 2 && !TAIL_CUT)
                    OFF(m);
            } else if (clay == 2) {
                int hh = PU8(em, 0x444 + 0x1A);
                if (m == 4 || (m == 5 && !TAIL_CUT)
                    || (m == (kind == 14 ? 7 : 6) && (hh == 0 || (flag && hh == 1)))
                    || (kind == 14 && m == 6 && (hh < 2 || (flag && hh == 2))))
                    OFF(m);
            }
            break;
        }
        case 15:                    /* Khezu */
            if ((clay == 1 && m == 1 && !TAIL_CUT) || (clay == 3 && m == 1) || (clay == 4 && (m == 3 || (m == 4 && !TAIL_CUT))))
                OFF(m);
            break;
        case 17:                    /* Gravios */
            if ((clay == 0 && m == 3) || (clay == 1 && m == 2 && !TAIL_CUT)
                || (clay == 2 && ((m == 4 && HAGI(6) >= 2) || (m == 5 && HAGI(6) > 0) || m == 6 || (m == 7 && !TAIL_CUT)))
                || (clay == 3 && ((m == 0 && HAGI(6) < 2) || (m == 1 && HAGI(6) == 0))))
                OFF(m);
            break;
        case 19: case 24:           /* eye blink every 9 ticks, mouth by motion */
            if (m >= 2 && m <= 4) {
                if (sel == 0 || sel == 1 ? (m == 4 || m == 3) : sel >= 3 && sel <= 6 ? (m == 3 || m == 2) : (m == 4 || m == 2))
                    OFF(m);
            } else if (m == 1 || (m >= 5 && m <= 7)) {
                int mo = PU16(em, 0x2DC);
                if (mo == 0x3E9 || mo == 0x3EA || mo == 0x3EB || mo == 0x3EE || mo == 0x3EF || mo == 0x3F2 || mo == 0x3F3 || mo == 0x3F4) {
                    if (mo == 0x3F4 && !em_frame_check2(em, 0, 72.0f)) {
                        if (m == 7 || m == 6)
                            OFF(m);
                    } else if (PU16(&game_w, 0x1E) & 1) {
                        if (m == 7)
                            OFF(m);
                    } else if (m == 6 || m == 5 || m == 1) {
                        OFF(m);
                    }
                } else if (m == 7 || m == 6) {
                    OFF(m);
                }
            }
            break;
        case 21:                    /* Plesioth */
            if ((clay == 0 && (m == 2 || (m == 3 && !TAIL_CUT))) || (clay == 1 && m == 2 && !TAIL_CUT) || (clay == 2 && m == 2))
                OFF(m);
            break;
        case 22:                    /* Basarios */
            if ((clay == 0 && m == 2) || (clay == 1 && m == 1 && !TAIL_CUT)
                || (clay == 2 && ((m == 4 && HAGI(6) > 0) || m == 5 || (m == 6 && !TAIL_CUT)))
                || (clay == 3 && ((m == 0 && HAGI(6) < 2) || (m == 1 && HAGI(6) == 0))))
                OFF(m);
            break;
        }
    }
}

/* eft09 (game C, src/game/eft/eft09.c): tail_off (called by em_tail_off_sub when the cut-tail damage
 * action starts) sets the effect's arg = 1, pos = the world position of node 43 (the tail) and
 * u0A.ang = its yaw (calc_mat_angY), and puts a carving point there (Em_tail_hagi_point_set, moved
 * to pos every tick until carved out). eft09_t then draws clay 1 alone, its tail bones posed from
 * their bind pose under the root Scale(EMW+0xB8) * RotY(ang + 0x4000) * Trans(pos), while the
 * monster is active (x01) and the effect lives on this stage. 1 = draw it; root yaw in radians. */
int rt_em_cut_tail(const void *emp, float pos[3], float *yaw)
{
    const u8 *em = (const u8 *)emp;
    const EFTW *t = (const EFTW *)PP(em, 0x878);
    if (!t || t->owner != (EMW *)em || t->type != 9 || t->mode != 1 || t->arg == 0 || !PU8(em, 1)
        || t->stg != game_w.stage)
        return 0;
    memcpy(pos, t->pos, 3 * sizeof(float));
    *yaw = (float)((t->u0A.ang + 0x4000) & 0xFFFF) * (6.2831853f / 65536.0f);
    if (getenv("RT_EM_MAT_TRACE")) {
        static const void *said[20];
        int k;
        for (k = 0; k < 20 && said[k] && said[k] != em; k++)
            ;
        if (k < 20 && !said[k]) {
            said[k] = em;
            fprintf(stderr, "em-tail: kind %d tail cut at %.0f %.0f %.0f yaw %04X pick %d\n", PU8(em, 2), pos[0], pos[1], pos[2],
                    t->u0A.ang & 0xFFFF, (s8)t->x07);
        }
    }
    return 1;
}

int rt_em_materials(const void *emp, int clay, int n, const uint32_t *matlist, rt_em_mat *o)
{
    u8 *em = (u8 *)emp;
    int kind = PU8(em, 2), m, drawn = 1;
    if (n > 32)
        n = 32;
    for (m = 0; m < n; m++) {
        o[m].alpha = PF(em, 0x798);
        o[m].has_col = 0;
        o[m].tex = -1;
    }
    if (kind == 3 && clay != PU8(em, 0x11))
        return 0;
    /* clay 1 of kinds 1/6/8/11/14/15/17/21/22/26 is the tail: em20_init clears its flag and eft09 draws
     * it (eft09_t): with the body's tail bones until it is cut off (EFTW arg 0), then lying where it
     * was cut (rt_em_cut_tail); the host draws the uncut tail with the body */
    if (clay < 0x20 && !PU8(em, 0x4E6 + (kind == 3 ? 0 : clay))) {
        const EFTW *t = (const EFTW *)PP(em, 0x878);
        if (!(clay == 1 && t && t->owner == (EMW *)em && t->type == 9 && t->arg == 0))
            drawn = 0;          /* (the materials are still set: the cut tail is drawn with them, eft09_t) */
    }
    if (kind == 9 || kind == 18 || kind == 23)
        em09_mat(em, clay, n, o);
#if defined(VERSION_MHG) && !defined(VERSION_MH2)
    else if (kind == 20 || kind == 39)     /* G enemy_trans: kind 39 takes kind 20's material path */
#else
    else if (kind == 20)
#endif
        em20_mat(em, clay, n, o);
#if defined(VERSION_MHG) && !defined(VERSION_MH2)
    else if (kind == 36)
        em36_mat(em, clay, n, matlist, o);
#endif
    else
        em_mat(em, clay, n, o);
    (void)matlist;
    return drawn;
}
#undef HAGI
#undef TAIL_CUT
#undef OFF

/* enemy_trans: the monster's draw prim; the host draws the monster model
 * itself (viewer.c), so the prim does nothing here. */
void enemy_trans(void *prim) { (void)prim; }

/* em_work_set (0x16A010): takes a model work for the monster and copies the
 * model data game_w+0x88[mdl_no]; the host has its own model and only needs
 * the motion model work (frame.h FRMDL) for frame_init/frame_move. */
void rt_actor_nodes_fill_one(void *work);
void em_work_set(EMW *em)
{
    if (!em->mdl)
        rt_motion_attach(em);
    rt_actor_nodes_fill_one(em);    /* its nodes at its position until the viewer poses it (rt_eft.c) */
}

/* push_em_work (0x169EB0): frees the draw prim and model work, clears the
 * first 0x12 bytes (be_flag ... ) */
void release_prim(s16);
void push_em_work(EMW *em)
{
    if (PS32(em, 0x564))
        release_prim(PS16(em, 0x568));
    memset(em, 0, 0x12);
}

/* pull_enemy_work (0x16A1A0): first free em_work slot, cleared and set up
 * (slot number at +0x13 and +0xC, +0x88D = -1, +0x798 = 1.0). */
void *rt_pull_enemy_work(void)
{
    int i;
    for (i = 0; i < 20; i++) {
        EMW *em = &em_work[i];
        if (em->be_flag == 0) {
            void *mdl = em->mdl;            /* host: keep the motion model work */
            memset(em, 0, sizeof *em);
            em->x13 = (u8)i;
            em->be_flag = 1;
            em->x10 = 1;
            PS8(em, 0x88D) = -1;
            em->id = (u16)i;
            em->mdl = mdl;
            PU8(em, 0x8C3) = PU8(&game_w, GWX(0xD1));     /* game_w.master: 0 = this machine runs it (the host, as the PS2); G 0x3A (it read
                                                         * MH1's 0xD1, 0 in G: every machine ran a new monster, round 11) */
            PF(em, 0x798) = 1.0f;
#ifdef VERSION_MHG
            em->size = 100;     /* G: every spawner sets the size (round_init 100, Em_direct_set the
                                 * quest's); 100 here covers the PC's own spawns (free play) */
#endif
            return em;
        }
    }
    return NULL;
}

/* ------------------------------------------------ network (offline: nothing) */
WEAK void net_receive_em_act(EMW *em) { (void)em; }
WEAK void net_send_em(EMW *em, int a, int b) { (void)em; (void)a; (void)b; }

/* ------------------------------------------------ callees of em01 AI / em_cmd / Em_Dmg_Sys */
/* GetWaterData (main 0x16AB80): byte +0xC of the ground entry the work
 * stands on (ground_tbl_add[stage +0x736][+0x70C]): non-zero = water.
 * em_cmd_water_ck calls it with no arguments (a0 = em left over); its
 * build passes em (build_pc.sh). */
extern u8 *ground_tbl_add[];
int GetWaterData(void *w)
{
    u8 *p = w, *t = ground_tbl_add[p[0x736]];
    return t ? t[p[0x70C] * 16 + 0xC] : 0;
}

/* ------------------------------------------------ quest monster set-up
 * The parts of the quest start (main f_quest, Quest_init 0x2263xx /
 * Em_direct_set) the PC needs to put a quest's monster on the stage:
 * the mission file questName[no] (AFS_DATA, Meltw) is read into a host
 * mission_area and quest_w's table pointers set from its header as
 * Quest_init does (x64 header, x74 per-stage monster lists, x78 the
 * quest's own (big) monsters, x80 stage data, x94 info, x14E). */
void rt_quest_mem_init(void);
void Quest_init(void);
void Quest_start(void);
void Start_item_init(void);
void Quest_timer_reset(void);
void Quest_em_init_set(int stage);
s32 *Em_data_com_adrs_get(s32 *p, int which);

/* --quest N: the game's own quest start. Quest_init (free-hunt tables),
 * then Quest_start as game11 runs it (select_w+0xAC = quest number): it
 * loads the mission file questName[no] into mission_area, points quest_w
 * at its tables, sets the stage (Quest_pl_stage_init), the time limit and
 * the monster states (quest_em_init). src/main/quest/f_quest*_nm.c. */
s32 *Em_data_st_adrs_get(s32 *p, int id, int which, s8 idx);
/* a downloaded event quest (numbers >= 0xC8, online: Lbc_DownloadQuest put its mission file into mission_area at the
 * lobby entry; Quest_start uses it as it is) is there: its info record (offset at +0) carries that number at +0x1D */
static int event_quest_ready(int no)
{
    extern u8 *mission_area;
    u32 o;
    if (no < 0xC8 || no > 0xFF || !mission_area)
        return 0;
    memcpy(&o, mission_area, 4);
    return o > 0 && o < 0x3FF00 && mission_area[o + 0x1D] == no;
}
/* G: a quest number from 50000 (event quests: Quest_start loads no file for them) whose mission file the caller has
 * put into mission_area itself (the GALLERY's event scene 13, m60029.mib; viewer.c gal_scene_start) */
int rt_quest_mission_given;
int rt_quest_load(int no)
{
#ifdef VERSION_MH2
    {   /* MH2: its own Quest_start (rt_mh2.c, from sub_main 0x3A11A0) on Quest_init; G's game11 steps after it as for G */
        int rt_mh2_quest_start(int no);
        if (no <= 0 || no >= 50000) {
            rt_warn("quest %d: not a valid quest number", no);
            return -1;
        }
        rt_log("quest %d: loading the mission file (--quest)", no);
        rt_quest_mem_init();
        Quest_init();
        game_w.master = 0;
        game_w.pl_num = 1;
        game_w.pl_state[0] = 1;
        if (rt_mh2_quest_start(no) != 0)
            return -1;
        goto started;
    }
#endif
    if (rt_ver_mhg() ? (no <= 0 || (no >= 50000 && !rt_quest_mission_given)) :   /* G: quest groups 00xxx..20xxx (mNNNNN.mib) */
            (no <= 0 || (no >= 0xB2 && !event_quest_ready(no)))) {
        rt_warn("quest %d: not a valid quest number", no);
        return -1;
    }
    rt_log("quest %d: loading the mission file (--quest or host start)", no);
    rt_quest_mem_init();
    Quest_init();
    game_w.master = 0;
    game_w.pl_num = 1;
    game_w.pl_state[0] = 1;
    select_w.xAC = (u16)no;     /* MH1 +0xAC, G +0xD0 (include/flow.h) */
    Quest_start();
    if (getenv("RT_MISSION_DUMP") && no < 0xC8) {   /* test aid: the loaded mission file (the buffer, trailing zeros
                                                     * cut), e.g. to serve as an event quest (tools/mk_event_quest.py) */
        extern u8 *mission_area;
        FILE *f = fopen(getenv("RT_MISSION_DUMP"), "wb");
        int n = 0x40000;
        while (n > 0 && mission_area[n - 1] == 0)
            n--;
        if (f) {
            fwrite(mission_area, 1, (size_t)n, f);
            fclose(f);
        }
    }
#ifdef VERSION_MH2
started:
#endif
    Start_item_init();      /* game11: the quest's supply box (game_w+0x128 list, dsp03) */
    {   /* game11 next: the quest's event demos (first sight of a monster:
         * Kut-Ku 148, Cephadrome 154, Monoblos 171 ...; evdemo.c). The
         * monster waits (game_w+0x21F) until its demo has run. */
        void EvDemoInitialize(void);
        extern u8 event_demo[];
        if (PU16(&game_w, 0x2C) == 0)
            PU16(&game_w, 0x2C) = (u16)no;
        EvDemoInitialize();
        if (getenv("RT_QUEST_TRACE"))
            fprintf(stderr, "rt_quest: quest %d event demo slot: %d\n", PU16(&game_w, 0x2C), event_demo[4]);
    }
    if (getenv("RT_PICK_ALL")) {    /* test aid: every stage's gathering points that give an item at 100% or a carried one
                                     * (egg / ore nests: tools/test_all_quests.py finds the carried item's nest) */
        void *Stage_item_data_get(int st);
        u16 *Stage_item_probability_get(int);
        int st;
        for (st = 0; quest_w.x8C && st < 0x5B; st++) {     /* G: 92 stages; entries are mission-file offsets */
            s32 o = ((s32 *)quest_w.x8C)[st + 1];
            u8 *d;
            if (o < 0 || o >= 0x40000 || (o & 3))
                break;
            d = Stage_item_data_get(st);
            for (; d && *(float *)d != -1.0f; d += 0x18) {
                int id = *(u16 *)(d + 0x10) & 0x7FFF;
                u16 *pr = id < 376 ? Stage_item_probability_get(id) : NULL;     /* G Item_get_tbl: 376 ids */
                for (; pr && *pr != 0xFFFF; pr += 2)
                    if (pr[1] >= 512 || pr[0] == 100)       /* G's carried items are 512.. */
                        fprintf(stderr, "rt_quest: nest stage %d item %d at %.0f %.0f %.0f r %.0f chance %d kind %d\n", st, pr[1],
                                *(float *)d, *(float *)(d + 4), *(float *)(d + 8), *(float *)(d + 0xC), pr[0], *(u16 *)(d + 0x14));
            }
        }
    }
    if (getenv("RT_QEM_DUMP")) {    /* test aid: every stage's monster list of this quest */
        int st;
        int var;
        for (var = 0; var < 4 && (var == 0 || (quest_w.x74[var] > 0 && quest_w.x74[var] < 0x40000)); var++)       /* wave variants: program op 32 (0x20) sets quest_w.x3A, the list used from then on */
        for (st = 1; st < 0x58; st++) {
            QEM *l = (QEM *)Em_data_st_adrs_get(quest_w.x74, st, 1, (s8)var);
            if (l == NULL || l == (QEM *)-1)
                continue;
            fprintf(stderr, "rt_quest: quest %d stage %d kinds:", no, st + 100 * var);
            for (; l->id >= 0; l++)
                fprintf(stderr, " %d", l->id);
            fprintf(stderr, "\n");
            fprintf(stderr, "rt_quest: quest %d stage %d counts:", no, st + 100 * var);      /* kind:x04 (kills it can give, respawns): x05 (counts for x34) */
            for (l = (QEM *)Em_data_st_adrs_get(quest_w.x74, st, 1, (s8)var); l->id >= 0; l++)
                fprintf(stderr, " %d:%d:%d", l->id, l->x04, l->x05);
            fprintf(stderr, "\n");
        }
    }
    if (getenv("RT_QEM_LIVES")) {   /* test aid: "kind:n,...": the quest's monsters of that kind come back until n of them
                                     * died (QEM x04 = n, Quest_enemy_revival_ck) and its hunt goal (program op 2) wants n:
                                     * tests the revival code of kinds no offline quest revives (G em01/em15/em17) */
        const char *e = getenv("RT_QEM_LIVES");
        int kind, n, st, var, cnt = 0;
        while (e && sscanf(e, "%d:%d", &kind, &n) == 2) {
            QEM *l = (QEM *)Em_data_com_adrs_get(quest_w.x78, 1);
            for (; l && l != (QEM *)-1 && l->id >= 0; l++)
                if (l->id == kind) {
                    if (l->x05 != 0)            /* Quest_start counted its lives into quest_w.x34 */
                        quest_w.x34 += n - l->x04;
                    l->x04 = (s8)n, cnt++;
                }
            for (var = 0; var < 4 && (var == 0 || (quest_w.x74[var] > 0 && quest_w.x74[var] < 0x40000)); var++)
                for (st = 1; st < 0x58; st++) {
                    l = (QEM *)Em_data_st_adrs_get(quest_w.x74, st, 1, (s8)var);
                    for (; l && l != (QEM *)-1 && l->id >= 0; l++)
                        if (l->id == kind)
                            l->x04 = (s8)n, cnt++;
                }
            if (quest_w.x6C) {
                QCMD *q = (QCMD *)quest_w.x6C;
                int i;
                for (i = 0; i < 48 && q->cmd != 0x1F; i++, q++)
                    if (q->cmd == 2 && q->a == kind)
                        q->b = (s16)n;
            }
            fprintf(stderr, "rt_quest: RT_QEM_LIVES kind %d: %d monster entries get %d lives\n", kind, cnt, n);
            e = strchr(e, ',');
            if (e)
                e++;
        }
    }
    if (getenv("RT_QEM_KIND")) {    /* test aid "from:to": the quest's monsters of kind `from` become kind `to`
                                     * (model slot and every monster list), e.g. G's unused kind 40 in a quest */
        int from, to, st, var, cnt = 0, i;
        void em_create_model(int slot);
        if (sscanf(getenv("RT_QEM_KIND"), "%d:%d", &from, &to) == 2) {
            QEM *l = (QEM *)Em_data_com_adrs_get(quest_w.x78, 1);
            s32 *k = (s32 *)Em_data_com_adrs_get(quest_w.x78, 0);     /* the kinds whose models Quest_start loads */
            for (; k && k != (s32 *)-1 && *k != -1; k++)
                if (*k == from)
                    *k = to;
            for (; l && l != (QEM *)-1 && l->id >= 0; l++)
                if (l->id == from)
                    l->id = (s16)to, cnt++;
            for (var = 0; var < 4 && (var == 0 || (quest_w.x74[var] > 0 && quest_w.x74[var] < 0x40000)); var++)
                for (st = 1; st < 0x58; st++) {
                    l = (QEM *)Em_data_st_adrs_get(quest_w.x74, st, 1, (s8)var);
                    for (; l && l != (QEM *)-1 && l->id >= 0; l++)
                        if (l->id == from)
                            l->id = (s16)to, cnt++;
                }
            for (i = 0; i < 4; i++)
                if (game_w.x28[i] == from) {
                    game_w.x28[i] = (u8)to;
                    em_create_model(i);
                }
            fprintf(stderr, "rt_quest: RT_QEM_KIND %d -> %d: %d monster entries\n", from, to, cnt);
        }
    }
    if (getenv("RT_QUEST_TRACE")) {
        int i;
        fprintf(stderr, "rt_quest: quest %d supply box:", no);
        for (i = 0; i < 32 && PU16(&game_w, GWX(0x128) + 4 * i); i++)
            fprintf(stderr, " %d:%d", PU16(&game_w, GWX(0x128) + 4 * i), PS16(&game_w, GWX(0x128) + 2 + 4 * i));
        fprintf(stderr, "\n");
        if (quest_w.x6C) {      /* the condition program (QCMD: cmd a b c), up to its end (-1 / -2) */
            QCMD *q = (QCMD *)quest_w.x6C;
            fprintf(stderr, "rt_quest: quest %d type %d reward %d fee %d program:", no, quest_w.x00, quest_w.x14, quest_w.x18);
            for (i = 0; i < 48; i++, q++) {
                fprintf(stderr, " %d/%d/%d/%d", q->cmd, q->a, q->b, q->c);
                if (q->cmd == 0x1F)
                    break;
            }
            fprintf(stderr, "\n");
        }
    }
    /* game13 (game1 step 3) is next: on the next flow tick it runs one move() and starts the hunt (mode 2, game2);
     * rt_flow.c. Until 18 Oct 2026 the hunt started here at once, one world tick behind the PS2 (the lockstep referee,
     * docs/referee.md) */
    game_w.mode = 1;
    game_w.step = 3;
    Quest_timer_reset();
    if (getenv("RT_QUEST_TIME"))    /* test aid: the quest's time left (ticks), for time-out tests (online: rt_np.c) */
        quest_w.x10 = atoi(getenv("RT_QUEST_TIME"));
    return quest_w.no == no && quest_w.x94 ? 0 : -1;
}

/* no quest (free play in the viewer): Quest_init's free-hunt tables, so
 * the HUD and quest helpers have their data */
void rt_quest_free_hunt(void)
{
    rt_quest_mem_init();
    Quest_init();
}

/* the quest's own monsters (QEM list 1 of quest_w.x78), NULL for none */
static void *quest_com_list(int which)
{
    s32 *p;
    if (quest_w.no == 0)
        return NULL;
    p = Em_data_com_adrs_get(quest_w.x78, which);
    return p == NULL || p == (s32 *)-1 ? NULL : p;
}

/* The quest's first own monster (QEM, 0x3C bytes): its stage (QEM+7)
 * is where the hunt takes place; -1 without one. */
int rt_quest_monster_stage(int *kind)
{
    QEM *q = quest_com_list(1);
    if (!q || q->id < 0)
        return -1;
    if (kind)
        *kind = q->id;
#ifdef VERSION_MH2
    return *(u16 *)((u8 *)q + 8) == 0xFFFF ? -1 : *(u16 *)((u8 *)q + 8);     /* MH2's entry: the stage is the u16 at +8 */
#endif
    return (u8)q->x07;
}

/* Em_direct_set (main 0x2273xx, f_quest_nm.c) for one QEM entry: a free
 * em_work, the entry's kind, variant, stage, hunger/thirst/sleep,
 * position and angle, then enemy_mv's first step (em_init: em01_init sets
 * the hit points). Model slot 0 (game_w+0x28[0]) is the host's em01 model. */
int enemy_mv(EMW *em);
EMW *rt_monster_spawn_qem(const QEM *q)
{
    EMW *em = rt_pull_enemy_work();
    if (!em)
        return NULL;
    game_w.x28[0] = (u8)q->id;
    em->mdl_no = 0;
    em->kind = (u8)q->id;
    em->type = (u8)q->x02;
    PU8(em, 0x9EB) = (u8)q->x2C;
    em->stg = game_w.stage;
    em->hungry = q->x0C;
    em->thirst = q->x10;
    em->x8A0 = q->x14;
    PU8(em, 0x95B) = (u8)q->x06;
    em->pos[0] = q->pos[0];
    em->pos[1] = q->pos[1];
    em->pos[2] = q->pos[2];
    em->ang[1] = q->x1C;
    enemy_mv(em);
    return em;
}

/* The quest's own monster on the current stage (quest loaded with
 * rt_quest_load); without a quest, kind `kind` at pos facing ang_y.
 * Returns the em_work index or -1. */
int rt_monster_spawn(int kind, const float pos[3], int ang_y)
{
    QEM *q, dflt;
    EMW *em;
#ifdef VERSION_MH2
    if (!getenv("RT_MH2_EM"))       /* monsters only with RT_MH2_EM=1 until their set-up runs (docs/mh2/hunt.md blocker 4; rt_quest.c has the same gate) */
        return -1;
#endif
    if (quest_w.no != 0) {
        /* the quest's monsters, as the game sets them up when the stage
         * is entered: station_em_set (the quest's own) + Quest_next_em_set
         * (the stage's small monsters) -> Em_direct_set */
        int i;
        Quest_em_init_set(game_w.stage);
        for (i = 0; i < 20; i++)
            if (em_work[i].be_flag && getenv("RT_EM_TRACE"))
                fprintf(stderr, "rt_em: quest monster %d kind %d stage %d at %.0f %.0f %.0f hp %d\n",
                        i, em_work[i].kind, em_work[i].stg, em_work[i].pos[0], em_work[i].pos[1],
                        em_work[i].pos[2], PS16(&em_work[i], 0x302));
        em = &em_work[0];
        if (!em->be_flag)
            return -1;
        if (getenv("RT_EM_POS")) {      /* test aid: monster 0 at the given x,z */
            sscanf(getenv("RT_EM_POS"), "%f,%f", &em->pos[0], &em->pos[2]);
        }
        if (getenv("RT_EM_HP"))         /* test aid: monster 0's hit points */
            PS16(em, 0x302) = (s16)atoi(getenv("RT_EM_HP"));
        return 0;
    }
    if (getenv("RT_EM_KIND"))      /* test aid: free play with another monster kind */
        kind = atoi(getenv("RT_EM_KIND"));
    q = &dflt;
    memset(&dflt, 0, sizeof dflt);
    dflt.id = (s16)kind;
    dflt.pos[0] = pos[0];
    dflt.pos[1] = pos[1];
    dflt.pos[2] = pos[2];
    dflt.x1C = ang_y & 0xFFFF;
    em = rt_monster_spawn_qem(q);
    if (!em)
        return -1;
    em->ang[1] = q->x1C;            /* em_status_init zeroes the angle in free hunts */
    if (getenv("RT_EM_TRACE"))
        fprintf(stderr, "rt_em: monster %d kind %d at %.0f %.0f %.0f ang %04X hp %d/%d\n",
                em->id, em->kind, em->pos[0], em->pos[1], em->pos[2], em->ang[1] & 0xFFFF,
                PS16(em, 0x302), PS16(em, 0x792));
    if (getenv("RT_EM_TRACE")) {
        int i;
        fprintf(stderr, "rt_em: part durability (kind %d):", PU8(em, 0x953));
        for (i = 0; i < 9; i++)
            fprintf(stderr, " %d", PU8(em, 0x304 + 8 * i) ? PS16(em, 0x308 + 8 * i) : -1);
        fprintf(stderr, "\n");
    }
    return em->id;
}

void rt_em_world_mat(EMW *em);
/* Lao-Shan Lung (kind 7): hunters stand and ride on its back. The game's move() runs old_pos_save (the
 * joints' world matrices of the previous tick into sys_old_mat / sys_old_pos) before enemy_mv and
 * em_ride_sub (src/main/em/emride_nm.c) after it; the host keeps the joint matrices in the node array. */
extern f32 sys_old_mat[][16];
extern f32 sys_old_pos[][3];
void em_ride_sub(EMW *em);
u8 *rt_actor_nodes(const void *work, int *max);
int rt_actor_joint_count(const void *chr);
static void (*em_pose_fn)(int slot);
void rt_set_em_pose_fn(void (*fn)(int slot)) { em_pose_fn = fn; }
static void ride_old_save(EMW *em)
{
    int max, i, n = rt_actor_joint_count(em);
    u8 *nodes = rt_actor_nodes(em, &max);
    if (!nodes)
        return;
    if (n > max)
        n = max;
    for (i = 0; i < n; i++) {
        memcpy(sys_old_mat[i], nodes + i * 0x190, 64);
        memcpy(sys_old_pos[i], nodes + i * 0x190 + 0x30, 12);
    }
}

/* One game tick of monster no: the game's enemy_mv (src/main/em/f_em_nm.c). */
/* test aid RT_EM_POKE="kind:offset:value[:size][@tick];...": every game tick (or only at player tick `tick`), before the
 * monster's AI runs, write a byte (size 2: s16, 4: 32 bits, e.g. a float's bits 0x3F000000 = 0.5) of every monster of
 * that kind: broken parts (hagi counts), hit points, the 0x798 fade, a tail cut (0x957 + a hit at 0x38D) */
int rt_tick_count(void);
static void em_poke(u8 *em)
{
    const char *p = getenv("RT_EM_POKE");
    while (p && *p) {
        int k = -1, off = 0, v = 0, sz = 1, t = -1;
        const char *at = strchr(p, '@'), *end = strchr(p, ';');
        if (at && (!end || at < end))
            t = atoi(at + 1);
        if (sscanf(p, "%i:%i:%i:%i", &k, &off, &v, &sz) >= 3 && k == PU8(em, 2) && off > 0 && off < EMW_STRIDE
            && (t < 0 || t == rt_tick_count())) {
            if (sz == 4)
                PS32(em, off) = (s32)v;
            else if (sz == 2)
                PS16(em, off) = (s16)v;
            else
                PU8(em, off) = (u8)v;
        }
        p = end ? end + 1 : NULL;
    }
}

/* test aid RT_EM_TAILOFF="kind@tick;...": at that player tick, cut the tail of every monster of that kind
 * through eft09's own tail_off, the way eft09_m does it at frame 300 of motion 0x429 (kinds 6, 8, 15, 21
 * have no breakable part 8, so damage never cuts them; this only shows how their cut tail is drawn) */
void tail_off(EFTW *ew);
static void em_tailoff(EMW *em)
{
    const char *p = getenv("RT_EM_TAILOFF");
    while (p && *p) {
        int k = -1, t = -1;
        EFTW *ew = (EFTW *)PP(em, 0x878);
        if (sscanf(p, "%i@%i", &k, &t) == 2 && k == em->kind && t == rt_tick_count() && ew && ew->owner == em
            && ew->type == 9 && ew->mode == 1 && ew->arg == 0)
            tail_off(ew);
        p = strchr(p, ';');
        if (p)
            p++;
    }
}

int rt_monster_tick(int no)
{
    EMW *em = &em_work[no];
    if (!em->be_flag)
        return 0;
    if (getenv("RT_EM_POKE"))
        em_poke((u8 *)em);
    if (getenv("RT_EM_TAILOFF"))
        em_tailoff(em);
    if (no == 0 && getenv("RT_EM_PIN")) {   /* test aid "x,z" or "tick:x,z;tick:x,z": monster 0 is put back there every tick from that
                                             * tick on (the last entry reached wins); it can still turn and act */
        static int pin_tk;
        const char *q = getenv("RT_EM_PIN");
        float px, pz, bx = 0, bz = 0;
        int t, have = 0, used;
        pin_tk++;
        while (*q) {
            t = 0;
            if (sscanf(q, "%d:%f,%f%n", &t, &px, &pz, &used) != 3) {
                t = 0;
                if (sscanf(q, "%f,%f%n", &px, &pz, &used) != 2)
                    break;
            }
            if (t <= pin_tk) { bx = px; bz = pz; have = 1; }
            q += used;
            if (*q == ';') q++;
        }
        if (have) {
            em->pos[0] = bx;
            em->pos[2] = bz;
        }
    }
    if (getenv("RT_EM_TRACE"))
        printf("em%d: stg %d step %d act %d/%d/%d char %d frame %.1f pos %.0f %.0f %.0f ang %04X hp %d mode %d mt %d/%.0f/%d pt %d tr %d/%d wall %X/%d kind %d\n",
                no, em->stg, em->x04, PU8(em, 0x14), PU8(em, 0x15), PU8(em, 0x05), PS16(em, 0x2DC), PF(em, 0x19C),
                em->pos[0], em->pos[1], em->pos[2], em->ang[1] & 0xFFFF, PS16(em, 0x302), PU8(em, 0x888),
                PS32(em, 0x194), PF(em, 0x1A8), PS32(em, 0x1C8), PS16(em, 0x56A), PU8(em, 0x9EA), PU8(em, 0x959),
                (unsigned)PS32(em, 0x74C), PU16(em, 0x7EA), em->kind);
#ifdef VERSION_MHG
    if (getenv("RT_EM_TRACE"))      /* G's monster state: size %, level, hit-zone table, scale */
        printf("em%d: G size %d lv %d meat %d scale %.2f dur %d/%d/%d/%d/%d/%d/%d/%d/%d bits %X range %d x388 %d poison %d/%d (+%d) taisei %X\n", no, em->size, em->lv,
               em->meat_no, em->scale[0], PS16(em, 0x308), PS16(em, 0x310), PS16(em, 0x318), PS16(em, 0x320), PS16(em, 0x328),
               PS16(em, 0x330), PS16(em, 0x338), PS16(em, 0x340), PS16(em, 0x348), em->dur_lv_bits, em->range_no, PU8(em, 0x388), em->x7BA, em->poison_tol, em->x7BC, em->taisei);
#endif
    {
        /* the world matrix at EMW+0x60, as enemy_mk (0x10AEB0) builds it in trans():
         * the host poses the skeleton itself, but game code reads this matrix
         * (demo cameras relative to the monster, em10's throw direction) */
        int r;
        /* RT_EM_BLIND=1 (test aid): the monster's eyes are shut every tick (x88B = 0 makes
         * em_eye_search_set clear x88C), so it stays idle; frog fishing needs an idle Plesioth */
        if (getenv("RT_EM_BLIND"))
            PU8(em, 0x88B) = 0;
        if (em->kind == 7)
            ride_old_save(em);
        r = enemy_mv(em);
        if (em->be_flag)
            rt_em_world_mat(em);
        if (r == 0) {
            /* enemy_mk (move(), right after enemy_mv): the PS2 builds this tick's joint matrices (flCalcTransSI) before
             * body_hit / item_check and em_ride_sub read them. Until 18 Oct 2026 only the Lao-Shan Lung (em_ride_sub) got
             * them here, the rest at the end of the tick: body_hit pushed hunter and monster apart one tick late (the
             * lockstep referee's first difference in every fight, docs/referee.md) */
            if (em_pose_fn)
                em_pose_fn(no);
            if (em->kind == 7)
                em_ride_sub(em);
        }
        return r;
    }
}

void flmatMakeScale(FLMAT *m, f32 x, f32 y, f32 z);
FLMAT *cpRotMatrixYXZ2(s32 *ang, FLMAT *m);
void flmatSetTrans(FLMAT *m, f32 x, f32 y, f32 z);
void flmatMul33_2(FLMAT *a, FLMAT *b);
void rt_em_world_mat(EMW *em)
{
    FLMAT m, sc;
    flmatMakeScale(&sc, em->scale[0], em->scale[1], em->scale[2]);
    cpRotMatrixYXZ2(em->ang, &m);
    flmatSetTrans(&m, em->pos[0], em->pos[1], em->pos[2]);
    flmatMul33_2(&m, &sc);
    memcpy((u8 *)em + 0x60, &m, 0x40);
}

/* em_sleep_eff_set (game 0x53xxxx, em_master_nm.c): sleep bubbles at
 * joint a every 90 ticks (3 puffs, 10 apart). Callers pass (em, joint,
 * pos, scale); the PS2 definition reads two ints and leaves the scale in
 * f12 for Eft06_set2, which x86 cannot do: this is the PC definition. */
void Eft06_set2(f32 scale, void *chr, s16 arg, int joint, f32 *pos);
void em_sleep_eff_set(EMW *em, int a, f32 *pos, f32 scale)
{
    u16 t = *(u16 *)((u8 *)&game_w + 0x1E) % 90;
    if (t == 0 || t == 10 || t == 20)
        Eft06_set2(scale, em, 4, a, pos);
}

/* drawn by the host: the work is in use and on the current stage */
int rt_monster_shown(int no)
{
    EMW *em = &em_work[no];
    /* +0x1E: a village NPC (Lb_npc_set), not the quest's monster */
    return em->be_flag && !((u8 *)em)[0x1E] && em->stg == game_w.stage;
}

/* all em_work slots free (the host's quest restart) */
void rt_monster_clear_all(void)
{
    int i;
    for (i = 0; i < 20; i++)
        em_work[i].be_flag = 0;
}


/* mlCalcTransEM's neck turn (main 0x10AA00; G sub_main 0x4DCE60), for the host skeleton: monster no's four neck joints
 * (em_neck_tbl[kind] bytes 6..9) and their extra turn about Y (EMW+0x6E8 neck angles, flConvertStoR). MH1: kinds 1, 7,
 * 11; G adds 37, 41, 42, 49, 50. Returns how many (0: the kind has none). On the PS2 enemy_mk turns these joints
 * before flCalcTransSI; the host skeleton drew and hit-tested monsters with their heads straight ahead until
 * 20 Oct 2026 (agent D; the lockstep referee: a Rathalos's body push 3 units off). */
f32 flConvertStoR(u32 a);
int rt_em_neck(int no, int bones[4], float ry[4])
{
    EMW *em = &em_work[no];
    const s8 *t;
    int k;
    extern s8 *em_neck_tbl[];
    switch (em->kind) {
    case 1: case 7: case 11:
#ifdef VERSION_MHG
    case 37: case 41: case 42: case 49: case 50:
#endif
        break;
    default:
        return 0;
    }
    t = em_neck_tbl[em->kind];
    if (!t)
        return 0;
    for (k = 0; k < 4; k++) {
        bones[k] = t[6 + k];
        ry[k] = flConvertStoR(em->neck[k] & 0xFFFF);
    }
    return 4;
}
