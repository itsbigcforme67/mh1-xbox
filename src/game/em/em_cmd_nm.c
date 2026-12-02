/* em_cmd_nm - game.bin 0x0055B060-0x0056653C (f_em_55B060): the monster command interpreter.
 * Each monster runs a byte-code program (em_cmdN_tbl[kind]); em_cmd_ck steps it and
 * every opcode has an em_cmd_* handler taking (em, program pointer after the opcode)
 * and returning the pointer to continue at. Condition commands (mode 0) skip to the
 * matching else (mode 1) / end (mode 2) marker with CMD_SKIP / else_ck.
 * Whole file; matching runs are built as em_cmd*.c. Meanings of fields are guesses. */
#include "em_cmd.h"
#ifdef VERSION_MHG
u8 *game_func_005885E0(EMW *em, u8 *p);
u8 *game_func_0058A020(EMW *em, u8 *p);
u8 *game_func_0058DF20(EMW *em, u8 *p);
u8 *game_func_0058DD00(EMW *em, u8 *p);
#endif

#ifdef VERSION_MH2
/* MH2's new command handlers (game 0x726380's switch; src/mh2/game/em_cmd_ck.c names them). Written for the PC from our own
   disassembly (docs/mh2/em_cmd.md); not byte-checked. Lengths are MH2's next_cmd_search's. Each condition takes the usual
   sub-byte: 0 = test (skip to the else / end when false), 1 = else, 2 = end. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
f32 flvecCalcDistance(f32 *, f32 *);
int sub_main_func_003799A0(u16 n);
u8 func_0018DA70(void);

/* test aid (PC): RT_EMCMD_TRACE=1 prints every command a monster runs: kind, program offset, opcode, sub-byte, stage */
static void mh2_cmd_trace(EMW *em, u8 *p)
{
    static int on = -1;
    if (on < 0)
        on = getenv("RT_EMCMD_TRACE") != NULL;
    if (on)
        fprintf(stderr, "emcmd k%d +%04X op %02X %02X stg %d\n", em->kind, (unsigned)(p - em->cmd_top) & 0xFFFF, p[0], p[1], em->stg);
}

/* test aid (PC): RT_ROUTE_GO="kind,n,stage[,h]" makes the first monster of that kind run em_cmd 0x3F (ground route to
   stage, height byte h, default 10) on its n-th em_cmd_ck, then 0xFF 00 (its own program again) when the route ends */
static u8 *mh2_route_go(EMW *em, u8 *p)
{
    static u8 prog[8];
    static int calls, done;
    int k, n, st, h = 10;
    const char *e = getenv("RT_ROUTE_GO");

    if (e == NULL || done || sscanf(e, "%d,%d,%d,%d", &k, &n, &st, &h) < 3 || em->kind != k || ++calls != n)
        return p;
    done = 1;
    prog[0] = 0x3F; prog[1] = (u8)(st >> 8); prog[2] = (u8)st; prog[3] = (u8)h; prog[4] = 0xFF; prog[5] = 0x00;
    fprintf(stderr, "rt: RT_ROUTE_GO kind %d stage %d -> %d at %.0f %.0f %.0f\n", k, em->stg, st, em->pos[0], em->pos[1], em->pos[2]);
    return prog;
}

#define MH2_COND(name, code, nops, pass)                                    \
u8 *name(EMW *em, u8 *p) {                                                  \
    u8 *q = p;                                                              \
    switch (*q++) {                                                         \
    case 0:                                                                 \
        if (!(pass)) {                                                      \
            q += (nops);                                                    \
            CMD_SKIP(em, q, code);                                          \
        } else {                                                            \
            q += (nops);                                                    \
        }                                                                   \
        break;                                                              \
    case 1:                                                                 \
        q = else_ck(em, q, code);                                           \
        break;                                                              \
    case 2:                                                                 \
        break;                                                              \
    }                                                                       \
    return q;                                                               \
}

/* a select (sub-byte 0: count, hdr - 1 more bytes (2; 0x79 3), then entries "value, body" with code,1 between them, code,2 = else, code,3 = end).
   hit(em, v) says when an entry runs; the first that does is taken. Sub-bytes 1 / 2 skip to past the end. */
static u8 *mh2_sel(EMW *em, u8 *p, int code, int hdr, int (*hit)(EMW *, int))
{
    u8 *r;
    u8 n;
    s32 i;
    u16 more;

    switch (*p++) {
    case 0:
        n = *p;
        p += hdr;
        for (i = 0; i < n; i++) {
            int v = *p++;
            if (hit(em, v))
                break;
            r = cmd_end_search(em, p, code, 3);
            p = r;
            if (r[1] == 2 || r[1] == 3) {
                p += 2;
                break;
            }
            p += 2;
        }
        break;
    case 1:
        p += 1;
    case 2:
        more = 1;
        do {
            p = cmd_end_search(em, p, code, 3);
            if (p[0] == code && p[1] == 3)
                more = 0;
            p = next_cmd_search(em, p);
        } while (more);
        break;
    case 3:
        break;
    }
    return p;
}

/* the same with 2-byte (big-endian) entries: 0x15, 0x3E */
static u8 *mh2_sel16(EMW *em, u8 *p, int code, int (*hit)(EMW *, int))
{
    u8 *r;
    u8 n;
    s32 i;
    u16 more;

    switch (*p++) {
    case 0:
        n = *p;
        p += 3;
        for (i = 0; i < n; i++) {
            int v = CMD_BE16(p);
            p += 2;
            if (hit(em, v))
                break;
            r = cmd_end_search(em, p, code, 3);
            p = r;
            if (r[1] == 2 || r[1] == 3) {
                p += 2;
                break;
            }
            p += 2;
        }
        break;
    case 1:
        p += 2;
    case 2:
        more = 1;
        do {
            p = cmd_end_search(em, p, code, 3);
            if (p[0] == code && p[1] == 3)
                more = 0;
            p = next_cmd_search(em, p);
        } while (more);
        break;
    case 3:
        break;
    }
    return p;
}

/* the em_cmd level byte game_w+0x30 (MH2 offset; the C field x30 sits 2 later under VERSION_MH2) through the rank table */
#define MH2_CMD_RANK() sub_main_func_003799A0(((u8 *)&game_w)[0x30])

extern s32 D_008BF320[];
const unsigned char *rt_addr(unsigned int va, unsigned int n);     /* src/pc/rt/rt.h */
unsigned int rt_va_of_host(const void *host);
int GetGroundHitStatusAreaEm(void *, f32 *, void *, f32 *, f32 *);
void flvecCopy(f32 *, f32 *);
/* a pointer word of the image: a host pointer after the import, or still a PS2 address */
static void *mh2_ptr(s32 w)
{
    if (w == 0)
        return NULL;
    if ((u32)w >= 0x02000000u && rt_va_of_host((const void *)(uintptr_t)(u32)w))
        return (void *)(uintptr_t)(u32)w;
    return (void *)rt_addr((u32)w, 4);
}
static s16 *mh2_st_mv_ptr_ck2(EMW *em, u16 stg)
{
    s32 *t = mh2_ptr(D_008BF320[em->kind]);
    s32 *e;
    u8 *row;
    s16 i;

    if (t == NULL)
        return NULL;
    e = mh2_ptr(t[((u8 *)&game_w)[0x30]]);
    if (e == NULL)
        return NULL;
    while (e[0] != -1 && e[0] != ((u8 *)em)[0x964])
        e += 2;
    row = mh2_ptr(e[1]);
    if (row == NULL)
        return NULL;
    for (i = 0; i < 197; i++, row += 8) {
        u16 st = *(u16 *)row;
        if (st == 255 || sub_main_func_00379AC0(st) == sub_main_func_00379AC0(stg))
            return mh2_ptr(*(s32 *)(row + 4));
    }
    return NULL;
}

/* game 0x7083B0 (the monster's own stage) and 0x7084B0 (a given stage) */
static s16 *mh2_st_mv_ptr_ck(EMW *em) { return mh2_st_mv_ptr_ck2(em, em->stg); }

/* game 0x734260: may the monster go to stage s? Its own stage: yes. Else per kind (D_008BF840) a pointer per rank (0x3799A0 of
   game_w+0x30) to a u16 list ended by 0xFFFF: an entry from 10000 is that exact stage (minus 10000), below it a stage group
   (0x379AC0). No table or no list: no. */
extern s32 D_008BF840[];
static int game_func_00734260(EMW *em, u16 s)
{
    s32 *t;
    u16 *l;

    if (em->stg == s)
        return 1;
    t = mh2_ptr(D_008BF840[em->kind]);
    if (t == NULL)
        return 0;
    l = mh2_ptr(t[MH2_CMD_RANK()]);
    if (l == NULL)
        return 0;
    for (; *l != 0xFFFF; l++) {
        if (*l >= 10000) {
            if (*l - 10000 == s)
                return 1;
        } else if (sub_main_func_00379AC0(*l) == sub_main_func_00379AC0(s)) {
            return 1;
        }
    }
    return 0;
}

void game_func_007275D0(EMW *em) { em->x39A++; }
/* 0x1F: posture x388 == 1 (0x08 tests 0, 0x09 tests 2) */
MH2_COND(em_cmd_op1F, 0x1F, 0, em->x388 == 1)
/* 0x36: as 0x22 with the 3D distance */
MH2_COND(em_cmd_near_pos_ck_mh2_00729CE0, 0x36, 1, flvecCalcDistance(em->pos, em->tgt_pos) <= 100.0f * (f32)q[0])
/* 0x37: bit 0x200000 of the word at quest_w+0x28 (meaning unknown) */
MH2_COND(em_cmd_op37, 0x37, 0, *(s32 *)MH2V(0x00000000, 0x005D8288) & 0x200000)
/* 0x72: sub_main 0x39E400() == 1 (0 offline, rt_mh2.c; guess: "online"): the PC is offline, never true */
MH2_COND(game_func_007317C0, 0x72, 0, 0)
/* 0x74: a count byte against x949 & 0x7F, online only (0x39E400); offline it is false and clears nothing. Online path not written. */
MH2_COND(game_func_00731AF0, 0x74, 1, 0)
/* 0x77: the form in use (main 0x18DA70) is 0. No operand (docs/mh2/em_cmd.md guessed one byte: next_cmd_search gives 2) */
MH2_COND(game_func_0072F9C0, 0x77, 0, func_0018DA70() == 0)
/* 0x78: angle to the target player inside two bytes; not written yet: false (guess) */
MH2_COND(game_func_0072FC20, 0x78, 2, 0)
/* 0x7C: the rank (0x3799A0 of game_w+0x30) is 9 or 10 */
MH2_COND(game_func_0072FAF0, 0x7C, 0, (u16)(MH2_CMD_RANK() - 9) < 2)

static int sel_none(EMW *em, int v) { (void)em; (void)v; return 0; }
static int sel_rank(EMW *em, int v) { (void)em; return v == (u8)MH2_CMD_RANK(); }
/* 0x73 (x949 & 0x7F), 0x75 (byte EMW+0x8AF), 0x79 (the kind's function table): not written yet; no entry runs (the else, if
   any). Guess, until a monster needs them. 0x7A: select on the rank; 0x76: on main 0x18DA00. Selects match by equality (MH2's
   0x73/0x75/0x76/0x7A are ordered like G's: same result while the entries are sorted). */
u8 *em_cmd_op73(EMW *em, u8 *p) { return mh2_sel(em, p, 0x73, 3, sel_none); }
u8 *game_func_0072A370(EMW *em, u8 *p) { return mh2_sel(em, p, 0x75, 3, sel_none); }
/* main 0x18DA00: 0 / 1 / 2 by bits 0 / 1 of the byte at quest_w+0x549 (setter 0x18DA50(n): 1 << n; what it means is unknown) */
static int func_0018DA00(void)
{
    u8 b = *(u8 *)MH2V(0x00000000, 0x005D87A9);
    if (b & 1)
        return 0;
    return b & 2 ? 1 : 2;
}
static int sel_quest_bits(EMW *em, int v) { (void)em; return v == func_0018DA00(); }
u8 *em_cmd_op76(EMW *em, u8 *p) { return mh2_sel(em, p, 0x76, 3, sel_quest_bits); }
u8 *game_func_0072A760(EMW *em, u8 *p) { return mh2_sel(em, p, 0x7A, 3, sel_rank); }
u8 *game_func_0072A970(EMW *em, u8 *p) { return mh2_sel(em, p, 0x79, 4, sel_none); }
#endif

void em_cmd_init(EMW *em) {
    em->cmd_idx = 0;
    em->x822 = 0;
    em->x824 = 0;
    EM_FIELD(em, s8 *, 0x826) = 0;
    em->x84E = 0;
    em->x844 = -1;
#ifdef VERSION_MHG
    {   /* G (game.bin 0x584580): ten difficulty levels (game_w.x2E 0-10; 0 and 1 share), three below
         * MH1's; tables of 52 kinds. Written for the PC (agent A), not byte-checked. */
        extern u8 ***em_cmdg0_tbl[], ***em_cmdg1_tbl[], ***em_cmdg2_tbl[];
        static u8 ****const tbl[11] = { em_cmdg0_tbl, em_cmdg0_tbl, em_cmdg1_tbl, em_cmdg2_tbl, em_cmd0_tbl,
                                      em_cmd1_tbl, em_cmd2_tbl, em_cmd3_tbl, em_cmd4_tbl, em_cmd5_tbl, em_cmd6_tbl };
        if (game_w.x2E < 11)
            em->cmd_tbl = tbl[game_w.x2E][em->kind];
    }
    if (0)
#endif
    switch (*(u8 *)0x3F341E) {
    case 0:
    case 1:
        em->cmd_tbl = em_cmd0_tbl[em->kind];
        break;
    case 2:
        em->cmd_tbl = em_cmd1_tbl[em->kind];
        break;
    case 3:
        em->cmd_tbl = em_cmd2_tbl[em->kind];
        break;
    case 4:
        em->cmd_tbl = em_cmd3_tbl[em->kind];
        break;
    case 5:
        em->cmd_tbl = em_cmd4_tbl[em->kind];
        break;
    case 6:
        em->cmd_tbl = em_cmd5_tbl[em->kind];
        break;
    case 7:
        em->cmd_tbl = em_cmd6_tbl[em->kind];
        break;
    }
    em->cmd_pc = em_cmd_top(em);
    em->x928 = -1;
    em->x929 = -1;
    em->x92D = -1;
    em->x92C = -1;
    em->x92F = EM_STG_NONE;
    em->x92E = EM_STG_NONE;
    em->x854 = 0;
    em_atk_bit = 0;
    em->cmd_top = em->cmd_pc;
    em->x827 = 0;
    em->x828 = 0;
    em->x829 = 0;
    em->x881 = 0;
    em->x882 = 0;
    em->x883 = 0;
}

