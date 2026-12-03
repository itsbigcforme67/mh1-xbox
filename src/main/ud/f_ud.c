/* f_ud - SLPM_654.95 0x00271FB0-0x00274E10 (linked; c_rawfuncs.txt functions keep the original bytes): copy of the saved hunter data to and from the
 * memory-card slot block (option_w + 0x10, 0x480 bytes per slot), the pouch copy between User_data and a player work
 * (PLW +0x828), the hunter point to rank conversion (h_rank_tbl: ascending point limits ending in 9999999 = 0x98967F),
 * Set_userdata/Set_equip_data (fill a player work's name, pouch, equipment from the saved data) and Gold_add. */
#include "g_alias.h"
#include "types.h"
#include "pl.h"
#include "ud.h"
extern u8 option_w[];
extern u32 h_rank_tbl[];
extern u8 Battle_type[];
extern PLW player_work[];

void Set_equip_idx();
void Set_equip_data();
u8 Get_weapon_id();
#define PLB(p, o) (*(u8 *)((u8 *)(p) + MH2_OFS(p, o)))
#define PLH(p, o) (*(s16 *)((u8 *)(p) + MH2_OFS(p, o)))
#define PLW32(p, o) (*(s32 *)((u8 *)(p) + MH2_OFS(p, o)))
#define UDB(p, o) (*(u8 *)((u8 *)(p) + MH2_OFS(p, o)))
#define UDH(p, o) (*(s16 *)((u8 *)(p) + MH2_OFS(p, o)))
/* the fields Set_equip_data touches, as overlays on the player work and the saved data */
typedef struct { s16 a, b, c; } EQS3;
typedef struct EQPL {
    u8 pad00[2];
    u8 kind;            /* 0x002 */
    u8 pad03[0xE];
    u8 x11;             /* 0x011 */
    u8 pad12[0x34C - 0x12];
    u8 wkind;           /* 0x34C */
    u8 pad34D;
    u8 x34E;            /* 0x34E */
    u8 pad34F[3];
    u8 x352;            /* 0x352 */
    u8 x353;            /* 0x353 */
    u8 x354;            /* 0x354 */
    u8 x355;            /* 0x355 */
    u8 x356;            /* 0x356 */
    u8 x357;            /* 0x357 */
    u8 pad358[6];
    s16 wid;            /* 0x35E */
    s16 wopt;           /* 0x360 */
    s16 wx362;          /* 0x362 */
    u8 pad364[0x5FC - 0x364];
    s32 x5FC;           /* 0x5FC */
    u8 pad600[0x8D3 - 0x600];
    u8 x8D3;            /* 0x8D3 */
} EQPL;
typedef struct EQUD {
    u8 pad00;
    u8 x01;
    u8 x02;
    u8 x03;
    s32 x04;
#ifdef VERSION_MHG
    u8 pad08[0xC74 - 8];   /* G: the equipment block sits 0x8A8 later (see UDW in ud.h) */
#else
    u8 pad08[0x3CC - 8];
#endif
    s16 wx3CC;
    s16 wx3CE;
    s16 wx3D0;
    u8 a3D2;
    u8 a3D3;
    u8 a3D4;
    u8 a3D5;
    u8 a3D6;
    u8 a3D7;
} EQUD;
typedef struct UDN { u8 pad[8]; s8 name[0x12]; } UDN;
/* ud_nm - f_ud (SLPM_654.95 0x001723F0-0x00174E10, main.bin): user-data helpers (item pouch, stock, event
 * flags, hunter points, equipment values) as near-match C, not built; matching runs are built from it.
 * Field meanings are guesses. */
#include "game.h"
#include "version.h"
extern u8 Item_data[327][ITEM_ROW];
typedef struct { s16 v; u8 _p[0x12]; } GE;
typedef struct { s16 v; u8 _p[0x16]; } KE;
extern u8 Ken_data[][0x18];
extern u8 Gun_data[][0x14];
extern u8 Armor_Head_Data[][0x14];
extern u8 Armor_Body_Data[][0x14];
extern u8 Armor_Waist_Data[][0x14];
extern u8 Armor_Arm_Data[][0x14];
extern u8 Armor_Leg_Data[][0x14];
extern u8 *Gun_Grow_Up_DATA[];
extern s16 Silencer_Grow_Up_Tbl[];
extern s16 LBarrel_Grow_Up_Tbl[];
extern u8 room_member_mini_data[][0x40];
extern char room_member_handle[][0x11];
extern s8 room_member_id[][8];
extern s8 my_user_id[];
extern u8 ex_equip_tbl[];
extern u8 bou_sei_tbl[];
extern u8 buki_sei_tbl[];
extern char lit_1515_003735D0[];

void *memcpy(void *, const void *, int);
char *strcpy(char *, const char *);
int Online_ck();
s8 Get_pl_id(s8 *);
u8 set01_set2(char *);
u8 Get_hunter_rank();
int Quest_clear_bit_ck();
f32 flAbs(f32);
static void stop_level(void *, int);
int Share_item_stack(void *, s16, s16);
int Ud_item_erase(s16);
s16 Ud_item_num_ck(u16);
extern u32 D_0035178C[];
int Now_equip_ck(UDW *u, int idx);
#ifdef MHG_PS2
s16 sub_main_func_004C9250(UDW *u);     /* G: the size of the equipment box (sub_main 0x4C9250) */
#define WH_RET u16
#define WH_FULL 0xFFFF
#else
#define WH_RET u8
#define WH_FULL 0xFF
#endif

