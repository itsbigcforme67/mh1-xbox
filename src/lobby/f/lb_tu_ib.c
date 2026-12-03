/* lb_tu_ib - one translation unit 0x00609700-0x0060D6E0: Lb_ItemBox_init, Lb_ItemBox_open, Lb_ItemBox_mv, itembox_cursor_mv, itembox_stock, itembox_pickup, itembox_equipchange, itembox_sortup, yes_no_select, itembox_sellout, u_item_chk, u_equip_chk, item_kosuu_sel_chk, pick_kosuu_sel_chk, kosuu_select, sortup_idx_chk, ib_select_sub, equip_ok_chk, ItemboxWindow, ItemboxWindowX, ItemboxWindowCursor, ItemboxWindowCursorX, disp_itembox_cmd, Disp_lb_item_box, item_explanation, kosuu_disp_sub, selling_price_disp_sub, yes_no_disp_sub. Built by tools/lbtu.py from the per-run files; functions that are
   not C yet stay original bytes (asm stubs, build/raw/*.inc). */
#include "g_alias.h"
#include "lobby_f.h"
extern u8 * ib;
extern char item_box[];
extern s16 D_39DAD2[16];   /* item box cursor/status bytes: separate objects so that the stores do not alias ib */
extern s8 D_39DAD0[16];
extern s8 D_39DAD1[16];
typedef struct ITEMSLOT { u16 id; s16 num; } ITEMSLOT;
extern u8 *ib;
extern u8 User_data[];
extern ITEMSLOT D_3C7184[];
extern u8 D_3C7186[];
extern u8 D_3396D3[];
extern u8 D_3396D5[];
#ifdef MHG_PS2
extern u8 Item_data_g3[], Item_data_g5[];   /* G: Item_data (0x4FF1F0, 0x14-byte rows) + 3 / + 5 */
#endif
void se_req();
u8 *Get_equip_data_ptr();
/* item box slots: 4 bytes per slot at User_data + UDMO(0x37C) (u16 item id, s16 amount) */
typedef struct IBS4 { u16 w[2]; } IBS4;
/* pouch (User_data + UDMO(0x1C4)) and item box (User_data + UDMO(0x37C)) slots, 4 bytes each: u16 item id, s16 amount */
#define UPID(i) F(u16, User_data + (i) * 4, 0x1C4)
#define UPNUM(i) F(s16, User_data + (i) * 4, 0x1C6)
#define IBID2(i) F(u16, User_data + (i) * 4, 0x37C)
#define IBNUM2(i) F(s16, User_data + (i) * 4, 0x37E)
#define IBID(u, i) (((IBS4 *)(u))[i].w[0x37C / 2])
#define IBNUM(u, i) (((IBS4 *)(u))[i].w[0x37E / 2])
#define UPIDU(i) F(u16, (((int)(i) << 2) + (int)u), 0x1C4)
#define UPNUMU(i) F(s16, (((int)(i) << 2) + (int)u), 0x1C6)
#define IBID2U(i) F(u16, (((int)(i) << 2) + (int)u), 0x37C)
#define IBNUM2U(i) F(s16, (((int)(i) << 2) + (int)u), 0x37E)
#ifdef __MWERKS__
int Ud_u_item_stack(u16, u16);
#else
short Ud_u_item_stack(u16, u16);   /* the real return type (tools/check_kr_returns.py) */
#endif
void Menu_select_mv();
void itembox_cursor_mv();
void PageSelect();
void flps0008();
void ListSelect();
extern char lb_item_box_base[];
extern u32 item_col_tbl[];
extern char *item_str[];
extern char *category_name_str[2];
extern char lit_1923_00668480[];
extern char lit_1924[];
extern char lit_1925[];
extern char lit_1926[];
extern char lit_1927[];
extern char lit_1928[];
void DispFrameMessageA();
void flps0004();
void Get_equip_icon_uv();
int Now_equip_ck();
int Equip_icon_color_rare();
int equip_ok_chk();
#ifdef __MWERKS__
int Get_equip_rare();
#else
unsigned char Get_equip_rare();   /* the real return type (tools/check_kr_returns.py) */
#endif
char *Get_equip_name();
void Lb_put_gold();
void flfntLocate();
extern u8 D_3396DE[];
static int u_equip_chk();
int Get_equip_kaitori();
void Gold_add();
int Warehouse_equip_out();
int Warehouse_equip();
void Lb_equip_set();
void armor_set_myArmor();
static int u_item_chk();
static int pick_kosuu_sel_chk();
static int item_kosuu_sel_chk();
void kosuu_select();
void yes_no_select();
int Ud_u_item_stack2();
int Chk_lb_status();
void Disp_menu_help();
void PutButtonICON();
void ItemListWindow();
int ItemboxWindow();
void EquipmentCompareWindow();
void EquipmentDescriptionWindow();
int ItemboxWindowCursor();
extern char verify_button_0038A008[8];
extern char frame_itembox_item_equip[];
extern u16 System_timer;
f32 flSin(f32);
u8 *sortup_idx_chk();
int itembox_stock();
int itembox_pickup();
int itembox_equipchange();
int itembox_sortup();
int itembox_sellout();
extern char frame_itembox_cmd[];
extern u32 D_3C733C[];
extern char *yes_or_no[2];
#ifdef MHG_PS2
void lobby_func_00557520();
extern char *yes_or_no_g[];   /* G: outside the small data (0x2EC5D8) */
int func_0012BDD0();
#endif
extern char lit_2148[];
extern char lit_2149[];
extern char lit_2150[];
int sprintf(char *, const char *, ...);
int DispFrameList();
int Disp_help_mess();
int Put_shousai();
int font_print_sp();
void flfntSetSize();
void font_set_palette();
void font_print_uf();
void SetFilterMode();
void reload_tex();
void SetTextureStage();
void PutArrow();
typedef struct IBSPR { s16 x, y, w, h; s32 color; s32 z; s32 size; } IBSPR;
typedef struct SW4 { s16 a, b; } SW4;            /* pouch item (id, amount) */
typedef struct SW6 { s16 a, b, c; } SW6;         /* equipment slot */
typedef struct IBQUAD { s16 x, y, x2, y2; s32 color; } IBQUAD;   /* flps0004 filled rectangle */
typedef struct IBICON { s16 x, y, w, h; s32 color; s16 u0, v0, u1, v1; } IBICON;   /* flps0008 textured icon */
extern u8 *bsw;
extern u8 ParseCk_ret[4];
extern s8 ParseReq;
extern u8 *Bs_work_free_head;
void CpInetInterfaceProblemEnable();
void *_zlib_calloc();
int inflateInit2_();
int ItemboxWindowX(f32, int, int);
int ItemboxWindowCursorX(f32, int, int, int);