void em_cmd_ck(EMW *em) {
    u16 run = 1;
    u8 *p;
    int n = 0;
    s32 a;
    u16 b;
    u8 *q;

#ifdef VERSION_MH2
    if (em->mode != 5 && em->mode != 6) {     /* MH2 (game 0x726380) skips mode 6 too */
#else
    if (em->mode != 5) {
#endif
        em->x8BD = 0;
        reset_flag_ck(em);
        if ((p = cancel_prog_ck(em)) == NULL) {
            p = set_cmd(em);
        }
#ifdef VERSION_MH2
        p = mh2_route_go(em, p);
#endif
        while (run) {
            n++;
            if (n >= 0x3E8) {
                em->x9DA = 2;
            }
            if (em->x9DA != 0) {
                em_cmd_reset(em);
                break;
            }
            if (p == NULL) {
                em->x9DA = 0;
                em_cmd_reset(em);
                break;
            }
#ifdef VERSION_MH2
            if (p != NULL)
                mh2_cmd_trace(em, p);
#endif
            switch (*p) {                  /* irregular */
                case 0x1:
                    p = em_cmd_kehai_ck(em, p + 1);
                    break;
                case 0x2:
                    p = em_cmd_ninshiki_ck(em, p + 1);
                    break;
                case 0x3:
                    p = em_cmd_area_move_ck(em, p + 1);
                    break;
                case 0x4:
                    em->cmd_idx = 0;
                    p = em_cmd_top(em);
                    break;
                case 0x5:
                    p++;
                    a = *p++;
                    b = *p++;
                    em->x82B = *p++;
                    if (em->x8C3 == 0) {
                        em_type_act_set(em, a, b, 1);
                    }
                    ret_cmd(em, p);
                    run = 0;
                    break;
                case 0x6:
                    p = em_cmd_target_set(em, p + 1);
                    break;
                case 0x7:
                    p = em_cmd_main_jump(em, p + 1);
                    break;
                case 0x8:
                    p = em_cmd_stand_ck(em, p + 1);
                    break;
                case 0x9:
                    p = em_cmd_fly_ck(em, p + 1);
                    break;
                case 0xA:
                    p = em_cmd_body_status_set(em, p + 1);
                    break;
                case 0xB:
                    p = em_cmd_mode_ck(em, p + 1);
                    break;
                case 0xC:
                    p = em_cmd_flag_set(em, p + 1);
                    break;
                case 0xD:
                    p = em_cmd_flag_clear(em, p + 1);
                    break;
                case 0xE:
                    p = em_cmd_stage_no_ck(em, p + 1);
                    break;
                case 0xF:
                    p = em_cmd_route_set(em, p + 1);
                    break;
                case 0x10:
                    p = em_cmd_route_ck(em, p + 1);
                    break;
                case 0x11:
                    p = em_cmd_kehai_pl_set(em, p + 1);
                    break;
                case 0x12:
                    p = em_cmd_find_ck(em, p + 1);
                    break;
                case 0x13:
                    p = em_cmd_pl_target_set(em, p + 1);
                    break;
                case 0x14:
                    p = em_cmd_angle_ck(em, p + 1);
                    break;
                case 0x15:
                    p = em_cmd_stage_no_sel(em, p + 1);
                    break;
                case 0x16:
                    p = em_cmd_action_set(em, p + 1);
                    break;
                case 0x17:
                    p = em_cmd_area_route_set(em, p + 1);
                    break;
                case 0x18:
                    p = em_cmd_area_route_move(em, p + 1);
                    break;
                case 0x19:
                    p = em_cmd_area_route_ck(em, p + 1);
                    break;
                case 0x1A:
                    p = em_cmd_escape_area_set(em, p + 1);
                    break;
                case 0x1B:
                    p = em_cmd_mind_ck(em, p + 1);
                    break;
                case 0x1C:
                    p = em_cmd_mind_no_ck(em, p + 1);
                    break;
                case 0x1D:
                    p = em_cmd_mind_sel(em, p + 1);
                    break;
                case 0x1E:
                    p = em_cmd_mind_move_end(em, p + 1);
                    break;
                case 0x20:
                    p = em_cmd_pl_ang_sel(em, p + 1);
                    break;
                case 0x21:
                    p = em_cmd_thirst_ck(em, p + 1);
                    break;
                case 0x22:
                    p = em_cmd_near_pos_ck(em, p + 1);
                    break;
                case 0x23:
                    p = em_cmd_emtype_ck(em, p + 1);
                    break;
                case 0x24:
                    p = em_cmd_repeat_cnt_set(em, p + 1);
                    break;
                case 0x25:
                    p = em_cmd_repeat_cnt_clr(em, p + 1);
                    break;
                case 0x26:
                    p = em_cmd_demo_flag_set(em, p + 1);
                    break;
                case 0x27:
                    p = em_cmd_type_sel(em, p + 1);
                    break;
                case 0x28:
                    p = em_cmd_all_pl_same_stage_ck(em, p + 1);
                    break;
                case 0x29:
                    p = em_cmd_stay_timer_ck(em, p + 1);
                    break;
                case 0x2A:
                    p = em_cmd_runaway_timer_ck(em, p + 1);
                    break;
                case 0x2B:
                    p = em_cmd_flag_ck(em, p + 1);
                    break;
                case 0x2C:
#ifdef VERSION_MHG
                    p = game_func_005885E0(em, p + 1);  /* G: select by species; the kind select moved to 0x70 */
#else
                    p = em_cmd_myemtype_sel(em, p + 1);
#endif
                    break;
                case 0x2D:
                    p = em_cmd_smell_set(em, p + 1);
                    break;
                case 0x2E:
                    p = em_cmd_search_data_set(em, p + 1);
                    break;
                case 0x2F:
                    p = em_cmd_egg_ck(em, p + 1);
                    break;
                case 0x30:
                    p = em_cmd_egg_cancel_ck(em, p + 1);
                    break;
                case 0x31:
                    p = em_cmd_yobi_pos_set(em, p + 1);
                    break;
                case 0x32:
                    p = em_cmd_body_status_ck(em, p + 1);
                    break;
                case 0x33:
                    p = em_cmd_body_status_sel(em, p + 1);
                    break;
                case 0x34:
                    p = em_cmd_act_st_ck(em, p + 1);
                    break;
                case 0x35:
                    p = em_cmd_ikari_ck(em, p + 1);
                    break;
                case 0x38:
                    p = em_cmd_water_ck(em, p + 1);
                    break;
                case 0x39:
                    p = em_cmd_eye_dmg_ck(em, p + 1);
                    break;
                case 0x3A:
                    p = em_cmd_sensor_ck(em, p + 1);
                    break;
                case 0x3B:
                    p = em_cmd_boss_work_ck(em, p + 1);
                    break;
                case 0x3C:
                    p = em_cmd_boss_atk_ck(em, p + 1);
                    break;
                case 0x3D:
                    p = em_cmd_before_stage_ck(em, p + 1);
                    break;
                case 0x3E:
                    p = em_cmd_before_stage_sel(em, p + 1);
                    break;
                case 0x3F:
                    p = em_cmd_ground_area_move(em, p + 1);
                    break;
                case 0x40:
                    p = em_cmd_em_mode_change(em, p + 1);
                    break;
                case 0x41:
                    p = em_cmd_em_hp_vital_add(em, p + 1);
                    break;
                case 0x42:
                    p = em_cmd_horm_pos_ang_ck(em, p + 1);
                    break;
                case 0x44:
                    p = em_cmd_boss_same_stage_ck(em, p + 1);
                    break;
                case 0x45:
                    p = em_cmd_pl_fishing_ck(em, p + 1);
                    break;
                case 0x46:
                    p = em_cmd_target_pl_act_ck(em, p + 1);
                    break;
                case 0x47:
                    p = em_cmd_fish_ok_ck(em, p + 1);
                    break;
                case 0x48:
                    p = em_cmd_timer_set(em, p + 1);
                    break;
                case 0x49:
                    p = em_cmd_pl_land_target(em, p + 1);
                    break;
                case 0x4A:
                    p = em_cmd_pl_look_ck(em, p + 1);
                    break;
                case 0x4B:
                    p = em_cmd_kehai_clear(em, p + 1);
                    break;
                case 0x4C:
                    p = em_cmd_hate_clear(em, p + 1);
                    break;
                case 0x4D:
                    p = em_cmd_horm_pos_set(em, p + 1);
                    break;
                case 0x4E:
                    p = em_cmd_thirst_add(em, p + 1);
                    break;
                case 0x4F:
                    p = em_cmd_hungry_add(em, p + 1);
                    break;
                case 0x50:
                    p = em_cmd_suimin_add(em, p + 1);
                    break;
                case 0x51:
                    p = em_cmd_swim_ck(em, p + 1);
                    break;
                case 0x52:
                    p = em_cmd_all_pl_target_sel(em, p + 1);
                    break;
                case 0x53:
                    p = em_cmd_samestage_pl_target_sel(em, p + 1);
                    break;
                case 0x54:
                    p = em_cmd_target_pl_samestage_ck(em, p + 1);
                    break;
                case 0x55:
                    p = em_cmd_target_pl_hate_high_ck(em, p + 1);
                    break;
                case 0x56:
                    p = em_cmd_quest_no_ck(em, p + 1);
                    break;
                case 0x57:
                    p = em_cmd_quest_no_sel(em, p + 1);
                    break;
                case 0x58:
                    p = em_cmd_boss_pl_target_set(em, p + 1);
                    break;
                case 0x59:
                    p = em_cmd_tenjo_ck(em, p + 1);
                    break;
                case 0x5A:
                    p = em_cmd_target_land_no_ck(em, p + 1);
                    break;
                case 0x5B:
                    p = em_cmd_ninshiki_timer_sub(em, p + 1);
                    break;
                case 0x5C:
                    p = em_cmd_tenjostage_ck(em, p + 1);
                    break;
                case 0x5D:
                    p = em_cmd_smell_set_ck(em, p + 1);
                    break;
                case 0x5E:
                    p = em_cmd_my_floor_ck(em, p + 1);
                    break;
                case 0x5F:
                    p = em_cmd_st25_pl_target_sel(em, p + 1);
                    break;
                case 0x60:
                    p = em_cmd_st25_gate_ck(em, p + 1);
                    break;
                case 0x61:
                    p = em_cmd_runaway_timer_set(em, p + 1);
                    break;
                case 0x62:
                    p = em_cmd_dansa_sel(em, p + 1);
                    break;
                case 0x63:
                    p = em_cmd_male_ck(em, p + 1);
                    break;
                case 0x64:
                    p = em_cmd_target_pl_hate_ck(em, p + 1);
                    break;
                case 0x65:
                    p = em_cmd_all_pl_hate_clear(em, p + 1);
                    break;
                case 0x66:
                    p = em_cmd_pl_ride_ck(em, p + 1);
                    break;
                case 0x67:
                    p = em_cmd_em_master_ck(em, p + 1);
                    break;
                case 0x68:
                    p = em_cmd_em_cmd_reset(em, p + 1);
                    break;
                case 0x80:
                    p = em_cmd_rnd32(em, p + 1);
                    break;
                case 0x81:
                    p = em_cmd_contents(em, p + 1);
                    break;
                case 0x82:
                    p = em_cmd_sub_contents(em, p + 1);
                    break;
                case 0x83:
                    p = em_cmd_range_ck(em, p + 1);
                    break;
                case 0x84:
#ifdef VERSION_MH2
                case 0x7B:
                    game_func_007275D0(em);     /* MH2: 0x84 and 0x7B count in x39A */
#endif
                    p += 1;
                    break;
                case 0xFF:
                    p = em_cmd_end_command(em, p + 1);
                    break;
                case 0x90:
                    p = em_cmd_position_set(em, p + 1);
                    break;
                case 0x91:
                    p = em_cmd_vec_set(em, p + 1);
                    break;
                case 0x92:
                    p = em_cmd_demo_start(em, p + 1);
                    break;
                case 0x93:
                    p = em_cmd_wait_set(em, p + 1);
                    break;
                case 0x94:
                    p = em_cmd_em_atk_bit(em, p + 1);
                    break;
#ifdef VERSION_MHG      /* G's new commands (game.bin em_cmd_ck 0x584780) */
                case 0x69:
                    p = game_func_0058A020(em, p + 1);
                    break;
                case 0x70:
                    p = em_cmd_myemtype_sel(em, p + 1);
                    break;
                case 0x71:
                    p = game_func_0058DF20(em, p + 1);
                    break;
                case 0x99:
                    p = game_func_0058DD00(em, p + 1);
                    break;
#endif
#ifdef VERSION_MH2      /* MH2's new commands (game 0x726380; names as src/mh2/game/em_cmd_ck.c) */
                case 0x1F:
                    p = em_cmd_op1F(em, p + 1);
                    break;
                case 0x36:
                    p = em_cmd_near_pos_ck_mh2_00729CE0(em, p + 1);
                    break;
                case 0x37:
                    p = em_cmd_op37(em, p + 1);
                    break;
                case 0x72:
                    p = game_func_007317C0(em, p + 1);
                    break;
                case 0x73:
                    p = em_cmd_op73(em, p + 1);
                    break;
                case 0x74:
                    p = game_func_00731AF0(em, p + 1);
                    break;
                case 0x75:
                    p = game_func_0072A370(em, p + 1);
                    break;
                case 0x76:
                    p = em_cmd_op76(em, p + 1);
                    break;
                case 0x77:
                    p = game_func_0072F9C0(em, p + 1);
                    break;
                case 0x78:
                    p = game_func_0072FC20(em, p + 1);
                    break;
                case 0x79:
                    p = game_func_0072A970(em, p + 1);
                    break;
                case 0x7A:
                    p = game_func_0072A760(em, p + 1);
                    break;
                case 0x7C:
                    p = game_func_0072FAF0(em, p + 1);
                    break;
#endif
                default:
                    em_cmd_reset(em);
                    run = 0;
                    break;
                }
        }
        em->cmd_ofs = em->cmd_pc - em->cmd_top;
    }
}

u8 *em_cmd_kehai_ck(EMW *em, u8 *p) {
    u8 *q;
    int i;
    int cnt;
    u8 n;

    q = p;
    switch (*q) {
    case 0:
        n = *(u8 *)MH2V(0x3F34C3, 0x6ADCEE);
        q += 1;
        i = 0;
        cnt = 0;
        for (; i < n; i++) {
            if (em->x914 & (1 << i)) {
                cnt += 1;
            }
        }
        if (cnt == 0) {
            CMD_SKIP(em, q, 1);
        }
        break;
    case 1:
        q = else_ck(em, q + 1, 1);
        break;
    case 2:
        q += 1;
        break;
    }
    return q;
}

u8 *em_cmd_ninshiki_ck(EMW *em, u8 *p) {
    u8 *q;

    q = p;
    switch (*q) {
    case 0:
        q += 1;
        if (em->x88F == 0) {
            em->x844 = -1;
            CMD_SKIP(em, q, 2);
        }
        break;
    case 1:
        q = else_ck(em, q + 1, 2);
        break;
    case 2:
        q += 1;
        break;
    }
    return q;
}

#ifdef VERSION_MH2
/* MH2 (game 0x727840): passes when the target stage x73A (u16) is not the monster's own, not 0xFFFF, and allowed for the kind
   (game 0x734260; G read em_area_mv_tbl[kind][stage]). When not: the target fields are cleared, as G. */
u8 *em_cmd_area_move_ck(EMW *em, u8 *p) {
    u8 *q = p;
    u16 stg;

    switch (*q) {
    case 0:
        stg = em->x73A;
        q += 1;
        if (em->stg != stg && stg != 0xFFFF && game_func_00734260(em, stg) == 1) {
            break;
        }
        em->x827 = 0;
        em->x828 = 0;
        em->x829 = 0;
        em->x881 = 0;
        em->x882 = 0;
        em->x883 = 0;
        CMD_SKIP(em, q, 3);
        break;
    case 1:
        q = else_ck(em, q + 1, 3);
        break;
    case 2:
        q += 1;
        break;
    }
    return q;
}
#else
u8 *em_cmd_area_move_ck(EMW *em, u8 *p) {
    u16 stg;
    u8 *q;
    u8 v;
    u8 *tbl;

    q = p;
    switch (*q) {
    case 0:
        tbl = em_area_mv_tbl[em->kind];
        stg = em->x73A;
        q += 1;
        if (em->stg == stg || stg == 0xFF) {
            goto clr;
        }
        v = tbl[stg];
        switch (v) {
        case 1:
            break;
        case 2:
            break;
        case 0:
        clr:
            em->x827 = 0;
            em->x828 = 0;
            em->x829 = 0;
            em->x881 = 0;
            em->x882 = 0;
            em->x883 = 0;
            CMD_SKIP(em, q, 3);
            break;
        }
        break;
    case 1:
        q = else_ck(em, q + 1, 3);
        break;
    case 2:
        q += 1;
        break;
    }
    return q;
}
#endif

u8 *em_cmd_main_jump(EMW *em, u8 *p) {
    em->cmd_idx = *p;
    return em_cmd_top(em);
}

u8 *em_cmd_stand_ck(EMW *em, u8 *p) {
    u8 *q;

    q = p;
    switch (*q++) {
    case 0:
        if (em->x388 != 0) {
            CMD_SKIP(em, q, 8);
        }
        break;
    case 1:
        q = else_ck(em, q, 8);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_fly_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a2;
    u8 temp_v1;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        if (em->x388 != 2) {
            CMD_SKIP(em, var_a1, 9);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 9);
        break;
    case 2:
        break;
    }
    return var_a1;
}

u8 *em_cmd_body_status_set(EMW *em, u8 *p) {
    EM_FIELD(em, u8 *, 0x762) = (u8) *p;
    return p + 1;
}

u8 *em_cmd_mode_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    u8 v;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        v = *var_a1;
        var_a1 += 1;
        em->x838 = (u8) em->x888;
        if (em->x888 != v) {
            CMD_SKIP(em, var_a1, 0xB);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0xB);
        break;
    case 2:
        break;
    }
    return var_a1;
}

#ifdef VERSION_MHG
/* G (game 0x585F20, 0x586070, 0x588360): the flags of kinds 7 and 0xF also belong to their G
 * subspecies 0x32 and 0x2D */
#define EM_KIND_7(k) ((k) == 7 || (k) == 0x32)
#define EM_KIND_F(k) ((k) == 0xF || (k) == 0x2D)
#else
#define EM_KIND_7(k) ((k) == 7)
#define EM_KIND_F(k) ((k) == 0xF)
#endif

u8 *em_cmd_flag_set(EMW *em, u8 *p) {
    u8 kind;
    u8 val;
    s32 i;
    s32 n;
    u8 *ex;

    kind = *p++;
    val = *p++;
    if (kind == 0) {
        kind = 1;
        n = 7;
    } else {
        n = 1;
    }
    ex = em->ex;
    {
        for (i = 0; i < n; i++, kind++) {
            switch (kind) {
            case 1:
                em->x88B = val;
                break;
            case 2:
                *(u8 *)&em->x8C0 = val;
                break;
            case 3:
                em->x9E1 = (s8)val;
                break;
            case 4:
                em->x83A = val;
                break;
            case 5:
                if (EM_KIND_7(em->kind) && em->x8C3 == 0) {
                    EM_FIELD(em, u8 *, 0x45C) = val;
                }
                break;
            case 6:
                if (EM_KIND_F(em->kind) && em->x8C3 == 0) {
                    ex[0x44] = val;
                }
                break;
            case 7:
                if (EM_KIND_F(em->kind) && em->x8C3 == 0) {
                    ex[0x45] = val;
                }
                break;
            }
                    }
    }
    return p;
}

u8 *em_cmd_flag_clear(EMW *em, u8 *p) {
    s32 i;
    s32 n;
    u8 *ex;
    u8 kind;

    kind = *p++;
    if (kind == 0) {
        kind = 1;
        n = 7;
    } else {
        n = 1;
    }
    ex = em->ex;
    for (i = 0; i < n; i++, kind++) {
        switch (kind) {
        case 1:
            em->x88B = 0;
            break;
        case 2:
            em->x8C0 = 0;
            break;
        case 3:
            em->x9E1 = 0;
            break;
        case 4:
            em->x83A = 0;
            break;
        case 5:
            if (EM_KIND_7(em->kind) && em->x8C3 == 0) {
                EM_FIELD(em, u8 *, 0x45C) = 0;
            }
            break;
        case 6:
            if (EM_KIND_F(em->kind) && em->x8C3 == 0) {
                ex[0x44] = 0;
            }
            break;
        case 7:
            if (EM_KIND_F(em->kind) && em->x8C3 == 0) {
                ex[0x45] = 0;
            }
            break;
        }
            }
    return p;
}

u8 *em_cmd_stage_no_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    u8 v;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
#ifdef VERSION_MH2      /* MH2 (game 0x7281A0): 2-byte stage, in its current form (0x379B20) */
        {
            u16 st = em->stg;
            u16 w = sub_main_func_00379B20(CMD_BE16(var_a1));
            var_a1 += 2;
            if (st != w) {
                CMD_SKIP(em, var_a1, 0xE);
            }
        }
#else
        v = *var_a1;
        var_a1 += 1;
        if (em->stg != v) {
            CMD_SKIP(em, var_a1, 0xE);
        }
#endif
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0xE);
        break;
    case 2:
        break;
    }
    return var_a1;
}

u8 *em_cmd_route_set(EMW *em, u8 *p) {
    EM_STG_POS *s;
    u8 max;
    u8 kind;

    em->x92A = 0;
    em->x830 = *p++;
    max = *p++;
    em->x831 = *p++;
    em->x832 = *p++;
    em->x833 = *p++;
    ret_cmd(em, p);
    em->x83B |= 1;
    kind = em->x830;
    switch (kind) {
    case 0:
    case 1:
    case 2:
        s = gp_ck(em, em->area->x4, em->stg);
        if (s == NULL) {
            em->x83B &= 0xFE;
            return p;
        }
        if (s->num < max) {
            max = s->num;
        }
        em->x929 = max;
        em->x92B = s->num;
        em->cmd_route = route_ptr_set(em, em->x832);
        break;
    default:
        break;
    }

    return em->cmd_route;
}

u8 *em_cmd_route_ck(EMW *em, u8 *p) {
    u8 list[16];
    s8 n;
    s8 i;

    switch (em->x830) {
    case 0:
        if (em->x928 == -1 || em->x928 >= em->x92B) {
            i = 0;
            n = 0;
            for (; i < em->x92B; i++) {
                list[n] = i;
                n++;
            }
            if (n == 0) {
                em->x928 = 0;
                em_cmd_reset(em);
            } else {
                em->x928 = list[(s8)(em->x39A % n)];
            }
        }
        break;
    case 1:
        if (em->x928 == -1 || em->x928 >= em->x92B) {
            em->x928 = *option_route_ptr_set(em, em->x831);
        }
        break;
    case 2:
        if (em->x928 == -1 || em->x928 >= em->x92B) {
            em->x928 = 0;
        }
        break;
    }
    em->x827 = 2;
    em->x828 = 1;
    em->x829 = em->x928;
    return p;
}

u8 *em_cmd_kehai_pl_set(EMW *em, u8 *p) {
    int i;

    for (i = 0; i < *(u8 *)MH2V(0x3F34C3, 0x6ADCEE); i++) {
        if (em->x915 & (1 << i)) {
            em->x829 = i;
        }
    }
    if (em->x8C3 == 0) {
        em->x884 = 2;
    }
    em->x827 = 1;
    em->x828 = 0;
    return p;
}

u8 *em_cmd_find_ck(EMW *em, u8 *p) {
    int i;

    for (i = 0; i < *(u8 *)MH2V(0x3F34C3, 0x6ADCEE); i++) {
        if (em->x88F & (1 << i)) {
            em->x829 = i;
            em->x844 = em->x829;
        }
    }
    em->x827 = 1;
    em->x828 = 0;
    if (em->x8C3 == 0) {
        em->x885 = 2;
    }
    em->x83B &= 0xEE;
    return p;
}

u8 *em_cmd_pl_target_set(EMW *em, u8 *p) {
    em->x827 = 1;
    em->x828 = 0;
    if (em->x844 == -1) {
        em->x829 = EM_STG_NONE;
    } else {
        em->x829 = em->x844 & 0xF;
    }
    return p;
}