#if !defined(G_PART) || G_PART == 21
#ifdef MHG_PS2
extern u16 D_002EF374;  /* G: small-data copy of User_data+0xD0A (gp-14332) */
#endif
void Load_userdata(int slot) {
    memcpy(User_data, option_w + (slot & 0xFF) * UD_SLOT + 0x10, UD_SLOT);
#ifdef MHG_PS2
    D_002EF374 = *(u16 *)(User_data + 0xD0A);
#endif
}
#endif

#if !defined(G_PART) || G_PART == 1
void Save_userdata(int slot) {
    memcpy(option_w + (slot & 0xFF) * UD_SLOT + 0x10, User_data, UD_SLOT);
}
#endif

#if !defined(G_PART) || G_PART == 12
void Set_equip_data(EQPL *pl, EQUD *u) {
    Set_equip_idx(u);
    pl->x11 = u->x01;
    pl->x353 = u->x02 + 1;
    pl->x34E = u->x03;
    pl->x5FC = u->x04;
    pl->x8D3 = u->a3D7;
    pl->wkind = Get_weapon_id(&u->wx3CC);
    *(EQS3 *)&pl->wid = *(EQS3 *)&u->wx3CC;
    pl->kind = Battle_type[pl->wkind];
    pl->x352 = u->a3D2;
    pl->x354 = u->a3D3;
    pl->x355 = u->a3D4;
    pl->x356 = u->a3D5;
    pl->x357 = u->a3D6;
}
#endif

/* original bytes: build/raw/Set_userdata.inc (config/c_rawfuncs.txt) */
#ifdef __MWERKS__
#if !defined(G_PART)
asm void Set_userdata(PLW *pl)
{
#include "Set_userdata.inc"
}
#endif
#endif


#if !defined(G_PART) || G_PART == 13
void ItemCopy_Pl2Ud(PLW *pl) {
    memcpy((u8 *)User_data[0].item, (u8 *)pl + MH2V(0x828, 0x77C), 0x50);
}
#endif

#if !defined(G_PART) || G_PART == 14
void ItemCopy_Ud2Pl(PLW *pl) {
    memcpy((u8 *)pl + MH2V(0x828, 0x77C), (u8 *)User_data[0].item, 0x50);
}
#endif

#if !defined(G_PART) || G_PART == 15
void Gold_add(int n) {
    User_data[0].gold = User_data[0].gold + n;
    if (User_data[0].gold > 9999999) {
        User_data[0].gold = 9999999;
    }
    if (User_data[0].gold < 0) {
        User_data[0].gold = 0;
    }
}
#endif

#if !defined(G_PART) || G_PART == 22
u8 Get_hunter_rank(UDW *u) {
#ifdef VERSION_MHG
    /* G (sub_main 0x4C50E0): no rank before the hunter rank flag (+0xC23) */
    u32 *p;
    u8 r;

    if (*((u8 *)u + 0xC23) == 0) {
        return 0;
    }
    for (p = h_rank_tbl, r = 0; *p != 0x98967F; p++, r++) {
        if (u->point < *p) {
            return r;
        }
    }
    return r;
#else
    u32 *p = h_rank_tbl;
    u8 r = 0;
    u32 t = *p;

    if (t != 0x98967F) {
        do {
            if (u->point < t) {
                return r;
            }
            p++;
            r++;
            t = *p;
        } while (t != 0x98967F);
    }
    return r;
#endif
}
#endif

#if !defined(G_PART) || G_PART == 23
void Get_hunter_status(UDW *u, u8 *rank, u32 *cur, u32 *next) {
    u32 *p;
    u32 t;

#ifdef VERSION_MHG
    if (*((u8 *)u + 0xC23) == 0) {    /* G: no rank yet: rank 1, no next limit */
        *rank = 1;
        *cur = u->point;
        *next = 0;
        return;
    }
#endif
    *rank = 1;
    *cur = u->point;
    t = h_rank_tbl[1];
    p = &h_rank_tbl[1];
    if (t != 0x98967F) {
        do {
            if (u->point < t) {
                break;
            }
            p++;
            (*rank)++;
            t = *p;
        } while (t != 0x98967F);
    }
    *next = t;
}
#endif

#if !defined(G_PART) || G_PART == 2
#ifdef VERSION_MH2
int func_003B6590(u16);

static void stop_level(void *p, int n) {
    *(u32 *)((u8 *)p + 0x5C) = func_003B6590(n) - 1;
}
#else
static void stop_level(void *p, int n) {
    *(u32 *)((u8 *)p + 0x1C) = D_0035178C[n] - 1;
}
#endif
#endif