#if !defined(G_PART) || G_PART == 12
void Lb_ItemBox_init(void) {
    ib = (u8 *)&item_box;
    F(s32, ib, IBO(4)) = 0;
    F(s16, ib, IBO(2)) = 0;
#ifdef VERSION_MHG
    /* G (lobby 0x552470, item_box = 0x653330, called from main's Pit_init): +0xC holds the master hunter's work pointer */
    F(u8 *, ib, 0xC) = (u8 *)player_work + game_w.master * 0xA00;
#endif
}
#endif

#if !defined(G_PART)
s32 Lb_ItemBox_open(void) {
    F(s32, ib, IBO(4)) = 0;
    F(s16, ib, IBO(2)) = 0;
    F(s8, ib, IBO(0xB)) = F(u16, ib, IBO(8)) = 0;
    F(s8, ib, IBO(0x1F)) = 0;
    F(u8, ib, IBO(0x20)) = 0xFF;
    *(s8 *)0x39DAD1 = 5;
    *(s8 *)0x39DAD0 = 0;
    *(s16 *)0x39DAD2 = 0;
    se_req(7, 0x11, 0, 0xFF);
    return 1;
}
#endif


#if !defined(G_PART)
s32 Lb_ItemBox_mv(int arg0) {
    s32 s0;
    u8 *a;
    s0 = arg0 & 0xFFFF;
    F(s8, ib, IBO(0)) = 0;
    a = ib;
    switch (a[IBO(4)]) {
    case 0:
        D_39DAD0[0] = 0;
        if (!(s0 & 0x40)) {
            ListSelect(a + IBO(2), arg0, 5);
            if (s0 & 0x20) {
                arg0 = 0;
                F(s8, ib, IBO(3)) = 0;
                F(s16, ib, IBO(8)) = F(u8, ib, IBO(0xB)) = 0;
                F(s8, ib, IBO(0x1F)) = 0;
                F(s8, ib, IBO(0x1D)) = -1;
                F(u8, ib, IBO(0x1E)) = 0xFF;
                F(u8, ib, IBO(4)) = F(u8, ib, IBO(4)) + 1;
                F(s8, ib, IBO(5)) = 0;
                se_req(7, 0x13, 0, -1);
    case 1:
                *(u8 *)D_39DAD0 = 1;
                switch (F(u8, ib, IBO(2))) {
                case 0:
                    s0 = itembox_stock(arg0) & 0xFFFF;
                    break;
                case 1:
                    s0 = itembox_pickup(arg0) & 0xFFFF;
                    break;
                case 2:
                    s0 = itembox_equipchange(arg0) & 0xFFFF;
                    break;
                case 3:
                    s0 = itembox_sortup(arg0) & 0xFFFF;
                    break;
                case 4:
                    s0 = itembox_sellout(arg0) & 0xFFFF;
                    break;
                }
                if ((u16)s0 & 0x40) {
                    s0 = (u16)(s0 & 0xFFBF);
                    *(u8 *)D_39DAD0 = 0;
                    F(u8, ib, IBO(4)) = 0;
                    se_req(7, 0x14, 0);
                }
            }
        }
        break;
    }
    if ((u16)s0 & 0x40) {
        se_req(7, 0x14, 0);
        return 0;
    }
    F(s8, ib, IBO(0)) = 1;
    return 1;
}
#endif


