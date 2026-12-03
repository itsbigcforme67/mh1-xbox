/* lb_gad01 - near-match fixes 0x005D5B10-0x005D5B9C: CallBack_Result_SendChatMessageTU. Whole file in lb_ad.c. */
#include "g_alias.h"
#include "lobby_f.h"
#include "lbsys_g.h"
#ifndef __MWERKS__
unsigned short Get_sw2();   /* (declared before its first use) */
#endif
extern PLW player_work[];
extern u8 *St_unique_tbl[];
extern u8 chatIDList[];
extern u8 npc_dialog_table[];
extern u8 room_price[];
extern char lit_220_00664EA0[];
extern char lit_221_00664ED0[];
extern char lit_1026_00665D68[];
extern char *lb_set01_msg[];
extern u8 lb_pit[0xC];
extern u8 User_data[];
f32 flSqrt(f32);
void flvecCopy(f32 *, f32 *);
void Lb_Pl_adj_calc();
void Lb_send_pl_warp();
int Lb_get_lb_rank();
int Quest_clear_bit_ck();
int Event_flag_ck();
#ifdef __MWERKS__
int Get_sw2();
#else
unsigned short Get_sw2();   /* the real return type (tools/check_kr_returns.py) */
#endif
u8 *pull_enemy_work();
void cnLBS_Send_ChatMessage();
void cnLBS_Send_ChatMessageTU();
void CallBack_Result_SendChatMessageTU();
void Lb_chat_receipt();
void Plaza_chat_log_add();
void Chat_log_add(int, void *);
char *strcpy();
int strlen();
int sprintf(char *, const char *, ...);

void CallBack_Result_SendChatMessageTU(a)
long a;
{
    char buf[0x120];
    if (*(s8 *)&a == -1) {
        sprintf(buf + 0x1C, GV(lit_220_00664EA0, *(char **)0x636BD8));   /* G: through pointer cells */
        strcpy(buf, GV(lit_221_00664ED0, *(char **)0x6365E4));
        strcpy(buf + 8, GV(lit_221_00664ED0, *(char **)0x6365E4));
        buf[0x11F] = 6;
        buf[0x11E] = 6;
        buf[0x11D] = 6;
        if (cw[CW_OFS(0x35D5)] != 0) {
            Lb_chat_receipt(buf);
            return;
        }
        Plaza_chat_log_add(buf);
    }
}