u8 *em_cmd_angle_ck(EMW *em, u8 *p) {
    f32 sp70[3];
    f32 sp60[3];
    s32 temp_s0;
    s32 var_a0;
    s32 var_s1;
    u8 *temp_v0;
    u8 *temp_v0_2;
    u8 *var_s2;
    u8 *var_v0;
    u8 temp_a0;
    u8 temp_s4;
    u8 temp_v1;
    u8 temp_v1_2;

    var_s2 = p;
    switch (*var_s2++) {
    case 0:
        var_s1 = 0;
        temp_s0 = (s32)(0.5f + ((65536.0f * (f32) *(s8 *)var_s2) / 360.0f)) & 0xFFFF;
        var_s2 += 1;
        if ((em->x827 == 1) && (em->x828 == 0) && (temp_s4 = em->x829, (temp_s4 != -1U))) {
            em_pl_pos_set(em, temp_s4, sp70);
            World_calc2(player_work[temp_s4].stg, sp70, sp60);
            var_a0 = ((Em_Calc_angY(em->x754, sp60) & 0xFFFF) - em->ang[1]) & 0xFFFF;
            if (var_a0 >= 0x8001) {
                var_a0 = (0x10000 - var_a0) & 0xFFFF;
            }
            if ((temp_s0 & 0xFFFF) > (var_a0 & 0xFFFF)) {
                var_s1 = 1;
            }
        } else {
            var_s1 = 1;
        }
        if (var_s1 == 0) {
            if ((EM_FIELD(var_s2, u8 *, 0) == 0x14) && (EM_FIELD(var_s2, u8 *, 1) == 1)) {
                temp_v0 = next_cmd_search(em, var_s2);
                if ((EM_FIELD(temp_v0, u8 *, 0) == 0x14) && (EM_FIELD(temp_v0, u8 *, 1) == 2)) {
                    var_v0 = next_cmd_search(em, temp_v0);
                } else {
                    var_v0 = next_cmd_search(em, cmd_end_search(em, temp_v0, 0x14, 2));
                }
                goto block_33;
            }
        } else {
loop_22:
            temp_a0 = EM_FIELD(var_s2, u8 *, 0);
            if ((temp_a0 != 0x14) || (EM_FIELD(var_s2, u8 *, 1) != 1)) {
                if (temp_a0 == 0x14) {
                    if (EM_FIELD(var_s2, u8 *, 1) != 2) {
                        goto block_27;
                    }
                } else {
block_27:
                    var_s2 = cmd_end_search(em, var_s2, 0x14, 2);
                    goto loop_22;
                }
            }
            temp_v0_2 = next_cmd_search(em, var_s2);
            temp_v1_2 = EM_FIELD(temp_v0_2, u8 *, 0);
            var_s2 = temp_v0_2;
            if ((temp_v1_2 == 0x14) && (EM_FIELD(var_s2, u8 *, 1) == 2)) {
                var_v0 = next_cmd_search(em, var_s2);
block_33:
                var_s2 = var_v0;
            }
        }
        break;
    case 1:
        var_v0 = else_ck(em, var_s2, 0x14);
        goto block_33;
    case 2:
        break;
    }
    return var_s2;
}

#ifdef VERSION_MH2
/* MH2 (game 0x728AD0): entries are 2-byte stages; one runs when its group (0x379AC0) is the monster's stage's group. Equality only,
   every entry is tested (G stopped at the first larger value). Case 1 skips its 2-byte value. */
static int sel_stage_group(EMW *em, int v) {
    return sub_main_func_00379AC0(v) == sub_main_func_00379AC0(em->stg);
}
u8 *em_cmd_stage_no_sel(EMW *em, u8 *p) { return mh2_sel16(em, p, 0x15, sel_stage_group); }
#else
CMD_SEL_FUNC(em_cmd_stage_no_sel, 0x15, u8, u8, em->stg)
#endif

u8 *em_cmd_action_set(EMW *em, u8 *p) {
    em->x845 = *p;
    em->cmd_p840 = p + 1;
    p = action_ptr_set(em, em->x845);
    em->cmd_top = p;
    return p;
}

u8 *em_cmd_area_route_set(EMW *em, u8 *p) {
    if (em->x92C != -1) {
        return p + 4;
    }
    em->x846 = *p++;
    em->x92C = *p++;
    em->x847 = *p++;
    em->x84C = *p++;
    em->x92D = 0;
    if (em->x92C == 0) {
        em->x92C = -1;
        return p;
    }
    return p;
}

u8 *em_cmd_area_route_move(EMW *em, u8 *p) {
    u16 done;
    u8 v;

    done = 0;
    if (em->x92C == -1) {
        return p;
    }
    em->x84D = 1;
    em->x92E = EM_STG_NONE;
    for (;;) {
#ifdef VERSION_MH2      /* MH2 (game 0x728D20): u16 route lists (0x8000 = a random pick), each stage in its current form (0x379B20) */
        {
            u16 w = ((u16 *)area_route_ptr_set(em, em->x846))[em->x92D];
            if (w >= 0x8000) {
                em->x92F = sub_main_func_00379B20(*(u16 *)area_route_rnd32(em, (u8 *)em->cmd_tbl[7][w & 0x7FFF]));
            } else {
                em->x92F = sub_main_func_00379B20(w);
            }
        }
#else
        v = area_route_ptr_set(em, em->x846)[em->x92D];
        if (v >= 0x80) {
            em->x92F = *area_route_rnd32(em, (u8 *)em->cmd_tbl[7][v & 0x7F]);
        } else {
            em->x92F = v;
        }
#endif
        if (em->x92F == em->stg) {
            em->x92D = em->x92D + 1;
            if (!(em->x92C > em->x92D)) {
                if (em->x84C == 0) {
                    done = 1;
                    em->x92D = -1;
                    em->x92C = -1;
                } else {
                    em->x92D = 0;
                }
            }
            if ((done & 0xFF) == 1) {
                return p;
            }
            continue;
        }
        break;
    }
    em->cmd_p848 = p;
    p = area_move_ptr_set(em, em->x847);
    em->cmd_top = p;
    return p;
}

u8 *em_cmd_area_route_ck(EMW *em, u8 *p) {
#ifdef VERSION_MH2
    u16 temp_v1;        /* MH2: x92F / x828 / x829 are u16 */
#else
    u8 temp_v1;
#endif

    EM_FIELD(em, s8 *, 0x827) = 3;
    temp_v1 = em->x92F;
    em->x829 = temp_v1;
    em->x828 = temp_v1;
    return p;
}

#ifdef VERSION_MH2
/* MH2 (game 0x728EA0): flee toward stage T (2 bytes). Up to 20 hops: from the current list of neighbours (0x7083B0, then 0x7084B0
   of the last hop's stage), take T if it is a neighbour; else the neighbour whose direction from the monster's stage (always
   em->stg's centre, as the original) is closest to T's, not the one avoided (first x92E, then the previous hop); stop at the
   first stage the kind may go to (0x734260) or where there is no list. Every stage in its current form (0x379B20). */
u8 *em_cmd_escape_area_set(EMW *em, u8 *p) {
    u16 T = CMD_BE16(p);
    u16 c = T;
    u16 avoid = em->x92E;
    u16 prev = em->stg;
    s16 *conn;
    s16 ids[8];
    f32 cur[3], tgt[3], vec[8][3];
    u16 ang0, a, d, bestd = 0;
    EM_STG_BOX *b;
    int hop, i, n, best;

    em->x827 = 3;
    conn = mh2_st_mv_ptr_ck(em);
    if (conn == NULL) {
        em->x92F = sub_main_func_00379B20(c);
        goto done;
    }
    for (hop = 0; hop < 20; hop++) {
        for (i = 0; i < 8 && conn[i] != -1; i++) {      /* (the original reads 8 entries, past the end marker too) */
            if (sub_main_func_00379B20(T) == sub_main_func_00379B20(conn[i])) {
                em->x92F = sub_main_func_00379B20(T);
                goto done;
            }
        }
        b = Stage_data_get(em->stg);
        cur[0] = b->x + b->w / 2.0f;
        cur[2] = b->z + b->d / 2.0f;
        b = Stage_data_get(T);
        tgt[0] = b->x + b->w / 2.0f;
        tgt[2] = b->z + b->d / 2.0f;
        for (n = 0; n < 8 && conn[n] != -1; n++) {
            b = Stage_data_get(conn[n]);
            ids[n] = conn[n];
            vec[n][0] = b->x + b->w / 2.0f;
            vec[n][2] = b->z + b->d / 2.0f;
        }
        if (n == 1) {
            c = sub_main_func_00379B20(ids[0]);
        } else {
            ang0 = Em_Calc_angY(cur, tgt);
            best = -1;
            for (i = 0; i < n; i++) {
                if (avoid != 0xFFFF && avoid == sub_main_func_00379B20(conn[i])) {
                    continue;
                }
                a = Em_Calc_angY(cur, vec[i]);
                d = a - ang0;
                if (d >= 0x8001) {
                    d = 0x10000 - d;
                }
                if (best == -1 || d < bestd) {
                    best = i;
                    bestd = d;
                }
            }
            if (best >= 0 && conn[best] != -1) {    /* (the original reads conn[-1] when all were skipped) */
                c = conn[best];
            }
        }
        if (game_func_00734260(em, sub_main_func_00379B20(c)) == 1) {
            em->x92F = sub_main_func_00379B20(c);
            goto done;
        }
        avoid = prev;
        prev = sub_main_func_00379B20(c);
        conn = mh2_st_mv_ptr_ck2(em, c);
        if (conn == NULL) {
            em->x92F = sub_main_func_00379B20(c);
            goto done;
        }
    }
done:
    em->x829 = em->x92F;
    em->x828 = em->x92F;
    return p + 2;
}
#else
u8 *em_cmd_escape_area_set(EMW *em, u8 *p) {
    f32 cur[3];
    f32 tgt[3];
    f32 vec[8][3];
    u16 ang0;
    u16 ang[8];
    u16 diff[8];
    s8 *conn;
    EM_STG_BOX *b;
    s32 i;
    s32 n;
    s32 best;
    u16 bestd;
    s8 id;
    u8 target;
    u8 v;

    target = *p;
    em->x827 = 3;
    conn = st_mv_ptr_ck(em);
    if (conn != 0) {
        i = 0;
        for (;;) {
            if (target == conn[i]) {
                break;
            }
            i += 1;
            if (i >= 8) {
                b = Stage_data_get(em->stg);
                cur[0] = b->x + b->w / 2.0f;
                cur[2] = b->z + b->d / 2.0f;
                b = Stage_data_get(target);
                tgt[0] = b->x + b->w / 2.0f;
                tgt[2] = b->z + b->d / 2.0f;
                conn = st_mv_ptr_ck(em);
                i = 0;
                n = 0;
                for (;;) {
                    id = conn[i];
                    if (id == -1) {
                        break;
                    }
                    b = Stage_data_get(id);
                    i += 1;
                    n = (s8)(n + 1);
                    vec[n - 1][0] = b->x + b->w / 2.0f;
                    vec[n - 1][2] = b->z + b->d / 2.0f;
                    if (i >= 8) {
                        break;
                    }
                }
                if (n != 1) {
                    best = -1;
                    ang0 = Em_Calc_angY(cur, tgt);
                    for (i = 0; i < n; i++) {
                        if (em->x92E != EM_STG_NONE && em->x92E == conn[i]) {
                            continue;
                        }
                        ang[i] = Em_Calc_angY(cur, vec[i]);
                        diff[i] = ang[i] - ang0;
                        if (diff[i] >= 0x8001) {
                            diff[i] = 0x10000 - diff[i];
                        }
                        if ((s8)best == -1) {
                            bestd = diff[i];
                            best = (s8)i;
                        } else if (diff[i] < bestd) {
                            best = (s8)i;
                            bestd = diff[i];
                        }
                    }
                    id = conn[(s8)best];
                    if (id != -1) {
                        target = id;
                    }
                }
                break;
            }
        }
    }
    em->x92F = target;
    v = em->x92F;
    em->x829 = v;
    em->x828 = v;
    return p + 1;
}
#endif

u8 *em_cmd_mind_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    u8 v;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        v = *var_a1;
        var_a1 += 1;
        if (v != em->x889) {
            CMD_SKIP(em, var_a1, 0x1B);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0x1B);
        break;
    case 2:
        break;
    }
    return var_a1;
}

#ifdef VERSION_MH2
/* MH2 (game 0x729400): a different command under G's opcode: a select on hit points in percent (x302 * 100 / x792); the
   first entry whose threshold byte is above the percent runs */
static int sel_hp_below(EMW *em, int v) {
    int pct = em->x792 != 0 ? (u8)(em->x302 * 100 / em->x792) : 0;
    return pct < v;
}
u8 *em_cmd_mind_no_ck(EMW *em, u8 *p) { return mh2_sel(em, p, 0x1C, 3, sel_hp_below); }
#else
u8 *em_cmd_mind_no_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    u8 v;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        v = *var_a1;
        var_a1 += 1;
        if (v != em->x88A) {
            CMD_SKIP(em, var_a1, 0x1C);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0x1C);
        break;
    case 2:
        break;
    }
    return var_a1;
}
#endif

CMD_SEL_FUNC(em_cmd_mind_sel, 0x1D, u8, u8, em->x88A)

u8 *em_cmd_mind_move_end(EMW *em, u8 *p) {
    EM_FIELD(em, s8 *, 0x889) = 0;
    EM_FIELD(em, s8 *, 0x88A) = 0;
    EM_FIELD(em, s8 *, 0x9E3) = 0;
    EM_FIELD(em, s8 *, 0x9E4) = 0;
    EM_FIELD(em, s8 *, 0x9E5) = 0;
    EM_FIELD(em, s8 *, 0x9E6) = 0;
    EM_FIELD(em, s8 *, 0x9E7) = 0;
    EM_FIELD(em, s8 *, 0x9E8) = 0;
    em->x8C1 = 0;
    em->x8C0 = 0;
    EM_FIELD(em, s8 *, 0x8BF) = 0;
    return p;
}

u8 *em_cmd_pl_ang_sel(EMW *em, u8 *p) {
    u32 v;
    u8 n;
    s8 t;
    s32 more;

    switch (*p++) {
    case 0:
        n = *p;
        p += 3;
        if (!(n > 0)) {
        } else {
            v = *p;
            t = em->x844;
            p += 1;
            if (em->x904[t] <= ((s32)(0.5f + ((65536.0f * v) / 360.0f)) & 0xFFFF)&& t != -1) {
            } else {
                more = 1;
                do {
                    p = cmd_end_search(em, p, 0x20, 3);
                    if ((p[0] == 0x20 && p[1] == 2) || (p[0] == 0x20 && p[1] == 3)) {
                        more = 0;
                    }
                    p = next_cmd_search(em, p);
                } while (more != 0);
            }
        }
        break;
    case 1:
        p += 1;
    case 2:
        more = 1;
        do {
            p = cmd_end_search(em, p, 0x20, 3);
            if (p[0] == 0x20 && p[1] == 3) {
                more = 0;
            }
            p = next_cmd_search(em, p);
        } while (more != 0);
        break;
    case 3:
        break;
    }
    return p;
}

u8 *em_cmd_thirst_ck(EMW *em, u8 *p) {
    u8 *q;

    q = p;
    switch (*q++) {
    case 0:
        if (em->thirst > (s32)(0.3f * (f32)em->thirst_max)) {
            CMD_SKIP(em, q, 0x21);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x21);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_near_pos_ck(EMW *em, u8 *p) {
    u8 *q;
    f32 lim;

    q = p;
    switch (*q++) {
    case 0:
        lim = 100.0f * *q;
        q += 1;
        if (!(CalcDistanceXZ(em->pos, em->tgt_pos) <= lim)) {
            CMD_SKIP(em, q, 0x22);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x22);
        break;
    case 2:
        break;
    }
    return q;
}

#ifdef VERSION_MH2
/* MH2 (game 0x729E60): now a select: an entry (a kind) runs when a live monster of that kind's species (sub_main 0x3BC090:
   hunt_group_tbl[kind][0]) is on this monster's stage; kind 74 means any live monster with EMW+0x966 set */
extern char *hunt_group_tbl[];
static int sel_species_here(EMW *em, int v) {
    EMW *w = em_work;
    int i;
    for (i = 0; i < 20; i++, w++) {
        if (w->be_flag == 0)
            continue;
        if (v == 74 ? w->x9E2 == 0 : hunt_group_tbl[w->kind][0] != hunt_group_tbl[(u8)v][0])
            continue;
        if (Pl_stg_ck_tw(em, (PLW *)w) & 0xFF)
            return 1;
    }
    return 0;
}
u8 *em_cmd_emtype_ck(EMW *em, u8 *p) { return mh2_sel(em, p, 0x23, 3, sel_species_here); }
#else
u8 *em_cmd_emtype_ck(EMW *em, u8 *p) {
    u8 *q;
    s8 found;
    s8 i;
    EMW *w;
    u8 kind;
    u8 type;

    w = em_work;
    q = p;
    switch (*q++) {
    case 0:
        kind = q[0];
        type = q[1];
        i = 0;
        found = 0;
        q += 2;
        for (; i < 20; i++, w++) {
            if (w->be_flag != 0 && w->kind == kind && (Pl_stg_ck_tw(em, (PLW *)w) & 0xFF) &&
                (w->type == type || type == 0xFF)) {
                found = 1;
                break;
            }
        }
        if (found == 0) {
            em->x944 = NULL;
            CMD_SKIP(em, q, 0x23);
        } else {
            em->x944 = w;
        }
        break;
    case 1:
        q = else_ck(em, q, 0x23);
        break;
    case 2:
        break;
    }
    return q;
}
#endif

u8 *em_cmd_repeat_cnt_set(EMW *em, u8 *p) {
    u8 *q;
    s8 t;

    q = p;
    switch (*q++) {
    case 0:
        em->x84F = *q;
        q += 1;
        em->cmd_p858 = q;
        if (em->x84F <= 0) {
            for (;;) {
                if (q[0] == 0x24 && q[1] == 2) {
                    break;
                }
                q = cmd_end_search(em, q, 0x24, 1);
            }
            q = next_cmd_search(em, q);
            if (q[0] == 0x24 && q[1] == 1) {
                q = next_cmd_search(em, q);
            }
        }
        break;
    case 1:
        t = em->x84F - 1;
        em->x84F = t;
        if (t > 0) {
            q = em->cmd_p858;
        }
        break;
    }
    return q;
}

u8 *em_cmd_repeat_cnt_clr(EMW *em, u8 *p) {
    EM_FIELD(em, s8 *, 0x84F) = 0;
    return p;
}

u8 *em_cmd_demo_flag_set(EMW *em, u8 *p) {
    em->x8C2 = (u8) *p;
    return p + 1;
}

CMD_SEL_FUNC(em_cmd_type_sel, 0x27, u8, u8, em->type)

u8 *em_cmd_all_pl_same_stage_ck(EMW *em, u8 *p) {
    u8 *q;
    PLW *pl;
    s32 i;
    u8 ok;

    q = p;
    pl = player_work;
    switch (*q++) {
    case 0:
        ok = 1;
        i = 0;
        for (; i < *(u8 *)MH2V(0x3F34C3, 0x6ADCEE); i++, pl++) {
            if (Pl_stg_ck_tw(em, pl) != 0 && pl->be_flag != 0) {
                ok = 0;
                break;
            }
        }
        CMD_SKIPF(em, q, 0x28, ok);
        break;
    case 1:
        q = else_ck(em, q, 0x28);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_stay_timer_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        if (em->stay_tm > 0) {
            CMD_SKIP(em, var_a1, 0x29);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0x29);
        break;
    case 2:
        break;
    }
    return var_a1;
}

u8 *em_cmd_runaway_timer_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        if (em->runaway_tm > 0) {
            CMD_SKIP(em, var_a1, 0x2A);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0x2A);
        break;
    case 2:
        break;
    }
    return var_a1;
}

