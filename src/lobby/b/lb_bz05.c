/* lb_bz05 - lobby UI/client 0x005B2570-0x005B25F4: tk_sw_on_ck, tk_sw_new_ck, cpn_GetCNData (first drafted by tools/lbauto.py). */
#include "g_alias.h"
#include "lobby_f.h"
extern char Friend_data[];
extern char tmp_friend_data[];
extern char CNFile[];

#if !defined(G_PART) || G_PART == 2
s32 tk_sw_on_ck(s32 arg0) {
    return (arg0 & (*(u16 *)GV(0x3F3714, 0x35F054) | *(u16 *)GV(0x3F3728, 0x35F068))) != 0;
}
#endif

#if !defined(G_PART) || G_PART == 3
s32 tk_sw_new_ck(s32 arg0) {
    return (*(u16 *)GV(0x3F3710, 0x35F050) & arg0) != 0;
}
#endif

#if !defined(G_PART) || G_PART == 1
void cpn_GetCNData(void) {
    memcpy(&Friend_data, &CNFile, 0x960);
    memcpy(&tmp_friend_data, &CNFile, MH2V(GV(0x960, 192), 0xC0));
}
#endif