/* original bytes: build/raw/itembox_cursor_mv.inc (config/c_rawfuncs.txt) */
#ifdef __MWERKS__   /* PS2 only; the PC build takes the near-match C */
#if !defined(G_PART)
asm void itembox_cursor_mv()
{
#include "itembox_cursor_mv.inc"
}
#endif
#endif

#if !defined(G_PART)
s32 itembox_stock(s32 pad) {
    u16 left;
    u8 *w;
    u8 *u;
    u = User_data;
    w = ib;
    switch (F(u8, w, IBO(5))) {
    case 0:
        D_39DAD2[0] = 0;
        if (F(u8, w, IBO(0x1F)) != 0) {
            if ((u16)pad & 0x240) {
                F(u8, w, IBO(0x1F)) = 0;
                se_req(7, 0x14, 0);
            }
            pad = (u16)(pad & 0xFFBF);
        } else if ((u16)pad & 0x200) {
            F(u8, w, IBO(0x1F)) = 1;
            se_req(7, 9, 0);
        }
        Menu_select_mv(ib + IBO(0xB), pad, 0x14);
        if ((u16)pad & 0x20) {
            if (F(u16, (F(u8, ib, IBO(0xB))<<2) + (int)u, UDO(0x37C)) != 0) {
                left = Ud_u_item_stack(F(u16, (F(u8, ib, IBO(0xB))<<2) + (int)u, UDO(0x37C)), F(s16, (F(u8, ib, IBO(0xB))<<2) + (int)u, UDO(0x37E))) & 0xFFFF;
                if (left == 0) {
                    F(s16, (F(u8, ib, IBO(0xB))<<2) + (int)u, UDO(0x37E)) = 0;
                    F(u16, (F(u8, ib, IBO(0xB))<<2) + (int)u, UDO(0x37C)) = 0;
                    F(s8, ib, IBO(0x1D)) = 1;
                    se_req(7, 0x2C, 0, left);
                } else {
                    F(s16, (F(u8, ib, IBO(0xB))<<2) + (int)u, UDO(0x37E)) = left;
                    F(s8, ib, IBO(0x1D)) = 2;
                    se_req(7, 0x15, 0, left);
                }
                D_39DAD2[0] = F(s8, ib, IBO(0x1D));
                F(u8, ib, IBO(0x1F)) = 0;
                F(u8, ib, IBO(5)) = F(u8, ib, IBO(5)) + 1;
            } else {
                se_req(7, 0x15, 0);
            }
        }
        break;
    case 1:
        D_39DAD2[0] = F(s8, ib, IBO(0x1D));
        F(u8, ib, IBO(0x20)) = F(u8, ib, IBO(0x20)) + 1;
        if ((u16)pad & 0x20) {
            D_39DAD2[0] = 0;
            F(u8, ib, IBO(5)) = 0;
            F(u8, ib, IBO(0x1F)) = 0;
            F(u8, ib, IBO(0x20)) = 0xFF;
            se_req(7, 9, 0);
        }
        pad = 0;
        break;
    }
    return pad;
}
#endif


/* original bytes: build/raw/itembox_pickup.inc (config/c_rawfuncs.txt) */
#ifdef __MWERKS__   /* PS2 only; the PC build takes the near-match C */
#if !defined(G_PART)
asm int itembox_pickup()
{
#include "itembox_pickup.inc"
}
#endif
#endif