u8 *em_cmd_flag_ck(EMW *em, u8 *p) {
    u8 *q;
    u8 kind;
    u8 val;
    u8 ok;

    q = p;
    switch (*q++) {
    case 0:
        kind = q[0];
        val = q[1];
        q += 2;
        switch (kind) {
        case 1:
            if (em->x88B == val) {
                ok = 0;
            } else {
                ok = 1;
            }
            break;
        case 2:
            if ((u8)em->x8C0 == val) {
                ok = 0;
            } else {
                ok = 1;
            }
            break;
        case 3:
            if (em->x9E1 == val) {
                ok = 0;
            } else {
                ok = 1;
            }
            break;
        case 4:
            if (em->x83A == val) {
                ok = 0;
            } else {
                ok = 1;
            }
            break;
        case 5:
            if (EM_KIND_7(em->kind)) {
                if (EM_FIELD(em, u8 *, 0x45C) == val) {
                ok = 0;
            } else {
                ok = 1;
            }
            }
            break;
        case 6:
            if (EM_KIND_F(em->kind)) {
                if (EM_FIELD(em, u8 *, 0x488) == val) {
                ok = 0;
            } else {
                ok = 1;
            }
            }
            break;
        case 7:
            if (EM_KIND_F(em->kind)) {
                if (EM_FIELD(em, u8 *, 0x489) == val) {
                ok = 0;
            } else {
                ok = 1;
            }
            }
            break;
        }
        CMD_SKIPF(em, q, 0x2B, ok);
        break;
    case 1:
        q = else_ck(em, q, 0x2B);
        break;
    case 2:
        break;
    }
    return q;
}

#ifdef VERSION_MHG
/* G moved the kind select to command 0x70 (game.bin 0x588740) */
CMD_SEL_FUNC(em_cmd_myemtype_sel, 0x70, u8, u8, em->kind)

/* G-only command handlers, written from game.bin for the PC (agent A, 14 Oct 2026; not byte-checked) */
extern u8 *em_species_tbl[];        /* per monster kind: its data; byte 0 = species */
/* sub_main 0x4C8910 / game 0x54A190: two kinds are the same species */
static int game_func_0054A190(int a, int b)
{
    return *em_species_tbl[(u8)a] == *em_species_tbl[(u8)b];
}

/* 0x2C (game 0x5885E0): select command like em_cmd_myemtype_sel, but an entry matches a monster
 * of the same species as its kind byte, and entries are not ordered */
u8 *game_func_005885E0(EMW *em, u8 *p) {
    u8 n;
    s32 i;
    u16 more;

    switch (*p++) {
    case 0:
        n = *p;
        p += 3;
        for (i = 0; i < n; i++) {
            u8 v = *p++;
            if (game_func_0054A190(em->kind, v)) {
                break;
            }
            p = cmd_end_search(em, p, 0x2C, 3);
            if (p[1] == 2 || p[1] == 3) {
                p += 2;
                break;
            }
            p += 2;
        }
        break;
    case 1:
        p += 1;
    case 2:
        more = 1;
        do {
            p = cmd_end_search(em, p, 0x2C, 3);
            if (p[0] == 0x2C && p[1] == 3) {
                more = 0;
            }
            p = next_cmd_search(em, p);
        } while (more);
        break;
    }
    return p;
}

/* 0x69 (game 0x58A020): condition on the angle to the target: deg = the operand (degrees);
 * "inside" when the turn to tgt_pos is under deg and deg is under 90; inside skips to the
 * else part, outside runs the then part */
u8 *game_func_0058A020(EMW *em, u8 *p) {
    u16 half, d;
    int in = 0;

    switch (*p++) {
    case 0:
        half = (u16)(int)((f32)(s8)*p * 65536.0f / 360.0f + 0.5f);
        p++;
        d = (u16)(Em_Calc_angY(em->pos, em->tgt_pos) - em->ang[1]);
        if (d >= 0x8001) {
            d = (u16)(0x10000 - d);
        }
        if (d < half && half < 0x4000) {
            in = 1;
        }
        if (!in) {
            if (p[0] == 0x69 && p[1] == 1) {
                p = next_cmd_search(em, p);
                if (p[0] == 0x69 && p[1] == 2) {
                    p = next_cmd_search(em, p);
                } else {
                    p = next_cmd_search(em, cmd_end_search(em, p, 0x69, 2));
                }
            }
            break;
        }
        CMD_SKIP(em, p, 0x69);
        break;
    case 1:
        p = else_ck(em, p, 0x69);
        break;
    }
    return p;
}

/* 0x71 (game 0x58DF20): condition: the operand is not above the monster's level (EMW lv, G 0x9FC) */
u8 *game_func_0058DF20(EMW *em, u8 *p) {
    u8 v;

    switch (*p++) {
    case 0:
        v = *p++;
        if (em->lv < v) {
            CMD_SKIP(em, p, 0x71);
        }
        break;
    case 1:
        p = else_ck(em, p, 0x71);
        break;
    }
    return p;
}

/* 0x99 (game 0x58DD00): face the operand (x 256 = angle) */
u8 *game_func_0058DD00(EMW *em, u8 *p) {
    em->ang[1] = *p << 8;
    return p + 1;
}
#else
CMD_SEL_FUNC(em_cmd_myemtype_sel, 0x2C, u8, u8, em->kind)
#endif

u8 *em_cmd_smell_set(EMW *em, u8 *p) {
    EM_FIELD(em, s8 *, 0x827) = 7;
    em->x828 = (u8) em->x951;
    em->x829 = (u8) em->x952;
    return p;
}

u8 *em_cmd_search_data_set(EMW *em, u8 *p) {
    em_search_data_set(em, *p);
    return p + 1;
}

u8 *em_cmd_egg_ck(EMW *em, u8 *p) {
    s8 i;
    u16 found;
    u8 *q;
    u8 n;

    q = p;
    switch (*q++) {
    case 0:
        n = *(u8 *)MH2V(0x3F34C3, 0x6ADCEE);
        found = 0;
        for (i = 0; i < n; i++) {
            if (player_work[i].work56B & 0xF) {
                found = 1;
                break;
            }
        }
        if (!found) {
            CMD_SKIP(em, q, 0x2F);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x2F);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_egg_cancel_ck(EMW *em, u8 *p) {
    s8 i;
    s32 found;
    u8 n;

    found = 0;
    n = *(u8 *)MH2V(0x3F34C3, 0x6ADCEE);
    for (i = 0; i < n; i++) {
        if (player_work[i].work56B & 0xF) {
            found = 1;
            break;
        }
    }
    if (found != 0) {
        em->x9E5 = 1;
    }
    return p;
}

u8 *em_cmd_yobi_pos_set(EMW *em, u8 *p) {
    EM_FIELD(em, s8 *, 0x827) = 8;
    return p;
}

u8 *em_cmd_body_status_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    u8 v;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        v = *var_a1;
        var_a1 += 1;
        if (EM_FIELD(em, u8 *, 0x762) != v) {
            CMD_SKIP(em, var_a1, 0x32);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0x32);
        break;
    case 2:
        break;
    }
    return var_a1;
}

u8 *em_cmd_body_status_sel(EMW *em, u8 *p) {
    u8 n;
    s32 i;
    u16 more;

    switch (*p++) {
    case 0:
        n = *p;
        p += 3;
        for (i = 0; i < n; i++) {
            u8 vv = *p;
            p += 1;
            if ((u8)em->x762 != vv) {
                p = cmd_end_search(em, p, 0x33, 3);
                if (p[1] == 2 || p[1] == 3) {
                    p = p + 2;
                    break;
                }
                p = p + 2;
            } else {
                break;
            }
        }
        break;
    case 1:
        p += 1;
    case 2:
        more = 1;
        do {
            p = cmd_end_search(em, p, 0x33, 3);
            if (p[0] == 0x33 && p[1] == 3) {
                more = 0;
            }
            p = next_cmd_search(em, p);
        } while (more);
        break;
    case 3:
        break;
    }
    return p;
}

u8 *em_cmd_act_st_ck(EMW *em, u8 *p) {
    u8 *q;
    u8 a;
    u8 b;

    q = p;
    switch (*q++) {
    case 0:
        a = q[0];
        b = q[1];
        q += 2;
        if (em->mode == a && em->x15 == (b & 0xFF)) {
        } else {
            CMD_SKIP(em, q, 0x34);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x34);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_ikari_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        if (em->x8B6 == 0) {
            CMD_SKIP(em, var_a1, 0x35);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0x35);
        break;
    case 2:
        break;
    }
    return var_a1;
}

u8 *em_cmd_water_ck(EMW *em, u8 *p) {
    u8 *q;

    q = p;
    switch (*q++) {
    case 0:
        if (GetWaterData() == 0) {
            CMD_SKIP(em, q, 0x38);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x38);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_eye_dmg_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        if (em->x94E == 0) {
            CMD_SKIP(em, var_a1, 0x39);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0x39);
        break;
    case 2:
        break;
    }
    return var_a1;
}

u8 *em_cmd_sensor_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        if (em->x9E1 != 0) {
            CMD_SKIP(em, var_a1, 0x3A);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0x3A);
        break;
    case 2:
        break;
    }
    return var_a1;
}

u8 *em_cmd_boss_work_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        if (EM_FIELD(em, s32 *, 0x9D4) == 0) {
            CMD_SKIP(em, var_a1, 0x3B);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0x3B);
        break;
    case 2:
        break;
    }
    return var_a1;
}

u8 *em_cmd_boss_atk_ck(EMW *em, u8 *p) {
    u8 *q;
    EMW *b;
    u8 flag;

    q = p;
    switch (*q++) {
    case 0:
        b = em->boss;
        flag = 1;
        if (b == NULL) {
            flag = 1;
        } else {
            if (b->x888 == 1 && b->stg == em->stg) {
                break;
            }
            flag = 1;
        }
        while (flag) {
            if (q[0] == 0x3C && q[1] == 1) {
                break;
            }
            if (q[0] == 0x3C && q[1] == 2) {
                break;
            }
            q = cmd_end_search(em, q, 0x3C, 2);
        }
        q = next_cmd_search(em, q);
        if (q[0] == 0x3C && q[1] == 2) {
            q = next_cmd_search(em, q);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x3C);
        break;
    case 2:
        break;
    }
    return q;
}

#ifdef VERSION_MH2
/* MH2 (game 0x72C300): 2-byte stage (0xFFFF: false), in its current form (0x379B20), against x92E (u16) */
MH2_COND(em_cmd_before_stage_ck, 0x3D, 2, CMD_BE16(q) != 0xFFFF && em->x92E == sub_main_func_00379B20(CMD_BE16(q)))
#else
u8 *em_cmd_before_stage_ck(EMW *em, u8 *p) {
    u8 *q;
    u8 v;
    u8 flag;

    q = p;
    switch (*q++) {
    case 0:
        v = *q++;
        if (v == 0xFF) {
            flag = 1;
        } else {
            flag = 1;
            if (em->x92E == v) {
                break;
            }
            flag = 1;
        }
        while (flag) {
            if (q[0] == 0x3D && q[1] == 1) {
                break;
            }
            if (q[0] == 0x3D && q[1] == 2) {
                break;
            }
            q = cmd_end_search(em, q, 0x3D, 2);
        }
        q = next_cmd_search(em, q);
        if (q[0] == 0x3D && q[1] == 2) {
            q = next_cmd_search(em, q);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x3D);
        break;
    case 2:
        break;
    }
    return q;
}
#endif

#ifdef VERSION_MH2
/* MH2 (game 0x72C470): as 0x15 with 2-byte entries in their current form (0x379B20) against x92E; x92E 0xFFFF never matches */
static int sel_before_stage(EMW *em, int v) {
    return em->x92E != 0xFFFF && sub_main_func_00379B20(v) == em->x92E;
}
u8 *em_cmd_before_stage_sel(EMW *em, u8 *p) { return mh2_sel16(em, p, 0x3E, sel_before_stage); }
#else
CMD_SEL_FUNC_W(em_cmd_before_stage_sel, 0x3E, u8, u8, em->x92E)
#endif

/* Walks the area routes of this stage (g->pos) to the one that leads to stage `target` (0xFF: the nearest
 * route), then looks along its points for the first one that can be reached: a point whose hit_ck is set is
 * only taken when nothing blocks the line from the monster to it. That line is cast at a height of
 * 10 * the second byte of the command (em->x9F0) above the ground positions, as the original does
 * (the old copy cast it flat, on the xz plane, and tested the wrong halfword of the point).
 * Not a byte match (register allocation of the saved registers; the structure follows the asm). */