#if !defined(G_PART)
static int Hunter_point_add_sub(UDW *p, int add) {
    u8 rank = p->rank;
    u16 ret = 0;

    if (add < 0) {
        u32 cur = p->point;
        if (cur < (u32)flAbs((f32)add)) {
            p->point = 0;
            ret = 1;
            goto clamp;
        }
    }
    p->point += add;
clamp:
    if (p->point > 9999999) {
        p->point = 9999999;
    }
    if (p->point < D_0035178C[rank]) {
        p->point = D_0035178C[rank];
        p->rank = Get_hunter_rank(User_data);
        return 1;
    }
    if (rank >= 20) {
        return 2;
    }
    while (1) {
        u32 pt = p->point;
        if (pt < *(u32 *)((u8 *)h_rank_tbl + rank * 4)) {
            p->rank = Get_hunter_rank(User_data);
            return (u8)ret;
        }
        switch (rank + 1) {
        case 5:
            if (Quest_clear_bit_ck(0x27) == 1) { rank++; } else { stop_level(p, 5); ret = 3; }
            break;
        case 9:
            if (Quest_clear_bit_ck(9, pt) == 1) { rank++; } else { stop_level(p, 9); ret = 4; }
            break;
        case 13:
            if (Quest_clear_bit_ck(0x65) == 1) { rank++; } else { stop_level(p, 0xD); ret = 5; }
            break;
        case 17:
            if (Quest_clear_bit_ck(0x4F) == 1) { rank++; } else { stop_level(p, 0x11); ret = 6; }
            break;
        case 19:
            if (Quest_clear_bit_ck(0x61) == 1) { rank++; } else { stop_level(p, 0x13); ret = 7; }
            break;
        case 20:
            if (Quest_clear_bit_ck(0x6B) == 1) { rank++; } else { stop_level(p, 0x14); ret = 8; }
            break;
        default:
            rank++;
            break;
        }
        if ((u8)ret) {
            p->rank = Get_hunter_rank(User_data);
            return (u8)ret;
        }
    }
}
#endif

#if !defined(G_PART) || G_PART == 3
void Hunter_point_add(int n) {
    Hunter_point_add_sub(User_data, n);
}
#endif

/* original bytes: build/raw/Ud_item_stack.inc (config/c_rawfuncs.txt) */
#ifdef __MWERKS__
#if !defined(G_PART)
asm int Ud_item_stack(s16 id, s16 num)
{
#include "Ud_item_stack.inc"
}
#endif
#endif


#if !defined(G_PART) || G_PART == 4
s16 Ud_item_num_ck(u16 id) {
    s16 i;
    UDW *u = User_data;
    for (i = 0; i < 20; i++) {
        if (u->item[i].id == id) {
            return u->item[i].num;
        }
    }
    return 0;
}
#endif

#if !defined(G_PART) || G_PART == 16
int Ud_item_num_ck2(u16 id)
{
  s16 i;
  int r;
  UDW *u = User_data;
  for (i = 0; i < 20; i++)
  {
    if (u->item[i].id == id)
    {
      u8 m = Item_data[id][3];
      if (m == 0xFF)
      {
        if ((m && m) && m)
        {
        }
        return 0xFF;
      }
      else
      {
        return (s16) (m - u->item[i].num);
      }
    }
  }

  return Item_data[id][3];
}
#endif

#if !defined(G_PART) || G_PART == 17
int Ud_item_num_ck3(u16 id) {
    s16 i;
    int new_var;
    s16 n = 0;
    UDW *u = User_data;
    for (i = 0; i < 20; i++) {
        u16 v = u->item[i].id;
        new_var = v == id;
        if (new_var) {
            u8 m = Item_data[id][3];
            if (m == 0xFF) {
                /* permuter-found filler: changes only the branch/delay-slot layout */
                if (((!v) && (!v)) && (!v)) {
                }
                return 0xFF;
            } else {
                return (s16)(m - u->item[i].num);
            }
        }
        if (v == 0) {
            n++;
        }
    }
    return n == 0 ? -1 : Item_data[id][3];
}
#endif

#if !defined(G_PART) || G_PART == 5
int Ud_item_search_space(void) {
    s16 i;
    for (i = 0; i < 20; i++) {
        if (User_data->item[i].id == 0) {
            return 1;
        }
    }
    return 0;
}
#endif

#if !defined(G_PART) || G_PART == 5
int Ud_item_erase(s16 i) {
    UDW *u = User_data;
    if (i >= 20) {
        return 2;
    }
    u->item[i].num = 0;
    if (u->item[i].id == 0) {
        return 0;
    }
    u->item[i].id = 0;
    return 1;
}
#endif

#if !defined(G_PART) || G_PART == 27
s16 Ud_stock_item_num_ck(u16 id) {
#ifdef MHG_PS2
    s16 i;
    UDW *u;
    s16 cnt;

    /* G: the box size comes from sub_main_func_004C9250; an item with Item_data[3] == 0xFF counts as 999 */
    u = User_data;
    cnt = sub_main_func_004C9250(u);
    for (i = 0; i < cnt; i++) {
        if (u->stock[i].id == id) {
            if (Item_data[id][3] == 0xFF) {
                return 999;
            }
            return u->stock[i].num;
        }
    }
    return 0;
#else
    s16 i;
    UDW *u = User_data;
    for (i = 0; i < 100; i++) {
        if (u->stock[i].id == id) {
            return u->stock[i].num;
        }
    }
    return 0;
#endif
}
#endif

#if !defined(G_PART) || G_PART == 26
s16 Ud_stock_item_num_ck3(u16 id) {
#ifdef MHG_PS2
    s16 i;
    UDW *u;
    s16 n;
    s16 cnt;

    /* G: the box size comes from sub_main_func_004C9250; an item with Item_data[3] == 0xFF counts as 999 */
    u = User_data;
    cnt = sub_main_func_004C9250(u);
    n = 0;
    for (i = 0; i < cnt; i++) {
        if (u->stock[i].id == id) {
            if (Item_data[id][3] == 0xFF) {
                return 999;
            }
            n += u->stock[i].num;
        }
    }
#else
    s16 i;
    UDW *u = User_data;
    s16 n = 0;
    for (i = 0; i < 100; i++) {
        if (u->stock[i].id == id) {
            n += u->stock[i].num;
        }
    }
#endif
    return n;
}
#endif

