/* lb_bz103 - lobby UI/client 0x005B6C70-0x005B6CB8: cmcs_03 (first drafted by tools/lbauto.py). */
#include "g_alias.h"
#include "lobby_a.h"
extern s16 Vs_Cnt_0;
extern s8 USER_PL_ID;
extern u8 COM_R_No_1;

void cmcs_03(void) {
    int temp_v1;

    temp_v1 = (int)cw;
    COM_R_No_1 = (u8) (COM_R_No_1 + 1);
#ifdef MHG_PS2
    LobbyToMcsInit(F(s8, temp_v1, CW_OFS(0x2C47)), USER_PL_ID, (int)((u8 *)temp_v1 + GV(0x35E0, 0xFA6C)));
    LobbyToMcsInitSocket(*(s32 *)GV(0x4E36F4, 0x3E2164));
#else
    LobbyToMcsInit(F(s8, temp_v1, CW_OFS(0x2C47)), USER_PL_ID, temp_v1 + CW_OFS(0x35E0));   /* (G: cw+0xBB1 / +0xFA6C) */
    LobbyToMcsInitSocket(*(s32 *)0x4E36F4);
#endif
    Vs_Cnt_0 = 0xE10;
}