u8 *em_cmd_ground_area_move(EMW *em, u8 *p) {
    EM_ROUTE_PT *pt;
    f32 dist;
    EM_STG_POS *g;
    f32 hit[3];
    s16 idx;
    EM_ROUTE *rt;
    EM_ROUTE *wk;
    f32 h;
    s16 i;
    f32 v1[3];
    s32 found;
#ifdef VERSION_MH2
    u16 target;
#else
    u8 target;
#endif
    s16 j;
    f32 best;
    u16 stage;
    s32 sel;
    f32 v0[3];

    em->x8BE = 0;
#ifdef VERSION_MH2      /* MH2 (game 0x72C610): the target is a 2-byte stage in its current form (0x379B20); the rest as G with u16 stages */
    target = sub_main_func_00379B20(CMD_BE16(p));
    p += 2;
#else
    target = *p++;
#endif
    EM_FIELD(em, u8 *, 0x9F0) = *p++;
    h = 10.0f * (f32)(u32)EM_FIELD(em, u8 *, 0x9F0);
#ifndef __MWERKS__
    idx = 0;
#endif
    sel = 0;
    if (em->stg == target) {
        return p;
    }
#ifdef VERSION_MH2
    /* PC guard, not MH2 behaviour: for some kinds area->x18 is 0x0708FFFF, not a pointer (shell_route.md 2.1) */
    g = mh2_ptr((s32)em->area->x18);
    g = g != NULL ? gp_ck(em, g, em->stg) : NULL;
    if (g == NULL) {
        return p;
    }
#else
    g = gp_ck(em, em->area->x18, em->stg);
#endif
    wk = (EM_ROUTE *)g->pos;
    if (wk == NULL) {
        return p;
    }
    em->x73A = target;
    stage = em->x73A;
    if (stage == EM_STG_NONE) {
        best = -1.0f;
        for (i = 0; i < g->num; i++, wk++) {
            pt = wk->pt;
            if (pt == NULL) {
                j = 0;
                em->x9DB = 7;
                goto tail;
            }
            dist = CalcDistanceXZ(em->pos, pt->pos);
            if (best == -1.0f) {
                idx = i;
                best = dist;
            } else if (!(best <= dist)) {
                idx = i;
                best = dist;
            }
        }
    } else {
        for (i = 0; i < g->num; i++, wk++) {
#ifdef VERSION_MH2
            if (sub_main_func_00379B20((u16)wk->stg) == stage) {     /* MH2: the route's stage in its current form */
#else
            if (wk->stg == stage) {
#endif
                sel = 1;
                break;
            }
        }
        idx = i;
        if (sel == 0) {
#ifdef VERSION_MH2
            return p;               /* MH2 (0x72C820): no route to that stage, nothing set */
#else
            j = 0;
            em->x9DB = 1;
            goto tail;
#endif
        }
    }
    em->x86D = idx;
    found = 0;
    rt = (EM_ROUTE *)g->pos;
    pt = rt[em->x86D].pt;
#ifdef VERSION_MH2
    /* MH2 (0x72C838): with the hunter on another stage, the hit_ck point nearest the monster (XZ); on the hunter's stage
       G's wall test below */
    if (*(stg_t *)MH2V(0x3F3404, 0x6ADCC4) != em->stg) {
        best = -100.0f;
        idx = rt[em->x86D].num;
        for (j = 0; j < rt[em->x86D].num; j++, pt++) {
            if (pt->hit_ck != 0) {
                dist = CalcDistanceXZ(em->pos, pt->pos);
                if (best < 0.0f || dist < best) {
                    idx = j;
                    best = dist;
                }
            }
        }
        j = idx;
        pt = rt[em->x86D].pt + idx;
        if (idx < rt[em->x86D].num) {
            found = 1;
        }
    } else
#endif
    for (j = 0; j < rt[em->x86D].num; j++, pt++) {
        if (pt->hit_ck != 0) {
#ifndef VERSION_MH2
            if (*(u8 *)0x3F3404 != em->stg) {
                found = 1;
                j = rt[em->x86D].num - 1;
                break;
            }
#endif
            SetVector(v0, em->pos[0], em->pos[1] + h, em->pos[2]);
            SetVector(v1, pt->pos[0], pt->pos[1] + h, pt->pos[2]);
            if (GetWallHitLine(v0, v1, hit, em->x95E) == 0) {
                found = 1;
                break;
            }
        }
    }
    if (found == 0) {
        pt--;
        em->x9DB = 2;
        j = rt[em->x86D].num - 1;
    }
tail:
    if (em->x9DB != 0 && em->x8C3 != 0) {
        em->x9DB = 0;
        j = 0;
        em->x86D = 0;
        em->x86E = 0;
        pt = ((EM_ROUTE *)g->pos)[em->x86D].pt;
    }
    if (em->x9DB != 0) {
        em->x9DB = 0;
    }
    em->x86E = j;
    em->x827 = 9;
    em->x828 = em->x86D;
    em->x829 = em->x86E;
    em->x881 = em->x827;
    em->x882 = em->x828;
    em->x883 = em->x829;
    em->cmd_p868 = p;
    em->x86C = pt->move;
    return ground_area_move_ptr_set(em, em->x86C);
}

u8 *em_cmd_em_mode_change(EMW *em, u8 *p) {
    if (*p == 0) {
        Em_Mode_Chg(em, 0, 0);
    } else {
        Em_Mode_Chg(em, 1, em_atk_mode_timer_tbl[em->kind]);
    }
    return p + 1;
}

u8 *em_cmd_em_hp_vital_add(EMW *em, u8 *p) {
    u8 v = *p;

    switch (em->kind) {
    case 0x1B:
    case 0x1C:
    case 0x1F:
        if (v == 0) {
            em_hp_add(em, (s32)(0.15f * (f32)em->x792));
        }
        break;
    }
    return p + 1;
}

u8 *em_cmd_horm_pos_ang_ck(EMW *em, u8 *p) {
    s32 var_a0;
    s32 var_s1;
    s8 temp_a2;
    u8 *temp_v0;
    u8 *temp_v0_2;
    u8 *var_s2;
    u8 *var_v0;
    u8 temp_a0;
    u8 temp_v1;
    u8 temp_v1_2;

    var_s2 = p;
    switch (*var_s2++) {
    case 0:
        temp_a2 = *(s8 *)var_s2;
        var_s1 = 0;
        var_s2 += 1;
        var_a0 = ((Em_Calc_angY(em->pos, em->tgt_pos) & 0xFFFF) - em->ang[1]) & 0xFFFF;
        if (var_a0 >= 0x8001) {
            var_a0 = (0x10000 - var_a0) & 0xFFFF;
        }
        if ((var_a0 & 0xFFFF) < ((s32)(0.5f + ((65536.0f * (f32) temp_a2) / 360.0f)) & 0xFFFF & 0xFFFF)) {
            var_s1 = 1;
        }
        if (var_s1 == 0) {
            if ((EM_FIELD(var_s2, u8 *, 0) == 0x42) && (EM_FIELD(var_s2, u8 *, 1) == 1)) {
                temp_v0 = next_cmd_search(em, var_s2);
                if ((EM_FIELD(temp_v0, u8 *, 0) == 0x42) && (EM_FIELD(temp_v0, u8 *, 1) == 2)) {
                    var_v0 = next_cmd_search(em, temp_v0);
                } else {
                    var_v0 = next_cmd_search(em, cmd_end_search(em, temp_v0, 0x42, 2));
                }
                goto block_27;
            }
        } else {
loop_16:
            temp_a0 = EM_FIELD(var_s2, u8 *, 0);
            if ((temp_a0 != 0x42) || (EM_FIELD(var_s2, u8 *, 1) != 1)) {
                if (temp_a0 == 0x42) {
                    if (EM_FIELD(var_s2, u8 *, 1) != 2) {
                        goto block_21;
                    }
                } else {
block_21:
                    var_s2 = cmd_end_search(em, var_s2, 0x42, 2);
                    goto loop_16;
                }
            }
            temp_v0_2 = next_cmd_search(em, var_s2);
            temp_v1_2 = EM_FIELD(temp_v0_2, u8 *, 0);
            var_s2 = temp_v0_2;
            if ((temp_v1_2 == 0x42) && (EM_FIELD(var_s2, u8 *, 1) == 2)) {
                var_v0 = next_cmd_search(em, var_s2);
block_27:
                var_s2 = var_v0;
            }
        }
        break;
    case 1:
        var_v0 = else_ck(em, var_s2, 0x42);
        goto block_27;
    case 2:
        break;
    }
    return var_s2;
}

u8 *em_cmd_boss_same_stage_ck(EMW *em, u8 *p) {
    u8 *q;
    EMW *b;
    u8 flag;

    q = p;
    switch (*q++) {
    case 0:
        b = em->boss;
        if (b == NULL) {
            flag = 1;
        } else {
            if (em->stg == b->stg) {
                break;
            }
            flag = 1;
        }
        while (flag) {
            if (q[0] == 0x44 && q[1] == 1) {
                break;
            }
            if (q[0] == 0x44 && q[1] == 2) {
                break;
            }
            q = cmd_end_search(em, q, 0x44, 2);
        }
        q = next_cmd_search(em, q);
        if (q[0] == 0x44 && q[1] == 2) {
            q = next_cmd_search(em, q);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x44);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_pl_fishing_ck(EMW *em, u8 *p) {
    u8 list[4];
    u8 *q;
    PLW *pl;
    s8 i;
    s8 n;
    u16 found;
    u8 *w;

    q = p;
    pl = player_work;
    switch (*q++) {
    case 0:
        i = 0;
        n = 0;
        found = 0;
        w = list;
        do {
            if (pl->be_flag != 0 && Pl_stg_ck_tw(em, pl) != 0 && pl_flag_ck(pl, 0x80000) != 0) {
                *w = i;
                w++;
                n++;
                found = 1;
            }
            i++;
            pl++;
        } while (i < 4);
        if (found) {
            em->x844 = list[em->x39A % n];
        } else {
            CMD_SKIP(em, q, 0x45);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x45);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_target_pl_act_ck(EMW *em, u8 *p) {
    u8 *q;
    u8 a;
    u8 b;

    q = p;
    switch (*q++) {
    case 0:
        a = q[0];
        b = q[1];
        q += 2;
        if ((s16)act_ck((EMW *)&player_work[em->x844 & 0xF], a, b) == 0) {
            CMD_SKIP(em, q, 0x46);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x46);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_fish_ok_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        if (em->x8B9 != 0) {
            em->x8B9 = 0U;
        } else {
            CMD_SKIP(em, var_a1, 0x47);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0x47);
        break;
    case 2:
        break;
    }
    return var_a1;
}

u8 *em_cmd_timer_set(EMW *em, u8 *p) {
    em->work08 = *p * 30;
    return p + 1;
}

u8 *em_cmd_pl_land_target(EMW *em, u8 *p) {
    u8 v = *p;

    if (em->x844 == -1) {
        em->x827 = 1;
        em->x828 = 0;
        em->x829 = EM_STG_NONE;
    } else {
        em->x827 = 0xB;
        em->x828 = (u8) (em->x844 & 0xF);
        em->x829 = v;
    }
    em->x881 = (u8) em->x827;
    em->x882 = (u8) em->x828;
    em->x883 = (u8) em->x829;
    return p + 1;
}

u8 *em_cmd_pl_look_ck(EMW *em, u8 *p) {
    u8 *q;
    s8 t;

    q = p;
    switch (*q++) {
    case 0:
        t = em->x844;
        if (!(em->x88C & (1 << (t & 0xF))) || t == -1) {
            CMD_SKIP(em, q, 0x4A);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x4A);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_kehai_clear(EMW *em, u8 *p) {
    if (em->x844 != -1) {
        em->x8F4[em->x844 & 0xF] = 0;
    }
    return p;
}

u8 *em_cmd_hate_clear(EMW *em, u8 *p) {
    if (em->x844 != -1) {
        em->x918[em->x844 & 0xF] = 0;
    }
    return p;
}

u8 *em_cmd_horm_pos_set(EMW *em, u8 *p) {
    cmd_target_kind_set(em, em->tgt_pos);
    return p;
}

u8 *em_cmd_thirst_add(EMW *em, u8 *p) {
    switch (*p) {
    case 0:
        em_thirst_add(em, em->thirst_max / 2);
        break;
    default:
        break;
    }
    return p + 1;
}

u8 *em_cmd_hungry_add(EMW *em, u8 *p) {
    switch (*p) {
    case 0:
        em_hungry_add(em, em->hungry_max / 2);
        break;
    default:
        break;
    }
    return p + 1;
}

u8 *em_cmd_suimin_add(EMW *em, u8 *p) {
    switch (*p) {
    case 0:
        em_suimin_add(em, em->x8AC / 2);
        break;
    default:
        break;
    }
    return p + 1;
}

u8 *em_cmd_swim_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        if (em->x388 != 4) {
            CMD_SKIP(em, var_a1, 0x51);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0x51);
        break;
    case 2:
        break;
    }
    return var_a1;
}

u8 *em_cmd_all_pl_target_sel(EMW *em, u8 *p) {
    u8 list[4];
    u8 pn;
    int i;
    int k;
    int n;
    u8 v;
    u8 flag;

    if (em->x88F != 0) {
        /* players that hate us a lot (>= 50000) */
        i = 0;
        pn = *(u8 *)MH2V(0x3F34C3, 0x6ADCEE);
        n = 0;
        for (i = 0; (s32)i < (s32)pn; i++) {
            if (em->x918[i] >= 0xC350 && (em->x88F & (1 << i))) {
                list[n] = i;
                n += 1;
            }
        }
        if (n >= 2) {
            v = list[0];
            for (k = 1; k < n; k++) {
                if (em->x8C4[v] < em->x8C4[list[k]]) {
                    v = list[k];
                }
            }
        } else if (n == 1) {
            v = list[0];
        } else {
            pn = *(u8 *)MH2V(0x3F34C3, 0x6ADCEE);
            n = 0;
            for (i = 0; (s32)i < (s32)pn; i++) {
                if (em->x918[i] >= 0x7530 && (em->x88F & (1 << i))) {
                    list[n] = i;
                    n += 1;
                }
            }
            v = 0xFF;
            if (n >= 2) {
                v = list[0];
                for (k = 1; k < n; k++) {
                    if (em->x8C4[v] < em->x8C4[list[k]]) {
                        v = list[k];
                    }
                }
            } else if (n == 1) {
                v = list[0];
            } else {
                pn = *(u8 *)MH2V(0x3F34C3, 0x6ADCEE);
                n = 0;
                for (i = 0; (s32)i < (s32)pn; i++) {
                    if (em->x88F & (1 << i)) {
                        list[n] = i;
                        n += 1;
                    }
                }
                if (n == 1) {
                    v = list[0];
                } else if (n != 0) {
                    v = list[0];
                    flag = 0;
                    if (em->x918[v] == 0) {
                        flag = 1;
                    }
                    for (k = 1; k < n; k++) {
                        if (em->x918[v] < em->x918[list[k]]) {
                            v = list[k];
                            flag = 0;
                        }
                    }
                    if ((flag & 0xFF) == 1) {
                        v = 0xFF;
                    }
                }
            }
        }
        if (v == 0xFF) {
            i = 0;
            pn = *(u8 *)MH2V(0x3F34C3, 0x6ADCEE);
            n = 0;
            for (; (s32)i < (s32)pn; i++) {
                if (em->x88F & (1 << i)) {
                    list[n] = i;
                    n += 1;
                }
            }
            if (n != 0) {
                v = list[em->x39A % n];
            } else {
                v = 0;
            }
        }
    } else {
        v = 0xFF;
    }
    em->x844 = v;
    return p;
}

u8 *em_cmd_samestage_pl_target_sel(EMW *em, u8 *p) {
    u8 list[4];
    u8 v;
    u8 pn;
    u8 i;
    u8 k;
    s32 n;
    s32 flag;
    s32 m;
    s32 j;
    s32 bit;

    if (em->x88F != 0) {
        m = 0;
        j = 0;
        if (0 < game_w.pl_num) {
            do {
                bit = 1 << j;
                if ((em->x88F & bit) && Pl_stg_ck_tw(em, &player_work[j]) != 0 && player_work[j].be_flag != 0) {
                    m = (m | (bit & 0xFF)) & 0xFF;
                }
                j += 1;
            } while (j < game_w.pl_num);
        }
        if ((m & 0xFF) == 0) {
            em->x844 = 0xFF;
            return p;
        }
        /* players that hate us a lot (>= 50000) */
        i = 0;
        n = 0;
        if (game_w.pl_num > 0) {
            do {
                if (em->x918[i] >= 0xC350 && (m & (1 << i))) {
                    list[n] = i;
                    n += 1;
                }
                i += 1;
            } while ((s32)i < game_w.pl_num);
        }
        if (n >= 2) {
            v = list[0];
            for (k = 1; k < n; k++) {
                if (em->x8C4[v] < em->x8C4[list[k]]) {
                    v = list[k];
                }
            }
        } else if (n == 1) {
            v = list[0];
        } else {
            pn = game_w.pl_num;
            i = 0;
            n = 0;
            for (; (s32)i < (s32)pn; i++) {
                if (em->x918[i] >= 0x7530 && (m & (1 << i))) {
                    list[n] = i;
                    n += 1;
                }
            }
            v = 0xFF;
            if (n >= 2) {
                v = list[0];
                for (k = 1; k < n; k++) {
                    if (em->x8C4[v] < em->x8C4[list[k]]) {
                        v = list[k];
                    }
                }
            } else if (n == 1) {
                v = list[0];
            } else {
                pn = game_w.pl_num;
                i = 0;
                n = 0;
                for (; (s32)i < (s32)pn; i++) {
                    if (m & (1 << i)) {
                        list[n] = i;
                        n += 1;
                    }
                }
                if (n == 1) {
                    v = list[0];
                } else if (n != 0) {
                    v = list[0];
                    flag = 0;
                    if (em->x918[v] == 0) {
                        flag = 1;
                    }
                    for (k = 1; k < n; k++) {
                        if (em->x918[v] < em->x918[list[k]]) {
                            v = list[k];
                            flag = 0;
                        }
                    }
                    if ((flag & 0xFF) == 1) {
                        i = 0;
                        pn = game_w.pl_num;
                        n = 0;
                        for (; (s32)i < (s32)pn; i++) {
                            if (m & (1 << i)) {
                                list[n] = i;
                                n += 1;
                            }
                        }
                        if (n != 0) {
                            v = list[em->x39A % n];
                        } else {
                            v = 0xFF;
                        }
                    }
                }
            }
        }
        em->x844 = v;
    } else {
        em->x844 = 0xFF;
    }
    return p;
}

u8 *em_cmd_target_pl_samestage_ck(EMW *em, u8 *p) {
    u8 *q;
    s8 t;
    PLW *pl;

    q = p;
    switch (*q++) {
    case 0:
        t = em->x844;
        if (t == -1 || (pl = &player_work[t], Pl_stg_ck_tw(em, pl) == 0) || pl->be_flag == 0) {
            CMD_SKIP(em, q, 0x54);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x54);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_target_pl_hate_high_ck(EMW *em, u8 *p) {
    u8 *q;
    s8 t;

    q = p;
    switch (*q++) {
    case 0:
        t = em->x844;
        if (t == -1 || em->x918[t] < 0x7530) {
            CMD_SKIP(em, q, 0x55);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x55);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_quest_no_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    s16 v;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
#ifdef VERSION_MHG      /* G (game.bin 0x58B6C0): u16 quest number, big-endian */
        if (*(u16 *)0x3C7448 != (u16)(var_a1[0] << 8 | var_a1[1])) {
            var_a1 += 2;
            CMD_SKIP(em, var_a1, 0x56);
        } else {
            var_a1 += 2;
        }
#else
        v = *var_a1;
        var_a1 += 1;
        if (*(s16 *)0x3C7448 != v) {
            CMD_SKIP(em, var_a1, 0x56);
        }
#endif
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0x56);
        break;
    case 2:
        break;
    }
    return var_a1;
}

#ifdef VERSION_MHG
/* G (game.bin 0x58B7F0): quest numbers are u16 (big-endian in the program), entries 2 bytes */
#define CMD_SEL_FUNC_BE16(name, code, vtype, ctype, cur)                                      \
u8 *name(EMW *em, u8 *p) {                                                     \
    u8 *r;                                                                     \
    u8 n;                                                                      \
    vtype v;                                                                   \
    ctype c;                                                                   \
    s32 i;                                                                     \
    u16 more;                                                                  \
                                                                               \
    switch (*p++) {                                                            \
    case 0:                                                                    \
        n = *p;                                                                \
        p += 3;                                                                \
        for (i = 0; i < n; i++) {                                              \
            v = (u16)(p[0] << 8 | p[1]);                                       \
            c = (cur);                                                         \
            p += 2;                                                            \
            if (c == v) {                                                      \
                break;                                                         \
            }                                                                  \
            if (v < c) {                                                       \
                r = cmd_end_search(em, p, code, 3);                            \
                p = r;                                                         \
                if (r[1] == 2 || r[1] == 3) {                                  \
                    p = p + 2;                                                 \
                    break;                                                     \
                }                                                              \
                p = p + 2;                                                     \
            } else {                                                           \
                more = 1;                                                      \
                do {                                                           \
                    p = cmd_end_search(em, p, code, 3);                        \
                    if ((p[0] == (code) && p[1] == 2) ||                       \
                        (p[0] == (code) && p[1] == 3)) {                       \
                        more = 0;                                              \
                    }                                                          \
                    p = next_cmd_search(em, p);                                \
                } while (more);                                                \
                break;                                                         \
            }                                                                  \
        }                                                                      \
        break;                                                                 \
    case 1:                                                                    \
        p += 2;                                                                \
    case 2:                                                                    \
        more = 1;                                                              \
        do {                                                                   \
            p = cmd_end_search(em, p, code, 3);                                \
            if (p[0] == (code) && p[1] == 3) {                                 \
                more = 0;                                                      \
            }                                                                  \
            p = next_cmd_search(em, p);                                        \
        } while (more);                                                        \
        break;                                                                 \
    case 3:                                                                    \
        break;                                                                 \
    }                                                                          \
    return p;                                                                  \
}

CMD_SEL_FUNC_BE16(em_cmd_quest_no_sel, 0x57, u16, u16, *(u16 *)0x3C7448)
#else
CMD_SEL_FUNC(em_cmd_quest_no_sel, 0x57, s16, s16, *(s16 *)0x3C7448)
#endif

u8 *em_cmd_boss_pl_target_set(EMW *em, u8 *p) {
    EMW *b = em->boss;
    em->x827 = 1;
    em->x828 = 0;
    if (b == NULL) {
        em->x829 = EM_STG_NONE;
    } else {
        em->x829 = b->x617;
    }
    em->x844 = em->x829;
    return p;
}

u8 *em_cmd_tenjo_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        if (EM_FIELD(em, s8 *, 0x9EF) == 0) {
            CMD_SKIP(em, var_a1, 0x59);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0x59);
        break;
    case 2:
        break;
    }
    return var_a1;
}

u8 *em_cmd_target_land_no_ck(EMW *em, u8 *p) {
    u8 *q;
    u8 v;
    s8 t;

    q = p;
    switch (*q++) {
    case 0:
        v = *q;
        q += 1;
        if (!(em->x881 == 0xB && (t = em->x844, t != -1) && v == EM_FIELD(&player_work[t & 0xF], u8 *, 0x70E))) {
            CMD_SKIP(em, q, 0x5A);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x5A);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_ninshiki_timer_sub(EMW *em, u8 *p) {
    u8 v;
    s8 i;

    v = *p;
    for (i = 0; i < game_w.pl_num; i++) {
        switch (v) {
        case 0:
            if (!(em->x88C & (1 << i))) {
                em->x890[i] = 0;
            }
            break;
        }
    }

    return p + 1;
}

u8 *em_cmd_tenjostage_ck(EMW *em, u8 *p) {
    f32 sp3C;
    f32 sp38;
    u8 *q;

    q = p;
    switch (*q++) {
    case 0:
        if (em->stg != *(u8 *)0x3F3404 || GetTenjoHit(em->pos, &sp3C, (u16 *)&sp38) == 0) {
            CMD_SKIP(em, q, 0x5C);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x5C);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_smell_set_ck(EMW *em, u8 *p) {
    u8 *q;

    q = p;
    switch (*q++) {
    case 0:
        cmd_target_kind_set(em, em->tgt_pos);
        if (em->tgt_pos[0] == 0.0f || em->tgt_pos[1] == 0.0f || em->tgt_pos[2] == 0.0f) {
            CMD_SKIP(em, q, 0x5D);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x5D);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_my_floor_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    u8 v;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        v = *var_a1;
        var_a1 += 1;
        if (em->x70E != v) {
            CMD_SKIP(em, var_a1, 0x5E);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0x5E);
        break;
    case 2:
        break;
    }
    return var_a1;
}

u8 *em_cmd_st25_pl_target_sel(EMW *em, u8 *p) {
    u8 list[4];
    u8 v;
    u8 pn;
    u8 i;
    u8 k;
    s32 n;
    s32 m;
    s32 j;
    s32 bit;
    u16 t;

    if (em->x88F != 0) {
        m = 0;
        j = 0;
        if (0 < game_w.pl_num) {
            do {
                bit = 1 << j;
                if ((em->x88F & bit) && Pl_stg_ck_tw(em, &player_work[j]) != 0 && player_work[j].be_flag != 0) {
                    m = (m | (bit & 0xFF)) & 0xFF;
                }
                j += 1;
            } while (j < game_w.pl_num);
        }
        if (!(m & 0xFF) || (t = em->x70E, (t == 0))) {
            em->x844 = 0xFF;
            return p;
        }
        if ((s32)t > 0 && (s32)t < 4) {
            j = 0;
            if (game_w.pl_num > 0) {
                do {
                    bit = 1 << j;
                    if (!(m & 0xFF & bit) || (t = player_work[j].x70E, ((s32)t <= 0)) || ((s32)t >= 4)) {
                        m = m & (~bit & 0xFF) & 0xFF;
                    }
                    j += 1;
                } while (j < game_w.pl_num);
            }
        } else {
            j = 0;
            if (0 < game_w.pl_num) {
                do {
                    bit = 1 << j;
                    if ((m & 0xFF & bit) && (t = player_work[j].x70E, !((s32)t < 4)) && (s32)t < 0xB) {
                    } else {
                        m = m & (~bit & 0xFF) & 0xFF;
                    }
                    j += 1;
                } while (j < game_w.pl_num);
            }
        }
        i = 0;
        n = 0;
        if (0 < game_w.pl_num) {
            do {
                if (em->x918[i] == 0xC350 && (m & 0xFF & (1 << i))) {
                    list[n] = i;
                    n += 1;
                }
                i += 1;
            } while ((s32)i < game_w.pl_num);
        }
        if (n >= 2) {
            v = list[0];
            for (k = 1; k < n; k++) {
                if (em->x8C4[v] < em->x8C4[list[k]]) {
                    v = list[k];
                }
            }
        } else if (n == 1) {
            v = list[0];
        } else {
            pn = game_w.pl_num;
            i = 0;
            n = 0;
            for (; (s32)i < (s32)pn; i++) {
                if (em->x918[i] >= 0x7530 && (m & 0xFF & (1 << i))) {
                    list[n] = i;
                    n += 1;
                }
            }
            v = 0xFF;
            if (n >= 2) {
                v = list[0];
                for (k = 1; k < n; k++) {
                    if (em->x8C4[v] < em->x8C4[list[k]]) {
                        v = list[k];
                    }
                }
            } else if (n == 1) {
                v = list[0];
            } else {
                pn = game_w.pl_num;
                i = 0;
                n = 0;
                for (; (s32)i < (s32)pn; i++) {
                    if (m & 0xFF & (1 << i)) {
                        list[n] = i;
                        n += 1;
                    }
                }
                if (n == 1) {
                    v = list[0];
                } else if (n != 0) {
                    v = list[0];
                    for (k = 1; k < n; k++) {
                        if (em->x918[v] < em->x918[list[k]]) {
                            v = list[k];
                        }
                    }
                }
            }
        }
        em->x844 = v;
    } else {
        em->x844 = 0xFF;
    }
    return p;
}

u8 *em_cmd_st25_gate_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        if (*(u8 *)0x3F35D6 == 0) {
            CMD_SKIP(em, var_a1, 0x60);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0x60);
        break;
    case 2:
        break;
    }
    return var_a1;
}

#ifdef VERSION_MH2
/* MH2 (game 0x72F650): the kind's {s16 stage, s16 value} list (D_008BEB60[kind], ended by stage -1, whose value is the default)
   through game 0x7098A0: a stage from 10000 is that exact stage, below it the stage's group (0x379AC0). G took
   em02_runaway_timer_tbl[stage]. (The original has no check for a kind without a list; the PC leaves the timer then.) */
extern s32 D_008BEB60[];
u8 *em_cmd_runaway_timer_set(EMW *em, u8 *p) {
    s16 *l = mh2_ptr(D_008BEB60[em->kind]);

    if (l == NULL) {
        return p;
    }
    for (; l[0] != -1; l += 2) {
        if (l[0] >= 10000 ? em->stg == l[0] - 10000 : sub_main_func_00379AC0(em->stg) == sub_main_func_00379AC0(l[0])) {
            break;
        }
    }
    em->runaway_tm = l[1];
    return p;
}
#else
u8 *em_cmd_runaway_timer_set(EMW *em, u8 *p) {
    em->runaway_tm = em02_runaway_timer_tbl[em->stg];
    return p;
}
#endif

u8 *em_cmd_dansa_sel(EMW *em, u8 *p) {
    u8 *q;
    PLW *pl;
    s8 t;
    u8 r;
    u8 more;

    q = p + 1;
    switch (*p) {
    case 0xFF:
        break;
    case 1:
    case 2:
    case 3:
        for (;;) {
            q = cmd_end_search(em, q, 0x62, 0xFF);
            if (q[1] == 0xFF) {
                q += 2;
                break;
            }
            q += 2;
        }
        break;
    case 0:
        t = em->x844;
        q += 2;
        more = 1;
        if (t == -1) {
            r = 3;
        } else {
            pl = &player_work[t & 0xF];
            if (em->x70E == 1) {
                if (pl->x70E == 3 || pl->x70E == 2) {
                    r = 2;
                } else {
                    r = 3;
                }
            } else {
                switch (pl->x70E - 4) {
                case 0:
                case 1:
                case 3:
                case 5:
                    r = 2;
                    break;
                case 2:
                case 4:
                    r = 1;
                    break;
                default:
                    r = 3;
                    break;
                }
            }
            if (r == 1) {
                break;
            }
        }
        while (more) {
            q = cmd_end_search(em, q, 0x62, 0xFF);
            if ((q[0] == 0x62 && q[1] == r) || (q[0] == 0x62 && q[1] == 0xFF)) {
                more = 0;
            }
            q = next_cmd_search(em, q);
        }
        break;
    }
    return q;
}

#ifdef VERSION_MH2
/* MH2 (game 0x72F8A0): takes a mask byte; passes when em->type & mask (G: x11 == 0, no operand) */
MH2_COND(em_cmd_male_ck, 0x63, 1, (em->type & q[0]) != 0)
#else
u8 *em_cmd_male_ck(EMW *em, u8 *p) {
    u8 *temp_v0;
    u8 *var_a1;
    u8 temp_a0;
    u8 temp_v1_2;

    var_a1 = p;
    switch (*var_a1++) {
    case 0:
        if (em->x11 != 0) {
            CMD_SKIP(em, var_a1, 0x63);
        }
        break;
    case 1:
        var_a1 = else_ck(em, var_a1, 0x63);
        break;
    case 2:
        break;
    }
    return var_a1;
}
#endif

u8 *em_cmd_target_pl_hate_ck(EMW *em, u8 *p) {
    u8 *q;
    u8 v;
    s8 t;

    q = p;
    switch (*q++) {
    case 0:
        t = em->x844;
        v = *q;
        q += 1;
        if (!(t != -1 && !(em->x918[t] < check_hate_tbl[v]))) {
            CMD_SKIP(em, q, 0x64);
        }
        break;
    case 1:
        q = else_ck(em, q, 0x64);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_all_pl_hate_clear(EMW *em, u8 *p) {
    EM_FIELD(em, s32 *, 0x918) = 0;
    EM_FIELD(em, s32 *, 0x91C) = 0;
    EM_FIELD(em, s32 *, 0x920) = 0;
    EM_FIELD(em, s32 *, 0x924) = 0;
    return p;
}

u8 *em_cmd_pl_ride_ck(EMW *em, u8 *p)
{
  u8 *q;
  PLW *new_var;
  u16 ok;
  s8 i;
  u8 n;
  q = p;
  ok = 1;
  switch (*(q++))
  {
    case 0:
      n = *((u8 *) MH2V(0x3F34C3, 0x6ADCEE));
      new_var = player_work;
      for (i = 0; i < n; i++)
    {
      if (new_var[i].flag604 != 0)
      {
        ok = 0;
      }
    }

      if (ok)
    {
      if (ok)
      {
        for (;;)
        {
          if ((q[0] == 0x66) && (q[1] == 1))
          {
            break;
          }
          if ((q[0] == 0x66) && (q[1] == 2))
          {
            break;
          }
          q = cmd_end_search(em, q, 0x66, 2);
          if (!ok)
          {
            break;
          }
        }

      }
      q = next_cmd_search(em, q);
      if ((q[0] == 0x66) && (q[1] == 2))
      {
        q = next_cmd_search(em, q);
      }
    }
      ;
      break;

    case 1:
      q = else_ck(em, q, 0x66);
      break;

    case 2:
      break;

  }

  return q;
}

u8 *em_cmd_em_master_ck(EMW *em, u8 *p) {
    u8 *q;
    s32 s;

    q = p;
    switch (*q++) {
    case 0:
        s = em->x8C3 != 0;
        CMD_SKIPF(em, q, 0x67, s);
        break;
    case 1:
        q = else_ck(em, q, 0x67);
        break;
    case 2:
        break;
    }
    return q;
}

u8 *em_cmd_em_cmd_reset(EMW *em, u8 *p) {
    em_cmd_reset(em);
    return p;
}

u8 *em_cmd_rnd32(EMW *em, u8 *p) {
    u8 n;
    int w;
    u16 i;
    int cum;
    u16 rnd;

    switch (*p) {
    case 0:
        n = p[1];
        cum = 0;
        i = 0;
        rnd = em->x39A & 0x1F;
        p += 2;
        if (0 < n) {
            do {
                p = cmd_end_search(em, p, 0x80, 0xFF);
                w = p[2];
                p += 3;
                if (w != 0) {
                    if ((u8)w == 0xFF) {
                        break;
                    }
                    cum = (cum + w) & 0xFF;
                    if (rnd < cum) {
                        break;
                    }
                }
                i++;
            } while (i < n);
        }
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
#ifdef VERSION_MHG      /* G (game.bin 0x58CD90): entries 11-13 too */
    case 11:
    case 12:
    case 13:
#endif
        p += 2;
        for (;;) {
            p = cmd_end_search(em, p, 0x80, 0xFF);
            if (p[1] == 0xFF) {
                p += 2;
                break;
            }
            p += 3;
        }
        break;
    case 0xFF:
        p += 1;
        break;
    }
    return p;
}

u8 *em_cmd_contents(EMW *em, u8 *p) {
    em->x822 = *p;
    if (em->x826 == 0) {
        em->cmd_p808 = p + 1;
    }
    em->x826 = 1;
    p = em->cmd_tbl[1][em->x822];
    em->cmd_top = p;
    return p;
}

u8 *em_cmd_sub_contents(EMW *em, u8 *p) {
    u8 v;

    v = *p++;
    em->x824 = *p++;
    if (em->x826 == 1) {
        em->cmd_p80C = p;
    }
    em->x826 = 2;
    p = em->cmd_tbl[15 + v][em->x824];
    em->cmd_top = p;
    return p;
}

#ifdef VERSION_MH2
u8 *em_cmd_target_set(EMW *em, u8 *p) {
    em->x827 = *p;
    switch (em->x827) {
    case 0:
        em->x827 = 0;
        p++;
        em->x828 = *p++;
        em->x829 = *p++;
        break;
    case 1:
        em->x827 = 1;
        p++;
        em->x828 = *p++;
        em->x829 = *p++;
        break;
    case 2:
    case 4:
    case 5:
    case 6:
        p++;
        em->x828 = *p++;
        em->x829 = *p++;
        break;
    case 3:             /* MH2 (game 0x730540): a 2-byte stage, in its current form (0x379B20) */
        p++;
        em->x828 = *p++;
        em->x829 = sub_main_func_00379B20(CMD_BE16(p));
        p += 2;
        em->x828 = em->x829;
        em->x73A = em->x829;
        em->x92F = EM_STG_NONE;
        break;
    case 10:
        em->x827 = 3;
        p++;
        em->x828 = *p++;
        em->x829 = *p++;
        if (em->x844 == -1) {
            em->x829 = em->stg & 0xFF;      /* MH2 reads the low byte (lbu) of both */
        } else {
            em->x829 = player_work[em->x844].stg & 0xFF;
        }
        em->x828 = em->x829;
        em->x73A = em->x829;
        em->x92F = EM_STG_NONE;
        break;
    case 13:            /* MH2: x829 = the first other live monster on this stage with EMW+0x966 set, 0xFFFF if none (guess:
                           a monster targets a monster) */
        p++;
        em->x828 = *p++;
        p++;
        {
            EMW *w = em_work;
            int i;
            for (i = 0; i < 20; i++, w++) {
                if (w->be_flag != 0 && w->stg == em->stg && w != em && w->x9E2 != 0)
                    break;
            }
            em->x829 = i < 20 ? i : 0xFFFF;
        }
        break;
    default:
        p++;
        em->x828 = *p++;
        em->x829 = *p++;
        break;
    }
    return p;
}
#else
u8 *em_cmd_target_set(EMW *em, u8 *p) {
    em->x827 = *p;
    switch (em->x827) {
    case 0:
        em->x827 = 0;
        p++;
        em->x828 = *p++;
        em->x829 = *p++;
        break;
    case 1:
        em->x827 = 1;
        p++;
        em->x828 = *p++;
        em->x829 = *p++;
        break;
    case 2:
    case 4:
    case 5:
    case 6:
        p++;
        em->x828 = *p++;
        em->x829 = *p++;
        break;
    case 3:
        p++;
        em->x828 = *p++;
        em->x829 = *p++;
        em->x828 = em->x829;
        em->x73A = em->x829;
        em->x92F = EM_STG_NONE;
        break;
    case 10:
        em->x827 = 3;
        p++;
        em->x828 = *p++;
        em->x829 = *p++;
        if (em->x844 == -1) {
            em->x829 = em->stg;
        } else {
            em->x829 = player_work[em->x844].stg;
        }
        em->x828 = em->x829;
        em->x73A = em->x829;
        em->x92F = EM_STG_NONE;
        break;
    default:
        p++;
        em->x828 = *p++;
        em->x829 = *p++;
        break;
    }
    return p;
}
#endif

u8 *em_cmd_range_ck(EMW *em, u8 *p) {
    f32 lim;
    f32 f;
    f32 v;
    u8 n;
    s32 i;
    s32 j;
    s8 t;
    u8 *q;
    u8 *r;
    f32 *w;

    q = p;
    switch (*q++) {
    case 0:
        t = em->x844;
        if (t == -1) {
            f = -1.0f;
        } else {
            f = em->x8C4[t & 0xF];
        }
        n = *q;
        q += 1;
        if (f == -1.0f) {
            i = n;
        } else {
            i = 0;
            *(f32 *)&em->x3AC = f;
            if (0 < n) {
                w = (f32 *)em;
                lim = *(f32 *)&em->x3AC;
                for (;;) {
                    v = EM_FIELD(w, f32 *, 0x810);
                    if (lim <= v) {
                        if (!(v < 0.0f)) {
                            break;
                        }
                    }
                    i += 1;
                    w += 1;
                    if (!(i < n)) {
                        break;
                    }
                }
            }
        }
        em->x82A = i;
        j = 0;
        if (0 < (u8)em->x82A) {
            do {
                q = cmd_end_search(em, next_cmd_search(em, q), 0x83, 0xFF);
                j += 1;
            } while (j < (u8)em->x82A);
        }
        q = next_cmd_search(em, q);
        break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        for (;;) {
            q = cmd_end_search(em, q, 0x83, 0xFF);
            if (q[1] == 0xFF) {
                q += 2;
                break;
            }
            q += 2;
        }
        break;
    case 0xFF:
        break;
    }
    return q;
}

u8 *em_cmd_end_command(EMW *em, u8 *p) {
    u8 list[16];
    f32 tgt[3];
    f32 d;
    f32 lim;
    EM_STG_POS *g;
    EM_ROUTE *rt;
    EM_ROUTE_PT *pt;
    u8 *r;
    s8 *w;
    s32 a;
    s32 b;
    s8 c;
    s8 i;
    s8 n;
    u8 idx;
    s16 num;

    r = p;
    switch (*p) {
    case 0x0:
        em->cmd_idx = 0;
        r = em_cmd_top(em);
        em->x83B = 0;
        em_g_init_flag_set(em, 2);
        break;
    case 0x1:
        em->x826 = 0;
        r = em->cmd_p808;
        break;
    case 0x2:
        em->x826 = 1;
        r = em->cmd_p80C;
        break;
    case 0x3:
        r = em->cmd_p840;
        break;
#ifdef VERSION_MH2
    case 0x4:
    case 0x5:
        /* MH2 (game 0x7309F0, docs/mh2/shell_route.md 2.3): 5 is 4 without the stage change at the end; kinds 0x3A / 0x48
           measure in 3D; after 10 tries the walk goes on to point 0; the new stage keeps x5A0 and its ground status */
        g = mh2_ptr((s32)em->area->x18);       /* PC guard: x18 is not a pointer for some kinds (2.1) */
        g = g != NULL ? gp_ck(em, g, em->stg) : NULL;
        rt = g != NULL ? (EM_ROUTE *)g->pos : NULL;
        if (rt == NULL) {
            r = em->cmd_p868;
            em->cmd_p868 = NULL;
            em->x827 = 0;
            em->x881 = 0;
            break;
        }
        if (em->x86D >= g->num) {
            em->x86D = g->num - 1;
        }
        pt = rt[em->x86D].pt;
        if (em->x86E >= rt->num) {
            em->x86E = rt->num - 1;
        }
        if (em->x8C3 != 0) {
            if (em->x881 == 9) {
                em->x86C = pt[em->x86E].move;
                r = ground_area_move_ptr_set(em, em->x86C);
            } else {
                em->cmd_idx = 0;
                r = em_cmd_top(em);
            }
            break;
        }
        if (em->kind == 0x3A || em->kind == 0x48) {
            d = flvecCalcDistance(em->pos, pt[em->x86E].pos);
        } else {
            d = CalcDistanceXZ(em->pos, pt[em->x86E].pos);
        }
        if (!(d <= pt[em->x86E].radius)) {
            c = em->x8BE + 1;
            em->x8BE = c;
            if (c >= 0xA) {
                if (em->x86E == 0) {
                    goto mh2_arrived;
                }
                em->x86E = 0;
                em->x8BE = 0;
            }
            em->x827 = 9;
            em->x828 = em->x86D;
            em->x829 = em->x86E;
            em->x881 = em->x827;
            em->x882 = em->x828;
            em->x883 = em->x829;
            em->x86C = pt[em->x86E].move;
            r = ground_area_move_ptr_set(em, em->x86C);
            em->cmd_top = r;
            break;
        }
        if (em->x86E != 0) {
            em->x8BE = 0;
            em->x86E = em->x86E - 1;
            em->x827 = 9;
            em->x828 = em->x86D;
            em->x829 = em->x86E;
            em->x881 = em->x827;
            em->x882 = em->x828;
            em->x883 = em->x829;
            em->x86C = pt[em->x86E].move;
            r = ground_area_move_ptr_set(em, em->x86C);
            break;
        }
    mh2_arrived:
        if (getenv("RT_EMCMD_TRACE"))
            fprintf(stderr, "emcmd: route end (FF %02X) kind %d stage %d route %d to %d, x9E2 %d, at %.0f %.0f %.0f\n", *p, em->kind,
                    em->stg, em->x882, rt[em->x882].stg, em->x9E2, em->pos[0], em->pos[1], em->pos[2]);
        if (*p == 4 && (s16)rt[em->x882].stg != -1 && em->x9E2 != 0) {
            em->pos[0] = rt[em->x86D].pos[0];
            em->pos[1] = rt[em->x86D].pos[1];
            em->pos[2] = rt[em->x86D].pos[2];
            flvecCopy(em->x5A0, em->pos);
            em->ang[1] = rt[em->x882].ang;        /* MH2 (and G's asm): no + 0x4000 */
            em->x92E = (u8)em->stg;               /* MH2 loads the low byte (stages < 200) */
            em->stg = sub_main_func_00379B20((u16)rt[em->x882].stg);
            em_area_move_init(em);                /* G's; MH2's 0x705B80 has more kinds (stand-in) */
            em_g_init_flag_set(em, 1);
            GetGroundHitStatusAreaEm(em, em->pos, (u8 *)em + 0x660, &em->x5AC, (f32 *)((u8 *)em + 0x730));
        }
        r = em->cmd_p868;
        em->cmd_p868 = NULL;
        em->x827 = 0;
        em->x881 = 0;
        break;
#else
    case 0x4:
        g = gp_ck(em, em->area->x18, em->stg);
        rt = (EM_ROUTE *)g->pos;
        if (rt == NULL) {
            r = em->cmd_p868;
            em->cmd_p868 = NULL;
            em->x827 = 0;
            em->x881 = 0;
        } else {
            if (em->x86D >= g->num) {
                em->x86D = g->num - 1;
            }
            idx = em->x86D;
            num = rt->num;
            pt = rt[idx].pt;
            if (em->x86E >= num) {
                em->x86E = num - 1;
            }
            if (em->x8C3 != 0) {
                if (em->x881 == 9) {
                    em->x86C = pt[em->x86E].move;
                    r = ground_area_move_ptr_set(em, em->x86C);
                } else {
                    em->cmd_idx = 0;
                    r = em_cmd_top(em);
                }
            } else {
                idx = em->x86E;
                if (!(CalcDistanceXZ(em->pos, pt[em->x86E].pos) <= pt[idx].radius)) {
                    c = em->x8BE + 1;
                    em->x8BE = c;
                    if (c >= 0xA) {
                        em->x86E = rt->num - 1;
                    } else {
                        em->x827 = 9;
                        em->x828 = em->x86D;
                        em->x829 = em->x86E;
                        em->x881 = em->x827;
                        em->x882 = em->x828;
                        em->x883 = em->x829;
                        em->x86C = pt[em->x86E].move;
                        r = ground_area_move_ptr_set(em, em->x86C);
                        em->cmd_top = r;
                    }
                } else if (idx == 0) {
                    r = em->cmd_p868;
                    em->cmd_p868 = NULL;
                    if (rt[em->x882].stg != -1 && em->x9E2 != 0) {
                        em->pos[0] = rt[em->x86D].pos[0];
                        em->pos[1] = rt[em->x86D].pos[1];
                        em->pos[2] = rt[em->x86D].pos[2];
#ifndef VERSION_MHG
                        em->ang[1] = (rt[em->x882].ang + 0x4000) & 0xFFFF;
#else
                        em->ang[1] = rt[em->x882].ang;    /* G's asm (0x58D330) has no + 0x4000; owner OK 4 Nov (docs/REVIEW.md) */
#endif
                        em->x92E = em->stg;
                        em->stg = rt[em->x882].stg;
                        em_area_move_init(em);
                        em_g_init_flag_set(em, 1);
                    }
                    em->x827 = 0;
                    em->x881 = 0;
                } else {
                    em->x8BE = 0;
                    em->x86E = em->x86E - 1;
                    em->x827 = 9;
                    em->x828 = em->x86D;
                    em->x829 = em->x86E;
                    em->x881 = em->x827;
                    em->x882 = em->x828;
                    em->x883 = em->x829;
                    em->x86C = pt[em->x86E].move;
                    r = ground_area_move_ptr_set(em, em->x86C);
                }
            }
        }
        break;
#endif
    case 0xF5:
        em->cmd_idx = 0;
        r = em_cmd_top(em);
        em->x83B = 0;
        em_g_init_flag_set(em, 2);
        break;
    case 0xF6:
        em->cmd_idx = 0;
        r = em_cmd_top(em);
        em->x83B = 0;
        em_g_init_flag_set(em, 2);
        break;
    case 0xF7:
        em->cmd_idx = 0;
        r = em_cmd_top(em);
        em->x83B = 0;
        em_g_init_flag_set(em, 2);
        c = em->x844;
        if (c != -1) {
            a = c & 0xF;
            em->x88F = em->x88F & (~(1 << a) & 0xFF);
            em->x890[a] = 0;
            em->x8F4[a] = 0;
            em->x918[a] = 0;
        }
        break;
    case 0xF8:
        em->x83B = em->x83B & 0xF7;
        if (em->x83B & 1) {
            r = route_ptr_set(em, em->x833);
        } else {
            em->cmd_idx = 0;
            r = em_cmd_top(em);
            em_g_init_flag_set(em, 2);
        }
        break;
    case 0xF9:
        em->x83B = em->x83B & 0xFB;
        if (em->x83B & 1) {
            r = route_ptr_set(em, em->x833);
        } else {
            em->cmd_idx = 0;
            r = em_cmd_top(em);
            em_g_init_flag_set(em, 2);
        }
        break;
    case 0xFA:
        em_cmd_top(em);
        em->x83B = em->x83B & 0xFD;
        em_search_data_set(em, 0);
        if (em->x83B & 1) {
            r = route_ptr_set(em, em->x833);
        } else {
            em->cmd_idx = 0;
            r = em_cmd_top(em);
            em_g_init_flag_set(em, 2);
        }
        break;
    case 0xFB:
        em->x84D = 0;
        r = em->cmd_p848;
        em->x92D = em->x92D + 1;
        if (em->x92D >= em->x92C) {
            if (em->x84C == 0) {
                em->x92D = -1;
                em->x92C = -1;
            } else {
                em->x92D = 0;
            }
        }
        break;
    case 0xFC:
        if (em->x8C3 == 0) {
            Em_Mode_Chg(em, 1, em_atk_mode_timer_tbl[em->kind]);
            em->x838 = em->x888;
        }
        em->cmd_idx = 0;
        r = em_cmd_top(em);
        em->x83B = 0;
        em_g_init_flag_set(em, 2);
        break;
    case 0xFD:
        em->x83B = em->x83B & 0xEF;
        if (em->x83B & 1) {
            r = route_ptr_set(em, em->x833);
        } else {
            em->cmd_idx = 0;
            r = em_cmd_top(em);
            em->x86F = 2;
        }
        break;
    case 0xFE:
        cmd_target_kind_set(em, tgt);
        d = CalcDistanceXZ(tgt, em->pos);
#ifdef VERSION_MHG      /* G (game 0x58D330): the subspecies 36 / 50 of kinds 2 / 7 */
        if (em->kind == 2 || em->kind == 0x24 || em->kind == 7 || em->kind == 0x32) {
            lim = 1000.0f;
        } else {
            lim = 500.0f;
        }
#else
        if (em->kind != 2) {
            if (em->kind == 7) {
                lim = 1000.0f;
            } else {
                lim = 500.0f;
            }
        } else {
            lim = 1000.0f;
        }
#endif
        if (d <= lim) {
            em->x92A = em->x92A + 1;
            switch (em->x830) {
            case 0:
                i = 0;
                n = 0;
                if (em->x92B > 0) {
                    w = (s8 *)list;
                    do {
                        if (em->x928 != i) {
                            *w = i;
                            w++;
                            n++;
                        }
                        i++;
                    } while (i < em->x92B);
                }
                if (n == 0) {
                    em->x928 = 0;
                } else {
                    em->x928 = list[em->x39A % n];
                }
                break;
            case 1:
                em->x928 = option_route_ptr_set(em, em->x831)[em->x92A];
                break;
            case 2:
                em->x928 = em->x928 + 1;
                break;
            }
        }
        r = route_ptr_set(em, em->x833);
        break;
    case 0xFF:
        if (em->x92A < em->x929) {
            r = route_ptr_set(em, em->x832);
        } else {
            em->x83B = em->x83B & 0xFE;
            r = set_cmd(em);
        }
        break;
    }
    em->cmd_top = r;
    return r;
}

u8 *em_cmd_position_set(EMW *em, u8 *p)
{
  f32 (*row)[3];
  f32 *v;
  row = em_cmd_pos_tbl[em->kind];
  v = row[*p];
  em->pos[0] = v[0];
  em->pos[1] = v[1];
  em->pos[2] = v[2];
  row = &em->pos;
  em->x5A0[0] = (*row)[0];
  em->x5A0[1] = (*row)[1];
  em->x5A0[2] = (*row)[2];
  return p + 1;
}

u8 *em_cmd_vec_set(EMW *em, u8 *p) {
    em->ang[1] = Em_Calc_angY(em->pos, (f32 *)((u8 *)em_cmd_pos_tbl[em->kind] + *p * 0xC)) & 0xFFFF;
    return p + 1;
}

u8 *em_cmd_demo_start(EMW *em, u8 *p) {
    return p;
}

u8 *em_cmd_wait_set(EMW *em, u8 *p) {
    return p;
}

CMD_SEL_FUNC(em_cmd_em_atk_bit, 0x94, u8, s32, em_atk_bit)

u8 *em_cmd_top(EMW *em) {
    EM_FIELD(em, s8 *, 0x826) = 0;
    return em->cmd_top = (*em->cmd_tbl)[em->cmd_idx];
}

u8 *cmd_end_search(EMW *em, u8 *p, int a2, int a3) {
    u8 c;
    u8 m;

    c = a2;
    m = a3;
    for (;;) {
        while (p[0] != c) {
            p = next_cmd_search(em, p);
        }
        if (!(p[0] == c && p[1] == 0)) {
            break;
        }
        p = next_cmd_search(em, p);
        for (;;) {
            if (p[0] == c && p[1] == m) {
                p = next_cmd_search(em, p);
                break;
            }
            if (p[0] == c) {
                p = next_cmd_search(em, p);
            }
            p = cmd_end_search(em, p, a2, a3);
        }
    }
    return p;
}

#ifdef VERSION_MH2      /* MH2 (game 0x731DA0): its own lengths (2-byte stages, the new commands; docs/mh2/em_cmd.md) */
#include "../../mh2/game/next_cmd_search.c"
#else
u8 *next_cmd_search(EMW *em, u8 *p) {
    u8 *temp_v1_10;
    u8 *temp_v1_16;
    u8 *temp_v1_19;
    u8 *temp_v1_22;
    u8 *temp_v1_36;
    u8 *temp_v1_4;
    u8 *temp_v1_8;
    u8 *var_a1;
    u8 temp_v0;
    u8 temp_v1;
    u8 temp_v1_11;
    u8 temp_v1_12;
    u8 temp_v1_13;
    u8 temp_v1_14;
    u8 temp_v1_15;
    u8 temp_v1_17;
    u8 temp_v1_18;
    u8 temp_v1_20;
    u8 temp_v1_21;
    u8 temp_v1_23;
    u8 temp_v1_24;
    u8 temp_v1_25;
    u8 temp_v1_26;
    u8 temp_v1_27;
    u8 temp_v1_28;
    u8 temp_v1_29;
    u8 temp_v1_2;
    u8 temp_v1_30;
    u8 temp_v1_31;
    u8 temp_v1_32;
    u8 temp_v1_33;
    u8 temp_v1_34;
    u8 temp_v1_35;
    u8 temp_v1_37;
    u8 temp_v1_3;
    u8 temp_v1_5;
    u8 temp_v1_6;
    u8 temp_v1_7;
    u8 temp_v1_9;

    var_a1 = p;
    temp_v0 = *var_a1;
    switch (temp_v0) {
#ifdef VERSION_MHG      /* G (game.bin 0x58E170): lengths of the new commands */
    case 0x69:
    case 0x71:
        var_a1 += 1;
        switch (*var_a1) {
        case 0:
            var_a1 += 2;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x70:
        var_a1 += 1;
        switch (*var_a1++) {
        case 0:
            var_a1 += 3;
        case 1:
            var_a1 += 1;
            break;
        }
        break;
    case 0x99:
        var_a1 += 2;
        break;
    case 0x56:          /* G: 2-byte quest number */
        var_a1 += 1;
        switch (*var_a1) {
        case 0:
            var_a1 += 3;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x57:          /* G: 2-byte quest numbers */
        var_a1 += 1;
        switch (*var_a1) {
        case 0:
            var_a1 += 3;
        case 1:
            var_a1 += 3;
            break;
        case 2:
        case 3:
            var_a1 += 1;
            break;
        }
        break;
#endif
    case 0x1:
        var_a1 += 2;
        break;
    case 0x2:
        var_a1 += 2;
        break;
    case 0x3:
        var_a1 += 2;
        break;
    case 0x4:
        var_a1 += 1;
        break;
    case 0x5:
        var_a1 += 4;
        break;
    case 0x6:
        var_a1 += 4;
        break;
    case 0x7:
        var_a1 += 2;
        break;
    case 0x8:
        var_a1 += 2;
        break;
    case 0x9:
        var_a1 += 2;
        break;
    case 0xA:
        var_a1 += 2;
        break;
    case 0xB:
        var_a1 += 1;
        temp_v1 = *var_a1;
        switch (temp_v1) {
        case 0:
            var_a1 += 2;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0xC:
        var_a1 += 3;
        break;
    case 0xD:
        var_a1 += 2;
        break;
    case 0xE:
        var_a1 += 1;
        temp_v1_2 = *var_a1;
        switch (temp_v1_2) {
        case 0:
            var_a1 += 2;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0xF:
        var_a1 += 6;
        break;
    case 0x10:
        var_a1 += 1;
        break;
    case 0x11:
        var_a1 += 1;
        break;
    case 0x12:
        var_a1 += 1;
        break;
    case 0x13:
        var_a1 += 1;
        break;
    case 0x14:
        var_a1 += 1;
        temp_v1_3 = *var_a1;
        switch (temp_v1_3) {
        case 0:
            var_a1 += 2;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x15:
        var_a1 += 1;
        switch (*var_a1++) {
        case 0:
            var_a1 += 3;
        case 1:
            var_a1 += 1;
            break;
        case 2:
        case 3:
            break;
        }
        break;
    case 0x16:
        var_a1 += 2;
        break;
    case 0x17:
        var_a1 += 5;
        break;
    case 0x18:
        var_a1 += 1;
        break;
    case 0x19:
        var_a1 += 1;
        break;
    case 0x1A:
        var_a1 += 2;
        break;
    case 0x1B:
        var_a1 += 1;
        temp_v1_6 = *var_a1;
        switch (temp_v1_6) {
        case 0:
            var_a1 += 2;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x1C:
        var_a1 += 1;
        temp_v1_7 = *var_a1;
        switch (temp_v1_7) {
        case 0:
            var_a1 += 2;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x1D:
        var_a1 += 1;
        switch (*var_a1++) {
        case 0:
            var_a1 += 3;
        case 1:
            var_a1 += 1;
            break;
        case 2:
        case 3:
            break;
        }
        break;
    case 0x1E:
        var_a1 += 1;
        break;
    case 0x20:
        var_a1 += 1;
        switch (*var_a1++) {
        case 0:
            var_a1 += 3;
        case 1:
            var_a1 += 1;
            break;
        case 2:
        case 3:
            break;
        }
        break;
    case 0x21:
        var_a1 += 1;
        temp_v1_12 = *var_a1;
        switch (temp_v1_12) {
        case 0:
            var_a1 += 1;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x22:
        var_a1 += 1;
        temp_v1_13 = *var_a1;
        switch (temp_v1_13) {
        case 0:
            var_a1 += 2;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x23:
        var_a1 += 1;
        temp_v1_14 = *var_a1;
        switch (temp_v1_14) {
        case 0:
            var_a1 += 3;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x24:
        var_a1 += 1;
        temp_v1_15 = *var_a1;
        switch (temp_v1_15) {
        case 0:
            var_a1 += 2;
            break;
        case 1:
            var_a1 += 1;
            break;
        }
        break;
    case 0x25:
        var_a1 += 1;
        break;
    case 0x26:
        var_a1 += 2;
        break;
    case 0x27:
        var_a1 += 1;
        switch (*var_a1++) {
        case 0:
            var_a1 += 3;
        case 1:
            var_a1 += 1;
            break;
        case 2:
        case 3:
            break;
        }
        break;
    case 0x28:
        var_a1 += 2;
        break;
    case 0x29:
        var_a1 += 2;
        break;
    case 0x2A:
        var_a1 += 2;
        break;
    case 0x2B:
        var_a1 += 1;
        temp_v1_18 = *var_a1;
        switch (temp_v1_18) {
        case 0:
            var_a1 += 3;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x2C:
        var_a1 += 1;
        switch (*var_a1++) {
        case 0:
            var_a1 += 3;
        case 1:
            var_a1 += 1;
            break;
        case 2:
        case 3:
            break;
        }
        break;
    case 0x2D:
        var_a1 += 1;
        break;
    case 0x2E:
        var_a1 += 2;
        break;
    case 0x2F:
        var_a1 += 2;
        break;
    case 0x30:
        var_a1 += 1;
        break;
    case 0x31:
        var_a1 += 1;
        break;
    case 0x32:
        var_a1 += 1;
        temp_v1_21 = *var_a1;
        switch (temp_v1_21) {
        case 0:
            var_a1 += 2;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x33:
        var_a1 += 1;
        switch (*var_a1++) {
        case 0:
            var_a1 += 3;
        case 1:
            var_a1 += 1;
            break;
        case 2:
        case 3:
            break;
        }
        break;
    case 0x34:
        var_a1 += 1;
        temp_v1_24 = *var_a1;
        switch (temp_v1_24) {
        case 0:
            var_a1 += 3;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x35:
        var_a1 += 2;
        break;
    case 0x38:
        var_a1 += 2;
        break;
    case 0x39:
        var_a1 += 2;
        break;
    case 0x3A:
        var_a1 += 2;
        break;
    case 0x3B:
        var_a1 += 2;
        break;
    case 0x3C:
        var_a1 += 2;
        break;
    case 0x3D:
        var_a1 += 1;
        temp_v1_25 = *var_a1;
        switch (temp_v1_25) {
        case 0:
            var_a1 += 2;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x3E:
        var_a1 += 1;
        temp_v1_26 = *var_a1;
        switch (temp_v1_26) {
        case 0:
            var_a1 += 3;
        case 1:
            var_a1 += 2;
            break;
        case 2:
        case 3:
            var_a1 += 1;
            break;
        }
        break;
    case 0x3F:
        var_a1 += 3;
        break;
    case 0x40:
        var_a1 += 2;
        break;
    case 0x41:
        var_a1 += 2;
        break;
    case 0x42:
        var_a1 += 1;
        temp_v1_27 = *var_a1;
        switch (temp_v1_27) {
        case 0:
            var_a1 += 2;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x44:
        var_a1 += 2;
        break;
    case 0x45:
        var_a1 += 2;
        break;
    case 0x46:
        var_a1 += 1;
        temp_v1_28 = *var_a1;
        switch (temp_v1_28) {
        case 0:
            var_a1 += 3;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x47:
        var_a1 += 2;
        break;
    case 0x48:
        var_a1 += 2;
        break;
    case 0x49:
        var_a1 += 2;
        break;
    case 0x4A:
        var_a1 += 2;
        break;
    case 0x4B:
        var_a1 += 1;
        break;
    case 0x4C:
        var_a1 += 1;
        break;
    case 0x4D:
        var_a1 += 1;
        break;
    case 0x4E:
    case 0x4F:
    case 0x50:
        var_a1 += 2;
        break;
    case 0x51:
        var_a1 += 2;
        break;
    case 0x52:
        var_a1 += 1;
        break;
    case 0x53:
        var_a1 += 1;
        break;
    case 0x54:
        var_a1 += 2;
        break;
    case 0x55:
        var_a1 += 2;
        break;
#ifndef VERSION_MHG
    case 0x56:
        var_a1 += 1;
        temp_v1_29 = *var_a1;
        switch (temp_v1_29) {
        case 0:
            var_a1 += 2;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
#endif
#ifndef VERSION_MHG
    case 0x57:
        var_a1 += 1;
        temp_v1_30 = *var_a1;
        switch (temp_v1_30) {
        case 0:
            var_a1 += 3;
        case 1:
            var_a1 += 2;
            break;
        case 2:
        case 3:
            var_a1 += 1;
            break;
        }
        break;
#endif
    case 0x58:
        var_a1 += 1;
        break;
    case 0x59:
        var_a1 += 2;
        break;
    case 0x5A:
        var_a1 += 1;
        temp_v1_31 = *var_a1;
        switch (temp_v1_31) {
        case 0:
            var_a1 += 2;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x5B:
        var_a1 += 2;
        break;
    case 0x5C:
        var_a1 += 2;
        break;
    case 0x5D:
        var_a1 += 2;
        break;
    case 0x5E:
        var_a1 += 1;
        temp_v1_32 = *var_a1;
        switch (temp_v1_32) {
        case 0:
            var_a1 += 2;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x5F:
        var_a1 += 1;
        break;
    case 0x60:
        var_a1 += 2;
        break;
    case 0x61:
        var_a1 += 1;
        break;
    case 0x62:
        var_a1 += 2;
        break;
    case 0x63:
        var_a1 += 2;
        break;
    case 0x64:
        var_a1 += 1;
        temp_v1_33 = *var_a1;
        switch (temp_v1_33) {
        case 0:
            var_a1 += 2;
            break;
        case 1:
        case 2:
            var_a1 += 1;
            break;
        }
        break;
    case 0x65:
        var_a1 += 1;
        break;
    case 0x66:
        var_a1 += 2;
        break;
    case 0x67:
        var_a1 += 2;
        break;
    case 0x68:
        var_a1 += 1;
        break;
    case 0x80:
        var_a1 += 1;
        temp_v1_34 = *var_a1;
        switch (temp_v1_34) {
        case 0x0:
            var_a1 += 3;
        case 0x1:
        case 0x2:
        case 0x3:
        case 0x4:
        case 0x5:
        case 0x6:
        case 0x7:
        case 0x8:
        case 0x9:
        case 0xA:
#ifdef VERSION_MHG      /* G (game.bin 0x58EFA8): entries 0xB-0xD too (quest 89's kind 18 program) */
        case 0xB:
        case 0xC:
        case 0xD:
#endif
            var_a1 += 2;
            break;
        case 0xFF:
            var_a1 += 1;
            break;
        }
        break;
    case 0x81:
        var_a1 += 2;
        break;
    case 0x82:
        var_a1 += 3;
        break;
    case 0x83:
        var_a1 += 1;
        temp_v1_35 = *var_a1;
        switch (temp_v1_35) {
        case 0x0:
            var_a1 += 4;
            break;
        case 0x1:
        case 0x2:
        case 0x3:
        case 0x4:
        case 0x5:
        case 0xFF:
            var_a1 += 1;
            break;
        }
        break;
    case 0x84:
        var_a1 += 1;
        break;
    case 0xFF:
        var_a1 += 2;
        break;
    case 0x90:
        var_a1 += 2;
        break;
    case 0x91:
        var_a1 += 2;
        break;
    case 0x92:
    case 0x93:
        var_a1 += 1;
        break;
    case 0x94:
        var_a1 += 1;
        switch (*var_a1++) {
        case 0:
            var_a1 += 2;
        case 1:
            var_a1 += 1;
            break;
        case 2:
        case 3:
            break;
        }
        break;
    default:
        EM_FIELD(em, s8 *, 0x9DA) = 4;
        break;
    }
    return var_a1;
}
#endif

u8 *else_ck(EMW *em, u8 *p, int code) {
    int new_var;
    u8 c;

    c = code;
    if (p[0] == c && p[1] == 2) {
        p = next_cmd_search(em, p);
        goto done;
    }
    new_var = 2;
    for (;;) {
        if (p[new_var * 0] == c && p[1] == 2) {
            p = next_cmd_search(em, p);
            goto done;
        }
        p = cmd_end_search(em, p, code, 2);
    }
done:
    return p;
}

void em_cmd_reset(EMW *em) {
    if (em->x8C3 == 0 && em->x86F == 0) {
        em_g_init_flag_set(em, 2);
    }
    em->x84E = 1;
    reset_flag_ck(em);
}

void Em_Next_Stage_Pos(EMW *em) {
    EM_STG_BOX *from;
    EM_STG_BOX *to;
    f32 v[6];
    f32 x;
    f32 z;

    em->x92E = em->stg;
    em->stg = (u16)em->x73A;
    from = Stage_data_get(em->x92E);
    to = Stage_data_get(em->stg);
    v[0] = from->x + from->w / 2.0f;
    v[2] = from->z + from->d / 2.0f;
    v[3] = to->x + to->w / 2.0f;
    v[5] = to->z + to->d / 2.0f;
    switch ((u16)((((Em_Calc_angY(v, v + 3) & 0xFFFF) + 0x1000) & 0xFFFF) >> 13)) {
    case 4:
        x = to->w / 2.0f;
        z = to->d;
        break;
    case 5:
        x = to->w;
        z = to->d;
        break;
    case 6:
        x = to->w;
        z = to->d / 2.0f;
        break;
    case 7:
        x = to->w;
        z = 0.0f;
        break;
    case 0:
        x = to->w / 2.0f;
        z = 0.0f;
        break;
    case 1:
        x = 0.0f;
        z = x;
        break;
    case 2:
        x = 0.0f;
        z = to->d / 2.0f;
        break;
    case 3:
        x = 0.0f;
        z = to->d;
        break;
    }
    em->pos[0] = x;
    em->pos[2] = z;
    em->x5A0[0] = x;
    em->x5A0[2] = z;
    em->adj_z = 50.0f;
    em->x5A0[1] = area_move_high_y_tbl[em->stg];
    em->pos[1] = em->x5A0[1];
    em_area_move_init(em);
}

#ifdef VERSION_MH2
/* MH2's st_mv_ptr_ck (game 0x7083B0): per kind (D_008BF320) a pointer per rank (game_w+0x30 byte, used as is), each a list of
   {s32 key, rows} ended by key -1 or key == the byte EMW+0x964 (meaning unknown); the rows {u16 stage, pad, u16 *next} end at
   stage 255 or the row whose group (0x379AC0) is the monster's stage's, at most 197. Returns that row's neighbour list (u16,
   ended by 0xFFFF) or NULL. */
/* MH2 (game 0x733430): G's with u16 neighbour lists and every stage in its current form (0x379B20) */
void NextStage_No_Set(EMW *em) {
    f32 cur[3];
    f32 tgt[3];
    f32 vec[8][3];
    s16 ids[8];
    u16 ang0;
    u16 ang[8];
    u16 diff[8];
    s16 *conn;
    EM_STG_BOX *b;
    s32 i;
    s32 n;
    s32 ok;
    s32 best;
    u16 bestd = 0;

    if (em->x92F == 0xFFFF) {
        em->x92F = em->x73A & 0xFF;     /* (lbu: the low byte) */
    }
    conn = mh2_st_mv_ptr_ck(em);
    ok = 0;
    if (conn != NULL) {
        for (i = 0; i < 8; i++) {
            if ((u16)em->x73A == sub_main_func_00379B20(conn[i])) {
                ok = 1;
                break;
            }
            if (conn[i] == -1) {
                break;
            }
        }
    } else {
        ok = 1;
    }
    if (ok) {
        return;
    }
    b = (EM_STG_BOX *)Stage_data_get(em->stg);
    cur[0] = b->x + b->w / 2.0f;
    cur[2] = b->z + b->d / 2.0f;
    b = (EM_STG_BOX *)Stage_data_get((u16)em->x73A);
    tgt[0] = b->x + b->w / 2.0f;
    tgt[2] = b->z + b->d / 2.0f;
    n = 0;
    for (i = 0; i < 8 && conn[i] != -1; i++) {
        b = (EM_STG_BOX *)Stage_data_get(conn[i]);
        ids[n] = conn[i];
        vec[n][0] = b->x + b->w / 2.0f;
        vec[n][2] = b->z + b->d / 2.0f;
        n++;
    }
    if (n == 1) {
        em->x73A = sub_main_func_00379B20(ids[0]);
        return;
    }
    best = -1;
    ang0 = Em_Calc_angY(cur, tgt);
    for (i = 0; i < n; i++) {
        if (em->x92E != 0xFFFF && em->x92E == sub_main_func_00379B20(conn[i])) {
            continue;
        }
        ang[i] = Em_Calc_angY(cur, vec[i]);
        diff[i] = ang[i] - ang0;
        if (diff[i] >= 0x8001) {
            diff[i] = 0x10000 - diff[i];
        }
        if (best == -1) {
            bestd = diff[i];
            best = i;
        } else if (diff[i] < bestd) {
            best = i;
            bestd = diff[i];
        }
    }
    if (best >= 0 && conn[best] != -1) {        /* (MH2 reads conn[-1] when every entry was skipped; the PC does not) */
        em->x73A = sub_main_func_00379B20(conn[best]);
    }
}
#else
void NextStage_No_Set(EMW *em) {
    s8 ids[8];
    f32 cur[3];
    f32 tgt[3];
    f32 vec[8][3];
    u16 ang0;
    u16 ang[8];
    u16 diff[8];
    s8 *conn;
    EM_STG_BOX *b;
    s32 i;
    s32 n;
    s32 ok;
    s32 best;
    u16 bestd;
    s8 id;

    if (em->x92F == EM_STG_NONE) {
        em->x92F = em->x73A;
    }
    conn = st_mv_ptr_ck(em);
    ok = 0;
    if (conn != 0) {
        i = 0;
        for (;;) {
            id = conn[i];
            if ((u16)em->x73A == id) {
                ok = 1;
                break;
            }
            if (id != -1) {
                i = (s8)(i + 1);
                if (i >= 8) {
                    break;
                }
            } else {
                break;
            }
        }
    } else {
        ok = 1;
    }
    if (ok == 0) {
        b = Stage_data_get(em->stg);
        cur[0] = b->x + b->w / 2.0f;
        cur[2] = b->z + b->d / 2.0f;
        b = Stage_data_get(em->x73A);
        tgt[0] = b->x + b->w / 2.0f;
        tgt[2] = b->z + b->d / 2.0f;
        conn = st_mv_ptr_ck(em);
        i = 0;
        n = 0;
        for (;;) {
            id = conn[i];
            if (id == -1) {
                break;
            }
            b = Stage_data_get(id);
            n = (s8)(n + 1);
            ids[n - 1] = conn[i];
            i = (s8)(i + 1);
            vec[n - 1][0] = b->x + b->w / 2.0f;
            vec[n - 1][2] = b->z + b->d / 2.0f;
            if (i >= 8) {
                break;
            }
        }
        if (n == 1) {
            em->x73A = ids[0];
            return;
        }
        best = -1;
        ang0 = Em_Calc_angY(cur, tgt);
        for (i = 0; i < n; i = (s8)(i + 1)) {
            if (em->x92E != EM_STG_NONE && em->x92E == conn[i]) {
                continue;
            }
            ang[i] = Em_Calc_angY(cur, vec[i]);
            diff[i] = ang[i] - ang0;
            if (diff[i] >= 0x8001) {
                diff[i] = 0x10000 - diff[i];
            }
            if ((s8)best == -1) {
                bestd = diff[i];
                best = (s8)i;
            } else if (diff[i] < bestd) {
                best = (s8)i;
                bestd = diff[i];
            }
        }
        id = conn[(s8)best];
        if (id != -1) {
            em->x73A = id;
        }
    }
}
#endif

#ifdef VERSION_MHG
/* G (game 0x58F820, from the asm; PC only): the exit side is picked from the SIGNED offset of the next area's
 * centre: left / near third (<= -w/3) -> 0, |offset| <= 2w/3 -> middle, else the far side; both middle -> the side
 * the offset points to (sign test). MH1 (below) compared the offset with w/3 and 2w/3, so a next area to the left
 * or in front always gave side 0 or the middle. */
f32 flAbs(f32);
void NextStage_Dir_Set(EMW *em, f32 *out) {
    EM_STG_BOX *cur;
    s8 flag;
    EM_STG_BOX *to;
    f32 dz;
    f32 dx;

    to = Stage_data_get((u16)em->x73A);
    cur = Stage_data_get(em->stg);
    flag = 0;
    dx = (to->x + to->w / 2.0f) - (cur->x + cur->w / 2.0f);
    dz = (to->z + to->d / 2.0f) - (cur->z + cur->d / 2.0f);
    if (dx <= -(cur->w / 3.0f)) {
        out[0] = 0.0f;
    } else if (flAbs(dx) <= (2.0f * cur->w) / 3.0f) {
        flag = 1;
        out[0] = cur->w / 2.0f;
    } else {
        out[0] = cur->w;
    }
    if (dz <= -(cur->d / 3.0f)) {
        out[2] = 0.0f;
    } else if (flAbs(dz) <= (2.0f * cur->d) / 3.0f) {
        flag |= 2;
        out[2] = cur->d / 2.0f;
    } else {
        out[2] = cur->d;
    }
    if (flag == 3) {
        if (dx <= 0.0f) {
            out[0] = 0.0f;
        } else {
            out[0] = cur->w;
        }
        if (dz <= 0.0f) {
            out[2] = 0.0f;
        } else {
            out[2] = cur->d;
        }
    }
    out[1] = area_move_high_y_tbl[em->stg];
}
#else
void NextStage_Dir_Set(EMW *em, f32 *out) {
    EM_STG_BOX *cur;
    s8 flag;
    EM_STG_BOX *to;
    f32 dz;
    f32 dx;

    to = Stage_data_get((u16)em->x73A);
    cur = Stage_data_get(em->stg);
    flag = 0;
    dx = (to->x + to->w / 2.0f) - (cur->x + cur->w / 2.0f);
    dz = to->d / 2.0f + to->z;
    dz -= cur->d / 2.0f + cur->z;
    if (dx <= cur->w / 3.0f) {
        out[0] = 0.0f;
    } else if (dx <= (2.0f * cur->w) / 3.0f) {
        out[0] = cur->w / 2.0f;
        flag = 1;
    } else {
        out[0] = cur->w;
    }
    if (dz <= cur->d / 3.0f) {
        out[2] = 0.0f;
    } else if (dz <= (2.0f * cur->d) / 3.0f) {
        flag |= 2;
        out[2] = cur->d / 2.0f;
    } else {
        out[2] = cur->d;
    }
    if (flag == 3) {
        if (dx <= cur->w / 2.0f) {
            out[0] = 0.0f;
        } else {
            out[0] = cur->w;
        }
        if (dz <= cur->d / 2.0f) {
            out[2] = 0.0f;
        } else {
            out[2] = cur->d;
        }
    }
    out[1] = area_move_high_y_tbl[em->stg];
}
#endif

void em_cdm_act_flag_ck(EMW *em) {
    s32 i;
    s32 cnt;
    u8 n;
    u8 m;

    switch (em->x82B) {
    case 0:
        EM_FIELD(em, s8 *, 0x880) = 0;
        return;
    case 1:
        n = *(u8 *)MH2V(0x3F34C3, 0x6ADCEE);
        i = 0;
        cnt = 0;
        for (; i < n; i++) {
            if (em->x914 & (1 << i)) {
                cnt += 1;
            }
        }
        if (cnt == 0) {
            EM_FIELD(em, s8 *, 0x880) = 0;
            return;
        }
        EM_FIELD(em, s8 *, 0x880) = 1;
        em->x881 = 1;
        em->x882 = 0;
        m = *(u8 *)MH2V(0x3F34C3, 0x6ADCEE);
        i = 0;
        if (0 < m) {
            while (!(em->x914 & (1 << i)) && ++i < m) {
            }
        }
        em->x883 = i;
        break;
    }
}

#ifdef VERSION_MH2
/* MH2 (game 0x733B10): a 6-byte header (u16 count at +4), 8-byte entries (weight byte at +4, then the u16 stage at +6);
   returns the picked entry's stage (as G, a pointer the caller reads; here to a u16) */
u8 *area_route_rnd32(EMW *em, u8 *a) {
    u16 n = *(u16 *)(a + 4);
    u16 i;
    int cum = 0;
    u16 rnd = em->x39A & 0x1F;
    int w;

    a += 6;
    for (i = 0; i < n; i++) {
        w = a[4];
        a += 6;
        if (w == 0) {
            a += 2;
            continue;
        }
        if ((u8)w == 0xFF) {
            break;
        }
        cum = (cum + w) & 0xFF;
        if (rnd < cum) {
            break;
        }
        a += 2;
    }
    return a;
}
#else
u8 *area_route_rnd32(EMW *em, u8 *a) {
    u8 n;
    u16 i;
    int cum;
    u16 rnd;
    int w;

    n = a[2];
    cum = 0;
    i = 0;
    rnd = em->x39A & 0x1F;
    a += 3;
    for (; i < n; i++) {
        w = a[2];
        a += 3;
        if (w == 0) {
            a += 1;
        } else {
            if ((u8)w == 0xFF) {
                break;
            }
            cum = (cum + w) & 0xFF;
            if (rnd < cum) {
                break;
            }
            a += 1;
        }
    }
    return a;
}
#endif

u8 *set_cmd(EMW *em) {
    u8 f = em->x83B;
    if (f & 0x20) {
        return em->cmd_find;
    }
    if (f & 0x10) {
        return em->cmd_kehai;
    }
    if (f & 1) {
        return em->cmd_route;
    }
    return em->cmd_pc;
}

void ret_cmd(EMW *em, u8 *p) {
    u8 f = em->x83B;
    if (f & 0x20) {
        em->cmd_find = p;
        return;
    }
    if (f & 0x10) {
        em->cmd_kehai = p;
        return;
    }
    if (f & 1) {
        em->cmd_route = p;
        return;
    }
    em->cmd_pc = p;
}

u8 *route_ptr_set(EMW *em, u8 n) {
    u8 **t = em->cmd_tbl[2];
    if (t == 0) {
        return 0;
    }
    return t[n];
}

u8 *kehai_ptr_set(EMW *em, u8 n) {
    u8 **t = em->cmd_tbl[3];
    if (t == 0) {
        return 0;
    }
    return t[n];
}

u8 *find_ptr_set(EMW *em, u8 n) {
    u8 **t = em->cmd_tbl[4];
    if (t == 0) {
        return 0;
    }
    return t[n];
}

u8 *smell_ptr_set(EMW *em, u8 n) {
    u8 **t = em->cmd_tbl[8];
    if (t == 0) {
        return 0;
    }
    return t[n];
}

u8 *yobi_ptr_set(EMW *em, u8 n) {
    u8 **t = em->cmd_tbl[10];
    if (t == 0) {
        return 0;
    }
    return t[n];
}

u8 *ikari_ptr_set(EMW *em, u8 n) {
    u8 **t = em->cmd_tbl[11];
    if (t == 0) {
        return 0;
    }
    return t[n];
}

u8 *action_ptr_set(EMW *em, u8 n) {
    u8 **t = em->cmd_tbl[9];
    if (t == 0) {
        return 0;
    }
    return t[n];
}

u8 *area_route_ptr_set(EMW *em, u8 n) {
    u8 **t = em->cmd_tbl[5];
    if (t == 0) {
        return 0;
    }
    return t[n];
}

u8 *area_move_ptr_set(EMW *em, u8 n) {
    return em->cmd_tbl[6][n];
}

u8 *option_route_ptr_set(EMW *em, u8 n) {
    u8 **t = em->cmd_tbl[2];
    if (t == 0) {
        return 0;
    }
    return t[n];
}

u8 *ground_area_move_ptr_set(EMW *em, u8 n) {
    u8 **t = em->cmd_tbl[12];
    if (t == 0) {
        return 0;
    }
    return t[n];
}

u8 *no_floor_ptr_set(EMW *em) {
    u8 **t = em->cmd_tbl[13];
    if (t == 0) {
        return 0;
    }
    return *t;
}

u8 *unko_ptr_set(EMW *em) {
    u8 **t = em->cmd_tbl[14];
    if (t == 0) {
        return 0;
    }
    return *t;
}

u8 *cancel_prog_ck(EMW *em) {
    u8 *r;
    u8 f;

    f = em->x917;
    if (f == 0) {
        return 0;
    }
    r = 0;
    if (((u8)(f & 0xFF) & 0x40) && em_cancel_act_ck(em, 0x40) == 0) {
        r = unko_ptr_set(em);
        em->x917 = 0;
        em->x83B = 0x40;
    }
    if ((em->x917 & 0x80) && em_cancel_act_ck(em, 0x80) == 0 && r == 0) {
        r = no_floor_ptr_set(em);
        em->x917 = 0;
        em->x83B = 0x80;
    }
    if ((em->x917 & 0x20) && em_cancel_act_ck(em, 0x20) == 0) {
        em->cmd_find = find_ptr_set(em, 0);
        if (r == 0) {
            r = em->cmd_find;
        }
        em->x917 &= 0xCE;
        em->x83B |= 0x20;
    }
    if ((em->x917 & 0x10) && em_cancel_act_ck(em, 0x10) == 0) {
        em->cmd_kehai = kehai_ptr_set(em, 0);
        if (r == 0) {
            r = em->cmd_kehai;
        }
        em->x917 &= 0xEF;
        em->x83B |= 0x10;
    }
    if ((em->x917 & 8) && em_cancel_act_ck(em, 8) == 0) {
        em->cmd_ikari = ikari_ptr_set(em, 0);
        if (r == 0) {
            r = em->cmd_ikari;
        }
        em->x917 &= 0xF7;
        em->x83B |= 8;
    }
    if ((em->x917 & 4) && em_cancel_act_ck(em, 4) == 0) {
        em->cmd_yobi = yobi_ptr_set(em, 0);
        if (r == 0) {
            r = em->cmd_yobi;
        }
        em->x917 &= 0xC8;
        em->x83B |= 4;
    }
    if ((em->x917 & 2) && em_cancel_act_ck(em, 2) == 0) {
        em->cmd_smell = smell_ptr_set(em, 0);
        if (r == 0) {
            r = em->cmd_smell;
        }
        em->x917 &= 0xCC;
        em->x83B |= 2;
    }
    if (r != 0) {
        em->cmd_top = r;
    }
    return r;
}

void reset_flag_ck(EMW *em) {
    if (EM_FIELD(em, u8 *, 0x84E) != 0) {
        EM_FIELD(em, s8 *, 0x839) = 0;
        em->x84E = 0;
        EM_FIELD(em, s8 *, 0x83B) = 0;
        em->cmd_idx = 0;
        em->cmd_pc = em_cmd_top(em);
        em->x928 = -1;
        em->x929 = -1;
        em->x92D = -1;
        em->x92C = -1;
        em->x92F = EM_STG_NONE;
        em->x92E = EM_STG_NONE;
        em->x854 = 0;
    }
}

