/* emu03 - monster update 0x0010C990-0x0010CD30: em_die, em_erase, enemy_mv. Whole file in emupd_nm.c. */
#include "types.h"
#ifndef __MWERKS__
unsigned char Em_max_parts_get(int);   /* (declared before its first use) */
#endif

typedef struct PRIM_H { u8 _pad00[8]; f32 pos[3]; void (*trans)(struct PRIM_H *); struct EMX *owner; } PRIM_H;

struct EMX;
typedef struct EMX {
    u8 be_flag;                 /* 0x000 */
    u8 x01;                     /* 0x001 */
    u8 kind;                    /* 0x002 monster kind */
    u8 _pad003;
    u8 state;                   /* 0x004 0 init, 1 move, 2 die, 3 erase */
    u8 _pad005[0x10 - 5];
    u8 x10;                     /* 0x010 */
    u8 _pad011[0x1E - 0x11];
    u8 x1E;                     /* 0x01E */
    u8 _pad01F[0x20 - 0x1F];
    f32 mat[16];                /* 0x020 */
    u8 _pad060[0xA0 - 0x60];
    s32 ang[3];                 /* 0x0A0 */
    f32 pos[3];                 /* 0x0AC */
    u8 _pad0B8[MH2_EM(0x1A0) - MH2_EM(0xB8)];
    f32 spd0;                   /* 0x1A0 */
    u8 _pad1A4[MH2_EM(0x1F0) - MH2_EM(0x1A4)];
    f32 spd1;                   /* 0x1F0 */
    u8 _pad1F4[MH2_EM(0x240) - MH2_EM(0x1F4)];
    f32 spd2;                   /* 0x240 */
    u8 _pad244[MH2_EM(0x290) - MH2_EM(0x244)];
    f32 spd3;                   /* 0x290 */
    u8 _pad294[MH2_EM(0x2DC) - MH2_EM(0x294)];
    u16 x2DC, x2DE, x2E0, x2E2; /* 0x2DC cleared by em_init */
    u8 _pad2E4[MH2_EM(0x300) - MH2_EM(0x2E4)];
    u16 parts;                  /* 0x300 */
    u8 _pad302[MH2_EM(0x388) - MH2_EM(0x302)];
    u8 x388;                    /* 0x388 */
    u8 _pad389[MH2_EM(0x3A8) - MH2_EM(0x389)];
    s32 x3A8;                   /* 0x3A8 */
    u8 _pad3AC[MH2_EM(0x3CC) - MH2_EM(0x3AC)];
    void (**prog)(struct EMX *); /* 0x3CC per-monster program table */
    u8 _pad3D0[MH2_EM(0x4E6) - MH2_EM(0x3D0)];
    u8 hagi[0x20];              /* 0x4E6 set to 1 by em_init */
    u8 _pad506[MH2_EM(0x564) - MH2_EM(0x506)];
    PRIM_H *prim;               /* 0x564 */
    s16 prim_no;                /* 0x568 */
    u8 _pad56A[MH2_EM(0x5A0) - MH2_EM(0x56A)];
    f32 old_pos[3];             /* 0x5A0 */
    f32 floor;                  /* 0x5AC */
    u8 _pad5B0[MH2_EM(0x70C) - MH2_EM(0x5B0)];
    u8 x70C[0x2A];              /* 0x70C ground info */
    stg_t stg;                  /* 0x736 */
    u8 _pad737[MH2_EM(0x798) - MH2_EM(0x737)];
    f32 draw_mode;              /* 0x798 */
    u8 _pad79C[MH2_EM(0x7E4) - MH2_EM(0x79C)];
    u8 x7E4[0xA0];              /* 0x7E4 */
    s8 x884, x885;              /* 0x884 */
    u8 _pad886[MH2_EM(0x88E) - MH2_EM(0x886)];
    u8 x88E;                    /* 0x88E master player */
    u8 _pad88F[MH2_EM(0x930) - MH2_EM(0x88F)];
    f32 act_spd;                /* 0x930 */
} EMX;

typedef struct PLX { u8 _pad00[0xAC]; f32 pos[3]; } PLX;
typedef struct GWX { u8 _pad00[0x14]; u8 stage; u8 _pad15[0xD1 - 0x15]; u8 master; } GWX;

extern GWX game_w;
extern PLX player_work;
extern u8 ot0[], ot1[];