/* original bytes: build/raw/Ud_u_item_stack.inc (config/c_rawfuncs.txt) */
#ifdef __MWERKS__
#if !defined(G_PART)
asm s16 Ud_u_item_stack(u16 id, u16 num)
{
#include "Ud_u_item_stack.inc"
}
#endif
#endif


#if !defined(G_PART) || G_PART == 6
void Event_flag_set(int n) {
    User_data->evflag[n / 16] |= (u16)(1 << (n & 0xF));
}
#endif

#if !defined(G_PART) || G_PART == 6
void Event_flag_clear(int n) {
    User_data->evflag[n / 16] &= (u16)~(1 << (n & 0xF));
}
#endif

#if !defined(G_PART) || G_PART == 6
int Event_flag_ck(int n) {
    return (User_data->evflag[n / 16] & (1 << (n & 0xF))) != 0;
}
#endif

#if !defined(G_PART) || G_PART == 6
void Omake_flag_set(int n) {
#ifdef VERSION_MHG
    *(u32 *)(option_w + 0x2C4C) |= 1 << n;      /* G: a 32-bit flag word (option_w grew to 0x2C50+) */
#else
    *(s16 *)(option_w + 0xFCC) |= (s16)(1 << n);
#endif
}
#endif

#if !defined(G_PART) || G_PART == 6
int Omake_flag_ck(int n) {
#ifdef VERSION_MHG
    return (*(u32 *)(option_w + 0x2C4C) & (1 << n)) != 0;
#else
    return (*(s16 *)(option_w + 0xFCC) & (1 << n)) != 0;
#endif
}
#endif

#if !defined(G_PART) || G_PART == 18
void Set_mini_data_to_pl(s8 *key, u8 *pl) {
    u8 *m;
    s8 id;
    s16 w, v, x;

    id = Get_pl_id(key);
    m = room_member_mini_data[id];
#ifdef VERSION_MHG
    /* G's mini data: equipment halfwords at 0xA, six bytes of values at 3, the rest after 0x14 */
    *(s32 *)(pl + 0x5FC) = *(s32 *)(m + 0x14);
    pl[0x11] = m[0x19];
    pl[0x34E] = m[0x18];
    w = *(s16 *)(m + 0xA);
    v = *(s16 *)(m + 0xC);
    x = *(s16 *)(m + 0xE);
    *(s16 *)(pl + 0x35E) = w;
    *(s16 *)(pl + 0x360) = v;
    *(s16 *)(pl + 0x362) = x;
    pl[0x8D3] = m[0x1A];
    *(s8 *)(pl + 0x34C) = Get_weapon_id(m + 0xA, w);
    memcpy(pl + 0x352, m + 3, 6);
#else
    *(s32 *)(pl + 0x5FC) = *(s32 *)(m + 4);
    pl[0x11] = m[3];
    pl[0x34E] = m[0x14];
    w = *(s16 *)(m + 8);
    v = *(s16 *)(m + 0xA);
    x = *(s16 *)(m + 0xC);
    *(s16 *)(pl + 0x35E) = w;
    *(s16 *)(pl + 0x360) = v;
    *(s16 *)(pl + 0x362) = x;
    pl[0x8D3] = m[0x16];
    *(s8 *)(pl + 0x34C) = Get_weapon_id(m + 8, w);
    memcpy(pl + 0x352, m + 0xE, 6);
#endif
    strcpy((char *)pl + 0x8D4, room_member_handle[id]);
}
#endif

#if !defined(G_PART) || G_PART == 19
s8 Get_pl_id(s8 *key) {
    s8 i;
    s8 j;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 6; j++) {
            if (room_member_id[i][j] != key[j]) {
                break;
            }
        }
        if (j == 6) {
            return i;
        }
    }
    return 0;
}
#endif

#if !defined(G_PART) || G_PART == 20
void Copy_user_id(u8 no)
{
  u8 *d = (((u8 *) (&game_w)) + GV(0x1E8, 0x1F6)) - (-(no * 8)); /* - -x: probably kept for matching */
  d[0] = my_user_id[0];
  d[1] = my_user_id[1];
  d[2] = my_user_id[2];
  d[3] = my_user_id[3];
  d[4] = my_user_id[4];
  d[5] = my_user_id[5];
  d[6] = my_user_id[6];
  d[7] = my_user_id[7];
}
#endif

#if !defined(G_PART)
s16 Get_atk_value(u8 *p, u8 kind) {
    s16 r = 0;
    switch (kind) {
    case 0: if (p[0x35F] == 6) { r = Ken_data[*(u16 *)(p + 0x360)][0xB]; } break;
    case 1: if (p[0x35F] == 6) { r = Ken_data[*(u16 *)(p + 0x360)][0xC]; } break;
    case 2: if (p[0x35F] == 6) { r = Ken_data[*(u16 *)(p + 0x360)][0xD]; } break;
    case 3: if (p[0x35F] == 6) { r = Ken_data[*(u16 *)(p + 0x360)][0xE]; } break;
    case 4: if (p[0x35F] == 6) { r = Ken_data[*(u16 *)(p + 0x360)][0xF]; } break;
    case 5: if (p[0x35F] == 6) { r = Ken_data[*(u16 *)(p + 0x360)][0x10]; } break;
    case 6: if (p[0x35F] == 6) { r = Ken_data[*(u16 *)(p + 0x360)][0x11]; } break;
    }
    return r;
}
#endif