#if !defined(G_PART)
s32 itembox_equipchange(s32 pad) {
    u8 *e2;
    int r;
    u8 *w;
    u8 *sp5;
    u8 kind;
    int st;
    u8 *u;
    int ok;
    u8 eq;
    u8 *e1;
    u8 *p;
    u = User_data;
    w = ib;
    sp5 = w + IBO(5);
    switch (*sp5) {
    case 0:
        if (F(s8, w, IBO(0x1D)) >= 0) {
            if ((u16)pad & 0x20) {
                F(s8, w, IBO(0x1D)) = -1;
                F(u8, ib, IBO(0x20)) = 0xFF;
                pad = 0;
                se_req(7, 9, 0);
                goto select;
            }
            F(u8, w, IBO(0x20)) = F(u8, w, IBO(0x20)) + 1;
            D_39DAD2[0] = F(s8, ib, IBO(0x1D));
            return 0;
        }
select:
        w = ib;
        D_39DAD2[0] = 0xA;
        p = w + IBO(0x1F);
        if (F(u8, w, IBO(0x1F)) != 0) {
            if ((u16)pad & 0x240) {
                *p = 0;
                se_req(7, 0x14, 0);
            } else {
                PageSelect(w + IBO(0x18), pad, F(u8, w, IBO(0x19)));
            }
            pad = 0;
        }
        itembox_cursor_mv(ib + IBO(9), pad, 1);
        r = (u16)pad;
        if (r & 0x20) {
            w = ib;
            F(u8 *, w, IBO(0x14)) = u + F(u8, w, IBO(9)) * 6 + 0x44;
            w = ib;
            ok = 0;
            if (*F(u8 *, w, IBO(0x14)) != 0) {
                F(s8, w, IBO(0x18)) = 0;
                F(u8, ib, IBO(0x19)) = 2;
                F(u8, ib, IBO(1)) = 0;
                w = ib;
                kind = F(u8 *, w, IBO(0x14))[1];
                ok = 1;
                switch (kind) {
                case 0:
                    eq = UDEQ(u, 1);
                    break;
                case 2:
                    eq = UDEQ(u, 2);
                    break;
                case 3:
                    eq = UDEQ(u, 3);
                    break;
                case 4:
                    eq = UDEQ(u, 4);
                    break;
                case 5:
                    eq = UDEQ(u, 5);
                    break;
                case 6:
                case 7:
                    eq = UDEQ(u, 0);
                    F(u8, w, IBO(1)) = 1;
                    break;
                }
                if ((eq & 0xFF) != 0xFF) {
                    F(u8 *, ib, IBO(0x10)) = u + (eq & 0xFF) * 6 + 0x44;
                } else {
                    F(u8 *, ib, IBO(0x10)) = 0;
                }
                w = ib;
                e2 = F(u8 *, w, IBO(0x14));
                e1 = F(u8 *, w, IBO(0x10));
                if (e1 == e2) {
                    if (F(u8, w, IBO(1)) != 0) {
                        ok = 0;
                        F(s8, w, IBO(0x1D)) = 0xC;
                        F(u8, ib, IBO(0x1E)) = F(u8, ib, IBO(9));
                    }
                    F(u8 *, ib, IBO(0x14)) = 0;
                } else if (F(u8, w, IBO(1)) == 0) {
                    st = Get_equip_data_ptr(e2, w)[2];
                    if (!(st & ((u[1] == 0 ? 1 : 2) & 0xFF))) {
                        ok = 0;
                        F(s8, ib, IBO(0x1D)) = 0xE;
                        F(u8, ib, IBO(0x1E)) = F(u8, ib, IBO(9));
                    } else {
                        if (!(st & ((u[UDEQ(u, 0) * 6 + 0x45] == 6 ? 4 : 8) & 0xFF))) {
                            ok = 0;
                            F(s8, ib, IBO(0x1D)) = 0xD;
                            F(u8, ib, IBO(0x1E)) = F(u8, ib, IBO(9));
                        }
                    }
                } else {
                    if (e1[1] != 7) {
                        if (e2[1] == 7) {
                            goto set4;
                        }
                    } else {
set4:
                        F(u8, w, IBO(0x19)) = 4;
                    }
                    w = ib;
                    if (F(u8 *, w, IBO(0x10))[1] != F(u8 *, w, IBO(0x14))[1]) {
                        F(u8, w, IBO(1)) = 2;
                    }
                }
            }
            if (ok == 1) {
                F(u8, ib, IBO(5)) = F(u8, ib, IBO(5)) + 1;
                se_req(7, 0x13, 0);
            } else {
                se_req(7, 0x15, 0);
            }
        } else if (r & 0x200) {
            w = ib;
            F(u8 *, w, IBO(0x14)) = u + F(u8, w, IBO(9)) * 6 + 0x44;
            w = ib;
            if (*F(u8 *, w, IBO(0x14)) != 0) {
                D_39DAD2[0] = 0xA;
                F(u8, w, IBO(0x1F)) = 2;
                F(s8, ib, IBO(0x18)) = 0;
                F(u8, ib, IBO(0x19)) = 4;
                se_req(7, 0x11, 0);
            } else {
                se_req(7, 0x15, 0);
            }
        }
    default:
        break;
    case 1:
        r = (u16)pad;
        if (r & 0x40) {
            D_39DAD2[0] = 0xA;
            *sp5 = 0;
            pad = (u16)(pad & 0xFFBF);
            se_req(7, 0x14, 0);
        } else {
            if (F(u8 *, w, IBO(0x14)) == 0) {
                D_39DAD2[0] = 0x10;
            } else if (F(u8 *, w, IBO(0x10)) == 0) {
                D_39DAD2[0] = 0x11;
            } else if (F(u8, w, IBO(1)) != 2) {
                D_39DAD2[0] = 0xF;
            } else {
                D_39DAD2[0] = 0xB;
            }
            w = ib;
            PageSelect(w + IBO(0x18), pad, F(u8, w, IBO(0x19)));
            if (r & 0x20) {
                w = ib;
                if (F(u8 *, w, IBO(0x14)) == 0) {
                    r = Warehouse_equip_out(u, F(u8 *, w, IBO(0x10))[1]);
                } else {
                    r = Warehouse_equip(u, F(u8, w, IBO(9)));
                }
                if (r == 1) {
                    D_39DAD2[0] = 0x12;
                    F(s8, ib, IBO(0x18)) = 0;
                    F(u8, ib, IBO(5)) = F(u8, ib, IBO(5)) + 1;
                    F(u8, ib, IBO(6)) = 0;
                    se_req(7, 0x2D, 0);
                    se_req(7, 0x13, 0);
                } else {
                    se_req(7, 0x15, 0);
                }
            }
        }
        break;
    case 2:
        D_39DAD2[0] = 0x12;
        switch (F(u8, w, IBO(6))) {
        case 0:
            if (!(F(u8, w, IBO(1)) & 1)) {
                F(u8, w, IBO(6)) = F(u8, w, IBO(6)) + 1;
            } else {
                Lb_equip_set((u8 *)player_work + game_w.master * 0xA00, u, w + IBO(6));
                F(u8, ib, IBO(6)) = 2;
            }
            break;
        case 1:
            armor_set_myArmor(2, w, w + IBO(6));
            F(u8, ib, IBO(6)) = F(u8, ib, IBO(6)) + 1;
            break;
        case 2:
            D_39DAD2[0] = 0x13;
            F(u8, w, IBO(0x20)) = F(u8, w, IBO(0x20)) + 1;
            w = ib;
            if (F(u8 *, w, IBO(0x14)) != 0) {
                PageSelect(w + IBO(0x18), pad, F(u8, w, IBO(0x19)));
            }
            if ((u16)pad & 0x20) {
                F(u8, ib, IBO(0x20)) = 0xFF;
                D_39DAD2[0] = 0xA;
                F(u8, ib, IBO(5)) = 0;
                se_req(7, 9, 0, 0xFF);
            }
            break;
        }
        pad = (u16)(pad & 0xFFBF);
        break;
    }
    return pad;
}
#endif