void em_work_set(EMX *);
void em_status_init(EMX *);
void func_53A190(EMX *);
void func_5341D0(EMX *, int);
void func_536BC0(EMX *, int);
void func_539C90(EMX *);
void func_539C40(EMX *);
void func_53A2B0(EMX *);
#ifdef __MWERKS__
int Em_max_parts_get(int);
#else
unsigned char Em_max_parts_get(int);   /* the real return type (tools/check_kr_returns.py) */
#endif
void em_init_sub(EMX *);
void em_dur_init(EMX *);
void World_calc(EMX *);
void pl_timer_calc(EMX *);
void hit_stop_calc(EMX *);
void cpRotMatrixYXZ2(s32 *, f32 *);
void func_534680(EMX *);
void func_5363C0(EMX *);
void func_536530(EMX *);
void frame_move(EMX *);
void HitWallPlayer(EMX *, int);
void GetGroundHitStatusAreaEm(EMX *, f32 *, u8 *, f32 *, u8 *);
void GetEmMaterialData(EMX *);
void Quest_enemy_die(EMX *);
void Em_hagi_point_clr(EMX *);
void push_em_work(EMX *);
void em_move(EMX *);
void em_die(EMX *);
void em_erase(EMX *);
void em_init(EMX *);
void em_effect_move(EMX *);
f32 flArcTan2(f32, f32);
int flConvertRtoS(f32);
void add_prim(void *, PRIM_H *, int, int);





extern void (**em_prog_tbl[])(EMX *);
extern u8 enemy_trans[];
s16 get_prim(void);
PRIM_H *get_prim_ptr(int);
void func_566670(EMX *);
void func_57EFA0(EMX *);
void func_5873D0(EMX *);
void func_58B850(EMX *);
void func_58F8B0(EMX *);
void func_59A2C0(EMX *);
void func_5A7F70(EMX *);
void func_5AD5A0(EMX *);
void func_5AF530(EMX *);
void func_5B52D0(EMX *);
void func_5C2AC0(EMX *);
void func_5D0610(EMX *);
void func_5D9F20(EMX *);
void func_5E6C80(EMX *);
void func_5E7920(EMX *);
void func_5EBA50(EMX *);
void func_600010(EMX *);
void func_60D450(EMX *);
void func_6140B0(EMX *);
void func_6147D0(EMX *);


#if !defined(G_PART) || G_PART == 2
void em_die(EMX *w) {
    pl_timer_calc(w);
    hit_stop_calc(w);
    w->old_pos[0] = w->pos[0];
    w->old_pos[1] = w->pos[1];
    w->old_pos[2] = w->pos[2];
    if (w->x884 != 0) {
        w->x884--;
    }
    if (w->x885 != 0) {
        w->x885--;
    }
    w->state++;
    w->x01 = 0;
    w->ang[0] = (u16)w->ang[0];
    w->ang[1] = (u16)w->ang[1];
    w->ang[2] = (u16)w->ang[2];
    cpRotMatrixYXZ2(w->ang, w->mat);
    func_534680(w);
    func_5363C0(w);
    func_536530(w);
    w->spd0 = 2.0f * w->act_spd;
    w->spd1 = 2.0f * w->act_spd;
    w->spd2 = 2.0f * w->act_spd;
    w->spd3 = 2.0f * w->act_spd;
    frame_move(w);
    HitWallPlayer(w, 0);
    GetGroundHitStatusAreaEm(w, w->pos, w->x70C, &w->floor, w->x7E4);
    if (w->x388 != 2 && w->x388 != 4) {
        w->pos[1] = w->floor;
    }
    GetEmMaterialData(w);
}
#endif

#if !defined(G_PART) || G_PART == 1
void em_erase(EMX *w) {
    Quest_enemy_die(w);
    Em_hagi_point_clr(w);
    push_em_work(w);
}
#endif

#if !defined(G_PART) || G_PART == 3
int enemy_mv(EMX *w) {
    switch (w->state) {
    case 0:
        em_init(w);
        em_effect_move(w);
        World_calc(w);
        return 0;
    case 1:
        em_move(w);
        break;
    case 2:
        em_die(w);
        break;
    case 3:
        em_erase(w);
        return 1;
    }
    em_effect_move(w);
    if (w->x01 != 0 && w->stg == game_w.stage) {
        w->x3A8 = ((u16)flConvertRtoS(flArcTan2(-(player_work.pos[2] - w->pos[2]), player_work.pos[0] - w->pos[0])) + 0x4000) - w->ang[1];
        w->prim->pos[0] = w->pos[0];
        w->prim->pos[1] = w->pos[1];
        w->prim->pos[2] = w->pos[2];
        if (w->prim != 0) {
            if (w->draw_mode == 1.0f) {
#ifdef VERSION_MHG
                if (w->kind == 2 || w->kind == 0x24 || w->kind == 7 || w->kind == 0x32) {
#else
                if (w->kind == 2 || w->kind == 7) {
#endif
                    add_prim(ot1, w->prim, 0x20, 1);
                } else {
                    add_prim(ot1, w->prim, 0x20, 0);
                }
            } else {
#ifdef VERSION_MHG
                if (w->kind == 2 || w->kind == 0x24 || w->kind == 7 || w->kind == 0x32) {
#else
                if (w->kind == 2 || w->kind == 7) {
#endif
                    add_prim(ot0, w->prim, 0x40, 1);
                } else {
                    add_prim(ot0, w->prim, 0x40, 0);
                }
            }
        }
    }
    World_calc(w);
    return 0;
}
#endif