#if !defined(G_PART)
s16 Get_equip_value(u8 kind) {
    UDW *u = User_data;
    s16 r = 0;
    switch (kind) {
    case 0:
        if (u->wkind == 7) {
            u16 o = u->wopt;
            r += ((GE *)&Gun_data[0][8])[u->wid].v;
            r += *(s16 *)(Gun_Grow_Up_DATA[Gun_data[u->wid][2]] + (o & 0xF) * 0x18);
            if (o & 0x10) { r += Silencer_Grow_Up_Tbl[0]; }
            if (o & 0x20) { r += LBarrel_Grow_Up_Tbl[0]; }
        } else {
            r = ((KE *)&Ken_data[0][8])[u->wid].v;
        }
        break;
    case 1:
        r += *(&Armor_Head_Data[0][8] + UD_ARMOR(u, 1) * MH2V(0x14, 0x28));
        r += *(&Armor_Body_Data[0][8] + UD_ARMOR(u, 2) * MH2V(0x14, 0x28));
        r += *(&Armor_Arm_Data[0][8] + UD_ARMOR(u, 3) * MH2V(0x14, 0x28));
        r += *(&Armor_Waist_Data[0][8] + UD_ARMOR(u, 4) * MH2V(0x14, 0x28));
        r += *(&Armor_Leg_Data[0][8] + UD_ARMOR(u, 0) * MH2V(0x14, 0x28));
        if (u->wkind == 7) {
            r += *(&Gun_data[0][0xA] + u->wid * 0x14);
        } else {
            r += *(&Ken_data[0][0xA] + u->wid * 0x18);
        }
        break;
    case 2:
        r += (s8)*(&Armor_Head_Data[0][9] + UD_ARMOR(u, 1) * MH2V(0x14, 0x28));
        r += (s8)*(&Armor_Body_Data[0][9] + UD_ARMOR(u, 2) * MH2V(0x14, 0x28));
        r += (s8)*(&Armor_Arm_Data[0][9] + UD_ARMOR(u, 3) * MH2V(0x14, 0x28));
        r += (s8)*(&Armor_Waist_Data[0][9] + UD_ARMOR(u, 4) * MH2V(0x14, 0x28));
        r += (s8)*(&Armor_Leg_Data[0][9] + UD_ARMOR(u, 0) * MH2V(0x14, 0x28));
        break;
    case 3:
        r += (s8)*(&Armor_Head_Data[0][0xA] + UD_ARMOR(u, 1) * MH2V(0x14, 0x28));
        r += (s8)*(&Armor_Body_Data[0][0xA] + UD_ARMOR(u, 2) * MH2V(0x14, 0x28));
        r += (s8)*(&Armor_Arm_Data[0][0xA] + UD_ARMOR(u, 3) * MH2V(0x14, 0x28));
        r += (s8)*(&Armor_Waist_Data[0][0xA] + UD_ARMOR(u, 4) * MH2V(0x14, 0x28));
        r += (s8)*(&Armor_Leg_Data[0][0xA] + UD_ARMOR(u, 0) * MH2V(0x14, 0x28));
        break;
    case 4:
        r += (s8)*(&Armor_Head_Data[0][0xB] + UD_ARMOR(u, 1) * MH2V(0x14, 0x28));
        r += (s8)*(&Armor_Body_Data[0][0xB] + UD_ARMOR(u, 2) * MH2V(0x14, 0x28));
        r += (s8)*(&Armor_Arm_Data[0][0xB] + UD_ARMOR(u, 3) * MH2V(0x14, 0x28));
        r += (s8)*(&Armor_Waist_Data[0][0xB] + UD_ARMOR(u, 4) * MH2V(0x14, 0x28));
        r += (s8)*(&Armor_Leg_Data[0][0xB] + UD_ARMOR(u, 0) * MH2V(0x14, 0x28));
        break;
    case 5:
        r += (s8)*(&Armor_Head_Data[0][0xC] + UD_ARMOR(u, 1) * MH2V(0x14, 0x28));
        r += (s8)*(&Armor_Body_Data[0][0xC] + UD_ARMOR(u, 2) * MH2V(0x14, 0x28));
        r += (s8)*(&Armor_Arm_Data[0][0xC] + UD_ARMOR(u, 3) * MH2V(0x14, 0x28));
        r += (s8)*(&Armor_Waist_Data[0][0xC] + UD_ARMOR(u, 4) * MH2V(0x14, 0x28));
        r += (s8)*(&Armor_Leg_Data[0][0xC] + UD_ARMOR(u, 0) * MH2V(0x14, 0x28));
        break;
    case 6: if (u->wkind == 6) { r = *(&Ken_data[0][0xB] + u->wid * 0x18); } break;
    case 7: if (u->wkind == 6) { r = *(&Ken_data[0][0xC] + u->wid * 0x18); } break;
    case 8: if (u->wkind == 6) { r = *(&Ken_data[0][0xD] + u->wid * 0x18); } break;
    case 9: if (u->wkind == 6) { r = *(&Ken_data[0][0xE] + u->wid * 0x18); } break;
    case 10: if (u->wkind == 6) { r = *(&Ken_data[0][0xF] + u->wid * 0x18); } break;
    case 11: if (u->wkind == 6) { r = *(&Ken_data[0][0x10] + u->wid * 0x18); } break;
    case 12: if (u->wkind == 6) { r = *(&Ken_data[0][0x11] + u->wid * 0x18); } break;
    }
    return r;
}
#endif