#if !defined(G_PART)
s32 itembox_sortup(s32 pad) {
    SW4 tmp4;
    SW6 tmp6;
    u8 *w;
    u8 *i2;
    u8 *u;
    u8 *i1;
    u8 *p3;
    u8 *p10;
    u8 first;
    u8 second;
    u8 col;
    w = ib;
    *(s16 *)D_39DAD2 = F(u8, w, IBO(3)) + 0x14;
    p3 = w + IBO(3);
    switch (F(u8, w, IBO(5))) {
    case 0:
        ListSelect(p3, pad, 2);
        if ((u16)pad & 0x20) {
            F(s8, ib, IBO(0x1F)) = 0;
            F(u8, ib, IBO(5)) = F(u8, ib, IBO(5)) + 1;
            F(u8, ib, IBO(6)) = 0;
            se_req(7, 0x13, 0);
        } else {
            *(s8 *)D_39DAD0 = 0;
        }
        break;
    case 1:
        switch (F(u8, w, IBO(6))) {
        case 0:
            pad = ib_select_sub(pad) & 0xFFFF;
            if (pad & 0x40) {
                pad = (u16)(pad & 0xFFBF);
                *(u8 *)D_39DAD0 = 0;
                F(u8, ib, IBO(5)) = 0;
            } else if (pad & 0x20) {
                F(u8, ib, IBO(0xA)) = F(u8, F(u8, ib, IBO(3)) + (int)ib, 8);
                F(u8, ib, IBO(6)) = F(u8, ib, IBO(6)) + 1;
                se_req(7, 0x25, 0);
            }
            break;
        case 1:
            pad = ib_select_sub(pad) & 0xFFFF;
            if (pad & 0x40) {
                pad = (u16)(pad & 0xFFBF);
                F(u8, ib, IBO(6)) = 0;
            } else if (pad & 0x20) {
                second = F(u8, ib, IBO(0xA));
                first = *(u8 *)((int)(ib + IBO(8)) + F(u8, ib, IBO(3)));
                col = F(u8, ib, IBO(3));
                if (first != F(u8, ib, IBO(0xA))) {
                    u = User_data;
                    if (col == 0) {
                        tmp4 = *(SW4 *)((first << 2) + (int)u + UDO(0x1C4));
                        *(SW4 *)((first << 2) + (int)u + 0x1C4) = *(SW4 *)((second << 2) + (int)u + 0x1C4);
                        *(SW4 *)((F(u8, ib, IBO(0xA)) << 2) + (int)u + 0x1C4) = tmp4;
                    } else {
                        i1 = sortup_idx_chk(first, second);
                        i2 = sortup_idx_chk(F(u8, ib, IBO(0xA)));
                        w = ib;
                        p10 = w + IBO(0xA);
                        tmp6 = ((SW6 *)(u + 0x44))[F(u8, F(u8, w, IBO(3)) + (int)w, 8)];
                        ((SW6 *)(u + 0x44))[F(u8, F(u8, w, IBO(3)) + (int)w, 8)] = ((SW6 *)(u + 0x44))[F(u8, w, IBO(0xA))];
                        ((SW6 *)(u + 0x44))[F(u8, w, IBO(0xA))] = tmp6;
                        if (i1 != 0) {
                            *i1 = *p10;
                        }
                        if (i2 != 0) {
                            *i2 = F(u8, F(u8, ib, IBO(3)) + (int)ib, 8);
                        }
                    }
                    F(u8, ib, IBO(6)) = 0;
                    se_req(7, 0x26, 0);
                } else {
                    se_req(7, 0x15, 0);
                }
            }
            break;
        }
        break;
    }
    return pad;
}
#endif

#if !defined(G_PART) || G_PART == 6
void yes_no_select(pad)
u16 pad;
{
    u8 *t;
    u8 *q;
    t = ib;
    q = t + IBO(0x21);
    if (*q == 0) {
        if (pad & 0x400) {
            *q = 1;
            se_req(7, GV(0x16, 0x17), 0);
        }
    } else if (pad & 0x800) {
        *q = 0;
        se_req(7, GV(0x16, 0x17), 0);
    }
}
#endif

