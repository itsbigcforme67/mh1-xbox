/* lb_gpc04 - plaza chat 0x0060D750-0x0060D80C: Plaza_chat_move. Whole file in lb_pc.c. */
#include "g_alias.h"
#include "lobby_f.h"
#ifndef __MWERKS__
signed char SoftKeyboard_move();   /* (declared before its first use) */
#endif
extern char PitMenu[];
/* plaza chat log state bytes (bss 0x39DADE..) */
#define PZ_HEAD (*(u8 *)0x39DADE)   /* newest entry index */
#define PZ_COUNT (*(u8 *)0x39DADF)  /* number of entries */
#define PZ_TOP (*(u8 *)GV(0x39DAE0, 0x2FF2B7))    /* first visible entry */
#define PZ_ATEND (*(u8 *)GV(0x39DAE1, 0x2FF2B8))  /* window shows the last entry */
#define PZ_ARROWS (*(u8 *)0x39DAE2) /* bit0 scroll down arrow, bit1 scroll up arrow, bit2/3 scrolled this frame */
void SoftKeyboard_pos_set(f32, int);
int SoftKeyboard_set();
#ifdef __MWERKS__
int SoftKeyboard_move();
#else
signed char SoftKeyboard_move();   /* the real return type (tools/check_kr_returns.py) */
#endif
void SoftKeyboard_exit();
void Plaza_chatlog_i();
int ChatKinsoku_chk();
typedef struct REIBUN { u8 state; u8 b1; s8 b2; u8 sel; } REIBUN;   /* stock phrase edit state (gp) */
extern REIBUN reibun_edit;
u8 Reibun_select_mv();
int Reibun_Edit_Start();
int Reibun_Edit_Core();
extern char str_tbl_reibun0[];
void Put_page_num();
void flfntSetSize();
void font_set_palette();
void flfntLocate();
void Reibun_print();
int put_main_cursor();
f32 flSin(f32);
void PutArrow();
extern u16 System_timer;
void SetFilterMode();
void font_print_uf();
void font_print_double2();
void Name_ID_change();
int plaza_log_id_chk_sub();
extern char D_39DAE3[];
extern char my_user_id[];
extern char lit_384_006685E0[];
int Plaza_get_chat_line_num();
int se_req();
void Lb_send_chat();












int Plaza_chat_move(int a) {
    char buf[0x40];
    int r;
    int x = *(s16 *)0x3F3710;
    int y = *(s16 *)0x3F3714;
    buf[0] = 0;
    r = (s8)SoftKeyboard_move(buf, x, y);
    if (r == -1) {
        SoftKeyboard_exit();
        Plaza_chatlog_i();
        return -1;
    }
    if (r != 0) {
        if (buf[0] != 0 && r > 0 && ChatKinsoku_chk(buf) != 0) {
            Lb_send_chat(game_w.master, buf, 0);
        }
        SoftKeyboard_exit();
        Plaza_chatlog_i();
        return -1;
    }
    return 0;
}