/* original bytes: build/raw/Get_bowgun_atk.inc (config/c_rawfuncs.txt) */
#ifdef __MWERKS__
#if !defined(G_PART)
asm s16 Get_bowgun_atk(u8 *w)
{
#include "Get_bowgun_atk.inc"
}
#endif
#endif


#if !defined(G_PART)
void Quest_clear_bit_set(int n) {
    User_data->qclear[n / 32] |= 1LL << (n % 32);
}
#endif

#if !defined(G_PART)
int Quest_clear_bit_ck(int n) {
    return (User_data->qclear[n / 32] & (1LL << (n % 32))) != 0;
}
#endif

/* G (sub_main 0x4C75D0, 0x4C7650): the box size comes from sub_main_func_004C9250, and a full box gives 0xFFFF */
#if !defined(G_PART) || G_PART == 24
WH_RET Warehouse_search_space(void) {
    UDW *u = User_data;
    s16 i;
#ifdef MHG_PS2
    s16 n;
    n = sub_main_func_004C9250(u);
    for (i = 0; i < n; i++) {
#else
    for (i = 0; i < 64; i++) {
#endif
        if (u->ware[i].use == 0) {
            return i;
        }
    }
    return WH_FULL;
}
#endif

#if !defined(G_PART) || G_PART == 25
WH_RET Warehouse_equip_stack(UDW *u, s8 kind, s16 id, s16 opt) {
    s16 i;
#ifdef MHG_PS2
    s16 n;
    n = sub_main_func_004C9250(u);
    for (i = 0; i < n; i++) {
#else
    for (i = 0; i < 64; i++) {
#endif
        if (u->ware[i].use == 0) {
            u->ware[i].use = 1;
            u->ware[i].kind = kind;
            u->ware[i].id = id;
            u->ware[i].opt = opt;
            return i;
        }
    }
    return WH_FULL;
}
#endif

#if !defined(G_PART) || G_PART == 7
#ifdef VERSION_MH2
typedef struct MH2WARE {     /* one stored equipment, 12 bytes at UDW+0xBC (MH1: 6 bytes at +0x44) */
    u8 use;
    u8 kind;
    u16 id;
    u16 opt[4];
} MH2WARE;
typedef struct MH2UDW {
    u8 _pad[0xBC];
    MH2WARE ware[1];
} MH2UDW;

int Warehouse_equip_erase(UDW *u, u16 idx) {
    if (Now_equip_ck(u, idx) == 0) {
        MH2UDW *m = (MH2UDW *)u;
        m->ware[idx].use = 0;
        m->ware[idx].kind = 0;
        m->ware[idx].id = 0;
        m->ware[idx].opt[0] = 0;
        m->ware[idx].opt[1] = 0;
        m->ware[idx].opt[2] = 0;
        m->ware[idx].opt[3] = 0;
        return 1;
    }
    return 0;
}
#else
int Warehouse_equip_erase(UDW *u, u16 idx) {
    if (Now_equip_ck(u, idx) == 0) {
        u->ware[idx].use = 0;
        u->ware[idx].kind = 0;
        u->ware[idx].id = 0;
        u->ware[idx].opt = 0;
        return 1;
    }
    return 0;
}
#endif
#endif

#if !defined(G_PART) || G_PART == 28
static void Equip_idx_renew(UDW *u) {
    u8 m = 0;
    if (u->x01 == 0) { m |= 1; } else { m |= 2; }
    if (u->wkind == 7) { m |= 8; } else { m |= 4; }
    if (m != (m & *(&Armor_Head_Data[0][2] + UD_ARMOR(u, 1) * MH2V(GV(0x14, 0x20), 0x28)))) { u->widx[2] = UD_NONE; }
    if (m != (m & *(&Armor_Body_Data[0][2] + UD_ARMOR(u, 2) * MH2V(GV(0x14, 0x20), 0x28)))) { u->widx[3] = UD_NONE; }
    if (m != (m & *(&Armor_Waist_Data[0][2] + UD_ARMOR(u, 4) * MH2V(GV(0x14, 0x20), 0x28)))) { u->widx[5] = UD_NONE; }
    if (m != (m & *(&Armor_Arm_Data[0][2] + UD_ARMOR(u, 3) * MH2V(GV(0x14, 0x20), 0x28)))) { u->widx[4] = UD_NONE; }
    if (m != (m & *(&Armor_Leg_Data[0][2] + UD_ARMOR(u, 0) * MH2V(GV(0x14, 0x20), 0x28)))) { u->widx[1] = UD_NONE; }
}
#endif

#if !defined(G_PART) || G_PART == 8
int Warehouse_equip(UDW *u, UD_IDX idx) {
    if (u->ware[idx].use == 0) {
        return 0;
    }
    switch (u->ware[idx].kind) {
    case 0: u->widx[1] = idx; break;
    case 2: u->widx[2] = idx; break;
    case 3: u->widx[3] = idx; break;
    case 4: u->widx[4] = idx; break;
    case 5: u->widx[5] = idx; break;
    case 6:
    case 7:
        if (idx == UD_NONE) {
            return 0;
        }
        u->widx[0] = idx;
        break;
    default:
        return 0;
    }
    return 1;
}
#endif

#if !defined(G_PART) || G_PART == 8
int Warehouse_equip_out(UDW *u, u32 kind) {
    switch (kind) {
    case 0: u->widx[1] = UD_NONE; break;
    case 2: u->widx[2] = UD_NONE; break;
    case 3: u->widx[3] = UD_NONE; break;
    case 4: u->widx[4] = UD_NONE; break;
    case 5: u->widx[5] = UD_NONE; break;
    case 6:
    case 7:
        return 0;
    default:
        return 0;
    }
    return 1;
}
#endif

#if !defined(G_PART) || G_PART == 8
static int equip_idx_ck(UDW *u, UD_IDX idx, u8 k1, u8 k2) {
    if (idx == UD_NONE) {
        return 0;
    }
    if (u->ware[idx].use != 0) {
        if (u->ware[idx].kind == k1 || u->ware[idx].kind == k2) {
            goto one;
        }
    }
    return 0;
one:
    return 1;
}
#endif

#if !defined(G_PART)
void Set_equip_idx(UDW *u) {
    if (equip_idx_ck(u, u->widx[0], 6, 7) == 1) {
        u->wkind = u->ware[u->widx[0]].kind;
        u->wid = u->ware[u->widx[0]].id;
        u->wopt = u->ware[u->widx[0]].opt;
    } else {
        u->wkind = 6;
        u->wid = 0x9B;
    }
    Equip_idx_renew(u);
    if (equip_idx_ck(u, u->widx[1], 0, 0) == 1) {
        UD_ARMOR(u, 0) = u->ware[u->widx[1]].id;
    } else {
        UD_ARMOR(u, 0) = 0;
    }
    if (equip_idx_ck(u, u->widx[2], 2, 2) == 1) {
        UD_ARMOR(u, 1) = u->ware[u->widx[2]].id;
    } else {
        UD_ARMOR(u, 1) = 0;
    }
    if (equip_idx_ck(u, u->widx[3], 3, 3) == 1) {
        UD_ARMOR(u, 2) = u->ware[u->widx[3]].id;
    } else {
        UD_ARMOR(u, 2) = 0;
    }
    if (equip_idx_ck(u, u->widx[4], 4, 4) == 1) {
        UD_ARMOR(u, 3) = u->ware[u->widx[4]].id;
    } else {
        UD_ARMOR(u, 3) = 0;
    }
    if (equip_idx_ck(u, u->widx[5], 5, 5) == 1) {
        UD_ARMOR(u, 4) = u->ware[u->widx[5]].id;
    } else {
        UD_ARMOR(u, 4) = 0;
    }
}
#endif

#if !defined(G_PART) || G_PART == 9
int Now_equip_ck(UDW *u, int idx)
{
  if (u->widx[0] == idx)
  {
    return 1;
  }
  if (u->widx[1] == idx)
  {
    return 1;
  }
  if (u->widx[2] == idx)
  {
    return 1;
  }
  if (u->widx[3] == idx)
  {
    return 1;
  }
  if (u->widx[4] == idx)
  {
    if (idx)
    {
      return 1;
    }
    else
    {
      return 1;
    }
  }
  return u->widx[5] == idx;
}
#endif

#if !defined(G_PART) || G_PART == 9
int Warehouse_space_ck(UDW *u, int idx) {
    return u->ware[idx].use == 0;
}
#endif

#if !defined(G_PART) || G_PART == 9
int Seisan_ok_ck(u16 kind, s16 idx, int mode) {
    u8 *ent;
    s16 j;
    u8 any;
    s16 have;
    s16 t;
    u8 ok;
    u8 cnt;
    u8 *e;

    switch (kind) {
    case 0:
        ent = bou_sei_tbl + idx * 0x18;
        break;
    default:
    case 1:
        ent = buki_sei_tbl + idx * 0x18;
        break;
    }
    any = 0;
    cnt = 0;
    ok = 0;
    for (j = 0, e = ent; j < 4; j++, e += 4) {
        s16 tmp;
        if (*(u16 *)(e + 4) == 0 || *(s16 *)(e + 6) == 0) {
            ok |= 1 << j;
            continue;
        }
        switch (mode) {
        case 0:
            have = Ud_item_num_ck(*(u16 *)(e + 4));
            tmp = Ud_stock_item_num_ck3(*(u16 *)(e + 4));
            break;
        case 1:
            have = Ud_item_num_ck(*(u16 *)(e + 4));
            tmp = 0;
            break;
        case 2:
            have = 0;
            tmp = Ud_stock_item_num_ck(*(u16 *)(e + 4));
            break;
        }
        t = have + tmp;
        if (ent[0x14 + j] != 0) {
            cnt++;
            if (t > 0) {
                any = 1;
            }
        }
        if (!(t < *(s16 *)(e + 6))) {
            ok |= 1 << j;
        }
    }
    if ((u8)cnt == 0 || (u8)any != 0) {
        if (ok == 0xF) {
            return 2;
        }
        if ((u8)any != 0) {
            return 1;
        }
    }
    if (ent[1] != 0) {
        return 1;
    }
    return 0;
}
#endif

#if !defined(G_PART)
static int gun_check(UDW *u, s16 i) {
    return u->ware[i].kind == 7;
}
#endif

/* original bytes: build/raw/Gun_level_up.inc (config/c_rawfuncs.txt) */
#ifdef __MWERKS__
#if !defined(G_PART) || G_PART == 10
asm void Gun_level_up(UDW *u, s16 i)
{
#include "Gun_level_up.inc"
}
#endif
#endif


#if !defined(G_PART)
int Get_Gun_level(UDW *u, s16 i) {
    if (gun_check(u, i) == 0) {
        return 0;
    }
    return u->ware[i].opt & 0xF;
}
#endif

/* original bytes: build/raw/Gun_option_ck.inc (config/c_rawfuncs.txt) */
#ifdef __MWERKS__
#if !defined(G_PART) || G_PART == 11
asm int Gun_option_ck(UDW *u, s16 i, int mask)
{
#include "Gun_option_ck.inc"
}
#endif
#endif


#if !defined(G_PART)
void Gun_barrel_set(UDW *u, s16 i, int off) {
    if (gun_check(u, i) != 0) {
        if (off == 0) {
            u->ware[i].opt |= 0x20;
            u->ware[i].opt &= 0xFFEF;
            return;
        }
        u->ware[i].opt &= 0xFFDF;
    }
}
#endif

#if !defined(G_PART)
void Gun_Silencer_set(UDW *u, s16 i, int off) {
    if (gun_check(u, i) != 0) {
        if (off == 0) {
            u->ware[i].opt |= 0x10;
            u->ware[i].opt &= 0xFFDF;
            return;
        }
        u->ware[i].opt &= 0xFFEF;
    }
}
#endif

#if !defined(G_PART)
void Gun_Scope_set(UDW *u, s16 i, int off) {
    if (gun_check(u, i) != 0) {
        if (off == 0) {
            u->ware[i].opt |= 0x40;
            return;
        }
        u->ware[i].opt &= 0xFFBF;
    }
}
#endif

#if !defined(G_PART)
int Equip_ok_ck(UDW *u, UD_WARE *w) {
    u8 m = 0;
    if (u->x01 == 0) { m |= 1; } else { m |= 2; }
    if (u->wkind == 7) { m |= 8; } else { m |= 4; }
    switch (w->kind) {
    case 2: if (m == (m & Armor_Head_Data[w->id][2])) { break; } return 0;
    case 3: if (m == (m & Armor_Body_Data[w->id][2])) { break; } return 0;
    case 5: if (m == (m & Armor_Waist_Data[w->id][2])) { break; } return 0;
    case 4: if (m == (m & Armor_Arm_Data[w->id][2])) { break; } return 0;
    case 0: if (m == (m & Armor_Leg_Data[w->id][2])) { break; } return 0;
    case 6:
    case 7:
    default: break;
    }
    return 1;
}
#endif

#if !defined(G_PART)
int Get_equip_bit(UDW *u, UD_WARE *w) {
    switch (w->kind) {
    case 2: return Armor_Head_Data[w->id][2];
    case 3: return Armor_Body_Data[w->id][2];
    case 5: return Armor_Waist_Data[w->id][2];
    case 4: return Armor_Arm_Data[w->id][2];
    case 0: return Armor_Leg_Data[w->id][2];
    case 6:
    case 7: return 0xF;
    default: return 0;
    }
}
#endif

#if !defined(G_PART)
void wyvern_kill_cnt_up(UDW *u, int n) {
    if (Online_ck() != 0) {
        if (n == 0) {
            u->wyv_kill[0]++;
            if (u->wyv_kill[0] > 100) {
                u->wyv_kill[0] = 100;
            }
        } else {
            u->wyv_kill[1]++;
            if (u->wyv_kill[1] > 100) {
                u->wyv_kill[1] = 100;
            }
        }
    }
}
#endif

#if !defined(G_PART)
void Gunner_wasure_ck(UDW *u) {
    s16 i;
    u8 *p;
    if (u->wkind == 7) {
        i = 0;
        p = (u8 *)u;
        for (; i < 20; i++, p += 4) {
            u16 id = *(u16 *)(p + 0x37C);
            if (id != 0 && *(s16 *)(p + 0x37E) > 0 && Item_data[id][1] == 2) {
                if (!(*(u32 *)(Gun_data[u->wid] + 0x10) & (1 << *(s16 *)(Item_data[id] + 8)))) {
                    continue;
                }
                return;
            }
        }
        set01_set2(lit_1515_003735D0);
    }
}
#endif

#if !defined(G_PART)
int Ex_quest_ck(UDW *u, u8 n) {
    s16 j;
    u16 *t;
    u16 id;
    u8 *w;

    if (n > 3) {
        return 0;
    }
    t = ((u16 **)ex_equip_tbl)[n];
    id = *t;
    while (id != 0xFF) {
        j = 0;
        w = (u8 *)u;
        for (; j < 64; j++, w += 6) {
            if (w[0x44] != 0 && w[0x45] == id && *(u16 *)(w + 0x46) == t[1]) {
                return 1;
            }
        }
        t += 2;
        id = *t;
    }
    return 0;
}
#endif