/* original bytes: build/raw/itembox_sellout.inc (config/c_rawfuncs.txt) */
#ifdef __MWERKS__   /* PS2 only; the PC build takes the near-match C */
#if !defined(G_PART)
asm int itembox_sellout()
{
#include "itembox_sellout.inc"
}
#endif
#endif

#if !defined(G_PART) || G_PART == 9
static int u_item_chk(int a) {
    u16 id;
    id = D_3C7184[a & GV(0xFF, 0xFFFF)].id;
    if (id == 0) {
        return 0;
    }
#ifdef MHG_PS2
    return Item_data_g5[id * 0x14] != 0xFF ? 1 : 0;   /* G: Item_data rows are 0x14 bytes (0x4FF1F0) */
#else
    return D_3396D5[id * 0x10] != 0xFF ? 1 : 0;
#endif
}
#endif


#if !defined(G_PART) || G_PART == 3
static int u_equip_chk(int a) {
    u8 *u;
    int v;
    u = User_data;
    v = a & GV(0xFF, 0xFFFF);
    if (*(u8 *)(v * 6 + u + 0x44) == 0) {
        return -1;
    }
    if (v == UDEQ(u, 1) || v == UDEQ(u, 2) || v == UDEQ(u, 3) || v == UDEQ(u, 4) || v == UDEQ(u, 5) || v == UDEQ(u, 0)) {
        return 0;
    }
    return 1;
}
#endif


#if !defined(G_PART)
static int item_kosuu_sel_chk() {
    int a0;
    u8 *p;
    u8 *u = User_data;
    u8 *new_var2;
    unsigned long long new_var;
#ifdef MHG_PS2
    /* G: the cursor is a u16 at ib+0x10 and the Item_data rows are 0x14 bytes */
    a0 = F(u16, ib, IBO(8)) * 4;
    new_var2 = Item_data_g3;
    new_var = new_var2[(*((u16 *)(((u8 *)D_3C7184) + a0))) * 0x14];
    if (new_var == 0xFF) {
        return 0;
    }
    p = (u8 *)(a0 + (int)u);
    if (new_var2[(*((u16 *)(p + UDO(0x1C4)))) * 0x14] == 1) {
        return 0;
    }
    return *(s16 *)(p + UDO(0x1C6)) != 1 ? 1 : 0;
#else
    a0 = ib[8] * 4;
    new_var2 = D_3396D3;
    new_var = new_var2[(*((u16 *)(((u8 *)D_3C7184) + a0))) * 0x10];
    if (new_var == 0xFF) {
        return 0;
    }
    p = (u8 *)(a0 + (int)u);
    if (new_var2[(*((u16 *)(p + UDO(0x1C4)))) * 0x10] == 1) {
        return 0;
    }
    return *(s16 *)(p + UDO(0x1C6)) != 1 ? 1 : 0;
#endif
}
#endif


#if !defined(G_PART)
static int pick_kosuu_sel_chk() {
    u8 *v;
    int i;
    u8 *u = User_data;
    if (item_kosuu_sel_chk() == 0) {
        return 0;
    }
    i = ib[IBO(0xB)] * 4;
    v = (u8 *)(i + (int)u);
#ifdef MHG_PS2
    return (Item_data_g3[*(u16 *)(v + UDO(0x37C)) * 0x14] - *(s16 *)(v + UDO(0x37E))) >= 2;
#else
    return (D_3396D3[*(u16 *)(v + UDO(0x37C)) * 0x10] - *(s16 *)(v + UDO(0x37E))) >= 2;
#endif
}
#endif


#if !defined(G_PART)
void kosuu_select(int pad, int c) {
    int a3;
    int a0;
    s16 e;
    u8 *t0;
    u8 *p;
    int mx;
    int a1;
    u8 *u;
    s16 *q;
    int t;
    t0 = ib;
    u = User_data;
    mx = D_3C7186[t0[8] * 4];
    if (!(c & 0xFF)) {
        a1 = t0[0xB] * 4;
        p = (u8 *)(a1 + (int)u);
        a1 = D_3396D3[*(u16 *)(p + UDO(0x37C)) * 0x10] - *(s16 *)(p + UDO(0x37E));
        if (a1 < (mx & 0xFF)) {
            mx = a1 & 0xFF;
        }
    }
    t = pad & 0xFFFF;
    t0[0x1C] = 0;
    p = ib;
    q = (s16 *)(p + 0x1A);
    a3 = *q;
    if (t & 0x800) {
        *q = 1;
    } else if (t & 0x400) {
        *q = mx & 0xFF;
    } else {
        a0 = mx & 0xFF;
        if (t & 0x2000) {
            if (a3 >= a0) {
                *q = a0;
                a3 = -1;
            } else {
                *q = a3 + 1;
            }
        } else if (t & 0x1000) {
            if (a3 > 1) {
                *q = a3 - 1;
            } else {
                a3 = -1;
            }
        }
    }
    e = a3;
    if (e < 0) {
        se_req(7, 0x15, 0);
    } else if (e != *(s16 *)(ib + IBO(0x1A))) {
        se_req(7, 0x16, 0);
    }
    p = ib;
    if (*(s16 *)(p + 0x1A) >= (mx & 0xFF)) {
        p[0x1C] = 1;
    }
}
#endif



#if !defined(G_PART) || G_PART == 4
u8 *sortup_idx_chk(int a) {
    u8 *u;
    int v;
    u = User_data;
    v = a & GV(0xFF, 0xFFFF);
    if (v == UDEQ(User_data, 1)) {
        return (u + UDEQO(1));
    }
    if (v == UDEQ(u, 2)) {
        return (u + UDEQO(2));
    }
    if (v == UDEQ(u, 3)) {
        return (u + UDEQO(3));
    }
    if (v == UDEQ(u, 4)) {
        return (u + UDEQO(4));
    }
    if (v == UDEQ(u, 5)) {
        return (u + UDEQO(5));
    }
    return v == UDEQ(u, 0) ? (u + UDEQO(0)) : 0;
}
#endif



/* number / page selection sub-state shared by the item box tabs (returns the pad with consumed bits cleared, 0x40 = cancel) */
#if !defined(G_PART)
s32 ib_select_sub(s32 pad) {
    s32 p;
    u8 *w;
    w = ib;
    if (F(u8, w, IBO(3)) == 0) {
        if (F(u8, w, IBO(0x1F)) != 0) {
            if ((u16)pad & 0x240) {
                F(u8, w, IBO(0x1F)) = 0;
                se_req(7, 0x14, 0);
            }
            pad = (u16)(pad & 0xFFBF);
        } else {
            p = (u16)pad;
            if (p & 0x200) {
                F(u8, w, IBO(0x1F)) = 1;
                se_req(7, 9, 0);
            }
            if (p & 0x40) {
                se_req(7, 0x14, 0);
                return 0x40;
            }
        }
        itembox_cursor_mv(ib + IBO(8), pad, 0);
        goto done;
    }
    if (F(u8, w, IBO(0x1F)) != 0) {
        if ((u16)pad & 0x240) {
            F(u8, w, IBO(0x1F)) = 0;
            se_req(7, 0x14, 0);
        } else {
            PageSelect(w + IBO(0x18), pad, F(u8, w, IBO(0x19)));
        }
        return 0;
    }
    p = (u16)pad;
    if (p & 0x40) {
        se_req(7, 0x14, 0);
        return 0x40;
    }
    itembox_cursor_mv(w + IBO(9), pad, 1);
    if (!(p & 0x20) && (p & 0x200)) {
        F(u8 *, ib, IBO(0x14)) = User_data + F(u8, ib, IBO(9)) * 6 + 0x44;
        if (*F(u8 *, ib, IBO(0x14)) != 0) {
            F(u8, ib, IBO(0x1F)) = 2;
            F(s8, ib, IBO(0x18)) = 0;
            F(u8, ib, IBO(0x19)) = 4;
            se_req(7, 0x11, 0);
        } else {
            se_req(7, 0x15, 0);
        }
        return 0;
    }
done:
    return pad;
}
#endif

/* original bytes: build/raw/equip_ok_chk.inc (config/c_rawfuncs.txt) */
#if !defined(G_PART) || G_PART == 5
int equip_ok_chk(u8 *e) {
  int r;
  int new_var[2];
  u8 *u;
  new_var[1] = e[1];
  r = 6;
  if ((e[1] == r) || (new_var[1] == 7))
  {
    return 1;
  }
  u = User_data;
  new_var[0] = Get_equip_data_ptr()[2];
  if (!(new_var[0] & ((((*((u8 *) GV(0x3C6FC1, 0x32C211))) == 0) ? (1) : (2)) & 0xFF)))
  {
    return 0;
  }
  r = (u[(UDEQ(u, 0) * r) + 0x45] == 6) ? (4) : (8);
  if (!(new_var[0] & (r & 0xFF)))
  {
    return 0;
  }
  return 1;
}
#endif


#if !defined(G_PART) || G_PART == 1
int ItemboxWindow(a, b)
int a;
int b;
{
    return ItemboxWindowX(306.0f, a, b);
}
#endif

/* original bytes: build/raw/ItemboxWindowX.inc (config/c_rawfuncs.txt) */
#ifdef __MWERKS__   /* PS2 only; the PC build takes the near-match C */
#if !defined(G_PART)
asm int ItemboxWindowX(f32 base, int cur, int flags)
{
#include "ItemboxWindowX.inc"
}
#endif
#endif

#if !defined(G_PART)
int ItemboxWindowCursor(int a, int b, int c) {
    return ItemboxWindowCursorX(306.0f, a, b, c);
}
#endif

#if !defined(G_PART)
int ItemboxWindowCursorX(f32 base, int idx, int color, int mode) {
    IBSPR r;
    int i;
    SetFilterMode(0);
    reload_tex(1, 0x118);
    SetTextureStage(0x118);
    if (!(mode & 0xFF)) {
        i = (s16)idx;
        r.x = 0.8f * (153.0f + base - 146.0f + 28.8f * (f32)(i % 10));
        r.y = i / 10 * 0x19 + 0x3B;
        r.w = 0x19;
        r.h = 0x19;
    } else {
        i = (s16)idx;
        r.x = 0.8f * (153.0f + base - 146.0f + 36.0f * (f32)(i & 7));
        r.y = (i >> 3 << 5) + 0x3B;
        r.w = 0x20;
        r.h = 0x20;
    }
    r.size = 0x200020;
    r.color = color;
    r.z = 0;
    flps0008(&r);
}
#endif


/* flps0008 textured icon */


#if !defined(G_PART) || G_PART == 11
int disp_itembox_cmd(int a) {
#ifdef MHG_PS2
    lobby_func_00557520(0);   /* G only */
#endif
    if (!(a & 0xFF)) {
        *(s32 *)(frame_itembox_cmd + 0x10) = 0xA9182;
    } else {
        *(s32 *)(frame_itembox_cmd + 0x10) = 0x808080;
    }
    return DispFrameList(frame_itembox_cmd, 0, F(u8, ib, IBO(2)));
}
#endif

/* original bytes: build/raw/Disp_lb_item_box.inc (config/c_rawfuncs.txt) */
#ifdef __MWERKS__   /* PS2 only; the PC build takes the near-match C */
#if !defined(G_PART)
asm int Disp_lb_item_box()
{
#include "Disp_lb_item_box.inc"
#ifndef __MWERKS__
short Ud_u_item_stack(u16, u16);   /* (declared before its first use) */
unsigned char Get_equip_rare();   /* (declared before its first use) */
#endif
}
#endif
#endif

/* flps0008 textured icon */


#if !defined(G_PART) || G_PART == 2
int item_explanation(a, b, c)
int a;
int b;
int c;
{
    if ((a & 0xFF) == 1) {
        Disp_help_mess(1, (u16)(*(u16 *)&D_3C733C[b & 0xFF] + 0x18));
    } else {
        Put_shousai();
    }
}
#endif

/* amount selector: two-digit number with up/down arrows */
#if !defined(G_PART) || G_PART == 7
int kosuu_disp_sub(void) {
    s8 buf[8];
    u8 *w;
    if (F(s16, ib, IBO(0x1A)) != 0x270F) {
        flfntSetSize(0x12, 0x12);
        font_set_palette(0);
        flfntLocate(GV(0x22E, 0x23A), 0x17A);
        w = ib;
        buf[0] = 0x82;
        buf[1] = F(s16, w, IBO(0x1A)) / 10 + 0x4F;
        buf[2] = 0x82;
        buf[3] = F(s16, w, IBO(0x1A)) % 10 + 0x4F;
        buf[4] = 0;
        font_print_uf(buf, 0xA, w, -0x7E);
        SetFilterMode(1);
        reload_tex(1, GSLOT(0x11A, 0x141));
        SetTextureStage(GSLOT(0x11A, 0x141));
        if (F(u8, ib, IBO(0x1C)) == 0) {
            PutArrow(GV(0x234, 0x240), 0x168, 0x18, 0x12, 0xFF20FF28, 2);
        }
        if (F(s16, ib, IBO(0x1A)) != 1) {
            PutArrow(GV(0x234, 0x240), 0x18E, 0x18, 0x12, 0xFF20FF28, 3);
        }
    }
}
#endif

/* selling price (value + two-byte full-width digits) and the yes/no label */
#if !defined(G_PART) || G_PART == 10
int selling_price_disp_sub(void) {
    u16 wide[16];
    s8 txt[16];
    u16 *d;
    s8 *s;
    int c;
    int price;
    flfntSetSize(0x12, 0x12);
    flfntLocate(0x132, 0x166);
    price = F(s32, ib, IBO(0xC));
    if (price != 0) {
        sprintf((char *)txt, lit_2148, price);
        c = txt[0];
        d = wide;
        s = txt;
        if (c != 0) {
            do {
                s += 1;
                *d = ((c + 0x1F) << 8) | 0x82;
                c = *s;
                d += 1;
            } while (c != 0);
        }
        d[0] = 0x9A82;
        d[1] = 0;
        font_set_palette(5);
        GV(font_print_sp, func_0012BDD0)(GV(lit_2149, *(char **)0x636780), wide);   /* G: strings through pointer cells */
    } else {
        font_set_palette(0);
        font_print_uf(GV(lit_2150, *(char **)0x636784));
    }
    flfntLocate(0x1B0, 0x18E);
    GV(font_print_sp, func_0012BDD0)(GV(yes_or_no, yes_or_no_g)[F(u8, ib, IBO(0x21))]);
}
#endif

#if !defined(G_PART) || G_PART == 8
int yes_no_disp_sub(void) {
    flfntSetSize(0x12, 0x12);
    flfntLocate(0x1B0, 0x18E);
    return GV(font_print_sp, func_0012BDD0)(GV(yes_or_no, yes_or_no_g)[F(u8, ib, IBO(0x21))]);
}
#endif

